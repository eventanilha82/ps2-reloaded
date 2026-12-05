# Actual public command; diagnostics must not prepare a state or compiler cache.
function Invoke-GeneratorDoctor {
    param([string]$Repo, [string]$Work, [string]$CLI, [string]$State,
          [string]$Name, [string]$ExpectedState, [int]$ExpectedExit = 0, [string]$ExpectedError = '')
    $output = Invoke-ProbeStep -Name $Name -Executable $CLI -Arguments @(
        '--project', $Repo, '--state-dir', $State, 'doctor') -Seconds 60 -ExpectedExit $ExpectedExit
    if ($output -notmatch ('(?m)^Native generators: ' + [regex]::Escape($ExpectedState) + '\r?$') -or
        $output -notmatch '(?m)^Native GS target: direct3d12\r?$' -or
        (Test-Path -LiteralPath $State)) { throw 'Actual doctor state/backend/read-only contract failed.' }
    if ($ExpectedError -ne '' -and
        [IO.File]::ReadAllText((Join-Path $Work ($Name + '.stderr')), [Text.UTF8Encoding]::new($false)) -notmatch $ExpectedError) {
        throw 'Doctor failed for an unexpected reason.'
    }
    return $output
}

# Native original EE/VU generators, own inputs and whole emitted-source checks.
function Test-WindowsRecompilers {
    param([string]$Repo, [string]$Work, [string]$Preparer, [string]$VCVars, [string]$Python, [string]$CLI)
    $utf8 = [Text.UTF8Encoding]::new($false)
    $doctorState = Join-Path $Work 'doctor-state-must-remain-absent'
    $null = Invoke-GeneratorDoctor -Repo $Repo -Work $Work -CLI $CLI -State $doctorState `
        -Name 'EE-VU-doctor-pending' -ExpectedState 'pending'
    $batch = Join-Path $Work 'prepare-recompilers.cmd'
    $body = @"
@echo off
call "$VCVars" >nul
if errorlevel 1 exit /b 1
"$Preparer" --recompilers "$Repo"
exit /b %errorlevel%
"@
    [IO.File]::WriteAllText($batch, $body.Replace("`r`n", "`n").Replace("`n", "`r`n"), $utf8)
    try {
        $cold = (Invoke-ProbeStep -Name 'EE-VU-native-cold' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-recompilers.cmd') -Seconds 360 -WorkingDirectory $Work) | ConvertFrom-Json
        if ($cold.reused -ne $false) { throw 'Expected a cold native generator cache.' }
        $times = @{}
        foreach ($path in @($cold.eerecomp, $cold.vurecomp)) {
            Assert-NativeAmd64 -Path $path
            $times[$path] = (Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks
        }
        $coldLogBytes = (Get-Item -LiteralPath $cold.log).Length
        $warm = (Invoke-ProbeStep -Name 'EE-VU-native-warm' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-recompilers.cmd') -Seconds 180 -WorkingDirectory $Work) | ConvertFrom-Json
        if ($warm.reused -ne $true -or $cold.directory -cne $warm.directory -or
            $cold.inputs_sha256 -cne $warm.inputs_sha256 -or $cold.source_tree_sha256 -cne $warm.source_tree_sha256 -or
            $cold.executable_sha256.eerecomp -cne $warm.executable_sha256.eerecomp -or
            $cold.executable_sha256.vurecomp -cne $warm.executable_sha256.vurecomp -or
            $warm.configured_md_units -le 0) { throw 'Native generator warm identity changed.' }
        foreach ($path in $times.Keys) {
            if ((Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks -ne $times[$path]) { throw 'Warm generator build rewrote an executable.' }
        }
        if ((Get-Item -LiteralPath $cold.log).Length -ne $coldLogBytes) { throw 'Warm generator cache unexpectedly started CMake.' }
        $doctorProtected = @{}
        foreach ($path in @($cold.eerecomp, $cold.vurecomp, $cold.origin)) {
            $doctorProtected[$path] = @{
                SHA256 = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
                Ticks = (Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks
            }
        }
        $null = Invoke-GeneratorDoctor -Repo $Repo -Work $Work -CLI $CLI -State $doctorState `
            -Name 'EE-VU-doctor-verified' -ExpectedState 'adapted-verified'
        foreach ($path in $doctorProtected.Keys) {
            if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -cne $doctorProtected[$path].SHA256 -or
                (Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks -ne $doctorProtected[$path].Ticks) {
                throw 'Doctor rewrote a native compiler or receipt.'
            }
        }
        if ((Get-Item -LiteralPath $cold.log).Length -ne $coldLogBytes) { throw 'Doctor started CMake.' }
        foreach ($control in @(
            @{ path = (Join-Path $cold.source 'recomp/codegen.cpp'); message = 'Cached native generator sources changed' },
            @{ path = $cold.eerecomp; message = 'Cached native generator executable changed' })) {
            $original = [IO.File]::ReadAllBytes($control.path)
            $changed = [byte[]]$original.Clone(); $changed[0] = $changed[0] -bxor 1
            $size = (Get-Item -LiteralPath $cold.log).Length
            try {
                [IO.File]::WriteAllBytes($control.path, $changed)
                $null = Invoke-ProbeStep -Name ('EE-VU-corruption-' + [IO.Path]::GetExtension($control.path).TrimStart('.')) -Executable $env:ComSpec -Arguments @(
                    '/d', '/c', 'prepare-recompilers.cmd') -Seconds 120 -WorkingDirectory $Work -ExpectedExit 1
                $null = Invoke-GeneratorDoctor -Repo $Repo -Work $Work -CLI $CLI -State $doctorState `
                    -Name ('EE-VU-doctor-corruption-' + [IO.Path]::GetExtension($control.path).TrimStart('.')) `
                    -ExpectedState 'invalid' -ExpectedExit 1 -ExpectedError $control.message
                $stderr = Join-Path $work ('EE-VU-corruption-' + [IO.Path]::GetExtension($control.path).TrimStart('.') + '.stderr')
                if ([IO.File]::ReadAllText($stderr, $utf8) -notmatch $control.message -or
                    (Get-Item -LiteralPath $cold.log).Length -ne $size) {
                    throw 'Changed native generator cache was not refused before CMake.'
                }
            } finally { [IO.File]::WriteAllBytes($control.path, $original) }
        }
        $restored = (Invoke-ProbeStep -Name 'EE-VU-native-restored' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-recompilers.cmd') -Seconds 180 -WorkingDirectory $Work) | ConvertFrom-Json
        if ($restored.reused -ne $true -or $restored.inputs_sha256 -cne $cold.inputs_sha256 -or
            $restored.source_tree_sha256 -cne $cold.source_tree_sha256 -or
            $restored.executable_sha256.eerecomp -cne $cold.executable_sha256.eerecomp -or
            $restored.executable_sha256.vurecomp -cne $cold.executable_sha256.vurecomp) {
            throw 'Original generator cache was not recovered after exact restoration.'
        }
        foreach ($target in @($cold.eerecomp, (Join-Path $cold.directory 'CMakeCache.txt'))) {
            $outside = Join-Path $Work ('owned-outside-' + [IO.Path]::GetFileName($target))
            $expected = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
            $size = (Get-Item -LiteralPath $cold.log).Length
            Move-Item -LiteralPath $target -Destination $outside
            try {
                $null = New-Item -ItemType HardLink -Path $target -Target $outside
                $name = 'EE-VU-alias-' + [IO.Path]::GetFileName($target)
                $null = Invoke-ProbeStep -Name $name -Executable $env:ComSpec -Arguments @(
                    '/d', '/c', 'prepare-recompilers.cmd') -Seconds 120 -WorkingDirectory $Work -ExpectedExit 1
                $null = Invoke-GeneratorDoctor -Repo $Repo -Work $Work -CLI $CLI -State $doctorState `
                    -Name ('EE-VU-doctor-alias-' + [IO.Path]::GetFileName($target)) `
                    -ExpectedState 'invalid' -ExpectedExit 1 -ExpectedError 'must not be a hardlink'
                if ([IO.File]::ReadAllText((Join-Path $Work ($name + '.stderr')), $utf8) -notmatch 'must not be a hardlink' -or
                    (Get-Item -LiteralPath $cold.log).Length -ne $size -or
                    (Get-FileHash -LiteralPath $outside -Algorithm SHA256).Hash -cne $expected) {
                    throw 'Aliased native generator build input was not refused before CMake.'
                }
            } finally {
                if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target }
                Move-Item -LiteralPath $outside -Destination $target
            }
        }
        $null = Invoke-GeneratorDoctor -Repo $Repo -Work $Work -CLI $CLI -State $doctorState `
            -Name 'EE-VU-doctor-restored' -ExpectedState 'adapted-verified'
        $doctorReport = [ordered]@{
            actual_public_command = $true; pending_then_verified_and_restored = $true
            source_and_executable_corruption_refused = $true; hardlink_aliases_refused = $true
            cache_SHA256_and_mtimes_preserved = $true; requested_state_never_created = $true
            inspection_does_not_certify_build_readiness = $true; guest_CPU_or_graphics_started = $false
        }
        Write-Host ('WINDOWS_DOCTOR_RESULT ' + ($doctorReport | ConvertTo-Json -Compress))
        $study = Join-Path $Work 'own-generator-fixtures'
        $fixture = Join-Path $Repo 'scripts/recompiler_smoke.py'
        $null = Invoke-ProbeStep -Name 'EE-VU-own-inputs' -Executable $Python -Arguments @($fixture, 'prepare', $study)
        $null = Invoke-ProbeStep -Name 'EE-generator-usage' -Executable $cold.eerecomp -Arguments @() -ExpectedExit 2
        $null = Invoke-ProbeStep -Name 'VU-generator-usage' -Executable $cold.vurecomp -Arguments @() -ExpectedExit 1
        $null = Invoke-ProbeStep -Name 'EE-generator-invalid-input' -Executable $cold.eerecomp -Arguments @((Join-Path $study 'invalid.elf')) -ExpectedExit 1
        $null = Invoke-ProbeStep -Name 'EE-generator-own-input' -Executable $cold.eerecomp -Arguments @(
            (Join-Path $study 'program.elf'), '--out', (Join-Path $study 'ee'), '--stats') -Seconds 120
        $vuOutput = Invoke-ProbeStep -Name 'VU-generator-own-input' -Executable $cold.vurecomp -Arguments @(
            (Join-Path $study 'vu-input'), (Join-Path $study 'vu')) -Seconds 120
        if ($vuOutput.Trim() -cne '2 VU1 programs, 1 of them jump targets') { throw 'Missing original VU target closure.' }
        $badVU = Invoke-ProbeStep -Name 'VU-generator-wrong-key' -Executable $cold.vurecomp -Arguments @(
            (Join-Path $study 'bad-vu-input'), (Join-Path $study 'bad-vu')) -Seconds 120
        if ($badVU.Trim() -cne '0 VU1 programs, 0 of them jump targets') { throw 'Mismatched VU key was accepted.' }
        $output = Invoke-ProbeStep -Name 'EE-VU-whole-output' -Executable $Python -Arguments @(
            $fixture, 'verify', $study, '--generator-revision', $cold.generator_revision)
        $marker = 'NATIVE_RECOMPILER_CHECK '
        $lines = @($output -split '\r?\n' | Where-Object { $_.StartsWith($marker, [StringComparison]::Ordinal) })
        if ($lines.Count -ne 1) { throw 'Missing single native generator report.' }
        $check = $lines[0].Substring($marker.Length) | ConvertFrom-Json
        if ($check.passed -ne $true -or $check.host -cne 'windows' -or
            $check.generator_revision -cne $cold.generator_revision -or $check.EE_files -ne 3 -or
            $check.VU_files -ne 2 -or $check.VU_emitted_entries -ne 2 -or
            $check.owned_inputs_unchanged -ne $true -or $check.wrong_VU_key_rejected -ne $true -or
            $check.actual_output_normalized -ne $false -or $check.guest_CPU_or_game_started -ne $false) {
            throw 'Incomplete native generator emission contract.'
        }
        $origin = Get-Content -LiteralPath $cold.origin -Raw | ConvertFrom-Json
        return [ordered]@{
            passed = $true; native_PE32plus_AMD64 = $true; generator_revision = $cold.generator_revision
            inputs_SHA256 = $cold.inputs_sha256; source_tree_SHA256 = $cold.source_tree_sha256
            source_files = $origin.source.files; source_bytes = $origin.source.bytes
            configured_Release_MD_units = $cold.configured_md_units; executable_SHA256 = $cold.executable_sha256
            cold_and_warm_passed = $true; warm_executable_mtimes_unchanged = $true; warm_cache_reused_without_CMake = $true
            same_size_source_and_executable_corruption_refused_before_CMake = $true; exact_inputs_restored = $true
            executable_and_CMakeCache_hardlinks_refused_before_CMake = $true
            usage_statuses_and_invalid_ELF_checked = $true; literal_emission = $check; doctor = $doctorReport
            guest_CPU_or_game_started = $false; full_Windows_AOT_host_qualified = $false
        }
    } catch {
        $root = Join-Path $Repo '.work/native-tools/windows-x86_64'
        if (Test-Path -LiteralPath $root) {
            Get-ChildItem -LiteralPath $root -Filter 'build.log' -File -Recurse | ForEach-Object {
                Write-Host $_.FullName; Get-Content -LiteralPath $_.FullName -Tail 60 | Write-Host
            }
        }
        throw
    }
}
