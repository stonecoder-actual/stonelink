# StoneLink · HT-HC33 V2

Each node is one Heltec HT-HC33 V2 with its own microSD card. Wi-Fi HaLow
(802.11ah) is the only network transport. Nodes join an existing HaLow access
point. A computer on its routed or bridged LAN can browse, download or pull
media from each node. No second ESP32 or serial bridge is required.

**Bench prototype.** The default PlatformIO target is now `hc33_v2`.
[Setup, sources and bench checks](docs/hc33/README.md) cover the required
Heltec framework, credentials and SD layout. Use an isolated, trusted network.
The node serves existing JPEG and MP4 files read-only. It does not yet collect
new files from SPYPOINT USB or capture from the onboard camera.

[Heltec reference library](references/README.md) contains the supplied datasheet,
official hardware documents, source URLs and integrity records.
[Research findings and unresolved hardware questions](docs/hc33/REFERENCE_REVIEW.md)
track revision differences, BCF choices, pin conflicts and flash-size discrepancies.

The [previous USB collector](LEGACY_COLLECTOR.md), its ESP-IDF sources in
`src/`, and `platformio.legacy.ini` are retained for porting and regression tests.
Never flash that 16 MB image on the HC33 V2. Its power, USB, archive and soak
instructions apply only to the retired board.
