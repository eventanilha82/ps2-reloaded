# SPDX-License-Identifier: MIT
# Use installed tools only. This preflight does not implement a Windows GS builder.
[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows -or -not [Environment]::Is64BitProcess) {
    throw 'Requires a native Windows x86_64 PowerShell process.'
}
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$work = Join-Path $repo ('.work/windows-native/' + [Guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $work
$utf8 = [Text.UTF8Encoding]::new($false)
$records = [Collections.Generic.List[object]]::new()

function Invoke-ProbeStep {
    param([string]$Name, [string]$Executable, [string[]]$Arguments, [int]$Seconds = 60,
          [string]$WorkingDirectory = $repo)
    $info = [Diagnostics.ProcessStartInfo]::new()
    $info.FileName = $Executable
    $info.WorkingDirectory = $WorkingDirectory
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.Environment['RUSTUP_AUTO_INSTALL'] = '0'
    $info.Environment['REA_NO_FETCH'] = '1'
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
            pid = $process.Id; exit = $process.ExitCode; timed_out = $timedOut
            root_reaped = $process.HasExited; started_UTC = $started.ToString('o')
        }
        $records.Add($record)
        [IO.File]::WriteAllText((Join-Path $work 'processes.json'),
            (ConvertTo-Json -InputObject @($records.ToArray()) -Depth 8), $utf8)
        if ($timedOut -or $process.ExitCode -ne 0) {
            Write-Host $output
            Write-Host $errors
            throw "$Name failed; exit=$($process.ExitCode), timeout=$timedOut"
        }
        return $output
    } finally { $process.Dispose() }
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
    @{ name = 'cargo'; command = 'cargo.exe'; arguments = @('-V') }
)) {
    $command = (Get-Command $entry.command -CommandType Application -ErrorAction Stop).Source
    # Query installed defaults outside the checkout so a future repository
    # rust-toolchain override cannot cause an installation during inventory.
    $version = Invoke-ProbeStep -Name $entry.name -Executable $command -Arguments $entry.arguments -WorkingDirectory ([IO.Path]::GetTempPath())
    $tools[$entry.name] = [ordered]@{
        path = $command; version = $version.Trim(); SHA256 = (Get-FileHash -LiteralPath $command -Algorithm SHA256).Hash.ToLowerInvariant()
    }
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
$data = [IO.File]::ReadAllBytes($executable)
if ($data.Length -lt 256 -or $data[0] -ne 0x4d -or $data[1] -ne 0x5a) { throw 'Probe is not a PE executable.' }
$pe = [BitConverter]::ToInt32($data, 0x3c)
if ($pe -lt 0 -or $pe -gt $data.Length - 26 -or
    [BitConverter]::ToUInt32($data, $pe) -ne 0x4550 -or
    [BitConverter]::ToUInt16($data, $pe + 4) -ne 0x8664 -or
    [BitConverter]::ToUInt16($data, $pe + 24) -ne 0x20b) { throw 'Probe is not PE32+ AMD64.' }
$device = (Invoke-ProbeStep -Name 'D3D12-WARP-queue-fence' -Executable $executable -Arguments @() -Seconds 30) | ConvertFrom-Json
if ($device.format -ne 1 -or $device.passed -ne $true -or $device.host_arch -ne 'x86_64' -or
    $device.software -ne $true -or $device.completed_fence -ne 1 -or
    $device.GS_started -ne $false -or $device.guest_CPU_started -ne $false) {
    throw 'Missing explicit software D3D12 preflight completion.'
}
$head = (Invoke-ProbeStep -Name 'source-commit' -Executable (Get-Command git.exe).Source -Arguments @('rev-parse', 'HEAD')).Trim()
$report = [ordered]@{
    format = 1; passed = $true; HEAD = $head
    scope = 'Installed Windows x86_64 toolchain and explicit software D3D12 API queue/fence; no original GS or game.'
    image_OS = $env:ImageOS; image_version = $env:ImageVersion; PowerShell = $PSVersionTable.PSVersion.ToString()
    toolchain_profile = 'installed-VS2022-LLVM'; Visual_Studio = $visualStudio; SDK = $sdk; tools = $tools; device = $device
    source_SHA256 = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant()
    executable_SHA256 = (Get-FileHash -LiteralPath $executable -Algorithm SHA256).Hash.ToLowerInvariant()
    Windows_GS_builder_implemented = $false; game_executable_built = $false
    physical_GPU_AV_FPS_or_game_acceptance = $false; goal_complete = $false
}
$json = ConvertTo-Json -InputObject $report -Depth 12
[IO.File]::WriteAllText((Join-Path $work 'result.json'), $json, $utf8)
Write-Output 'WINDOWS_NATIVE_PREFLIGHT_BEGIN'
Write-Output $json
Write-Output 'WINDOWS_NATIVE_PREFLIGHT_END'
