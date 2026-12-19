# Heltec reference library

Reviewed 2026-12-19 for the `Heltec` branch. Start with the
[research notes](../docs/hc33/REFERENCE_REVIEW.md), then the
[node setup guide](../docs/hc33/README.md).

## Repository layout

| Location | Purpose |
| --- | --- |
| `HT-HC33_Datasheet_Rev.1.0.0.pdf` | User-supplied, unchanged original datasheet; general HC33, not a V2 routing guarantee |
| `heltec/` | Official schematic, pin map and two camera mechanical sheets, downloaded without modification |
| `manifest.json` | Exact URLs, retrieval/review date, sizes and SHA-256 for local documents and inspected remote artifacts |
| `../docs/hc33/heltec/` | Existing GPLv3 wiki snapshot and images, with COPYING |
| `../docs/hc33/README.md` | StoneLink build and bench procedure |

## Official entry points

- [ESP_HaLow SDK](https://github.com/HelTecAutomation/ESP_HaLow), pinned to `a4b05cecba9dd213b7e291914a030614b03e52ba` in our setup guide. GitHub `main` resolved to that commit during review. Keep toolchain, SDK libraries and BCF integration together.
- [HC33 V2 product page](https://heltec.org/project/ht-hc33/).
- [HC33 resource directory](https://resource.heltec.cn/download/HT-HC33/): datasheet, schematic, pin map, camera sheets and an additional HC33 BCF directory.
- [Wiki source snapshot](https://github.com/HelTecAutomation/HeltecWiKi/tree/bedc87f39c101b168c24239be3322f37cd487f1f/docs/devices/wifi-halow/ht-hc33).
- [Original HC01 BCF supplied by user](https://resource.heltec.cn/download/HT-HC01/BCF/driver_1_15_3/bcf_HC01.bin).
- [HC01 V2 3.3 V BCF directory](https://resource.heltec.cn/download/HT-HC01_V2/BCF/driver_1_15_3/3.3V).
- [HC01 V2 5 V BCF directory](https://resource.heltec.cn/download/HT-HC01_V2/BCF/driver_1_15_3/5V).
- [Additional HC33 BCF directory](https://resource.heltec.cn/download/HT-HC33/HC33_BCF).

BCF binaries were downloaded to ignored scratch storage for size/hash verification,
not installed, executed or flashed. They are recorded as remote-only references.
Directory labels alone do not establish compatibility with the physical board or
the SDK's linked `bcf_HC01_V2_L` library. See the review before choosing one.

## Integrity and maintenance

From the repository root, run `python tools/verify_references.py` (Python 3).
This checks all stored document bytes offline; it does not prove vendor authenticity
or hardware compatibility. The manifest also records inspected remote-only SDK and
BCF artifacts. These are not required to be present locally.

Keep original filenames and record changes as a new reviewed version. Never replace
an existing reference silently. `tools/fetch_hc33_docs.py` remains an optional scratch
download helper; its ignored cache is not the tracked reference library.

## Third-party notices

Hardware documents and images remain Heltec/author material; public download access
does not place them under StoneLink's license. Datasheet page 2 reserves copyright,
restricts commercial copying/distribution and welcomes individual noncommercial
downloads/printing. Preserve that notice and review permissions for redistribution
or commercial use. The wiki snapshot has its own COPYING. SDK files carry their own
licenses; inspect the pinned SDK's LICENSES directory and individual file headers.
BCF redistribution terms were not established, so binaries are linked rather than
committed. No third-party license is broadened by this index.
