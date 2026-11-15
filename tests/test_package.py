"""Candidate integrity tests: accidental leaks, mode changes and tampering."""
import importlib.util
import json
import os
import subprocess
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
SPEC = importlib.util.spec_from_file_location('package_macos', ROOT / 'scripts/package_macos.py')
package = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(package)


class PackageTests(unittest.TestCase):
    def test_inventory_detects_changed_content_mode_and_unexpected_state(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            binary = root / 'ps2-reloaded'
            binary.write_text('original synthetic payload')
            binary.chmod(0o755)
            metadata = {'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                        'notarized': False, 'files': {'ps2-reloaded': {
                            'sha256': package.digest(binary), 'mode': 0o755}}}
            (root / 'package.json').write_text(json.dumps(metadata))
            self.assertEqual(package.verify(root), metadata)
            binary.write_text('different payload')
            with self.assertRaisesRegex(ValueError, 'integrity differs'):
                package.verify(root)
            binary.write_text('original synthetic payload')
            binary.chmod(0o644)
            with self.assertRaisesRegex(ValueError, 'integrity differs'):
                package.verify(root)
            binary.chmod(0o755)
            leak = root / 'private-save.ps2'
            leak.write_text('synthetic marker')
            with self.assertRaisesRegex(ValueError, 'unexpected files'):
                package.verify(root)
            leak.unlink()
            self.assertEqual(package.verify(root), metadata)

    def test_copy_refuses_source_links_and_inventory_refuses_link_replacement(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            original = root / 'original'
            original.write_text('synthetic')
            link = root / 'link'
            link.symlink_to(original)
            with self.assertRaisesRegex(ValueError, 'regular file'):
                package.copy_regular(link, root / 'copy')
            (root / 'package.json').write_text(json.dumps({
                'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                'notarized': False, 'files': {'original': {'sha256': package.digest(original),
                'mode': 0o644}, 'link': {'sha256': package.digest(original), 'mode': 0o644}}}))
            with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                package.verify(root)

    def test_output_links_are_refused_before_any_write(self):
        with tempfile.TemporaryDirectory() as scratch:
            base = Path(scratch)
            root = base / 'workspace'
            root.mkdir()
            outside = base / 'outside'
            outside.mkdir()
            package.validate_output_paths(root)
            for relative in ['.work', 'dist', 'target', '.cache']:
                link = root / relative
                link.symlink_to(outside, target_is_directory=True)
                with self.assertRaisesRegex(ValueError, 'symlinks'):
                    package.validate_output_paths(root)
                link.unlink()
            (root / '.work').mkdir()
            for relative in ['.work/m7-package', '.work/.task-created']:
                link = root / relative
                link.symlink_to(outside)
                with self.assertRaisesRegex(ValueError, 'symlinks'):
                    package.validate_output_paths(root)
                link.unlink()
            self.assertEqual(list(outside.iterdir()), [])

    def test_extracted_verifier_does_not_mutate_its_own_inventory(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            scripts = root / 'scripts'
            scripts.mkdir()
            for name in ['package_macos.py', 'repo_check.py', 'workspace_paths.py']:
                package.copy_regular(ROOT / 'scripts' / name, scripts / name)
            files = {str(p.relative_to(root)): {'sha256': package.digest(p),
                     'mode': p.stat().st_mode & 0o777} for p in scripts.iterdir()}
            (root / 'package.json').write_text(json.dumps({
                'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                'notarized': False, 'files': files}))
            environment = dict(os.environ)
            environment.pop('PYTHONDONTWRITEBYTECODE', None)
            result = subprocess.run([sys.executable, str(scripts / 'package_macos.py'),
                                     '--verify', str(root)], env=environment,
                                    capture_output=True, text=True, timeout=15)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertFalse((scripts / '__pycache__').exists())


if __name__ == '__main__':
    unittest.main()
