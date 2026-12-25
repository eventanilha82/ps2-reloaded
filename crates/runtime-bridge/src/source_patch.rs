//! Exact-preimage runtime/host adaptations; never write into the checkout.
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify};
use serde::Deserialize;
use std::{collections::BTreeSet, fs, path::Path};

#[derive(Deserialize)]
struct Patches {
    files: Vec<SourcePatch>,
}

#[derive(Deserialize)]
struct SourcePatch {
    path: String,
    #[serde(default)]
    output: Option<String>,
    before_sha256: String,
    after_sha256: String,
    edits: Vec<Edit>,
}

#[derive(Deserialize)]
struct Edit {
    before: String,
    after: String,
}

pub(crate) const VU_EFU_RUNTIME_PATCH: &str =
    include_str!("../../../patches/ps2-web-recomp-vu-efu.toml");
pub(crate) const EE_CODEGEN_PATCH: &str =
    include_str!("../../../patches/ps2-web-recomp-fpu-codegen.toml");
pub(crate) const VU_CODEGEN_PATCH: &str =
    include_str!("../../../patches/ps2-web-recomp-vu-codegen.toml");

pub(crate) const GS_FRONTEND_PATCH: &str = include_str!("../../../patches/pcsx2-gs-rta-clear.toml");
pub(crate) const GS_FRONTEND_PATH: &str = "pcsx2/GS/Renderers/HW/GSRendererHW.cpp";
pub(crate) const GS_CACHE_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-target-history.toml");
pub(crate) const GS_CACHE_HEADER: &str = "GS/Renderers/HW/GSTextureCache.h";
pub(crate) const GS_PRIMITIVE_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-primitive-state.toml");
pub(crate) const GS_PRIMITIVE_HEADER: &str = "GS/GSState.h";
pub(crate) const GS_FRAME_HISTORY_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-frame-history.toml");
pub(crate) const GS_FRAME_HISTORY_HEADER: &str = "GS/Renderers/Common/GSRenderer.h";
pub(crate) const GS_READBACK_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-readback-center.toml");
pub(crate) const GS_READBACK_PATH: &str = "pcsx2/GS/Renderers/HW/GSTextureCache.cpp";

pub(crate) const GS_UPLOAD_HISTORY_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-upload-history.toml");
pub(crate) const GS_UPLOAD_HISTORY_PATH: &str = "pcsx2/GS/GSState.cpp";

pub(crate) const GS_METAL_INIT_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-metal-init.toml");
pub(crate) const GS_METAL_INIT_PATH: &str = "pcsx2/GS/Renderers/Metal/GSDeviceMTL.mm";
pub(crate) const GS_METAL_PROFILE_PATCH: &str =
    include_str!("../../../patches/pcsx2-metal-pipeline-profile.toml");
pub(crate) const GS_METAL_PROFILE_HEADER: &str = "pcsx2/GS/Renderers/Metal/GSDeviceMTL.h";
pub(crate) const GS_METAL_ALPHA_DEPTH_PATCH: &str =
    include_str!("../../../patches/pcsx2-metal-alpha-depth.toml");

pub(crate) const GS_VULKAN_FEEDBACK_PATCH: &str =
    include_str!("../../../patches/pcsx2-gs-vulkan-feedback.toml");
pub(crate) const GS_VULKAN_FEEDBACK_PATH: &str = "pcsx2/GS/Renderers/Vulkan/GSDeviceVK.cpp";

