"""Cache Heltec's linked HC33 PDFs locally. Never flash or download a BCF."""
import hashlib
from pathlib import Path
import re
import sys
import urllib.error
import urllib.request

root = Path(__file__).resolve().parents[1] / "docs/hc33"
overview = (root / "heltec/ht-hc33.md").read_text(encoding="utf-8")
urls = sorted(set(re.findall(r"https://resource\.heltec\.cn/download/HT-HC33/[^)]+\.[pP][dD][fF]", overview)))
# The retained wiki snapshot used a stale directory capitalization.
urls = [url.replace('/Schematic_diagram/', '/Schematic_Diagram/') for url in urls]
if len(urls) != 2:
    sys.exit("Review Heltec overview for changed PDF links")
cache = root / "downloads"
cache.mkdir(exist_ok=True)
failed = False
for url in urls:
    try:
        with urllib.request.urlopen(url, timeout=30) as response:
            data = response.read(32 * 1024 * 1024 + 1)
        if not data.startswith(b"%PDF-") or b"%%EOF" not in data[-1024:]:
            raise ValueError("invalid or incomplete PDF")
        digest = hashlib.sha256(data).hexdigest()
        path = cache / url.split("/")[-1]
        if path.exists() and path.read_bytes() != data:
            raise ValueError("local copy differs; review manually")
        path.write_bytes(data)
        print(digest, path, url)
    except (OSError, ValueError, urllib.error.URLError) as exc:
        print(url, exc, file=sys.stderr)
        failed = True
sys.exit(int(failed))
