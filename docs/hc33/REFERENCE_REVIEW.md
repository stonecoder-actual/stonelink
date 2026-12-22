# HC33 reference review

Reviewed 2026-12-19. This is a source comparison and bring-up checklist, not a
hardware test result. [Reference library and integrity manifest](../../references/README.md).

## Hardware evidence and unresolved differences

The supplied Rev.1.0.0 datasheet has 17 pages. Page 2 dates its revision
2024-10-16; running footers say May 2023. Its contents and final resource links
also contain HC32 references. Treat these as editorial inconsistencies, not proof
that the physical board is HC32. The document names the original HT-HC01 radio.
It is not an explicit V2 schematic or datasheet.

| Topic | Evidence | StoneLink consequence |
| --- | --- | --- |
| Flash | Datasheet p10 says 16 MB; pinned SDK `boards.txt` sets V2 flash and partitions to 8 MB | Preserve current 8 MB build; read actual flash identity/capacity before expanding partitions |
| PSRAM | Datasheet p10 says 8 MB; SDK offers OPI PSRAM; StoneLink selects `qio_opi` | Confirm PSRAM detection and stability at boot |
| SD | Datasheet p8 maps CLK15, MISO16, MOSI11, CS10 | Matches `board_pins.h`; verify V2 mount/read before writes; legacy SDMMC38/39/40 does not apply |
| GPIO19 | Datasheet p8 labels USB_N and LED; SDK variant declares RGB19 | USB D- has a possible board load; inspect schematic and actual V2 routing |
| GPIO20 | Datasheet p8 labels USB_P/ADC_Ctrl; SDK uses camera PWDN20 | Resolve board circuits and camera isolation before native USB host work |
| GPIO1 | Datasheet p9 labels ADC_IN; SDK analog A0=1 | Existing candidate VBUS enable is not proven free; inspect battery-sense circuit (p12) and V2 routing before driving |
| Camera | SDK PCLK21, VSYNC40, HREF39, Y9=38; datasheet p9 labels ResetB41 while SDK camera reset is -1 | Camera overlaps retired board assignments; use complete revision-specific map, not isolated pin assumptions |
| Battery | Datasheet p10 gives 3.4-4.2 V, p13 typical 3.7 V | Do not derive minimum battery voltage or regulator capability from marketing alone |
| RF | Datasheet p11 gives 902-928 MHz and 1/2/4/8 MHz bandwidths; p14 has original radio power tables | Confirm purchased band, antenna and applicable channel table; do not apply original power figures to V2 |

