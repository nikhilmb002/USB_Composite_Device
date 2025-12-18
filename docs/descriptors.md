# USB descriptor contract

This document is the authoritative description of the USB identity of the device. Any
change to `main/usb/usb_descriptors.c` must be mirrored here and in
`tests/host/data/config_descriptor.hex`.

## 1. Device descriptor

| Field | Value | Note |
| --- | --- | --- |
| `bLength` | 18 | |
| `bDescriptorType` | 0x01 | DEVICE |
| `bcdUSB` | 0x0200 | USB 2.0 |
| `bDeviceClass` | 0xEF | Miscellaneous |
| `bDeviceSubClass` | 0x02 | Common class |
| `bDeviceProtocol` | 0x01 | Interface Association Descriptor |
| `bMaxPacketSize0` | 64 | EP0 |
| `idVendor` | `CONFIG_APP_USB_VID` | default 0x303A |
| `idProduct` | `CONFIG_APP_USB_PID` | default 0x80C0 |
| `bcdDevice` | 0x0100 | firmware 1.0.x |
| `iManufacturer` | 1 | |
| `iProduct` | 2 | |
| `iSerialNumber` | 3 | 12 hex digits from the factory MAC |
| `bNumConfigurations` | 1 | |

The `0xEF/0x02/0x01` triple declares a composite device that uses interface association
descriptors. The CDC function carries its own IAD; the mass-storage function is a
single interface and needs none.

## 2. Configuration descriptor (98 bytes total)

```
offset  size  contents
  0       9   configuration descriptor
  9       9   interface 0: MSC
 18       7   EP 0x01 OUT, bulk, 64 B
 25       7   EP 0x81 IN,  bulk, 64 B
 32       8   IAD: interfaces 1-2, CDC
 40       9   interface 1: CDC communication
 49       5   CDC header functional descriptor (bcdCDC as emitted by TinyUSB)
 54       5   CDC call-management functional descriptor
 59       4   CDC ACM functional descriptor
 63       5   CDC union functional descriptor (1 -> 2)
 68       7   EP 0x82 IN, interrupt, 16 B, 1 ms
 75       9   interface 2: CDC data
 84       7   EP 0x02 OUT, bulk, 64 B
 91       7   EP 0x83 IN,  bulk, 64 B
```

Configuration values:

| Field | Value |
| --- | --- |
| `wTotalLength` | 98 |
| `bNumInterfaces` | 3 |
| `bConfigurationValue` | 1 |
| `bmAttributes` | 0x80 (bus powered, no remote wakeup) |
| `bMaxPower` | 250 (500 mA) |

`TUD_CDC_DESC_LEN` contributes 66 bytes and already contains the IAD and both data
endpoints, so only three descriptor blocks are concatenated in source:

```c
TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x80, 250)
TUD_MSC_DESCRIPTOR(ITF_NUM_MSC, 4, 0x01, 0x81, 64)
TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 5, 0x82, 16, 0x02, 0x83, 64)
```

## 3. Endpoint map

| Endpoint | Direction | Transfer | Max packet | Interval | Owner |
| --- | --- | --- | --- | --- | --- |
| 0x00 | both | control | 64 | - | EP0 |
| 0x01 | OUT | bulk | 64 | - | MSC data out |
| 0x81 | IN | bulk | 64 | - | MSC data in |
| 0x82 | IN | interrupt | 16 | 1 ms | CDC notifications |
| 0x02 | OUT | bulk | 64 | - | CDC data out |
| 0x83 | IN | bulk | 64 | - | CDC data in |

All endpoint addresses are unique. ESP32-S3 provides six IN and six OUT endpoints
including EP0, so the allocation leaves room for future functions.

Full-Speed bulk endpoints cannot advertise 512-byte packets. The value 512 in the
descriptor would be a protocol error that some hosts tolerate and others reject during
enumeration, which is why the firmware uses 64-byte packets with a 4 KiB internal MSC
buffer instead.

## 4. String descriptors

| Index | Content | Source |
| --- | --- | --- |
| 0 | LANGID 0x0409 (English, US) | fixed |
| 1 | Manufacturer | `CONFIG_APP_USB_MANUFACTURER` |
| 2 | Product | `CONFIG_APP_USB_PRODUCT` |
| 3 | Serial number | eFuse MAC, 12 uppercase hex digits |
| 4 | "Mass Storage" | fixed |
| 5 | "CDC ACM Console" | fixed |

TinyUSB converts UTF-8 to UTF-16LE. Strings are limited to 126 UTF-16 code units; the
build fails with `_Static_assert` if a configured string is longer than 64 characters.

## 5. Class-specific detail

### Mass storage

- Interface class 0x08 (mass storage), subclass 0x06 (SCSI transparent), protocol 0x50
  (bulk-only transport).
- LUN 0 only.
- Inquiry strings: vendor `NIKHIL`, product `ESP32-S3 SD`, revision `1.00`.
- Removable medium bit set; the host must issue `TEST UNIT READY` after media changes.

### CDC-ACM

- Communication interface class 0x02, subclass 0x02, protocol 0x00 (no AT commands).
- Data interface class 0x0A.
- ACM capabilities come from the TinyUSB template; the current value (0x06) advertises
  line-coding and send-break support.
- Notification endpoint carries `SERIAL_STATE` (DCD/DSR) and `RESPONSE_AVAILABLE` only.
- Line coding is accepted and reported by the console but has no effect on the virtual
  baud rate.

## 6. Validation

`tests/host/test_descriptors.py` decodes `tests/host/data/config_descriptor.hex` and
asserts the table above: total length, interface count, endpoint uniqueness, endpoint
types and packet sizes. The device can print the live descriptor with `usb desc`, which
`tools/usb_desc_report.py` turns into the same table for comparison against a real
enumeration.
