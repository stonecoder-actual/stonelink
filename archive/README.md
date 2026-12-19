# Historical porting references

Nothing here is an active board target, deployment guide or verified Heltec
feature. Do not build or upload these configurations. Use the root README and
ROADMAP. This directory is excluded from the active build and root test discovery;
there is intentionally no Python package initializer.

`usb-collector/` retains receive-first ingestion, metadata, naming, SD/HD grouping,
HD queue, scheduling/power policy, host tests, FatFs override and physical
experiment notes from the retired board. Preserve original licenses. All need
an explicit port and fresh validation before use on Heltec. Old GPIO and flash
assumptions are not applicable.

The snapshot is based on collector code shared by Heltec `b50554f` and main's
parent `9542d38`. Reusable `media_access` path/range helpers/test and
`storage_access` locking were retained from main `cda935c` as additional porting
references. Historical build and runner files describe the original collector,
not an integrated build of those additions. Historical links retain their old
context and may refer to paths before the move.

The ordinary Wi-Fi AP server and SX1262/LoRa implementation were not copied;
they remain recoverable in Git history.
