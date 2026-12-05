"""Windows Job adapter shared by the native consumer tests."""
import json
import subprocess


def windows_job(supervisor, label, command, cwd, work, environment, seconds, *, cancel_stage=None):
    log = work / (label + '.log')
    argv = [str(supervisor)]
    if cancel_stage is not None:
        argv.extend(('--cancel-on-prepared-stage', str(cancel_stage)))
    argv.extend((str(log), str(seconds), str(cwd), *command))
    # Killing the adapter closes its non-inheritable handle to the owned Job.
    completed = subprocess.run(argv, env=environment, cwd=cwd, capture_output=True,
                               text=True, encoding='utf-8', timeout=seconds + 20)
    output = log.read_text(encoding='utf-8') if log.exists() else ''
    if completed.returncode:
        raise RuntimeError(f'{label}: {completed.stderr[-2000:]} {output[-2000:]}')
    record = json.loads(completed.stdout)
    if (record.get('supervisor') != 'native-build-job' or record.get('root_reaped') is not True or
            record.get('tree_closed') is not True):
        raise RuntimeError('Windows build Job did not confirm complete cleanup')
    return record, output
