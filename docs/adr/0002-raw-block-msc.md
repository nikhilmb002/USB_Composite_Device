# ADR-0002: Raw block mass storage, no device-side filesystem mount

- **Status:** accepted
- **Date:** 2025-12-18
- **Deciders:** firmware maintainer

## Context

The mass-storage LUN is backed by an SD card that may contain a FAT32 volume created by
any host. The firmware also offers a console with `ls`, `df` and `cat`. Two designs are
possible:

1. Mount the volume with FatFS on the device and implement MSC on top of file I/O.
2. Export raw sectors to the host and parse FAT32 read-only for console commands.

Mounting a filesystem on both sides is a known corruption hazard: the host caches
directory entries and FAT sectors, while the device's FatFS instance has its own cache.
Without a shared cache-consistency protocol (which MSC does not provide), concurrent
access can destroy the volume.

## Decision

**Raw block access for the LUN; read-only FAT32 parsing for the console.**

- `sd_card_read/write` operate on 512-byte sectors.
- `usb_msc` owns a write-back sector cache and is the only writer while the device is
  configured.
- `core/fat32` reads boot sector, FSInfo and directory clusters through the same
  serialised path but never writes and never caches metadata beyond a single command.
- The console refuses write commands on the volume.

## Consequences

- The host sees a normal removable disk and is free to format it with any filesystem.
  Console `ls`/`df`/`cat` only work on FAT32; other filesystems report "unsupported".
- No double-cache coherency problem, no mount/unmount dance when the host ejects.
- The device cannot create or modify files; this is intentional for a storage bridge.
- Directory traversal is limited to the root directory, which keeps the parser small
  and auditable. Nested paths are rejected with a clear message.
- If write support on the device ever becomes a requirement, a single-writer protocol
  (host must eject first) can be added without changing the USB descriptor.

## Alternatives rejected

- **FatFS on device with MSC `removable` semantics**: requires the host to unmount
  before device access, otherwise data loss. Cannot be enforced from the device.
- **File-backed LUN (FAT image in RAM/flash)**: no host-visible SD card, limited
  capacity, and a second copy of the data to keep in sync.
- **Expose SD as a custom vendor class**: loses driverless operation on all hosts.