pub(crate) fn gs_vulkan_feedback_source(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_VULKAN_FEEDBACK_PATCH)?;
    ensure!(
        patches.files.len() == 1,
        "Unknown GS Vulkan-feedback adaptation"
    );
    let patch = &patches.files[0];
    ensure!(
        patch.path == GS_VULKAN_FEEDBACK_PATH && patch.output.is_none(),
        "Unknown GS Vulkan-feedback source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

pub(crate) fn gs_metal_init_source(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_METAL_INIT_PATCH)?;
    ensure!(patches.files.len() == 1, "Unknown GS Metal-init adaptation");
    let patch = &patches.files[0];
    ensure!(
        patch.path == GS_METAL_INIT_PATH && patch.output.is_none(),
        "Unknown GS Metal-init source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

pub(crate) fn gs_metal_sources(source: &Path) -> Result<(String, Option<String>)> {
    let device = gs_metal_init_source(source)?;
    if !cfg!(target_os = "macos") {
        return Ok((device, None));
    }

    let patches: Patches = toml::from_str(GS_METAL_PROFILE_PATCH)?;
    let [implementation, header] = patches.files.as_slice() else {
        anyhow::bail!("Unknown GS Metal pipeline profile adaptation");
    };
    ensure!(
        implementation.path == GS_METAL_INIT_PATH
            && header.path == GS_METAL_PROFILE_HEADER
            && implementation.output.is_none()
            && header.output.is_none(),
        "Unknown GS Metal pipeline profile sources"
    );
    let depth: Patches = toml::from_str(GS_METAL_ALPHA_DEPTH_PATCH)?;
    let [depth] = depth.files.as_slice() else {
        anyhow::bail!("Unknown GS Metal alpha-depth adaptation");
    };
    ensure!(
        depth.path == GS_METAL_INIT_PATH && depth.output.is_none(),
        "Unknown GS Metal alpha-depth source"
    );
    Ok((
        apply(&apply(&device, implementation)?, depth)?,
        Some(apply(
            &fs::read_to_string(source.join(&header.path))?,
            header,
        )?),
    ))
}

pub(crate) fn gs_upload_history_source(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_UPLOAD_HISTORY_PATCH)?;
    ensure!(
        patches.files.len() == 1,
        "Unknown GS upload-history adaptation"
    );
    let patch = &patches.files[0];
    ensure!(
        patch.path == GS_UPLOAD_HISTORY_PATH && patch.output.is_none(),
        "Unknown GS upload-history source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

pub(crate) fn gs_readback_source(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_READBACK_PATCH)?;
    ensure!(patches.files.len() == 1, "Unknown GS readback adaptation");
    let patch = &patches.files[0];
    ensure!(
        patch.path == GS_READBACK_PATH && patch.output.is_none(),
        "Unknown GS readback source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

pub(crate) fn gs_frame_history_header(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_FRAME_HISTORY_PATCH)?;
    ensure!(
        patches.files.len() == 1,
        "Unknown GS frame-history adaptation"
    );
    let patch = &patches.files[0];
    ensure!(
        patch.path == format!("pcsx2/{GS_FRAME_HISTORY_HEADER}") && patch.output.is_none(),
        "Unknown GS frame-history source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

pub(crate) fn gs_primitive_header(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_PRIMITIVE_PATCH)?;
    ensure!(patches.files.len() == 1, "Unknown GS primitive adaptation");
    let patch = &patches.files[0];
    ensure!(
        patch.path == format!("pcsx2/{GS_PRIMITIVE_HEADER}") && patch.output.is_none(),
        "Unknown GS primitive source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

/// Derive one audited frontend source, without writing to the upstream tree.
pub(crate) fn gs_frontend(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_FRONTEND_PATCH)?;
    ensure!(patches.files.len() == 1, "Unknown GS frontend adaptation");
    let patch = &patches.files[0];
    ensure!(
        patch.path == GS_FRONTEND_PATH && patch.output.is_none(),
        "Unknown GS frontend source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

pub(crate) fn gs_cache_header(source: &Path) -> Result<String> {
    let patches: Patches = toml::from_str(GS_CACHE_PATCH)?;
    ensure!(patches.files.len() == 1, "Unknown GS cache adaptation");
    let patch = &patches.files[0];
    ensure!(
        patch.path == format!("pcsx2/{GS_CACHE_HEADER}") && patch.output.is_none(),
        "Unknown GS cache source"
    );
    apply(&fs::read_to_string(source.join(&patch.path))?, patch)
}

fn patches() -> Result<Vec<SourcePatch>> {
    let mut files = Vec::new();
    for text in [
        include_str!("../../../patches/ps2-web-recomp-aa1.toml"),
        include_str!("../../../patches/ps2-web-recomp-macos-queue.toml"),
        include_str!("../../../patches/ps2-web-recomp-render-owner.toml"),
        include_str!("../../../patches/ps2-web-recomp-display.toml"),
        include_str!("../../../patches/ps2-web-recomp-presentation.toml"),
    ] {
        files.extend(toml::from_str::<Patches>(text)?.files);
    }
    Ok(files)
}

fn header_patches() -> Result<Patches> {
    Ok(toml::from_str(include_str!(
        "../../../patches/ps2-web-recomp-fpu-arithmetic.toml"
    ))?)
}

/// Verify the effective arithmetic call sites after compilation as well as the
/// numerical component itself. A correct unused object is not a valid upgrade.
pub(crate) fn verify_headers(upstream: &Path, include: &Path) -> Result<()> {
    let patches = header_patches()?;
    let mut expected = std::collections::BTreeMap::new();
    crate::native_inputs::collect(upstream, upstream, &mut expected)?;
    for patch in patches.files {
        ensure!(
            crate::sha256(&include.join("ps2").join(&patch.path))? == patch.after_sha256,
            "Staged runtime header changed during build: {}",
            patch.path
        );
        expected.insert(format!("ps2/{}", patch.path), patch.after_sha256);
    }
    expected.insert(
        "ps2/ee_rsqrt.hpp".into(),
        identify::hex(&identify::sha256(crate::ee_fpu::INTERFACE.as_bytes())),
    );
    let mut actual = std::collections::BTreeMap::new();
    crate::native_inputs::collect(include, include, &mut actual)?;
    ensure!(
        actual == expected,
        "Staged runtime header inventory differs from its pinned sources"
    );
    Ok(())
}

pub(crate) fn verify_vu_efu(source: &Path) -> Result<()> {
    for patch in toml::from_str::<Patches>(VU_EFU_RUNTIME_PATCH)?.files {
        ensure!(
            crate::sha256(&source.join(&patch.path))? == patch.after_sha256,
            "Staged VU interpreter changed during build: {}",
            patch.path
        );
    }
    Ok(())
}

fn apply(source: &str, patch: &SourcePatch) -> Result<String> {
    ensure!(
        identify::hex(&identify::sha256(source.as_bytes())) == patch.before_sha256,
        "Runtime source {} differs from its audited preimage; re-audit upstream",
        patch.path
    );
    let mut output = source.to_owned();
    for edit in &patch.edits {
        ensure!(
            output.matches(&edit.before).count() == 1,
            "Runtime patch preimage is not unique"
        );
        output = output.replacen(&edit.before, &edit.after, 1);
    }
    ensure!(
        identify::hex(&identify::sha256(output.as_bytes())) == patch.after_sha256,
        "Runtime patch result differs from the audited source"
    );
    Ok(output)
}

/// Apply the opt-in GS transport seam only after the ordinary adaptations.
/// Validate the complete batch before replacing any file in this private tree.
pub(crate) fn stage_gs_hardware(stage: &Path) -> Result<()> {
    stage_gs_hardware_for(stage, cfg!(windows))
}
fn stage_gs_hardware_for(stage: &Path, windows: bool) -> Result<()> {
    let patches: Patches = toml::from_str(include_str!(
        "../../../patches/ps2-web-recomp-gs-hardware.toml"
    ))?;
    let mut changed = Vec::new();
    for patch in patches.files {
        ensure!(
            patch.output.is_none()
                && Path::new(&patch.path)
                    .components()
                    .all(|part| matches!(part, std::path::Component::Normal(_))),
            "GS host adaptation paths must stay inside their private stage"
        );
        let path = stage.join(&patch.path);
        let mut parent = path.parent().context("GS adaptation has no parent")?;
        loop {
            let meta = fs::symlink_metadata(parent)?;
            ensure!(
                meta.is_dir() && !meta.is_symlink(),
                "GS host stage parent must be private"
            );
            if parent == stage {
                break;
            }
            parent = parent.parent().context("GS adaptation escaped its stage")?;
            ensure!(parent.starts_with(stage), "GS adaptation escaped its stage");
        }
        changed.push((path.clone(), apply(&fs::read_to_string(&path)?, &patch)?));
    }
    if windows {
        let windows: Patches = toml::from_str(include_str!(
            "../../../patches/ps2-web-recomp-windows-host.toml"
        ))?;
        for patch in windows.files {
            let path = stage.join("host").join(&patch.path);
            let (_, text) = changed
                .iter_mut()
                .find(|(name, _)| *name == path)
                .context("Windows host adaptation requires the staged native GS boundary")?;
            *text = apply(text, &patch)?;
        }
    }
    for (path, text) in changed {
        #[cfg(windows)]
        crate::gs_source::private_mutable_file(&path)?;
        fsx::write_atomic(&path, text)?;
    }
    Ok(())
}

#[cfg(unix)]
fn private_directory(source: &Path, destination: &Path) -> Result<()> {
    if let Ok(meta) = fs::symlink_metadata(destination) {
        if meta.is_symlink() {
            ensure!(
                destination.canonicalize()? == source.canonicalize()?,
                "Unexpected GS staging symlink"
            );
            fs::remove_file(destination)?;
        } else {
            ensure!(meta.is_dir(), "GS staging path must be a directory");
        }
    }
    fs::create_dir_all(destination)?;
    for entry in fs::read_dir(source)? {
        let entry = entry?;
        let target = destination.join(entry.file_name());
        if fs::symlink_metadata(&target).is_err() {
            std::os::unix::fs::symlink(entry.path(), target)?;
        }
    }
    Ok(())
}

// Owned Windows copies preserve earlier adapted files while filling missing children.
#[cfg(windows)]
fn private_directory(source: &Path, destination: &Path) -> Result<()> {
    crate::gs_source::private_directory(destination)?;
    ensure!(
        source.canonicalize()? != destination.canonicalize()?,
        "Staging must not write into the original source"
    );
    for entry in fs::read_dir(source)? {
        let entry = entry?;
        let kind = entry.file_type()?;
        ensure!(
            !kind.is_symlink(),
            "Original staging source must not contain links"
        );
        let target = destination.join(entry.file_name());
        if kind.is_dir() {
            private_directory(&entry.path(), &target)?;
        } else {
            ensure!(kind.is_file(), "Unsupported staging source type");
            crate::gs_source::private_mutable_file(&target)?;
            if !target.exists() {
                fsx::write_atomic(&target, fs::read(entry.path())?)?;
            }
        }
    }
    crate::gs_source::private_tree(destination)
}
#[cfg(windows)]
pub(crate) fn copy_owned(source: &Path, destination: &Path) -> Result<()> {
    let metadata = fs::symlink_metadata(source)?;
    ensure!(
        !metadata.is_symlink(),
        "Original staging source must not be a link"
    );
    if metadata.is_dir() {
        private_directory(source, destination)
    } else {
        ensure!(metadata.is_file(), "Unsupported staging source type");
        crate::gs_source::private_mutable_file(destination)?;
        fsx::write_atomic(destination, fs::read(source)?)?;
        Ok(())
    }
}

#[cfg(any(unix, windows))]
fn stage_files(
    upstream: &Path,
    destination: &Path,
    patches: &[SourcePatch],
    private_subdirs: &[&str],
    followups: &[&str],
) -> Result<()> {
    // Validate every preimage before changing the private staging tree.
    let mut changed = Vec::new();
    let explicit_outputs: BTreeSet<&str> = patches
        .iter()
        .map(|p| p.output.as_deref().unwrap_or(&p.path))
        .collect();
    for patch in patches {
        let source = fs::read_to_string(upstream.join(&patch.path))
            .with_context(|| format!("Reading GS patch source {}", patch.path))?;
        let result = apply(&source, patch)?;
        let output = patch.output.as_deref().unwrap_or(&patch.path);
        if output != patch.path && !explicit_outputs.contains(patch.path.as_str()) {
            // A dedicated AA1 shader keeps ordinary scene shading identical
            // to upstream; also restores stages made by the first prototype.
            changed.push((destination.join(&patch.path), source));
        }
        changed.push((destination.join(output), result));
    }
    for recipe in followups {
        // Resolve every layer before writing so a warm relink preserves
        // timestamps for already-current source files.
        let patches: Patches = toml::from_str(recipe)?;
        for patch in patches.files {
            ensure!(
                patch.output.is_none(),
                "A follow-up may only edit a staged source"
            );
            let path = destination.join(&patch.path);
            let (_, text) = changed
                .iter_mut()
                .rfind(|(name, _)| *name == path)
                .with_context(|| format!("No staged preimage for {}", patch.path))?;
            *text = apply(text, &patch)?;
        }
    }
    private_directory(upstream, destination)?;
    for subdir in private_subdirs {
        private_directory(&upstream.join(subdir), &destination.join(subdir))?;
    }
    for (path, text) in changed {
        #[cfg(windows)]
        crate::gs_source::private_mutable_file(&path)?;
        if fs::read_to_string(&path).ok().as_deref() != Some(&text) {
            // Atomic rename replaces the staging symlink itself.
            fsx::write_atomic(&path, text)?;
        }
    }
    Ok(())
}

#[cfg(any(unix, windows))]
pub(crate) fn stage(upstream: &Path, destination: &Path, compute: bool) -> Result<()> {
    let compute_patch = compute.then_some(include_str!(
        "../../../patches/ps2-web-recomp-compute-stop.toml"
    ));
    stage_files(
        upstream,
        destination,
        &patches()?,
        &["gpu"],
        compute_patch.as_slice(),
    )?;
    write_helper(
        &destination.join("aa1_geometry.hpp"),
        include_str!("../../../native/aa1_geometry.hpp"),
    )?;
    write_helper(
        &destination.join("gpu/presentation_state.hpp"),
        include_str!("../../../native/presentation_state.hpp"),
    )?;
    write_helper(
        &destination.join("gpu/gpu_scale.hpp"),
        include_str!("../../../native/gpu_scale.hpp"),
    )?;
    write_helper(
        &destination.join("gpu/vram_pages.hpp"),
        include_str!("../../../native/vram_pages.hpp"),
    )
}

#[cfg(any(unix, windows))]
pub(crate) fn stage_host(upstream: &Path, destination: &Path) -> Result<()> {
    let patches: Patches =
        toml::from_str(include_str!("../../../patches/ps2-web-recomp-host.toml"))?;
    stage_files(upstream, destination, &patches.files, &[], &[])?;
    write_helper(
        &destination.join("audio_output.hpp"),
        include_str!("../../../native/audio_output.hpp"),
    )?;
    write_helper(
        &destination.join("render_handoff.hpp"),
        include_str!("../../../native/render_handoff.hpp"),
    )?;
    write_helper(
        &destination.join("macos_autorelease.hpp"),
        include_str!("../../../native/macos_autorelease.hpp"),
    )?;
    write_helper(
        &destination.join("presentation_state.hpp"),
        include_str!("../../../native/presentation_state.hpp"),
    )?;
    write_helper(
        &destination.join("macos_window.hpp"),
        include_str!("../../../native/macos_window.hpp"),
    )?;
    write_helper(
        &destination.join("macos_window.mm"),
        include_str!("../../../native/macos_window.mm"),
    )
}

#[cfg(any(unix, windows))]
fn write_helper(path: &Path, text: &str) -> Result<()> {
    #[cfg(windows)]
    crate::gs_source::private_mutable_file(path)?;
    if fs::read_to_string(path).ok().as_deref() != Some(text) {
        fsx::write_atomic(path, text)?;
    }
    Ok(())
}

#[cfg(any(unix, windows))]
pub(crate) fn stage_iop(upstream: &Path, destination: &Path) -> Result<()> {
    let mut patches = Vec::new();
    for text in [
        include_str!("../../../patches/ps2-web-recomp-spu2-wide.toml"),
        include_str!("../../../patches/ps2-web-recomp-card-io.toml"),
        include_str!("../../../patches/ps2-web-recomp-rtc.toml"),
        include_str!("../../../patches/ps2-web-recomp-iop-dma-irq.toml"),
    ] {
        patches.extend(toml::from_str::<Patches>(text)?.files);
    }
    stage_files(upstream, destination, &patches, &[], &[])?;
    write_helper(
        &destination.join("card_storage.hpp"),
        include_str!("../../../native/card_storage.hpp"),
    )
}

#[cfg(any(unix, windows))]
pub(crate) fn stage_runtime(upstream: &Path, destination: &Path, compute: bool) -> Result<()> {
    let mut patches = Vec::new();
    for text in [
        include_str!("../../../patches/ps2-web-recomp-system.toml"),
        include_str!("../../../patches/ps2-web-recomp-fpu-control.toml"),
        include_str!("../../../patches/ps2-web-recomp-vif.toml"),
        include_str!("../../../patches/ps2-web-recomp-video-timing.toml"),
        include_str!("../../../patches/ps2-web-recomp-thread-state.toml"),
        include_str!("../../../patches/ps2-web-recomp-ipu-dma.toml"),
        include_str!("../../../patches/ps2-web-recomp-ipu-fifo.toml"),
        VU_EFU_RUNTIME_PATCH,
    ] {
        patches.extend(toml::from_str::<Patches>(text)?.files);
    }
    let mut followups = vec![
        include_str!("../../../patches/ps2-web-recomp-vif-tag.toml"),
        include_str!("../../../patches/ps2-web-recomp-dmac-chcr.toml"),
        include_str!("../../../patches/ps2-web-recomp-dmac-mfifo.toml"),
    ];
    if compute {
        followups.push(include_str!(
            "../../../patches/ps2-web-recomp-compute-system.toml"
        ));
    }
    stage_files(upstream, destination, &patches, &["ipu"], &followups)?;
    write_helper(
        &destination.join("state_format.hpp"),
        include_str!("../../../native/state_format.hpp"),
    )
}

#[cfg(any(unix, windows))]
pub(crate) fn stage_headers(upstream: &Path, destination: &Path) -> Result<()> {
    let patches = header_patches()?;
    // Older build stages link the whole include directory. Validate first,
    // then detach both include/ and ps2/ before writing any header.
    for patch in &patches.files {
        apply(
            &fs::read_to_string(upstream.join("ps2").join(&patch.path))?,
            patch,
        )?;
    }
    private_directory(upstream, destination)?;
    stage_files(
        &upstream.join("ps2"),
        &destination.join("ps2"),
        &patches.files,
        &[],
        &[],
    )?;
    write_helper(
        &destination.join("ps2/ee_rsqrt.hpp"),
        crate::ee_fpu::INTERFACE,
    )
}

#[cfg(any(unix, windows))]
fn tool_patches() -> Result<Vec<SourcePatch>> {
    let mut files = toml::from_str::<Patches>(EE_CODEGEN_PATCH)?.files;
    files.extend(toml::from_str::<Patches>(VU_CODEGEN_PATCH)?.files);
    Ok(files)
}

#[cfg(unix)]
pub(crate) fn stage_tools(upstream: &Path, destination: &Path) -> Result<()> {
    if let Ok(meta) = fs::symlink_metadata(destination) {
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "Tool source root must be a private directory"
        );
    }
    let source_root = upstream.canonicalize()?;
    let upstream = source_root.as_path();
    let patches = tool_patches()?;
    for patch in &patches {
        apply(
            &fs::read_to_string(upstream.join("recomp").join(&patch.path))?,
            patch,
        )?;
    }
    fs::create_dir_all(destination)?;
    for part in ["runtime", "cmake"] {
        let target = destination.join(part);
        let source = upstream.join(part);
        if fs::symlink_metadata(&target).is_ok() {
            ensure!(
                target.canonicalize()? == source.canonicalize()?,
                "Unexpected tool source link"
            );
        } else {
            std::os::unix::fs::symlink(&source, target)?;
        }
    }
    write_helper(
        &destination.join("CMakeLists.txt"),
        &fs::read_to_string(upstream.join("CMakeLists.txt"))?,
    )?;
    stage_files(
        &upstream.join("recomp"),
        &destination.join("recomp"),
        &patches,
        &[],
        &[],
    )
}

#[cfg(windows)]
pub(crate) fn stage_tools(upstream: &Path, destination: &Path) -> Result<()> {
    use crate::gs_source;
    use std::{collections::BTreeMap, sync::atomic::AtomicBool};
    let mut files = BTreeMap::new();
    files.insert(
        "CMakeLists.txt".to_owned(),
        fs::read(upstream.join("CMakeLists.txt"))?,
    );
    for part in ["cmake", "recomp", "runtime"] {
        let root = upstream.join(part);
        let tree = gs_source::fingerprint(&root, 2048, 64 * 1024 * 1024, &AtomicBool::new(false))?;
        for name in tree.rows.keys() {
            files.insert(format!("{part}/{name}"), fs::read(root.join(name))?);
        }
    }
    for patch in &tool_patches()? {
        ensure!(
            patch.output.is_none(),
            "Unexpected generator adaptation output"
        );
        let name = format!("recomp/{}", patch.path);
        let source = std::str::from_utf8(
            files
                .get(&name)
                .context("Missing original generator source")?,
        )?;
        let adapted = apply(source, patch)?;
        files.insert(name, adapted.into_bytes());
    }
    gs_source::private_directory(destination)?;
    for (name, bytes) in &files {
        let path = destination.join(name);
        let mut parent = destination.to_owned();
        for component in Path::new(name).parent().unwrap().components() {
            ensure!(
                matches!(component, std::path::Component::Normal(_)),
                "Invalid tool staging path"
            );
            parent.push(component);
            gs_source::private_directory(&parent)?;
        }
        gs_source::private_mutable_file(&path)?;
        if fs::read(&path).ok().as_deref() != Some(bytes.as_slice()) {
            fsx::write_atomic(&path, bytes)?;
        }
    }
    let actual = gs_source::fingerprint(
        destination,
        8192,
        256 * 1024 * 1024,
        &AtomicBool::new(false),
    )?;
    let expected: std::collections::BTreeMap<_, _> = files
        .into_iter()
        .map(|(name, bytes)| (name, identify::hex(&identify::sha256(&bytes))))
        .collect();
    ensure!(
        actual.rows == expected,
        "Native generator stage differs from its original/adapted sources"
    );
    Ok(())
}

#[cfg(not(any(unix, windows)))]
pub(crate) fn stage_tools(_upstream: &Path, _destination: &Path) -> Result<()> {
    anyhow::bail!("Native tool staging is unavailable for this host")
}

#[cfg(not(any(unix, windows)))]
pub(crate) fn stage_headers(_upstream: &Path, _destination: &Path) -> Result<()> {
    anyhow::bail!("Native header staging requires the pending Windows adapter")
}

#[cfg(not(any(unix, windows)))]
pub(crate) fn stage(_upstream: &Path, _destination: &Path, _compute: bool) -> Result<()> {
    anyhow::bail!("Native GS staging requires the pending Windows adapter")
}

#[cfg(not(any(unix, windows)))]
pub(crate) fn stage_host(_upstream: &Path, _destination: &Path) -> Result<()> {
    anyhow::bail!("Native host staging requires the pending Windows adapter")
}

#[cfg(not(any(unix, windows)))]
pub(crate) fn stage_iop(_upstream: &Path, _destination: &Path) -> Result<()> {
    anyhow::bail!("Native IOP staging requires the pending Windows adapter")
}

#[cfg(not(any(unix, windows)))]
pub(crate) fn stage_runtime(_upstream: &Path, _destination: &Path, _compute: bool) -> Result<()> {
    anyhow::bail!("Native runtime staging requires the pending Windows adapter")
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    #[test]
    fn pinned_sources_are_required_and_patched_exactly() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let mut sources = vec![("gs", patches().unwrap())];
        for (directory, spec) in [
            (
                "iop",
                include_str!("../../../patches/ps2-web-recomp-card-io.toml"),
            ),
            (
                "iop",
                include_str!("../../../patches/ps2-web-recomp-rtc.toml"),
            ),
            (
                "iop",
                include_str!("../../../patches/ps2-web-recomp-iop-dma-irq.toml"),
            ),
            (
                "",
                include_str!("../../../patches/ps2-web-recomp-system.toml"),
            ),
            (
                "",
                include_str!("../../../patches/ps2-web-recomp-fpu-control.toml"),
            ),
            ("", include_str!("../../../patches/ps2-web-recomp-vif.toml")),
            (
                "",
                include_str!("../../../patches/ps2-web-recomp-thread-state.toml"),
            ),
            (
                "",
                include_str!("../../../patches/ps2-web-recomp-video-timing.toml"),
            ),
            (
                "",
                include_str!("../../../patches/ps2-web-recomp-ipu-dma.toml"),
            ),
            (
                "",
                include_str!("../../../patches/ps2-web-recomp-ipu-fifo.toml"),
            ),
            ("", VU_EFU_RUNTIME_PATCH),
            (
                "../include/ps2",
                include_str!("../../../patches/ps2-web-recomp-fpu-arithmetic.toml"),
            ),
            ("../../recomp", EE_CODEGEN_PATCH),
            ("../../recomp", VU_CODEGEN_PATCH),
        ] {
            sources.push((directory, toml::from_str::<Patches>(spec).unwrap().files));
        }
        for (directory, patches) in sources {
            for patch in patches {
                let source = fs::read_to_string(
                    root.join("third_party/ps2-web-recomp/runtime/src")
                        .join(directory)
                        .join(&patch.path),
                )
                .unwrap();
                let result = apply(&source, &patch).unwrap();
                if patch.before_sha256 != patch.after_sha256 {
                    assert!(
                        apply(&result, &patch).is_err(),
                        "Already-patched source must not be patched again"
                    );
                } else {
                    assert_eq!(result, source, "Identity entries restore pinned originals");
                }
                assert!(
                    apply(&(source + "\n"), &patch).is_err(),
                    "Unknown source must be refused"
                );
            }
        }
    }

    #[cfg(unix)]
    #[test]
    fn tool_staging_canonicalizes_shared_sources_and_checks_preimages() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("tool-staging-{stamp}"));
        let source = work.join("source");
        let alias = work.join("source-link");
        let destination = work.join("staged");
        for part in ["runtime", "cmake", "recomp"] {
            fs::create_dir_all(source.join(part)).unwrap();
        }
        for file in [
            "CMakeLists.txt",
            "recomp/codegen.cpp",
            "recomp/vurecomp.cpp",
        ] {
            fs::copy(
                root.join("third_party/ps2-web-recomp").join(file),
                source.join(file),
            )
            .unwrap();
        }
        std::os::unix::fs::symlink(&source, &alias).unwrap();
        let original = fs::read_to_string(source.join("recomp/codegen.cpp")).unwrap();
        fs::write(source.join("recomp/codegen.cpp"), original.clone() + "\n").unwrap();
        assert!(stage_tools(&alias, &destination).is_err());
        assert!(!destination.exists());
        fs::write(source.join("recomp/codegen.cpp"), &original).unwrap();
        stage_tools(&alias, &destination).unwrap();
        fs::remove_file(&alias).unwrap();
        assert_eq!(
            destination.join("runtime").canonicalize().unwrap(),
            source.join("runtime").canonicalize().unwrap()
        );
        assert_eq!(
            fs::read_to_string(source.join("recomp/codegen.cpp")).unwrap(),
            original
        );
        let changed = fs::read_to_string(destination.join("recomp/codegen.cpp")).unwrap();
        assert_ne!(changed, original);
        assert!(
            !fs::symlink_metadata(destination.join("recomp/codegen.cpp"))
                .unwrap()
                .is_symlink()
        );
        stage_tools(&source, &destination).unwrap();
        assert_eq!(
            fs::read_to_string(destination.join("recomp/codegen.cpp")).unwrap(),
            changed
        );
        fs::remove_dir_all(work).unwrap();
    }

    #[cfg(unix)]
    #[test]
    fn tool_staging_refuses_a_root_link_to_the_source() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("tool-root-link-{stamp}"));
        let source = work.join("source");
        let destination = work.join("staged");
        for part in ["runtime", "cmake", "recomp"] {
            fs::create_dir_all(source.join(part)).unwrap();
        }
        for file in [
            "CMakeLists.txt",
            "recomp/codegen.cpp",
            "recomp/vurecomp.cpp",
        ] {
            fs::copy(
                root.join("third_party/ps2-web-recomp").join(file),
                source.join(file),
            )
            .unwrap();
        }
        let original = fs::read(source.join("recomp/codegen.cpp")).unwrap();
        std::os::unix::fs::symlink(&source, &destination).unwrap();
        let result = stage_tools(&source, &destination);
        let unchanged = fs::read(source.join("recomp/codegen.cpp")).unwrap() == original;
        fs::remove_file(destination).unwrap();
        fs::remove_dir_all(work).unwrap();
        assert!(
            result.is_err() && unchanged,
            "Tool root link must be refused without changing its source"
        );
    }

    #[cfg(unix)]
    #[test]
    fn header_staging_detaches_both_levels_and_preserves_upstream() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("header-staging-{stamp}"));
        let source = work.join("include");
        let destination = work.join("staged-include");
        fs::create_dir_all(source.join("ps2")).unwrap();
        for file in [
            "fpu.hpp",
            "generated.hpp",
            "cpu.hpp",
            "system.hpp",
            "vu_ops.hpp",
        ] {
            fs::copy(
                root.join("third_party/ps2-web-recomp/runtime/include/ps2")
                    .join(file),
                source.join("ps2").join(file),
            )
            .unwrap();
        }
        fs::write(
            source.join("ps2/sentinel.hpp"),
            "unmodified header sentinel",
        )
        .unwrap();
        std::os::unix::fs::symlink(&source, &destination).unwrap();
        let original = fs::read_to_string(source.join("ps2/fpu.hpp")).unwrap();
        let original_cpu = fs::read(source.join("ps2/cpu.hpp")).unwrap();
        fs::write(source.join("ps2/fpu.hpp"), original.clone() + "\n").unwrap();
        assert!(stage_headers(&source, &destination).is_err());
        assert!(fs::symlink_metadata(&destination).unwrap().is_symlink());
        fs::write(source.join("ps2/fpu.hpp"), &original).unwrap();
        stage_headers(&source, &destination).unwrap();
        let staged = fs::read_to_string(destination.join("ps2/fpu.hpp")).unwrap();
        assert_ne!(staged, original);
        assert_eq!(fs::read(source.join("ps2/cpu.hpp")).unwrap(), original_cpu);
        assert!(
            fs::read_to_string(destination.join("ps2/cpu.hpp"))
                .unwrap()
                .contains("facc_overflow")
        );
        assert_eq!(
            fs::read_to_string(source.join("ps2/fpu.hpp")).unwrap(),
            original
        );
        for part in [
            &destination,
            &destination.join("ps2"),
            &destination.join("ps2/fpu.hpp"),
        ] {
            assert!(!fs::symlink_metadata(part).unwrap().is_symlink());
        }
        assert_eq!(
            fs::read_to_string(destination.join("ps2/sentinel.hpp")).unwrap(),
            "unmodified header sentinel"
        );
        stage_headers(&source, &destination).unwrap();
        assert_eq!(
            fs::read_to_string(destination.join("ps2/fpu.hpp")).unwrap(),
            staged
        );
        fs::write(source.join("ps2/fpu.hpp"), original + "\n").unwrap();
        assert!(stage_headers(&source, &destination).is_err());
        assert_eq!(
            fs::read_to_string(destination.join("ps2/fpu.hpp")).unwrap(),
            staged
        );
        fs::remove_dir_all(work).unwrap();
    }

    #[cfg(unix)]
    #[test]
    fn runtime_staging_preserves_substages_and_refuses_unknown_sources() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("card-staging-{stamp}"));
        let source = work.join("source");
        let destination = work.join("staged");
        fs::create_dir_all(source.join("iop")).unwrap();
        fs::create_dir_all(source.join("ipu")).unwrap();
        fs::create_dir_all(&destination).unwrap();
        for file in [
            "system.cpp",
            "kernel.cpp",
            "cop.cpp",
            "vif.cpp",
            "vif.hpp",
            "dmac.cpp",
            "dmac.hpp",
            "ipu/ipu.cpp",
            "vu_micro.cpp",
            "hw.cpp",
            "hw.hpp",
            "iop/spu2.cpp",
            "iop/spu2.hpp",
            "iop/hw.cpp",
            "iop/sio2.cpp",
            "iop/sio2.hpp",
            "iop/cdvd.cpp",
            "iop/cdvdfsv.cpp",
        ] {
            fs::copy(
                root.join("third_party/ps2-web-recomp/runtime/src")
                    .join(file),
                source.join(file),
            )
            .unwrap();
        }
        fs::write(source.join("keep.cpp"), "synthetic upstream sentinel").unwrap();
        fs::write(
            destination.join("keep.cpp"),
            "keep the earlier private adaptation",
        )
        .unwrap();
        stage_iop(&source.join("iop"), &destination.join("iop")).unwrap();
        let card = fs::read_to_string(destination.join("iop/sio2.cpp")).unwrap();
        let original_dmac = fs::read_to_string(source.join("dmac.hpp")).unwrap();
        let original_vif = fs::read_to_string(source.join("vif.cpp")).unwrap();
        let original_ipu = fs::read_to_string(source.join("ipu/ipu.cpp")).unwrap();
        std::os::unix::fs::symlink(source.join("vif.cpp"), destination.join("vif.cpp")).unwrap();
        std::os::unix::fs::symlink(source.join("ipu"), destination.join("ipu")).unwrap();
        // A bad final recipe must not detach an earlier valid symlink.
        let original_kernel = fs::read_to_string(source.join("kernel.cpp")).unwrap();
        fs::write(source.join("kernel.cpp"), original_kernel.clone() + "\n").unwrap();
        assert!(stage_runtime(&source, &destination, false).is_err());
        assert!(
            fs::symlink_metadata(destination.join("vif.cpp"))
                .unwrap()
                .is_symlink()
        );
        assert!(!destination.join("state_format.hpp").exists());
        assert!(
            fs::symlink_metadata(destination.join("ipu"))
                .unwrap()
                .is_symlink()
        );
        fs::write(source.join("kernel.cpp"), original_kernel).unwrap();
        stage_runtime(&source, &destination, false).unwrap();
        let kernel = fs::read_to_string(destination.join("kernel.cpp")).unwrap();
        assert!(kernel.contains("thread_fields(s, next)"));
        assert!(kernel.contains("c.pc |= kUnwind"));
        assert_eq!(
            fs::read_to_string(destination.join("state_format.hpp")).unwrap(),
            include_str!("../../../native/state_format.hpp")
        );
        let system = fs::read_to_string(destination.join("system.cpp")).unwrap();
        let dmac = fs::read_to_string(destination.join("dmac.hpp")).unwrap();
        let vif = fs::read_to_string(destination.join("vif.cpp")).unwrap();
        let ipu = fs::read_to_string(destination.join("ipu/ipu.cpp")).unwrap();
        assert!(dmac.contains("bool vif1_mfifo_payload_waiting();"));
        assert_eq!(
            fs::read_to_string(source.join("dmac.hpp")).unwrap(),
            original_dmac
        );
        assert_ne!(ipu, original_ipu);
        assert_eq!(
            fs::read_to_string(source.join("ipu/ipu.cpp")).unwrap(),
            original_ipu
        );
        assert!(
            !fs::symlink_metadata(destination.join("ipu"))
                .unwrap()
                .is_symlink()
        );
        assert!(
            !fs::symlink_metadata(destination.join("ipu/ipu.cpp"))
                .unwrap()
                .is_symlink()
        );
        assert_ne!(vif, original_vif);
        assert_eq!(
            fs::read_to_string(source.join("vif.cpp")).unwrap(),
            original_vif
        );
        assert!(
            !fs::symlink_metadata(destination.join("vif.cpp"))
                .unwrap()
                .is_symlink()
        );
        assert_eq!(
            fs::read_to_string(destination.join("iop/sio2.cpp")).unwrap(),
            card
        );
        assert_eq!(
            fs::read_to_string(destination.join("keep.cpp")).unwrap(),
            "keep the earlier private adaptation"
        );
        assert_eq!(
            fs::read_to_string(destination.join("iop/card_storage.hpp")).unwrap(),
            include_str!("../../../native/card_storage.hpp")
        );
        assert!(
            !fs::symlink_metadata(destination.join("system.cpp"))
                .unwrap()
                .is_symlink()
        );
        stage_iop(&source.join("iop"), &destination.join("iop")).unwrap();
        stage_runtime(&source, &destination, false).unwrap();
        assert_eq!(
            fs::read_to_string(destination.join("dmac.hpp")).unwrap(),
            dmac
        );
        assert_eq!(
            fs::read_to_string(destination.join("vif.cpp")).unwrap(),
            vif
        );
        assert_eq!(
            fs::read_to_string(destination.join("kernel.cpp")).unwrap(),
            kernel
        );
        assert_eq!(
            fs::read_to_string(destination.join("ipu/ipu.cpp")).unwrap(),
            ipu
        );
        for file in [
            "system.cpp",
            "kernel.cpp",
            "cop.cpp",
            "vif.cpp",
            "ipu/ipu.cpp",
            "iop/sio2.cpp",
        ] {
            let path = source.join(file);
            let original = fs::read_to_string(&path).unwrap();
            fs::write(&path, original + "\n").unwrap();
        }
        assert!(stage_iop(&source.join("iop"), &destination.join("iop")).is_err());
        assert!(stage_runtime(&source, &destination, false).is_err());
        assert_eq!(
            fs::read_to_string(destination.join("iop/sio2.cpp")).unwrap(),
            card
        );
        assert_eq!(
            fs::read_to_string(destination.join("system.cpp")).unwrap(),
            system
        );
        assert_eq!(
            fs::read_to_string(destination.join("vif.cpp")).unwrap(),
            vif
        );
        fs::remove_dir_all(work).unwrap();
    }

    #[cfg(unix)]
    #[test]
    fn staging_detaches_links_and_leaves_sources_unchanged() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("gs-staging-{stamp}"));
        let source = work.join("source");
        let destination = work.join("staged");
        fs::create_dir_all(source.join("gpu")).unwrap();
        let patches = patches().unwrap();
        for patch in &patches {
            fs::copy(
                root.join("third_party/ps2-web-recomp/runtime/src/gs")
                    .join(&patch.path),
                source.join(&patch.path),
            )
            .unwrap();
        }
        fs::write(source.join("sentinel.hpp"), b"unchanged original\n").unwrap();
        std::os::unix::fs::symlink(&source, &destination).unwrap();
        stage(&source, &destination, false).unwrap();
        let first_modified = fs::metadata(destination.join("raster.cpp"))
            .unwrap()
            .modified()
            .unwrap();
        // A previously materialized presentation policy must not survive a
        // refresh after that experiment has been withdrawn.
        fsx::write_atomic(
            &destination.join("gpu/blit.wgsl"),
            "synthetic obsolete presentation policy\n",
        )
        .unwrap();
        stage(&source, &destination, false).unwrap();
        assert_eq!(
            fs::read_to_string(destination.join("gpu/blit.wgsl")).unwrap(),
            fs::read_to_string(source.join("gpu/blit.wgsl")).unwrap(),
            "Restaging must restore the pinned original presentation"
        );
        assert_eq!(
            first_modified,
            fs::metadata(destination.join("raster.cpp"))
                .unwrap()
                .modified()
                .unwrap()
        );
        assert!(
            fs::symlink_metadata(destination.join("sentinel.hpp"))
                .unwrap()
                .is_symlink()
        );
        for patch in &patches {
            let original = fs::read_to_string(source.join(&patch.path)).unwrap();
            let output = patch.output.as_deref().unwrap_or(&patch.path);
            assert!(
                !fs::symlink_metadata(destination.join(output))
                    .unwrap()
                    .is_symlink()
            );
            assert_eq!(
                fs::read_to_string(destination.join(output)).unwrap(),
                apply(&original, patch).unwrap()
            );
            if output != patch.path {
                let expected = patches
                    .iter()
                    .find(|p| p.output.as_deref().unwrap_or(&p.path) == patch.path)
                    .map(|p| apply(&original, p).unwrap())
                    .unwrap_or_else(|| original.clone());
                assert_eq!(
                    fs::read_to_string(destination.join(&patch.path)).unwrap(),
                    expected
                );
            }
        }
        fs::remove_dir_all(work).unwrap();
    }

    #[cfg(unix)]
    #[test]
    fn host_staging_detaches_and_requires_original_source() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("host-staging-{stamp}"));
        let source = work.join("source");
        let destination = work.join("staged");
        fs::create_dir_all(&source).unwrap();
        let original =
            fs::read_to_string(root.join("third_party/ps2-web-recomp/host/window.cpp")).unwrap();
        fs::write(source.join("window.cpp"), &original).unwrap();
        std::os::unix::fs::symlink(&source, &destination).unwrap();
        stage_host(&source, &destination).unwrap();
        let first = fs::read_to_string(destination.join("window.cpp")).unwrap();
        assert_ne!(first, original);
        stage_host(&source, &destination).unwrap();
        assert_eq!(
            fs::read_to_string(destination.join("window.cpp")).unwrap(),
            first
        );
        assert_eq!(
            fs::read_to_string(source.join("window.cpp")).unwrap(),
            original
        );
        assert!(
            !fs::symlink_metadata(destination.join("window.cpp"))
                .unwrap()
                .is_symlink()
        );
        fs::write(source.join("window.cpp"), format!("{original}\n")).unwrap();
        assert!(stage_host(&source, &destination).is_err());
        assert_eq!(
            fs::read_to_string(destination.join("window.cpp")).unwrap(),
            first
        );
        fs::remove_dir_all(work).unwrap();
    }
}

