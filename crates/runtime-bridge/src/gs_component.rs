//! Opt-in build of the pinned GS source and component checks, without a game.
use crate::{
    ContextPaths, gs_backend::Backend, gs_metal, gs_source, gs_vulkan, gs_wgpu, native_arch,
    run_logged, sha256,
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

fn no_links(directory: &Path) -> Result<()> {
    for entry in fs::read_dir(directory)? {
        let path = entry?.path();
        let meta = fs::symlink_metadata(&path)?;
        ensure!(
            !meta.is_symlink(),
            "GS build cache contains a symlink: {}",
            path.display()
        );
        if meta.is_dir() {
            no_links(&path)?;
        } else {
            ensure!(
                meta.is_file(),
                "GS build cache contains an unsupported file type"
            );
            gs_source::private_mutable_file(&path)?;
        }
    }
    Ok(())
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
    backend.require_component_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    let shader_compiler = if backend == Backend::Vulkan {
        Some(gs_vulkan::compiler_source(ctx, cancel)?)
    } else {
        None
    };
    let prepared = gs_source::prepare(ctx, archive, cancel)?;
    let (resources, metal_files, vulkan_files) = match backend {
        Backend::Metal => {
            let (path, files) = gs_metal::prepare(ctx)?;
            (path, files, BTreeMap::new())
        }
        Backend::Vulkan => {
            let (path, files) = gs_vulkan::prepare(ctx, &prepared.source)?;
            (path, BTreeMap::new(), files)
        }
        Backend::Wgpu => (
            gs_wgpu::prepare_resources(ctx, &prepared.source)?,
            BTreeMap::new(),
            BTreeMap::new(),
        ),
        Backend::Direct3d12 => unreachable!("Builder guard precedes resource selection"),
    };
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let packages = if backend == Backend::Vulkan {
        &pins.linux_build_dependency
    } else {
        &pins.build_dependency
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
        "tests/vulkan.cpp",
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
    let metal_init_source_hash = sha256(
        &prepared
            .active_source
            .join(crate::source_patch::GS_METAL_INIT_PATH),
    )?;
    inputs.insert(
        "patches/pcsx2-gs-metal-init.toml".into(),
        sha256(&ctx.project.join("patches/pcsx2-gs-metal-init.toml"))?,
    );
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
    let input_revision = identify::hex(&identify::sha256(&serde_json::to_vec(&inputs)?));
    let revision = identify::hex(&identify::sha256(&identity));
    let parent = gs_source::cache_base(ctx)?.join("component");
    gs_source::private_directory(&parent)?;
    let directory = parent.join(revision);
    gs_source::private_directory(&directory)?;
    no_links(&directory)?;
    let lock = directory.join("build.lock");
    gs_source::regular_or_absent(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Another GS component build is active");
    let log = directory.join("build.log");
    gs_source::private_mutable_file(&log)?;
    let build = directory.join("build");
    gs_source::private_directory(&build)?;
    let mut configure = gs_source::command(ctx, &directory, "cmake")?;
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
        ])
        .arg(format!(
            "-DPS2_RELOADED_PCSX2_SOURCE={}",
            prepared.active_source.display()
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_HELPERS={}",
            prepared.helpers.display()
        ))
        .arg(format!(
            "-DPS2_RELOADED_GS_FRONTEND_SOURCE={}",
            prepared.frontend.display()
        ))
        .arg(format!("-DPS2_RELOADED_GS_FRONTEND_SHA256={frontend_hash}"))
        .arg(format!(
            "-DPS2_RELOADED_GS_FRONTEND_INCLUDE={}",
            prepared.include_root.display()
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
            resources.display()
        ))
        .arg(format!("-DPS2_RELOADED_WGPU_ROOT={}", wgpu.display()));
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
            compiler.source.display()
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
    verify_inputs(ctx, &inputs)?;
    ensure!(
        run_logged(&mut configure, &log, Some(Duration::from_secs(90)), cancel)?.success(),
        "GS configuration failed; see {}",
        log.display()
    );
    verify_inputs(ctx, &inputs)?;
    let mut compile = gs_source::command(ctx, &directory, "cmake")?;
    compile.arg("--build").arg(&build).args(["--parallel", "2"]);
    ensure!(
        run_logged(&mut compile, &log, Some(Duration::from_secs(600)), cancel)?.success(),
        "GS build failed; see {}",
        log.display()
    );
    gs_source::verify_prepared(&prepared.source, cancel)?;
    if let Some(expected) = &shader_compiler {
        ensure!(
            gs_vulkan::compiler_source(ctx, cancel)? == *expected,
            "Shaderc source changed during build"
        );
    }
    verify_inputs(ctx, &inputs)?;
    for (name, hash) in metal_files.iter().chain(vulkan_files.iter()) {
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
    let checks = build.join(if backend == Backend::Vulkan {
        "adapter/ps2_reloaded_gs_vulkan_checks"
    } else if backend == Backend::Metal {
        "adapter/ps2_reloaded_gs_native_checks"
    } else {
        "adapter/ps2_reloaded_gs_wgpu_checks"
    });
    let aot_checks = if backend != Backend::Wgpu {
        checks.clone()
    } else {
        build.join("adapter/ps2_reloaded_gs_aot_checks")
    };
    let state_checks_sha256 = if backend != Backend::Wgpu {
        let executable = build.join("adapter/ps2_reloaded_gs_state_checks");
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
        "libps2_reloaded_gs_core.a",
        "adapter/libps2_reloaded_gs_aot.a",
        "fmt/libfmt.a",
        "cpuinfo/libcpuinfo.a",
        "lzma/libpcsx2-lzma.a",
    ];
    if std::env::consts::ARCH == "aarch64" {
        archive_names.push("vixl/libvixl.a");
    }
    if backend == Backend::Wgpu {
        archive_names.push("adapter/libps2_reloaded_gs_wgpu.a");
    }
    for name in archive_names {
        archives.insert(name, sha256(&build.join(name))?);
    }
    let auxiliary_libraries = if backend == Backend::Vulkan {
        BTreeMap::from([(
            "libshaderc_shared.so.1",
            sha256(&build.join("libshaderc_shared.so.1"))?,
        )])
    } else {
        BTreeMap::new()
    };
    let origin = directory.join("origin.json");
    gs_source::regular_or_absent(&origin)?;
    fsx::write_atomic(
        &origin,
        serde_json::to_vec_pretty(&serde_json::json!({
            "format":1,"state":"component_build_complete; not_executed","source_files_changed":0,"active_source_overrides":8,
        "host_os":std::env::consts::OS,"host_arch":std::env::consts::ARCH,"backend":backend,"inputs":inputs,"input_revision":input_revision,
        "resource_directory":resources,"metal_resource_files":metal_files,"vulkan_resource_files":vulkan_files,"auxiliary_library_sha256":auxiliary_libraries,"shader_compiler_source":shader_compiler,
            "developer_packages":packages,"linked_library_sha256":libraries,
            "GS_helpers_sha256":helper_hash,"wgpu_files":expected,
            "GS_frontend_source":prepared.frontend,"GS_frontend_sha256":frontend_hash,
            "GS_cache_header_sha256":cache_header_hash,"GS_primitive_header_sha256":primitive_header_hash,"GS_frame_history_header_sha256":frame_history_header_hash,"GS_readback_source_sha256":readback_source_hash,"GS_upload_history_source_sha256":upload_history_source_hash,"GS_metal_init_source_sha256":metal_init_source_hash,"GS_vulkan_feedback_source_sha256":vulkan_feedback_source_hash,"active_tree_sha256":prepared.active_tree_sha256,
            "GS_library_sha256":sha256(&build.join("libps2_reloaded_gs_core.a"))?,
            "checks_sha256":sha256(&checks)?,
            "aot_checks_sha256":sha256(&aot_checks)?,
            "native_state_checks_sha256":state_checks_sha256,
            "targets_export_sha256":sha256(&targets)?,"archive_sha256":archives,
            "aot_library_sha256":sha256(&build.join("adapter/libps2_reloaded_gs_aot.a"))?
        }))?,
    )?;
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
        assert!(no_links(&output).is_err());
        assert_eq!(fs::read_to_string(&original)?, "protected bytes");
        fs::remove_dir_all(root)?;
        Ok(())
    }
}
