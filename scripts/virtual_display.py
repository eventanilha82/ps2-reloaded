"""A private X11 test server with explicit ownership, readiness and teardown."""
from contextlib import contextmanager
import json
import os
from pathlib import Path
import select
import signal
import subprocess
import sys
import time


def _group_exists(pid):
    try:
        os.killpg(pid, 0)
    except ProcessLookupError:
        return False
    return True


@contextmanager
def x11(directory, env, *, server=('Xvfb',), timeout=10):
    """Keep Xvfb as a direct child so minimal container PID1 need not reap it."""
    directory = Path(directory)
    read_fd, write_fd = os.pipe()
    child = None
    record = {'ready': False, 'display': None}
    try:
        with (directory / 'X11-server.stdout').open('xb') as out, (directory / 'X11-server.stderr').open('xb') as err:
            command = [*server, '-displayfd', str(write_fd), '-screen', '0', '1280x1024x24', '-nolisten', 'tcp']
            child = subprocess.Popen(command, env=env, stdin=subprocess.DEVNULL,
                                     stdout=out, stderr=err, pass_fds=(write_fd,), start_new_session=True)
            record.update(pid=child.pid, pgid=child.pid, command=command)
            os.close(write_fd)
            write_fd = None
            os.set_blocking(read_fd, False)
            deadline = time.monotonic() + timeout
            value = bytearray()
            while b'\n' not in value:
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError('X11 server readiness deadline exceeded')
                ready, _, _ = select.select([read_fd], [], [], min(remaining, .1))
                if ready:
                    data = os.read(read_fd, 32)
                    if not data:
                        raise RuntimeError('X11 server exited before readiness')
                    value.extend(data)
                    if len(value) > 16:
                        raise RuntimeError('X11 server returned an invalid display')
                if child.poll() is not None:
                    raise RuntimeError('X11 server stopped during readiness')
            number = bytes(value)
            if not number.endswith(b'\n') or not number[:-1].isdigit():
                raise RuntimeError('X11 server returned an invalid display')
            display = ':' + str(int(number[:-1]))
            record.update(ready=True, display=display)
            yield dict(env, DISPLAY=display, SDL_VIDEODRIVER='x11')
    finally:
        os.close(read_fd)
        if write_fd is not None:
            os.close(write_fd)
        if child is not None:
            prior_exit = child.poll()
            record['exit_before_shutdown'] = prior_exit
            forced = False
            for requested_signal, grace in ((signal.SIGTERM, 3), (signal.SIGKILL, 2)):
                if child.poll() is not None and not _group_exists(child.pid):
                    break
                forced |= requested_signal == signal.SIGKILL
                try:
                    os.killpg(child.pid, requested_signal)
                except ProcessLookupError:
                    pass
                deadline = time.monotonic() + grace
                while time.monotonic() < deadline:
                    child.poll()  # Reap our direct child, including after SIGTERM.
                    if child.returncode is not None and not _group_exists(child.pid):
                        break
                    time.sleep(.02)
            record.update(exit=child.poll(), reaped=child.returncode is not None,
                          group_absent=not _group_exists(child.pid), forced_kill=forced)
            (directory / 'X11-server-process.json').write_text(json.dumps(record, indent=2) + '\n')
            if sys.exc_info()[0] is not None or prior_exit is not None or not record['reaped'] or not record['group_absent'] or forced:
                for stream in ('stdout', 'stderr'):
                    path = directory / ('X11-server.' + stream)
                    with path.open('rb') as source:
                        source.seek(max(0, path.stat().st_size - 8192))
                        print(f'[X11 server {stream}]\n' + source.read(8192).decode(errors='replace'), file=sys.stderr)
            if not record['reaped'] or not record['group_absent'] or forced:
                raise RuntimeError('X11 test server cleanup failed')
            if prior_exit is not None:
                raise RuntimeError('X11 test server exited before requested shutdown')
