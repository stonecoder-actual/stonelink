# HT-HC33 V2 node reference

See [first bench session](BENCH_LOG.md) for the verified build, USB driver and
physical flash identification. SD mounting has passed; image delivery and radio
recovery still require live tests.

With no separate HaLow AP, use the [two-board bench gateway guide](GATEWAY_BENCH.md).
It adds an AP/station test on the same hardware; it does not implement mesh or home retention.

This is the existing station-only prototype's bench guide. The product target
is [camera/repeater/home roles](../PRODUCT.md), with a HaLow mesh and ordinary
Wi-Fi user access at home. Those roles and source cleanup are not implemented yet.

See the [reference library](../../references/README.md) for local hardware
documents and byte identities, and the [2026-12-19 research review](REFERENCE_REVIEW.md)
for SDK findings, BCF formats and unresolved revision differences. The SDK's
8 MB flash configuration is not a verified physical flash-capacity measurement.

## Official sources and revision boundaries

* [Heltec product page](https://heltec.org/project/ht-hc33/) and
  [wiki source with illustrations](https://github.com/HelTecAutomation/HeltecWiKi/tree/bedc87f39c101b168c24239be3322f37cd487f1f/docs/devices/wifi-halow/ht-hc33).
  The [overview](heltec/ht-hc33.md), [quick start](heltec/usage-guide.md)
  and six referenced images are offline snapshots from that commit, under
  [Heltec's GPLv3 license](heltec/COPYING). The text is Docusaurus source.
  The quick start mixes HC32 and HC33 references. Its installation photo
  actually shows an HC32. Do not infer V2 wiring from it.
* [Local datasheet Rev 1.0.0](../../references/HT-HC33_Datasheet_Rev.1.0.0.pdf)
  and [local schematic V1.0.0](../../references/heltec/HT-HC33_Schematic_V1.0.0.PDF)
  are available with the [pin map and camera sheets](../../references/README.md).
  The official schematic directory is `Schematic_Diagram` (case-sensitive).
  Earlier proxy failures are superseded by successful retrieval on 2026-12-19.
  Neither general HC33 document establishes V2 board routing.
* [V2 3.3 V BCF](https://resource.heltec.cn/download/HT-HC01_V2/BCF/driver_1_15_3/3.3V)
  and [V2 5 V BCF](https://resource.heltec.cn/download/HT-HC01_V2/BCF/driver_1_15_3/5V)
  are separate vendor board configuration directories. Keep the V2 SDK default
  `bcf_HC01_V2_L`. Do not infer radio supply from the USB voltage or substitute
  the original HC33 binary. Confirm hardware revision and radio supply with Heltec.
* [ESP_HaLow framework and installation guides](https://github.com/HelTecAutomation/ESP_HaLow/tree/a4b05cecba9dd213b7e291914a030614b03e52ba),
  [board definitions](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/boards.txt),
  [variant pins](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/variants/HT-HC33/pins_arduino.h),
  [SD example](https://github.com/HelTecAutomation/ESP_HaLow/tree/a4b05cecba9dd213b7e291914a030614b03e52ba/libraries/wifi-halow/examples/As_VideoWebServer),
  [radio examples and regional channel tables](https://github.com/HelTecAutomation/ESP_HaLow/tree/a4b05cecba9dd213b7e291914a030614b03e52ba/libraries/wifi-halow/examples).
  [Third-party PlatformIO integration precedent](https://github.com/ontheview/mammotion-rc/blob/29d50e1638ac1f35a8d2d96408511b87c2e8c9b8/firmware/platformio.ini)
  informs the toolchain choice only.

| Resource | SDK assignment or restriction |
| --- | --- |
| ESP32-S3, 8 MB flash | HT-HC33(V2), shared HT-HC33 variant, OPI PSRAM menu |
| HaLow | SPI SCK 4, MOSI 3, MISO 5, CS 2, IRQ 6, busy 7, reset 8, wake 9 |
| microSD | Heltec example HSPI CLK 15, MISO 16, MOSI 11, CS 10. Verify on V2. No automatic formatting. |
| Camera | PCLK 21 overlaps legacy power output. Camera data/sync 38–40 overlap legacy SDMMC. PWDN 20 overlaps native USB D+. |
| USB | CP2102 programming UART does not establish a USB host connection. Confirm GPIO19/20 exposure, camera isolation and controlled 5 V VBUS before attaching the SPYPOINT adapter. |

## Build a bench node

Use the vendor Arduino IDE installation guide for your OS and select
**HT-HC33(V2)**. Open `nodes/StoneLink/StoneLink.ino`. The base HC33 variant
has the same pin macro, so check the V2 selection explicitly. The alternative
PlatformIO build uses the same sketch, vendor core and SDK. From the repo root:

```sh
git clone https://github.com/HelTecAutomation/ESP_HaLow.git vendor/ESP_HaLow
git -C vendor/ESP_HaLow checkout a4b05cecba9dd213b7e291914a030614b03e52ba
git -C vendor/ESP_HaLow submodule update --init --recursive
```

PlatformIO installs the compiler/tools when first building. The pinned SDK already
contains its matching precompiled libraries; the vendor `tools/get.py` downloader
is for the manual Arduino IDE toolchain and is not needed for this PlatformIO path.

Copy `nodes/StoneLink/config.example.h` to ignored sibling `config.h`.
Set the lawful local region, HaLow AP SSID and SAE password. Generate separate
download credentials per node with Python 3 and store the password securely.

```sh
python -c "import base64,secrets; p=secrets.token_urlsafe(24); print('Password',p); print('SL_BASIC',base64.b64encode(('stone:'+p).encode()).decode())"

```

Put the printed SL_BASIC value in the corresponding quoted macro **before**
building with `pio run -e hc33_v2`. In VS Code, rebuild the PlatformIO IntelliSense index to regenerate machine-local settings. The file and firmware contain recoverable secrets. Keep both private.
Check the verbose link command for `bcf_HC01_V2_L` and use the HC33-specific
8 MB partition layout before uploading, including `key_data`; generic
`default_8MB.csv` causes repeated activation prompts. See [activation diagnosis](ACTIVATION.md).
Build, upload, runtime PSRAM, SD mount, two-board HaLow access and a user-confirmed
browser download have passed. Automatic activation and reconnection passed a full
power cycle after the partition correction. Multi-hop and field reliability are
not yet validated (see bench log).
Do not erase factory data. Use the vendor IDE if the experimental PlatformIO
package integration fails.

## Browser and server access

1. With power off, insert a backed-up FAT32 test card with `/media/test.jpg`.
   Attach the correct antenna before powering up. Boot and monitor at 115200.
   A failed mount disables service. Check the DHCP lease or serial output.
2. Allow TCP 80 from the trusted computer to the node through the HaLow AP.
   A regular Wi-Fi or Ethernet computer can use the AP's LAN side if routing
   and client isolation permit. The node runs as a station only.
3. Open `http://NODE_IP/` and sign in as `stone` with the generated password.
   HTTP Basic is plaintext at the application layer. Restrict to an isolated
   trusted LAN. Never expose this service to the internet.
4. For bulk pulls, set the computer's `STONELINK_PASSWORD` environment variable
   to that node's password and run `python tools/halow_sync.py NODE_IP ./node01`
   with Python 3.11+ and a fresh private folder on a hard-link capable disk.
   Use a different folder and DHCP reservation per node. Rerun to retry.
   Only one connection is serviced at a time.

The manifest lists JPEG/MP4 files directly in the SD root, flat `/media/` files and existing
`/stonelink/ESP-<12 hex>/captures/<64 hex>/` files. Use ASCII letters, digits,
underscores, periods and hyphens in filenames. Hidden files, queue records,
staging files and non-JPEG/MP4 paths are excluded. The sync tool verifies
embedded SHA-256 suffixes when present, checks byte counts, refuses local
conflicts and preserves the card. Plain filenames have no source digest.
Downloads do not change legacy HD queue records.

## Validation

See [current verification commands and limits](../TESTING.md). Historical
collector tests are isolated under `archive/usb-collector` and are not Heltec tests.

Run from the repository root:

```sh
g++ -std=c++17 -Itests/hc33 tests/hc33_test.cpp -o /tmp/hc33 && /tmp/hc33
python -m unittest discover -s tests
```

The C++ test substitutes radio and SD interfaces. Python uses loopback HTTP.
On real hardware test wrong credentials, direct traversal attempts, large MP4
hashes, AP interruption and reboot recovery. Verify card contents are unchanged.
The old ESP-IDF exFAT override, queue and USB power workflow are outside this
Arduino build. A new capture or USB ingest path remains necessary for unattended
collection.

## Proposed SPYPOINT USB power control

See [board_pins.h](../../nodes/StoneLink/board_pins.h). The ESP32-S3 internal
USB PHY fixes D− to GPIO19 and D+ to GPIO20. Verify both are accessible and
isolate the camera PWDN connection before using USB. Leave the camera disconnected
during bring-up. GPIO1 is a candidate for active-high switch enable because the
SDK's HaLow, camera and SD assignments leave it unused. Confirm it is exposed
and free on the V2 PCB. The general datasheet calls GPIO1 ADC_IN; review the
battery detection circuit and confirm it is safe before assigning an output.
GPIO19 also has LED/RGB references in the vendor sources. The sketch leaves
these pins untouched.

A USB bus reset leaves VBUS energized. For unattended recovery reserve a
3.3 V logic-compatible high-side 5 V USB load switch with reverse-current
blocking when off, appropriate current rating and a default-off enable pull-down.
Keep ground common. Never feed VBUS from a GPIO. The previous adapter tests
reported about 2.98 V on camera-powered VBUS. Verify isolation and off-state
voltage before applying external power with the camera attached. Removing external
5 V may leave the adapter powered. Release the filesystem before switching.
