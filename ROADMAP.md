# StoneLink roadmap

## Fixed direction

One Heltec HT-HC33 V2 with microSD per node. Wi-Fi HaLow carries all current
wireless traffic through an existing access point. Bluetooth is a future option.
No LoRa, separate radio bridge or retired ESP32-S3 board target is planned.

## Current baseline

- Implemented: read-only SD-backed JPEG/MP4 listing and downloads, node access
  credentials, computer pull client with conflict protection and optional
  filename-digest verification, host tests and reviewed hardware references.
- Not yet established: a verified Heltec firmware build and physical SD/HaLow
  bench results. Host tests do not substitute for these.
- Not integrated: USB collection, onboard-camera capture, receive-first archive
  processing, HD requests, unattended scheduling or source cleanup.

## 1. Reproducible Heltec bring-up

Install the pinned SDK/toolchain, configure one node and verify a real build.
Record board/radio revision, band, flash and PSRAM detection, selected BCF library,
SD mount and HaLow association. Resolve the flash-capacity discrepancy before
changing partitions. Exit: one node boots and serves a known test card.

## 2. Reliable media delivery

Transfer a real JPEG and large MP4 to a computer and compare lengths and hashes.
Exercise wrong credentials, malformed requests, SD errors, stalled clients,
AP loss, interruption and reboot. Improve diagnostics/recovery from the results.
Decide when byte-range resume, richer manifests and automated pulls are needed.
Exit: repeatable transfers and documented recovery on actual hardware.

## 3. Confirm the acquisition path

The SPYPOINT USB collector remains a candidate source workflow; onboard-camera
capture is a separate option. Confirm the intended source with the user before
implementing acquisition. For USB resolve GPIO19/20 circuits, camera isolation,
controlled VBUS and a safe enable pin. GPIO1 is not proven free.
Exit: safely retrieve one newly created file onto the Heltec SD.

## 4. Integrate durable collection

Port useful receive-first behavior from the archive: durable inbox/receipts,
source release before local processing, readback verification, metadata,
deduplication, naming and restart recovery. Keep source access read-only.
Coordinate serving and collection to prevent renames or writes during downloads.
Exit: interrupted collection recovers without publishing incomplete assets or
changing source media.

## 5. Autonomous operation and field validation

Agree collection cadence and computer destination, then add bounded retries,
scheduled pulls, health reporting and storage-capacity behavior. Test repeated
captures, outages, restarts, low space and real power consumption before
unattended deployment. HD requests and delivery acknowledgment need an explicit
protocol before connecting historical queue semantics.

## Deferred decisions

Bluetooth, a richer browser, fleet management and source deletion are outside
the next milestone. Deletion needs a separate ownership, durability and
acknowledgment design. Old four-times-daily, LoRa-preview and separate Wi-Fi
original-delivery plans are historical, not current requirements.
