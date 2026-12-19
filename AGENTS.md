# StoneLink direction

- Only supported board: Heltec HT-HC33 V2. Only current wireless transport:
  Wi-Fi HaLow (802.11ah). Bluetooth is a future option, not a current task.
  Do not introduce LoRa or ordinary 2.4 GHz Wi-Fi transport.
- Read README.md, ROADMAP.md and docs/hc33/README.md first. Active firmware is
  nodes/StoneLink, configured only by platformio.ini. Main is canonical.
- archive/ is historical porting material, outside active build and root tests.
  Read it only for explicit porting/history work. Its pins, commands, flash
  layouts, build configurations and test results do not apply to Heltec.
  Never restore or upload its retired board target.
- Keep credentials in ignored nodes/StoneLink/config.h. Do not commit SDK
  checkouts, firmware binaries, private logs or generated editor configuration.
- Follow docs/TESTING.md. Host tests do not prove real SD, radio, USB or power
  operation. Resolve documented GPIO1/19/20 circuit conflicts before new uses.
