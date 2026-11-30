//! GS/AOT runner build. The normal game receipt remains read-only.
use crate::native_inputs::collect;
use crate::{
    ContextPaths, RUNTIME_REV, SDK_REV, StageGraphics, check_runtime_revision, gs_backend::Backend,
    gs_component, gs_source, native_arch, prepare_stage_for, run_logged, sha256, source_patch,
    spu2, verify,
};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    path::{Path, PathBuf},
    sync::atomic::AtomicBool,
    time::Duration,
};

pub use crate::gs_direct::IsoBuildOptions;

/// Recompile an identified ISO directly with the selected native GS host.
/// Discovery runs in a private stage; ordinary receipts/cards are not inputs.
pub fn build_iso_and_register(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    options: &IsoBuildOptions<'_>,
    cancel: &AtomicBool,
) -> Result<crate::gs_runtime::NativeBuild> {
    crate::gs_direct::build_and_register(ctx, archive, id, options, cancel)
}

/// Rebuild a direct-ISO profile from recorded discovery without running it.
/// None recordings refreshes the runtime; Some extends VU coverage.
pub fn update_iso_and_register(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    dependency_archives: Option<&Path>,
    recordings: Option<&Path>,
    cancel: &AtomicBool,
) -> Result<crate::gs_runtime::NativeBuild> {
    crate::gs_direct::update_and_register(ctx, archive, id, dependency_archives, recordings, cancel)
}

#[derive(Debug, Serialize)]
pub struct Build {
    pub backend: Backend,
    pub spu2: spu2::Backend,
    pub format: u32,
    pub game_id: String,
    pub directory: PathBuf,
    pub runner: PathBuf,
    pub origin: PathBuf,
    pub log: PathBuf,
    pub experimental: bool,
}
#[derive(Deserialize)]
pub(crate) struct ComponentOrigin {
    pub(crate) backend: Backend,
    pub(crate) resource_directory: PathBuf,
    pub(crate) metal_resource_files: BTreeMap<String, String>,
    #[serde(default)]
    pub(crate) vulkan_resource_files: BTreeMap<String, String>,
    #[serde(default)]
    pub(crate) direct3d12_resource_files: BTreeMap<String, String>,
    #[serde(default)]
    pub(crate) auxiliary_library_sha256: BTreeMap<String, String>,
    #[serde(default)]
    pub(crate) macos_build_prefix: Option<PathBuf>,
    #[serde(default)]
    pub(crate) macos_link_libraries: Option<crate::macos_libraries::LinkLibraries>,
    inputs: BTreeMap<String, String>,
    archive_sha256: BTreeMap<String, String>,
    targets_export_sha256: String,
    pub(crate) linked_library_sha256: BTreeMap<String, String>,
    wgpu_files: BTreeMap<String, String>,
    developer_packages: Vec<Package>,
}
#[derive(Deserialize)]
struct Package {
    name: String,
    pkg_config: String,
    version: String,
}

