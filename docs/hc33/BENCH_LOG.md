# First Heltec bench session

2026-12-19: one connected HT-HC33 V2, US configuration, HaLow antenna attached.
No local test SD card is ready yet; SPYPOINT collection is not being tested.

## Build and host setup

- SDK: `a4b05cecba9dd213b7e291914a030614b03e52ba`.
- PlatformIO environment: `hc33_v2`; Xtensa compiler 12.2.0+20230208.
- BCF: `bcf_HC01_V2_L` (unchanged).
- Link map confirms `bcf_HC01_V2_3V3.mbin.o` from that library, plus Heltec
  HaLow and MM6108 archives. This identifies linked content, not a measured rail.
- Integration fixes: explicitly link Heltec's precompiled radio archives and
  globally define `LWIP_NETIF_LINK_CALLBACK=1` before generated Arduino includes.
- Build passed: 1,522,717 bytes reported flash usage; 48,124 bytes static RAM.
- Vendor macro/enum warnings remain; successful linking is not runtime validation.
- Installed the signed-catalog CP210x driver from Heltec's official tools site.
  Windows assigned COM3 (port may change).
- Python sync test passed; no real media transfer has been performed.

## Read-only hardware identification

`esptool flash_id` successfully communicated with this board:

- ESP32-S3 QFN56 revision v0.2; 40 MHz crystal.
- Physical flash: 16 MB, quad, 3.3 V.
- Reported embedded PSRAM: 8 MB (AP_3v3); runtime initialization not yet checked.

Keep the current 8 MB partition layout for the first test. Physical capacity is
now known for this unit; expanding partitions is a separate change. Detailed
logs and original flash backup belong under ignored `.pio/`.

## Pending physical checks

- Confirm `/media/test.jpg` is readable and investigate reported filesystem capacity.
- Resolve activation persistence, then add a second Heltec as the HaLow peer and verify
  a complete image download and digest. No external HaLow AP is present.

## Upload and first boot: passed

- Saved the original full 16,777,216-byte flash under ignored `.pio/backups/`;
  SHA-256 `79148ff7093733f974e9e113226461d3c87e6dbb7942c37288eea0e09687faad`.
- Normal PlatformIO upload on COM3 succeeded; esptool verified written data.
- Captured startup after reset: detected flash 16,777,216 bytes; runtime PSRAM
  8,388,608 bytes, free PSRAM 8,385,416 bytes.
- SD initialization failed with no prepared card, as expected. Firmware printed
  `SD mount failed; service disabled`. Formatting remained disabled.
- Boot log: ignored `.pio/hc33-first-boot.log`. Build/upload logs are alongside it.
- HaLow is not started when SD mounting fails; association, radio operation,
  file downloads and recovery are still untested. No camera/source media was accessed.
- Private generated US bench credentials are in ignored `config.h`; configure a
  matching second-board bench peer before attempting the network test.

## SD insertion and vendor activation follow-up

- With the user's card inserted, mount succeeded twice across hardware resets:
  physical card 31,266,439,168 bytes; filesystem total 43,646,976 bytes;
  filesystem used 2,490,368 bytes. The large capacity discrepancy is unresolved
  (partition layout or reporting needs checking). No formatting or writes requested.
