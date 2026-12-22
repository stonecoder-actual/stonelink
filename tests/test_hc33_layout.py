"""Protect Heltec's factory license/storage layout from generic-board overrides."""
import configparser
import csv
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class FactoryLayoutTest(unittest.TestCase):
    def test_configured_layout_preserves_factory_regions(self):
        config = configparser.ConfigParser(interpolation=None)
        config.read(ROOT / 'platformio.ini')
        env = config['env:hc33_v2']
        path = ROOT / env['board_build.partitions']
        rows = {}
        for row in csv.reader(path.read_text().splitlines()):
            if not row or row[0].lstrip().startswith('#'):
                continue
            name, kind, subtype, offset, size = (item.strip() for item in row[:5])
            self.assertNotIn(name, rows)
            rows[name] = (kind, subtype, int(offset, 0), int(size, 0))
        # Official variant and both original factory tables agree on these regions.
        self.assertEqual(rows['key_data'], ('0x40', '0x00', 0x7d0000, 0x2000))
        self.assertEqual(rows['user_data'], ('0x41', '0x01', 0x7d2000, 0x1e000))
        self.assertEqual(rows['app0'][2:], (0x10000, 0x380000))
        self.assertEqual(rows['app1'][2:], (0x390000, 0x380000))
        self.assertEqual(int(env['board_upload.maximum_size']), rows['app0'][3])
        end = 0x9000
        for name, (_, _, offset, size) in sorted(rows.items(), key=lambda item: item[1][2]):
            self.assertEqual(offset % 0x1000, 0, name)
            self.assertGreaterEqual(offset, end, name)
            self.assertGreater(size, 0, name)
            end = offset + size
        self.assertEqual(end, 8 * 1024**2)
        self.assertEqual(config['env:hc33_bench_gateway']['extends'], 'env:hc33_v2')