pub(crate) fn inputs(ctx: &ContextPaths) -> Result<BTreeMap<String, String>> {
    inputs_with_sdl(ctx, None)
}
pub(crate) fn inputs_with_sdl(
    ctx: &ContextPaths,
    sdl: Option<&Path>,
) -> Result<BTreeMap<String, String>> {
    let mut files = BTreeMap::new();
    for name in [
        "Cargo.lock",
        "Cargo.toml",
        "third_party/pins.toml",
        "scripts/disc_bridge.py",
        "scripts/sign_local_tools.py",
        "crates/runtime-bridge/src/lib.rs",
        "crates/runtime-bridge/src/ee_fpu.rs",
        "crates/runtime-bridge/src/native_inputs.rs",
        "crates/runtime-bridge/src/native_tools.rs",
        "crates/runtime-bridge/src/source_patch.rs",
        "crates/runtime-bridge/src/gs_runner.rs",
        "crates/runtime-bridge/src/gs_direct.rs",
        "crates/runtime-bridge/src/gs_incremental.rs",
        "crates/runtime-bridge/src/linux_libraries.rs",
        "crates/runtime-bridge/src/spu2.rs",
        "crates/runtime-bridge/src/gs_runtime.rs",
        "crates/runtime-bridge/src/macos_libraries.rs",
        "crates/runtime-bridge/src/gs_backend.rs",
        "crates/runtime-bridge/src/gs_metal.rs",
        "crates/runtime-bridge/src/gs_component.rs",
        "crates/runtime-bridge/src/gs_source.rs",
        "crates/runtime-bridge/src/gs_wgpu.rs",
    ] {
        files.insert(name.into(), sha256(&ctx.project.join(name))?);
    }
    collect(&ctx.project, &ctx.project.join("patches"), &mut files)?;
    collect(&ctx.project, &ctx.project.join("native/ee_fpu"), &mut files)?;
    collect(&ctx.project, &ctx.project.join("native/spu2"), &mut files)?;
    files.insert(
        "tests/spu2_routing_inputs.hpp".into(),
        sha256(&ctx.project.join("tests/spu2_routing_inputs.hpp"))?,
    );
    collect(
        &ctx.project,
        &ctx.project.join("native/gs_wgpu/runtime"),
        &mut files,
    )?;
    for entry in fs::read_dir(ctx.project.join("native"))? {
        let path = entry?.path();
        if path.is_file() {
            files.insert(
                path.strip_prefix(&ctx.project)?
                    .to_string_lossy()
                    .into_owned(),
                sha256(&path)?,
            );
        }
    }
    if cfg!(windows) {
        let prefix = sdl.context("Windows host requires its verified SDL prefix")?;
        for file in [
            "gs_windows.rs",
            "sdl_windows.rs",
            "windows_host.rs",
            "native_tools_windows.rs",
        ] {
            let name = format!("crates/runtime-bridge/src/{file}");
            files.insert(name.clone(), sha256(&ctx.project.join(name))?);
        }
        collect(&ctx.project, prefix, &mut files)?;
    } else {
        files.insert(
            ".tools/native/lib/libSDL2.a".into(),
            sha256(&ctx.project.join(".tools/native/lib/libSDL2.a"))?,
        );
        collect(
            &ctx.project,
            &ctx.project.join(".tools/native/lib/cmake/SDL2"),
            &mut files,
        )?;
        collect(
            &ctx.project,
            &ctx.project.join(".tools/native/include/SDL2"),
            &mut files,
        )?;
    }
    Ok(files)
}
pub(crate) fn verify_files(root: &Path, files: &BTreeMap<String, String>) -> Result<()> {
    for (name, expected) in files {
        ensure!(
            sha256(&root.join(name))? == *expected,
            "GS runner input changed: {name}"
        );
    }
    Ok(())
}
pub(crate) fn verify_component(
    ctx: &ContextPaths,
    component: &gs_component::Build,
    origin: &ComponentOrigin,
    cancel: &AtomicBool,
) -> Result<()> {
    gs_component::verify_inputs(ctx, &origin.inputs)?;
    if matches!(component.backend, Backend::Metal | Backend::Wgpu) {
        ensure!(
            crate::macos_libraries::build_prefix(&ctx.project)? == origin.macos_build_prefix,
            "Packaged macOS GS dependencies differ from the component build"
        );
    }
    if let Some(linked) = &origin.macos_link_libraries {
        ensure!(
            origin.macos_build_prefix.is_some()
                && matches!(component.backend, Backend::Metal | Backend::Wgpu),
            "Unexpected macOS link library bundle"
        );
        linked.verify()?;
    }
    gs_source::verify_prepared(&component.source, cancel)?;
    verify_files(&component.directory.join("build"), &origin.archive_sha256)?;
    ensure!(
        sha256(&component.targets)? == origin.targets_export_sha256,
        "GS target export changed during runner build"
    );
    for (path, expected) in &origin.linked_library_sha256 {
        ensure!(
            sha256(Path::new(path))? == *expected,
            "GS developer library changed during runner build"
        );
    }
    verify_files(&ctx.project.join(".tools/wgpu-native"), &origin.wgpu_files)?;
    verify_files(
        &component.directory.join("build"),
        &origin.auxiliary_library_sha256,
    )?;
    if component.backend == Backend::Vulkan {
        crate::gs_vulkan::verify_inventory(&origin.vulkan_resource_files)?;
        verify_files(&origin.resource_directory, &origin.vulkan_resource_files)
    } else if component.backend == Backend::Direct3d12 {
        crate::gs_d3d12::verify_inventory(&origin.direct3d12_resource_files)?;
        verify_files(
            &origin.resource_directory,
            &origin.direct3d12_resource_files,
        )
    } else {
        verify_files(&origin.resource_directory, &origin.metal_resource_files)
    }
}

