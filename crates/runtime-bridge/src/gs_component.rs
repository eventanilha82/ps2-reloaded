//! Opt-in build of the pinned GS source and component checks, without a game.
use crate::{
    ContextPaths, gs_backend::Backend, gs_d3d12, gs_metal, gs_source, gs_vulkan, gs_wgpu,
    gs_windows, native_arch, run_logged_inner, sha256,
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

#[derive(Deserialize)]
struct Pins {
    artifact: Vec<ArtifactPin>,
    build_dependency: Vec<Package>,
    linux_build_dependency: Vec<Package>,
}
#[derive(Deserialize)]
struct ArtifactPin {
    name: String,
    component_files: Option<BTreeMap<String, String>>,
}
#[derive(Deserialize, Serialize)]
struct Package {
    name: String,
    pkg_config: String,
    version: String,
}

#[derive(Debug, Serialize)]
pub struct Build {
    pub backend: Backend,
    pub source: PathBuf,
    pub directory: PathBuf,
    pub checks: PathBuf,
    pub aot_checks: PathBuf,
    pub targets: PathBuf,
    pub log: PathBuf,
    pub resources: PathBuf,
}

const METAL_PROFILE_PATCH: &str = "patches/pcsx2-metal-pipeline-profile.toml";

#[cfg(windows)]
struct WindowsToolDirectory(PathBuf);

#[cfg(windows)]
impl WindowsToolDirectory {
    fn prepare(slot: &Path) -> Result<Self> {
        use std::io::ErrorKind;
        use std::time::{SystemTime, UNIX_EPOCH};

        let parent = slot.parent().context("Missing Windows GS cache parent")?;
        let root = parent.with_file_name("gs-tools");
        match fs::create_dir(&root) {
            Ok(()) => {}
            Err(error) if error.kind() == ErrorKind::AlreadyExists => {
                gs_source::private_directory(&root)?;
            }
            Err(error) => return Err(error.into()),
        }
        let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let base = root.join(format!("{:x}-{stamp:x}", std::process::id()));
        fs::create_dir(&base)?;
        let tools = Self(base);

        // The Windows tool profile may contain system-managed junctions.
        // Move legacy scratch directories as a unit outside the build cache.
        let retired = tools.0.with_extension("previous");
        for name in ["home", "tmp", "cache"] {
            let legacy = slot.join(name);
            match fs::symlink_metadata(&legacy) {
                Ok(meta) => ensure!(
                    meta.is_dir() && !meta.is_symlink(),
                    "Legacy GS tool directory must be a private directory: {}",
                    legacy.display()
                ),
                Err(error) if error.kind() == ErrorKind::NotFound => continue,
                Err(error) => return Err(error.into()),
            }
            gs_source::private_directory(&retired)?;
            fs::rename(&legacy, retired.join(name)).with_context(|| {
                format!("Cannot move legacy GS tool directory {}", legacy.display())
            })?;
        }
        Ok(tools)
    }
}

#[cfg(windows)]
impl Drop for WindowsToolDirectory {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

pub(crate) fn verify_inputs(ctx: &ContextPaths, inputs: &BTreeMap<String, String>) -> Result<()> {
    for (name, expected) in inputs {
        let path = if name == "native/macos_autorelease.hpp"
            || name == "patches/pcsx2-gs-rta-clear.toml"
            || name == "patches/pcsx2-gs-target-history.toml"
            || name == "patches/pcsx2-gs-primitive-state.toml"
            || name == "patches/pcsx2-gs-frame-history.toml"
            || name == "patches/pcsx2-gs-readback-center.toml"
            || name == "patches/pcsx2-gs-upload-history.toml"
            || name == "patches/pcsx2-gs-metal-init.toml"
            || name == "patches/pcsx2-gs-vulkan-feedback.toml"
            || name == METAL_PROFILE_PATCH
        {
            ctx.project.join(name)
        } else {
            ctx.project.join("native/gs_wgpu").join(name)
        };
        ensure!(
            sha256(&path)? == *expected,
            "GS build input changed during preparation/build: {name}"
        );
    }
    Ok(())
}

/// Build only the experimental GS library/device and synthetic oracle.
/// Uses existing developer packages; installs nothing and runs no GPU test.
pub fn build(ctx: &ContextPaths, archive: &Path, cancel: &AtomicBool) -> Result<Build> {
    build_for_backend(ctx, archive, Backend::Wgpu, cancel)
}

pub fn build_for_backend(
    ctx: &ContextPaths,
    archive: &Path,
    backend: Backend,
    cancel: &AtomicBool,
) -> Result<Build> {
    component(ctx, archive, backend, None, cancel)
}

/// Original Windows GS with its verified source-built dependencies; no game.
pub fn build_windows(
    ctx: &ContextPaths,
    archive: &Path,
    dependency_archives: &Path,
    cancel: &AtomicBool,
) -> Result<Build> {
    Backend::Direct3d12.require_component_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    let dependencies = gs_windows::prepare(ctx, dependency_archives, cancel)?;
    let built = component(
        ctx,
        archive,
        Backend::Direct3d12,
        Some(&dependencies),
        cancel,
    )?;
    let after = gs_windows::prepare(ctx, dependency_archives, cancel)?;
    ensure!(
        dependencies.identity == after.identity
            && dependencies.prefix_tree_sha256 == after.prefix_tree_sha256,
        "Windows dependencies changed during original GS build"
    );
    Ok(built)
}
pub(crate) fn component(
    ctx: &ContextPaths,
    archive: &Path,
    backend: Backend,
    windows: Option<&gs_windows::Build>,
    cancel: &AtomicBool,
) -> Result<Build> {
    backend.require_component_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    ensure!(
        backend != Backend::Direct3d12 || windows.is_some(),
        "Native Windows GS requires build_windows and explicit dependency archives"
    );
    let shader_compiler = if backend == Backend::Vulkan {
        Some(gs_vulkan::compiler_source(ctx, cancel)?)
    } else {
        None
    };
    let prepared = gs_source::prepare(ctx, archive, cancel)?;
    let (resources, metal_files, vulkan_files, d3d12_files) = match backend {
        Backend::Metal => {
            let (path, files) = gs_metal::prepare(ctx)?;
            (path, files, BTreeMap::new(), BTreeMap::new())
        }
        Backend::Vulkan => {
            let (path, files) = gs_vulkan::prepare(ctx, &prepared.source)?;
            (path, BTreeMap::new(), files, BTreeMap::new())
        }
        Backend::Wgpu => (
            gs_wgpu::prepare_resources(ctx, &prepared.source)?,
            BTreeMap::new(),
            BTreeMap::new(),
            BTreeMap::new(),
        ),
        Backend::Direct3d12 => {
            let (path, files) = gs_d3d12::prepare(ctx, &prepared.source)?;
            (path, BTreeMap::new(), BTreeMap::new(), files)
        }
    };
    let macos_build_prefix = if matches!(backend, Backend::Metal | Backend::Wgpu) {
        crate::macos_libraries::build_prefix(&ctx.project)?
    } else {
        None
    };
    let macos_link_libraries = macos_build_prefix
        .as_ref()
        .map(|_| crate::macos_libraries::prepare_for_link(ctx, cancel))
        .transpose()?;
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let packages: &[Package] = match backend {
        Backend::Vulkan => &pins.linux_build_dependency,
        Backend::Direct3d12 => &[],
        _ => &pins.build_dependency,
    };
    let expected = if backend == Backend::Wgpu {
        pins.artifact
            .iter()
            .find(|p| p.name == "wgpu-native-macos-aarch64")
            .and_then(|p| p.component_files.as_ref())
            .context("Missing wgpu component pins")?
            .clone()
    } else {
        BTreeMap::new()
    };
    let wgpu = ctx.project.join(".tools/wgpu-native");
    for (name, hash) in &expected {
        ensure!(
            sha256(&wgpu.join(name))? == *hash,
            "wgpu component file differs from its pin: {name}"
        );
    }
    let component = ctx.project.join("native/gs_wgpu");
    let mut inputs = BTreeMap::new();
    for name in [
        "source.json",
        "provenance.json",
        "CMakeLists.txt",
        "standalone/CMakeLists.txt",
        "standalone/Sources.cmake",
        "GSDeviceWGPU.cpp",
        "AotSession.cpp",
        "AotSession.h",
        "TargetState.cpp",
        "TargetState.h",
        "PrimitiveState.cpp",
        "PrimitiveState.h",
        "MetalDevice.h",
        "NativeDevice.h",
        "VulkanDevice.h",
        "VulkanDevice.cpp",
        "tests/native_device.cpp",
        "tests/native_state.cpp",
        "tests/destination_alpha.inc",
        "MetalDevice.mm",
        "GSDeviceWGPU.h",
        "GSDeviceWGPUDisplay.cpp",
        "GSDeviceWGPUEmbedded.cpp",
        "Context.h",
        "UploadStream.h",
        "selector_macros.inc",
        "tests/device.cpp",
        "tests/aot_session.cpp",
        "tests/upload_history.inc",
        "tests/dirty_union.inc",
        "tests/upload_spans.inc",
        "tests/metal_startup.inc",
        "tests/metal_init_delay.inc",
        "tests/rta_clear.inc",
        "tests/sprite_copy_coverage.inc",
        "tests/color_clip_clear.inc",
        "tests/partial_growth.inc",
        "tests/target_history.inc",
        "tests/target_pixels.inc",
        "tests/primitive_state.inc",
        "tests/frame_history.inc",
        "tests/readback_center.inc",
        "tests/metal_planes.mm",
        "tests/line_aa1.inc",
        "tests/depth_source.inc",
        "tests/color_clip.inc",
        "tests/depth_convert.inc",
        "tests/presentation.inc",
        "tests/upload_stream.inc",
        "tests/pipeline_cache.inc",
        "tests/render_pass.inc",
        "tests/depth_gradient.inc",
        "tests/Host.cpp",
        "tests/ProbeContext.h",
    ] {
        inputs.insert(name.to_owned(), sha256(&component.join(name))?);
    }
    if cfg!(target_os = "macos") {
        let name = "MetalDrawableHandoff.h";
        inputs.insert(name.to_owned(), sha256(&component.join(name))?);
    }
    if macos_build_prefix.is_some() {
        for name in [
            "dependencies/macos/packages.cmake",
            "dependencies/macos/headers.json",
        ] {
            inputs.insert(name.to_owned(), sha256(&component.join(name))?);
        }
    }
    if backend == Backend::Direct3d12 {
        for name in [
            "D3D12Device.h",
            "D3D12Device.cpp",
            "WindowsWrappedMemory.h",
            "WindowsWrappedMemory.cpp",
            "tests/windows_wrapped_memory.cpp",
            "tests/windows_warp.h",
            "dependencies/windows/packages.cmake",
        ] {
            inputs.insert(name.to_owned(), sha256(&component.join(name))?);
        }
    }
    inputs.insert(
        "native/macos_autorelease.hpp".into(),
        sha256(&ctx.project.join("native/macos_autorelease.hpp"))?,
    );
    let helper_hash = sha256(&prepared.helpers)?;
    let frontend_hash = sha256(&prepared.frontend)?;
    let cache_header_hash = sha256(
        &prepared
            .include_root
            .join(crate::source_patch::GS_CACHE_HEADER),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-rta-clear.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-rta-clear.toml"))?,
    );
    inputs.insert(
        "patches/pcsx2-gs-target-history.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-target-history.toml"))?,
    );
    let primitive_header_hash = sha256(
        &prepared
            .include_root
            .join(crate::source_patch::GS_PRIMITIVE_HEADER),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-primitive-state.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-primitive-state.toml"))?,
    );
    let frame_history_header_hash = sha256(
        &prepared
            .include_root
            .join(crate::source_patch::GS_FRAME_HISTORY_HEADER),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-frame-history.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-frame-history.toml"))?,
    );
    let readback_source_hash = sha256(
        &prepared
            .active_source
            .join(crate::source_patch::GS_READBACK_PATH),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-readback-center.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-readback-center.toml"))?,
    );
    let upload_history_source_hash = sha256(
        &prepared
            .active_source
            .join(crate::source_patch::GS_UPLOAD_HISTORY_PATH),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-upload-history.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-upload-history.toml"))?,
    );
    inputs.insert(
        "patches/pcsx2-gs-metal-init.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-metal-init.toml"))?,
    );
    if cfg!(target_os = "macos") {
        inputs.insert(
            METAL_PROFILE_PATCH.to_owned(),
            sha256(&ctx.project.join(METAL_PROFILE_PATCH))?,
        );
    }
    let vulkan_feedback_source_hash = sha256(
        &prepared
            .active_source
            .join(crate::source_patch::GS_VULKAN_FEEDBACK_PATH),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-vulkan-feedback.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-vulkan-feedback.toml"))?,
    );
    // Keep the upstream objects warm while iterating on our device. CMake/Ninja
    // tracks local inputs; each successful receipt binds their verified hashes.
    let identity = serde_json::to_vec(&(
        &prepared.source,
        &prepared.active_tree_sha256,
        packages,
        &expected,
        &helper_hash,
        backend,
        std::env::consts::OS,
        std::env::consts::ARCH,
        &metal_files,
        &vulkan_files,
        &shader_compiler,
    ))?;
    let identity = if let Some(dependencies) = windows {
        serde_json::to_vec(&(
            &identity,
            &dependencies.identity,
            &dependencies.prefix_tree_sha256,
            &d3d12_files,
        ))?
    } else {
        identity
    }; // Preserve existing developer Metal/Vulkan cache identities.
    let identity = if let Some(prefix) = &macos_build_prefix {
        serde_json::to_vec(&(
            &identity,
            prefix,
            inputs.get("dependencies/macos/headers.json"),
            &macos_link_libraries,
        ))?
    } else {
        identity
    };
    let input_revision = identify::hex(&identify::sha256(&serde_json::to_vec(&inputs)?));
    let revision = identify::hex(&identify::sha256(&identity));
    let cache = gs_source::cache_base(ctx)?;
    let parent = if windows.is_some() {
        // MSVC's librarian opens CMake's nested object paths relative to build/.
        cache.with_file_name("gs")
    } else {
        cache.join("component")
    };
    gs_source::private_directory(&parent)?;
    let directory = if windows.is_some() {
        gs_windows::compact_cache_slot(&parent, &revision)
    } else {
        parent.join(&revision)
    };
    gs_source::private_directory(&directory)?;
    let lock = directory.join("build.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Another GS component build is active");
    if windows.is_some() {
        gs_windows::claim_cache_slot(&directory, &revision)?;
    }
    #[cfg(windows)]
    let tools = windows
        .map(|_| WindowsToolDirectory::prepare(&directory))
        .transpose()?;
    #[cfg(windows)]
    let process_directory = tools.as_ref().map_or(directory.as_path(), |tools| &tools.0);
    #[cfg(not(windows))]
    let process_directory = directory.as_path();
    gs_source::private_tree(&directory)?;
    let log = directory.join("build.log");
    gs_source::private_mutable_file(&log)?;
    let build = directory.join("build");
    gs_source::private_directory(&build)?;
    let cmake_program = if let Some(dependencies) = windows {
        gs_windows::cmake_program(dependencies)?
    } else {
        "cmake"
    };
    let mut configure = gs_source::command(ctx, process_directory, cmake_program)?;
    if let Some(dependencies) = windows {
        configure.args(gs_windows::component_args(
            dependencies,
            &component.join("standalone"),
            &build,
        )?);
    } else {
        configure
            .arg("-S")
            .arg(component.join("standalone"))
            .arg("-B")
            .arg(&build)
            .args([
                "-G",
                "Ninja",
                "-DCMAKE_BUILD_TYPE=Release",
                "-DCMAKE_C_COMPILER=clang",
                "-DCMAKE_CXX_COMPILER=clang++",
            ]);
    }
    configure
        .arg(format!(
            "-DPS2_RELOADED_PCSX2_SOURCE={}",
            gs_windows::cmake_path(&prepared.active_source)?
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_HELPERS={}",
            gs_windows::cmake_path(&prepared.helpers)?
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_FRONTEND_SOURCE={}",
            gs_windows::cmake_path(&prepared.frontend)?
        ))
        .arg(format!("-DPS2_RELOADED_GS_FRONTEND_SHA256={frontend_hash}"))
        .arg(format!(
            "-DPS2_RELOADED_GS_FRONTEND_INCLUDE={}",
            gs_windows::cmake_path(&prepared.include_root)?
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_CACHE_HEADER_SHA256={cache_header_hash}"
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_PRIMITIVE_HEADER_SHA256={primitive_header_hash}"
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_FRAME_HISTORY_HEADER_SHA256={frame_history_header_hash}"
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_READBACK_SHA256={readback_source_hash}"
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_WGPU_RESOURCES={}",
            gs_windows::cmake_path(&resources)?
        ))
        .arg(format!(
            "-DPS2_RELOADED_WGPU_ROOT={}",
            gs_windows::cmake_path(&wgpu)?
        ));
    configure.arg(format!("-DPS2_RELOADED_GS_BACKEND={}", backend.name()));
    configure.arg(format!("-DPS2_RELOADED_GS_INPUT_REVISION={input_revision}"));
    configure.arg("-DPS2_RELOADED_GS_AOT_SESSION=ON");
    if backend == Backend::Vulkan {
        configure.arg(format!(
            "-DPS2_RELOADED_GS_VULKAN_FEEDBACK_SHA256={vulkan_feedback_source_hash}"
        ));
    }
    if let Some(compiler) = &shader_compiler {
        configure.arg(format!(
            "-DPS2_RELOADED_SHADERC_SOURCE={}",
            gs_windows::cmake_path(&compiler.source)?
        ));
        configure.arg(format!(
            "-DPS2_RELOADED_SHADERC_API_SHA256={}",
            compiler.api_sha256
        ));
    }
    for package in packages {
        configure.arg(format!(
            "-DPS2_GS_{}_SPEC={}={}",
            package.name, package.pkg_config, package.version
        ));
    }
    if let Some(prefix) = &macos_build_prefix {
        configure.arg(format!(
            "-DPS2_GS_MACOS_PREFIX={}",
            gs_windows::cmake_path(prefix)?
        ));
    }
    if let Some(linked) = &macos_link_libraries {
        configure.arg(format!(
            "-DPS2_GS_MACOS_LIBRARY_DIRECTORY={}",
            gs_windows::cmake_path(&linked.directory)?
        ));
    }
    verify_inputs(ctx, &inputs)?;
    // CMake configuration can also invoke the selected linker through try_compile.
    #[cfg(windows)]
    let telemetry = windows.and_then(|dependencies| {
        crate::windows_host::optional_linker_telemetry(
            ctx,
            process_directory,
            &dependencies.toolchain,
            cancel,
        )
    });
    ensure!(
        run_logged_inner(
            &mut configure,
            &log,
            Some(Duration::from_secs(90)),
            cancel,
            #[cfg(windows)]
            telemetry.as_deref(),
        )?
        .success(),
        "GS configuration failed; see {}",
        log.display()
    );
    verify_inputs(ctx, &inputs)?;
    let mut compile = gs_source::command(ctx, process_directory, cmake_program)?;
    compile
        .arg("--build")
        .arg(gs_windows::cmake_path(&build)?)
        .args(["--parallel", "2"]);
    // A cold Windows Ninja build can reach the previous limit before linking.
    let deadline = Some(Duration::from_secs(if windows.is_some() {
        1200
    } else {
        600
    }));
    let status = run_logged_inner(
        &mut compile,
        &log,
        deadline,
        cancel,
        #[cfg(windows)]
        telemetry.as_deref(),
    )?;
    ensure!(status.success(), "GS build failed; see {}", log.display());
    if macos_build_prefix.is_some() {
        ensure!(
            crate::macos_libraries::build_prefix(&ctx.project)? == macos_build_prefix,
            "Packaged macOS GS dependencies changed during build"
        );
    }
    if let Some(linked) = &macos_link_libraries {
        linked.verify()?;
    }
    gs_source::verify_prepared(&prepared.source, cancel)?;
    if let Some(expected) = &shader_compiler {
        ensure!(
            gs_vulkan::compiler_source(ctx, cancel)? == *expected,
            "Shaderc source changed during build"
        );
    }
    verify_inputs(ctx, &inputs)?;
    for (name, hash) in metal_files
        .iter()
        .chain(vulkan_files.iter())
        .chain(d3d12_files.iter())
    {
        ensure!(
            sha256(&resources.join(name))? == *hash,
            "Metal resource changed during build: {name}"
        );
    }
    ensure!(
        sha256(&prepared.helpers)? == helper_hash,
        "GS helper source changed during the build"
    );
    for (name, hash) in &expected {
        ensure!(
            sha256(&wgpu.join(name))? == *hash,
            "wgpu component changed during the build"
        );
    }
    let windows_crt_units = if windows.is_some() {
        Some(gs_windows::crt_units(&build)?)
    } else {
        None
    };
    let executable = |name: &str| format!("{name}{}", std::env::consts::EXE_SUFFIX);
    let static_library = |name: &str| {
        if cfg!(windows) {
            format!("{name}.lib")
        } else {
            format!("lib{name}.a")
        }
    };
    let checks = build.join(executable(if backend == Backend::Direct3d12 {
        "adapter/ps2_reloaded_gs_d3d12_checks"
    } else if backend == Backend::Vulkan {
        "adapter/ps2_reloaded_gs_vulkan_checks"
    } else if backend == Backend::Metal {
        "adapter/ps2_reloaded_gs_native_checks"
    } else {
        "adapter/ps2_reloaded_gs_wgpu_checks"
    }));
    let aot_checks = if backend != Backend::Wgpu {
        checks.clone()
    } else {
        build.join(executable("adapter/ps2_reloaded_gs_aot_checks"))
    };
    let state_checks_sha256 = if backend != Backend::Wgpu {
        let executable = build.join(executable("adapter/ps2_reloaded_gs_state_checks"));
        ensure!(
            native_arch(&executable)? == std::env::consts::ARCH,
            "GS state check binary architecture differs from the host"
        );
        Some(sha256(&executable)?)
    } else {
        None
    };
    let targets = build.join("GSComponentTargets.cmake");
    ensure!(
        native_arch(&checks)? == std::env::consts::ARCH,
        "GS component binary architecture differs from the host"
    );
    ensure!(
        native_arch(&aot_checks)? == std::env::consts::ARCH,
        "GS AOT component binary architecture differs from the host"
    );
    let mut libraries = BTreeMap::new();
    for path in fs::read_to_string(build.join("dependency-files.txt"))?
        .lines()
        .filter(|p| !p.is_empty())
    {
        libraries.insert(path.to_owned(), sha256(Path::new(path))?);
    }
    let mut archives = BTreeMap::new();
    let mut archive_names = vec![
        static_library("ps2_reloaded_gs_core"),
        format!("adapter/{}", static_library("ps2_reloaded_gs_aot")),
        format!("fmt/{}", static_library("fmt")),
        format!("cpuinfo/{}", static_library("cpuinfo")),
        format!("lzma/{}", static_library("pcsx2-lzma")),
    ];
    if std::env::consts::ARCH == "aarch64" {
        archive_names.push(format!("vixl/{}", static_library("vixl")));
    }
    if backend == Backend::Wgpu {
        archive_names.push(format!(
            "adapter/{}",
            static_library("ps2_reloaded_gs_wgpu")
        ));
    }
    if windows.is_some() {
        archive_names.push(format!("d3d12memalloc/{}", static_library("D3D12MemAlloc")));
    }
    for name in archive_names {
        let hash = sha256(&build.join(&name))?;
        archives.insert(name, hash);
    }
    let auxiliary_libraries = if backend == Backend::Vulkan {
        BTreeMap::from([(
            "libshaderc_shared.so.1",
            sha256(&build.join("libshaderc_shared.so.1"))?,
        )])
    } else {
        BTreeMap::new()
    };
    let memory_checks_sha256 = if windows.is_some() {
        let path = build.join(executable("adapter/ps2_reloaded_gs_wrapped_memory_checks"));
        ensure!(
            native_arch(&path)? == "x86_64",
            "Windows GS memory check architecture differs"
        );
        Some(sha256(&path)?)
    } else {
        None
    };
    let origin = directory.join("origin.json");
    gs_source::regular_or_absent(&origin)?;
    let mut origin_data = serde_json::json!({
        "format":1,"state":"component_build_complete; not_executed","source_files_changed":0,"active_source_overrides":prepared.active_source_overrides,
    "host_os":std::env::consts::OS,"host_arch":std::env::consts::ARCH,"backend":backend,"inputs":inputs,"input_revision":input_revision,
    "resource_directory":resources,"metal_resource_files":metal_files,"vulkan_resource_files":vulkan_files,"auxiliary_library_sha256":auxiliary_libraries,"shader_compiler_source":shader_compiler,
        "developer_packages":packages,"linked_library_sha256":libraries,"macos_build_prefix":macos_build_prefix,"macos_link_libraries":macos_link_libraries,
        "GS_helpers_sha256":helper_hash,"wgpu_files":expected,
        "GS_frontend_source":prepared.frontend,"GS_frontend_sha256":frontend_hash,
        "GS_cache_header_sha256":cache_header_hash,"GS_primitive_header_sha256":primitive_header_hash,"GS_frame_history_header_sha256":frame_history_header_hash,"GS_readback_source_sha256":readback_source_hash,"GS_upload_history_source_sha256":upload_history_source_hash,"GS_metal_init_source_sha256":prepared.metal_init_source_sha256,"GS_vulkan_feedback_source_sha256":vulkan_feedback_source_hash,"active_tree_sha256":prepared.active_tree_sha256,
        "GS_library_sha256":sha256(&build.join(static_library("ps2_reloaded_gs_core")))?,
        "checks_sha256":sha256(&checks)?,
        "aot_checks_sha256":sha256(&aot_checks)?,
        "native_state_checks_sha256":state_checks_sha256,"host_memory_checks_sha256":memory_checks_sha256,
        "windows_dependency_build":windows,"windows_Release_MD_units":windows_crt_units,"direct3d12_resource_files":d3d12_files,
        "targets_export_sha256":sha256(&targets)?,"archive_sha256":archives,
        "aot_library_sha256":sha256(&build.join("adapter").join(static_library("ps2_reloaded_gs_aot")))?
    });
    if let Some(profile) = &prepared.metal_pipeline_profile {
        origin_data["GS_metal_pipeline_profile"] = serde_json::to_value(profile)?;
    }
    fsx::write_atomic(&origin, serde_json::to_vec_pretty(&origin_data)?)?;
    Ok(Build {
        backend,
        source: prepared.source,
        directory,
        checks,
        aot_checks,
        targets,
        log,
        resources,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[cfg(windows)]
    #[test]
    fn windows_component_tools_keep_process_state_outside_the_build_cache() -> Result<()> {
        let stamp = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)?
            .as_nanos();
        let project =
            std::env::temp_dir().join(format!("ps2-gs-tools-{}-{stamp:x}", std::process::id()));
        let slot = project.join(".work/gs/component");
        fs::create_dir_all(slot.join("home"))?;
        let seed = project.join("original");
        fs::write(&seed, b"owned fixture")?;
        fs::hard_link(&seed, slot.join("home/old-profile"))?;
        assert!(gs_source::private_tree(&slot).is_err());

        let tools = WindowsToolDirectory::prepare(&slot)?;
        assert!(!tools.0.starts_with(&slot));
        assert!(!slot.join("home").exists());
        gs_source::private_tree(&slot)?;
        let legacy = tools.0.with_extension("previous").join("home/old-profile");
        assert_eq!(fs::read(&legacy)?, b"owned fixture");
        let ctx = ContextPaths {
            state: project.join("state"),
            project: project.clone(),
        };
        let command = gs_source::command(&ctx, &tools.0, "cmake.exe")?;
        assert_eq!(
            command
                .get_envs()
                .find(|(key, _)| *key == "USERPROFILE")
                .and_then(|(_, value)| value)
                .map(Path::new),
            Some(tools.0.join("home").as_path())
        );
        let current = tools.0.clone();
        drop(tools);
        assert!(!current.exists());
        assert_eq!(fs::read(&seed)?, b"owned fixture");
        assert_eq!(fs::read(&legacy)?, b"owned fixture");
        fs::remove_dir_all(project)?;
        Ok(())
    }

    #[test]
    fn changing_sources_and_hardlinked_build_outputs_are_refused() -> Result<()> {
        let base = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../.work/gs-component-tests");
        fs::create_dir_all(&base)?;
        let unique = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)?
            .as_nanos();
        let root = base.join(format!("{}-{unique}", std::process::id()));
        fs::create_dir_all(root.join("native/gs_wgpu"))?;
        let ctx = ContextPaths {
            project: root.clone(),
            state: root.join("state"),
        };
        let source = root.join("native/gs_wgpu/fixture.cpp");
        fs::write(&source, "own original source")?;
        let inputs = BTreeMap::from([("fixture.cpp".into(), sha256(&source)?)]);
        verify_inputs(&ctx, &inputs)?;
        fs::write(&source, "own modified source")?;
        assert!(verify_inputs(&ctx, &inputs).is_err());
        let output = root.join("build");
        fs::create_dir(&output)?;
        let original = root.join("original");
        fs::write(&original, "protected bytes")?;
        fs::hard_link(&original, output.join("build.log"))?;
        assert!(gs_source::private_tree(&output).is_err());
        assert_eq!(fs::read_to_string(&original)?, "protected bytes");
        fs::remove_dir_all(root)?;
        Ok(())
    }
}
