//! Own-ISO qualification of the public Windows CLI and registered native runner.
//! Uses the same production builder/Job; snapshots use original runner arguments.
use anyhow::{Result, ensure};
use runtime_bridge::{ContextPaths, Receipt, gs_runner, spu2};
use std::{
    fs,
    path::{Path, PathBuf},
    process::Command,
    sync::{
        Arc,
        atomic::{AtomicBool, Ordering},
    },
    time::{Duration, Instant},
};

#[allow(clippy::too_many_arguments)]
fn execute(
    ctx: &ContextPaths,
    built: &gs_runner::Build,
    receipt: &Receipt,
    directory: &Path,
    label: &str,
    frames: u32,
    scale: u32,
    save: Option<(u32, &Path)>,
    load: Option<&Path>,
    dump: Option<&Path>,
    window: bool,
    warm: bool,
    cancel: &AtomicBool,
) -> Result<PathBuf> {
    ensure!(
        directory
            .canonicalize()?
            .starts_with(ctx.project.canonicalize()?),
        "Own proof output must stay in the project"
    );
    runtime_bridge::gs_runtime::verify_game(ctx, &receipt.game_id)?;
    let log = directory.join(format!("{label}.log"));
    let mut cmd = Command::new(&built.runner);
    cmd.current_dir(directory)
        .arg(&receipt.elf)
        .arg("--disc")
        .arg(&receipt.source)
        .arg("--memcard")
        .arg(directory.join("own-card.ps2"))
        .arg("--ntsc")
        .arg("--frames")
        .arg(frames.to_string())
        .env("PS2_GS", "off")
        .env("PS2_SCALE", scale.to_string())
        .env("PS2_VU_JIT", "0")
        .env("PS2_GS_ADAPTER", "warp")
        .env("SDL_AUDIODRIVER", "dummy")
        .env("SDL_VIDEODRIVER", "windows")
        .env(
            "PS2_GS_RESOURCES",
            built
                .runner
                .parent()
                .ok_or_else(|| anyhow::anyhow!("Missing registered runner"))?
                .join("resources"),
        );
    if let Some((frame, path)) = save {
        cmd.arg("--save-state")
            .arg(format!("{frame}:{}", path.display()));
    }
    if let Some(path) = load {
        cmd.arg("--load-state").arg(path);
    }
    if let Some(path) = dump {
        cmd.env("PS2_DUMP", path);
    }
    if window {
        cmd.arg("--window");
    }
    if warm {
        cmd.env("PS2_GS_WARM_PIPELINES", "1");
    } else {
        cmd.env_remove("PS2_GS_WARM_PIPELINES");
    }
    ensure!(
        runtime_bridge::run_logged(&mut cmd, &log, Some(Duration::from_secs(45)), cancel)?
            .success(),
        "Own Windows host execution failed: {}",
        log.display()
    );
    let text = fs::read_to_string(&log)?;
    check_execution(&text, built, &log, frames, scale, window)?;
    runtime_bridge::gs_runtime::verify_game(ctx, &receipt.game_id)?;
    Ok(log)
}
fn check_execution(
    text: &str,
    built: &gs_runner::Build,
    log: &Path,
    frames: u32,
    scale: u32,
    window: bool,
) -> Result<()> {
    let expected_scale =
        format!("[gpu] internal scale: requested={scale} effective={scale} backend=GS/direct3d12");
    let expected_audio = format!("[spu2] backend={}", built.spu2.name());
    ensure!(
        text.lines()
            .filter(|line| line.starts_with("[gpu] internal scale:"))
            .eq([expected_scale.as_str()])
            && text
                .lines()
                .filter(|line| line.starts_with("[spu2] backend="))
                .eq([expected_audio.as_str()]),
        "Windows host scale or SPU2 differs from the requested execution"
    );
    let stops: Vec<_> = text
        .lines()
        .filter(|line| line.starts_with("[ee] stopped after "))
        .collect();
    ensure!(stops.len() == 1, "Expected exactly one native EE stop");
    let prefix = format!("[ee] stopped after {frames} frames, ");
    let (cycles, reason) = stops[0]
        .strip_prefix(&prefix)
        .and_then(|value| value.split_once(" cycles: "))
        .ok_or_else(|| anyhow::anyhow!("Native Windows EE frame count differs"))?;
    ensure!(
        reason == "frame limit reached" && cycles.parse::<u64>()? > 0,
        "Native Windows EE did not stop at its requested frame limit"
    );
    for marker in [
        "[aot] vu1_interpreted_calls=0",
        "[host-lifecycle] GS and surface destroyed on owner",
        "EXPLICIT_STOP: AOT GS/direct3d12 returned result=0",
        "[GS/direct3d12-adapter] flags=",
    ] {
        ensure!(
            text.contains(marker),
            "Missing {marker} in {}",
            log.display()
        );
    }
    ensure!(
        !text.contains("HOST_ERROR:") && !text.contains("UNSUPPORTED_HOST_CALL:"),
        "Windows host reported an error"
    );
    if window {
        ensure!(
            text.contains("[window] presenting through WebGPU")
                && text.contains("[windows-host] video=windows audio=dummy device=1"),
            "Native Win32 window/dummy audio was not confirmed"
        );
    }
    Ok(())
}
fn cli_command(ctx: &ContextPaths, cli: &Path) -> Command {
    let mut command = Command::new(cli);
    command
        .arg("--project")
        .arg(&ctx.project)
        .arg("--state-dir")
        .arg(&ctx.state)
        .env("PS2_GS_ADAPTER", "warp")
        .env("PS2_VU_JIT", "0")
        .env("SDL_AUDIODRIVER", "dummy")
        .env("SDL_VIDEODRIVER", "windows");
    command
}
fn call_cli(
    mut command: Command,
    log: &Path,
    success: bool,
    seconds: u64,
    cancel: &AtomicBool,
) -> Result<String> {
    let status = runtime_bridge::run_logged(
        &mut command,
        log,
        Some(Duration::from_secs(seconds)),
        cancel,
    )?;
    ensure!(
        status.success() == success,
        "Unexpected CLI status {status}: {}",
        log.display()
    );
    Ok(fs::read_to_string(log)?)
}
fn build_command(
    ctx: &ContextPaths,
    cli: &Path,
    archive: &Path,
    dependencies: &Path,
    iso: &Path,
    audio: spu2::Backend,
) -> Command {
    let mut command = cli_command(ctx, cli);
    command
        .arg("build-gs")
        .arg("auto")
        .arg(archive)
        .arg("--iso")
        .arg(iso)
        .args(["--frames", "2", "--rounds", "3", "--spu2", audio.name()])
        .arg("--dependency-archives")
        .arg(dependencies);
    command
}
#[allow(clippy::too_many_arguments)]
fn public_build(
    ctx: &ContextPaths,
    cli: &Path,
    archive: &Path,
    dependencies: &Path,
    iso: &Path,
    audio: spu2::Backend,
    directory: &Path,
    label: &str,
    cancel: &AtomicBool,
) -> Result<(gs_runner::Build, Receipt)> {
    let output = call_cli(
        build_command(ctx, cli, archive, dependencies, iso, audio),
        &directory.join(format!("cli-build-{label}.log")),
        true,
        1200,
        cancel,
    )?;
    // Own controlled CLI invocation: progress is on stderr before its one final JSON document.
    let start = if output.starts_with('{') {
        0
    } else {
        output
            .find("\n{")
            .map(|n| n + 1)
            .ok_or_else(|| anyhow::anyhow!("Missing public build JSON"))?
    };
    let selected: runtime_bridge::gs_runtime::NativeBuild = serde_json::from_str(&output[start..])?;
    let verified = runtime_bridge::gs_runtime::verify_game(ctx, &selected.build.game_id)?;
    ensure!(
        serde_json::to_value(&selected)? == serde_json::to_value(&verified)?,
        "CLI output differs from the registered artifact"
    );
    ensure!(
        selected.backend == runtime_bridge::gs_backend::Backend::Direct3d12
            && selected.spu2 == Some(audio),
        "Public Windows backend or mixer differs"
    );
    fs::write(
        directory.join(format!("selected-{label}.json")),
        serde_json::to_vec_pretty(&selected)?,
    )?;
    let receipt = selected.build;
    let artifact = receipt
        .runner
        .parent()
        .ok_or_else(|| anyhow::anyhow!("Missing registered artifact directory"))?
        .to_path_buf();
    // Descriptor of the real registered result, not another builder or receipt.
    let built = gs_runner::Build {
        backend: selected.backend,
        spu2: audio,
        format: 1,
        game_id: receipt.game_id.clone(),
        directory: artifact.clone(),
        runner: receipt.runner.clone(),
        origin: artifact.join("origin.json"),
        log: receipt.build_log.clone(),
        experimental: true,
    };
    Ok((built, receipt))
}
fn native_stage_root(ctx: &ContextPaths) -> PathBuf {
    rea_launcher::paths::simplify_extended_length(&ctx.project).join(".work/win-aot")
}
fn native_stages(ctx: &ContextPaths) -> Result<std::collections::BTreeSet<PathBuf>> {
    let root = native_stage_root(ctx);
    if !root.try_exists()? {
        return Ok(Default::default());
    }
    Ok(fs::read_dir(root)?
        .map(|entry| entry.map(|entry| entry.path()))
        .collect::<std::io::Result<_>>()?)
}
fn native_logs(ctx: &ContextPaths) -> Result<std::collections::BTreeSet<PathBuf>> {
    let root = ctx.state.join("logs");
    if !root.try_exists()? {
        return Ok(Default::default());
    }
    let mut files = std::collections::BTreeSet::new();
    for entry in fs::read_dir(root)? {
        let entry = entry?;
        if entry.file_type()?.is_file() && entry.path().extension().is_some_and(|e| e == "log") {
            files.insert(entry.path());
        }
    }
    Ok(files)
}
#[allow(clippy::too_many_arguments)]
fn public_run(
    ctx: &ContextPaths,
    cli: &Path,
    built: &gs_runner::Build,
    receipt: &Receipt,
    directory: &Path,
    label: &str,
    frames: u32,
    scale: Option<u32>,
    dump: Option<&Path>,
    window: bool,
    warm: bool,
    cancel: &AtomicBool,
) -> Result<()> {
    let before = native_logs(ctx)?;
    let mut command = cli_command(ctx, cli);
    command
        .arg("run")
        .arg(&receipt.game_id)
        .args(["--native-gs", "--timeout", "30", "--frames"])
        .arg(frames.to_string())
        // The public launcher must override inherited backend/resource settings.
        .env("PS2_SCALE", "8")
        .env(
            "PS2_GS_RESOURCES",
            directory.join("must-not-be-used-resources"),
        );
    if !window {
        command.arg("--headless");
    }
    if let Some(value) = scale {
        command.arg("--scale").arg(value.to_string());
    }
    if let Some(path) = dump {
        command.env("PS2_DUMP", path);
    } else {
        command.env_remove("PS2_DUMP");
    }
    if warm {
        command.env("PS2_GS_WARM_PIPELINES", "1");
    } else {
        command.env_remove("PS2_GS_WARM_PIPELINES");
    }
    call_cli(
        command,
        &directory.join(format!("cli-{label}.log")),
        true,
        45,
        cancel,
    )?;
    let after = native_logs(ctx)?;
    let added: Vec<_> = after.difference(&before).collect();
    ensure!(
        added.len() == 1,
        "Expected one actual native log from public run"
    );
    let log = directory.join(format!("{label}.log"));
    fs::copy(added[0], &log)?;
    check_execution(
        &fs::read_to_string(&log)?,
        built,
        &log,
        frames,
        scale.unwrap_or(1),
        window,
    )?;
    runtime_bridge::gs_runtime::verify_game(ctx, &receipt.game_id)?;
    Ok(())
}
fn public_option_controls(
    ctx: &ContextPaths,
    cli: &Path,
    receipt: &Receipt,
    archive: &Path,
    dependencies: &Path,
    directory: &Path,
    cancel: &AtomicBool,
) -> Result<()> {
    let rejected = directory.join("option-state-must-remain-absent");
    let missing = directory.join("project-must-remain-absent");
    for (label, explicit) in [("project-environment", false), ("project-explicit", true)] {
        let mut command = Command::new(cli);
        command
            .current_dir(directory)
            .arg("--state-dir")
            .arg(&rejected)
            .env(
                "PS2RECOMP_PROJECT",
                if explicit { &missing } else { &ctx.project },
            );
        if explicit {
            command.arg("--project").arg(&ctx.project);
        }
        command.arg("inspect").arg(&receipt.source);
        let output = call_cli(
            command,
            &directory.join(format!("option-{label}.log")),
            true,
            30,
            cancel,
        )?;
        let observed: runtime_bridge::Inspection = serde_json::from_str(&output)?;
        ensure!(
            observed.game_id.as_deref() == Some(receipt.game_id.as_str())
                && observed.sha256 == receipt.iso_sha256
                && !rejected.try_exists()?
                && !missing.try_exists()?,
            "Project option did not inspect the registered ISO read-only: {label}"
        );
    }
    let before_logs = native_logs(ctx)?;
    for (label, flags, reason) in [
        (
            "unbounded",
            ["--headless"].as_slice(),
            "Headless runs need --frames",
        ),
        (
            "zero-frames",
            &["--headless", "--frames", "0"],
            "Frame and time limits must be positive",
        ),
        (
            "zero-timeout",
            &["--headless", "--frames", "1", "--timeout", "0"],
            "Frame and time limits must be positive",
        ),
        (
            "zero-scale",
            &["--headless", "--frames", "1", "--scale", "0"],
            "for '--scale <SCALE>'",
        ),
        (
            "nine-scale",
            &["--headless", "--frames", "1", "--scale", "9"],
            "for '--scale <SCALE>'",
        ),
    ] {
        let mut command = cli_command(ctx, cli);
        command
            .arg("run")
            .arg(&receipt.game_id)
            .arg("--native-gs")
            .args(flags);
        let output = call_cli(
            command,
            &directory.join(format!("option-{label}.log")),
            false,
            30,
            cancel,
        )?;
        ensure!(
            output.contains(reason) && native_logs(ctx)? == before_logs,
            "Invalid public run limits wrote native logs or were refused for another reason: {label}"
        );
    }
    let before_stages = native_stages(ctx)?;
    for (label, frames, rounds) in [
        ("zero-discovery-frames", "0", "3"),
        ("zero-rounds", "2", "0"),
        ("too-many-rounds", "2", "33"),
    ] {
        let mut command = Command::new(cli);
        command
            .arg("--project")
            .arg(&ctx.project)
            .arg("--state-dir")
            .arg(&rejected)
            .args(["build-gs", "auto"])
            .arg(archive)
            .arg("--iso")
            .arg(&receipt.source)
            .arg("--dependency-archives")
            .arg(dependencies)
            .args(["--frames", frames, "--rounds", rounds]);
        let output = call_cli(
            command,
            &directory.join(format!("option-{label}.log")),
            false,
            30,
            cancel,
        )?;
        ensure!(
            output.contains("Exploration needs positive frames and 1–32 rounds")
                && !rejected.try_exists()?
                && native_stages(ctx)? == before_stages,
            "Invalid discovery limits reached staging or were refused for another reason: {label}"
        );
    }
    Ok(())
}
fn public_deadline(
    ctx: &ContextPaths,
    cli: &Path,
    receipt: &Receipt,
    directory: &Path,
    cancel: &AtomicBool,
) -> Result<serde_json::Value> {
    const DEADLINE: Duration = Duration::from_secs(5);
    const FRAME_CAP: u32 = 1_000_000;
    const READY: &str = "[GS/direct3d12] experimental AOT host ready;";
    let log = directory.join("option-deadline.log");
    let before = native_logs(ctx)?;
    let mut command = cli_command(ctx, cli);
    command
        .arg("run")
        .arg(&receipt.game_id)
        .args(["--native-gs", "--headless", "--scale", "1", "--frames"])
        .arg(FRAME_CAP.to_string())
        .arg("--timeout")
        .arg(DEADLINE.as_secs().to_string());

    // The runner writes READY to stderr after creating the real GS device.
    // Observe its own new log during the call. run_logged then checks the outer
    // Job is empty, and the inner timeout error requires the same cleanup.
    let started = Instant::now();
    let returned = AtomicBool::new(false);
    let (status, observation, elapsed) = std::thread::scope(|scope| {
        let observer = scope.spawn(|| -> Result<Option<(PathBuf, Duration)>> {
            while !returned.load(Ordering::Acquire) {
                for candidate in native_logs(ctx)?.difference(&before) {
                    let bytes = fs::read(candidate)?;
                    if String::from_utf8_lossy(&bytes)
                        .lines()
                        .any(|line| line.starts_with(READY))
                        && !returned.load(Ordering::Acquire)
                    {
                        return Ok(Some((candidate.clone(), started.elapsed())));
                    }
                }
                std::thread::sleep(Duration::from_millis(25));
            }
            Ok(None)
        });
        let status =
            runtime_bridge::run_logged(&mut command, &log, Some(Duration::from_secs(25)), cancel);
        let elapsed = started.elapsed();
        returned.store(true, Ordering::Release);
        (status, observer.join(), elapsed)
    });
    let status = status?;
    let (runner_log, seen) = observation
        .map_err(|_| anyhow::anyhow!("Windows deadline observer panicked"))??
        .ok_or_else(|| anyhow::anyhow!("Deadline did not observe the runner starting D3D12"))?;
    let after = native_logs(ctx)?;
    let output = fs::read_to_string(log)?;
    let runner_output = fs::read(&runner_log)?;
    let runner_output = String::from_utf8_lossy(&runner_output);
    ensure!(
        status.code() == Some(1)
            && !cancel.load(Ordering::Relaxed)
            && (DEADLINE..Duration::from_secs(17)).contains(&elapsed)
            && seen < elapsed
            && after.difference(&before).eq([&runner_log])
            && output.contains(&format!(
                "Running {}. Log: {}",
                receipt.game_id,
                runner_log.display()
            ))
            && output.contains("Windows process failed; log:")
            && output.contains("Process stopped (interrupted or time limit reached)")
            && !output.contains("Process exited. Log:")
            && !runner_output.contains("[ee] stopped after ")
            && !runner_output.contains("EXPLICIT_STOP:"),
        "Windows --timeout did not stop an active runner through its own Job: exit {status}, elapsed {elapsed:?}"
    );
    Ok(serde_json::json!({
        "frame_cap": FRAME_CAP, "seconds": DEADLINE.as_secs(), "cli_exit": status.code(),
        "elapsed_millis": elapsed.as_millis(), "runner_ready_millis": seen.as_millis(),
        "runner_log": runner_log, "owned_job_closed": true
    }))
}
fn public_verify(
    ctx: &ContextPaths,
    cli: &Path,
    receipt: &Receipt,
    log: &Path,
    cancel: &AtomicBool,
) -> Result<()> {
    let mut command = cli_command(ctx, cli);
    command
        .arg("verify")
        .arg(&receipt.game_id)
        .arg("--native-gs");
    let text = call_cli(command, log, true, 30, cancel)?;
    ensure!(
        text.contains("hashes and native architecture verified"),
        "Missing actual public verification"
    );
    Ok(())
}
fn cache_files(
    ctx: &ContextPaths,
    built: &gs_runner::Build,
    receipt: &Receipt,
) -> Result<std::collections::BTreeMap<PathBuf, (String, u128)>> {
    let stage = built
        .log
        .parent()
        .ok_or_else(|| anyhow::anyhow!("Missing original native stage"))?;
    let mut files = std::collections::BTreeMap::new();
    for path in [
        built.runner.clone(),
        receipt.elf.clone(),
        built.origin.clone(),
        stage.join("b/ps2game.lib"),
        ctx.state
            .join("games")
            .join(&receipt.game_id)
            .join("build-gs.json"),
    ] {
        let modified = fs::metadata(&path)?
            .modified()?
            .duration_since(std::time::UNIX_EPOCH)?
            .as_nanos();
        files.insert(path.clone(), (runtime_bridge::sha256(&path)?, modified));
    }
    Ok(files)
}
fn corruption_checks(
    ctx: &ContextPaths,
    cli: &Path,
    built: &gs_runner::Build,
    receipt: &Receipt,
    directory: &Path,
    cancel: &AtomicBool,
) -> Result<Vec<&'static str>> {
    let origin: serde_json::Value = serde_json::from_slice(&fs::read(&built.origin)?)?;
    let resources = origin["direct3d12_resource_files"]
        .as_object()
        .ok_or_else(|| anyhow::anyhow!("Missing D3D resources"))?;
    let shader = resources
        .keys()
        .find(|name| name.ends_with(".hlsl"))
        .ok_or_else(|| anyhow::anyhow!("Missing own HLSL control"))?;
    let mut cases = Vec::new();
    for (label, path, reason) in [
        (
            "runner",
            built.runner.clone(),
            "Runner SHA-256 differs from the build receipt",
        ),
        (
            "origin",
            built.origin.clone(),
            "Native GS origin hash changed",
        ),
        (
            "HLSL",
            built.directory.join("resources").join(shader),
            "Native GS resource changed:",
        ),
    ] {
        let original = fs::read(&path)?;
        ensure!(!original.is_empty(), "Empty corruption control file");
        let metadata = fs::metadata(&path)?;
        let permissions = metadata.permissions();
        let modified = metadata.modified()?;
        #[cfg(windows)]
        if permissions.readonly() {
            let mut writable = permissions.clone();
            writable.set_readonly(false);
            fs::set_permissions(&path, writable)?;
        }
        let tested = (|| -> Result<()> {
            let mut changed = original.clone();
            changed[0] ^= 1;
            fs::write(&path, changed)?;
            let before = native_logs(ctx)?;
            let mut command = cli_command(ctx, cli);
            command.arg("run").arg(&receipt.game_id).args([
                "--native-gs",
                "--headless",
                "--frames",
                "8",
                "--timeout",
                "30",
            ]);
            let output = call_cli(
                command,
                &directory.join(format!("refuse-{label}.log")),
                false,
                30,
                cancel,
            )?;
            ensure!(
                output.contains(reason),
                "Corruption control refused for another reason: {label}"
            );
            ensure!(
                before == native_logs(ctx)?,
                "Corrupt artifact reached native execution"
            );
            Ok(())
        })();
        fs::write(&path, &original)?;
        fs::File::options()
            .write(true)
            .open(&path)?
            .set_times(fs::FileTimes::new().set_modified(modified))?;
        fs::set_permissions(&path, permissions)?;
        tested?;
        runtime_bridge::gs_runtime::verify_game(ctx, &receipt.game_id)?;
        cases.push(label);
    }
    Ok(cases)
}
#[allow(clippy::too_many_arguments)]
fn interrupted_build(
    ctx: &ContextPaths,
    cli: &Path,
    archive: &Path,
    dependencies: &Path,
    receipt: &Receipt,
    audio: spu2::Backend,
    directory: &Path,
    parent_cancel: &AtomicBool,
) -> Result<PathBuf> {
    let root = native_stage_root(ctx);
    let known = native_stages(ctx)?;
    let stopped = AtomicBool::new(false);
    let log = directory.join("cli-interrupted-build.log");
    std::thread::scope(|scope| -> Result<PathBuf> {
        let observer = scope.spawn(|| -> Result<PathBuf> {
            let until = std::time::Instant::now() + Duration::from_secs(45);
            while std::time::Instant::now() < until {
                if parent_cancel.load(Ordering::Relaxed) {
                    stopped.store(true, Ordering::Relaxed);
                    anyhow::bail!("Own proof interrupted");
                }
                for entry in fs::read_dir(&root)? {
                    let path = entry?.path();
                    if !known.contains(&path) && path.join("native-host.cmake").is_file() {
                        stopped.store(true, Ordering::Relaxed);
                        return Ok(path);
                    }
                }
                std::thread::sleep(Duration::from_millis(10));
            }
            stopped.store(true, Ordering::Relaxed);
            anyhow::bail!("Own cancellation did not observe actual native preparation")
        });
        let mut command = build_command(ctx, cli, archive, dependencies, &receipt.source, audio);
        let outcome =
            runtime_bridge::run_logged(&mut command, &log, Some(Duration::from_secs(60)), &stopped);
        let stage = observer
            .join()
            .map_err(|_| anyhow::anyhow!("Own native-preparation observer panicked"))??;
        let error = outcome
            .err()
            .ok_or_else(|| anyhow::anyhow!("Interrupted build was accepted"))?;
        ensure!(
            format!("{error:#}").contains("interrupted or time limit"),
            "Unexpected interrupted build outcome: {error:#}"
        );
        Ok(stage)
    })
}

