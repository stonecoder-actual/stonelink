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

- With power disconnected, insert a FAT32 test card with `/media/test.jpg`.
- Verify mount/capacity, then add a second Heltec as the HaLow peer and verify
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
