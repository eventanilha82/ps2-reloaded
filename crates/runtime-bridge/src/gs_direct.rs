//! ISO -> original EE/VU discovery -> native GS host; no ordinary build receipt.
use crate::{
    AotBinding, ContextPaths, Disc, Inspection, RUNTIME_REV, Receipt, SDK_REV, StageGraphics,
    ee_fpu, gs_backend::Backend, gs_component, gs_incremental, gs_runner, gs_runtime, gs_source,
    native_inputs::collect, native_tools, prepare_stage_for, run_logged, sha256, source_patch,
    spu2,
};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance, paths};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    path::Path,
    sync::atomic::{AtomicBool, Ordering},
    time::{Duration, SystemTime, UNIX_EPOCH},
};

pub struct IsoBuildOptions<'a> {
    pub iso: &'a Path,
    pub dependency_archives: Option<&'a Path>,
    pub frames: Option<u32>,
    pub rounds: u32,
    pub spu2: spu2::Backend,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) enum DirectKind {
    #[serde(rename = "direct-iso")]
    Iso,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub(crate) struct Provenance {
    pub kind: DirectKind,
    pub iso_size: u64,
    pub disc: Disc,
    pub frames_per_round: u32,
    pub max_rounds: u32,
    pub observed_frames: u64,
    pub observed_cycles: u64,
    pub observed_halt: String,
    pub generator_revision: String,
    pub tools: BTreeMap<String, String>,
    pub generated_files: BTreeMap<String, String>,
    pub discovery_files: BTreeMap<String, String>,
    pub aot_binding: AotBinding,
}

fn cmake_string(value: &str) -> String {
    let mut equals = String::new();
    while value.contains(&format!("]{equals}]")) {
        equals.push('=');
    }
    format!("[{equals}[{value}]{equals}]")
}

fn write_preset(path: &Path, values: &BTreeMap<String, String>) -> Result<()> {
    let mut text = String::new();
    for (name, value) in values {
        ensure!(
            name.bytes().all(|c| c.is_ascii_alphanumeric() || c == b'_') && !value.contains('\0'),
            "Invalid native CMake definition"
        );
        text.push_str(&format!(
            "set({name} {} CACHE STRING \"\" FORCE)\n",
            cmake_string(value)
        ));
    }
    fsx::write_atomic(path, text)?;
    Ok(())
}

fn tool_hashes(ctx: &ContextPaths) -> Result<BTreeMap<String, String>> {
    ["eerecomp", "vurecomp"]
        .into_iter()
        .map(|name| Ok((name.into(), sha256(&native_tools::executable(ctx, name))?)))
        .collect()
}

fn discovery(text: &str, backend: Backend, audio: spu2::Backend) -> Result<(u64, u64, String)> {
    let terminal = text
        .lines()
        .filter_map(|line| line.strip_prefix("[ee] stopped after "))
        .next_back()
        .context("Native discovery did not reach the guest; inspect explore.log")?;
    let (frames, tail) = terminal
        .split_once(" frames, ")
        .context("Invalid discovery frame report")?;
    let (cycles, halt) = tail
        .split_once(" cycles: ")
        .context("Invalid discovery cycle report")?;
    // Missing translations may be an expected discovery stop. Host failures
    // are not: port.sh intentionally ignores that process's exit to retain misses.
    for required in [
        format!(
            "[gpu] internal scale: requested=1 effective=1 backend=GS/{}",
            backend.name()
        ),
        format!("[spu2] backend={}", audio.name()),
        format!("EXPLICIT_STOP: AOT GS/{} returned result=0", backend.name()),
        "[host-lifecycle] GS and surface destroyed on owner".into(),
    ] {
        ensure!(
            text.lines().any(|line| line == required),
            "Native discovery missing {required}"
        );
    }
    ensure!(
        ![
            "HOST_ERROR:",
            "UNSUPPORTED_HOST_CALL:",
            "exception at frame=",
            "host_errors=1",
            "[gpu] error "
        ]
        .iter()
        .any(|error| text.contains(error)),
        "Native discovery failed in the host; inspect explore.log"
    );
    Ok((frames.parse()?, cycles.parse()?, halt.into()))
}

struct Input {
    inspected: Inspection,
    id: String,
    frames: u32,
    rounds: u32,
    audio: spu2::Backend,
}

fn require_platform(dependencies: Option<&Path>) -> Result<()> {
    Backend::native_for(std::env::consts::OS)?
        .require_direct_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    if cfg!(windows) {
        ensure!(
            dependencies.is_some(),
            "Windows direct ISO builds require --dependency-archives"
        );
    } else {
        ensure!(
            dependencies.is_none(),
            "--dependency-archives applies only to native Windows x86_64 direct ISO builds"
        );
    }
    Ok(())
}
fn inspect_iso(ctx: &ContextPaths, id: &str, options: &IsoBuildOptions<'_>) -> Result<Input> {
    let manifests = game_manifest::load_all(&ctx.project)?;
    let inspected = crate::inspect(ctx, options.iso, &manifests)?;
    let manifest = game_manifest::Manifest::for_disc(
        &manifests,
        &inspected.disc.boot_id,
        &inspected.disc.elf_sha256,
    )?;
    manifest.require_buildable()?;
    let id = if id == "auto" {
        manifest.game.id.as_str()
    } else {
        id
    };
    ensure!(
        inspected.game_id.as_deref() == Some(id),
        "This ISO does not match the selected game {id}"
    );
    let frames = options
        .frames
        .unwrap_or(manifest.runtime.exploration_frames);
    ensure!(
        frames > 0 && options.rounds > 0 && options.rounds <= 32,
        "Exploration needs positive frames and 1–32 rounds"
    );
    paths::check_separate(&inspected.source, &ctx.state).map_err(anyhow::Error::msg)?;
    Ok(Input {
        inspected,
        id: id.into(),
        frames,
        rounds: options.rounds,
        audio: options.spu2,
    })
}
pub(crate) fn build_and_register(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    options: &IsoBuildOptions<'_>,
    cancel: &AtomicBool,
) -> Result<gs_runtime::NativeBuild> {
    require_platform(options.dependency_archives)?;
    let input = inspect_iso(ctx, id, options)?;
    let _guard = ctx.lock(&input.id)?;
    build_locked(
        ctx,
        archive,
        input,
        options.dependency_archives,
        None,
        cancel,
    )
}
pub(crate) fn update_and_register(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    dependency_archives: Option<&Path>,
    recordings: Option<&Path>,
    cancel: &AtomicBool,
) -> Result<gs_runtime::NativeBuild> {
    require_platform(dependency_archives)?;
    let _guard = ctx.lock(id)?;
    let seed = gs_incremental::Seed::read(ctx, id, recordings)?;
    let input = inspect_iso(
        ctx,
        id,
        &IsoBuildOptions {
            iso: &seed.build.build.source,
            dependency_archives,
            frames: Some(seed.initial.frames_per_round),
            rounds: seed.initial.max_rounds,
            spu2: seed.build.spu2.unwrap_or_default(),
        },
    )?;
    build_locked(ctx, archive, input, dependency_archives, Some(seed), cancel)
}
fn build_locked(
    ctx: &ContextPaths,
    archive: &Path,
    input: Input,
    windows_archives: Option<&Path>,
    previous: Option<gs_incremental::Seed>,
    cancel: &AtomicBool,
) -> Result<gs_runtime::NativeBuild> {
    let Input {
        inspected,
        id,
        frames,
        rounds,
        audio,
    } = input;
    let id = id.as_str();
    let backend = Backend::native_for(std::env::consts::OS)?;
    let snapshot_format = audio.snapshot_format(backend)?;
    crate::check_runtime_revision(ctx)?;
    let windows = windows_archives
        .map(|archives| crate::windows_host::Prepared::prepare(ctx, archives, cancel))
        .transpose()?;
    let own_inputs =
        gs_runner::inputs_with_sdl(ctx, windows.as_ref().map(|w| w.sdl.prefix.as_path()))?;
    let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
    let stage = if windows.is_some() {
        let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&(
            &ctx.state,
            id,
            &inspected.sha256,
            stamp,
        ))?));
        crate::windows_host::stage_directory(ctx, &identity)?
    } else {
        ctx.state
            .join("builds")
            .join(format!("native-{id}-{}-{stamp}", &inspected.sha256[..16]))
    };
    fs::create_dir_all(&stage)?;
    let log = stage.join("build.log");
    native_tools::prepare(ctx, &log, cancel)?;
    let tools = tool_hashes(ctx)?;
    let component = if let Some(windows) = &windows {
        gs_component::component(ctx, archive, backend, Some(&windows.graphics), cancel)?
    } else {
        gs_component::build_for_backend(ctx, archive, backend, cancel)?
    };
    let lock = component.directory.join("build.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Another GS component build is active");
    let component_bytes = fs::read(component.directory.join("origin.json"))?;
    let component_origin: gs_runner::ComponentOrigin = serde_json::from_slice(&component_bytes)?;
    ensure!(
        component_origin.backend == backend,
        "GS component differs from the selected backend"
    );
    gs_runner::verify_component(ctx, &component, &component_origin, cancel)?;
    let revision = identify::hex(&identify::sha256(&serde_json::to_vec(&(
        "direct-iso",
        &ctx.project,
        id,
        &inspected.sha256,
        &own_inputs,
        &tools,
        &component_bytes,
        backend,
        audio,
        std::env::consts::OS,
        std::env::consts::ARCH,
        RUNTIME_REV,
        SDK_REV,
    ))?));
    prepare_stage_for(ctx, &stage, StageGraphics::Native)?;
    source_patch::stage_gs_hardware(&stage)?;
    if let Some(seed) = &previous {
        seed.copy_to(&stage, id)?;
    }
    let mut definitions = gs_runner::host_definitions(
        ctx,
        &stage,
        &component,
        &component_origin,
        backend,
        audio,
        &revision,
    );
    if let Some(windows) = &windows {
        windows.definitions(ctx, &mut definitions)?;
    }
    write_preset(&stage.join("native-host.cmake"), &definitions)?;
    let staged_files = gs_runner::stage_inventory(&stage)?;
    let mut command = if let Some(windows) = &windows {
        windows.command(ctx, &stage)?
    } else {
        gs_source::command(ctx, &stage, "bash")?
    };
    if windows.is_some() {
        command.args(["--noprofile", "--norc"]);
        if std::env::var_os("PS2_RELOADED_NATIVE_TRACE").as_deref()
            == Some(std::ffi::OsStr::new("1"))
        {
            command.arg("-x");
        }
    }
    let script: std::ffi::OsString = if windows.is_some() {
        crate::gs_windows::cmake_path(&stage.join("scripts/port.sh"))?.into()
    } else {
        stage.join("scripts/port.sh").into_os_string()
    };
    command
        .arg(script)
        .arg(id)
        .arg(if windows.is_some() {
            paths::simplify_extended_length(&inspected.source)
        } else {
            inspected.source.clone()
        })
        .args([
            "--native-only",
            "--frames",
            &frames.to_string(),
            "--rounds",
            &rounds.to_string(),
        ])
        .current_dir(&stage)
        .env("PS2_RELOADED_BOOT_ELF", &inspected.disc.boot_id)
        .env("PS2_GS", "off")
        .env("PS2_SCALE", "1")
        .env(
            "PS2_RELOADED_NATIVE_DRIVER",
            if windows.is_some() {
                std::ffi::OsString::from(crate::gs_windows::cmake_path(
                    &ctx.project.join("native/gs_wgpu/runtime"),
                )?)
            } else {
                ctx.project.join("native/gs_wgpu/runtime").into_os_string()
            },
        );
    if previous.is_some() {
        command.arg("--no-explore");
    }
    for name in [
        "VK_ICD_FILENAMES",
        "VK_DRIVER_FILES",
        "XDG_RUNTIME_DIR",
        "PS2_GS_ADAPTER",
    ] {
        if let Some(value) = std::env::var_os(name) {
            command.env(name, value);
        }
    }
    eprintln!(
        "Recompiling {id} with native GS/{}. Log: {}",
        backend.name(),
        log.display()
    );
    #[cfg(windows)]
    let status = {
        let tools = windows
            .as_ref()
            .context("Missing Windows native build tools")?;
        let telemetry = crate::windows_host::optional_linker_telemetry(
            ctx,
            &stage,
            &tools.graphics.toolchain,
            cancel,
        );
        crate::run_logged_inner(&mut command, &log, None, cancel, telemetry.as_deref())?
    };
    #[cfg(not(windows))]
    let status = run_logged(&mut command, &log, None, cancel)?;
    ensure!(
        status.success(),
        "Native ISO build failed ({status}); see {}",
        log.display()
    );
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "Native ISO build interrupted; previous selection retained"
    );
    if let Some(windows) = &windows {
        windows.verify(ctx, cancel)?;
    }
    ee_fpu::verify_stage(ctx, &stage.join("runtime"))?;
    gs_runner::verify_files(&ctx.project, &own_inputs)?;
    ensure!(
        gs_runner::stage_inventory(&stage)? == staged_files,
        "Native stage changed during discovery"
    );
    ensure!(
        tool_hashes(ctx)? == tools,
        "Recompilation tools changed during discovery"
    );
    gs_runner::verify_component(ctx, &component, &component_origin, cancel)?;
    ensure!(
        fs::read(component.directory.join("origin.json"))? == component_bytes,
        "GS component origin changed"
    );
    crate::check_runtime_revision(ctx)?;
    ensure!(
        sha256(&inspected.source)? == inspected.sha256,
        "Source ISO changed during native build"
    );
    let game = stage.join("games").join(id);
    let elf = game.join("disc").join(&inspected.disc.boot_id);
    ensure!(
        sha256(&elf)? == inspected.disc.elf_sha256,
        "Extracted boot ELF differs from the inspected input"
    );
    let native = if cfg!(windows) {
        stage.join("b")
    } else {
        stage.join("build").join(format!("native-{id}"))
    };
    let output = native.join(gs_runtime::runner_name());
    ensure!(
        crate::native_arch(&output)? == std::env::consts::ARCH,
        "Native runner architecture differs"
    );
    let (observed_frames, observed_cycles, observed_halt) = discovery(
        &fs::read_to_string(game.join("explore.log"))?,
        backend,
        audio,
    )?;
    native_tools::mark_generated(&stage, id)?;
    let generated = stage.join("generated").join(id);
    let mut generated_files = BTreeMap::new();
    collect(&generated, &generated, &mut generated_files)?;
    let generated_units = generated_files
        .keys()
        .filter(|name| name.ends_with(".cpp"))
        .count();
    ensure!(
        generated_units > 0,
        "Native ISO build produced no AOT units"
    );
    let discovery_files = discovery_inventory(&game)?;
    let binding = AotBinding::capture(
        &native.join(if cfg!(windows) {
            "ps2game.lib"
        } else {
            "libps2game.a"
        }),
        &stage.join("runtime/include"),
    )?;
    let source = Provenance {
        kind: DirectKind::Iso,
        iso_size: inspected.size,
        disc: inspected.disc.clone(),
        frames_per_round: frames,
        max_rounds: rounds,
        observed_frames,
        observed_cycles,
        observed_halt: observed_halt.clone(),
        generator_revision: native_tools::revision(),
        tools,
        generated_files,
        discovery_files,
        aot_binding: binding.clone(),
    };
    let directory = stage.join("artifact");
    gs_source::private_directory(&directory)?;
    let mac_libraries = if backend == Backend::Metal {
        Some(crate::macos_libraries::prepare(
            ctx,
            &output,
            &log,
            cancel,
            component_origin.macos_link_libraries.as_ref(),
        )?)
    } else {
        None
    };
    if cfg!(target_os = "macos") {
        let mut sign = gs_source::command(ctx, &stage, "/usr/bin/codesign")?;
        sign.args(["--force", "--sign", "-"]).arg(&output);
        ensure!(
            run_logged(&mut sign, &log, Some(Duration::from_secs(30)), cancel)?.success(),
            "Native ISO runner signing failed"
        );
    }
    let runner = directory.join(gs_runtime::runner_name());
    fs::copy(&output, &runner)?;
    let linux_libraries = if backend == Backend::Vulkan {
        let hash = component_origin
            .auxiliary_library_sha256
            .get("libshaderc_shared.so.1")
            .context("Missing pinned Shaderc library inventory")?;
        let bundle = crate::linux_libraries::Bundle::prepare(&output, hash)?;
        bundle.copy_to(&output, &runner)?;
        Some(bundle)
    } else {
        None
    };
    if let Some((bundle, source)) = &mac_libraries {
        bundle.copy_to(source, &directory.join("libraries"))?;
    }
    let library_bundle = mac_libraries.as_ref().map(|(bundle, _)| bundle);
    let origin = directory.join("origin.json");
    let (format, provenance, state) = if let Some(seed) = &previous {
        seed.verify(ctx)?;
        (
            3,
            serde_json::to_value(seed.provenance(gs_incremental::AotRevision::from(&source)))?,
            "incremental_build_complete; not_explored; not_gameplay_validated",
        )
    } else {
        (
            2,
            serde_json::to_value(&source)?,
            "build_complete; discovery_executed; not_gameplay_validated",
        )
    };
    fsx::write_atomic(
        &origin,
        serde_json::to_vec_pretty(&serde_json::json!({
            "format":format,"aot_source":provenance,"state":state,
            "experimental":true,"game_id":id,"host_os":std::env::consts::OS,"host_arch":std::env::consts::ARCH,
            "backend":backend,"spu2":audio,"runtime_rev":RUNTIME_REV,"sdk_rev":SDK_REV,
            "inputs":own_inputs,"input_revision":revision,"component_origin_sha256":identify::hex(&identify::sha256(&component_bytes)),
            "resource_directory":component_origin.resource_directory,"metal_resource_files":component_origin.metal_resource_files,
            "vulkan_resource_files":component_origin.vulkan_resource_files,"direct3d12_resource_files":component_origin.direct3d12_resource_files,"linked_library_sha256":component_origin.linked_library_sha256,
            "library_bundle":library_bundle,"linux_libraries":linux_libraries,"stage_files":staged_files,
            "runner_sha256":sha256(&runner)?,"iso_sha256":inspected.sha256,"elf_sha256":inspected.disc.elf_sha256,
            "snapshot_format":snapshot_format,"gs_session_format":5
        }))?,
    )?;
    let receipt = Receipt {
        format: 1,
        game_id: id.into(),
        source: inspected.source,
        iso_sha256: inspected.sha256,
        elf_sha256: inspected.disc.elf_sha256,
        executable_sha256: sha256(&runner)?,
        runtime_rev: RUNTIME_REV.into(),
        sdk_rev: SDK_REV.into(),
        host_os: std::env::consts::OS.into(),
        host_arch: std::env::consts::ARCH.into(),
        runner: runner.clone(),
        elf,
        save_dir: ctx
            .state
            .join("saves")
            .join(id)
            .join(&source.disc.elf_sha256),
        build_log: log.clone(),
        generated_units,
        revision_status: inspected.revision_status,
        exploration_halt: Some(observed_halt),
        scale_report_version: 1,
        aot_binding: Some(binding),
    };
    let built = gs_runner::Build {
        backend,
        spu2: audio,
        format: 1,
        game_id: id.into(),
        directory,
        runner,
        origin,
        log,
        experimental: true,
    };
    gs_runtime::register_direct(ctx, &built, receipt, cancel)
}

