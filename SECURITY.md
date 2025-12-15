# Security policy

## Supported versions

| Version | Supported |
| --- | --- |
| 1.0.x | Yes |
| < 1.0 | No |

## Reporting a vulnerability

This firmware exposes a block device and a serial console over USB. Treat findings
around descriptor parsing, SCSI command handling, buffer bounds, cache coherency and
console command injection as security relevant.

Please **do not** open a public issue. Email `nikhilmb002@gmail.com` with:

- affected version and commit,
- host operating system and USB stack,
- reproduction steps or a minimal script,
- impact assessment.

You can expect an acknowledgement within 72 hours. Confirmed issues are fixed on a
private branch and disclosed in `CHANGELOG.md` together with the release notes.

## Hardening notes

- Mass storage can be forced read-only at build time (`CONFIG_APP_MSC_READ_ONLY`) or
  at runtime through the console (`msc readonly on`).
- The console has no authentication. Do not expose it to untrusted hosts; it is a
  development and field-diagnostic interface.
- The SD card is shared between the USB host and the device console. The console never
  mounts a filesystem; it performs read-only FAT inspection, so it cannot corrupt the
  volume the host is using.
