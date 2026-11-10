use anyhow::{Context, Result, ensure};
use clap::{Parser, Subcommand};
use runtime_bridge::ContextPaths;
use std::path::PathBuf;
use std::sync::Arc;
use std::sync::atomic::AtomicBool;

#[derive(Parser)]
#[command(
    version,
    about = "Build native PS2 code with existing runtimes. Game compatibility is experimental."
)]
struct Cli {
    #[arg(long, global = true, env = "PS2RECOMP_PROJECT", default_value = ".")]
    project: PathBuf,
    /// Private builds, logs and saves (default: <project>/.work/ps2recomp).
    #[arg(long, global = true)]
    state_dir: Option<PathBuf>,
    #[command(subcommand)]
    command: Action,
}

#[derive(Subcommand)]
enum Action {
    /// Read an ISO and print its boot ELF identity and SHA-256. Does not extract files.
    Inspect { iso: PathBuf },
    /// Recompile an identified title, discover indirect entry points and build its native runner.
    Build {
        iso: PathBuf,
        /// Exploration frame limit per round. Does not change game timing.
        #[arg(long)]
        frames: Option<u32>,
        #[arg(long, default_value_t = 8)]
        rounds: u32,
    },
    /// Verify the build then run the existing native executable.
    Run {
        game: String,
        #[arg(long)]
        headless: bool,
        #[arg(long)]
        frames: Option<u32>,
        #[arg(long)]
        timeout: Option<u64>,
    },
    /// Check source, ELF and executable hashes and native architecture; does not certify gameplay.
    Verify { game: String },
    /// Compile VU programs recorded during gameplay into an existing native build.
    CompileVu { game: String, recordings: PathBuf },
    /// Update the native runtime while reusing the already translated EE/VU code.
    RefreshRuntime { game: String },
    /// Show the host, native tools and pinned runtime availability.
    Doctor,
    /// Compile and run a bounded GoW I platform probe. Does not build the game.
    ProbeRuntime {
        /// Game to probe: gow1.
        game: String,
    },
}

fn execute(cli: Cli) -> Result<()> {
    let ctx = ContextPaths::new(&cli.project, cli.state_dir.as_deref())?;
    let cancel = Arc::new(AtomicBool::new(false));
    let on_signal = cancel.clone();
    ctrlc::set_handler(move || on_signal.store(true, std::sync::atomic::Ordering::Relaxed))?;
    match cli.command {
        Action::ProbeRuntime { game } => {
            ensure!(game == "gow1", "The platform probe supports only gow1");
            let report = runtime_bridge::gow1::probe(&ctx, &cancel)?;
            println!("{}", serde_json::to_string_pretty(&report)?);
            ensure!(
                report.context_available,
                "GoW I graphics context unavailable; see docs/gow1-m4.md and the probe report"
            );
        }
        Action::Inspect { iso } => {
            let manifests = game_manifest::load_all(&ctx.project)?;
            let inspection = runtime_bridge::inspect(&ctx, &iso, &manifests)?;
            println!("{}", serde_json::to_string_pretty(&inspection)?);
        }
        Action::Build {
            iso,
            frames,
            rounds,
        } => {
            let manifests = game_manifest::load_all(&ctx.project)?;
            let inspection = runtime_bridge::inspect(&ctx, &iso, &manifests)?;
            let manifest = manifests.iter().find(|m| Some(&m.game.id) == inspection.game_id.as_ref())
                .with_context(|| format!("Unknown boot id {}. ISO SHA-256: {}. Add a reviewed title manifest before building; no patches applied", inspection.disc.boot_id, inspection.sha256))?;
            let frames = frames.unwrap_or(manifest.runtime.exploration_frames);
            let receipt =
                runtime_bridge::build(&ctx, manifest, &inspection, frames, rounds, &cancel)?;
            println!("{}", serde_json::to_string_pretty(&receipt)?);
        }
        Action::Verify { game } => {
            let receipt = ctx.read_receipt(&game)?;
            runtime_bridge::verify(&receipt)?;
            println!(
                "{game}: hashes and native architecture verified; revision status: {}. Gameplay is not certified.",
                receipt.revision_status
            );
        }
        Action::CompileVu { game, recordings } => {
            let receipt = runtime_bridge::compile_vu(&ctx, &game, &recordings, &cancel)?;
            println!("{}", serde_json::to_string_pretty(&receipt)?);
        }
        Action::RefreshRuntime { game } => {
            let receipt = runtime_bridge::refresh_runtime(&ctx, &game, &cancel)?;
            println!("{}", serde_json::to_string_pretty(&receipt)?);
        }
        Action::Run {
            game,
            headless,
            frames,
            timeout,
        } => {
            let log = runtime_bridge::run_game(&ctx, &game, headless, frames, timeout, &cancel)?;
            println!("Process exited. Log: {}", log.display());
        }
        Action::Doctor => {
            let pinned = runtime_bridge::check_runtime_revision(&ctx);
            let tools = ctx.project.join(".work/native-tools");
            println!("{} / {}", std::env::consts::OS, std::env::consts::ARCH);
            println!("REA SDK: {}", runtime_bridge::SDK_REV);
            println!(
                "Native runtime: {}",
                if pinned.is_ok() {
                    "pinned"
                } else {
                    "missing, dirty or wrong revision"
                }
            );
            println!("eerecomp: {}", tools.join("eerecomp").is_file());
            println!("vurecomp: {}", tools.join("vurecomp").is_file());
            println!(
                "SDL2: {}",
                ctx.project
                    .join(".tools/native/lib/cmake/SDL2/SDL2Config.cmake")
                    .is_file()
            );
            println!(
                "wgpu-native: {}",
                ctx.project
                    .join(".tools/wgpu-native/lib/libwgpu_native.a")
                    .is_file()
            );
            pinned?;
            ensure!(
                tools.join("eerecomp").is_file() && tools.join("vurecomp").is_file(),
                "Run scripts/bootstrap.sh to prepare the native tools"
            );
        }
    }
    Ok(())
}

fn main() -> std::process::ExitCode {
    match execute(Cli::parse()) {
        Ok(()) => std::process::ExitCode::SUCCESS,
        Err(error) => {
            eprintln!("Error: {error:#}");
            std::process::ExitCode::FAILURE
        }
    }
}