The [current product page](https://heltec.org/project/ht-hc33/) identifies V2,
HT-HC01_V2/MM6108Q and OV3660 options. It differs from older documents on
battery range, temperature and header pitch, and lists 16 MB flash. Its stated
short-range TCP peak is 6.5 Mbps, separate from the older 32 Mbps headline.
Use measured file-transfer rates for sizing collection windows. No range,
throughput or power-consumption claim has been validated by StoneLink.

Local schematic `HT-HC33_Schematic_V1.0.0.PDF` and `hc33_pinmap.jpg` came from
the resource directory's exact, case-sensitive `Schematic_Diagram` and `Pin_Map`
paths. Earlier documentation used `Schematic_diagram`; that link is corrected.
These filenames still do not establish a V2 board revision. Camera sheets
`OV3660-21MM-65.pdf` and `OV3660-21MM-M7120.pdf` describe specific camera
assemblies; do not assume either matches the camera installed on our board.

## BCF selection record

Inspected the user's original binary and both voltage directories. Each V2
directory contains a `.bin` and `.mbin`; retain the format distinction. The
manifest records exact download URLs and byte hashes for all five supplied-family
files plus the newly discovered `HT-HC33/HC33_BCF/hc33_bcf.bin`.

| Artifact | Size | Finding |
| --- | ---: | --- |
| Original `bcf_HC01.bin` | 1150 | Original module reference, not a V2 substitution |
| V2 `bcf_HC01_V2_3V3.bin` | 1170 | 3.3 V directory; compatibility unconfirmed |
| V2 `bcf_HC01_V2_3V3.mbin` | 376 | Distinct format; no interchangeability assumed |
| V2 `bcf_HC01_V2_5V.bin` | 1170 | 5 V directory; compatibility unconfirmed |
| V2 `bcf_HC01_V2_5V.mbin` | 376 | Distinct format; no interchangeability assumed |
| `hc33_bcf.bin` | 1150 | Byte-identical SHA-256 to original `bcf_HC01.bin` at review time |

The pinned SDK selects `bcf_mf08551` for original HC33 and
`bcf_HC01_V2_L` for HC33 V2. StoneLink explicitly links the V2 library.
None of the download filenames proves equivalence to that library. USB input
voltage does not identify the radio supply voltage. Obtain a board-specific BCF
recommendation from Heltec, including format and driver compatibility, before
substitution. No BCF changes were made.

## SDK sources for ongoing work

All links below use the project's reviewed SDK commit, not mutable `main`:

- [Board definitions](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/boards.txt): HC33 and V2 variants, flash, PSRAM and BCF selection.
- [Variant pins](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/variants/HT-HC33/pins_arduino.h): active HaLow macros are reset8/wake9; earlier reset9/wake8 block is commented out. Generic SDA5/SCL6 overlaps HaLow; default SPI pins are not the SD mapping.
- [Platform recipes](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/platform.txt): link/library integration; compare when debugging PlatformIO.
- [Windows install](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/InstallGuide/windows.md): manual install, submodules, tool download and CP2102. Text mixes `esp_halow`, `esp_halow_` and `esp32` directories; use the actual clone location consistently. Preserve our pinned checkout rather than blindly following `git pull`.
- [HaLow API](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/libraries/wifi-halow/src/HaLow.h): include-order requirement for lwIP layout; inspect actual APIs before adapting examples.
- [Examples](https://github.com/HelTecAutomation/ESP_HaLow/tree/a4b05cecba9dd213b7e291914a030614b03e52ba/libraries/wifi-halow/examples): HalowSTA for association; As_VideoWebServer for SD/camera integration; iperf/iperf_cmd for bench throughput; scan for discovery; AP/NAPT/mesh are separate topologies from StoneLink's station design.
- [Regional channel table](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/libraries/wifi-halow/examples/HalowAP/REGION_BW_CHANNEL_REF.h): choose matching region/band/channel settings on node and AP; table contents are not independent regulatory approval.
- [Licenses](https://github.com/HelTecAutomation/ESP_HaLow/tree/a4b05cecba9dd213b7e291914a030614b03e52ba/LICENSES): review alongside component headers and precompiled library terms.

## Evidence needed before field deployment

1. Record photos of PCB revision, radio/module label, purchased band and camera, plus actual flash/PSRAM identification.
2. Obtain a matching V2 schematic/pin map and vendor confirmation of radio rail, BCF and GPIO1/19/20 circuits. Do not assume GPIO1 is spare.
3. Record SDK/toolchain versions, selected BCF library, serial boot log and SD mount result. Keep secrets out of committed logs.
4. Run the existing node bench checks: credentials, file sizes/hashes, interrupted transfer, restart, and unchanged SD contents. Measure throughput on the actual AP path.
5. Validate native USB wiring, isolation and external power switching separately before porting the legacy collector. Current firmware serves existing files; collection is unfinished.

## Product direction update

### Factory partition discovery

The later [activation diagnosis](ACTIVATION.md) supersedes using the generic
`default_8MB.csv` as the HC33 partition layout. The pinned SDK's
`variants/HT-HC33/partitions.csv` contains factory license/user regions absent
from the generic table. Both boards' original backups match that variant table.
The tracked `partitions/hc33.csv` must be preserved for future builds/uploads.
Both bench boards physically report 16 MB flash; the vendor partition layout
uses its first 8 MB. Cold-start activation now passes with this mapping.

The confirmed [product requirements](../PRODUCT.md) select SPYPOINT USB
acquisition and configurable camera/repeater/home roles. Mesh and home-node
ordinary Wi-Fi access are now required; the station-only sketch remains a bench
prototype. The [SDK overview](https://github.com/HelTecAutomation/ESP_HaLow)
documents 802.11s gateway/point modes and Wi-Fi/mesh examples. That is vendor
capability evidence, not a verified StoneLink multi-hop implementation. Verify
actual peer limits in the pinned implementation and test concurrent radio modes,
routing recovery and multiple hops; do not treat a peer limit as a whole-mesh
node or hop guarantee.

Research closed the missing-document access gap. It did not resolve these physical
board questions; do not mark them complete based on general vendor documents.
