# StoneLink roadmap

## Fixed direction

Replace the SPYPOINT Cell-Link using one configurable Heltec HT-HC33 V2 product
with camera, repeater and home roles. HaLow connects nodes across multiple hops;
the home node provides ordinary Wi-Fi browser access in hotspot and household-router
modes, and automatically retains image copies on its own SD. Bluetooth is a future
option. No cellular, LoRa or retired board target is planned.
The [confirmed product requirements](docs/PRODUCT.md) govern this roadmap.

## Current baseline

- Implemented: read-only SD-backed JPEG/MP4 listing and downloads, node access
  credentials, computer pull client with conflict protection and optional
  filename-digest verification, host tests and reviewed hardware references.
- Firmware build now passes; read-only chip identification detects 16 MB flash
  and 8 MB embedded PSRAM on the first board. See the
  [bench log](docs/hc33/BENCH_LOG.md). SD mount, two-board HaLow association,
  DHCP and an authenticated `/test.jpg` manifest have passed. The user confirmed
  browser download through the gateway Wi-Fi. Independent digest comparison,
  multi-hop mesh and recovery remain unverified.
- Not integrated: USB collection, mesh roles, home Wi-Fi/web gallery, durable
  archive processing, unattended scheduling or verified source cleanup.
- Onboard-camera capture is not the selected source. The media prototype joins
  the second Heltec's bench HaLow AP; production mesh is not implemented yet.

## 1. Reproducible Heltec bring-up

Install the pinned SDK/toolchain, configure one node and verify a real build.
Record board/radio revision, band, flash and PSRAM detection, selected BCF library,
SD mount and HaLow association. Resolve the flash-capacity discrepancy before
changing partitions. Exit: one node boots and serves a known test card.

## 2. Prove the network architecture

Bring up home and camera mesh roles, then force traffic through a repeater by
removing the direct path. Extend to multiple repeaters and verify routes, node
identity, reconnects and continued operation after loss/replacement of a relay.
Demonstrate concurrent ordinary Wi-Fi browser access on home and HaLow forwarding.
Validate both home hotspot and household-router access modes; define mode
selection/fallback. Automatic durable home replication is required. Exit: a browser at home reaches
a camera node through actual intermediate hops with documented recovery.

## 3. Reliable media delivery

Transfer a real JPEG and large MP4 to a computer and compare lengths and hashes.
Exercise wrong credentials, malformed requests, SD errors, stalled clients,
AP loss, interruption and reboot. Improve diagnostics/recovery from the results.
Decide when byte-range resume, richer manifests and automated pulls are needed.
Exit: repeatable transfers and documented recovery on actual hardware.

## 4. USB adapter acquisition

The source is the trail camera through the SPYPOINT SD-to-Micro-USB adapter.
Resolve GPIO19/20 circuits, controlled VBUS, camera isolation and a safe enable
pin; GPIO1 is not proven free. Port USB-host acquisition and demonstrate retrieval
of a newly captured image, first read-only. Exit: repeatable safe acquisition on
Heltec while the adapter remains installed in the camera.

## 5. Durable collection and verified source removal

Port useful receive-first behavior from the archive: durable inbox/receipts,
source release before local processing, readback verification, metadata,
deduplication, naming and restart recovery. Begin with source read-only, then
implement scoped source cleanup after durable local verification and commit.
Resolve exclusive ownership and reused source filenames before permitting writes.
Coordinate serving and collection to prevent renames or writes during downloads.
Exit: repeated periodic copy/verify/remove cycles recover from interruption
without deleting an unarchived or newer source image. Local collection continues
through mesh outages; a full destination leaves source images intact.

## 6. Home gallery and image actions

Provide a unified camera-node gallery at home with node reachability, previews,
download/copy and browser share/export. Add authenticated deliberate deletion,
with stable asset identities and defined replica/offline semantics. Implement
automatic full-image replication to home SD, with verified publication, retry,
deduplication and visible storage/backlog status. An unreachable node must not
produce a false remote-action success. Exit: users can browse retained images
while camera nodes are offline and manage images from multiple nodes through
either home Wi-Fi access mode. Home sync does not implicitly delete camera copies.

## 7. Autonomous operation and field validation

Agree collection cadence and retention, then add bounded retries, health reporting
and storage-capacity behavior. Test repeated
captures, outages, restarts, low space and real power consumption before
unattended deployment. HD requests and delivery acknowledgment need an explicit
protocol before connecting historical queue semantics.

## Deferred decisions

Bluetooth, internet/cloud sharing and fleet administration remain future options.
The home webpage and safe source removal are required product capabilities.
Cadence, video policy, storage retention and user-delete scope remain open.
Old LoRa-preview and separate field Wi-Fi-original delivery plans are historical.
