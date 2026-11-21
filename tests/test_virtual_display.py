"""Process and readiness contracts; uses a fake server, never opens a window."""
import importlib.util
import json
import os
import signal
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('virtual_display', Path(__file__).resolve().parents[1] / 'scripts/virtual_display.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class VirtualDisplayTests(unittest.TestCase):
    def exercise(self, mode):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        directory = Path(temp.name)
        script = directory / 'server.py'
        script.write_text('import os,sys,time\n'
                          'fd=int(sys.argv[sys.argv.index("-displayfd")+1])\n'
                          'mode=sys.argv[1]\n'
                          'if mode != "silent": os.write(fd,b"91\\n" if mode == "ready" else b"bad\\n"); os.close(fd)\n'
                          'time.sleep(30)\n')
        return directory, module.x11(directory, os.environ.copy(), server=(sys.executable, str(script), mode),
                                     timeout=.15 if mode == 'silent' else 5)

    def assert_closed(self, directory):
        record = json.loads((directory / 'X11-server-process.json').read_text())
        self.assertTrue(record['reaped'])
        self.assertTrue(record['group_absent'])
        self.assertFalse(record['forced_kill'])
        with self.assertRaises(ProcessLookupError):
            os.killpg(record['pgid'], 0)
        return record

    def test_success_and_body_failure_both_reap_the_server(self):
        for fail in (False, True):
            with self.subTest(fail=fail):
                directory, context = self.exercise('ready')
                try:
                    with context as env:
                        self.assertEqual(env['DISPLAY'], ':91')
                        self.assertEqual(env['SDL_VIDEODRIVER'], 'x11')
                        if fail:
                            raise LookupError('guest failed')
                except LookupError as error:
                    self.assertTrue(fail)
                    self.assertEqual(str(error), 'guest failed')
                record = self.assert_closed(directory)
                self.assertTrue(record['ready'])

    def test_readiness_deadline_reaps_a_silent_server(self):
        directory, context = self.exercise('silent')
        with self.assertRaisesRegex(TimeoutError, 'readiness deadline'):
            with context:
                self.fail('Server never signaled readiness')
        self.assertFalse(self.assert_closed(directory)['ready'])

    def test_invalid_readiness_reaps_the_server(self):
        directory, context = self.exercise('bad')
        with self.assertRaisesRegex(RuntimeError, 'invalid display'):
            with context:
                self.fail('Malformed display was accepted')
        self.assertFalse(self.assert_closed(directory)['ready'])

    def test_server_death_during_the_body_is_not_a_successful_shutdown(self):
        directory, context = self.exercise('ready')
        original = module.subprocess.Popen
        children = []
        def capture(*args, **kwargs):
            child = original(*args, **kwargs)
            children.append(child)
            return child
        with patch.object(module.subprocess, 'Popen', side_effect=capture):
            with self.assertRaisesRegex(RuntimeError, 'exited before requested shutdown'):
                with context:
                    children[0].terminate()
                    children[0].wait(timeout=5)
        record = self.assert_closed(directory)
        self.assertTrue(record['ready'])
        self.assertEqual(record['exit_before_shutdown'], -signal.SIGTERM)
