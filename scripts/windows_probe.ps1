# SPDX-License-Identifier: MIT
# Use installed tools only. The native CLI is separate from the pending GS/game builder.
[CmdletBinding()]
param([string]$UpgradePrevious, [string]$UpgradeCandidate, [switch]$DefaultNativeGS)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows -or -not [Environment]::Is64BitProcess) {
    throw 'Requires a native Windows x86_64 PowerShell process.'
}
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$work = Join-Path $repo ('.work/windows-native/' + [Guid]::NewGuid().ToString('N'))
$upgradeRequested = $PSBoundParameters.ContainsKey('UpgradePrevious') -or $PSBoundParameters.ContainsKey('UpgradeCandidate')
if ($upgradeRequested) {
    if ($DefaultNativeGS) { throw 'Choose the default GS profile when producing the candidate.' }
    if ([string]::IsNullOrWhiteSpace($UpgradePrevious) -or [string]::IsNullOrWhiteSpace($UpgradeCandidate)) {
        throw 'Supply both verified Windows delivery pairs.'
    }
    $previousPair = (Resolve-Path -LiteralPath $UpgradePrevious).Path
    $candidatePair = (Resolve-Path -LiteralPath $UpgradeCandidate).Path
    $installedPython = (Get-Command python.exe -CommandType Application | Select-Object -First 1).Source
    $checkPaths = @'
from pathlib import Path
import sys

previous, candidate, work, target, cache, temporary = (Path(name).resolve() for name in sys.argv[1:])

def within(path, directory):
    return directory.is_dir() and any(parent.is_dir() and parent.samefile(directory)
                                      for parent in (path, *path.parents))

for pair in (previous, candidate):
    if (any(within(root, pair) for root in (work, target, cache, temporary)) or
            any(within(pair, root) for root in (target, cache))):
        raise SystemExit('Windows proof output must be outside both candidate directories')
'@
    & $installedPython -B -c $checkPaths $previousPair $candidatePair $work `
        (Join-Path $repo 'target') (Join-Path $repo '.cache/cargo') ([IO.Path]::GetTempPath())
    if ($LASTEXITCODE -ne 0) { throw 'Windows proof outputs overlap a delivery pair or could not be verified.' }
}
$null = New-Item -ItemType Directory -Path $work
$utf8 = [Text.UTF8Encoding]::new($false)
$records = [Collections.Generic.List[object]]::new()

function Invoke-ProbeStep {
    param([string]$Name, [string]$Executable, [string[]]$Arguments, [int]$Seconds = 60,
          [string]$WorkingDirectory = $repo, [int]$ExpectedExit = 0, [switch]$AllowPinnedFetch, [hashtable]$Environment = @{})
    $info = [Diagnostics.ProcessStartInfo]::new()
    $info.FileName = $Executable
    $info.WorkingDirectory = $WorkingDirectory
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.Environment['RUSTUP_AUTO_INSTALL'] = '0'
    $info.Environment['REA_NO_FETCH'] = $(if ($AllowPinnedFetch) { '0' } else { '1' })
    # Windows counterpart of scripts/cargo.sh: keep dependencies/builds private.
    $info.Environment['CARGO_HOME'] = Join-Path $repo '.cache/cargo'
    $info.Environment['CARGO_TARGET_DIR'] = Join-Path $repo 'target'
    $info.Environment['PYTHONUTF8'] = '1'
    $info.Environment['PYTHONDONTWRITEBYTECODE'] = '1'
    foreach ($entry in $Environment.GetEnumerator()) { $info.Environment[$entry.Key] = [string]$entry.Value }
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $info.StandardOutputEncoding = $utf8
    $info.StandardErrorEncoding = $utf8
    foreach ($argument in $Arguments) { $info.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $info
    $started = [DateTimeOffset]::UtcNow
    $timedOut = $false
    try {
        if (-not $process.Start()) { throw "Could not start $Name" }
        $outputTask = $process.StandardOutput.ReadToEndAsync()
        $errorTask = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit($Seconds * 1000)) {
            $timedOut = $true
            $process.Kill($true)
            if (-not $process.WaitForExit(5000)) { throw "Could not reap $Name" }
        }
        if (-not [Threading.Tasks.Task]::WaitAll(
            [Threading.Tasks.Task[]]@($outputTask, $errorTask), 5000)) {
            throw "Output streams did not close after $Name exited."
        }
        $output = $outputTask.GetAwaiter().GetResult()
        $errors = $errorTask.GetAwaiter().GetResult()
        [IO.File]::WriteAllText((Join-Path $work "$Name.stdout"), $output, $utf8)
        [IO.File]::WriteAllText((Join-Path $work "$Name.stderr"), $errors, $utf8)
        $record = [ordered]@{
            name = $Name; executable = $Executable; arguments = $Arguments
            pid = $process.Id; exit = $process.ExitCode; expected_exit = $ExpectedExit; timed_out = $timedOut
            root_reaped = $process.HasExited; started_UTC = $started.ToString('o')
        }
        $records.Add($record)
        [IO.File]::WriteAllText((Join-Path $work 'processes.json'),
            (ConvertTo-Json -InputObject @($records.ToArray()) -Depth 8), $utf8)
        if ($timedOut -or $process.ExitCode -ne $ExpectedExit) {
            Write-Host $output
            Write-Host $errors
            throw "$Name failed; exit=$($process.ExitCode), timeout=$timedOut"
        }
        return $output
    } finally { $process.Dispose() }
}

function Assert-NativeAmd64 {
    param([string]$Path)
    $data = [IO.File]::ReadAllBytes($Path)
    if ($data.Length -lt 256 -or $data[0] -ne 0x4d -or $data[1] -ne 0x5a) { throw "Not a PE executable: $Path" }
    $pe = [BitConverter]::ToInt32($data, 0x3c)
    if ($pe -lt 0 -or $pe -gt $data.Length - 26 -or
        [BitConverter]::ToUInt32($data, $pe) -ne 0x4550 -or
        [BitConverter]::ToUInt16($data, $pe + 4) -ne 0x8664 -or
        [BitConverter]::ToUInt16($data, $pe + 24) -ne 0x20b) { throw "Not PE32+ AMD64: $Path" }
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) { throw 'Installed vswhere is missing.' }
$visualStudio = (Invoke-ProbeStep -Name 'visual-studio' -Executable $vswhere -Arguments @(
    '-version', '[17.0,18.0)', '-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64',
    '-property', 'installationPath')).Trim()
$vcvars = Join-Path $visualStudio 'VC/Auxiliary/Build/vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars -PathType Leaf)) { throw 'Installed VS2022 x64 MSVC environment is missing for this preflight profile.' }
$tools = [ordered]@{}
foreach ($entry in @(
    @{ name = 'clang-cl'; command = 'clang-cl.exe'; arguments = @('--version') },
    @{ name = 'cmake'; command = 'cmake.exe'; arguments = @('--version') },
    @{ name = 'ninja'; command = 'ninja.exe'; arguments = @('--version') },
    @{ name = 'rustc'; command = 'rustc.exe'; arguments = @('-Vv') },
    @{ name = 'cargo'; command = 'cargo.exe'; arguments = @('-V') },
    @{ name = 'python'; command = 'python.exe'; arguments = @('--version') },
    @{ name = 'tar'; command = 'tar.exe'; arguments = @('--version') },
    @{ name = 'curl'; command = 'curl.exe'; arguments = @('--version') }
)) {
    $command = (Get-Command $entry.command -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
    # Query installed defaults outside the checkout so a future repository
    # rust-toolchain override cannot cause an installation during inventory.
    $version = Invoke-ProbeStep -Name $entry.name -Executable $command -Arguments $entry.arguments -WorkingDirectory ([IO.Path]::GetTempPath())
    $tools[$entry.name] = [ordered]@{
        path = $command; version = $version.Trim(); SHA256 = (Get-FileHash -LiteralPath $command -Algorithm SHA256).Hash.ToLowerInvariant()
    }
}
if ($upgradeRequested) {
    $null = Invoke-ProbeStep -Name 'Upgrade-instrument-build' -Executable $tools['cargo'].path -Arguments @(
        'build', '--release', '--locked', '--target', 'x86_64-pc-windows-msvc', '-p', 'ps2-reloaded',
        '--example', 'windows_iso_proof', '--example', 'supervised_command') -Seconds 600
    $examples = Join-Path $repo 'target/x86_64-pc-windows-msvc/release/examples'
    $driver = Join-Path $examples 'windows_iso_proof.exe'
    $supervisor = Join-Path $examples 'supervised_command.exe'
    Assert-NativeAmd64 -Path $driver
    Assert-NativeAmd64 -Path $supervisor
    $output = Invoke-ProbeStep -Name 'Native-package-upgrade' -Executable $tools['python'].path -Arguments @(
        (Join-Path $repo 'scripts/package_smoke.py'), '--upgrade', $previousPair, $candidatePair,
        '--work', (Join-Path $work 'framework-upgrade'), '--supervisor', $supervisor,
        '--windows-proof-driver', $driver, '--vcvars', $vcvars) -Seconds 1800
    $report = $output | ConvertFrom-Json
    $upgrade = $report.native_cross_revision_upgrade
    if ($report.passed -ne $true -or $upgrade.platform -cne 'windows-x86_64' -or
        $upgrade.mixed_manifest_rejected -ne $true -or $upgrade.preserved_SHA256_and_mtime -ne $true -or
        $upgrade.preserved_cached_and_persistent_files -ne 13 -or
        (($upgrade.after.spu2 | Sort-Object) -join ',') -cne 'pcsx2,web-recomp') {
        throw 'Missing cross-revision recovery of both cached Windows runners.'
    }
    $luidByMixer = @{}
    foreach ($native in $report.native_ISO_consumer.reports) {
        $luidByMixer[$native.SPU2] = $native.actual_software_adapter_LUID
    }
    $adapterMarker = '(?m)^\[GS/direct3d12-adapter\] flags=(\d+) adapter_luid=([0-9a-f]{8}:[0-9a-f]{8}) device_luid=([0-9a-f]{8}:[0-9a-f]{8})\r?$'
    $warpChecks = foreach ($phase in @('before', 'after')) {
        $runs = @($upgrade.$phase)
        for ($i = 0; $i -lt $runs.Count; $i++) {
            $run = $runs[$i]
            $log = Join-Path $work ('framework-upgrade/upgrade-{0}-{1}-native.log' -f $phase, ($i + 1))
            $hash = (Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash.ToLowerInvariant()
            $found = [regex]::Matches([IO.File]::ReadAllText($log, $utf8), $adapterMarker)
            if ($hash -cne $run.log_SHA256 -or $found.Count -ne 1 -or
                ([int]$found[0].Groups[1].Value -band 2) -eq 0 -or
                $found[0].Groups[2].Value -cne $found[0].Groups[3].Value -or
                $found[0].Groups[2].Value -cne $luidByMixer[$run.spu2]) {
                throw "Upgrade boot did not use its verified WARP adapter: $phase $($run.spu2)"
            }
            [ordered]@{ phase = $phase; mixer = $run.spu2; LUID = $luidByMixer[$run.spu2]; log_SHA256 = $hash }
        }
    }
    if ($warpChecks.Count -ne 4) { throw 'Missing a before/after WARP observation for either mixer.' }
    Write-Host ('WINDOWS_UPGRADE_WARP ' + (ConvertTo-Json -InputObject @($warpChecks) -Compress))
    Write-Host $output
    return
}
$sourcePreparationUnit = Invoke-ProbeStep -Name 'Pinned-source-materialization-tests' -Executable $tools['python'].path -Arguments @(
    '-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_fetch_sources.py', '-v') -Seconds 60
$sourcePreparationLog = [IO.File]::ReadAllText((Join-Path $work 'Pinned-source-materialization-tests.stderr'), $utf8)
if ($sourcePreparationLog -notmatch 'Ran 2 tests' -or $sourcePreparationLog -notmatch '(?m)^OK\r?$') {
    throw 'Both actual Git source materialization cases must complete.'
}
$sourcePreparationReport = [ordered]@{
    passed = $true; cases = 2; installed_Git_exercised = $true
    ambient_CRLF_preserves_pinned_text_and_binary = $true; existing_local_edit_preserved = $true
    global_Git_configuration_modified = $false
}
$source = Join-Path $repo 'tests/windows_device.cpp'
$executable = Join-Path $work 'windows-device-probe.exe'
$object = Join-Path $work 'windows-device-probe.obj'
$batch = Join-Path $work 'compile.cmd'
# Every path comes from this checkout, a fresh owned directory, or installed
# Visual Studio discovery. cmd is needed only for the installed vcvars batch.
$body = @"
@echo off
call "$vcvars"
if errorlevel 1 exit /b 1
echo PS2_NATIVE_SDK_VERSION=%WindowsSDKVersion%
echo PS2_NATIVE_SDK_DIR=%WindowsSdkDir%
echo PS2_NATIVE_VC_VERSION=%VCToolsVersion%
echo PS2_NATIVE_VC_DIR=%VCToolsInstallDir%
"$($tools['clang-cl'].path)" /nologo /std:c++20 /EHsc /MD /W4 /WX "$source" /Fo"$object" /Fe"$executable" /link d3d12.lib dxgi.lib
exit /b %errorlevel%
"@
[IO.File]::WriteAllText($batch, $body.Replace("`r`n", "`n").Replace("`n", "`r`n"), $utf8)
$compileOutput = Invoke-ProbeStep -Name 'compile-Windows-x64-probe' -Executable $env:ComSpec -Arguments @('/d', '/c', 'compile.cmd') -Seconds 120 -WorkingDirectory $work
$metadata = @{}
foreach ($line in ($compileOutput -split "`r?`n")) {
    if ($line -match '^PS2_NATIVE_(SDK_VERSION|SDK_DIR|VC_VERSION|VC_DIR)=(.+)$') {
        if ($metadata.ContainsKey($Matches[1])) { throw 'Duplicate compiler environment field.' }
        $metadata[$Matches[1]] = $Matches[2].Trim()
    }
}
foreach ($key in @('SDK_VERSION', 'SDK_DIR', 'VC_VERSION', 'VC_DIR')) {
    if (-not $metadata.ContainsKey($key)) { throw "Missing compiler environment field $key" }
}
$sdkVersion = $metadata['SDK_VERSION'].TrimEnd('\')
$sdkHeader = Join-Path $metadata['SDK_DIR'] "Include/$sdkVersion/um/d3d12.h"
$linker = Join-Path $metadata['VC_DIR'] 'bin/Hostx64/x64/link.exe'
$sdk = [ordered]@{
    version = $sdkVersion; directory = $metadata['SDK_DIR']; VC_tools_version = $metadata['VC_VERSION']
    d3d12_header = $sdkHeader; d3d12_header_SHA256 = (Get-FileHash -LiteralPath $sdkHeader -Algorithm SHA256).Hash.ToLowerInvariant()
    linker = $linker; linker_SHA256 = (Get-FileHash -LiteralPath $linker -Algorithm SHA256).Hash.ToLowerInvariant()
}
Assert-NativeAmd64 -Path $executable
$device = (Invoke-ProbeStep -Name 'D3D12-WARP-queue-fence' -Executable $executable -Arguments @() -Seconds 30) | ConvertFrom-Json
if ($device.format -ne 1 -or $device.passed -ne $true -or $device.host_arch -ne 'x86_64' -or
    $device.software -ne $true -or $device.completed_fence -ne 1 -or
    $device.GS_started -ne $false -or $device.guest_CPU_started -ne $false) {
    throw 'Missing explicit software D3D12 preflight completion.'
}
# Compile and execute the actual project CLI, reusing the shared CLI contracts.
# These tests read only original synthetic images, including Unicode/space paths,
# malformed metadata and absent builds. They never run guest CPU or a game.
$null = Invoke-ProbeStep -Name 'Rust-release-CLI' -Executable $tools['cargo'].path -Arguments @(
    'build', '--release', '--locked', '-p', 'ps2-reloaded') -Seconds 600
$cli = Join-Path $repo 'target/release/ps2-reloaded.exe'
Assert-NativeAmd64 -Path $cli
$snapshotOutput = Invoke-ProbeStep -Name 'Rust-CLI-snapshots' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'ps2-reloaded', '--test', 'snapshots') -Seconds 300
if ($snapshotOutput -notmatch '(?m)^test result: ok[.] 1 passed; 0 failed; 0 ignored;') {
    throw 'Missing completion of the shared ten-snapshot CLI contract.'
}
$inspectorOutput = Invoke-ProbeStep -Name 'Native-tool-inspection-tests' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'runtime-bridge', 'native_tools::status::tests', '--', '--test-threads=1') -Seconds 300
if ($inspectorOutput -notmatch '(?m)^test result: ok[.] 11 passed; 0 failed; 0 ignored;') {
    throw 'Missing completion of the eleven shared read-only native-tool inspector cases.'
}
$cmakePathOutput = Invoke-ProbeStep -Name 'Native-CMake-path-identity' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'runtime-bridge',
    'gs_windows::tests::cmake_path_preserves_native_file_and_output_identity', '--', '--exact', '--nocapture') -Seconds 180
$cmakePathMatches = [regex]::Matches($cmakePathOutput, 'WINDOWS_CMAKE_PATH_RESULT (\{[^\r\n]+\})')
if ($cmakePathMatches.Count -ne 1 -or $cmakePathOutput -notmatch '(?m)^test result: ok[.] 1 passed; 0 failed; 0 ignored;') {
    throw 'Missing actual native CMake path-identity test completion.'
}
$cmakePathReport = $cmakePathMatches[0].Groups[1].Value | ConvertFrom-Json
if ($cmakePathReport.passed -ne $true -or $cmakePathReport.cases -ne 4 -or
    $cmakePathReport.existing_file_and_mtime_preserved -ne $true -or
    $cmakePathReport.executable_basename_preserved -ne $true -or
    $cmakePathReport.absent_output_reaches_same_directory -ne $true -or
    $cmakePathReport.relative_path_preserved -ne $true -or
    $cmakePathReport.files_relocated_or_volume_configuration_changed -ne $false) {
    throw 'Native CMake path identity/preservation contract failed.'
}
$priorCli = [Environment]::GetEnvironmentVariable('PS2_RELOADED_TEST_CLI', 'Process')
try {
    $env:PS2_RELOADED_TEST_CLI = $cli
    $null = Invoke-ProbeStep -Name 'CLI-synthetic-inputs' -Executable $tools['python'].path -Arguments @(
        '-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_cli.py', '-v') -Seconds 180
} finally { [Environment]::SetEnvironmentVariable('PS2_RELOADED_TEST_CLI', $priorCli, 'Process') }
$cliTestOutput = [IO.File]::ReadAllText((Join-Path $work 'CLI-synthetic-inputs.stderr'), $utf8)
$cliTestSummary = [regex]::Match($cliTestOutput, '(?m)^Ran ([1-9][0-9]*) tests? in [0-9]+\.[0-9]+s\r?$')
if (-not $cliTestSummary.Success -or $cliTestOutput -notmatch '(?m)^OK\r?$') {
    throw 'The shared synthetic CLI suite must run tests and complete without skips.'
}
$cliTestCases = [int]$cliTestSummary.Groups[1].Value
Write-Host "Shared synthetic CLI tests passed ($cliTestCases)."
# Verify the actual installed Bash against inherited file handles before the
# larger native dependency build. Keep the former append-only mode observable.
$gitPath = (Get-Command git.exe -CommandType Application | Select-Object -First 1).Source
$bashPath = Join-Path (Split-Path (Split-Path $gitPath -Parent) -Parent) 'bin/bash.exe'
if (-not (Test-Path -LiteralPath $bashPath -PathType Leaf)) { throw 'Installed Git Bash is missing.' }
$bashOutput = Invoke-ProbeStep -Name 'Windows-installed-Bash-logging' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'runtime-bridge',
    'tests::installed_git_bash_preserves_logged_output_and_status', '--', '--exact', '--ignored', '--nocapture') -Seconds 180 -Environment @{
        PS2_RELOADED_TEST_GIT_BASH = $bashPath
    }
$bashMatches = [regex]::Matches($bashOutput, 'WINDOWS_BASH_LOG_RESULT (\{[^\r\n]+\})')
if ($bashMatches.Count -ne 1) { throw 'Missing actual installed Bash logging result.' }
$bashReport = $bashMatches[0].Groups[1].Value | ConvertFrom-Json
if ($bashReport.passed -ne $true -or $bashReport.inline_and_script_stdout_stderr_preserved -ne $true -or
    $bashReport.existing_log_preserved -ne $true -or $bashReport.same_production_Job_supervisor -ne $true -or
    ($bashReport.production_exit_codes -join ',') -ne '0,0,23') {
    throw 'Native Bash file-handle/status contract failed.'
}
Write-Host ('WINDOWS_BASH_LOG_RESULT ' + (ConvertTo-Json -InputObject $bashReport -Compress))
# Exercise the production Rust source preparer before integrating GS/D3D12.
# This downloads source only, with the same immutable archive/tree recipe used
# by the original Metal/Vulkan component; it does not run upstream scripts.
$gsRecipePath = Join-Path $repo 'native/gs_wgpu/source.json'
$gsRecipe = Get-Content -LiteralPath $gsRecipePath -Raw | ConvertFrom-Json
$gsArchive = Join-Path $work 'pcsx2-original-source.tar.gz'
Invoke-WebRequest -Uri ("https://codeload.github.com/PCSX2/pcsx2/tar.gz/" + $gsRecipe.pcsx2_commit) `
    -OutFile $gsArchive -TimeoutSec 120 -MaximumRedirection 3
$archiveHash = (Get-FileHash -LiteralPath $gsArchive -Algorithm SHA256).Hash.ToLowerInvariant()
if ((Get-Item -LiteralPath $gsArchive).Length -gt 32MB -or $archiveHash -ne $gsRecipe.archive_sha256) {
    throw 'Original GS source archive differs from the pinned recipe.'
}
$null = Invoke-ProbeStep -Name 'Rust-GS-source-preparer-build' -Executable $tools['cargo'].path -Arguments @(
    'build', '--release', '--locked', '-p', 'ps2-reloaded', '--example', 'prepare_gs_source') -Seconds 300
$preparer = Join-Path $repo 'target/release/examples/prepare_gs_source.exe'
Assert-NativeAmd64 -Path $preparer
$cacheBase = Join-Path $repo ('.work/gs-wgpu/source/' + $gsRecipe.archive_sha256)
if (Test-Path -LiteralPath $cacheBase) { throw 'Cold GS source verification requires a fresh cache.' }
try {
    $coldGs = (Invoke-ProbeStep -Name 'GS-source-cold' -Executable $preparer -Arguments @(
        $repo, $gsArchive) -Seconds 180) | ConvertFrom-Json
    $frontendBefore = Get-Item -LiteralPath $coldGs.frontend
    $originalBefore = Get-Item -LiteralPath (Join-Path $coldGs.source 'pcsx2/GS/GS.cpp')
    $frontendTime = $frontendBefore.LastWriteTimeUtc.Ticks
    $originalTime = $originalBefore.LastWriteTimeUtc.Ticks
    $frontendHash = (Get-FileHash -LiteralPath $coldGs.frontend -Algorithm SHA256).Hash.ToLowerInvariant()
    $warmGs = (Invoke-ProbeStep -Name 'GS-source-warm' -Executable $preparer -Arguments @(
        $repo, $gsArchive) -Seconds 180) | ConvertFrom-Json
} catch {
    $extractLog = Join-Path $cacheBase 'extract.log'
    if (Test-Path -LiteralPath $extractLog) { Get-Content -LiteralPath $extractLog -Tail 60 | Write-Host }
    throw
}
if ((ConvertTo-Json -InputObject $coldGs -Compress) -cne (ConvertTo-Json -InputObject $warmGs -Compress)) {
    throw 'Cold/warm GS source identities differ.'
}
$originPath = Join-Path $cacheBase 'origin.json'
$origin = Get-Content -LiteralPath $originPath -Raw | ConvertFrom-Json
$expectedGs = (Invoke-ProbeStep -Name 'GS-source-inventory' -Executable $tools['python'].path -Arguments @(
    (Join-Path $repo 'scripts/gs_source_inventory.py'), $coldGs.source) -Seconds 60) | ConvertFrom-Json
if ($origin.active_tree_sha256 -cne $expectedGs.active_tree_sha256) {
    throw "Derived GS tree differs from the current patch pins (expected $($expectedGs.active_tree_sha256), found $($origin.active_tree_sha256))."
}
if ($origin.files_verified -ne $gsRecipe.files -or $origin.bytes_verified -ne $gsRecipe.bytes -or
    $origin.tree_sha256 -cne $gsRecipe.tree_sha256 -or $origin.source_files_changed -ne 0 -or
    $origin.active_source_overrides -ne $expectedGs.active_source_overrides -or
    $origin.active_tree_files -ne $gsRecipe.files -or
    $origin.active_tree_sha256 -cne $coldGs.active_tree_sha256 -or
    (Get-FileHash -LiteralPath $coldGs.helpers -Algorithm SHA256).Hash.ToLowerInvariant() -cne $gsRecipe.helpers_output_sha256 -or
    (Get-FileHash -LiteralPath $coldGs.frontend -Algorithm SHA256).Hash.ToLowerInvariant() -cne $frontendHash -or
    (Get-Item -LiteralPath $coldGs.frontend).LastWriteTimeUtc.Ticks -ne $frontendTime -or
    (Get-Item -LiteralPath $originalBefore.FullName).LastWriteTimeUtc.Ticks -ne $originalTime) {
    throw 'GS sources, derived inventory, helpers or warm-cache preservation changed.'
}
$linkGuard = Invoke-ProbeStep -Name 'GS-cache-hardlink-guard' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'runtime-bridge',
    'gs_source::tests::windows_cache_checks_actual_link_count_and_closes_its_handle',
    '--', '--exact', '--test-threads=1') -Seconds 300
