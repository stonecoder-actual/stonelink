# Current architecture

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

Exposed layouts are flat `/media/` and
`/stonelink/ESP-<12 hex>/captures/<64 hex>/<asset>`. Only nonempty JPEG/MP4 files
with restricted ASCII names are exposed. Stages and private records are excluded.
No collection task currently writes these archives.

The Python client accepts an IPv4 address and destination, validates the manifest,
writes a temporary file, checks length and any filename SHA-256, then publishes
without overwriting conflicts. It is an additive pull: no deletion propagation,
transfer resume or scheduler.

The node does not use native USB host, its onboard camera, Bluetooth or ordinary
Wi-Fi networking. A computer may connect to the upstream AP LAN through Ethernet
or Wi-Fi without changing the node's HaLow-only transport.

Future ingestion must coordinate SD reads, writes and renames. Historical storage
locking and receive-first processing are references, not active services.
See [roadmap](../ROADMAP.md) and [archive](../archive/README.md).