#[cfg(all(test, unix))]
mod hardware_tests {
    use super::*;
    #[test]
    fn hardware_batch_refuses_a_late_bad_preimage_without_detaching_earlier_inputs() -> Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../..")
            .canonicalize()?;
        let source = root.join("third_party/ps2-web-recomp");
        let stage = root.join(".work/gs-hardware-stage-tests").join(format!(
            "{}-{} d'Ação",
            std::process::id(),
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)?
                .as_nanos()
        ));
        fs::create_dir_all(stage.join("runtime/src"))?;
        stage_runtime(
            &source.join("runtime/src"),
            &stage.join("runtime/src"),
            false,
        )?;
        stage_host(&source.join("host"), &stage.join("host"))?;
        stage_gs_base(&source, &stage)?;
        let cmake = crate::portable_cmake(&fs::read_to_string(source.join("CMakeLists.txt"))?)?;
        fsx::write_atomic(&stage.join("CMakeLists.txt"), &cmake)?;
        let recipe: Patches = toml::from_str(include_str!(
            "../../../patches/ps2-web-recomp-gs-hardware.toml"
        ))?;
        let before: Vec<_> = recipe
            .files
            .iter()
            .map(|file| Ok((file.path.clone(), fs::read(stage.join(&file.path))?)))
            .collect::<Result<_>>()?;
        let upstream: Vec<_> = recipe
            .files
            .iter()
            .map(|file| Ok((file.path.clone(), fs::read(source.join(&file.path))?)))
            .collect::<Result<_>>()?;
        fsx::write_atomic(&stage.join("CMakeLists.txt"), "own malformed late preimage")?;
        assert!(stage_gs_hardware(&stage).is_err());
        for (name, bytes) in &before {
            if name != "CMakeLists.txt" {
                assert_eq!(
                    fs::read(stage.join(name))?,
                    *bytes,
                    "partial mutation of {name}"
                );
            }
        }
        fsx::write_atomic(&stage.join("CMakeLists.txt"), cmake)?;
        stage_gs_hardware(&stage)?;
        for file in recipe.files {
            assert_eq!(crate::sha256(&stage.join(&file.path))?, file.after_sha256);
        }
        for (name, bytes) in upstream {
            assert_eq!(fs::read(source.join(name))?, bytes);
        }
        fs::remove_dir_all(stage)?;
        Ok(())
    }
    #[test]
    fn windows_host_composes_after_the_native_gs_boundary_and_refuses_partial_writes() -> Result<()>
    {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../..")
            .canonicalize()?;
        let source = root.join("third_party/ps2-web-recomp");
        let stage = root.join(".work/gs-hardware-stage-tests").join(format!(
            "windows-{}-{}",
            std::process::id(),
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)?
                .as_nanos()
        ));
        fs::create_dir_all(stage.join("runtime/src"))?;
        stage_runtime(
            &source.join("runtime/src"),
            &stage.join("runtime/src"),
            false,
        )?;
        stage_host(&source.join("host"), &stage.join("host"))?;
        stage_gs_base(&source, &stage)?;
        let cmake = crate::portable_cmake(&fs::read_to_string(source.join("CMakeLists.txt"))?)?;
        fsx::write_atomic(&stage.join("CMakeLists.txt"), &cmake)?;
        let host = stage.join("host/window.cpp");
        let before = fs::read(&host)?;
        fsx::write_atomic(&stage.join("CMakeLists.txt"), "own wrong late preimage")?;
        assert!(stage_gs_hardware_for(&stage, true).is_err());
        assert_eq!(fs::read(&host)?, before);
        fsx::write_atomic(&stage.join("CMakeLists.txt"), cmake)?;
        stage_gs_hardware_for(&stage, true)?;
        let windows: Patches = toml::from_str(include_str!(
            "../../../patches/ps2-web-recomp-windows-host.toml"
        ))?;
        for patch in windows.files {
            assert_eq!(
                crate::sha256(&stage.join("host").join(&patch.path))?,
                patch.after_sha256
            );
        }
        let headers = header_patches()?;
        let header = headers
            .files
            .iter()
            .find(|p| p.path == "system.hpp")
            .unwrap();
        let original = fs::read_to_string(source.join("runtime/include/ps2/system.hpp"))?;
        let result = apply(&original, header)?;
        assert!(result.contains("Canvas, Metal, Win32"));
        assert!(result.contains("std::uint32_t facc_overflow;"));
        assert!(apply(&(original.clone() + "changed"), header).is_err());
        assert_eq!(
            fs::read_to_string(source.join("runtime/include/ps2/system.hpp"))?,
            original
        );
        fs::remove_dir_all(stage)?;
        Ok(())
    }
    fn stage_gs_base(source: &Path, destination: &Path) -> Result<()> {
        stage(
            &source.join("runtime/src/gs"),
            &destination.join("runtime/src/gs"),
            false,
        )
    }
}

pub(crate) fn windows_port_script(portable_native: &str) -> Result<String> {
    let patches: Patches = toml::from_str(include_str!(
        "../../../patches/ps2-web-recomp-windows-port.toml"
    ))?;
    ensure!(
        patches.files.len() == 1,
        "Unknown Windows script adaptation"
    );
    apply(portable_native, &patches.files[0])
}
