"""Pull and verify media from one StoneLink HaLow station."""
import argparse
import base64
import hashlib
import http.client
import ipaddress
import os
from pathlib import Path
import re
import tempfile

MEDIA = re.compile(
    r"/(?:(?:media|stonelink/ESP-[A-Fa-f0-9]{12}/captures/[a-f0-9]{64})/)?"
    r"[a-zA-Z0-9_-][a-zA-Z0-9_.-]{0,158}\.(?i:jpg|jpeg|mp4)"
)


def sync(host, password, destination, port=80):
    address = str(ipaddress.IPv4Address(host))
    token = base64.b64encode(("stone:" + password).encode()).decode()

    def get(path):
        conn = http.client.HTTPConnection(address, port, timeout=30)
        conn.request("GET", path, headers={"Authorization": "Basic " + token})
        response = conn.getresponse()
        if response.status != 200:
            response.close()
            raise RuntimeError(f"{path} returned HTTP {response.status}")
        return response

    with get("/manifest") as response:
        paths = response.read(4 * 1024 * 1024 + 1).decode("ascii").splitlines()
    if not paths or paths.pop() != "END" or not all(MEDIA.fullmatch(p) for p in paths):
        raise ValueError("invalid or incomplete manifest")
    for path in paths:
        target = destination / path[1:]
        match = re.search(r"_([a-f0-9]{64})\.[^.]+$", target.name)
        expected = match[1] if match else None
        if target.exists() and expected:
            with target.open("rb") as old:
                if hashlib.file_digest(old, "sha256").hexdigest() == expected:
                    continue
            raise ValueError(f"local checksum conflict at {target}")
        target.parent.mkdir(parents=True, exist_ok=True)
        with get(path) as response:
            size = int(response.getheader("Content-Length", "0"))
            if not 0 < size <= 8 * 1024**3:
                raise ValueError("invalid media size")
            digest = hashlib.sha256()
            with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as out:
                temp = Path(out.name)
                try:
                    while size:
                        data = response.read(min(65536, size))
                        if not data:
                            raise ValueError("short transfer")
                        out.write(data)
                        digest.update(data)
                        size -= len(data)
                    if expected and digest.hexdigest() != expected:
                        raise ValueError(f"bad digest for {path}")
                    out.flush()
                    os.fsync(out.fileno())
                    out.close()
                    try:
                        os.link(temp, target)
                    except FileExistsError:
                        with target.open("rb") as old:
                            if hashlib.file_digest(old, "sha256").digest() != digest.digest():
                                raise ValueError(f"local conflict at {target}")
                finally:
                    out.close()
                    temp.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host")
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    sync(args.host, os.environ["STONELINK_PASSWORD"], args.directory)
