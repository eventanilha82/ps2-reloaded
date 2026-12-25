"""Container/identity and inventory controls; headers are owned data, never code."""
import json
import os
from pathlib import Path, PureWindowsPath
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest import mock
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import package_common as common
import package_framework as package
import package_mfifo_smoke as mfifo
import package_recovery_smoke as recovery
from gs_incremental_smoke import json_result
from native_test_process import windows_job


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
    def test_mfifo_requires_the_software_adapter_and_exact_mailbox(self):
        reference = json.loads((ROOT / mfifo.REFERENCE).read_text(encoding='utf-8'))
        layout = reference['layout']
        words = [int(word, 16) for word in reference['mailbox_words']]
        expected = struct.pack(f'<{len(words)}I', *words)
        card = (ROOT / 'owned-fixture-card.ps2').resolve()
        peek = [f'[peek] {layout["mailbox"] + 4 * i:08X}: ' +
                ' '.join(f'{word:08X}' for word in words[i:i + 4]) for i in range(0, len(words), 4)]
        log = '\n'.join([
            '[GS/direct3d12-adapter] flags=2 adapter_luid=00000000:00000001 device_luid=00000000:00000001',
            '[gpu] internal scale: requested=2 effective=2 backend=GS/direct3d12',
            f'[mc] card in slot 1: {card}', '[spu2] backend=web-recomp',
            *peek, '[ee] stopped after 2 frames, 11796482 cycles: frame limit reached',
            '[GS/direct3d12] frames=2 qwords=0 primitives=0 host_errors=0',
            '[host-lifecycle] GS and surface destroyed on owner', 'EXPLICIT_STOP: AOT GS/direct3d12 returned result=0',
        ])
        options = {'backend': 'direct3d12', 'scale': 2, 'card': card}
        result = mfifo.observe(log, layout, expected, **options)
        self.assertEqual((result['mailbox_bytes'], result['mailbox_SHA256']), (784, reference['mailbox_sha256']))
        for source, replacement, reason in (
            ('flags=2', 'flags=0', 'software D3D12 adapter'),
            ('device_luid=00000000:00000001', 'device_luid=00000000:00000002', 'software D3D12 adapter'),
            ('11796482 cycles', '11796483 cycles', 'expected native run'),
            (peek[-1], peek[-1][:-8] + f'{words[-1] ^ 1:08X}', 'mailbox differs in 1/784 bytes'),
        ):
            with self.subTest(reason=reason):
                with self.assertRaisesRegex(RuntimeError, reason):
                    mfifo.observe(log.replace(source, replacement), layout, expected, **options)

    @unittest.skipUnless(shutil.which('cargo'), 'requires Cargo')
    def test_packaged_rust_flags_preserve_effective_cargo_config(self):
        cargo = [shutil.which('cargo')]
        version = subprocess.check_output([*cargo, '--version', '--verbose'], text=True, timeout=30)
        target, = [line.removeprefix('host: ') for line in version.splitlines() if line.startswith('host: ')]
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch) / 'checkout with spaces'
            config = root / '.cargo/config.toml'
            config.parent.mkdir(parents=True)
            environment = {key: value for key, value in os.environ.items() if not key.endswith('RUSTFLAGS')}
            environment['CARGO_HOME'] = str(Path(scratch) / 'cargo-home')
            caller_build = Path(scratch) / 'caller-build'
            environment['CARGO_BUILD_BUILD_DIR'] = str(caller_build)
            build = '[build]\nrustflags = ["--cfg", "build_setting"]\n'
            targets = (f'[target.{target}]\nrustflags = ["--cfg", "target_setting"]\n'
                       '[target."cfg(all())"]\nrustflags = ["--cfg", "cfg_setting"]\n')
            remaps = [f'--remap-path-prefix={prefix}=.' for prefix in dict.fromkeys((str(root), root.as_posix()))]
            for settings, expected in ((build, ['--cfg', 'build_setting']),
                                       (build + targets, ['--cfg', 'target_setting', '--cfg', 'cfg_setting'])):
                with self.subTest(expected=expected):
                    config.write_text(settings, encoding='utf-8')
                    output = common.release_cargo_environment(root, target, cargo, env=environment)
                    flags = output['CARGO_ENCODED_RUSTFLAGS'].split('\x1f')
                    self.assertCountEqual(flags[:-len(remaps)], expected)
                    self.assertEqual(flags[-len(remaps):], remaps)
                    self.assertEqual(output['CARGO_BUILD_BUILD_DIR'], str(caller_build))
                    self.assertFalse(caller_build.exists())

    def test_launcher_checkout_path_guard_checks_bytes_in_both_path_encodings(self):
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch) / 'owned-launcher'
            root = PureWindowsPath('C:/build area/checkout')
            path.write_bytes(f'{root}-tools\\src\\util.rs\0./.cache/cargo/registry/source.rs'.encode())
            common.verify_launcher_checkout_path(path, root)
            for prefix in (f'{root}\\src\\lib.rs', f'{root.as_posix()}/src/lib.rs', f'{root}\0', str(root)):
                for encoding in ('utf-8', 'utf-16-le'):
                    with self.subTest(prefix=prefix, encoding=encoding):
                        path.write_bytes(b'OWNED' + prefix.encode(encoding))
                        with self.assertRaisesRegex(ValueError, 'embeds its checkout path'):
                            common.verify_launcher_checkout_path(path, root)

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

    def test_windows_launcher_rejects_external_vc_runtime_imports(self):
        with tempfile.TemporaryDirectory() as scratch:
            inspector = Path(scratch) / 'llvm-readobj.exe'
            inspector.write_bytes(b'owned inspector fixture')
            launcher = Path(scratch) / 'ps2-reloaded.exe'
            with mock.patch.object(package.shutil, 'which', return_value=str(inspector)), \
                    mock.patch.object(package.subprocess, 'run') as read_imports:
                output = '  Name: KERNEL32.dll\n  Name: api-ms-win-crt-runtime-l1-1-0.dll\n'
                read_imports.return_value = subprocess.CompletedProcess([], 0, stdout=output)
                self.assertEqual(package.inspect_dependencies(launcher, 'windows-x86_64')['libraries'],
                                 ['KERNEL32.dll', 'api-ms-win-crt-runtime-l1-1-0.dll'])
                read_imports.return_value.stdout += '  Name: VCRUNTIME140.dll\n'
                with self.assertRaisesRegex(ValueError, 'VCRUNTIME140.dll'):
                    package.inspect_dependencies(launcher, 'windows-x86_64')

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

    def test_bundled_native_gs_requires_the_pinned_source_and_dependencies(self):
        with tempfile.TemporaryDirectory() as scratch:
            fixtures = Path(scratch).resolve() / 'archives'
            fixtures.mkdir()
            gs = fixtures / 'original-gs.tar.gz'
            gs.write_bytes(b'Owned original GS archive fixture')
            shaderc = fixtures / package.SHADERC_ARCHIVE
            shaderc.write_bytes(b'Owned Shaderc archive fixture')
            windows = fixtures / 'windows-source.zip'
            windows.write_bytes(b'Owned Windows dependency archive fixture')
            sdl = fixtures / 'sdl-source.tar.gz'
            sdl.write_bytes(b'Owned SDL archive fixture')
            source_sha = common.digest(gs)
            pins = f'''[[reference]]
name = "pcsx2-gs-metal-proof"
commit = "owned-gs"
version = "owned"
source_url = "https://example.invalid/owned-gs"
source_sha256 = "{source_sha}"
license = "GPL-3.0+"
[gs_vulkan]
source_commit = "owned-gs"
[gs_vulkan.shaderc]
archive_bytes = {shaderc.stat().st_size}
archive_sha256 = "{common.digest(shaderc)}"
[gs_direct3d12]
source_commit = "owned-gs"
[gs_windows]
source_commit = "owned-gs"
[[gs_windows.dependency]]
archive = "{windows.name}"
archive_bytes = {windows.stat().st_size}
archive_sha256 = "{common.digest(windows)}"
[[sdl_windows.dependency]]
archive = "{sdl.name}"
archive_bytes = {sdl.stat().st_size}
archive_sha256 = "{common.digest(sdl)}"
'''
            for target, (triple, backend, launcher) in package.TARGETS.items():
                with self.subTest(target=target):
                    root = Path(scratch) / target
                    for name in (*package.GS_PIN_INPUTS, launcher):
                        (root / name).parent.mkdir(parents=True, exist_ok=True)
                    (root / launcher).write_bytes(own_header(target))
                    (root / 'third_party/pins.toml').write_text(pins, encoding='utf-8')
                    recipe = root / 'native/gs_wgpu/source.json'
                    recipe.write_text(json.dumps({'pcsx2_commit': 'owned-gs', 'archive_sha256': source_sha}),
                                      encoding='utf-8')
                    spec, inputs = package.native_gs_inputs(root, target, gs, fixtures)
                    self.assertEqual(spec['source_archive'], package.GS_ARCHIVE)
                    expected = {gs, shaderc} if target.startswith('linux') else {gs, windows, sdl}
                    self.assertEqual({row[0] for row in inputs}, expected)
                    package.copy_gs_inputs(root, inputs)
                    meta = {'schema': 2, 'platform': target, 'target': triple, 'native_gs_target': backend,
                            'launcher': launcher, 'signing': 'unsigned', 'notarized': False, 'native_gs': spec}
                    index = root / 'package.json'

                    def write_inventory():
                        meta['files'] = common.file_inventory(root, windows=target.startswith('windows'))
                        meta['files'].pop('package.json', None)
                        index.write_text(json.dumps(meta), encoding='utf-8')

                    write_inventory()
                    self.assertEqual(package.verify(root)['native_gs'], spec)
                    candidate, candidate_inputs = package.native_gs_inputs(
                        root, target, gs, fixtures, default_native_gs=True)
                    self.assertEqual(candidate, dict(spec, default_backend_changed=True))
                    self.assertEqual(candidate_inputs, inputs)
                    meta['native_gs'] = candidate
                    write_inventory()
                    self.assertEqual(package.verify(root)['native_gs'], candidate)
                    candidate['default_backend_changed'] = 1
                    write_inventory()
                    with self.assertRaisesRegex(ValueError, 'identity differs from pinned archives'):
                        package.verify(root)
                    del meta['native_gs']
                    write_inventory()
                    with self.assertRaisesRegex(ValueError, 'identity differs from pinned archives'):
                        package.verify(root, installed=True)
                    meta['files'] = {name: item for name, item in meta['files'].items()
                                     if not name.startswith(package.GS_INPUTS + '/')}
                    index.write_text(json.dumps(meta), encoding='utf-8')
                    with self.assertRaisesRegex(ValueError, 'identity differs from pinned archives'):
                        package.verify(root, installed=True)
                    meta['native_gs'] = spec
                    unexpected = root / package.GS_DEPENDENCIES / 'unlisted-source.zip'
                    unexpected.write_bytes(b'Unlisted archive fixture')
                    write_inventory()
                    del meta['files'][unexpected.relative_to(root).as_posix()]
                    index.write_text(json.dumps(meta), encoding='utf-8')
                    with self.assertRaisesRegex(ValueError, 'unexpected files in its source directory'):
                        package.verify(root, installed=True)
                    write_inventory()
                    with self.assertRaisesRegex(ValueError, 'identity differs from pinned archives'):
                        package.verify(root)
                    unexpected.unlink()
                    relative = f'{package.GS_DEPENDENCIES}/{shaderc.name if target.startswith("linux") else windows.name}'
                    archive = root / relative
                    archive.write_bytes(b'x' * archive.stat().st_size)
                    write_inventory()
                    with self.assertRaisesRegex(ValueError, 'identity differs from pinned archives'):
                        package.verify(root)
                    with self.assertRaisesRegex(ValueError, 'archive differs from its pin'):
                        package.native_gs_inputs(root, target, gs, archive.parent)

    def test_inventory_paths_are_portable_and_cannot_address_outside_or_ADS(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            for name in ('', '.', './payload', 'a//b', '../outside', '/outside',
                         r'a\b', 'C:payload', 'payload:stream'):
                with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                    common.package_member(root, name)
            self.assertEqual(common.package_member(root, 'folder/payload'), root.resolve() / 'folder/payload')
            self.assertEqual(list(root.iterdir()), [])

    def test_reapply_repairs_the_partial_payload_without_copying_private_state(self):
        for target, (triple, backend, launcher) in package.TARGETS.items():
            if os.name == 'nt' and target == 'linux-x86_64':
                continue
            with self.subTest(target=target), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary).resolve()
                producer = root / ('ps2-reloaded-' + target)
                owned_launcher = producer / launcher
                owned_launcher.parent.mkdir(parents=True)
                owned_launcher.write_bytes(own_header(target))
                windows = target == 'windows-x86_64'
                metadata = {'schema': 2, 'platform': target, 'target': triple, 'native_gs_target': backend,
                            'launcher': launcher, 'signing': 'unsigned', 'notarized': False,
                            'files': common.file_inventory(producer, windows=windows)}
                (producer / 'package.json').write_text(json.dumps(metadata), encoding='utf-8')
                archive = root / ('candidate.zip' if windows else 'candidate.tar.gz')
                if windows:
                    with zipfile.ZipFile(archive, 'w') as bundle:
                        for member in producer.rglob('*'):
                            if member.is_file():
                                bundle.write(member, member.relative_to(root).as_posix())
                else:
                    with tarfile.open(archive, 'w:gz') as bundle:
                        bundle.add(producer, arcname=producer.name)

                def run(label, command, cwd, expected=0, seconds=60):
                    if command[0] == 'tar':
                        subprocess.run(command, cwd=cwd, check=True, timeout=seconds)
                        return ''
                    operation, path = command[-2:]
                    if expected == 1:
                        with self.assertRaises(ValueError) as failure:
                            package.verify(Path(path), installed=operation == '--verify-installed')
                        return str(failure.exception)
                    package.verify(Path(path), installed=operation == '--verify-installed')
                    return ''

                consumer = root / 'consumer'
                consumer.mkdir()
                recovery.extract_candidate(archive, consumer, target, run, 'initial-extract')
                project = consumer / producer.name
                state = project / '.work' / 'owned-state'
                receipt = state / 'games' / 'owned' / 'build-gs.json'
                receipt.parent.mkdir(parents=True)
                saves = state / 'saves' / 'owned' / 'owned-elf'
                receipt.write_text(json.dumps({'build': {'game_id': 'owned', 'elf_sha256': 'owned-elf',
                                                         'save_dir': str(saves)}}), encoding='utf-8')
                cache = [receipt, *(state / name for name in ('runner', 'elf', 'origin', 'aot'))]
                for member in cache[1:]:
                    member.write_bytes(f'Owned {member.name}'.encode())
                marker = project / '.work' / 'persistent-marker'
                marker.write_bytes(b'Owned marker')
                boot = {'backend': backend, 'spu2': 'pcsx2', 'cycles': 100, 'log_SHA256': 'owned'}
                with mock.patch.object(recovery, 'cached_boot', return_value=boot) as boots:
                    proof = recovery.check(archive, common.digest(archive), project, metadata, [(receipt, cache)],
                                           marker, root, run, owned_root=consumer)
                self.assertEqual(boots.call_count, 2)
                self.assertTrue(proof['actual_partial_install_rejected'])
                self.assertTrue(proof['preserved_SHA256_and_mtime'])
                self.assertEqual(proof['preserved_cached_and_persistent_files'], 7)
                self.assertEqual((project / launcher).read_bytes(), owned_launcher.read_bytes())

    def test_upgrade_replaces_only_the_managed_delta_from_a_different_revision(self):
        targets = ['windows-x86_64'] if os.name == 'nt' else list(package.TARGETS)
        for target in targets:
            with self.subTest(target=target), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary).resolve()
                triple, backend, launcher = package.TARGETS[target]
                project = root / 'consumer' / ('ps2-reloaded-' + target)
                member = root / 'producer' / project.name
                windows = target == 'windows-x86_64'
                old_revision, next_revision = '1' * 40, '2' * 40

                def make_payload(directory, revision, extra_member):
                    (directory / 'scripts').mkdir(parents=True)
                    (directory / 'scripts/package_framework.py').write_text('# Owned fixture\n', encoding='utf-8')
                    (directory / launcher).parent.mkdir(parents=True)
                    # A release can change the packaged files without relinking the CLI.
                    (directory / launcher).write_bytes(own_header(target) + (old_revision if windows else revision).encode())
                    (directory / extra_member).write_bytes(extra_member.encode())
                    metadata = {'schema': 2, 'platform': target, 'target': triple, 'native_gs_target': backend,
                                'launcher': launcher, 'signing': 'unsigned', 'notarized': False,
                                'source_commit': revision, 'source_worktree_dirty': False,
                                'files': common.file_inventory(directory, windows=windows)}
                    (directory / 'package.json').write_text(json.dumps(metadata), encoding='utf-8')
                    return metadata

                previous = make_payload(project, old_revision, 'retired-managed.txt')
                replacement = make_payload(member, next_revision, 'new-managed.txt')
                archive = root / ('update.zip' if windows else 'update.tar.gz')
                if windows:
                    with zipfile.ZipFile(archive, 'w') as bundle:
                        for path in member.rglob('*'):
                            if path.is_file():
                                bundle.write(path, path.relative_to(member.parent).as_posix())
                else:
                    with tarfile.open(archive, 'w:gz') as bundle:
                        bundle.add(member, arcname=member.name)
                self.assertEqual(recovery.read_archive_catalog(archive, project.name, target), replacement)
                state = project / '.work/native'
                receipt = state / 'games/owned/build-gs.json'
                receipt.parent.mkdir(parents=True)
                card = state / 'saves/owned/elf/card.ps2'
                card.parent.mkdir(parents=True)
                card.write_bytes(b'Owned card to preserve')
                receipt.write_text(json.dumps({'build': {'game_id': 'owned', 'elf_sha256': 'elf',
                                                         'save_dir': str(card.parent)}}), encoding='utf-8')
                cache = [receipt, *(state / name for name in ('runner', 'elf', 'origin', 'aot'))]
                for item in cache[1:]:
                    item.write_bytes(item.name.encode())
                marker = project / '.work/marker'
                marker.write_bytes(b'Owned marker')
                unknown = project / 'new-managed.txt'
                unknown.write_bytes(b'Private file at a newly managed name')

                def run(label, command, cwd, expected=0, seconds=60):
                    if command[0] == 'tar':
                        subprocess.run(command, cwd=cwd, check=True, timeout=seconds)
                        return ''
                    operation, path = command[-2:]
                    if expected == 1:
                        with self.assertRaises(ValueError) as failure:
                            package.verify(Path(path), installed=operation == '--verify-installed')
                        return str(failure.exception)
                    package.verify(Path(path), installed=operation == '--verify-installed')
                    return ''

                def upgrade(profile=(receipt, cache), marker_path=marker):
                    return recovery.check_upgrade(archive, common.digest(archive), project, previous,
                                                  next_revision, [profile], marker_path, root, run,
                                                  owned_root=project.parent)

                boot = {'backend': backend, 'spu2': 'pcsx2', 'cycles': 100, 'log_SHA256': 'owned'}
                with mock.patch.object(recovery, 'cached_boot', return_value=boot) as boots:
                    with self.assertRaisesRegex(RuntimeError, 'collide with existing installation content'):
                        upgrade()
                    self.assertEqual(package.verify(project, installed=True), previous)
                    self.assertEqual(unknown.read_bytes(), b'Private file at a newly managed name')
                    unknown.rename(state / 'collision-preserved')
                    sibling = project.parent / 'sibling-installation.json'
                    sibling.write_bytes(receipt.read_bytes())
                    with self.assertRaises(ValueError):
                        upgrade(profile=(sibling, cache))
                    with self.assertRaisesRegex(RuntimeError, 'overlap a protected cache, card or marker'):
                        upgrade(marker_path=project / 'package.json')
                    boot_output = state / 'launcher.log'
                    boot_output.write_bytes(b'Owned boot log')
                    with self.assertRaisesRegex(RuntimeError, 'marker must be independent'):
                        upgrade(marker_path=boot_output)
                    linked_card = state / 'card-alias.ps2'
                    os.link(card, linked_card)
                    try:
                        with self.assertRaisesRegex(RuntimeError, 'memory card must not be hardlinked'):
                            upgrade()
                    finally:
                        linked_card.unlink()
                    boots.assert_not_called()
                    self.assertEqual(package.verify(project, installed=True), previous)
                    result = upgrade()
                self.assertEqual(boots.call_count, 2)
                self.assertEqual(result['from_source'], old_revision)
                self.assertEqual(result['to_source'], next_revision)
                self.assertTrue(result['mixed_manifest_rejected'])
                self.assertEqual(result['preserved_cached_and_persistent_files'], 7)
                self.assertEqual([result[key] for key in ('changed_managed_files', 'added_managed_files',
                                                          'retired_managed_files')], [0 if windows else 1, 1, 1])
                self.assertEqual(package.verify(project, installed=True), replacement)
                self.assertEqual((project / 'new-managed.txt').read_bytes(), b'new-managed.txt')
                self.assertFalse((project / 'retired-managed.txt').exists())
                self.assertEqual(card.read_bytes(), b'Owned card to preserve')

    def test_upgrade_logs_cannot_mutate_either_candidate_directory(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary).resolve()
            previous, candidate = root / 'previous', root / 'candidate'
            previous.mkdir()
            candidate.mkdir()
            recovery_args = [sys.executable, '-B', str(ROOT / 'scripts/package_recovery_smoke.py'),
                             '--previous', str(previous), '--candidate', str(candidate),
                             '--project', str(root / 'test-install'), '--receipt', str(root / 'build-gs.json'),
                             '--marker', str(root / 'marker')]
            smoke_args = [sys.executable, '-B', str(ROOT / 'scripts/package_smoke.py'),
                          '--upgrade', str(previous), str(candidate)]
            if os.name == 'nt':
                smoke_args += ['--vcvars', str(root / 'vcvars.bat'), '--windows-proof-driver', str(root / 'driver.exe'),
                               '--supervisor', str(root / 'supervisor.exe')]
            rejected = [previous / 'logs', candidate / 'logs']
            case_alias = root / 'PREVIOUS'
            if case_alias.is_dir() and case_alias.samefile(previous):
                rejected.append(case_alias / 'logs')
            commands = [recovery_args]
            try:
                package.native_platform()
            except ValueError:
                pass
            else:
                commands.append(smoke_args)
            for args in commands:
                for work in rejected:
                    with self.subTest(script=args[2], work=work):
                        checked = subprocess.run([*args, '--work', str(work)], capture_output=True, text=True, timeout=20)
                        self.assertEqual(checked.returncode, 2)
                        self.assertIn('--work must be outside both candidate directories', checked.stderr)
                        self.assertFalse(work.exists())
            if smoke_args in commands:
                for directory in (previous, candidate):
                    with self.subTest(temporary=directory):
                        env = dict(os.environ, TMPDIR=str(directory), TEMP=str(directory), TMP=str(directory))
                        work = root / 'safe-logs'
                        checked = subprocess.run([*smoke_args, '--work', str(work), '--keep-consumer'],
                                                 env=env, capture_output=True, text=True, timeout=20)
                        self.assertEqual(checked.returncode, 2)
                        self.assertIn('Temporary directory must be outside both candidate directories', checked.stderr)
                        self.assertEqual(list(directory.iterdir()), [])
                        self.assertFalse(work.exists())

    def test_cached_recovery_requires_the_card_that_was_frozen(self):
        with tempfile.TemporaryDirectory() as temporary:
            state = Path(temporary).resolve()
            logs = state / 'logs'
            logs.mkdir()
            card = state / 'expected.ps2'
            other = state / 'other.ps2'
            card.write_bytes(b'Owned card')
            other.write_bytes(b'Another owned card')
            receipt = {'build': {'game_id': 'owned'}, 'backend': 'vulkan', 'spu2': 'pcsx2'}
            context = (state, receipt, card, set())
            metadata = state / 'package.json'
            metadata.write_text('{}', encoding='utf-8')
            commands = {}

            def run(label, command, cwd, seconds):
                commands[label] = command
                if 'verify' in command:
                    return
                mounted = str(other) if label == 'wrong' else str(card)
                if label == 'unformatted':
                    mounted += ' (new, unformatted)'
                (logs / f'{label}.log').write_text(
                    f'[mc] card in slot 1: {mounted}\n'
                    '[gpu] internal scale: requested=1 effective=1 backend=GS/vulkan\n'
                    '[spu2] backend=pcsx2\n[ee] stopped after 8 frames, 100 cycles: frame limit reached\n'
                    '[aot] vu1_interpreted_calls=0\n[host-lifecycle] GS and surface destroyed on owner\n'
                    'EXPLICIT_STOP: AOT GS/vulkan returned result=0\n', encoding='utf-8')

            for label in ('wrong', 'unformatted'):
                with self.subTest(label=label), self.assertRaisesRegex(RuntimeError, 'did not mount the preserved card'):
                    recovery.cached_boot(state, state / 'launcher', context, state, run, label)
            result = recovery.cached_boot(state, state / 'launcher', context, state, run, 'expected')
            self.assertEqual(result['cycles'], 100)
            self.assertIn('--native-gs', commands['expected-verify'])
            self.assertIn('--native-gs', commands['expected'])
            metadata.write_text('{"native_gs":{"default_backend_changed":true}}', encoding='utf-8')
            self.assertEqual(recovery.cached_boot(state, state / 'launcher', context, state, run, 'default')['cycles'], 100)
            self.assertNotIn('--native-gs', commands['default-verify'])
            self.assertNotIn('--native-gs', commands['default'])

            if os.name != 'nt':
                destination = state / 'other-logs'
                logs.rename(destination)
                logs.symlink_to(destination, target_is_directory=True)
                run_with_link = mock.Mock(side_effect=run)
                with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                    recovery.cached_boot(state, state / 'launcher', context, state, run_with_link, 'linked')
                run_with_link.assert_not_called()
                self.assertFalse((destination / 'linked.log').exists())
                logs.unlink()
                destination.rename(logs)
                locks = state / 'locks'
                locks.mkdir()
                (locks / 'owned.lock').symlink_to(other)
                with self.assertRaisesRegex(ValueError, 'Unsafe package member'):
                    recovery.cached_boot(state, state / 'launcher', context, state, run_with_link, 'linked-lock')
                (locks / 'owned.lock').unlink()
                os.link(other, state / 'launcher.log')
                with self.assertRaisesRegex(RuntimeError, 'Cached boot output must not be hardlinked'):
                    recovery.cached_boot(state, state / 'launcher', context, state, run_with_link, 'linked-SDK-log')
                run_with_link.assert_not_called()

    def test_native_job_keeps_cancellation_distinct_from_a_cli_exit(self):
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary).resolve()
            supervisor = work / 'own job adapter.exe'
            stage = work / "owned d'Ação"
            command = ['own cli.exe', 'compile-vu', 'owned', str(work / 'VU inputs')]
            ownership = {'root_reaped': True, 'tree_closed': True, 'supervisor': 'native-build-job'}
            completed = subprocess.CompletedProcess([], 0, json.dumps(ownership | {
                'stage': str(stage), 'cancelled_after_prepare': True}), '')
            (work / 'cancel.log').write_text('Owned stage preparation\n', encoding='utf-8')
            with mock.patch('native_test_process.subprocess.run', return_value=completed) as process:
                record, output = windows_job(supervisor, 'cancel', command, work, work, {}, 60, cancel_stage=stage)
            self.assertNotIn('exit', record)
            self.assertTrue(record['cancelled_after_prepare'])
            self.assertEqual(output, 'Owned stage preparation\n')
            self.assertEqual(process.call_args.args[0], [str(supervisor), '--cancel-on-prepared-stage', str(stage),
                             str(work / 'cancel.log'), '60', str(work), *command])
            completed.stdout = json.dumps(ownership | {'exit': 0, 'tree_closed': False})
            with mock.patch('native_test_process.subprocess.run', return_value=completed):
                with self.assertRaisesRegex(RuntimeError, 'did not confirm complete cleanup'):
                    windows_job(supervisor, 'unclosed', command, work, work, {}, 60)

    def test_incremental_receipt_accepts_combined_native_progress_and_json(self):
        receipt = {'build': {'game_id': 'owned'}}
        output = f'Recompiling owned with native GS/direct3d12.\n{json.dumps(receipt)}\n'
        self.assertEqual(json_result(output), receipt)
        with self.assertRaises(ValueError):
            json_result(output + 'Unexpected additional output\n')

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
