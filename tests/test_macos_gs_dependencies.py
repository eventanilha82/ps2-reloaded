"""Owned input fixtures cover packaged dependency selection and integrity."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import macos_gs_dependencies as dependencies
from package_common import copy_regular, digest


class MacosGsDependenciesTests(unittest.TestCase):
    def fixture(self, root):
        installed = root / 'installed'
        for name in ('include/own.h', 'lib/libown.1.dylib', 'LICENSE'):
            path = installed / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text('Owned input ' + name)
        pins = root / 'third_party/pins.toml'
        pins.parent.mkdir()
        pins.write_text(f'''[gs_macos_runtime]
format = 1
[gs_macos_runtime.packages.own]
version = "1"
prefix = {json.dumps(str(installed))}
[gs_macos_runtime.packages.own.libraries]
"libown.1.dylib" = "{digest(installed / 'lib/libown.1.dylib')}"
[gs_macos_runtime.packages.own.notices]
LICENSE = "{digest(installed / 'LICENSE')}"
''')
        spec = {'format': 1, 'prefix': 'share/gs-macos', 'packages': {
            'own': {'version': '1', 'headers': {'own.h': digest(installed / 'include/own.h')}}}}
        index = root / dependencies.HEADER_INDEX
        index.parent.mkdir(parents=True)
        index.write_text(json.dumps(spec))
        return installed, spec

    def install(self, root):
        spec, rows = dependencies.inputs(root)
        for source, name, _ in rows:
            copy_regular(source, root / name)
        return root / spec['prefix'], rows

    def test_packaged_inputs_work_after_installed_source_is_removed(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            installed, _ = self.fixture(root)
            prefix, original = self.install(root)
            installed.rename(root / 'unavailable-installed')
            _, rows = dependencies.inputs(root, require_packaged=True)
            self.assertEqual([r[1:] for r in rows], [r[1:] for r in original])
            self.assertTrue(all(r[0].is_relative_to(prefix.resolve()) for r in rows))

    def test_present_prefix_refuses_corrupt_missing_extra_and_linked_members(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            installed, _ = self.fixture(root)
            prefix, _ = self.install(root)
            header = prefix / 'include/own.h'
            original = header.read_bytes()
            header.write_bytes(b'corrupt own header')
            with self.assertRaisesRegex(ValueError, 'differs from its pin'):
                dependencies.inputs(root)
            header.unlink()
            with self.assertRaisesRegex(ValueError, 'inventory differs'):
                dependencies.inputs(root)
            header.write_bytes(original)
            extra = prefix / 'unlisted.h'
            extra.write_text('Owned extra')
            with self.assertRaisesRegex(ValueError, 'inventory differs'):
                dependencies.inputs(root)
            extra.unlink()
            header.unlink()
            header.symlink_to(installed / 'include/own.h')
            with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                dependencies.inputs(root)
            self.assertTrue((installed / 'include/own.h').is_file())

    def test_whole_missing_prefix_cannot_fall_back_in_a_new_package(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            self.fixture(root)
            prefix, _ = self.install(root)
            prefix.rename(root / 'parked-prefix')
            (root / 'package.json').write_text(json.dumps({
                'native_gs': {'build_headers_libraries_bundled': True}}))
            with self.assertRaisesRegex(ValueError, 'Missing packaged'):
                dependencies.inputs(root)
            # A legacy package still follows its explicit installed-input contract.
            (root / 'package.json').write_text('{}')
            _, rows = dependencies.inputs(root)
            self.assertTrue(all('installed' in str(row[0]) for row in rows))

    def test_versions_parent_links_and_escaping_header_aliases_are_refused(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            installed, spec = self.fixture(root)
            index = root / dependencies.HEADER_INDEX
            spec['packages']['own']['version'] = 'other'
            index.write_text(json.dumps(spec))
            with self.assertRaisesRegex(ValueError, 'versions differ'):
                dependencies.inputs(root)
            spec['packages']['own']['version'] = '1'
            index.write_text(json.dumps(spec))
            external = root / 'outside-header'
            external.write_bytes((installed / 'include/own.h').read_bytes())
            (installed / 'include/own.h').unlink()
            (installed / 'include/own.h').symlink_to(external)
            with self.assertRaisesRegex(ValueError, 'escapes its pinned prefix'):
                dependencies.inputs(root)
            (installed / 'include/own.h').unlink()
            (installed / 'include/own.h').write_bytes(external.read_bytes())
            (root / 'share').symlink_to(installed, target_is_directory=True)
            with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                dependencies.inputs(root)

    def test_header_aliases_inside_the_installed_prefix_are_copied_as_regular_files(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            installed, _ = self.fixture(root)
            header = installed / 'include/own.h'
            renamed = installed / 'include/original.h'
            header.rename(renamed)
            header.symlink_to('original.h')
            prefix, _ = self.install(root)
            self.assertFalse((prefix / 'include/own.h').is_symlink())
            self.assertEqual((prefix / 'include/own.h').read_bytes(), renamed.read_bytes())


if __name__ == '__main__':
    unittest.main()
