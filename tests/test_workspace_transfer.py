"""Transfer verification detects loss without moving or rewriting private data."""
import importlib.util
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

SPEC = importlib.util.spec_from_file_location('transfer', Path(__file__).resolve().parents[1] / 'scripts/workspace_transfer.py')
TRANSFER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(TRANSFER)


class TransferTests(unittest.TestCase):
    def test_equal_size_tampering_and_missing_save_are_detected(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            save = root / 'synthetic-save.txt'
            save.write_text('original')
            entries = [TRANSFER.fingerprint(root, save.name, True)]
            self.assertEqual(TRANSFER.verify_entries(root, entries), ([], []))
            save.write_text('modified')
            self.assertTrue(TRANSFER.verify_entries(root, entries)[0])
            save.unlink()
            self.assertTrue(TRANSFER.verify_entries(root, entries)[0])

    def test_snapshot_does_not_follow_a_link(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'link').symlink_to('missing-private-target')
            item = TRANSFER.fingerprint(root, 'link', True)
            self.assertEqual(item['link'], 'missing-private-target')
            self.assertNotIn('sha256', item)
            (root / 'link').unlink()
            (root / 'link').symlink_to('different-target')
            self.assertTrue(TRANSFER.verify_entries(root, [item])[0])

    def test_cloud_placeholder_is_reported_without_reading(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'synthetic').write_text('data')
            s = (root / 'synthetic').lstat()
            metadata = SimpleNamespace(st_size=s.st_size, st_mode=s.st_mode, st_flags=TRANSFER.COLD)
            with patch.object(Path, 'lstat', return_value=metadata), patch.object(Path, 'open', side_effect=AssertionError('must not hydrate')):
                item = TRANSFER.fingerprint(root, 'synthetic', True)
                self.assertTrue(item['cloud_only'])
                self.assertNotIn('sha256', item)

    def test_manifest_cannot_escape_the_workspace(self):
        for name in ('../outside', '/outside'):
            with self.assertRaises(ValueError):
                TRANSFER.private_path(Path('/synthetic-project'), name)

    def test_linked_parent_cannot_escape_the_workspace(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'linked').symlink_to(root.parent, target_is_directory=True)
            with self.assertRaises(ValueError):
                TRANSFER.private_path(root, 'linked/unrelated-file')


if __name__ == '__main__':
    unittest.main()
