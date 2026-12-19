# StoneLink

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

The **Heltec HT-HC33 V2 is the only supported board**. All current wireless
traffic uses HaLow. Bluetooth may be considered later; LoRa and ordinary Wi-Fi
transport are outside the project direction. `main` is the canonical branch.

## Project map

| Location | Purpose |
| --- | --- |
| `nodes/StoneLink/` | Active sketch, media paths, board pins and configuration template |
| `platformio.ini` | Sole supported environment: `hc33_v2` |
| `tools/halow_sync.py` | Computer-side media pulls (Python 3.11+) |
| `tests/` | Active media server and sync tests |
| `docs/` | Current guides and reviewed vendor wiki snapshot |
| `references/` | Original hardware documents and integrity records |
| `archive/` | Historical collector porting material, excluded from active build/tests |

Start with the [current roadmap](ROADMAP.md), [architecture](docs/ARCHITECTURE.md)
and [verification guide](docs/TESTING.md). The
[cleanup record](docs/REPOSITORY_CLEANUP.md) explains what was retained from old main.
Historical collector instructions are in the [archive](archive/README.md);
their pins, commands, flash layouts and test results do not apply to Heltec.
