"""Own data validates Mac tool selection, staging and package integrity."""
import csv
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import stage_macos_tools as tools
import package_macos
from package_common import copy_regular, digest, file_inventory


@unittest.skipUnless(os.name == 'posix', 'Mac tool staging uses POSIX permissions and shell wrappers')
class MacosBuildToolsTests(unittest.TestCase):
    def fixture(self, root):
        site = root / '.tools/python/lib/python3.13/site-packages'
        files = {
            'cmake/data/bin/cmake': '#!/bin/sh\nprintf \'%s\\n\' "$@"\n',
            'cmake/data/share/cmake-1.2/Modules/Own.cmake': '# Owned module',
            'cmake/data/doc/cmake/LICENSE.rst': 'Owned native notice',
            'cmake/data/doc/cmake/CMake.qch': 'Owned unused help archive',
            'cmake/data/bin/cpack': 'Owned unused binary',
            'cmake/data/bin/cmake 2': 'Owned unrelated copy',
            'cmake/data/share/cmake-1.2/.DS_Store': 'Owned Finder marker',
        }
        for name, data in files.items():
            p = site / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(data)
            p.chmod(0o755 if name.endswith('/cmake') else 0o644)
        for name, version in [('cmake', '1.2.3'), ('ninja', '1.0.0')]:
            meta = site / f'{name}-{version}.dist-info'
            (meta / 'licenses').mkdir(parents=True)
            (meta / 'METADATA').write_text(f'Name: {name}\nVersion: {version}\n')
            (meta / 'licenses/OWN-LICENSE').write_text('Owned wheel notice')
            selected = [str(p.relative_to(site)) for p in (meta / 'licenses').iterdir()]
            if name == 'cmake':
                selected += [name for name in files if not name.endswith(('cmake 2', '.DS_Store'))]
            with (meta / 'RECORD').open('w', newline='') as stream:
                csv.writer(stream).writerows((name, '', '') for name in selected)
        ninja = root / '.tools/python/bin/ninja'
        ninja.parent.mkdir(parents=True)
        ninja.write_text('#!/bin/sh\nexit 0\n')
        ninja.chmod(0o755)
        spec = {'format': 1, 'package_prefix': 'share/macos-build-tools',
                'cmake_version': '1.2.3', 'ninja_version': '1.0.0'}
        rows = tools.installed_inputs(root, spec)
        spec.update(file_count=len(rows), byte_count=sum(p.stat().st_size for p, _ in rows),
                    tree_sha256=tools.identity(rows))
        (root / 'third_party').mkdir()
        (root / 'third_party/pins.toml').write_text('[macos_build_tools]\n' + ''.join(
            key + ' = ' + (json.dumps(value) if isinstance(value, str) else str(value)) + '\n'
            for key, value in spec.items()))
        return spec, rows

    def packaged(self, root):
        spec, rows = self.fixture(root)
        for source, name in rows:
            copy_regular(source, root / spec['package_prefix'] / name)
        return spec, rows

    def file_state(self, root):
        return {p.relative_to(root).as_posix(): (digest(p), p.stat().st_mode,
                p.stat().st_mtime_ns, p.stat().st_ino) for p in root.rglob('*') if p.is_file()}

    def test_installed_selection_only_contains_required_tools_resources_and_notices(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            spec, rows = self.fixture(root)
            self.assertEqual(len(rows), 6)
            self.assertEqual({name for _, name in rows}, {
                'cmake/bin/cmake', 'ninja/bin/ninja',
                'cmake/share/cmake-1.2/Modules/Own.cmake', 'cmake/doc/cmake/LICENSE.rst',
                'notices/cmake/OWN-LICENSE', 'notices/ninja/OWN-LICENSE'})
            tools.verify_rows(rows, spec)

    def test_stage_uses_packaged_inputs_and_preserves_quoted_arguments_and_files(self):
        with tempfile.TemporaryDirectory(prefix="Tools d'Ação ") as scratch:
            root = Path(scratch)
            spec, _ = self.packaged(root)
            (root / '.tools').rename(root / 'retained-developer-tools')
            source = self.file_state(root / spec['package_prefix'])
            self.assertTrue(tools.stage(root))
            result = subprocess.run([str(root / '.tools/python/bin/cmake'), 'one space', "d'Ação"],
                                    capture_output=True, text=True, check=True)
            self.assertEqual(result.stdout, "one space\nd'Ação\n")
            before = self.file_state(root / '.tools')
            self.assertTrue(tools.stage(root))
            self.assertEqual(self.file_state(root / '.tools'), before)
            self.assertEqual(self.file_state(root / spec['package_prefix']), source)

    def test_atomic_replacement_does_not_modify_a_shared_hardlinked_tool(self):
        for identical in (False, True):
            with self.subTest(identical=identical), tempfile.TemporaryDirectory() as scratch:
                root = Path(scratch)
                self.packaged(root)
                tools.stage(root)
                target = root / '.tools/python/bin/ninja'
                peer = root / 'owned-shared-cache-file'
                peer.write_bytes(target.read_bytes() if identical else b'Owned different tool')
                peer.chmod(target.stat().st_mode)
                before = (digest(peer), peer.stat().st_ino, peer.stat().st_mtime_ns)
                target.unlink()
                os.link(peer, target)
                tools.stage(root)
                self.assertEqual((digest(peer), peer.stat().st_ino, peer.stat().st_mtime_ns), before)
                self.assertNotEqual(target.stat().st_ino, peer.stat().st_ino)
                self.assertEqual(target.stat().st_nlink, 1)

    def test_corrupt_missing_extra_and_linked_payloads_do_not_use_installed_fallback(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            spec, _ = self.packaged(root)
            prefix = root / spec['package_prefix']
            source = prefix / 'cmake/share/cmake-1.2/Modules/Own.cmake'
            original = source.read_bytes()
            source.write_bytes(b'changed owned module')
            with self.assertRaisesRegex(ValueError, 'differs from its pin'):
                tools.stage(root)
            source.write_bytes(original)
            extra = prefix / 'unlisted'
            extra.write_text('Own extra')
            with self.assertRaisesRegex(ValueError, 'unexpected files'):
                tools.stage(root)
            extra.unlink()
            source.unlink()
            source.symlink_to(root / '.tools/python/lib/python3.13/site-packages/cmake/data/share/cmake-1.2/Modules/Own.cmake')
            with self.assertRaisesRegex(ValueError, 'link'):
                tools.stage(root)
            prefix.rename(root / 'retained-prefix')
            (root / 'package.json').write_text('{"native_gs": {}}')
            with self.assertRaisesRegex(ValueError, 'missing'):
                tools.stage(root)
            (root / 'package.json').unlink()
            self.assertFalse(tools.stage(root))

    def test_package_metadata_cannot_reseal_a_different_tool_identity(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            spec, _ = self.packaged(root)
            files = {name: value for name, value in file_inventory(root).items()
                     if not name.startswith('.tools/')}
            meta = {'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                    'notarized': False, 'files': files, 'macos_build_tools': spec}
            (root / 'package.json').write_text(json.dumps(meta))
            self.assertEqual(package_macos.verify(root, installed=True), meta)
            meta['macos_build_tools'] = dict(spec, cmake_version='9.9.9')
            (root / 'package.json').write_text(json.dumps(meta))
            with self.assertRaisesRegex(ValueError, 'metadata differs'):
                package_macos.verify(root, installed=True)


if __name__ == '__main__':
    unittest.main()