// Both AOT modes use the same host/component/backend configuration. The
// direct-ISO path writes these values as a quoted initial CMake cache.
pub(crate) fn host_definitions(
    ctx: &ContextPaths,
    stage: &Path,
    component: &gs_component::Build,
    origin: &ComponentOrigin,
    backend: Backend,
    audio: spu2::Backend,
    revision: &str,
) -> BTreeMap<String, String> {
    let mut values = BTreeMap::new();
    for (name, value) in [
        ("CMAKE_C_COMPILER", "clang".into()),
        ("CMAKE_CXX_COMPILER", "clang++".into()),
        (
            "CMAKE_PREFIX_PATH",
            ctx.project.join(".tools/native").display().to_string(),
        ),
        ("PS2_RELOADED_WEB_STAGE", stage.display().to_string()),
        (
            "PS2_RELOADED_GS_COMPONENT_BUILD",
            component.directory.join("build").display().to_string(),
        ),
        (
            "PS2_RELOADED_PCSX2_SOURCE",
            component.source.display().to_string(),
        ),
        ("PS2_RELOADED_INPUT_REVISION", revision.into()),
        ("PS2_RELOADED_GS_BACKEND", backend.name().into()),
        ("PS2_RELOADED_SPU2_BACKEND", audio.name().into()),
    ] {
        values.insert(name.into(), value);
    }
    if let Some(prefix) = &origin.macos_build_prefix {
        values.insert("PS2_GS_MACOS_PREFIX".into(), prefix.display().to_string());
    }
    if let Some(linked) = &origin.macos_link_libraries {
        values.insert(
            "PS2_GS_MACOS_LIBRARY_DIRECTORY".into(),
            linked.directory.display().to_string(),
        );
    }
    match backend {
        Backend::Metal => {
            values.insert(
                "PS2_RELOADED_GS_METAL_RESOURCES".into(),
                component.resources.display().to_string(),
            );
        }
        Backend::Vulkan => {
            values.insert(
                "PS2_RELOADED_GS_NATIVE_RESOURCES".into(),
                component.resources.display().to_string(),
            );
        }
        Backend::Wgpu => {
            values.insert(
                "PS2_RELOADED_WGPU_ROOT".into(),
                ctx.project.join(".tools/wgpu-native").display().to_string(),
            );
        }
        Backend::Direct3d12 => {
            values.insert(
                "PS2_RELOADED_GS_NATIVE_RESOURCES".into(),
                component.resources.display().to_string(),
            );
        }
    }
    for package in &origin.developer_packages {
        values.insert(
            format!("PS2_GS_{}_SPEC", package.name),
            format!("{}={}", package.pkg_config, package.version),
        );
    }
    values
}
fn verify_headers(original: &Path, candidate: &Path) -> Result<BTreeMap<String, String>> {
    let mut files = BTreeMap::new();
    collect(original, original, &mut files)?;
    ensure!(!files.is_empty(), "AOT build has no runtime headers");
    verify_files(candidate, &files)
        .context("Existing game AOT headers differ; refresh the normal runtime first")?;
    Ok(files)
}
pub(crate) fn stage_inventory(stage: &Path) -> Result<BTreeMap<String, String>> {
    let mut files = BTreeMap::new();
    // These are engine/host sources. Game outputs and tool build folders are excluded.
    collect(stage, &stage.join("runtime"), &mut files)?;
    collect(stage, &stage.join("host"), &mut files)?;
    files.insert(
        "CMakeLists.txt".into(),
        sha256(&stage.join("CMakeLists.txt"))?,
    );
    for name in ["scripts/port.sh", "native-host.cmake"] {
        if stage.join(name).is_file() {
            files.insert(name.into(), sha256(&stage.join(name))?);
        }
    }
    Ok(files)
}
pub(crate) fn private_build_tree(directory: &Path) -> Result<()> {
    for entry in fs::read_dir(directory)? {
        let path = entry?.path();
        let meta = fs::symlink_metadata(&path)?;
        ensure!(
            !meta.is_symlink(),
            "GS runner build output must not contain links"
        );
        if meta.is_dir() {
            private_build_tree(&path)?;
        } else {
            gs_source::private_mutable_file(&path)?;
        }
    }
    Ok(())
}