if ($linkGuard -notmatch '(?m)^test result: ok[.] 1 passed; 0 failed; 0 ignored;') {
    throw 'Missing native Windows hardlink rejection and handle-release control.'
}
$archiveTest = Invoke-ProbeStep -Name 'GS-system-tar' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'runtime-bridge',
    'gs_windows::compact_cache_tests::pinned_dependency_is_extracted_and_reused_in_a_short_source_directory',
    '--', '--exact', '--test-threads=1') -Seconds 120
if ($archiveTest -notmatch '(?m)^test result: ok[.] 1 passed; 0 failed; 0 ignored;') {
    throw 'Missing native Windows ZIP extraction and cache reuse control.'
}
$gsSourceReport = [ordered]@{
    source_commit = $gsRecipe.pcsx2_commit; archive_SHA256 = $archiveHash
    recipe_SHA256 = (Get-FileHash -LiteralPath $gsRecipePath -Algorithm SHA256).Hash.ToLowerInvariant()
    original_files_verified = $origin.files_verified; original_bytes_verified = $origin.bytes_verified
    original_tree_SHA256 = $origin.tree_sha256; original_source_files_changed = $origin.source_files_changed
    active_source_overrides = $origin.active_source_overrides; active_tree_SHA256 = $origin.active_tree_sha256
    helpers_SHA256 = $gsRecipe.helpers_output_sha256; preparer_PE32plus_AMD64 = $true
    preparer_SHA256 = (Get-FileHash -LiteralPath $preparer -Algorithm SHA256).Hash.ToLowerInvariant()
    cold_and_warm_preparation_passed = $true; warm_sources_unchanged = $true
    native_hardlink_guard_and_handle_release_passed = $true; windows_system_tar_passed = $true
    GS_or_guest_CPU_started = $false
}
# The production logged-process adapter must own descendants before any tool
# starts executing. Use native own fixtures, observing both live process handles.
$processTests = Invoke-ProbeStep -Name 'Windows-build-process-trees' -Executable $tools['cargo'].path -Arguments @(
    'test', '--release', '--locked', '-p', 'runtime-bridge', 'windows_process::tests::',
    '--', '--test-threads=1') -Seconds 120
