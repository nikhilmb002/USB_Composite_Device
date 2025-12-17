# ADR-0003: Write-back sector cache with fail-safe flush

- **Status:** accepted
- **Date:** 2025-12-18
- **Deciders:** firmware maintainer

## Context

Hosts issue READ(10)/WRITE(10) transfers in sizes that do not match SD card erase
blocks or the device's DMA capabilities. A cache can coalesce them and hide SD latency,
but an unsaved cache on eject, cable pull or card removal loses host data.

## Decision

Implement a small, single-window write-back cache (default 8 sectors / 4 KiB) inside
`usb_msc` with these rules:

1. Cache is a contiguous, LBA-aligned window.
2. Dirty data is flushed on window eviction, `WRITE(10)` completion,
   `SYNCHRONIZE CACHE(10)`, `START STOP UNIT` eject, USB unmount, media removal and
   250 ms of idle time.
3. A failed flush latches `MEDIUM ERROR`, switches the LUN to read-only and is reported
   through `msc status`; the cache is never silently discarded.
4. Writes arrive only from the TinyUSB task, so a mutex (not a queue) is sufficient.
   Console raw reads take the same mutex and flush before bypassing the cache.

## Consequences

- Worst-case exposure is one host transfer (typically <= 64 KiB, cache-window bounded)
  plus 250 ms; eject and unmount paths reduce it to zero.
- Read-modify-write for sub-sector writes is correct because the window is loaded
  before modification.
- Throughput benefits are modest at Full-Speed, but correctness and coalescing improve.
- Cache size is a Kconfig knob; making it very large increases data-at-risk and RAM
  use, so the range is capped at 64 sectors.

## Alternatives rejected

- **Write-through**: simpler, but a 512-byte host write becomes a synchronous SD
  program operation, which is slow and wears the card.
- **No cache**: breaks unaligned console reads and increases write amplification.
- **Full disk cache**: needs far more RAM than the ESP32-S3 can spare and does not
  improve the Full-Speed bottleneck.