/// Link the player's already built AOT archive against the experimental GS.
/// Builds only: no process execution, save writes, download or normal refresh.
pub fn build(ctx: &ContextPaths, archive: &Path, id: &str, cancel: &AtomicBool) -> Result<Build> {
    build_for_backend(
        ctx,
        archive,
        id,
        Backend::native_for(std::env::consts::OS)?,
        cancel,
    )
}

pub fn build_for_backend(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    backend: Backend,
    cancel: &AtomicBool,
) -> Result<Build> {
    build_with_spu2(ctx, archive, id, backend, spu2::Backend::default(), cancel)
}

pub fn build_with_spu2(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    backend: Backend,
    audio: spu2::Backend,
    cancel: &AtomicBool,
) -> Result<Build> {
    backend.require_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    audio.snapshot_format(backend)?;
    let _game_guard = ctx.lock(id)?;
    build_locked(ctx, archive, id, backend, audio, cancel)
}

/// Build and register a native artifact under the same per-game instance lock.
pub fn build_and_register(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    cancel: &AtomicBool,
) -> Result<crate::gs_runtime::NativeBuild> {
    build_and_register_with_spu2(ctx, archive, id, spu2::Backend::default(), cancel)
}

pub fn build_and_register_with_spu2(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    audio: spu2::Backend,
    cancel: &AtomicBool,
) -> Result<crate::gs_runtime::NativeBuild> {
    let backend = Backend::native_for(std::env::consts::OS)?;
    backend.require_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    audio.snapshot_format(backend)?;
    let _game_guard = ctx.lock(id)?;
    let built = build_locked(ctx, archive, id, backend, audio, cancel)?;
    crate::gs_runtime::register(ctx, &built, cancel)
}

