# Architecture

## 1. Purpose

The firmware turns an ESP32-S3 into a self-contained USB peripheral that a host can use
without any driver installation:

1. a **removable mass-storage volume** whose medium is the SD card slot, and
2. a **CDC-ACM serial console** for live inspection and maintenance.

Both functions are exposed by a single configuration and enumerate as one composite
device behind the ESP32-S3 USB OTG controller.

## 2. Hardware baseline

| Item | Value |
| --- | --- |
| MCU | ESP32-S3 (Xtensa LX7, 240 MHz), 512 KiB SRAM + 8 KiB RTC |
| USB | USB 2.0 Full-Speed device, native OTG PHY (GPIO19 = D-, GPIO20 = D+) |
| Storage | SD card on SDMMC host slot 1, 1-bit or 4-bit bus |
| Console | CDC-ACM instance 0 (appears as `/dev/ttyACM*`, `COMx`) |
| Optional | card-detect switch, status LED |

Default SDMMC pin map (ESP32-S3-DevKitC style, override in menuconfig):

| Signal | GPIO |
| --- | --- |
| CLK | 39 |
| CMD | 38 |
| D0 | 40 |
| D1/D2/D3 | 41/42/47 (4-bit mode) |
| Card detect | disabled (`-1`) |
| Status LED | 2 |

The ESP32-S3 USB peripheral is Full-Speed only (12 Mbit/s), so every bulk endpoint uses
a 64-byte `wMaxPacketSize`. Throughput therefore comes from transfer size and pipelining,
not from larger packets. See [descriptors.md](descriptors.md) for the authoritative
values.

## 3. Layering

```mermaid
flowchart TD
    subgraph Host
        OS[Host USB stack]
    end

    subgraph Firmware
        TUD[TinyUSB device core<br/>tusb_task]
        CDC[usb_cdc<br/>stream buffers + TX task]
        MSC[usb_msc<br/>sector cache + SCSI glue]
        SHELL[console/shell<br/>line editor + commands]
        FAT[core/fat32<br/>read-only inspector]
        SD[storage/sd_card<br/>SDMMC + retry + media state]
        LED[led/status_led]
        APP[app_main<br/>init + media monitor]
    end

    OS <-->|USB 2.0 FS| TUD
    TUD <--> CDC
    TUD <--> MSC
    CDC <--> SHELL
    SHELL --> FAT
    FAT --> MSC
    MSC --> SD
    SHELL --> MSC
    APP --> SD
    APP --> MSC
    APP --> LED
    CDC --> LED
    MSC --> LED
```

Design rules:

- **TinyUSB callbacks stay short.** The heaviest work they perform is one SD transfer
  (bounded by the sector-cache window, 4 KiB by default) behind a mutex.
- **One owner of the SD bus.** All accesses go through `storage/sd_card`. The mass
  storage class and the console share a single mutex owned by `usb_msc`, so a console
  read can never interleave with a host write.
- **No filesystem mounted on the device.** The host owns the volume. Device-side
  directory listing and `cat` are read-only FAT32 parsing (`core/fat32`). This removes
  the classic "two FAT drivers, one card" corruption mode. See ADR-0002.
- **Portable logic is isolated** in `components/core`, has no ESP-IDF dependency and is
  covered by native unit tests.

## 4. Task and interrupt model

| Context | Priority | Stack | Responsibility |
| --- | --- | --- | --- |
| `tusb_task` (esp_tinyusb) | 5 | 4096 | `tud_task()`, class callbacks, control transfers |
| `usb_cdc_tx` | 6 | 3072 | Drains the CDC TX stream buffer into the TinyUSB FIFO |
| `shell` | 4 | 6144 | Line editing, command dispatch |
| `storage_mon` | 3 | 3072 | Card presence debounce, re-init, idle cache flush |
| `esp_timer` | 22 | - | 50 ms LED pattern tick |

Critical sections are kept to short copy loops. The mutex ordering is always
`usb_msc` lock -> SD transaction; no path takes a second mutex while holding another.

### USB events

`tud_mount_cb` marks the device configured and notifies the LED. `tud_umount_cb` flushes
the sector cache, marks the medium as ejected and disables console echo. Suspend/resume
only update status flags; no I/O is started from those callbacks.

