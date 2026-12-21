"""Candidate integrity tests: accidental leaks, mode changes and tampering."""
from contextlib import redirect_stderr, redirect_stdout
import importlib.util
from io import StringIO
import json
import os
import platform
import subprocess
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import package_smoke
from package_incremental_smoke import consumer_command, verify_consumer_result

SPEC = importlib.util.spec_from_file_location('package_macos', ROOT / 'scripts/package_macos.py')
package = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(package)


class PackageTests(unittest.TestCase):
    def test_incremental_report_binds_package_profile_and_mixer(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary).resolve()
            script = root / 'scripts/gs_incremental_smoke.py'
            script.parent.mkdir()
            script.write_text('owned probe')
            digest = package.digest(script)
            process = {'expected_exit': 0, 'exit': 0}
            if sys.platform == 'win32':
                process.update(root_reaped=True, tree_closed=True, cancelled_after_prepare=True)
                cancellation = process
            else:
                process.update(reaped=True, group_absent=True, forced_kill=False)
                cancellation = {'SIGINT_sent_to_owned_CLI': True,
                                'cleanup': {'complete': True, 'needed': False}}
            result_path = root / 'result.json'
            (root / 'processes.json').write_text(json.dumps([process]))
            result = {'format': 1, 'passed': True, 'backend': 'vulkan', 'SPU2': 'pcsx2',
                      'host_os': sys.platform, 'host_arch': platform.machine(),
                      'CLI_SHA256': digest, 'source_archive_SHA256': digest, 'script_SHA256': digest,
                      'state': str(root / 'state'),
                      'observations': [{'VU_interpreted_calls': count} for count in (1, 0, 0)],
                      'native_selections': [{'format': version} for version in (2, 3, 3)],
                      'mounted_card_SHA256_mtime_preserved': True, 'whole_owned_RAM_and_cycles_equal': True,
                      'processes_reaped': 1, 'actual_mid_build_cancellation': cancellation}
            proof_args = (root, script, script, root, 'vulkan')
            result_path.write_text(json.dumps(result))
            self.assertEqual(verify_consumer_result(*proof_args)['report'], result)
            result['SPU2'] = 'web-recomp'
            result_path.write_text(json.dumps(result))
            with self.assertRaisesRegex(RuntimeError, 'Incremental result'):
                verify_consumer_result(*proof_args, spu2_option=None)
            result['initial_build_spu2_option'] = None
            result_path.write_text(json.dumps(result))
            self.assertEqual(verify_consumer_result(*proof_args, spu2_option=None)['report'], result)
            with self.assertRaisesRegex(RuntimeError, 'Incremental result'):
                verify_consumer_result(*proof_args, spu2_option=None, package_default=True)
            result['package_native_default'] = True
            result_path.write_text(json.dumps(result))
            with self.assertRaisesRegex(RuntimeError, 'Incremental result'):
                verify_consumer_result(*proof_args, spu2_option=None)
            self.assertEqual(verify_consumer_result(*proof_args, spu2_option=None, package_default=True)['report'], result)

    def test_default_incremental_command_uses_the_package_mixer(self):
        path = Path('owned')
        command = consumer_command(path, path, path, path, spu2_option=None, package_default=True)
        self.assertIn('--package-default', command)
        self.assertEqual(command[command.index('--spu2') + 1], 'default')
        self.assertNotIn('--package-default', consumer_command(path, path, path, path))
        with self.assertRaisesRegex(ValueError, 'ordinary SPU2 selection'):
            consumer_command(path, path, path, path, package_default=True)

    def test_default_package_smoke_requires_native_payload_inputs(self):
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary) / 'work'
            output = StringIO()
            with (patch.object(sys, 'argv', ['package_smoke.py', '--work', str(work), '--default-native-gs']),
                  patch.object(package_smoke, 'native_platform', return_value='macos-aarch64'),
                  redirect_stderr(output), self.assertRaises(SystemExit) as failure):
                package_smoke.main()
            self.assertEqual(failure.exception.code, 2)
            self.assertIn('--default-native-gs requires --source-archive or --gs-input-package', output.getvalue())
            self.assertFalse(work.exists())

    def test_package_smoke_discards_consumer_and_retains_logs(self):
        with tempfile.TemporaryDirectory() as temporary:
            for keep, fail in ((False, False), (False, True), (True, False)):
                with self.subTest(keep=keep, fail=fail):
                    work = Path(temporary) / f'logs-{keep}-{fail}'
                    scratch = []
                    receipts = {
                        'run-1/result.json': '{"passed":true}',
                        'run-1/run-process.json': '{"reaped":true}',
                        'run-1/cli-options/native-timeout-cleanup.json': '{"group_absent":true}',
                        'Estado de teste/native-result.json': '{"SPU2":"pcsx2"}',
                    }
                    diagnostic = 'run-1/state/builds/native-probe/games/smoke/explore.log'
                    detail = b'native discovery failure\n'
                    exploration_log = b'a' * package_smoke.NATIVE_FAILURE_LOG_BYTES + detail

                    def exercise(args, work, consumer, platform, native, upgrade):
                        self.assertFalse(native)
                        self.assertIsNone(upgrade)
                        scratch.append(consumer)
                        (consumer / 'temporary-build').write_text('owned')
                        (work / 'proof.log').write_text('retained')
                        study = consumer / 'installed/.work/consumer-native-proof'
                        for path, data in receipts.items():
                            report = study / path
                            report.parent.mkdir(parents=True, exist_ok=True)
                            report.write_text(data, encoding='utf-8')
                        exploration = study / diagnostic
                        exploration.parent.mkdir(parents=True)
                        exploration.write_bytes(exploration_log)
                        if fail:
                            raise RuntimeError('simulated proof failure')
                        return {}, {'consumer_directory': str(consumer) if args.keep_consumer else None}

                    argv = ['package_smoke.py', '--work', str(work)]
                    if keep:
                        argv.append('--keep-consumer')
                    with (patch.object(sys, 'argv', argv), patch.object(tempfile, 'tempdir', temporary),
                          patch.object(package_smoke, 'native_platform', return_value='macos-aarch64'),
                          patch.object(package_smoke, 'exercise', side_effect=exercise),
                          redirect_stdout(StringIO()), redirect_stderr(StringIO())):
                        if fail:
                            with self.assertRaisesRegex(RuntimeError, 'simulated proof failure'):
                                package_smoke.main()
                        else:
                            package_smoke.main()
                    self.assertEqual(scratch[0].exists(), keep)
                    self.assertEqual((work / 'proof.log').read_text(), 'retained')
                    self.assertEqual({p.relative_to(work / 'native-reports').as_posix(): p.read_text()
                                      for p in (work / 'native-reports').rglob('*.json')}, receipts)
                    retained = work / 'native-reports' / diagnostic
                    self.assertEqual(retained.exists(), fail)
                    if fail:
                        self.assertEqual(retained.read_bytes(), exploration_log[-package_smoke.NATIVE_FAILURE_LOG_BYTES:])
                    if not fail:
                        result = json.loads((work / 'result.json').read_text())
                        self.assertEqual(result['consumer_directory'], str(scratch[0]) if keep else None)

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

    def test_installed_payload_does_not_scan_or_open_private_state(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            binary = root / 'ps2-reloaded'
            binary.write_text('own payload')
            binary.chmod(0o755)
            metadata = {'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                        'notarized': False, 'files': {'ps2-reloaded': {
                            'sha256': package.digest(binary), 'mode': 0o755}}}
            (root / 'package.json').write_text(json.dumps(metadata))
            state = root / '.work'
            state.mkdir()
            card = state / 'own-card.ps2'
            card.write_bytes(b'own persistent marker')
            active, observed = [True], []

            def audit(event, args):
                if active[0] and event in ('open', 'os.scandir') and args and isinstance(args[0], str):
                    path = Path(args[0])
                    if path == state or state in path.parents:
                        observed.append(event)

            sys.addaudithook(audit)
            try:
                self.assertEqual(package.verify(root, installed=True), metadata)
            finally:
                active[0] = False
            self.assertEqual(observed, [])
            self.assertEqual(card.read_bytes(), b'own persistent marker')
            with self.assertRaisesRegex(ValueError, 'unexpected files'):
                package.verify(root)
            binary.write_text('changed owned payload')
            with self.assertRaisesRegex(ValueError, 'integrity differs'):
                package.verify(root, installed=True)
            binary.unlink()
            with self.assertRaisesRegex(ValueError, 'integrity differs'):
                package.verify(root, installed=True)

    def test_installed_verifier_rejects_metadata_and_parent_links(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            actual = root / 'actual'
            actual.mkdir()
            binary = actual / 'own-binary'
            binary.write_bytes(b'own payload')
            binary.chmod(0o755)
            (root / 'bin').symlink_to(actual, target_is_directory=True)
            metadata = {'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                        'notarized': False, 'files': {'bin/own-binary': {
                            'sha256': package.digest(binary), 'mode': 0o755}}}
            index = root / 'package.json'
            index.write_text(json.dumps(metadata))
            with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                package.verify(root, installed=True)
            (root / 'bin').unlink()
            metadata['files'] = {'actual/own-binary': metadata['files']['bin/own-binary']}
            index.write_text(json.dumps(metadata))
            self.assertEqual(package.verify(root, installed=True), metadata)
            held = root / 'own-metadata.json'
            index.rename(held)
            index.symlink_to(held)
            for installed in (False, True):
                with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                    package.verify(root, installed=installed)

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
            for name in ['package_macos.py', 'package_common.py', 'macos_gs_dependencies.py', 'stage_macos_tools.py',
                         'repo_check.py', 'workspace_paths.py']:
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
            state = root / '.work'
            state.mkdir()
            card = state / 'own-card.ps2'
            card.write_text('own persistent marker')
            result = subprocess.run([sys.executable, str(scripts / 'package_macos.py'),
                                     '--verify-installed', str(root)], env=environment,
                                    capture_output=True, text=True, timeout=15)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn('Installed payload integrity passed', result.stdout)
            self.assertEqual(card.read_text(), 'own persistent marker')
            self.assertFalse((scripts / '__pycache__').exists())


