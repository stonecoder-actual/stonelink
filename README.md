# StoneLink

StoneLink replaces the SPYPOINT Cell-Link's cellular path with a HaLow mesh.
The same Heltec HT-HC33 V2 hardware can be configured as a camera node, repeater
or home node. Camera nodes periodically copy images from the SPYPOINT
SD-to-Micro-USB adapter to local microSD, verify them and safely remove the source
images. Repeaters extend the network; the home node provides ordinary Wi-Fi
access through its own hotspot or household Wi-Fi to a webpage for browsing,
downloading, sharing and deleting images. Home automatically retains image
copies on its own SD so already-synced images remain available offline.
These are product requirements, not implemented prototype capabilities.

See [confirmed requirements and open decisions](docs/PRODUCT.md).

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
inter-node traffic uses HaLow; the home node uses ordinary Wi-Fi for user access.
Bluetooth may be considered later. LoRa and cellular are outside the project
direction. `main` is the canonical branch.

## Project map

| Location | Purpose |
| --- | --- |
| `nodes/StoneLink/` | Active sketch, media paths, board pins and configuration template |
| `platformio.ini` | Heltec environments: media node `hc33_v2` and two-board bench gateway `hc33_bench_gateway` |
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
