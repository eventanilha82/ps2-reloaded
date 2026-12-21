"""Run and bind the incremental lifecycle to the native package under test."""
import json
from pathlib import Path
import platform
import sys

from package_common import digest


def consumer_command(project, cli, archive, work, *, spu2_option='pcsx2', package_default=False):
    if package_default and spu2_option is not None:
        raise ValueError('The package-default proof must use the ordinary SPU2 selection')
    command = [sys.executable, str(project / 'scripts/gs_incremental_smoke.py'), '--project', str(project),
               '--cli', str(cli), '--source-archive', str(archive), '--spu2', spu2_option or 'default',
               '--work', str(work)]
    if package_default:
        command.append('--package-default')
    return command


def verify_consumer_result(project, cli, archive, work, backend, *, spu2_option='pcsx2', package_default=False):
    report = work / 'result.json'
    result = json.loads(report.read_text(encoding='utf-8'))
    processes = json.loads((work / 'processes.json').read_text(encoding='utf-8'))
    cancellation = result['actual_mid_build_cancellation']
    if sys.platform == 'win32':
        ownership = all(row.get('root_reaped') is True and row.get('tree_closed') is True
                        for row in processes)
        cancelled = cancellation in processes and cancellation.get('cancelled_after_prepare') is True
    else:
        ownership = all(row.get('reaped') is True and row.get('group_absent') is True and
                        row.get('forced_kill') is False for row in processes)
        cancelled = (cancellation.get('SIGINT_sent_to_owned_CLI') is True and
                     cancellation['cleanup']['complete'] is True and cancellation['cleanup']['needed'] is False)
    # Older package scripts were invoked with an explicit PCSX2 option.
    initial_option = result.get('initial_build_spu2_option', 'pcsx2')
    if (result.get('passed') is not True or result['backend'] != backend or
            result.get('package_native_default', False) is not package_default or
            result['SPU2'] != (spu2_option or 'web-recomp') or initial_option != spu2_option or
            result['host_os'] != sys.platform or result['host_arch'] != platform.machine() or
            result['CLI_SHA256'] != digest(cli) or result['source_archive_SHA256'] != digest(archive) or
            result['script_SHA256'] != digest(project / 'scripts/gs_incremental_smoke.py') or
            Path(result['state']).resolve() != work.resolve() / 'state' or
            [row['VU_interpreted_calls'] for row in result['observations']] != [1, 0, 0] or
            [row['format'] for row in result['native_selections']] != [2, 3, 3] or
            result['mounted_card_SHA256_mtime_preserved'] is not True or
            result['whole_owned_RAM_and_cycles_equal'] is not True or
            not processes or len(processes) != result['processes_reaped'] or not ownership or not cancelled or
            any('expected_exit' not in row or row.get('exit') != row['expected_exit'] for row in processes)):
        raise RuntimeError('Incremental result does not bind the extracted package and native update checks')
    return {'report': result, 'report_SHA256': digest(report),
            'retained_report': 'native-reports/incremental/result.json'}