class NativeGsPackageTests(unittest.TestCase):
    def inputs(self, root):
        # Own data exercises packaging identities; it is not a GPU executable
        # or a replacement for the real GS source/build consumer test.
        for name in ['third_party', 'native/gs_wgpu', '.tools/installed']:
            (root / name).mkdir(parents=True, exist_ok=True)
        archive = root / 'own-source.tar.gz'
        archive.write_bytes(b'Own synthetic source archive payload')
        files = {}
        for name in ['default.metallib', 'Metal22.metallib', 'Metal23.metallib']:
            path = root / '.tools/installed' / name
            path.write_bytes(('Own synthetic resource ' + name).encode())
            files[name] = package.digest(path)
        config = f"""[[reference]]
name = "pcsx2-gs-metal-proof"
version = "own-v1"
commit = "own-revision"
source_url = "https://example.invalid/own-source.tar.gz"
source_sha256 = "{package.digest(archive)}"
license = "GPL-3.0-or-later"
[gs_metal]
version = "own-v1"
source_commit = "own-revision"
resources_dir = ".tools/installed"
package_resources_dir = "share/gs-metal/own-v1"
[gs_metal.files]
"""
        config += '\n'.join(f'{json.dumps(name)} = {json.dumps(checksum)}'
                            for name, checksum in files.items()) + '\n'
        (root / 'third_party/pins.toml').write_text(config)
        (root / 'native/gs_wgpu/source.json').write_text(json.dumps({
            'pcsx2_commit': 'own-revision', 'archive_sha256': package.digest(archive)}))
        return archive

    def test_native_inputs_and_inventory_bind_every_source_shader_and_revision(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            archive = self.inputs(root)
            native, rows = package.native_gs_inputs(root, archive)
            original = {str(source): package.digest(source) for source, _, _ in rows}
            output = root / 'output'
            for name in ['third_party/pins.toml', 'native/gs_wgpu/source.json']:
                package.copy_regular(root / name, output / name)
            package.copy_native_gs_inputs(rows, output)
            files = {str(path.relative_to(output)): {'sha256': package.digest(path),
                     'mode': path.stat().st_mode & 0o777}
                     for path in output.rglob('*') if path.is_file()}
            metadata = {'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                        'notarized': False, 'native_gs': native, 'files': files}
            (output / 'package.json').write_text(json.dumps(metadata))
            self.assertEqual(package.verify(output), metadata)
            self.assertEqual(package.verify(output, installed=True), metadata)
            self.assertEqual(len(native['files']), 4)
            self.assertFalse(native['build_headers_libraries_bundled'])
            self.assertTrue(all(package.digest(Path(name)) == checksum
                                for name, checksum in original.items()))
            metadata['native_gs']['default_backend_changed'] = True
            (output / 'package.json').write_text(json.dumps(metadata))
            with self.assertRaisesRegex(ValueError, 'requires bundled build headers and libraries'):
                package.verify(output)
            metadata['native_gs']['default_backend_changed'] = False
            metadata['native_gs']['source_commit'] = 'different-revision'
            (output / 'package.json').write_text(json.dumps(metadata))
            with self.assertRaisesRegex(ValueError, 'GS package identity'):
                package.verify(output)

    def test_bad_or_linked_source_archive_is_refused_before_copy(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            archive = self.inputs(root)
            original = archive.read_bytes()
            archive.write_bytes(b'different own data')
            with self.assertRaisesRegex(ValueError, 'differs from its pin'):
                package.native_gs_inputs(root, archive)
            archive.write_bytes(original)
            link = root / 'linked-archive'
            link.symlink_to(archive)
            with self.assertRaisesRegex(ValueError, 'differs from its pin'):
                package.native_gs_inputs(root, link)
            self.assertFalse((root / 'output').exists())

    def test_present_packaged_resources_never_hide_damage_with_installed_fallback(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            archive = self.inputs(root)
            native, rows = package.native_gs_inputs(root, archive)
            destination = root / native['metal_resource_directory']
            destination.mkdir(parents=True)
            for source, name, _ in rows[1:]:
                package.copy_regular(source, root / name)
            packaged, packaged_rows = package.native_gs_inputs(root, archive)
            self.assertEqual(packaged, native)
            self.assertTrue(all(source.parent.resolve() == destination.resolve()
                                for source, _, _ in packaged_rows[1:]))
            damaged = destination / 'default.metallib'
            damaged.write_bytes(b'changed own resource')
            with self.assertRaisesRegex(ValueError, 'differs from its pin'):
                package.native_gs_inputs(root, archive)
            damaged.unlink()
            with self.assertRaisesRegex(ValueError, 'inventory differs'):
                package.native_gs_inputs(root, archive)
            # The valid developer source is still present throughout.
            self.assertTrue((root / '.tools/installed/default.metallib').is_file())

    def test_copy_rechecks_inputs_and_refuses_replacing_existing_members(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            archive = self.inputs(root)
            _, rows = package.native_gs_inputs(root, archive)
            source = rows[1][0]
            original = source.read_bytes()
            source.write_bytes(b'changed after preflight')
            output = root / 'output'
            with self.assertRaisesRegex(ValueError, 'changed during packaging'):
                package.copy_native_gs_inputs(rows, output)
            source.write_bytes(original)
            preserved = package.digest(output / rows[0][1])
            with self.assertRaisesRegex(ValueError, 'already exists'):
                package.copy_native_gs_inputs(rows, output)
            self.assertEqual(package.digest(output / rows[0][1]), preserved)

    def test_repackage_uses_only_verified_inputs_matching_the_producer_pins(self):
        with tempfile.TemporaryDirectory() as scratch:
            current = Path(scratch) / 'current'
            source = Path(scratch) / "extracted d'Ação"
            archive = self.inputs(current)
            native, rows = package.native_gs_inputs(current, archive)
            package.copy_native_gs_inputs(rows, source)
            prefix = 'share/gs-deps'
            libraries = {f'{prefix}/include/owned.h': b'own header',
                         f'{prefix}/lib/libown.1.dylib': b'own binary fixture',
                         f'{prefix}/notices/own/LICENSE': b'own notice'}
            tools_prefix = 'share/macos-tools'
            tools = {'cmake/bin/cmake': b'own cmake', 'ninja/bin/ninja': b'own ninja'}
            for name, value in libraries.items():
                path = source / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(value)
            tool_rows = []
            for name, value in tools.items():
                path = source / tools_prefix / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(value)
                path.chmod(0o755)
                tool_rows.append((path, name))
            pinned = current / 'third_party/pins.toml'
            with pinned.open('a') as stream:
                stream.write(f'''
[gs_macos_runtime]
format = 1
[gs_macos_runtime.packages.own]
version = "1"
[gs_macos_runtime.packages.own.libraries]
"libown.1.dylib" = "{package.digest(source / prefix / 'lib/libown.1.dylib')}"
[gs_macos_runtime.packages.own.notices]
LICENSE = "{package.digest(source / prefix / 'notices/own/LICENSE')}"
[macos_build_tools]
format = 1
package_prefix = "{tools_prefix}"
cmake_version = "1.2.3"
ninja_version = "1.2.3"
file_count = {len(tool_rows)}
byte_count = {sum(len(v) for v in tools.values())}
tree_sha256 = "{package.stage_macos_tools.identity(tool_rows)}"
''')
            index = package.macos_gs_dependencies.HEADER_INDEX
            header = package.digest(source / prefix / 'include/owned.h')
            (current / index).parent.mkdir(parents=True)
            (current / index).write_text(json.dumps({'format': 1, 'prefix': prefix, 'packages': {
                'own': {'version': '1', 'headers': {'owned.h': header}}}}))
            for name in ('third_party/pins.toml', 'native/gs_wgpu/source.json', index):
                package.copy_regular(current / name, source / name)
            metadata = {'schema': 1, 'platform': 'macos-aarch64', 'signing': 'ad-hoc-local',
                        'notarized': False, 'native_gs': package.native_gs_metadata(current, bundled=True),
                        'macos_build_tools': package.stage_macos_tools.metadata(current),
                        'files': package.file_inventory(source)}
            (source / 'package.json').write_text(json.dumps(metadata))
            state = source / '.work/own-card.ps2'
            state.parent.mkdir()
            state.write_bytes(b'own card')
            (actual_native, native_rows), (_, actual_tools) = package.inputs_from_package(current, source)
            self.assertEqual(actual_native, metadata['native_gs'])
            self.assertEqual({name for _, name, _ in (*native_rows, *actual_tools)},
                             set(actual_native['files']) | {tools_prefix + '/' + name for name in tools})
            self.assertTrue(all(path.is_relative_to(source.resolve()) for path, _, _ in (*native_rows, *actual_tools)))
            self.assertEqual(state.read_bytes(), b'own card')
            (candidate, _), _ = package.inputs_from_package(current, source, default_native_gs=True)
            self.assertEqual(candidate, dict(actual_native, default_backend_changed=True))
            metadata['native_gs'] = candidate
            (source / 'package.json').write_text(json.dumps(metadata))
            self.assertEqual(package.verify(source, installed=True)['native_gs'], candidate)
            (reverted, _), _ = package.inputs_from_package(current, source)
            self.assertEqual(reverted, actual_native)
            original = pinned.read_text()
            pinned.write_text(original.replace('cmake_version = "1.2.3"', 'cmake_version = "1.2.4"'))
            with self.assertRaisesRegex(ValueError, 'build tools differ from current pins'):
                package.inputs_from_package(current, source)
            pinned.write_text(original)
            (source / prefix / 'lib/libown.1.dylib').unlink()
            with self.assertRaisesRegex(ValueError, 'Package integrity differs'):
                package.inputs_from_package(current, source)
            self.assertTrue((current / '.tools/installed/default.metallib').is_file())

    def test_source_recipe_and_shader_revisions_cannot_be_mixed(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            archive = self.inputs(root)
            path = root / 'native/gs_wgpu/source.json'
            data = json.loads(path.read_text())
            data['pcsx2_commit'] = 'other-own-revision'
            path.write_text(json.dumps(data))
            with self.assertRaisesRegex(ValueError, 'revisions differ'):
                package.native_gs_inputs(root, archive)


if __name__ == '__main__':
    unittest.main()
