"""Container/identity and inventory controls; headers are owned data, never code."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import package_common as common
import package_framework as package


def own_header(target):
    if target == 'linux-x86_64':
        data = bytearray(64)
        data[:7] = b'\x7fELF\x02\x01\x01'
        struct.pack_into('<HH', data, 16, 3, 62)
    else:
        data = bytearray(128)
        data[:2] = b'MZ'
        struct.pack_into('<I', data, 60, 64)
        data[64:68] = b'PE\0\0'
        struct.pack_into('<H', data, 68, 0x8664)
        struct.pack_into('<H', data, 86, 2)
        struct.pack_into('<H', data, 88, 0x20b)
    return data


class NativePackageTests(unittest.TestCase):
    def test_header_identity_refuses_other_architecture_DLL_and_truncation(self):
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch) / 'own-container'
            for target in package.TARGETS:
                with self.subTest(target=target):
                    data = own_header(target)
                    path.write_bytes(data)
                    package.verify_binary(path, target)
                    other = 'linux-x86_64' if target.startswith('windows') else 'windows-x86_64'
                    with self.assertRaises(ValueError):
                        package.verify_binary(path, other)
                    if target.startswith('windows'):
                        struct.pack_into('<H', data, 86, 0x2002)
                    else:
                        struct.pack_into('<H', data, 18, 183)
                    path.write_bytes(data)
                    with self.assertRaises(ValueError):
                        package.verify_binary(path, target)
                    path.write_bytes(own_header(target)[:32])
                    with self.assertRaises(ValueError):
                        package.verify_binary(path, target)

    def test_schema2_target_and_container_are_checked_beyond_inventory_hashes(self):
        with tempfile.TemporaryDirectory() as scratch:
            for target, (triple, backend, member) in package.TARGETS.items():
                root = Path(scratch) / target
                path = root / member
                path.parent.mkdir(parents=True)
                path.write_bytes(own_header(target))
                meta = {'schema': 2, 'platform': target, 'target': triple,
                        'native_gs_target': backend, 'launcher': member,
                        'signing': 'unsigned', 'notarized': False,
                        'files': common.file_inventory(root, windows=target.startswith('windows'))}
                index = root / 'package.json'
                index.write_text(json.dumps(meta), encoding='utf-8')
                self.assertEqual(package.verify(root), meta)
                meta['native_gs_target'] = 'wrong-backend'
                index.write_text(json.dumps(meta), encoding='utf-8')
                with self.assertRaisesRegex(ValueError, 'target identity'):
                    package.verify(root)
                meta['native_gs_target'] = backend
                path.write_bytes(b'Owned data with a resealed inventory; not a target executable')
                meta['files'][member]['sha256'] = common.digest(path)
                index.write_text(json.dumps(meta), encoding='utf-8')
                with self.assertRaisesRegex(ValueError, 'executable'):
                    package.verify(root)

    def test_inventory_paths_are_portable_and_cannot_address_outside_or_ADS(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            for name in ('', '.', './payload', 'a//b', '../outside', '/outside',
                         r'a\b', 'C:payload', 'payload:stream'):
                with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                    common.package_member(root, name)
            self.assertEqual(common.package_member(root, 'folder/payload'), root.resolve() / 'folder/payload')
            self.assertEqual(list(root.iterdir()), [])

    def test_windows_inventory_binds_readonly_flag_without_claiming_POSIX_modes(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            path = root / 'owned-file'
            path.write_bytes(b'Owned marker')
            path.chmod(0o644)
            files = common.file_inventory(root, windows=True)
            (root / 'package.json').write_text('{}')
            self.assertNotIn('mode', files['owned-file'])
            common.verify_inventory(root, files, windows=True)
            path.chmod(0o444)
            try:
                with self.assertRaisesRegex(ValueError, 'integrity differs'):
                    common.verify_inventory(root, files, windows=True)
            finally:
                path.chmod(0o644)


if __name__ == '__main__':
    unittest.main()
