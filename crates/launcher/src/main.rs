use anyhow::{Result, ensure};
use clap::{Parser, Subcommand};
use runtime_bridge::ContextPaths;
use std::path::PathBuf;
use std::sync::Arc;
use std::sync::atomic::AtomicBool;

#[derive(Parser)]
#[command(
    bin_name = "ps2-reloaded",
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
    /// Build with native GS: import existing Mac AOT, or discover/recompile an ISO directly.
    BuildGs {
        game: String,
        source_archive: PathBuf,
        /// ISO for direct native discovery/build; does not need an ordinary build.
        #[arg(long)]
        iso: Option<PathBuf>,
        /// Verified source archives for the Windows x86_64 native build dependencies.
        #[arg(long, requires = "iso")]
        dependency_archives: Option<PathBuf>,
        /// Discovery frame limit per round in direct ISO mode.
        #[arg(long, requires = "iso")]
        frames: Option<u32>,
        /// Maximum discovery rounds in direct ISO mode.
        #[arg(long, requires = "iso")]
        rounds: Option<u32>,
        /// SPU2 mixer (experimental); keeps the current backend by default.
        #[arg(long, value_parser = ["web-recomp", "pcsx2"], default_value = "web-recomp")]
        spu2: String,
    },
    /// Verify the build then run the existing native executable.
    Run {
        game: String,
        /// Run the build-gs artifact; fail if it is missing or changed.
        #[arg(long)]
        native_gs: bool,
        #[arg(long)]
        headless: bool,
        #[arg(long)]
        frames: Option<u32>,
        #[arg(long)]
        timeout: Option<u64>,
        /// Internal GS scale (1..8); defaults to the game manifest.
        #[arg(long, value_parser = clap::value_parser!(u32).range(1..=8))]
        scale: Option<u32>,
    },
    /// Check source, ELF and executable hashes and native architecture; does not certify gameplay.
    Verify {
        game: String,
        /// Verify the build-gs artifact and its GPU resources/libraries.
        #[arg(long)]
        native_gs: bool,
    },
    /// Compile VU programs recorded during gameplay into an existing native build.
    CompileVu { game: String, recordings: PathBuf },
    /// Update the runtime; regenerate EE when its generator revision changes.
    RefreshRuntime { game: String },
    /// Show the host, native tools and pinned runtime availability.
    Doctor,
    /// Download and verify the pinned open-source EE numeric component (bootstrap only).
    #[command(hide = true)]
    PrepareRuntimeSources,
}

fn execute(cli: Cli) -> Result<()> {
    let ctx = ContextPaths::new(&cli.project, cli.state_dir.as_deref())?;
    let cancel = Arc::new(AtomicBool::new(false));
    let on_signal = cancel.clone();
    ctrlc::set_handler(move || on_signal.store(true, std::sync::atomic::Ordering::Relaxed))?;
    match cli.command {
        Action::PrepareRuntimeSources => {
            let prepared = runtime_bridge::ee_fpu::fetch(&ctx, &cancel)?;
            println!("{}", serde_json::to_string_pretty(&prepared)?);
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
            let manifest = game_manifest::Manifest::for_disc(
                &manifests,
                &inspection.disc.boot_id,
                &inspection.disc.elf_sha256,
            )?;
            let frames = frames.unwrap_or(manifest.runtime.exploration_frames);
            let receipt =
                runtime_bridge::build(&ctx, &manifest, &inspection, frames, rounds, &cancel)?;
            println!("{}", serde_json::to_string_pretty(&receipt)?);
        }
        Action::BuildGs {
            game,
            source_archive,
            spu2,
            iso,
            dependency_archives,
            frames,
            rounds,
        } => {
            let audio = runtime_bridge::spu2::Backend::parse(&spu2)?;
            let selected = if let Some(iso) = iso {
                runtime_bridge::gs_runner::build_iso_and_register(
                    &ctx,
                    &source_archive,
                    &game,
                    &runtime_bridge::gs_runner::IsoBuildOptions {
                        iso: &iso,
                        dependency_archives: dependency_archives.as_deref(),
                        frames,
                        rounds: rounds.unwrap_or(8),
                        spu2: audio,
                    },
                    &cancel,
                )?
            } else {
                runtime_bridge::gs_runner::build_and_register_with_spu2(
                    &ctx,
                    &source_archive,
                    &game,
                    audio,
                    &cancel,
                )?
            };
            println!("{}", serde_json::to_string_pretty(&selected)?);
        }
        Action::Verify { game, native_gs } => {
            let receipt = if native_gs {
                runtime_bridge::gs_runtime::verify_game(&ctx, &game)?.build
            } else {
                let receipt = ctx.read_receipt(&game)?;
                runtime_bridge::verify(&receipt)?;
                receipt
            };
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
            native_gs,
            headless,
            frames,
            timeout,
            scale,
        } => {
            let options = runtime_bridge::RunOptions {
                headless,
                frames,
                seconds: timeout,
                scale,
                native_gs,
            };
            let log = runtime_bridge::run_game(&ctx, &game, &options, &cancel)?;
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
