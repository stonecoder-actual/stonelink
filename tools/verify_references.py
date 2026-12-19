"""Verify tracked reference files against their reviewed byte identities, offline."""
import hashlib
import json
from pathlib import Path


def main():
    root = Path(__file__).resolve().parents[1]
    manifest = json.loads((root / 'references/manifest.json').read_text(encoding='utf-8'))
    checked = 0
    errors = []
    for entry in manifest['artifacts']:
        if 'path' not in entry:
            continue
        path = (root / entry['path']).resolve()
        if not path.is_relative_to(root / 'references'):
            errors.append(f"Outside reference library: {entry['path']}")
            continue
        try:
            data = path.read_bytes()
            if len(data) != entry['bytes'] or hashlib.sha256(data).hexdigest() != entry['sha256']:
                errors.append(f"Changed: {entry['path']}")
            else:
                checked += 1
        except OSError as exc:
            errors.append(f"{entry['path']}: {exc}")
    for error in errors:
        print(error)
    print(f'{checked} reference files verified; {len(errors)} errors')
    return int(bool(errors))


if __name__ == '__main__':
    raise SystemExit(main())
