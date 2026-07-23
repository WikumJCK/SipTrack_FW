# Changelog

Every significant decision gets ~3 lines including the *rationale* (README §8).
Calibration constants must note the hardware they were measured on.

## Unreleased (proto-v0.1 bring-up)

### Stage 0 — Blank slate (2026-07-24)
- Serial-counter sketch flashed; board holds USB enumeration and prints a 1 Hz counter.
- **Decision:** stages selected via per-env `-D STAGE=n` build flags (not a single
  `#define` edit) so any stage is re-runnable with `pio run -e stageN`. Rationale: keeps
  one codebase while making stage switching a command, not a file edit.
- **Note:** ESP32-C3 HWCDC serial must be read with `pio device monitor`; raw serial
  opens see no data until the CDC handshake completes.

### Scaffold (2026-07-24)
- Set up `platformio.ini`, `config.h` (single source of truth for pins/thresholds), and
  the `src/{drivers,sensing,logic,io,power}` skeleton per README §4.
- **Decision:** PlatformIO Core installed via pip and driven as `python -m platformio`.
- **Decision:** LED tunables written for an array (COUNT=1) so a v2 ring is a config bump.