- Radio initialization stopped at Heltec's license prompt. Retrieved the board's
  legitimate license using its reported chip ID at the official
  [lookup service](https://resource.heltec.cn/search), then applied the documented
  `AT+CDKEY` command. Key and response are kept only in ignored local files.
- Board reported activation and `HaLow LwIP interface initialised`.
- Hardware reset reproduced the license prompt: activation did not persist.
  A similar HC33 report exists in [vendor issue 8](https://github.com/HelTecAutomation/ESP_HaLow/issues/8).
  This needs a supported persistence solution before unattended deployment.
  Reapplying the valid license permits session-level testing; no verification
  checks or vendor license code were modified.
- No HaLow peer exists yet; association and image transfer remain untested.
  Presence/readability of `/media/test.jpg` has not yet been verified.

## Two-board bench follow-up

The following results supersede the no-peer status above:

- Identified second board on COM4: ESP32-S3 revision v0.2, 16 MB flash and
  8 MB PSRAM. Saved its complete 16,777,216-byte original flash under ignored
  `.pio/backups/hc33-cc68c7843390-original-16mb.bin` before upload.
- Built and uploaded `hc33_bench_gateway` on the same HC33 hardware. Activated
  with the second board's own officially issued license. No SD is required for
  this test gateway. Confirmed the second antenna was attached before radio start.
- Gateway boot reports HaLow interface initialized, Wi-Fi hotspot
  `StoneLink-Home-Bench` at 192.168.4.1, and forwarding ready. Passwords remain
  in ignored configuration and `.pio/home-bench-access.txt`.
- User clarified the test image is in the card root. Added read-only root-level
  JPEG/MP4 listing/download support to firmware and sync client, preserving hidden
  file, path traversal and extension restrictions. Extended host tests; Python
  sync test passes. POSIX C++ handler test was updated but not run on this host.
- Uploaded the updated media node on COM3 and reapplied its valid vendor license.
- Media node reports `StoneLink HaLow IP 192.168.50.100`.
- Gateway `STATUS`: `ready=1 stations=1 Wi-Fi=192.168.4.1 camera=192.168.50.100`.
- Gateway `MANIFEST` made a real authenticated HTTP request over HaLow and got
  `HTTP/1.0 200 OK`, `/test.jpg` and the terminating `END` (84 response bytes).
- Complete image download, byte/hash comparison, phone/computer Wi-Fi forwarding,
  interruptions and multi-hop mesh are not yet verified. This is AP/station mode,
  not production mesh or home retention. Activation persistence remains unresolved.

### User-confirmed browser download

After joining the bench Wi-Fi and being directed to download `/test.jpg` at
`http://192.168.50.100/`, the user reported success. This supersedes the pending
browser/download status above: SD media serving through HaLow and the gateway's
ordinary Wi-Fi access passed the initial user test. Client device type, exact
transferred size, independent digest comparison and measured throughput were not
recorded. Multi-hop mesh, home retention, interruption/reboot recovery and license
persistence remain open; this result is not unattended-deployment validation.

See [two-board procedure](GATEWAY_BENCH.md). Detailed build/upload/serial logs and
backups remain ignored local artifacts. Current browser target is the camera's
IP (192.168.50.100), not a home gallery on the gateway's IP.

## Activation diagnosis and partition correction

This supersedes earlier entries describing activation persistence as an
unresolved SDK limitation. The problem was our generic partition-table override.

- Decoded the original partition tables from both complete factory backups.
  Both match the SDK's `variants/HT-HC33/partitions.csv`, including `key_data`.
- Confirmed current license bytes at 0x7d0000..0x7d1fff still match each board's
  own factory backup. No secret bytes were printed or committed.
- Replaced the generic table selection with tracked `partitions/hc33.csv` and
  corrected app-slot upload maximum. Generated table matches both factory table
  binaries exactly for its 3072 bytes.
- Restored only the partition-table sector on COM4 and COM3. Existing applications
  booted without recompilation; neither license region nor SD contents were changed.
- Both hardware-reset captures show HaLow initialization without a license prompt
  or any `AT+CDKEY` input. Camera rejoined at 192.168.50.100; gateway manifest again
  returned HTTP 200, `/test.jpg`, and `END`.
- Camera startup also emitted one transient Morse pageset write/tx error before
  obtaining its address. The subsequent manifest succeeded. This separate radio
  warning remains to be characterized during recovery/soak testing.
- Two Python tests pass, including the new partition-layout regression guard.
- Full removal-of-power test is pending user action.

See [activation explanation](ACTIVATION.md). No vendor license checks were modified.

### Full power-removal confirmation

The user confirmed both boards were without power for about 10 seconds and then
reconnected. No activation command was sent afterward. Windows changed the port
assignment; firmware responses identified the gateway on COM3 (previously COM4),
with the other board on COM7. Do not use historical port numbers as board identity.

- Gateway `STATUS` reported `ready=1 stations=1` and camera 192.168.50.100.
- Gateway `MANIFEST` returned HTTP 200, `/test.jpg`, and `END` after the cold start.
- This supersedes the pending power-removal test and license-persistence concerns
  above: preserving the correct factory partition mapping resolved activation on
  both bench boards. Broader soak testing remains separate; initial browser
  download had already passed before the cold-start test.