## 5. Data paths

### 5.1 Mass storage (host read)

```
host CBW -> SCSI READ(10) -> tud_msc_read10_cb
         -> cache lookup (aligned window of N sectors)
         -> on miss: flush dirty window, sdmmc_read_sectors
         -> copy into TinyUSB buffer (honouring intra-sector offset)
         -> CSW
```

### 5.2 Mass storage (host write)

```
host CBW -> SCSI WRITE(10) -> tud_msc_write10_cb
         -> cache write (write-back, dirty flag)
         -> if window must be evicted: sdmmc_write_sectors
         -> tud_msc_write10_complete_cb -> flush
```

Flushes also occur on `SYNCHRONIZE CACHE(10)`, `START STOP UNIT` with eject, USB
unmount, media removal and every 250 ms of idle time. A failed flush latches a
`MEDIUM ERROR` sense and switches the LUN to read-only so the host stops issuing writes
instead of silently losing data.

### 5.3 CDC-ACM

```
host OUT -> tud_cdc_rx_cb -> xStreamBufferSend(rx)  [drop + counter on overflow]
shell    -> xStreamBufferReceive(rx)
shell    -> usb_cdc_write() -> xStreamBufferSend(tx)
usb_cdc_tx task -> tud_cdc_n_write + flush, retries remainder
```

TX applies back-pressure instead of dropping bytes: a producer blocks for at most the
configured timeout. RX uses a 4 KiB stream buffer and counts overruns, visible in
`usb status`.

## 6. Media state machine

```mermaid
stateDiagram-v2
    [*] --> Absent
    Absent --> Probing: card-detect / retry timer
    Probing --> Ready: sdmmc_card_init OK
    Probing --> Absent: init failed
    Ready --> Absent: I/O error / card removed
    Ready --> Ejected: host START STOP (eject)
    Ejected --> Ready: host START STOP (load)
```

Every transition into `Ready` from `Absent` sets a unit-attention condition
(`UNIT ATTENTION / MEDIUM MAY HAVE CHANGED`) that is reported once on the next
`TEST UNIT READY`. Before the card is initialised, the LUN reports `NOT READY /
MEDIUM NOT PRESENT`, which is the sequence Windows and Linux expect for removable
media.

## 7. Buffering and memory budget

| Buffer | Default | Location |
| --- | --- | --- |
| MSC sector cache | 8 x 512 B = 4 KiB | internal DMA-capable heap |
| MSC endpoint buffer (`CFG_TUD_MSC_EP_BUFSIZE`) | 4 KiB | TinyUSB static/allocated |
| CDC RX stream buffer | 4 KiB | internal heap |
| CDC TX stream buffer | 8 KiB | internal heap |
| Shell line + history | ~1.2 KiB | static |
| FAT inspector scratch | ~1.5 KiB | heap during command |

Total dynamic usage is roughly 20 KiB plus TinyUSB internals, leaving ample headroom
for the Wi-Fi/BLE stacks if they are enabled later. All DMA buffers are allocated with
`MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL` and 4-byte alignment.

## 8. Error handling

- SD transactions retry twice before the card is considered failed; the retry counter is
  exposed by `sd info`.
- SCSI sense data is set through `tud_msc_set_sense()` before returning `-1`.
- Console commands return a process-style status (`0` success, non-zero failure) that is
  printed when `set -e`-style scripting is used through the `exec` command.
- Every module logs with a stable tag (`usb`, `msc`, `cdc`, `sd`, `shell`, `led`).

## 9. Timing and throughput

At Full-Speed the theoretical bulk limit is ~1.2 MB/s. Measured expectations on a
UHS-I card in 4-bit mode are 700-900 KiB/s sequential read and 400-600 KiB/s write;
1-bit mode roughly halves this. The sector cache mainly protects against host transfer
sizes smaller than a cluster and against unaligned console reads, not raw throughput.

## 10. Extension points

- Additional functions (HID, MIDI, vendor) are added by extending the configuration
  descriptor and adding endpoints; the class glue lives under `main/usb/`.
- A future revision can switch to a file-backed LUN without touching the descriptor
  layer as long as the block-device boundary is preserved.
- `components/core` is deliberately host-buildable, so protocol and filesystem parsers
  can be fuzzed outside the target.
