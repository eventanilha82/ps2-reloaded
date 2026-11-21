# Original GSDevice12 with own packets on explicit WARP; no guest CPU or game.
# Uses the preflight's bounded, owned process runner and PE verifier.
function Test-WindowsGSComponent {
    param([string]$Repo, [string]$Work, [string]$Preparer, [string]$GSArchive,
          [string]$DependencyArchives, [string]$VCVars)
    $utf8 = [Text.UTF8Encoding]::new($false)
    $study = Join-Path $Work 'original-GS-D3D12'
    $null = New-Item -ItemType Directory -Path $study
    $batch = Join-Path $study 'component.cmd'
    $body = @"
@echo off
call "$VCVars" >nul
if errorlevel 1 exit /b 1
"$Preparer" --component "$Repo" "$GSArchive" "$DependencyArchives"
exit /b %errorlevel%
"@
    [IO.File]::WriteAllText($batch, $body.Replace("`r`n", "`n").Replace("`n", "`r`n"), $utf8)
    try {
        $component = (Invoke-ProbeStep -Name 'original-GS-component-build' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'component.cmd') -Seconds 1000 -WorkingDirectory $study) | ConvertFrom-Json
        if ($component.backend -cne 'direct3d12') { throw 'Original GS selected another backend.' }
        $build = Join-Path $component.directory 'build'
        $originPath = Join-Path $component.directory 'origin.json'
        $origin = Get-Content -LiteralPath $originPath -Raw | ConvertFrom-Json
        $stateCheck = Join-Path $build 'adapter/ps2_reloaded_gs_state_checks.exe'
        $memoryCheck = Join-Path $build 'adapter/ps2_reloaded_gs_wrapped_memory_checks.exe'
        foreach ($path in @($component.checks, $stateCheck, $memoryCheck)) { Assert-NativeAmd64 -Path $path }
        if ($origin.source_files_changed -ne 0 -or $origin.active_source_overrides -ne 8 -or
            $origin.windows_Release_MD_units -le 0 -or
            @($origin.direct3d12_resource_files.PSObject.Properties).Count -ne 11 -or
            (Get-FileHash -LiteralPath $stateCheck -Algorithm SHA256).Hash.ToLowerInvariant() -cne $origin.native_state_checks_sha256 -or
            (Get-FileHash -LiteralPath $memoryCheck -Algorithm SHA256).Hash.ToLowerInvariant() -cne $origin.host_memory_checks_sha256) {
            throw 'Missing original GS source/dependency/resource/runtime bindings.'
        }
        $times = @{}
        foreach ($artifact in $origin.archive_sha256.PSObject.Properties) {
            $path = Join-Path $build $artifact.Name
            if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -cne $artifact.Value) {
                throw 'Original GS static archive differs from the production receipt.'
            }
            $times[$path] = (Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks
        }
        $warm = (Invoke-ProbeStep -Name 'original-GS-component-warm' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'component.cmd') -Seconds 240 -WorkingDirectory $study) | ConvertFrom-Json
        $warmOrigin = Get-Content -LiteralPath $originPath -Raw | ConvertFrom-Json
        if ($warm.directory -cne $component.directory -or $warmOrigin.input_revision -cne $origin.input_revision -or
            $warmOrigin.checks_sha256 -cne $origin.checks_sha256 -or
            $warmOrigin.native_state_checks_sha256 -cne $origin.native_state_checks_sha256) {
            throw 'Original GS warm build changed its identity or executables.'
        }
        foreach ($path in $times.Keys) {
            if ((Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks -ne $times[$path]) {
                throw 'Warm original GS build rewrote a static archive.'
            }
        }
        function Read-NativeCheck([string]$Output, [string]$Marker) {
            $lines = @($Output -split '\r?\n' | Where-Object { $_.StartsWith($Marker, [StringComparison]::Ordinal) })
            if ($lines.Count -ne 1) { throw "Missing single native report: $Marker" }
            return $lines[0].Substring($Marker.Length).Trim() | ConvertFrom-Json
        }
        $memoryOutput = Invoke-ProbeStep -Name 'original-GS-Windows-aliases' -Executable $memoryCheck -Arguments @() -Seconds 90 -WorkingDirectory $study
        $memory = Read-NativeCheck $memoryOutput 'WINDOWS_WRAPPED_MEMORY_CHECK '
        if ($memory.passed -ne $true -or $memory.bytes -ne 4194304 -or $memory.aliases -ne 4 -or
            $memory.map_failure_positions -ne 4 -or $memory.repeated_cycles -ne 64 -or
            $memory.handle_count_preserved -ne $true -or $memory.all_reservations_released -ne $true -or
            $memory.GS_or_guest_CPU_started -ne $false) { throw 'Incomplete native VRAM alias/lifetime contract.' }
        $output = Invoke-ProbeStep -Name 'original-GS-WARP-packets-planes' -Executable $component.checks -Arguments @(
            $component.resources) -Seconds 180 -WorkingDirectory $study
        # 3 common checks + 3 sessions * (20 device + 2 * 18 frame-history checks).
        # D3D12 always has stencil; Vulkan's four absent-stencil checks do not apply.
        if ($output -notmatch '(?m)^RESULT checks=171 failures=0 backend=GSDevice12 original_GS=1 guest_CPU=none\r?$' -or
            @([regex]::Matches($output, '(?m)^CASE explicit_software_WARP_adapter ok=1\r?$')).Count -ne 3 -or
            @([regex]::Matches($output, '(?m)^CASE float32_stencil8_nonuniform_bits ok=1\r?$')).Count -ne 3 -or
            @([regex]::Matches($output, '(?m)^CASE (float32_absent_stencil_slots|absent_stencil_nonzero_rejected|absent_stencil_rejection_preserves_pixels) ok=1\r?$')).Count -ne 0) {
            Write-Host $output
            throw 'Missing original GSDevice12 literal GIF/FIFO/plane/snapshot completion on WARP.'
        }
        $alignmentOutput = Invoke-ProbeStep -Name 'original-GS-WARP-alignment' -Executable $stateCheck -Arguments @(
            $component.resources, 'alignment') -Seconds 180 -WorkingDirectory $study
        $alignment = Read-NativeCheck $alignmentOutput 'NATIVE_TRANSFER_CHECK '
        if ($alignment.passed -ne $true -or $alignment.cases -ne 96 -or $alignment.paths -ne 3 -or
            $alignment.offsets -ne 16 -or $alignment.split -ne $true) { throw 'Incomplete literal GS transfer alignment checks.' }
        $alphaOutput = Invoke-ProbeStep -Name 'original-GS-WARP-destination-alpha' -Executable $stateCheck -Arguments @(
            $component.resources, 'destination-alpha') -Seconds 180 -WorkingDirectory $study
        $alpha = Read-NativeCheck $alphaOutput 'NATIVE_DESTINATION_ALPHA_CHECK '
        if ($alpha.passed -ne $true -or $alpha.backend -cne 'direct3d12' -or $alpha.cases -ne 24 -or
            $alpha.pixels_per_case -ne 4096 -or $alpha.fetch_enabled_cases -ne 0 -or $alpha.fetch_disabled_cases -ne 24) {
            throw 'Incomplete original GS destination-alpha checks.'
        }
        $states = @()
        foreach ($scale in @(1, 4)) {
            $path = Join-Path $study "own-$scale.state"
            $writeOutput = Invoke-ProbeStep -Name "original-GS-WARP-state-$scale-write" -Executable $stateCheck -Arguments @(
                $component.resources, 'write', [string]$scale, $path) -Seconds 240 -WorkingDirectory $study
            $write = Read-NativeCheck $writeOutput 'NATIVE_STATE_CHECK '
            $hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
            $readOutput = Invoke-ProbeStep -Name "original-GS-WARP-state-$scale-read" -Executable $stateCheck -Arguments @(
                $component.resources, 'read', [string]$scale, $path) -Seconds 240 -WorkingDirectory $study
            $read = Read-NativeCheck $readOutput 'NATIVE_STATE_CHECK '
            $afterWrite = (Get-FileHash -LiteralPath ($path + '.write.after') -Algorithm SHA256).Hash.ToLowerInvariant()
            $afterRead = (Get-FileHash -LiteralPath ($path + '.read.after') -Algorithm SHA256).Hash.ToLowerInvariant()
            if ($write.passed -ne $true -or $read.passed -ne $true -or $write.scale -ne $scale -or $read.scale -ne $scale -or
                $write.fresh_process -ne $false -or $read.fresh_process -ne $true -or $write.after_hash -cne $read.after_hash -or
                $write.target_hash -cne $read.target_hash -or $afterWrite -cne $afterRead -or
                (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -cne $hash) {
                throw 'Original GS fresh-process state continuation differs.'
            }
            $states += [ordered]@{ scale = $scale; write = $write; read = $read; whole_continuation_equal = $true
                state_SHA256 = $hash; write_after_SHA256 = $afterWrite; read_after_SHA256 = $afterRead }
        }
        return [ordered]@{
            passed = $true; backend = 'GSDevice12'; software_adapter_requested = 'DXGI EnumWarpAdapter'; software_adapter_LUID_verified = $true
            literal_device_checks = 171; transfers = $alignment; destination_alpha = $alpha; states = $states; host_memory = $memory
            cold_and_warm_builds_passed = $true; warm_static_archives_unchanged = $true
            Release_MD_commands_checked = $origin.windows_Release_MD_units; original_source_files_changed = 0
            active_source_overrides = 8; shader_resources = 11; static_archives = @($origin.archive_sha256.PSObject.Properties).Count
            checks_SHA256 = $origin.checks_sha256; state_checks_SHA256 = $origin.native_state_checks_sha256
            memory_checks_SHA256 = $origin.host_memory_checks_sha256
            origin_SHA256 = (Get-FileHash -LiteralPath $originPath -Algorithm SHA256).Hash.ToLowerInvariant()
            original_GS_started = $true; guest_CPU_started = $false; physical_GPU_AV_FPS_or_game_acceptance = $false
        }
    } catch {
        $root = Join-Path $Repo '.work/gs-wgpu/component'
        if (Test-Path -LiteralPath $root) {
            Get-ChildItem -LiteralPath $root -Filter 'build.log' -File -Recurse | ForEach-Object {
                Write-Host $_.FullName
                $errorMatches = Get-Content -LiteralPath $_.FullName | Select-String -Pattern 'error:|CMake Error|error LNK|FAILED:' -Context 2,3
                $text = ($errorMatches | Select-Object -First 20 | Out-String)
                Write-Host $text.Substring(0, [Math]::Min($text.Length, 12000))
                Get-Content -LiteralPath $_.FullName -Tail 50 | Write-Host
            }
        }
        throw
    }
}
