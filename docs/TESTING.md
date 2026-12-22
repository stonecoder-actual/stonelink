# Verification

From the repository root, with Python 3.11+:

```sh
python -m unittest discover -s tests
python tools/verify_references.py
```

The Python suite exercises loopback HTTP pulls, credentials, digest validation,
repeat pulls, malformed manifests, incomplete transfers and temporary cleanup.
It also covers root-level SD image pulls and rejects hidden/traversal root paths.
The reference verifier checks stored document identities offline.
The partition test protects the HC33 factory license/user regions, app-slot
boundaries and upload limit against a generic-board layout regression.

With a POSIX C++17 compiler (for example Linux or WSL):

```sh
g++ -std=c++17 -Itests/hc33 tests/hc33_test.cpp -o /tmp/stonelink-hc33
/tmp/stonelink-hc33
```

This compiles the production request handler against fake radio/SD interfaces
and checks authenticated listing/downloads and path restrictions. It cannot
validate real mounts, networking, reconnects or electrical circuits.

Build firmware with `pio run -e hc33_v2` after installing the pinned SDK and
creating private configuration per the [setup guide](hc33/README.md). Upload is
separate. Never substitute archived ESP-IDF settings. Physical validation follows
the setup guide and roadmap milestones.

Historical tests/stubs live in `archive/usb-collector/tests`, outside root test
discovery. They document porting behavior and do not validate Heltec firmware.