if ($processTests -notmatch '(?m)^test result: ok[.] 9 passed; 0 failed; 1 ignored;') {
    throw 'Missing nine native Windows process-tree contracts; the ignored case is the child-only fixture.'
}
$processReport = [ordered]@{
    passed = $true; cases = 9; child_only_fixture_ignored_in_parent = 1
    normal_completion = $true; nonzero_status_preserved = $true
    cancellation_stops_root_and_grandchild = $true; deadline_stops_root_and_grandchild = $true
    successful_root_with_live_grandchild_rejected = $true
    selected_optional_helper_stopped_after_success = $true
    same_named_helper_from_another_path_rejected = $true
    selected_helper_with_unrelated_survivor_rejected = $true
    cancelled_drain_with_selected_helper_rejected = $true
    handles_acquired_while_both_processes_alive_and_checked_after_return = $true
    starts_suspended_then_joins_private_kill_on_close_job = $true
}
# Source-built original GS dependencies share the production Rust supervisor.
$null = Invoke-ProbeStep -Name 'Rust-Windows-dependency-preparer-build' -Executable $tools['cargo'].path -Arguments @(
    'build', '--release', '--locked', '-p', 'ps2-reloaded', '--example', 'prepare_gs_windows') -Seconds 300
$dependencyPreparer = Join-Path $repo 'target/release/examples/prepare_gs_windows.exe'
Assert-NativeAmd64 -Path $dependencyPreparer
. (Join-Path $PSScriptRoot 'windows_recompilers.ps1')
$recompilerReport = Test-WindowsRecompilers -Repo $repo -Work $work -Preparer $dependencyPreparer -VCVars $vcvars -Python $tools['python'].path -CLI $cli
. (Join-Path $PSScriptRoot 'windows_sdl.ps1')
$sdlReport = Test-WindowsSDL -Repo $repo -Work $work -Preparer $dependencyPreparer -VCVars $vcvars -Curl $tools['curl'].path
$dependencyPins = (Invoke-ProbeStep -Name 'Windows-dependency-pins' -Executable $dependencyPreparer -Arguments @('--pins')) | ConvertFrom-Json
if ($dependencyPins.dependency.Count -ne 7) { throw 'Unexpected Windows GS dependency closure.' }
$dependencyArchives = Join-Path $work 'dependency-archives'
$null = New-Item -ItemType Directory -Path $dependencyArchives
foreach ($pin in $dependencyPins.dependency) {
    $archivePath = Join-Path $dependencyArchives $pin.archive
    $null = Invoke-ProbeStep -Name ("download-dependency-" + $pin.name) -Executable $tools['curl'].path -Arguments @(
        '--fail', '--location', '--connect-timeout', '20', '--max-time', '120',
        '--output', $archivePath, $pin.url) -Seconds 135
    $actualSize = (Get-Item -LiteralPath $archivePath).Length
    $actualHash = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actualSize -ne $pin.archive_bytes -or $actualHash -cne $pin.archive_sha256) {
        $stream = [IO.File]::OpenRead($archivePath)
        try { $first = [byte[]]::new(16); $read = $stream.Read($first, 0, $first.Length) }
        finally { $stream.Dispose() }
        $signature = [Convert]::ToHexString($first, 0, $read)
        throw "Windows dependency source archive differs: $($pin.name); bytes=$actualSize; SHA256=$actualHash; signature=$signature"
    }
}
$dependencyBatch = Join-Path $work 'prepare-dependencies.cmd'
$dependencyBody = @"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
"$dependencyPreparer" "$repo" "$dependencyArchives"
exit /b %errorlevel%
"@
[IO.File]::WriteAllText($dependencyBatch, $dependencyBody.Replace("`r`n", "`n").Replace("`n", "`r`n"), $utf8)
try {
    $coldDeps = (Invoke-ProbeStep -Name 'Windows-dependencies-cold' -Executable $env:ComSpec -Arguments @(
        '/d', '/c', 'prepare-dependencies.cmd') -Seconds 900 -WorkingDirectory $work) | ConvertFrom-Json
    Assert-NativeAmd64 -Path $coldDeps.probe
    $samplePaths = @([IO.File]::ReadAllLines((Join-Path $coldDeps.directory 'probe/imports.txt'), $utf8)) + @((Join-Path $coldDeps.prefix 'include/zlib.h'))
    $sampleTimes = @{}
    foreach ($path in $samplePaths) { $sampleTimes[$path] = (Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks }
    $warmDeps = (Invoke-ProbeStep -Name 'Windows-dependencies-warm' -Executable $env:ComSpec -Arguments @(
        '/d', '/c', 'prepare-dependencies.cmd') -Seconds 180 -WorkingDirectory $work) | ConvertFrom-Json
    foreach ($path in $samplePaths) {
        if ((Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks -ne $sampleTimes[$path]) { throw 'Warm dependencies rewrote an installed input.' }
    }
    if ($coldDeps.reused -ne $false -or $warmDeps.reused -ne $true -or
        $coldDeps.identity -cne $warmDeps.identity -or $coldDeps.prefix_tree_sha256 -cne $warmDeps.prefix_tree_sha256 -or
        $coldDeps.api_checks -ne 102 -or $warmDeps.api_checks -ne 102 -or
        $coldDeps.probe_arch -cne 'x86_64' -or $warmDeps.probe_arch -cne 'x86_64' -or
        $coldDeps.c_runtime_checked_units -le 0 -or $warmDeps.c_runtime_checked_units -ne $coldDeps.c_runtime_checked_units -or
        $samplePaths.Count -ne 10) { throw 'Missing cold/warm original dependency API and cache completion.' }
    # A same-size corruption must fail before any build/probe writes to its log.
    $header = Join-Path $coldDeps.prefix 'include/zlib.h'
    $originalHeader = [IO.File]::ReadAllBytes($header)
    $badHeader = [byte[]]$originalHeader.Clone(); $badHeader[0] = $badHeader[0] -bxor 1
    $logLength = (Get-Item -LiteralPath $coldDeps.log).Length
    try {
        [IO.File]::WriteAllBytes($header, $badHeader)
        $null = Invoke-ProbeStep -Name 'Windows-dependencies-corrupt-prefix' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-dependencies.cmd') -Seconds 180 -WorkingDirectory $work -ExpectedExit 1
        $refusal = [IO.File]::ReadAllText((Join-Path $work 'Windows-dependencies-corrupt-prefix.stderr'), $utf8)
        if ($refusal -notmatch 'Cached Windows GS dependencies changed' -or (Get-Item -LiteralPath $coldDeps.log).Length -ne $logLength) {
            throw 'Modified dependency prefix was not refused before external build/probe execution.'
        }
    } finally { [IO.File]::WriteAllBytes($header, $originalHeader) }
    $restoredDeps = (Invoke-ProbeStep -Name 'Windows-dependencies-after-control' -Executable $env:ComSpec -Arguments @(
        '/d', '/c', 'prepare-dependencies.cmd') -Seconds 180 -WorkingDirectory $work) | ConvertFrom-Json
    if ($restoredDeps.reused -ne $true -or $restoredDeps.identity -cne $coldDeps.identity -or
        $restoredDeps.prefix_tree_sha256 -cne $coldDeps.prefix_tree_sha256 -or $restoredDeps.api_checks -ne 102 -or
        $restoredDeps.probe_arch -cne 'x86_64') {
        throw 'Original dependency prefix did not recover after restoring the exact owned header.'
    }
} catch {
    # Retain bounded diagnostics when the Rust adapter points at its build log.
    $dependencyRoot = Join-Path $repo '.work/gs-wgpu/windows-deps'
    if (Test-Path -LiteralPath $dependencyRoot) {
        Get-ChildItem -LiteralPath $dependencyRoot -File -Recurse | Where-Object { $_.Name -in @('build.log', 'extract.log') } | ForEach-Object {
            Write-Host $_.FullName; Get-Content -LiteralPath $_.FullName -Tail 45 | Write-Host
        }
    }
    throw
}
$dependencyOriginPath = Join-Path $coldDeps.directory 'origin.json'
$dependencyOrigin = Get-Content -LiteralPath $dependencyOriginPath -Raw | ConvertFrom-Json
$dependencyReport = [ordered]@{
    passed = $true; source_groups = 7; static_imports = 9; API_checks_per_run = 102; positive_API_runs = 3
    source_files = ($dependencyPins.dependency.files | Measure-Object -Sum).Sum
    identity = $coldDeps.identity; prefix_tree_SHA256 = $coldDeps.prefix_tree_sha256
    prefix_files = $dependencyOrigin.prefix.files; prefix_bytes = $dependencyOrigin.prefix.bytes
    Release_MD_commands_checked = $coldDeps.c_runtime_checked_units; JPEG_SIMD_enabled = $coldDeps.jpeg_simd_enabled
    cold_and_warm_passed = $true; unchanged_warm_inputs = $true; same_size_corruption_refused_before_build = $true
    exact_owned_header_restored_and_prefix_reused = $true; original_sources_unchanged = $true
    Rust_SDK_probe_architecture = $coldDeps.probe_arch
    probe_PE32plus_AMD64 = $true; probe_SHA256 = (Get-FileHash -LiteralPath $coldDeps.probe -Algorithm SHA256).Hash.ToLowerInvariant()
    origin_SHA256 = (Get-FileHash -LiteralPath $dependencyOriginPath -Algorithm SHA256).Hash.ToLowerInvariant()
    toolchain = $dependencyOrigin.inputs.toolchain; GS_or_guest_CPU_started = $false
}
. (Join-Path $PSScriptRoot 'windows_gs_component.ps1')
$gsComponentReport = Test-WindowsGSComponent -Repo $repo -Work $work -Preparer $dependencyPreparer `
    -GSArchive $gsArchive -DependencyArchives $dependencyArchives -VCVars $vcvars
. (Join-Path $PSScriptRoot 'windows_host.ps1')
$hostReport = Test-WindowsAOTHost -Repo $repo -Work $work -VCVars $vcvars -Python $tools['python'].path `
    -Cargo $tools['cargo'].path -CLI $cli -GSArchive $gsArchive -DependencyArchives $dependencyArchives
$packageUnit = Invoke-ProbeStep -Name 'Native-package-inventory-tests' -Executable $tools['python'].path -Arguments @(
    '-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_native_package.py', '-v') -Seconds 60
$packageUnitLog = [IO.File]::ReadAllText((Join-Path $work 'Native-package-inventory-tests.stderr'), $utf8)
if ($packageUnitLog -notmatch '(?m)^Ran [1-9][0-9]* tests? in .+s\r?$' -or $packageUnitLog -notmatch '(?m)^OK\r?$') {
    throw 'Missing completion of the native package inventory tests.'
}
$null = Invoke-ProbeStep -Name 'Candidate-retention-tests' -Executable $tools['python'].path -Arguments @(
    '-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_package_candidate.py', '-v') -Seconds 60
$candidateUnitLog = [IO.File]::ReadAllText((Join-Path $work 'Candidate-retention-tests.stderr'), $utf8)
if ($candidateUnitLog -notmatch '(?m)^Ran 4 tests in .+s\r?$' -or $candidateUnitLog -notmatch '(?m)^OK\r?$') {
    throw 'Missing completion of the four candidate retention controls.'
}
$null = Invoke-ProbeStep -Name 'Package-Job-adapter-build' -Executable $tools['cargo'].path -Arguments @(
    'build', '--release', '--locked', '--target', 'x86_64-pc-windows-msvc', '-p', 'ps2-reloaded', '--example', 'supervised_command') -Seconds 300
$packageSupervisor = Join-Path $repo 'target/x86_64-pc-windows-msvc/release/examples/supervised_command.exe'
Assert-NativeAmd64 -Path $packageSupervisor
$packageDriver = Join-Path $repo 'target/release/examples/windows_iso_proof.exe'
Assert-NativeAmd64 -Path $packageDriver
$packageArguments = @(
    (Join-Path $repo 'scripts/package_smoke.py'), '--retain', '--work', (Join-Path $work 'framework-package'),
    '--supervisor', $packageSupervisor, '--source-archive', $gsArchive,
    '--dependency-archives', $dependencyArchives, '--windows-proof-driver', $packageDriver,
    '--vcvars', $vcvars)
if ($DefaultNativeGS) { $packageArguments += '--default-native-gs' }
$packageReport = (Invoke-ProbeStep -Name 'Native-framework-package' -Executable $tools['python'].path `
    -Arguments $packageArguments -Seconds 1800) | ConvertFrom-Json
if ($packageReport.passed -ne $true -or $packageReport.platform -ne 'windows-x86_64' -or
    $packageReport.outside_checkout -ne $true -or $packageReport.actual_extracted_version_help_inspect -ne $true -or
    $packageReport.build_and_run_ISO_from_package_qualified -ne $true -or
    $packageReport.native_GS_inputs_from_package -ne $true -or
    $packageReport.native_GS_default_profile -ne $DefaultNativeGS.IsPresent -or
    $packageReport.native_installation_recovery.actual_partial_install_rejected -ne $true -or
    $packageReport.native_installation_recovery.preserved_SHA256_and_mtime -ne $true -or
    $packageReport.native_installation_recovery.after.Count -ne 2 -or
    $packageReport.native_incremental.report.passed -ne $true -or
    $packageReport.native_incremental.report.actual_mid_build_cancellation.cancelled_after_prepare -ne $true -or
    $packageReport.native_ISO_consumer.reports.Count -ne 2 -or
    $packageReport.native_ISO_consumer.mfifo.report.passed -ne $true -or
    $packageReport.native_ISO_consumer.mfifo.report.observations.Count -ne 2 -or
    $packageReport.native_ISO_consumer.mfifo.report.package_revision -cne $packageReport.source_commit -or
    $packageReport.native_ISO_consumer.extracted_CLI_SHA256 -cne $packageReport.launcher_SHA256) {
    throw 'Incomplete extracted native framework package candidate proof.'
}
$mfifoDirectory = Join-Path $work 'framework-package/native-reports/mfifo'
$mfifo = $packageReport.native_ISO_consumer.mfifo
if ((Get-FileHash -LiteralPath (Join-Path $mfifoDirectory 'result.json') -Algorithm SHA256).Hash.ToLowerInvariant() -cne $mfifo.report_SHA256) {
    throw 'Retained MFIFO report differs from the package receipt.'
}
foreach ($observation in $mfifo.report.observations) {
    $runtimeLog = Join-Path $mfifoDirectory "reopen-$($observation.scale)x-runtime.log"
    if ((Get-FileHash -LiteralPath $runtimeLog -Algorithm SHA256).Hash.ToLowerInvariant() -cne $observation.log_SHA256) {
        throw 'Retained MFIFO runtime log differs from the verified run.'
    }
}
if ($env:GITHUB_OUTPUT) {
    $relative = [IO.Path]::GetRelativePath($repo, $mfifoDirectory).Replace('\', '/')
    [IO.File]::AppendAllText($env:GITHUB_OUTPUT, "mfifo_evidence_directory=$relative`n", $utf8)
}
$readerRevision = (Invoke-ProbeStep -Name 'ISO-reader-commit' -Executable (Get-Command git.exe).Source -Arguments @(
    '-C', (Join-Path $repo 'third_party/ps2-web-recomp'), 'rev-parse', 'HEAD')).Trim()
$cliReport = [ordered]@{
    native_PE32plus_AMD64 = $true; executable = $cli
    executable_SHA256 = (Get-FileHash -LiteralPath $cli -Algorithm SHA256).Hash.ToLowerInvariant()
    Cargo_lock_SHA256 = (Get-FileHash -LiteralPath (Join-Path $repo 'Cargo.lock') -Algorithm SHA256).Hash.ToLowerInvariant()
    ISO_reader_revision = $readerRevision
    ISO_reader_SHA256 = (Get-FileHash -LiteralPath (Join-Path $repo 'third_party/ps2-web-recomp/scripts/disc.py') -Algorithm SHA256).Hash.ToLowerInvariant()
    shared_CLI_snapshot_cases = 10; shared_synthetic_CLI_test_cases = $cliTestCases; profile = 'release'
    shared_CLI_snapshots_passed = $true; shared_synthetic_CLI_tests_passed = $true
    shared_native_tool_inspection_cases = 11; shared_native_tool_inspection_tests_passed = $true
    full_Rust_unit_suite_qualified = $false; original_GS_or_guest_CPU_started = $false
}
$head = (Invoke-ProbeStep -Name 'source-commit' -Executable (Get-Command git.exe).Source -Arguments @('rev-parse', 'HEAD')).Trim()
$report = [ordered]@{
    format = 15; passed = $true; HEAD = $head
    scope = 'Native Windows x86_64 CLI and EE/VU generators on own inputs and original static SDL on dummy devices; original GSDevice12 on explicit WARP with own GIF/snapshot/host-memory contracts; public ISO build/register/run/verify and cached execution through the original AOT host on owned inputs; no commercial game or physical AV/FPS.'
    image_OS = $env:ImageOS; image_version = $env:ImageVersion; PowerShell = $PSVersionTable.PSVersion.ToString()
    toolchain_profile = 'installed-VS2022-LLVM'; Visual_Studio = $visualStudio; SDK = $sdk; tools = $tools; device = $device
    source_SHA256 = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant()
    executable_SHA256 = (Get-FileHash -LiteralPath $executable -Algorithm SHA256).Hash.ToLowerInvariant()
    framework_package_candidate = $packageReport
    pinned_source_materialization = $sourcePreparationReport
    native_CMake_path_identity = $cmakePathReport
    installed_Bash_logging = $bashReport
    EE_VU_generators = $recompilerReport; SDL_host_dependency = $sdlReport; Windows_AOT_host = $hostReport; CLI = $cliReport; GS_source = $gsSourceReport; build_process_tree = $processReport; GS_dependencies = $dependencyReport; GS_component = $gsComponentReport; Windows_CLI_executable_built = $true
    Windows_GS_component_builder_implemented = $true; Windows_AOT_host_core_implemented = $true
    own_guest_executable_built = $true; own_guest_CPU_started = $true
    Windows_public_direct_ISO_builder_implemented = $true; game_executable_built = $false
    physical_GPU_AV_FPS_or_game_acceptance = $false; goal_complete = $false
}
$json = ConvertTo-Json -InputObject $report -Depth 12
[IO.File]::WriteAllText((Join-Path $work 'result.json'), $json, $utf8)
Write-Output 'WINDOWS_NATIVE_PREFLIGHT_BEGIN'
Write-Output $json
Write-Output 'WINDOWS_NATIVE_PREFLIGHT_END'
