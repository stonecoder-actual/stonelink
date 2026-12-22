# StoneLink direction

- Only supported board: Heltec HT-HC33 V2. HaLow is the inter-node transport.
  Ordinary Wi-Fi at the home node provides browser access. Bluetooth is a future
  option. Do not introduce LoRa or cellular transport.
- Product: Cell-Link replacement with configurable camera, repeater and home
  roles. The camera source is the SPYPOINT SD-to-Micro-USB adapter, not the
  Heltec onboard camera. Copy, verify durably, then safely remove source images.
  Home supports hotspot and household-Wi-Fi access and automatically retains
  full image copies on its own SD for browsing when camera nodes are offline.
  Source deletion is required but must not bypass the current write barrier
  before scoped identity/ownership and crash-recovery behavior is implemented.
- Read docs/PRODUCT.md, README.md, ROADMAP.md and docs/hc33/README.md first. Active firmware is
  nodes/StoneLink, configured only by platformio.ini. Main is canonical.
- hc33_bench_gateway is an AP/station connectivity test on the same board;
  it is not the production mesh/home role or automatic image replication.
- archive/ is historical porting material, outside active build and root tests.
  Read it only for explicit porting/history work. Its pins, commands, flash
  layouts, build configurations and test results do not apply to Heltec.
  Never restore or upload its retired board target.
- Keep credentials in ignored nodes/StoneLink/config.h. Do not commit SDK
  checkouts, firmware binaries, private logs or generated editor configuration.
- Preserve partitions/hc33.csv and its factory key_data/user_data regions.
  Generic default_8MB.csv omits licensing storage and caused activation failures.
  Never erase whole flash or expose license-backup bytes in commits or logs.
- Follow docs/TESTING.md. Host tests do not prove real SD, radio, USB or power
  operation. Resolve documented GPIO1/19/20 circuit conflicts before new uses.
