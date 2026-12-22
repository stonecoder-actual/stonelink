# Heltec activation and factory storage

## What activation does

Heltec's HaLow software checks a board-specific vendor license before starting
the radio. Both bench boards have valid licenses issued by Heltec. The supported
lookup and serial provisioning process is described in
[Heltec's activation guide](https://wiki.heltec.org/docs/devices/general-docs/how_to_use_license)
and the [official lookup](https://resource.heltec.cn/search). The general guide
is written around LoRa products; the HaLow prompt also accepts its documented
`AT+CDKEY` activation command, as verified on these boards.

## Root cause of our repeated prompts

Our initial PlatformIO setup explicitly selected generic `default_8MB.csv`.
That table omits Heltec's `key_data` partition. The SDK also supplies a different
[HC33 variant table](https://github.com/HelTecAutomation/ESP_HaLow/blob/a4b05cecba9dd213b7e291914a030614b03e52ba/variants/HT-HC33/partitions.csv).
With an explicit generic filename, the PlatformIO builder did not select the
variant's table automatically. This was an integration configuration error.

Both original flash backups contain the vendor HC33 layout, including:

| Region | Type/subtype | Offset | Size |
| --- | --- | --- | --- |
| key_data | 0x40 / 0x00 | 0x7d0000 | 0x2000 (8 KiB) |
| user_data | 0x41 / 0x01 | 0x7d2000 | 0x1e000 (120 KiB) |

The generic table described this space as part of SPIFFS. The running bench code
never mounted that flash filesystem, and readback confirmed each board's license
region was still byte-identical to its own original backup. The valid factory
data remained present but was missing from the partition mapping.

## Correction and evidence

- Track the vendor layout explicitly at `partitions/hc33.csv` and select it for
  both HC33 environments. Keep the vendor 8 MB layout within the physical 16 MB
  flash; this correction does not expand flash usage.
- Match the vendor 0x380000 app-slot size in the upload limit.
- Generated table matches the first 3072 bytes of both original factory table
  backups exactly. The SDK table generator validates it.
- Restored only the partition-table sector at 0x8000 on both boards. Application,
  NVS, key_data, user_data and SD contents were not written by this correction.
- Both boards passed hardware reset, initialized HaLow without serial activation,
  reconnected and served an authenticated `/test.jpg` manifest.
- User disconnected all power from both boards for about 10 seconds. After USB
  reconnection, gateway status reported one camera station and the authenticated
  manifest again returned HTTP 200, `/test.jpg` and `END`. No licenses were resent.
  Cold-start activation and reconnection therefore passed this test.
- `tests/test_hc33_layout.py` guards the reserved regions, app slots, overlap,
  upload size and shared environment configuration.

No license verification or radio-library code was changed. No replacement keys
were generated locally. Keep original backups and issued keys private; never
commit the contents of key_data or a full flash backup.

## Future uploads

Build from the corrected `platformio.ini`; do not upload an old cached generic
partition binary manually. Do not erase full flash or format flash filesystems
over factory-reserved regions. Adding OTA or other storage must preserve these
regions. SD removal/deletion behavior is separate from internal flash licensing.

A [similar public report](https://github.com/HelTecAutomation/ESP_HaLow/issues/8)
helped identify the symptom, but it did not establish the cause. The factory
backup comparison and successful layout-only correction establish our result.
