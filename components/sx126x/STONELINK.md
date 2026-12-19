# Semtech SX126x driver

Upstream: https://github.com/Lora-net/sx126x_driver

Commit: `a10c5dfdf89788c6ac805e9fe98889de44175aa2` (also in UPSTREAM).
The five files in src/ are unmodified upstream sources, downloaded at that exact
commit. Their Clear BSD notices are retained; see LICENSE.txt for redistribution.
The only integration is CMakeLists.txt plus StoneLink's ESP-IDF HAL in
src/lora_radio.c. No upstream sleep/wakeup lifecycle is used by the initial bench;
the idle chip is kept in RC standby. Changing this to sleep requires reviewing
BUSY/NSS wake sequencing and resetting RF-switch controls.

Initial Core1262-HF settings are bench candidates based on manufacturer docs,
not physically validated wiring or radio certification. The 1.7 V TCXO default
matches Waveshare's downloadable RP2040 reference. Two MCU pins drive the module's
external RF switch. Manufacturer references and tests are in RADIO_WEB_TEST.md.
