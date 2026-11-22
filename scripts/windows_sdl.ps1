# Source-built shared SDL dependency; dummy devices do not qualify physical AV/input.
function Test-WindowsSDL {
    param([string]$Repo, [string]$Work, [string]$Preparer, [string]$VCVars, [string]$Curl)
    $utf8 = [Text.UTF8Encoding]::new($false)
    $pins = (Invoke-ProbeStep -Name 'SDL-native-pins' -Executable $Preparer -Arguments @('--sdl-pins')) | ConvertFrom-Json
    if ($pins.dependency.Count -ne 1 -or $pins.dependency[0].name -cne 'SDL2') { throw 'Unexpected shared SDL source closure.' }
    $pin = $pins.dependency[0]
    $archives = Join-Path $Work 'sdl-archives'
    $null = New-Item -ItemType Directory -Path $archives
    $archive = Join-Path $archives $pin.archive
    $null = Invoke-ProbeStep -Name 'SDL-source-download' -Executable $Curl -Arguments @(
        '--fail', '--location', '--connect-timeout', '20', '--max-time', '120', '--output', $archive, $pin.url) -Seconds 135
    if ((Get-Item -LiteralPath $archive).Length -ne $pin.archive_bytes -or
        (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -cne $pin.archive_sha256) {
        throw 'Pinned SDL archive size or SHA256 differs.'
    }
    $batch = Join-Path $Work 'prepare-sdl.cmd'
    $body = @"
@echo off
call "$VCVars" >nul
if errorlevel 1 exit /b 1
"$Preparer" --sdl "$Repo" "$archives"
exit /b %errorlevel%
"@
    [IO.File]::WriteAllText($batch, $body.Replace("`r`n", "`n").Replace("`n", "`r`n"), $utf8)
    try {
        $cold = (Invoke-ProbeStep -Name 'SDL-native-cold' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-sdl.cmd') -Seconds 720 -WorkingDirectory $Work) | ConvertFrom-Json
        Assert-NativeAmd64 -Path $cold.probe
        $times = @{}
        foreach ($path in @($cold.probe, $cold.library, (Join-Path $cold.prefix 'include/SDL2/SDL.h'))) {
            $times[$path] = (Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks
        }
        $beforeWarm = (Get-Item -LiteralPath $cold.log).Length
        $warm = (Invoke-ProbeStep -Name 'SDL-native-warm' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-sdl.cmd') -Seconds 180 -WorkingDirectory $Work) | ConvertFrom-Json
        if ($cold.reused -ne $false -or $warm.reused -ne $true -or $cold.identity -cne $warm.identity -or
            $cold.prefix_tree_sha256 -cne $warm.prefix_tree_sha256 -or $warm.configured_md_units -le 0) {
            throw 'SDL cold/warm cache identity differs.'
        }
        foreach ($path in $times.Keys) {
            if ((Get-Item -LiteralPath $path).LastWriteTimeUtc.Ticks -ne $times[$path]) { throw 'Warm SDL build rewrote an installed artifact.' }
        }
        $bytes = [IO.File]::ReadAllBytes($cold.log)
        $added = $utf8.GetString($bytes, [int]$beforeWarm, $bytes.Length - [int]$beforeWarm) | ConvertFrom-Json
        if ($added.passed -ne $true -or $added.audio_driver -cne 'dummy') { throw 'Warm SDL reuse unexpectedly ran build tools.' }
        foreach ($control in @(
            @{ path = (Join-Path $cold.source 'include/SDL.h'); name = 'source'; message = 'Native source tree differs from its exact pin' },
            @{ path = (Join-Path $cold.prefix 'include/SDL2/SDL.h'); name = 'prefix'; message = 'Cached Windows SDL artifacts changed' },
            @{ path = $cold.probe; name = 'executable'; message = 'Cached Windows SDL artifacts changed' })) {
            $original = [IO.File]::ReadAllBytes($control.path)
            $changed = [byte[]]$original.Clone(); $changed[0] = $changed[0] -bxor 1
            $size = (Get-Item -LiteralPath $cold.log).Length
            try {
                [IO.File]::WriteAllBytes($control.path, $changed)
                $name = 'SDL-corruption-' + $control.name
                $null = Invoke-ProbeStep -Name $name -Executable $env:ComSpec -Arguments @(
                    '/d', '/c', 'prepare-sdl.cmd') -Seconds 180 -WorkingDirectory $Work -ExpectedExit 1
                if ([IO.File]::ReadAllText((Join-Path $Work ($name + '.stderr')), $utf8) -notmatch $control.message -or
                    (Get-Item -LiteralPath $cold.log).Length -ne $size) { throw 'Changed SDL cache was not refused before build/probe execution.' }
            } finally { [IO.File]::WriteAllBytes($control.path, $original) }
        }
        foreach ($target in @($cold.library, (Join-Path $cold.directory 'build/CMakeCache.txt'))) {
            $outside = Join-Path $Work ('owned-outside-SDL-' + [IO.Path]::GetFileName($target))
            $expected = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
            $size = (Get-Item -LiteralPath $cold.log).Length
            Move-Item -LiteralPath $target -Destination $outside
            try {
                $null = New-Item -ItemType HardLink -Path $target -Target $outside
                $name = 'SDL-alias-' + [IO.Path]::GetFileName($target)
                $null = Invoke-ProbeStep -Name $name -Executable $env:ComSpec -Arguments @(
                    '/d', '/c', 'prepare-sdl.cmd') -Seconds 180 -WorkingDirectory $Work -ExpectedExit 1
                if ([IO.File]::ReadAllText((Join-Path $Work ($name + '.stderr')), $utf8) -notmatch 'must not be a hardlink' -or
                    (Get-Item -LiteralPath $cold.log).Length -ne $size -or
                    (Get-FileHash -LiteralPath $outside -Algorithm SHA256).Hash -cne $expected) {
                    throw 'Aliased SDL input was not refused before build/probe execution.'
                }
            } finally {
                if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target }
                Move-Item -LiteralPath $outside -Destination $target
            }
        }
        $restored = (Invoke-ProbeStep -Name 'SDL-native-restored' -Executable $env:ComSpec -Arguments @(
            '/d', '/c', 'prepare-sdl.cmd') -Seconds 180 -WorkingDirectory $Work) | ConvertFrom-Json
        if ($restored.reused -ne $true -or $restored.identity -cne $cold.identity -or
            $restored.prefix_tree_sha256 -cne $cold.prefix_tree_sha256 -or $restored.api.passed -ne $true) {
            throw 'SDL cache did not recover after exact restoration.'
        }
        $origin = Get-Content -LiteralPath $cold.origin -Raw | ConvertFrom-Json
        return [ordered]@{
            passed = $true; source_commit = $pins.source_commit; source_files = $pin.files; source_bytes = $pin.bytes
            archive_SHA256 = $pin.archive_sha256; source_tree_SHA256 = $pin.tree_sha256; source_bytes_normalized = $false
            excluded_original_android_links = $pin.exclude; prefix_tree_SHA256 = $cold.prefix_tree_sha256
            identity = $cold.identity; native_PE32plus_AMD64 = $true; configured_Release_MD_units = $cold.configured_md_units
            prefix_files = $origin.prefix.files; prefix_bytes = $origin.prefix.bytes
            static_library_SHA256 = (Get-FileHash -LiteralPath $cold.library -Algorithm SHA256).Hash.ToLowerInvariant()
            cold_and_warm_passed = $true; warm_artifact_mtimes_unchanged = $true; warm_cache_reused_without_CMake = $true
            same_size_source_prefix_and_executable_corruption_refused_before_tools = $true
            static_library_and_CMakeCache_hardlinks_refused_before_tools = $true; exact_inputs_restored = $true
            positive_API_runs = 3; API = $restored.api; physical_AV_or_controller = $false
            guest_CPU_or_game_started = $false; full_Windows_AOT_host_qualified = $false
        }
    } catch {
        $root = Join-Path $Repo '.work/gs-wgpu/windows-sdl'
        if (Test-Path -LiteralPath $root) {
            Get-ChildItem -LiteralPath $root -File -Recurse | Where-Object { $_.Name -in @('build.log', 'extract.log') } | ForEach-Object {
                Write-Host $_.FullName; Get-Content -LiteralPath $_.FullName -Tail 60 | Write-Host
            }
        }
        throw
    }
}
