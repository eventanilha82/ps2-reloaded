//! Developer-only own-ISO proof through the complete original Windows host.
//! Uses the production builder core and process Job; publishes no game receipt.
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
    time::Duration,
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
    runtime_bridge::verify(receipt)?;
    let log = directory.join(format!("{label}.log"));
    let origin: serde_json::Value = serde_json::from_slice(&fs::read(&built.origin)?)?;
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
            origin["resource_directory"]
                .as_str()
                .ok_or_else(|| anyhow::anyhow!("Missing GS resources"))?,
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
    runtime_bridge::verify(receipt)?;
    Ok(log)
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
    let native = stage
        .join("build")
        .join(format!("native-{}", built.game_id));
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
            .env("SDL_AUDIODRIVER", "dummy");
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
        (6..=7).contains(&args.len()),
        "usage: windows_iso_proof PROJECT GS_ARCHIVE DEPENDENCY_ARCHIVES OWN_ISO NO_VU_ISO STATE_DIRECTORY [SPU2]"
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
        args.get(6)
            .map_or("web-recomp", |s| s.to_str().unwrap_or("invalid")),
    )?;
    let options = gs_runner::IsoBuildOptions {
        iso: Path::new(&args[3]),
        frames: Some(2),
        rounds: 3,
        spu2: audio,
    };
    let (built, receipt) = gs_runner::build_windows_iso_unregistered(
        &ctx,
        Path::new(&args[1]),
        Path::new(&args[2]),
        "auto",
        &options,
        &cancel,
    )?;
    let directory = PathBuf::from(&args[5]);
    fs::create_dir_all(&directory)?;
    let ram = directory.join("own.ram");
    execute(
        &ctx,
        &built,
        &receipt,
        &directory,
        "run-1x",
        8,
        1,
        None,
        None,
        Some(&ram),
        false,
        false,
        &cancel,
    )?;
    execute(
        &ctx, &built, &receipt, &directory, "run-2x", 8, 2, None, None, None, false, false, &cancel,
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
        execute(
            &ctx,
            &built,
            &receipt,
            &directory,
            if warm { "window-warm" } else { "window" },
            8,
            1,
            None,
            None,
            None,
            true,
            warm,
            &cancel,
        )?;
    }
    runtime_bridge::verify(&receipt)?;
    let card_checks = memory_cards(&ctx, &built, &directory, &cancel)?;
    runtime_bridge::verify(&receipt)?;
    let control_options = gs_runner::IsoBuildOptions {
        iso: Path::new(&args[4]),
        ..options
    };
    let (control, control_receipt) = gs_runner::build_windows_iso_unregistered(
        &ctx,
        Path::new(&args[1]),
        Path::new(&args[2]),
        "auto",
        &control_options,
        &cancel,
    )?;
    let control_ram = directory.join("no-VU.ram");
    execute(
        &ctx,
        &control,
        &control_receipt,
        &directory,
        "no-VU",
        8,
        1,
        None,
        None,
        Some(&control_ram),
        false,
        false,
        &cancel,
    )?;
    let result = serde_json::json!({"format":1,"passed":true,"built":built,"receipt":receipt,"control":control,"control_receipt":control_receipt,
        "states":states,"whole_state_SHA256":digest,"memory_card_checks":card_checks,"RAM":ram,"control_RAM":control_ram,"native_Win32_modes":["normal","warm"],
        "snapshot_format":audio.snapshot_format(runtime_bridge::gs_backend::Backend::Direct3d12)?,
        "full_public_Windows_CLI_qualified":false,"physical_AV_GPU_input_FPS_or_game_acceptance":false,"goal_complete":false});
    fs::write(
        directory.join("native-result.json"),
        serde_json::to_vec_pretty(&result)?,
    )?;
    println!("{}", serde_json::to_string_pretty(&result)?);
    Ok(())
}
