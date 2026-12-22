# Architecture: product target and prototype

## Product target

```text
Trail camera -> SPYPOINT SD/Micro-USB adapter -> Heltec camera node -> local SD
                                                      |
                                                 HaLow mesh
                                              repeater(s), as needed
                                                      |
                                          Heltec home node -> local SD copies
                                                      |
                                               ordinary Wi-Fi
                                                      |
                                          phone/computer browser
                                     browse, copy, share and delete
```

All three roles use the same board. Multiple camera nodes and multiple repeater
hops are required. Local collection must survive mesh/home outages. Home must
automatically retain verified full-image copies on its own SD for offline browsing.
Its user access supports both a local Wi-Fi hotspot and joining household Wi-Fi;
simultaneous AP+STA operation is not yet specified. These are target capabilities,
not implemented sync or network modes in the current sketch.
See [product requirements](PRODUCT.md) for verified source removal and browser
deletion semantics. The following section describes only the existing code.

## Implemented prototype

```text
Heltec HT-HC33 V2
  microSD -> read-only HTTP server -> HaLow station
                                         |
                                   HaLow access point
                                         |
                                    computer on LAN
                                browser or halow_sync.py
```

`platformio.ini` builds only `nodes/StoneLink`. The firmware mounts SD over SPI,
associates with a configured HaLow AP, and serves one client at a time on TCP 80.
`/` lists download links; `/manifest` lists paths terminated by `END`; permitted
media paths return contents and Content-Length. Credentials come from private
`config.h`. HTTP Basic requires an isolated trusted LAN.

Exposed layouts are flat SD root, flat `/media/` and
`/stonelink/ESP-<12 hex>/captures/<64 hex>/<asset>`. Only nonempty JPEG/MP4 files
with restricted ASCII names are exposed. Stages and private records are excluded.
No collection task currently writes these archives.

The Python client accepts an IPv4 address and destination, validates the manifest,
writes a temporary file, checks length and any filename SHA-256, then publishes
without overwriting conflicts. It is an additive pull: no deletion propagation,
transfer resume or scheduler.

The prototype does not use native USB host, its onboard camera, Bluetooth or ordinary
Wi-Fi networking. A computer may connect to the upstream AP LAN through Ethernet
or Wi-Fi without changing the node's HaLow-only transport.

The target adds mesh roles and home-node Wi-Fi user access. Future ingestion
must coordinate SD reads, writes, renames and verified cleanup. Historical storage
locking and receive-first processing are references, not active services.
See [roadmap](../ROADMAP.md) and [archive](../archive/README.md).
