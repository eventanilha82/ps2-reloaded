//! Existing SDL2 host dependency, built with the shared native Windows toolchain.
use crate::{ContextPaths, gs_source, gs_windows, native_arch, sha256};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance, paths};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    io::{Read, Seek, SeekFrom},
    path::{Path, PathBuf},
    sync::atomic::{AtomicBool, Ordering},
    time::Duration,
};

pub fn recipe() -> Result<gs_windows::Recipe> {
    #[derive(Deserialize)]
    struct Pins {
        repository: Vec<Repository>,
        sdl_windows: gs_windows::Recipe,
    }
    #[derive(Deserialize)]
    struct Repository {
        name: String,
        commit: String,
    }
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let result = pins.sdl_windows;
    ensure!(
        pins.repository
            .iter()
            .any(|p| p.name == "SDL2" && p.commit == result.source_commit)
            && result.dependency.len() == 1
            && result.dependency[0].name == "SDL2"
            && result.dependency[0].version == "2.32.10"
            && result.dependency[0].root == format!("SDL-{}", result.source_commit),
        "Windows SDL and shared host source revisions differ"
    );
    gs_windows::validate_dependencies(&result.dependency)?;
    Ok(result)
}

#[derive(Debug, Serialize)]
pub struct Build {
    pub directory: PathBuf,
    pub source: PathBuf,
    pub prefix: PathBuf,
    pub library: PathBuf,
    pub probe: PathBuf,
    pub log: PathBuf,
    pub origin: PathBuf,
    pub identity: String,
    pub prefix_tree_sha256: String,
    pub configured_md_units: usize,
    pub reused: bool,
    pub api: serde_json::Value,
}
#[derive(Deserialize, Serialize)]
struct Origin {
    format: u32,
    inputs: serde_json::Value,
    prefix: gs_source::Tree,
    probe_sha256: String,
    imports_sha256: String,
    configured_md_units: usize,
}
fn static_import(prefix: &Path, file: &Path) -> Result<PathBuf> {
    let text = fs::read_to_string(file)?;
    let lines: Vec<_> = text.lines().filter(|s| !s.is_empty()).collect();
    ensure!(
        lines.len() == 1,
        "SDL must import exactly one static library"
    );
    let library = Path::new(lines[0]).canonicalize()?;
    ensure!(
        library.starts_with(prefix.canonicalize()?)
            && library.extension().and_then(|s| s.to_str()) == Some("lib"),
        "SDL static import is outside its private prefix"
    );
    Ok(library)
}

