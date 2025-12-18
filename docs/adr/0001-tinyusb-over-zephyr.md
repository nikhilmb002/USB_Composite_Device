# ADR-0001: TinyUSB on ESP-IDF instead of the Zephyr USB stack

- **Status:** accepted
- **Date:** 2025-12-17
- **Deciders:** firmware maintainer

## Context

The device must enumerate as a composite CDC-ACM + MSC peripheral on an ESP32-S3. Two
mature stacks are available:

1. **TinyUSB** through Espressif's `esp_tinyusb` component on ESP-IDF.
2. The **Zephyr USB device stack** (`usb_device` + `usb_cdc_acm` + `usb_msc`) on
   Zephyr.

Both support composite descriptors, class drivers and Full-Speed operation. The
decision affects build tooling, descriptor control, debugging workflow and long-term
maintenance.

## Decision

Use **ESP-IDF 5.x with TinyUSB**.

## Rationale

- **Descriptor control.** The project must expose a hand-maintained configuration
  descriptor. TinyUSB lets the application supply the full descriptor array directly;
  ESP-IDF passes it through `tinyusb_config_t`. Zephyr generates descriptors from
  devicetree, which is convenient but makes byte-exact custom layouts and endpoint
  numbering less direct.
- **Toolchain.** ESP-IDF is the vendor-supported environment for the ESP32-S3 and
  includes the SDMMC host driver with the exact API used here. Zephyr support for
  ESP32-S3 SDMMC is functional but tracks upstream more slowly.
- **Debuggability.** A single `idf.py build/flash/monitor` loop, plus the ROM USB
  serial/JTAG, shortens bring-up. TinyUSB's class callbacks are small and easy to
  instrument.
- **Ecosystem.** `esp_tinyusb` is a first-party managed component with a stable
  descriptor/install API and is used by Espressif's own examples.
- **Portability of logic.** All reusable parsing, line editing and filesystem code is
  kept ESP-IDF-free in `components/core`, so a future port to Zephyr (or to a host
  simulation) does not lose the tested logic.

## Consequences

- Vendor lock-in to ESP-IDF for the firmware target. Mitigated by the portable core.
- `CFG_TUD_*` class enablement is driven by `esp_tinyusb` Kconfig options rather than a
  project-local `tinyusb_config.h`; this is documented in `docs/build-and-flash.md`.
- The TinyUSB version is pinned through `main/idf_component.yml` to a 1.x release to
  keep the descriptor installation API stable.
- Zephyr remains a viable target for the core modules, which have no IDF includes.

## Alternatives rejected

- **Zephyr**: stronger device-tree abstraction and a clean USB device stack, but less
  direct descriptor control and a heavier toolchain for a single-purpose peripheral.
- **ESP-IDF USB Host stack**: not applicable; the ESP32-S3 must be the device.
- **Composite via a vendor SDK**: adds a binary dependency for no functional gain.