pub(crate) fn discovery_inventory(game: &Path) -> Result<BTreeMap<String, String>> {
    let mut files = BTreeMap::new();
    for name in ["entries.txt", "explore.log"] {
        files.insert(name.into(), sha256(&game.join(name))?);
    }
    for name in ["modules", "overlays", "vu1"] {
        if game.join(name).is_dir() {
            collect(game, &game.join(name), &mut files)?;
        }
    }
    Ok(files)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::path::PathBuf;
    #[test]
    fn cmake_values_survive_the_real_interpreter_without_expansion() -> Result<()> {
        let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"))
            .join("../..")
            .canonicalize()?;
        let ctx = ContextPaths::new(&root, None)?;
        let work = root.join(".work").join(format!(
            "native-cache-quote-{}",
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        fs::create_dir_all(&work)?;
        for text in ["Project d'Ação", "${ROOT};$ENV{HOME}", "a]]b]=]c", "a\nb"] {
            let preset = work.join("Own d'Ação.cmake");
            write_preset(
                &preset,
                &BTreeMap::from([("OWN_VALUE".into(), text.into())]),
            )?;
            let output = work.join("actual.txt");
            let script = work.join("check.cmake");
            fs::write(
                &script,
                format!(
                    "include({})\nfile(WRITE {} \"${{OWN_VALUE}}\")\n",
                    cmake_string(preset.to_str().unwrap()),
                    cmake_string(output.to_str().unwrap())
                ),
            )?;
            let mut command = gs_source::command(&ctx, &work, "cmake")?;
            command.arg("-P").arg(&script);
            assert!(
                run_logged(
                    &mut command,
                    &work.join("check.log"),
                    Some(Duration::from_secs(10)),
                    &AtomicBool::new(false)
                )?
                .success()
            );
            assert_eq!(fs::read_to_string(output)?, text);
        }
        Ok(())
    }
    #[test]
    fn discovery_requires_guest_execution_and_native_host_completion() -> Result<()> {
        let log = "[gpu] internal scale: requested=1 effective=1 backend=GS/vulkan\n[spu2] backend=pcsx2\n[ee] stopped after 2 frames, 123 cycles: frame limit reached\n[host-lifecycle] GS and surface destroyed on owner\nEXPLICIT_STOP: AOT GS/vulkan returned result=0\n";
        assert_eq!(
            discovery(log, Backend::Vulkan, spu2::Backend::Pcsx2)?,
            (2, 123, "frame limit reached".into())
        );
        for (from, to) in [
            ("[ee] stopped", "[no guest]"),
            ("returned result=0", "returned result=1"),
            ("backend=GS/vulkan", "backend=GS/wgpu"),
        ] {
            assert!(
                discovery(
                    &log.replace(from, to),
                    Backend::Vulkan,
                    spu2::Backend::Pcsx2
                )
                .is_err()
            );
        }
        assert!(
            discovery(
                &format!("{log}HOST_ERROR: own failure"),
                Backend::Vulkan,
                spu2::Backend::Pcsx2
            )
            .is_err()
        );
        Ok(())
    }
}
