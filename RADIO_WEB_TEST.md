# Radio and local web bench test (0.9.1)

0.9.1 moves SPI/BUSY/RESET to the opposite ESP header at the user's request.
Upload 0.9.1 before using the table below; the 0.9.0 wiring table is superseded.
DIO1 is unnecessary because the driver polls radio IRQ status over SPI. GPIO48
may also feed the onboard RGB LED; using it for radio reset may affect that LED.
Only TXEN/RXEN remain on the GPIO10–18 side. Do not use GPIO35–37 on this N16R8
module: those pins are reserved for octal PSRAM.

Pre-upload software validation of 0.9.0 on 2026-11-27: PlatformIO build passed (1,044,972 application
bytes, 58,472 static RAM bytes). Five host C suites and three logger tests passed;
the embedded JavaScript passed syntax parsing. The built partition binary retains
NVS at 0x9000/0x6000 and uses a 3 MiB factory app. Object relocations, linked
symbols and the linker option confirm the existing disk-write guard integration.
These software checks do not establish physical RF operation or energy use.
The user subsequently uploaded 0.9.0 and confirmed access to the Wi-Fi page.
Reported logs show complete 3,219,570-byte HTTP transfers in 10.292 and 9.350
seconds, and a complete 5,100,591-byte transfer in 15.406 seconds (2648.58 kbps).
These are server-side elapsed times, not independent downloaded-file hash checks.
Physical LoRa testing remains pending. The revised 0.9.1 pinout needs a new upload.

This release adds two independent bench capabilities: a local Wi-Fi archive
browser with real HTTP transfer timing, and a point-to-point SX1262 synthetic
payload benchmark. It does **not** yet receive LoRa media into the gallery,
generate previews, provide a mesh, or deliver the persistent HD request queue.
The receiver verifies benchmark bytes incrementally in RAM and discards them.
Neither capability writes to or deletes from the camera adapter.

## Hardware

The supplied Amazon ASIN B0GX7B9K8L identifies a Waveshare Core1262-HF (SKU20855)
SPI module. Manufacturer references:

