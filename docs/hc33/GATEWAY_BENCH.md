# Two-board connectivity bench

This is an AP/station test of the actual radios and SD media service, not the
production mesh, home gallery or automatic replication implementation.
Both boards are HT-HC33 V2; no alternative board target is introduced.

| Board | Environment | Function |
| --- | --- | --- |
| First (COM3 in this session) | `hc33_v2` | Local SD media server, HaLow station |
| Second (COM4 in this session) | `hc33_bench_gateway` | HaLow AP/DHCP and ordinary Wi-Fi hotspot with NAPT forwarding |

The gateway uses the same private `SL_REGION`, `SL_SSID`, `SL_PASSWORD` and
`SL_BASIC` configuration as the first board. Add private `SL_HOME_SSID` and
`SL_HOME_PASSWORD` in ignored `config.h` for the bench hotspot. No credentials
belong in tracked files. Both antennas must be attached before radio startup.

Build with `pio run -e hc33_bench_gateway`; verify the correct physical port
before explicitly uploading. The gateway needs no SD card for this test and
does not initialize its SD or USB peripherals. Back up original flash first.

The bench gateway uses US channel 28 at 8 MHz (vendor example), HaLow
192.168.50.1/24 with DHCP leases .100-.120, and the ordinary Wi-Fi AP's default
192.168.4.1/24. This configuration is for the confirmed US bench only; it is not
a generic regional configuration. Do not deploy it as final mesh firmware.

## Checks

1. Capture gateway boot, including vendor activation if requested. Use only an
   officially issued license and the documented activation command. Preserve the
   HC33 factory partition layout so stored activation is available at boot;
   see [diagnosis and fix](ACTIVATION.md).
2. Gateway must report HaLow AP/DHCP and Wi-Fi forwarding ready. A failure
   disables the bench hotspot rather than claiming access works.
3. On gateway serial, `STATUS` reports station count and latest camera DHCP
   address. Only one camera is expected in this bench; latest lease is not a
   production node registry.
4. `MANIFEST` requests the camera's authenticated HTTP manifest over HaLow and
   prints the HTTP response (8192-byte diagnostic limit). Confirm HTTP 200 and
   the terminating `END`, plus the intended test image path. Images may be in
   the SD root (for example `/test.jpg`) or flat `/media/`.
5. Join the private hotspot on a phone/computer and browse the camera's reported
   IP directly, for example `http://192.168.50.100/`. The gateway does not yet host
   a home gallery at its own IP. Use the media server's `stone` credentials.
6. Download a test image and compare its digest with the original. Association
   or a successful manifest alone does not establish complete image delivery.

The gateway has no retention, deletion, USB collection, household-router mode
or mesh forwarding yet. Serial helpers and detailed logs used for this session
are in ignored `.pio/`; recorded outcomes belong in [bench log](BENCH_LOG.md).
