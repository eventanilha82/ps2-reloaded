# Public ISO build/register/run/verify on owned inputs through the original AOT host.
function Test-WindowsAOTHost {
    param([string]$Repo, [string]$Work, [string]$VCVars, [string]$Python, [string]$Cargo,
          [string]$CLI, [string]$GSArchive, [string]$DependencyArchives)
    $utf8 = [Text.UTF8Encoding]::new($false)
    $null = Invoke-ProbeStep -Name 'EE-model-pinned-source' -Executable $CLI -Arguments @(
        '--project', $Repo, 'prepare-runtime-sources') -Seconds 120 -AllowPinnedFetch
    $null = Invoke-ProbeStep -Name 'Windows-AOT-host-example-build' -Executable $Cargo -Arguments @(
        'build', '--release', '--locked', '-p', 'ps2-reloaded', '--example', 'windows_iso_proof') -Seconds 300
    $example = Join-Path $Repo 'target/release/examples/windows_iso_proof.exe'
    Assert-NativeAmd64 -Path $example
    $sdlArchive = Join-Path (Join-Path $Work 'sdl-archives') 'SDL2-source.tar.gz'
    Copy-Item -LiteralPath $sdlArchive -Destination (Join-Path $DependencyArchives 'SDL2-source.tar.gz')
    $study = Join-Path $Work 'own-AOT-host'
    $checker = Join-Path $Repo 'scripts/windows_host_smoke.py'
    $inputs = (Invoke-ProbeStep -Name 'Windows-own-ISO-prepare' -Executable $Python -Arguments @(
        $checker, 'prepare', $study)) | ConvertFrom-Json
    $reports = @()
    foreach ($mode in @('web-recomp', 'pcsx2')) {
        $state = Join-Path $study ("Estado d'Ação " + $mode)
        $batch = Join-Path $Work ('own-host-' + $mode + '.cmd')
        $body = @"
@echo off
call "%PS2_RELOADED_PROOF_VCVARS%" >nul
if errorlevel 1 exit /b 1
set "PS2_GS_ADAPTER=warp"
set "PS2_RELOADED_NATIVE_TRACE=1"
"%PS2_RELOADED_PROOF_EXE%" "%PS2_RELOADED_PROOF_PROJECT%" "%PS2_RELOADED_PROOF_GS%" "%PS2_RELOADED_PROOF_DEPS%" "%PS2_RELOADED_PROOF_ISO%" "%PS2_RELOADED_PROOF_CONTROL%" "%PS2_RELOADED_PROOF_STATE%" "%PS2_RELOADED_PROOF_CLI%" "%PS2_RELOADED_PROOF_MODE%"
exit /b %errorlevel%
"@
        [IO.File]::WriteAllText($batch, $body.Replace("`r`n", "`n").Replace("`n", "`r`n"), $utf8)
        try {
            $null = Invoke-ProbeStep -Name ('Windows-AOT-host-' + $mode) -Executable $env:ComSpec -Arguments @(
                '/d', '/c', [IO.Path]::GetFileName($batch)) -Seconds 1200 -WorkingDirectory $Work -Environment @{
                    PS2_RELOADED_PROOF_VCVARS = $VCVars; PS2_RELOADED_PROOF_EXE = $example
                    PS2_RELOADED_PROOF_PROJECT = $Repo; PS2_RELOADED_PROOF_GS = $GSArchive
                    PS2_RELOADED_PROOF_DEPS = $DependencyArchives; PS2_RELOADED_PROOF_ISO = $inputs.ISO
                    PS2_RELOADED_PROOF_CONTROL = $inputs.control_ISO; PS2_RELOADED_PROOF_STATE = $state
                    PS2_RELOADED_PROOF_CLI = $CLI; PS2_RELOADED_PROOF_MODE = $mode
                }
            $result = (Invoke-ProbeStep -Name ('Windows-AOT-host-verify-' + $mode) -Executable $Python -Arguments @(
                $checker, 'verify', $study, '--spu2', $mode)) | ConvertFrom-Json
            if ($result.passed -ne $true -or $result.actual_ISO_to_original_EE_VU_AOT_to_GSDevice12 -ne $true -or
                $result.public_direct_ISO_flow_qualified -ne $true -or $result.full_public_Windows_CLI_qualified -ne $false -or $result.VU_literal_effect -ne 37 -or
                $result.whole_state_continuation_equal -ne $true -or $result.whole_terminal_resume_equal -ne $true) {
                throw 'Incomplete original Windows AOT host proof.'
            }
            $reports += $result
            Write-Host ('WINDOWS_AOT_HOST_RESULT ' + ($result | ConvertTo-Json -Depth 30 -Compress))
        } catch {
            $nativeResult = Join-Path $state 'native-result.json'
            if (Test-Path -LiteralPath $nativeResult -PathType Leaf) {
                Write-Host 'OWN_NATIVE_RESULT_BEGIN'
                Get-Content -LiteralPath $nativeResult -Raw | Write-Host
                Write-Host 'OWN_NATIVE_RESULT_END'
            }
            foreach ($root in @((Join-Path $Repo '.work/win-aot'), $study)) {
                if (Test-Path -LiteralPath $root) {
                    Get-ChildItem -LiteralPath $root -File -Recurse -Filter '*.log' | Where-Object { $_.Length -gt 0 } | ForEach-Object {
                        $logPath = $_.FullName
                        Write-Host $logPath
                        # Parallel successful units can bury the first failed unit
                        # under warnings. Read errors from the whole owned log.
                        $diagnostics = @(Select-String -LiteralPath $logPath -Pattern '\berror\b|FAILED:|Traceback|HOST_ERROR:|UNSUPPORTED_HOST_CALL:' -Context 2,4 | Select-Object -First 32)
                        foreach ($diagnostic in $diagnostics) {
                            $diagnostic.Context.PreContext | ForEach-Object { Write-Host $_ }
                            Write-Host $diagnostic.Line
                            $diagnostic.Context.PostContext | ForEach-Object { Write-Host $_ }
                        }
                        Get-Content -LiteralPath $logPath -Tail 70 | Write-Host
                    }
                }
            }
            throw
        }
    }
    return [ordered]@{
        passed = $true; SPU2_modes = @('web-recomp', 'pcsx2'); own_ISO_host_reports = $reports
        public_direct_ISO_flow_qualified = $true; full_public_Windows_CLI_qualified = $false; physical_AV_input_GPU_FPS_or_game_acceptance = $false
    }
}