- [Core1262-HF product](https://www.waveshare.com/core1262-868m.htm?sku=20855)
- [Current module controls](https://www.waveshare.net/wiki/Core1262-868M)
- [Module schematic](https://files.waveshare.com/upload/c/c1/CoreSX1262_Sch.pdf)

Power off before wiring. Fit the appropriate 915 MHz antenna before transmitting.
The radio is powered from **3.3 V**, never the USB breakout's 5 V. Use a stable
supply and short wires; a local 100 nF plus 10–100 uF capacitor near the radio
helps with supply transients. Grounds are common.

| Core1262-HF label | ESP32-S3 GPIO / rail |
| --- | --- |
| 3V3 | 3.3 V |
| GND | GND |
| CS / NSS | 41 |
| MOSI | 1 |
| CLK / SCK | 42 |
| MISO | 2 |
| BUSY | 47 |
| DIO1 | Leave unconnected (IRQ polling) |
| RESET / RST | 48 |
| TXEN | 17 |
| RXEN | 18 |
| DIO2 | Leave unconnected |

The current manufacturer Chinese wiki explicitly calls for complementary external
TXEN/RXEN control: TXEN high/RXEN low for transmit, reversed for receive. Its older
English description differs; physical bidirectional operation remains to be
validated. This driver controls both pins directly and disables DIO2 switching.
DIO3 powers the oscillator internally; do not wire it to an ESP GPIO. The default
`LORA INIT` uses 1.7 V TCXO control, matching `SX126xIoTcxoInit` in Waveshare's
downloaded reference (`pico-lorawan/src/boards/rp2040/sx126x-board.c`). Advanced
`INIT TCXO18` / `INIT TCXO33` overrides exist for independently confirmed module
variants; do not change the voltage simply to guess around wiring failures.

Existing GPIO19/20 USB, GPIO21 supply control and GPIO38/39/40 local SD remain
reserved. No radio pins are driven until `LORA INIT`. The identical radio wiring
is used at each end. The current build targets the existing **16 MB ESP32-S3**;
identify the second board's flash size and UART connector before uploading to it.
Local SD is unnecessary for the synthetic receiver benchmark.

## First Wi-Fi test on the existing StoneLink board

Build/upload normally through the USB-to-UART connector. Leave native USB-C
disconnected, as in the existing collector setup. The larger application requires
the updated partition table; do not upload only the app with an old partition
table. No SD formatting is needed. Stop automatic collection for this initial test:

```text
SOAK OFF
SCHEDULE OFF
SDMOUNT
WIFI ON
```

Join the printed `StoneLink-xxxxxx` Wi-Fi network using the password printed in
Serial Monitor. Open **http://192.168.4.1** in a browser. A phone may report no
internet; stay connected to this network. No external web/CDN/cloud service is
used. `WIFI STATUS` repeats the credentials; `WIFI OFF` stops serving. Credentials
are held only in RAM, and Wi-Fi is not automatically enabled after reboot.

The gallery pages 20 archived JPEG/MP4 files at a time, across valid ESP-prefix
capture folders. It does not expose staging files, receipts, source storage, or
arbitrary SD paths. No original is loaded just to draw the list. Select **View
original** for a JPEG or browser-supported MP4, **Download** to save it, or
**Test Wi-Fi transfer** to stream/discard it and report bytes, elapsed seconds,
and useful kbps. Browser MP4 playback depends on its codecs; downloading still
works for codecs the browser cannot play. Previews are not generated in this step.

Serial logs report `WEB TRANSFER result=SUCCESS bytes=... elapsed_ms=...
useful_kbps=... transport=WIFI_HTTP`. Video seeking can cause several partial
Range requests: those are partial transfers, not repeated full-file downloads.
Use the test button on one file at a time for a complete-file measurement. Its
browser timer includes request overhead; the server timer starts at the payload
stream. Neither is a LoRa result or an independent content-integrity audit.

Web requests share a storage mutex with all main-task filesystem work. While
collection/power workflow is active, archive requests return 503; retry after the
collection finishes. A download already in progress finishes before main-task
storage work continues. A disconnected/slow client is bounded by HTTP timeouts
and a 120-second transfer deadline. Stop Wi-Fi for USB-only timing comparisons.
Listing order follows directory order; concurrent arrivals between pages can
change pagination. Only normalized capture folders are listed, not pre-0.6
archive layouts. Archived SD/HD names retain the existing classification rules;
this release does not fix same-second burst grouping.

## First over-the-air benchmark

Start with two boards nearby, with antennas attached. These are raw LoRa packet
tests, **not LoRaWAN**; no gateway subscription or internet is involved. Current
bench configuration is fixed at 915 MHz, SF7, 500 kHz bandwidth, CR4/5, explicit
header, radio CRC, 8-symbol preamble, private sync word and +14 dBm. Use the HF
module and appropriate US operation; this firmware is not a product radio
certification or a general regional regulatory stack.

On the receiver:

```text
SOAK OFF
LORA INIT
LORA RX
```

On the sender:

```text
SOAK OFF
LORA INIT
LORA BENCH 10000
```

Require **both** `LORA BENCH TX result=SUCCESS` and `LORA BENCH RX result=SUCCESS`.
The sender must receive the END acknowledgment confirming the receiver's final
CRC, not just finish transmitting. Start with 10,000 bytes, then try 50,000 and
350,000. Those approximate preview/photo sizes without needing an SD on the
receiver. Record TX elapsed_ms, useful_kbps, retry count and RX RSSI/SNR. These
numbers include start/end handshake, ACK airtime, turnaround and retries; they
are useful application throughput, not the radio's raw bit rate. The RX timer
starts on the first accepted START, so TX and RX durations differ slightly.

`LORA OFF` cancels a running benchmark or receiver, then the worker returns the
chip to standby with TXEN/RXEN low. Check `LORA STATUS` until busy=0 before another
operation. Standby is not a power measurement or deep sleep. Bench operations
run on a separate task; Wi-Fi and the console remain available. For clean initial
numbers, leave camera collection and Wi-Fi off, then repeat with Wi-Fi on to
measure coexistence overhead. No mesh, encryption or durable resume is included
in this initial bench protocol. An incomplete RX session expires after 60 seconds
without an accepted packet; stop/restart RX to discard it sooner.

For laptop recording, use the existing `tools/overnight_log.py` on each board's
UART port instead of opening PlatformIO Monitor on that same port. It now
classifies LoRa TX/RX and HTTP transfer success/failure separately and retains
the timing lines in its JSONL and summary. For example:

```powershell
& C:\Users\Sam\.platformio\penv\Scripts\python.exe tools/overnight_log.py --port COM6
```

Identify the other board's port before starting a second logger. Type firmware
commands into the logger terminal; do not open a second monitor on the same port.

## Protocol and software validation

The radio-independent `radio_bench.c` encodes network-order fields explicitly,
with 200 useful data bytes per frame (222 bytes including framing and CRC32),
session ID, offset, total size and packet CRC32/ISO-HDLC. Stop-and-wait ACKs carry
the next offset **and the acknowledged message type**, preventing a delayed
last-DATA ACK from falsely confirming END. Five attempts per frame bound retries.
Final success requires the accumulated payload CRC. This measures the initial
reliable protocol; a future sliding window can improve throughput.

Run `powershell -NoProfile -File tools/test_ingest.ps1`. Tests cover the existing
actual ingest/FAST-skip/offline-processing pipeline, power workflow, archive-only
web selectors, HTTP byte ranges, radio framing, packet corruption, duplicates,
out-of-order input, mismatched/final ACKs and whole-payload CRC. These host tests
do not establish antenna wiring, module oscillator behavior, actual RF speed,
SD/Wi-Fi electrical coexistence or browser behavior on the physical device.