// The same selected runtime and own generated game; no second SIO2/storage layer.
fn memory_cards(
    ctx: &ContextPaths,
    built: &gs_runner::Build,
    directory: &Path,
    cancel: &AtomicBool,
) -> Result<serde_json::Value> {
    let stage = built
        .log
        .parent()
        .ok_or_else(|| anyhow::anyhow!("Missing native stage"))?;
    let native = stage.join("b");
    let mut compile = Command::new("cmake.exe");
    compile.args(["--build"]).arg(&native).args([
        "--target",
        "ps2_reloaded_card_checks",
        "--parallel",
        "2",
    ]);
    ensure!(
        runtime_bridge::run_logged(
            &mut compile,
            &directory.join("card-compile.log"),
            Some(Duration::from_secs(180)),
            cancel
        )?
        .success(),
        "Own SIO2 check compilation failed"
    );
    let executable = native.join("ps2_reloaded_card_checks.exe");
    let cases = [
        "new",
        "persist",
        "reopen",
        "retry",
        "replace-failure",
        "hardlink",
        "shutdown",
        "shutdown-failure",
        "truncated",
    ];
    let mut logs = std::collections::BTreeMap::new();
    for mode in cases {
        let card_directory =
            directory
                .join("cards")
                .join(if mode == "reopen" { "persist" } else { mode });
        let log = directory.join(format!("card-{mode}.log"));
        let mut command = Command::new(&executable);
        command
            .current_dir(directory)
            .arg(mode)
            .arg(&card_directory)
            .env("PS2_GS", "off")
            .env("PS2_SCALE", "1")
            .env("PS2_GS_ADAPTER", "warp")
            .env("SDL_AUDIODRIVER", "dummy")
            .env("PS2_GS_RESOURCES", built.directory.join("resources"));
        ensure!(
            runtime_bridge::run_logged(&mut command, &log, Some(Duration::from_secs(30)), cancel)?
                .success(),
            "Own SIO2 scenario failed: {mode}"
        );
        ensure!(
            fs::read_to_string(&log)?.contains(&format!("[memory-card] {mode} passed:")),
            "Missing real SIO2 result: {mode}"
        );
        logs.insert(mode, log);
    }
    Ok(
        serde_json::json!({"cases":logs,"executable_SHA256":runtime_bridge::sha256(&executable)?,
        "fixture_SHA256":runtime_bridge::sha256(&ctx.project.join("tests/memory_card.cpp"))?,
        "scope":"Own SIO2/filesystem, not game save/load or power loss", "POSIX_partial_write_case_qualified":false}),
    )
}
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    ensure!(
        (7..=8).contains(&args.len()),
        "usage: windows_iso_proof PROJECT GS_ARCHIVE DEPENDENCY_ARCHIVES OWN_ISO NO_VU_ISO STATE_DIRECTORY CLI [SPU2]"
    );
    ensure!(
        cfg!(all(windows, target_arch = "x86_64")),
        "Windows own ISO proof requires native Windows x86_64"
    );
    let cancel = Arc::new(AtomicBool::new(false));
    let stop = cancel.clone();
    ctrlc::set_handler(move || stop.store(true, Ordering::Relaxed))?;
    let ctx = ContextPaths::new(Path::new(&args[0]), Some(Path::new(&args[5])))?;
    let audio = spu2::Backend::parse(
        args.get(7)
            .map_or("web-recomp", |s| s.to_str().unwrap_or("invalid")),
    )?;
    let cli = Path::new(&args[6]);
    let directory = PathBuf::from(&args[5]);
    fs::create_dir_all(&directory)?;
    let archive = Path::new(&args[1]);
    let dependencies = Path::new(&args[2]);
    let before_stages = native_stages(&ctx)?;
    let mut missing = cli_command(&ctx, cli);
    missing
        .arg("build-gs")
        .arg("auto")
        .arg(archive)
        .arg("--iso")
        .arg(&args[3]);
    let text = call_cli(
        missing,
        &directory.join("missing-dependencies.log"),
        false,
        30,
        &cancel,
    )?;
    ensure!(
        text.contains("require --dependency-archives"),
        "Missing Windows dependency option was not refused"
    );
    let after_stages = native_stages(&ctx)?;
    ensure!(
        before_stages == after_stages,
        "Missing dependency option reached native staging"
    );
    let (built, receipt) = public_build(
        &ctx,
        cli,
        archive,
        dependencies,
        Path::new(&args[3]),
        audio,
        &directory,
        "own",
        &cancel,
    )?;
    let frozen = cache_files(&ctx, &built, &receipt)?;
    public_option_controls(
        &ctx,
        cli,
        &receipt,
        archive,
        dependencies,
        &directory,
        &cancel,
    )?;
    public_verify(
        &ctx,
        cli,
        &receipt,
        &directory.join("cli-verify-before.log"),
        &cancel,
    )?;
    let ram = directory.join("own.ram");
    public_run(
        &ctx,
        cli,
        &built,
        &receipt,
        &directory,
        "run-1x",
        8,
        Some(1),
        Some(&ram),
        false,
        false,
        &cancel,
    )?;
    public_run(
        &ctx,
        cli,
        &built,
        &receipt,
        &directory,
        "run-2x",
        5,
        Some(2),
        None,
        false,
        false,
        &cancel,
    )?;
    let mut states = std::collections::BTreeMap::new();
    for (label, end, at, load) in [
        ("continuous", 8, 7, None),
        ("split", 6, 5, None),
        ("resumed", 8, 7, Some("split")),
        ("terminal", 6, 6, None),
        ("terminal-resumed", 8, 7, Some("terminal")),
    ] {
        let path = directory.join(format!("{label}.state"));
        let source = load.map(|name| directory.join(format!("{name}.state")));
        execute(
            &ctx,
            &built,
            &receipt,
            &directory,
            label,
            end,
            1,
            Some((at, &path)),
            source.as_deref(),
            None,
            false,
            false,
            &cancel,
        )?;
        states.insert(label, path);
    }
    let digest = runtime_bridge::sha256(&states["continuous"])?;
    ensure!(
        runtime_bridge::sha256(&states["resumed"])? == digest
            && runtime_bridge::sha256(&states["terminal-resumed"])? == digest,
        "Whole Windows resumed machine state differs from continuous execution"
    );
    for warm in [false, true] {
        public_run(
            &ctx,
            cli,
            &built,
            &receipt,
            &directory,
            if warm { "window-warm" } else { "window" },
            8,
            Some(1),
            None,
            true,
            warm,
            &cancel,
        )?;
    }
    let card_checks = memory_cards(&ctx, &built, &directory, &cancel)?;
    let integrity_controls = corruption_checks(&ctx, cli, &built, &receipt, &directory, &cancel)?;
    let interrupted_stage = interrupted_build(
        &ctx,
        cli,
        archive,
        dependencies,
        &receipt,
        audio,
        &directory,
        &cancel,
    )?;
    ensure!(
        cache_files(&ctx, &built, &receipt)? == frozen,
        "Cancelled build or controls changed the selected artifact/cache"
    );
    public_run(
        &ctx,
        cli,
        &built,
        &receipt,
        &directory,
        "cached-default",
        1,
        None,
        None,
        false,
        false,
        &cancel,
    )?;
    let deadline = public_deadline(&ctx, cli, &receipt, &directory, &cancel)?;
    public_verify(
        &ctx,
        cli,
        &receipt,
        &directory.join("cli-verify-after.log"),
        &cancel,
    )?;
    ensure!(
        cache_files(&ctx, &built, &receipt)? == frozen,
        "Cached public launch or verify regenerated artifacts"
    );
    let (control, control_receipt) = public_build(
        &ctx,
        cli,
        archive,
        dependencies,
        Path::new(&args[4]),
        audio,
        &directory,
        "no-VU",
        &cancel,
    )?;
    let control_ram = directory.join("no-VU.ram");
    public_run(
        &ctx,
        cli,
        &control,
        &control_receipt,
        &directory,
        "no-VU",
        8,
        Some(1),
        Some(&control_ram),
        false,
        false,
        &cancel,
    )?;
    let result = serde_json::json!({"format":2,"passed":true,"built":built,"receipt":receipt,"control":control,"control_receipt":control_receipt,
        "states":states,"whole_state_SHA256":digest,"memory_card_checks":card_checks,"RAM":ram,"control_RAM":control_ram,"native_Win32_modes":["normal","warm"],
        "snapshot_format":audio.snapshot_format(runtime_bridge::gs_backend::Backend::Direct3d12)?,
        "public_direct_ISO_flow_qualified":true,"public_CLI":cli,"frozen_cache":frozen,
        "integrity_controls":integrity_controls,"interrupted_native_preparation_observed":true,
        "interrupted_stage":interrupted_stage,"missing_dependency_stages_before":before_stages,
        "missing_dependency_stages_after":after_stages,
        "cached_default_scale":1,"native_deadline":deadline,"snapshot_interface":"Original arguments of registered runner; resources from registered artifact",
        "full_public_Windows_CLI_qualified":false,"physical_AV_GPU_input_FPS_or_game_acceptance":false,"goal_complete":false});
    fs::write(
        directory.join("native-result.json"),
        serde_json::to_vec_pretty(&result)?,
    )?;
    println!("{}", serde_json::to_string_pretty(&result)?);
    Ok(())
}
