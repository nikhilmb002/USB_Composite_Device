# USB Composite Device (ESP32-S3)

Firmware for the ESP32-S3 native USB OTG peripheral that enumerates as a **composite
USB 2.0 Full-Speed device**:

- **Mass Storage Class (BOT/SCSI)** backed by a removable SD card
- **CDC-ACM** virtual serial port exposing an interactive maintenance console

The USB stack is [TinyUSB](https://github.com/hathach/tinyusb) via the Espressif
`esp_tinyusb` managed component, running on ESP-IDF.

> **Status:** under active development. See [CHANGELOG.md](CHANGELOG.md) and the
> [architecture notes](docs/architecture.md).

## Planned capabilities

- Hand-maintained device, configuration and string descriptors (Kconfig-customisable
  VID/PID/strings, serial number derived from the factory MAC).
- Bulk-only transport mass storage with write-back sector cache, media-change unit
  attention, write-protect support and clean cache flush on eject/unmount.
- CDC-ACM console with 8 KiB TX / 4 KiB RX stream buffers and back-pressure handling.
- Shell commands for USB, storage, filesystem and diagnostic inspection.
- Host unit tests for the portable logic and hardware-in-the-loop integration tests.

## Repository layout

| Path | Purpose |
| --- | --- |
| `main/` | Firmware application (USB classes, storage, console, LED) |
| `components/core/` | Portable, dependency-free logic with host unit tests |
| `docs/` | Architecture, descriptors, protocol reference, ADRs |
| `tests/host/` | Native unit tests (GCC) |
| `tests/integration/` | pytest hardware-in-the-loop tests |
| `tools/` | Host utilities (descriptor decoder, serial client) |
| `scripts/` | Build / flash / test helpers |

## Author

Nikhil M B — [nikhilmb002@gmail.com](mailto:nikhilmb002@gmail.com)

## License

MIT — see [LICENSE](LICENSE).