fn build_locked(
    ctx: &ContextPaths,
    archive: &Path,
    id: &str,
    backend: Backend,
    audio: spu2::Backend,
    cancel: &AtomicBool,
) -> Result<Build> {
    let snapshot_format = audio.snapshot_format(backend)?;
    let receipt_path = ctx.receipt_path(id)?;
    let receipt_bytes = fs::read(&receipt_path)
        .with_context(|| format!("No build for {id}. Build your ISO first"))?;
    let receipt = ctx.read_receipt(id)?;
    verify(&receipt)?;
    check_runtime_revision(ctx)?;
    let native = receipt
        .runner
        .parent()
        .context("AOT runner has no parent")?;
    let normal_stage = native
        .parent()
        .and_then(Path::parent)
        .context("Unexpected normal build layout")?;
    ensure!(
        normal_stage.starts_with(ctx.state.join("builds")),
        "AOT build must belong to the selected state directory"
    );
    let game_aot = native.join("libps2game.a");
    receipt
        .aot_binding
        .as_ref()
        .context("AOT has no verified runtime binding; refresh-runtime before GS import")?
        .verify(&game_aot, &normal_stage.join("runtime/include"))?;
    ensure!(
        game_aot.is_file(),
        "AOT archive is missing; build the game first"
    );
    let game_hash = sha256(&game_aot)?;
    let runner_hash = sha256(&receipt.runner)?;
    let own_inputs = inputs(ctx)?;
    let component = gs_component::build_for_backend(ctx, archive, backend, cancel)?;
    let component_lock = component.directory.join("build.lock");
    gs_source::private_mutable_file(&component_lock)?;
    let _component_guard = instance::single_at(&component_lock)?;
    ensure!(
        _component_guard.is_held(),
        "Another GS component build is active"
    );
    let component_origin_path = component.directory.join("origin.json");
    let component_bytes = fs::read(&component_origin_path)?;
    let component_origin: ComponentOrigin = serde_json::from_slice(&component_bytes)?;
    ensure!(
        component_origin.backend == backend,
        "GS component backend differs from the build target"
    );
    verify_component(ctx, &component, &component_origin, cancel)?;
    let revision = identify::hex(&identify::sha256(&serde_json::to_vec(&(
        &ctx.project,
        id,
        &game_hash,
        &own_inputs,
        &component_bytes,
        backend,
        audio,
        std::env::consts::OS,
        std::env::consts::ARCH,
        RUNTIME_REV,
        SDK_REV,
    ))?));
    let mut directory = gs_source::cache_base(ctx)?;
    for part in ["runners", id, &revision] {
        directory.push(part);
        gs_source::private_directory(&directory)?;
    }
    let lock = directory.join("build.lock");
    gs_source::private_mutable_file(&lock)?;
    let _runner_guard = instance::single_at(&lock)?;
    ensure!(_runner_guard.is_held(), "Another GS runner build is active");
    let log = directory.join("build.log");
    gs_source::private_mutable_file(&log)?;
    let stage = directory.join("stage");
    if !stage.try_exists()? {
        let unique = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)?
            .as_nanos();
        let pending = directory.join(format!("stage-pending-{}-{unique}", std::process::id()));
        fs::create_dir(&pending)?;
        let prepared = (|| -> Result<()> {
            prepare_stage_for(ctx, &pending, StageGraphics::NativeImport)?;
            source_patch::stage_gs_hardware(&pending)?;
            fsx::write_atomic(
                &pending.join("stage-files.json"),
                serde_json::to_vec_pretty(&stage_inventory(&pending)?)?,
            )?;
            fs::rename(&pending, &stage)?;
            Ok(())
        })();
        if let Err(error) = prepared {
            // Only the incomplete temporary tree created above; symlinks are
            // removed themselves, never followed into original sources.
            if pending.try_exists()? {
                fs::remove_dir_all(&pending)?;
            }
            return Err(error);
        }
    }
    gs_source::private_directory(&stage)?;
    let staged_hashes = stage.join("stage-files.json");
    gs_source::private_mutable_file(&staged_hashes)?;
    let staged_files: BTreeMap<String, String> = serde_json::from_slice(
        &fs::read(&staged_hashes)
            .context("Incomplete GS staging; inspect this cache before reuse")?,
    )?;
    ensure!(
        stage_inventory(&stage)? == staged_files,
        "GS runner stage changed; inspect it before reuse"
    );
    let headers = verify_headers(
        &normal_stage.join("runtime/include"),
        &stage.join("runtime/include"),
    )?;
    crate::ee_fpu::verify_stage(ctx, &stage.join("runtime"))?;
    let build_dir = directory.join("build");
    gs_source::private_directory(&build_dir)?;
    private_build_tree(&build_dir)?;
    let mut configure = gs_source::command(ctx, &directory, "cmake")?;
    configure
        .arg("-S")
        .arg(ctx.project.join("native/gs_wgpu/runtime"))
        .arg("-B")
        .arg(&build_dir)
        .args(["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"]);
    for (name, value) in host_definitions(
        ctx,
        &stage,
        &component,
        &component_origin,
        backend,
        audio,
        &revision,
    ) {
        configure.arg(format!("-D{name}={value}"));
    }
    configure.arg(format!("-DPS2_RELOADED_GAME_AOT={}", game_aot.display()));
    verify_files(&ctx.project, &own_inputs)?;
    ensure!(
        run_logged(&mut configure, &log, Some(Duration::from_secs(90)), cancel)?.success(),
        "GS runner configuration failed; see {}",
        log.display()
    );
    let output = build_dir.join("ps2run_gs");
    gs_source::private_mutable_file(&output)?;
    if backend == Backend::Metal && output.try_exists()? {
        // Only the disposable build output. Re-link before changing load
        // commands; the installed runner and registered artifacts are intact.
        fs::remove_file(&output)?;
    }
    let mut compile = gs_source::command(ctx, &directory, "cmake")?;
    compile
        .arg("--build")
        .arg(&build_dir)
        .args(["--target", "ps2run_gs", "--parallel", "4"]);
    ensure!(
        run_logged(&mut compile, &log, Some(Duration::from_secs(600)), cancel)?.success(),
        "GS runner build failed; see {}",
        log.display()
    );
    gs_source::private_mutable_file(&output)?;
    ensure!(
        native_arch(&output)? == receipt.host_arch,
        "GS/AOT runner architecture differs from its game build"
    );
    let libraries = if backend == Backend::Metal {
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
    let mut signing = gs_source::command(ctx, &directory, "/usr/bin/codesign")?;
    signing.args(["--force", "--sign", "-"]).arg(&output);
    ensure!(
        run_logged(&mut signing, &log, Some(Duration::from_secs(30)), cancel)?.success(),
        "GS runner development signature failed"
    );
    verify_files(&ctx.project, &own_inputs)?;
    verify_files(&stage, &staged_files)?;
    verify_component(ctx, &component, &component_origin, cancel)?;
    check_runtime_revision(ctx)?;
    ensure!(
        fs::read(&component_origin_path)? == component_bytes,
        "GS component receipt changed during runner build"
    );
    ensure!(
        sha256(&game_aot)? == game_hash && sha256(&receipt.runner)? == runner_hash,
        "Original AOT/runner changed during experimental build"
    );
    ensure!(
        fs::read(&receipt_path)? == receipt_bytes,
        "Normal game receipt changed during experimental build"
    );
    let runner = directory.join("ps2run_gs");
    let origin = directory.join("origin.json");
    gs_source::private_mutable_file(&runner)?;
    gs_source::private_mutable_file(&origin)?;
    if let Some((bundle, source)) = &libraries {
        bundle.copy_to(source, &directory.join("libraries"))?;
    }
    let library_bundle = libraries.as_ref().map(|(bundle, _)| bundle);
    let origin_bytes = serde_json::to_vec_pretty(
        &serde_json::json!({"format":1,"state":"build_complete; not_executed","experimental":true,"game_id":id,"host_os":std::env::consts::OS,"host_arch":std::env::consts::ARCH,"backend":backend,"spu2":audio,"runtime_rev":RUNTIME_REV,"sdk_rev":SDK_REV,"inputs":own_inputs,"input_revision":revision,"component_origin_sha256":identify::hex(&identify::sha256(&component_bytes)),"resource_directory":component_origin.resource_directory,"metal_resource_files":component_origin.metal_resource_files,"linked_library_sha256":component_origin.linked_library_sha256,"library_bundle":library_bundle,"game_AOT_sha256":game_hash,"normal_runner_sha256":runner_hash,"AOT_runtime_headers":headers,"stage_files":staged_files,"runner_sha256":sha256(&output)?,"iso_sha256":receipt.iso_sha256,"elf_sha256":receipt.elf_sha256,"normal_receipt_sha256":identify::hex(&identify::sha256(&receipt_bytes)),"normal_receipt_changed":false,"normal_save_writes":false,"snapshot_format":snapshot_format,"gs_session_format":if backend == Backend::Metal {5} else {2},"snapshot_acceptance":if backend == Backend::Metal {"Experimental GS5: ordered color/depth/stencil targets, epochs, GIF, unfinished primitives and original idle-frame history retained. Interlace, broader fidelity and full game-state acceptance remain open"} else {"Experimental GS2: native target-size history retained; GPU pixels and full game-state acceptance remain open"}}),
    )?;
    // Compilation/signing never touch this installed artifact. A failed rebuild
    // leaves the last verified runner available, independently of build outputs.
    let previous = if runner.try_exists()? {
        Some((fs::read(&runner)?, fs::metadata(&runner)?.permissions()))
    } else {
        None
    };
    fsx::put_in_place(&runner, |temporary| {
        fs::copy(&output, temporary).map(|_| ())
    })?;
    if let Err(error) = fsx::write_atomic(&origin, origin_bytes) {
        if let Some((bytes, mode)) = previous {
            fsx::put_in_place(&runner, |temporary| {
                fs::write(temporary, &bytes)?;
                fs::set_permissions(temporary, mode.clone())
            })?;
        }
        return Err(error.into());
    }
    Ok(Build {
        backend,
        spu2: audio,
        format: 1,
        game_id: id.into(),
        directory,
        runner,
        origin,
        log,
        experimental: true,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn stale_aot_headers_and_recursive_stage_links_are_refused() -> Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/gs-runner-tests")
            .join(format!(
                "{}-{} d'Ação",
                std::process::id(),
                std::time::SystemTime::now()
                    .duration_since(std::time::UNIX_EPOCH)?
                    .as_nanos()
            ));
        let original = root.join("original");
        let candidate = root.join("candidate");
        fs::create_dir_all(&original)?;
        fs::create_dir(&candidate)?;
        fs::write(original.join("cpu.hpp"), "own CPU ABI revision one")?;
        fs::write(candidate.join("cpu.hpp"), "own CPU ABI revision two")?;
        assert!(verify_headers(&original, &candidate).is_err());
        fs::write(candidate.join("cpu.hpp"), "own CPU ABI revision one")?;
        assert_eq!(verify_headers(&original, &candidate)?.len(), 1);
        #[cfg(unix)]
        {
            std::os::unix::fs::symlink(&candidate, candidate.join("cycle"))?;
            assert!(collect(&candidate, &candidate, &mut BTreeMap::new()).is_err());
        }
        Ok(())
    }
}
