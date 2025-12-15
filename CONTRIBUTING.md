# Contributing

Thanks for taking an interest in this project. The guidelines below keep the
firmware, tests and documentation consistent.

## Development workflow

1. Create a topic branch from `main`:
   `git switch -c feature/<short-name>` or `fix/<short-name>`.
2. Make focused commits using [Conventional Commits](https://www.conventionalcommits.org/):
   `feat(msc): flush cache on START STOP UNIT`.
3. Format C sources with the repository `.clang-format`:
   `clang-format -i main/**/*.c main/**/*.h components/core/**/*.c components/core/**/*.h`.
4. Run the host test suite: `./scripts/host-tests.ps1` (or `make -C tests/host run`).
5. Build the firmware: `idf.py set-target esp32s3 && idf.py build`.
6. Open a pull request; CI must be green before merge.

## Coding standards

- C11, four-space indentation, 100-column soft limit.
- Public functions are prefixed by their module (`usb_cdc_*`, `sd_card_*`, `fat32_*`).
- No blocking calls inside TinyUSB callbacks other than bounded SD I/O; long work is
  delegated to FreeRTOS tasks.
- Every externally visible behaviour gets a line in `docs/protocol.md` or the README.
- Errors are reported with `esp_err_t`; log at most once per failure site and include the
  card/LBA context where applicable.

## Commit hygiene

- One logical change per commit; keep firmware changes separate from formatting.
- Reference the ADR or issue number in the body when a design decision is involved.
- Update `CHANGELOG.md` under `## [Unreleased]` for user-visible changes.

## Pull request checklist

- [ ] Host unit tests pass.
- [ ] `idf.py build` succeeds for `esp32s3` with the default configuration.
- [ ] Descriptor changes are reflected in `docs/descriptors.md`.
- [ ] No new compiler warnings with `-Wall -Wextra`.
- [ ] Documentation updated where behaviour changed.

## Reporting security issues

Please follow [SECURITY.md](SECURITY.md) instead of opening a public issue.
