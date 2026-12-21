use anyhow::{Context, Result, ensure};
use clap::{Parser, Subcommand};
use runtime_bridge::ContextPaths;
use serde_json::Value;
use std::fs;
use std::io::{ErrorKind, Read};
use std::path::{Path, PathBuf};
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
    /// Use the previous Web Recomp graphics profile even in a native-default package.
    #[arg(long, global = true)]
    legacy_gs: bool,
    #[command(subcommand)]
    command: Action,
}

#[derive(clap::Args)]
struct NativeUpdate {
    /// Update the direct-ISO native GS profile, preserving its previous artifact.
    #[arg(long, requires = "source_archive")]
    native_gs: bool,
    /// Pinned original GS source archive, as supplied to build-gs.
    #[arg(long, requires = "native_gs")]
    source_archive: Option<PathBuf>,
    /// Verified Windows GS/SDL source archives; required on native Windows.
    #[arg(long, requires = "native_gs")]
    dependency_archives: Option<PathBuf>,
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
    CompileVu {
        game: String,
        recordings: PathBuf,
        #[command(flatten)]
        native: NativeUpdate,
    },
    /// Update the runtime; native GS rebuilds from recorded discovery inputs.
    RefreshRuntime {
        game: String,
        #[command(flatten)]
        native: NativeUpdate,
    },
    /// Show the host, native tools and pinned runtime availability.
    Doctor,
    /// Download and verify the pinned open-source EE numeric component (bootstrap only).
    #[command(hide = true)]
    PrepareRuntimeSources,
}

fn use_native_gs(ctx: &ContextPaths, native: bool, legacy: bool) -> Result<bool> {
    ensure!(
        !native || !legacy,
        "Cannot select both native and legacy GS"
    );
    if native || legacy {
        return Ok(native);
    }
    let path = ctx.project.join("package.json");
    let info = match fs::symlink_metadata(&path) {
        Ok(info) => info,
        Err(error) if error.kind() == ErrorKind::NotFound => return Ok(false),
        Err(error) => return Err(error).context("Cannot inspect package.json"),
    };
    const MAX_METADATA: u64 = 16 * 1024 * 1024;
    ensure!(info.is_file(), "package.json must be a regular file");
    let mut data = Vec::new();
    fs::File::open(path)?
        .take(MAX_METADATA + 1)
        .read_to_end(&mut data)?;
    ensure!(
        data.len() as u64 <= MAX_METADATA,
        "package.json is too large"
    );
    let package: Value = serde_json::from_slice(&data).context("Invalid package.json")?;
    let package = package.as_object().context("Invalid package.json")?;
    let Some(gs) = package.get("native_gs") else {
        return Ok(false);
    };
    let gs = gs.as_object().context("Invalid package.json native_gs")?;
    match gs.get("default_backend_changed") {
        None => Ok(false),
        Some(default) => default
            .as_bool()
            .context("Invalid package.json native_gs.default_backend_changed"),
    }
}

fn packaged_gs_inputs(ctx: &ContextPaths) -> (PathBuf, Option<PathBuf>) {
    let sources = ctx.project.join("share/gs-source");
    (
        sources.join("pcsx2-source.tar.gz"),
        cfg!(windows).then(|| sources.join("dependencies")),
    )
}

