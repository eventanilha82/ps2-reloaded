"""Pinned source materialization must preserve raw bytes under Git CRLF settings."""
import contextlib
import importlib.util
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('owned_fetch_upstreams', ROOT / 'scripts/fetch_upstreams.py')
fetch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fetch)


class SourceMaterializationTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="ps2 source d'Ação ")
        self.addCleanup(self.temporary.cleanup)
        self.directory = Path(self.temporary.name)
        self.source = self.directory / 'original'
        self.source.mkdir()
        # Only child Git processes in this owned fixture receive these settings.
        # Existing user/system configuration is neither read nor modified.
        environment = {'GIT_CONFIG_NOSYSTEM': '1', 'GIT_CONFIG_GLOBAL': os.devnull,
                       'GIT_CONFIG_COUNT': '3', 'GIT_CONFIG_KEY_0': 'core.autocrlf',
                       'GIT_CONFIG_VALUE_0': 'true', 'GIT_CONFIG_KEY_1': 'core.eol',
                       'GIT_CONFIG_VALUE_1': 'crlf', 'GIT_CONFIG_KEY_2': 'protocol.file.allow',
                       'GIT_CONFIG_VALUE_2': 'always'}
        patch = mock.patch.dict(os.environ, environment)
        patch.start()
        self.addCleanup(patch.stop)
        self.git('init', '--quiet', str(self.source))
        self.payload = {'source.c': b'int own(void) {\n    return 37;\n}\n',
                        'numeric.bin': b'\x00owned\r\n\xff\n'}
        for name, data in self.payload.items():
            (self.source / name).write_bytes(data)
        self.git('-C', str(self.source), '-c', 'core.autocrlf=false', 'add', '.')
        self.git('-C', str(self.source), '-c', 'user.name=Owned fixture',
                 '-c', 'user.email=fixture@example.invalid', '-c', 'commit.gpgsign=false',
                 'commit', '--quiet', '-m', 'Owned pinned source')
        self.commit = self.git('-C', str(self.source), 'rev-parse', 'HEAD').strip()
        self.project = self.directory / 'consumer'
        (self.project / 'third_party').mkdir(parents=True)
        (self.project / 'third_party/pins.toml').write_text(
            '[[repository]]\nname = "own"\nurl = ' + json.dumps(self.source.resolve().as_posix()) +
            '\ncommit = ' + json.dumps(self.commit) + '\n', encoding='utf-8')

    def git(self, *args):
        return subprocess.check_output(['git', *args], text=True, encoding='utf-8', stderr=subprocess.PIPE)

    def prepare(self):
        with mock.patch.object(fetch, 'ROOT', self.project), \
             mock.patch.object(sys, 'argv', ['fetch_upstreams.py', '--sources-only']), \
             contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            fetch.main()
        return self.project / 'third_party/own'

    def test_new_checkout_retains_pinned_text_and_binary_bytes(self):
        destination = self.prepare()
        self.assertEqual(self.git('-C', str(destination), 'rev-parse', 'HEAD').strip(), self.commit)
        for name, expected in self.payload.items():
            self.assertEqual((destination / name).read_bytes(), expected, name)

    def test_existing_checkout_local_edit_is_not_rewritten(self):
        destination = self.prepare()
        path = destination / 'source.c'
        changed = b'owned existing local edit\r\n'
        path.write_bytes(changed)
        before = path.stat().st_mtime_ns
        self.prepare()
        self.assertEqual(path.read_bytes(), changed)
        self.assertEqual(path.stat().st_mtime_ns, before)


if __name__ == '__main__':
    unittest.main()
