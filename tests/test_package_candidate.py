"""Opaque owned data exercises artifact retention; no native code is executed."""
import copy
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from package_common import digest
import package_candidate as candidate


class CandidateTests(unittest.TestCase):
    def owned(self, root, platform='linux-x86_64'):
        source = root / 'dist' / ('own-candidate' + candidate.PLATFORMS[platform])
        source.parent.mkdir(exist_ok=True)
        source.write_bytes(b'Owned opaque transport fixture\0\xff')
        built = {'archive': source.relative_to(root).as_posix(), 'platform': platform,
                 'source_commit': 'a' * 40, 'source_worktree_dirty': False,
                 'sha256': digest(source), 'bytes': source.stat().st_size}
        proof = {'passed': True, 'platform': platform, 'source_commit': built['source_commit'],
                 'source_worktree_dirty': False, 'archive_SHA256': built['sha256'],
                 'build_and_run_ISO_from_package_qualified': False}
        return source, built, proof

    def test_received_copy_survives_without_original_on_each_target(self):
        with tempfile.TemporaryDirectory() as scratch:
            for platform in candidate.PLATFORMS:
                with self.subTest(platform=platform):
                    root = Path(scratch) / platform
                    root.mkdir()
                    source, built, proof = self.owned(root, platform)
                    before = source.read_bytes(), source.stat().st_mtime_ns
                    retained = candidate.retain(root, built, proof)
                    self.assertEqual(before, (source.read_bytes(), source.stat().st_mtime_ns))
                    sent = root / retained['directory']
                    received = Path(scratch) / (platform + " recebido d'Ação")
                    shutil.copytree(sent, received)
                    shutil.rmtree(root)
                    record = candidate.verify(received)
                    self.assertEqual(record['qualification'], proof)
                    self.assertEqual(digest(received / retained['receipt']), retained['receipt_SHA256'])
                    self.assertEqual({p.name for p in received.iterdir()}, {source.name, candidate.RECEIPT})

    def test_changed_or_unqualified_source_refused_before_retention(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            source, built, proof = self.owned(root)
            cases = [('passed', False), ('source_worktree_dirty', True),
                     ('source_commit', 'b' * 40), ('platform', 'windows-x86_64'),
                     ('archive_SHA256', '0' * 64)]
            for key, value in cases:
                with self.subTest(key=key):
                    wrong = dict(proof, **{key: value})
                    with self.assertRaises(ValueError):
                        candidate.retain(root, built, wrong)
                    self.assertFalse((root / 'dist/ci').exists())
            with self.assertRaises(ValueError):
                candidate.retain(root, dict(built, source_worktree_dirty=True), proof)
            source.write_bytes(b'Owned changed bytes')
            with self.assertRaises(ValueError):
                candidate.retain(root, built, proof)
            self.assertFalse((root / 'dist/ci').exists())

    def test_received_missing_extra_changed_and_wrong_identity_are_rejected(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            source, built, proof = self.owned(root)
            retained = candidate.retain(root, built, proof)
            folder = root / retained['directory']
            archive, record = folder / source.name, folder / candidate.RECEIPT
            extra = folder / 'own-card.ps2'
            extra.write_bytes(b'Owned marker, must not be retained')
            with self.assertRaises(ValueError):
                candidate.verify(folder)
            extra.unlink()
            original = archive.read_bytes()
            archive.write_bytes(b'Owned transport tamper')
            with self.assertRaises(ValueError):
                candidate.verify(folder)
            archive.write_bytes(original)
            data = json.loads(record.read_text())
            for name in ('../outside', 'C:payload.zip', 'nested/payload.zip'):
                wrong = copy.deepcopy(data)
                wrong['candidate']['file'] = name
                record.write_text(json.dumps(wrong))
                with self.assertRaises(ValueError):
                    candidate.verify(folder)
            wrong = copy.deepcopy(data)
            wrong['qualification']['source_commit'] = 'b' * 40
            record.write_text(json.dumps(wrong))
            with self.assertRaises(ValueError):
                candidate.verify(folder)
            record.write_text(json.dumps(data))
            archive.unlink()
            with self.assertRaises(ValueError):
                candidate.verify(folder)

    def test_hardlinked_input_and_redirected_output_preserve_external_data(self):
        with tempfile.TemporaryDirectory() as scratch:
            root, external = Path(scratch) / 'project', Path(scratch) / 'external'
            root.mkdir()
            external.mkdir()
            source, built, proof = self.owned(root)
            linked = external / 'owned-source'
            os.link(source, linked)
            frozen = linked.read_bytes(), linked.stat().st_mtime_ns
            with self.assertRaises(ValueError):
                candidate.retain(root, built, proof)
            linked.unlink()
            redirect = root / 'dist/ci'
            if os.name == 'nt':
                subprocess.run([os.environ['COMSPEC'], '/d', '/c', 'mklink', '/J',
                                str(redirect), str(external)], check=True, capture_output=True, timeout=15)
            else:
                redirect.symlink_to(external, target_is_directory=True)
            marker = external / 'owned-marker'
            marker.write_bytes(frozen[0])
            before = marker.read_bytes(), marker.stat().st_mtime_ns
            try:
                with self.assertRaises(ValueError):
                    candidate.retain(root, built, proof)
                self.assertEqual(before, (marker.read_bytes(), marker.stat().st_mtime_ns))
                self.assertEqual([p.name for p in external.iterdir()], ['owned-marker'])
            finally:
                if os.name == 'nt':
                    redirect.rmdir()
                else:
                    redirect.unlink()


if __name__ == '__main__':
    unittest.main()