fn update(
    ctx: &ContextPaths,
    game: &str,
    native: NativeUpdate,
    legacy: bool,
    recordings: Option<&Path>,
    cancel: &AtomicBool,
) -> Result<()> {
    if use_native_gs(ctx, native.native_gs, legacy)? {
        let (archive, dependencies) = if native.native_gs {
            (
                native
                    .source_archive
                    .context("Native update requires --source-archive")?,
                native.dependency_archives,
            )
        } else {
            packaged_gs_inputs(ctx)
        };
        let receipt = runtime_bridge::gs_runner::update_iso_and_register(
            ctx,
            &archive,
            game,
            dependencies.as_deref(),
            recordings,
            cancel,
        )?;
        println!("{}", serde_json::to_string_pretty(&receipt)?);
    } else {
        let receipt = match recordings {
            Some(recordings) => runtime_bridge::compile_vu(ctx, game, recordings, cancel)?,
            None => runtime_bridge::refresh_runtime(ctx, game, cancel)?,
        };
        println!("{}", serde_json::to_string_pretty(&receipt)?);
    }
    Ok(())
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
            if use_native_gs(&ctx, false, cli.legacy_gs)? {
                let (archive, dependencies) = packaged_gs_inputs(&ctx);
                let receipt = runtime_bridge::gs_runner::build_iso_and_register(
                    &ctx,
                    &archive,
                    "auto",
                    &runtime_bridge::gs_runner::IsoBuildOptions {
                        iso: &iso,
                        dependency_archives: dependencies.as_deref(),
                        frames,
                        rounds,
                        spu2: runtime_bridge::spu2::Backend::default(),
                    },
                    &cancel,
                )?;
                println!("{}", serde_json::to_string_pretty(&receipt)?);
            } else {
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
            ensure!(!cli.legacy_gs, "build-gs selects native GS");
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
            let receipt = if use_native_gs(&ctx, native_gs, cli.legacy_gs)? {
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
        Action::CompileVu {
            game,
            recordings,
            native,
        } => update(
            &ctx,
            &game,
            native,
            cli.legacy_gs,
            Some(&recordings),
            &cancel,
        )?,
        Action::RefreshRuntime { game, native } => {
            update(&ctx, &game, native, cli.legacy_gs, None, &cancel)?;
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
                native_gs: use_native_gs(&ctx, native_gs, cli.legacy_gs)?,
            };
            let log = runtime_bridge::run_game(&ctx, &game, &options, &cancel)?;
            println!("Process exited. Log: {}", log.display());
        }
        Action::Doctor => {
            let pinned = runtime_bridge::check_runtime_revision(&ctx);
            println!("{} / {}", std::env::consts::OS, std::env::consts::ARCH);
            println!("REA SDK: {}", runtime_bridge::SDK_REV);
            println!(
                "CLI graphics profile: {}",
                if use_native_gs(&ctx, false, cli.legacy_gs)? {
                    "native GS"
                } else {
                    "Web Recomp"
                }
            );
            println!(
                "Native runtime: {}",
                if pinned.is_ok() {
                    "pinned"
                } else {
                    "missing, dirty or wrong revision"
                }
            );
            println!(
                "Native GS target: {}",
                runtime_bridge::gs_backend::Backend::native_for(std::env::consts::OS)?.name()
            );
            pinned?;
            let tools = match runtime_bridge::native_tools::inspect(&ctx, &cancel) {
                Ok(tools) => tools,
                Err(error) => {
                    println!("Native generators: invalid");
                    return Err(error);
                }
            };
            println!("Native generators: {}", tools.state.name());
            println!("Generator checks: {}", tools.checks);
            println!("Generator directory: {}", tools.directory.display());
            for name in ["eerecomp", "vurecomp"] {
                match tools.tools.get(name) {
                    Some(path) => println!("{name}: {}", path.display()),
                    None => println!("{name}: not prepared"),
                }
            }
            if cfg!(windows) {
                match runtime_bridge::gs_windows::inspect_build_environment(&ctx) {
                    Ok(()) => println!(
                        "Windows build environment: detected (installed paths/SDK headers)"
                    ),
                    Err(error) => println!("Windows build environment: not active ({error:#})"),
                }
                println!(
                    "SDL2: native prefix selected and checked during build-gs --iso; not inspected here"
                );
            } else {
                let sdl = ctx
                    .project
                    .join(".tools/native/lib/cmake/SDL2/SDL2Config.cmake");
                println!(
                    "SDL2 configuration: {}",
                    if sdl.is_file() {
                        "present"
                    } else {
                        "not prepared"
                    }
                );
            }
            let wgpu = ctx.project.join(".tools/wgpu-native/lib/libwgpu_native.a");
            println!(
                "wgpu-native (optional for native GS): {}",
                if wgpu.is_file() {
                    "present"
                } else {
                    "not prepared"
                }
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