pub fn prepare(ctx: &ContextPaths, archives: &Path, cancel: &AtomicBool) -> Result<Build> {
    ensure!(
        cfg!(all(windows, target_arch = "x86_64")),
        "Windows SDL requires a native Windows x86_64 build host"
    );
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "Windows SDL build cancelled"
    );
    let recipe = recipe()?;
    let toolchain = gs_windows::toolchain(ctx)?;
    let project = ctx.project.join("native/sdl/windows");
    let probe_files = ["CMakeLists.txt", "probe.cpp"]
        .into_iter()
        .map(|name| Ok((name.to_owned(), sha256(&project.join(name))?)))
        .collect::<Result<BTreeMap<_, _>>>()?;
    let adapter = [
        include_bytes!("sdl_windows.rs").as_slice(),
        include_bytes!("gs_windows.rs"),
    ]
    .concat();
    let inputs = serde_json::json!({"recipe":recipe,"toolchain":toolchain,
        "project":paths::simplify_extended_length(&ctx.project),"probe_files":probe_files,
        "adapter_sha256":identify::hex(&identify::sha256(&adapter))});
    let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&inputs)?));
    let base = gs_source::cache_base(ctx)?.join("windows-sdl");
    gs_source::private_directory(&base)?;
    let sources = gs_windows::prepare_sources(ctx, &base, archives, &recipe, cancel)?;
    let source = sources["SDL2"].clone();
    let pin = &recipe.dependency[0];
    let directory = gs_windows::compact_cache_slot(&base, &identity);
    gs_source::private_directory(&directory)?;
    gs_source::private_tree(&directory)?;
    let lock = directory.join("build.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Another Windows SDL build is active");
    gs_windows::claim_cache_slot(&directory, &identity)?;
    let prefix = directory.join("prefix");
    gs_source::private_directory(&prefix)?;
    let build = directory.join("build");
    gs_source::private_directory(&build)?;
    let probe_dir = directory.join("probe");
    gs_source::private_directory(&probe_dir)?;
    let probe = probe_dir.join("ps2_sdl_windows.exe");
    let imports = probe_dir.join("imports.txt");
    let log = directory.join("build.log");
    gs_source::private_mutable_file(&log)?;
    let origin = directory.join("origin.json");
    gs_source::private_mutable_file(&origin)?;
    let reused = origin.is_file();
    let configured_md_units = if reused {
        let previous: Origin = serde_json::from_slice(&fs::read(&origin)?)?;
        ensure!(
            previous.format == 1
                && previous.inputs == inputs
                && gs_source::fingerprint(
                    &prefix,
                    previous.prefix.files,
                    previous.prefix.bytes,
                    cancel
                )? == previous.prefix
                && sha256(&probe)? == previous.probe_sha256
                && sha256(&imports)? == previous.imports_sha256
                && previous.configured_md_units > 0,
            "Cached Windows SDL artifacts changed; inspect them before reuse"
        );
        static_import(&prefix, &imports)?;
        previous.configured_md_units
    } else {
        let mut args = gs_windows::configure_args(&source, &build, &prefix, &toolchain)?;
        args.extend(pin.cmake_args.iter().map(|s| format!("-D{s}")));
        // SDL2's compiler checks can take several minutes on a cold configure.
        gs_windows::checked_run(ctx, &directory, &toolchain, &args, &log, 360, cancel)?;
        let mut units = gs_windows::crt_units(&build)?;
        gs_windows::checked_run(
            ctx,
            &directory,
            &toolchain,
            &[
                "--build".into(),
                gs_windows::cmake_path(&build)?,
                "--parallel".into(),
                "4".into(),
            ],
            &log,
            420,
            cancel,
        )?;
        gs_windows::checked_run(
            ctx,
            &directory,
            &toolchain,
            &["--install".into(), gs_windows::cmake_path(&build)?],
            &log,
            90,
            cancel,
        )?;
        for name in &pin.notices {
            let notice = prefix.join("share/ps2-reloaded/licenses/SDL2").join(name);
            fs::create_dir_all(notice.parent().unwrap())?;
            gs_source::private_mutable_file(&notice)?;
            fsx::write_atomic(&notice, fs::read(source.join(name))?)?;
        }
        let mut args = gs_windows::configure_args(&project, &probe_dir, &prefix, &toolchain)?;
        args.push(format!(
            "-DPS2_SDL_PRIVATE_PREFIX={}",
            gs_windows::cmake_path(&prefix)?
        ));
        gs_windows::checked_run(ctx, &directory, &toolchain, &args, &log, 90, cancel)?;
        units += gs_windows::crt_units(&probe_dir)?;
        gs_windows::checked_run(
            ctx,
            &directory,
            &toolchain,
            &[
                "--build".into(),
                gs_windows::cmake_path(&probe_dir)?,
                "--parallel".into(),
                "2".into(),
            ],
            &log,
            120,
            cancel,
        )?;
        units
    };
    ensure!(
        native_arch(&probe)? == "x86_64",
        "SDL probe is not native AMD64"
    );
    let library = static_import(&prefix, &imports)?;
    let offset = fs::metadata(&log)?.len();
    let mut command = gs_source::command(
        ctx,
        &directory,
        probe.to_str().context("Invalid SDL probe path")?,
    )?;
    ensure!(
        crate::run_logged(&mut command, &log, Some(Duration::from_secs(15)), cancel)?.success(),
        "Windows SDL API check failed; log: {}",
        log.display()
    );
    let mut output = fs::File::open(&log)?;
    output.seek(SeekFrom::Start(offset))?;
    let mut data = Vec::new();
    output.take(16 * 1024).read_to_end(&mut data)?;
    let api: serde_json::Value = serde_json::from_slice(&data).context("Missing SDL API report")?;
    ensure!(
        api["format"] == 1
            && api["passed"] == true
            && api["SDL_version"] == "2.32.10"
            && api["video_driver"] == "dummy"
            && api["audio_driver"] == "dummy"
            && api["audio_open_close_cycles"] == 2
            && api["audio_pause_resume_cycles"] == 2
            && api["virtual_buttons"] == 16
            && api["virtual_axes"] == 6
            && api["virtual_hat_positions"] == 9
            && api["window_and_event_checks"] == 5
            && api["physical_AV_or_controller"] == false
            && api["guest_CPU_or_game_started"] == false,
        "Incomplete Windows SDL API report"
    );
    gs_source::verify_pinned_tree(&source, pin.files, pin.bytes, &pin.tree_sha256, cancel)?;
    gs_windows::verify_toolchain(&toolchain)?;
    for (name, expected) in probe_files {
        ensure!(
            sha256(&project.join(name))? == expected,
            "SDL probe source changed during compilation"
        );
    }
    let tree = gs_source::fingerprint(&prefix, 4096, 64 * 1024 * 1024, cancel)?;
    let prefix_tree_sha256 = tree.sha256.clone();
    if !reused {
        fsx::write_atomic(
            &origin,
            serde_json::to_vec_pretty(&Origin {
                format: 1,
                inputs,
                prefix: tree,
                probe_sha256: sha256(&probe)?,
                imports_sha256: sha256(&imports)?,
                configured_md_units,
            })?,
        )?;
    }
    Ok(Build {
        directory,
        source,
        prefix,
        library,
        probe,
        log,
        origin,
        identity,
        prefix_tree_sha256,
        configured_md_units,
        reused,
        api,
    })
}
