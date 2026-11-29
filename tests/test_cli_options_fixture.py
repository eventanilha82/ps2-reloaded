"""Keep the forced-timeout CLI proof bound to the generated GS fixtures."""
import hashlib
from pathlib import Path
import runpy
import tempfile
import unittest

from native_gs_iso_fixture import BOOT_CONFIG, fixture
from synthetic import make_iso

ROOT = Path(__file__).resolve().parents[1]


class CliOptionsFixtureTests(unittest.TestCase):
    def test_smoke_admits_both_owned_gs_images(self):
        smoke = runpy.run_path(str(ROOT / 'scripts/cli_options_smoke.py'))
        with tempfile.TemporaryDirectory() as scratch:
            digests = set()
            for name, config in (('legacy', None), ('mixed-case', BOOT_CONFIG)):
                iso = make_iso(Path(scratch) / f'{name}.iso', elf=fixture(), cnf=config)
                digests.add(hashlib.sha256(iso.read_bytes()).hexdigest())
        self.assertEqual(len(digests), 2)
        self.assertEqual(digests, smoke['OWN_ISO_SHA256'])


if __name__ == '__main__':
    unittest.main()
