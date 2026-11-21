"""Own archive controls for preparing the original native shader compiler."""
import hashlib
import importlib.util
import io
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
SPEC = importlib.util.spec_from_file_location('prepare_gs_vulkan', ROOT / 'scripts/prepare_gs_vulkan.py')
SOURCE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(SOURCE)
COMMIT = '0' * 40
PREFIX = 'shaderc-' + COMMIT + '/'


def bundle(entries):
    output = io.BytesIO()
    with tarfile.open(fileobj=output, mode='w:gz') as archive:
        for name, kind, content in entries:
            member = tarfile.TarInfo(name)
            member.type = kind
            if kind == tarfile.REGTYPE:
                member.size = len(content)
                archive.addfile(member, io.BytesIO(content))
            else:
                member.linkname = content
                archive.addfile(member)
    return output.getvalue()


def pin(data):
    checksum = 'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad'
    tree = hashlib.sha256(('original.cc\0' + checksum + '\n').encode()).hexdigest()
    return {'commit': COMMIT, 'archive_bytes': len(data), 'archive_sha256': hashlib.sha256(data).hexdigest(),
            'files': 1, 'bytes': 3, 'tree_sha256': tree}


class VulkanSourceTests(unittest.TestCase):
    def test_exact_source_and_changed_warm_source(self):
        data = bundle([(PREFIX + 'original.cc', tarfile.REGTYPE, b'abc')])
        with tempfile.TemporaryDirectory() as temporary:
            destination = Path(temporary)
            SOURCE.extract_source(data, destination, pin(data))
            self.assertEqual((destination / 'original.cc').read_bytes(), b'abc')
            (destination / 'original.cc').write_bytes(b'xyz')
            with self.assertRaisesRegex(ValueError, 'inventory differs'):
                SOURCE.verify_source(destination, pin(data))

    def test_archive_checksum_precedes_writes(self):
        data = bundle([(PREFIX + 'original.cc', tarfile.REGTYPE, b'abc')])
        with tempfile.TemporaryDirectory() as temporary:
            destination = Path(temporary)
            with self.assertRaisesRegex(ValueError, 'archive differs'):
                SOURCE.extract_source(data[:-1] + bytes([data[-1] ^ 1]), destination, pin(data))
            self.assertEqual(list(destination.iterdir()), [])

    def test_paths_and_links_cannot_escape(self):
        cases = [(PREFIX + '../../outside', tarfile.REGTYPE, b'abc'),
                 ('/absolute', tarfile.REGTYPE, b'abc'),
                 (PREFIX + 'original.cc', tarfile.SYMTYPE, '../outside'),
                 (PREFIX + 'original.cc', tarfile.LNKTYPE, '../outside')]
        for entry in cases:
            with self.subTest(kind=entry[:2]), tempfile.TemporaryDirectory() as temporary:
                destination = Path(temporary) / 'source'
                destination.mkdir()
                outside = Path(temporary) / 'outside'
                outside.write_bytes(b'preserve')
                data = bundle([entry])
                with self.assertRaises(ValueError):
                    SOURCE.extract_source(data, destination, pin(data))
                self.assertEqual(outside.read_bytes(), b'preserve')
                self.assertEqual(list(destination.iterdir()), [])

    def test_duplicate_member_is_rejected(self):
        entry = (PREFIX + 'original.cc', tarfile.REGTYPE, b'abc')
        data = bundle([entry, entry])
        with tempfile.TemporaryDirectory() as temporary:
            with self.assertRaisesRegex(ValueError, 'inventory exceeds'):
                SOURCE.extract_source(data, Path(temporary), pin(data))
            self.assertEqual((Path(temporary) / 'original.cc').read_bytes(), b'abc')


if __name__ == '__main__':
    unittest.main()
