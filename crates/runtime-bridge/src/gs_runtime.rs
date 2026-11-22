//! Register a native GS build without replacing the ordinary AOT receipt.
use crate::{
    ContextPaths, RUNTIME_REV, Receipt, SDK_REV, gs_backend::Backend, gs_runner, gs_source, sha256,
    spu2,
};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify};
use serde::{Deserialize, Deserializer, Serialize, de::Error as _};
use std::{
    collections::BTreeMap,
    fs,
    path::{Component, Path, PathBuf},
    sync::atomic::{AtomicBool, Ordering},
};

#[derive(Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct NativeBuild {
    pub format: u32,
    pub backend: Backend,
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub spu2: Option<spu2::Backend>,
    pub build: Receipt,
    pub origin_sha256: String,
}

// The published origin retains all builder fields and records the copied ELF
// name. Only the fields below are needed at launch; toolchains and static
// archives remain build dependencies.
#[derive(Deserialize)]
struct Origin {
    #[serde(flatten)]
    provenance: AotSource,
    game_id: String,
    backend: Backend,
    #[serde(default)]
    spu2: Option<spu2::Backend>,
    host_os: String,
    host_arch: String,
    runtime_rev: String,
    sdk_rev: String,
    runner_sha256: String,
    iso_sha256: String,
    elf_sha256: String,
    #[serde(default)]
    boot_elf_name: Option<String>,
    resource_directory: PathBuf,
    metal_resource_files: BTreeMap<String, String>,
    #[serde(default)]
    vulkan_resource_files: BTreeMap<String, String>,
    #[serde(default)]
    direct3d12_resource_files: BTreeMap<String, String>,
    linked_library_sha256: BTreeMap<String, String>,
    snapshot_format: u32,
    #[serde(default)]
    library_bundle: Option<crate::macos_libraries::Bundle>,
    #[serde(default)]
    linux_libraries: Option<crate::linux_libraries::Bundle>,
}

// Numeric origin versions retain strict, different source contracts. In
// particular, format1 never accepts a missing ordinary receipt hash.
pub(crate) enum AotSource {
    Imported(String),
    Direct(Box<crate::gs_direct::Provenance>),
    Incremental(Box<crate::gs_incremental::Incremental>),
}

impl<'de> Deserialize<'de> for AotSource {
    fn deserialize<D: Deserializer<'de>>(deserializer: D) -> std::result::Result<Self, D::Error> {
        let fields = serde_json::Value::deserialize(deserializer)?;
        match fields.get("format").and_then(serde_json::Value::as_u64) {
            Some(1) if fields.get("aot_source").is_none() => {
                let hash = fields
                    .get("normal_receipt_sha256")
                    .and_then(serde_json::Value::as_str)
                    .filter(|s| valid_digest(s))
                    .ok_or_else(|| {
                        D::Error::custom("Format1 requires the ordinary AOT receipt hash")
                    })?;
                Ok(Self::Imported(hash.into()))
            }
            Some(2) if fields.get("normal_receipt_sha256").is_none() => {
                let source = fields
                    .get("aot_source")
                    .ok_or_else(|| D::Error::custom("Format2 requires direct ISO provenance"))?;
                serde_json::from_value(source.clone())
                    .map(Self::Direct)
                    .map_err(D::Error::custom)
            }
            Some(3) if fields.get("normal_receipt_sha256").is_none() => {
                let source = fields.get("aot_source").ok_or_else(|| {
                    D::Error::custom("Format3 requires incremental ISO provenance")
                })?;
                serde_json::from_value(source.clone())
                    .map(Self::Incremental)
                    .map_err(D::Error::custom)
            }
            _ => Err(D::Error::custom(
                "Unsupported or conflicting native AOT origin",
            )),
        }
    }
}

pub(crate) fn valid_digest(hash: &str) -> bool {
    hash.len() == 64
        && hash
            .bytes()
            .all(|b| b.is_ascii_digit() || (b'a'..=b'f').contains(&b))
}

pub(crate) fn valid_manifest(files: &BTreeMap<String, String>) -> bool {
    !files.is_empty()
        && files.iter().all(|(name, hash)| {
            !name.is_empty()
                && Path::new(name)
                    .components()
                    .all(|p| matches!(p, Component::Normal(_)))
                && valid_digest(hash)
        })
}

impl AotSource {
    fn validate(&self, origin: &Origin, build: &NativeBuild) -> Result<()> {
        match self {
            Self::Imported(_) => {
                build
                    .backend
                    .require_builder(std::env::consts::OS, std::env::consts::ARCH)?;
            }
            Self::Direct(source) => {
                validate_direct(source, origin, build, build.build.generated_units)?
            }
            Self::Incremental(source) => {
                let initial_units = source
                    .initial_discovery
                    .generated_files
                    .keys()
                    .filter(|s| s.ends_with(".cpp"))
                    .count();
                validate_direct(&source.initial_discovery, origin, build, initial_units)?;
                source.validate(build.build.generated_units, &build.origin_sha256)?;
            }
        }
        Ok(())
    }
}

fn validate_direct(
    source: &crate::gs_direct::Provenance,
    origin: &Origin,
    build: &NativeBuild,
    units: usize,
) -> Result<()> {
    build
        .backend
        .require_direct_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    ensure!(
        source.iso_size == fs::metadata(&build.build.source)?.len()
            && source.disc.elf_sha256 == build.build.elf_sha256
            && origin.boot_elf_name.as_deref() == Some(source.disc.boot_id.as_str())
            && source.frames_per_round > 0
            && (1..=32).contains(&source.max_rounds)
            && build.build.exploration_halt.as_deref() == Some(source.observed_halt.as_str()),
        "Native direct-ISO provenance differs from its build receipt"
    );
    crate::gs_incremental::AotRevision::from(source).validate(units)
}
pub(crate) fn aot_source(build: &NativeBuild) -> Result<AotSource> {
    let path = build
        .build
        .runner
        .parent()
        .context("Native runner has no artifact")?
        .join("origin.json");
    ensure!(
        sha256(&path)? == build.origin_sha256,
        "Native AOT origin changed"
    );
    Ok(serde_json::from_slice::<Origin>(&fs::read(path)?)?.provenance)
}

pub(crate) fn runner_name() -> &'static str {
    if cfg!(windows) {
        "ps2run.exe"
    } else {
        "ps2run"
    }
}

pub(crate) fn receipt_path(ctx: &ContextPaths, id: &str) -> Result<PathBuf> {
    Ok(ctx.receipt_path(id)?.with_file_name("build-gs.json"))
}

fn artifact_dir(ctx: &ContextPaths, hash: &str) -> Result<PathBuf> {
    ensure!(
        hash.len() == 64
            && hash
                .bytes()
                .all(|c| c.is_ascii_digit() || (b'a'..=b'f').contains(&c)),
        "Invalid GS artifact identity"
    );
    Ok(ctx.state.join("native-gs/artifacts").join(hash))
}

// Keep the guest executable name independent of our artifact layout. Older
// origins omitted the name and retain their existing boot.elf contract.
fn valid_elf_name(name: &str) -> Result<&Path> {
    let path = Path::new(name);
    let mut components = path.components();
    ensure!(
        !name.contains(['/', '\\', '\0', ':'])
            && matches!(components.next(), Some(Component::Normal(_)))
            && components.next().is_none(),
        "Invalid native GS boot ELF name"
    );
    Ok(path)
}

fn artifact_elf_path(directory: &Path, name: Option<&str>) -> Result<PathBuf> {
    match name {
        Some(name) => Ok(directory.join("disc").join(valid_elf_name(name)?)),
        None => Ok(directory.join("boot.elf")),
    }
}

fn published_origin(source: &[u8], name: &str) -> Result<Vec<u8>> {
    valid_elf_name(name)?;
    let mut value: serde_json::Value = serde_json::from_slice(source)?;
    let fields = value
        .as_object_mut()
        .context("GS origin is not an object")?;
    ensure!(
        !fields.contains_key("boot_elf_name"),
        "GS builder origin already contains a published boot identity"
    );
    fields.insert("boot_elf_name".into(), name.into());
    Ok(serde_json::to_vec_pretty(&value)?)
}

fn private_file(path: &Path) -> Result<()> {
    gs_source::private_mutable_file(path)?;
    ensure!(
        path.is_file(),
        "Missing native GS artifact: {}",
        path.display()
    );
    Ok(())
}

fn validate_origin(origin: &Origin, build: &NativeBuild) -> Result<()> {
    ensure!(
        build.format == 1
            && origin.game_id == build.build.game_id
            && origin.backend == build.backend
            && origin.spu2 == build.spu2
            && origin.backend == Backend::native_for(std::env::consts::OS)?
            && origin.host_os == build.build.host_os
            && origin.host_arch == build.build.host_arch
            && origin.runtime_rev == RUNTIME_REV
            && origin.sdk_rev == SDK_REV
            && origin.runner_sha256 == build.build.executable_sha256
            && origin.iso_sha256 == build.build.iso_sha256
            && origin.elf_sha256 == build.build.elf_sha256,
        "Native GS origin differs from its build receipt"
    );
    origin.provenance.validate(origin, build)?;
    ensure!(
        matches!(
            build.backend,
            Backend::Metal | Backend::Vulkan | Backend::Direct3d12
        ) && origin
            .spu2
            .unwrap_or_default()
            .supports_snapshot_format(build.backend, origin.snapshot_format)?,
        "Unsupported native GS resource/state contract"
    );
    match build.backend {
        Backend::Metal => {
            crate::gs_metal::verify_inventory(&origin.metal_resource_files)?;
            ensure!(
                origin.vulkan_resource_files.is_empty()
                    && origin.direct3d12_resource_files.is_empty()
                    && origin.linux_libraries.is_none(),
                "Unexpected Vulkan resources in Metal origin"
            );
        }
        Backend::Vulkan => {
            crate::gs_vulkan::verify_inventory(&origin.vulkan_resource_files)?;
            ensure!(
                origin.metal_resource_files.is_empty()
                    && origin.direct3d12_resource_files.is_empty()
                    && origin.library_bundle.is_none()
                    && origin.linux_libraries.is_some(),
                "Incomplete Vulkan library/resource contract"
            );
        }
        Backend::Direct3d12 => {
            crate::gs_d3d12::verify_inventory(&origin.direct3d12_resource_files)?;
            ensure!(
                origin.metal_resource_files.is_empty()
                    && origin.vulkan_resource_files.is_empty()
                    && origin.library_bundle.is_none()
                    && origin.linux_libraries.is_none(),
                "Unexpected foreign resource/library contract in D3D12 origin"
            );
        }
        _ => unreachable!("Native resource contract checked above"),
    }
    ensure!(
        !origin.linked_library_sha256.is_empty(),
        "Missing GS dependency inventory"
    );
    Ok(())
}

impl Origin {
    fn resources(&self) -> &BTreeMap<String, String> {
        if self.backend == Backend::Vulkan {
            &self.vulkan_resource_files
        } else if self.backend == Backend::Direct3d12 {
            &self.direct3d12_resource_files
        } else {
            &self.metal_resource_files
        }
    }
}

fn resource_path(root: &Path, name: &str, create: bool) -> Result<PathBuf> {
    ensure!(
        Path::new(name)
            .components()
            .all(|p| matches!(p, Component::Normal(_))),
        "Invalid GS resource path"
    );
    let mut directory = root.to_owned();
    for part in Path::new(name)
        .parent()
        .unwrap_or(Path::new(""))
        .components()
    {
        directory.push(part);
        if create {
            gs_source::private_directory(&directory)?;
        } else {
            let meta = fs::symlink_metadata(&directory)?;
            ensure!(
                meta.is_dir() && !meta.is_symlink(),
                "GS resource directory is not private"
            );
        }
    }
    Ok(root.join(name))
}

fn verify_artifact(ctx: &ContextPaths, build: &NativeBuild) -> Result<Origin> {
    let directory = artifact_dir(ctx, &build.origin_sha256)?;
    ensure!(
        build.build.runner == directory.join(runner_name()),
        "Native GS executable/ELF are outside their registered artifact"
    );
    // Check existing directories without creating anything during verification.
    for path in [
        ctx.state.join("native-gs"),
        ctx.state.join("native-gs/artifacts"),
        directory.clone(),
        directory.join("resources"),
    ] {
        let metadata = fs::symlink_metadata(&path)?;
        ensure!(
            metadata.is_dir() && !metadata.is_symlink(),
            "Native GS directory is not private"
        );
    }
    let origin_path = directory.join("origin.json");
    private_file(&origin_path)?;
    ensure!(
        sha256(&origin_path)? == build.origin_sha256,
        "Native GS origin hash changed"
    );
    let origin: Origin = serde_json::from_slice(&fs::read(&origin_path)?)?;
    validate_origin(&origin, build)?;
    ensure!(
        build.build.elf == artifact_elf_path(&directory, origin.boot_elf_name.as_deref())?,
        "Native GS executable/ELF are outside their registered artifact"
    );
    if origin.boot_elf_name.is_some() {
        let metadata = fs::symlink_metadata(directory.join("disc"))?;
        ensure!(
            metadata.is_dir() && !metadata.is_symlink(),
            "Native GS disc directory is not private"
        );
    }
    for path in [&build.build.runner, &build.build.elf] {
        private_file(path)?;
    }
    crate::verify(&build.build)?;
    for (name, expected) in origin.resources() {
        let file = resource_path(&directory.join("resources"), name, false)?;
        private_file(&file)?;
        ensure!(
            sha256(&file)? == *expected,
            "Native GS resource changed: {name}"
        );
    }
    if let Some(bundle) = &origin.linux_libraries {
        bundle.verify(&build.build.runner)?;
    } else if let Some(bundle) = &origin.library_bundle {
        let parent = directory.join("libraries");
        let meta = fs::symlink_metadata(&parent)?;
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "GS library directory is not private"
        );
        bundle.verify(&parent.join(&bundle.identity))?;
    } else {
        // Legacy native receipts retain their original external-library contract.
        // SDK .tbd files are linker stubs, not runtime libraries.
        for (name, expected) in &origin.linked_library_sha256 {
            let file = Path::new(name);
            ensure!(file.is_absolute(), "GS library path must be absolute");
            if file
                .extension()
                .is_some_and(|extension| extension == "dylib")
            {
                ensure!(
                    sha256(file)? == *expected,
                    "Native GS library changed: {name}"
                );
            }
        }
    }
    Ok(origin)
}

pub(crate) fn read(ctx: &ContextPaths, id: &str) -> Result<NativeBuild> {
    let path = receipt_path(ctx, id)?;
    private_file(&path)
        .with_context(|| format!("No registered native GS build for {id}; run build-gs first"))?;
    let build: NativeBuild = serde_json::from_slice(&fs::read(path)?)?;
    ensure!(
        build.build.game_id == id,
        "Native GS receipt belongs to another game"
    );
    verify_artifact(ctx, &build)?;
    ensure!(
        build.build.save_dir
            == ctx
                .state
                .join("saves")
                .join(id)
                .join(&build.build.elf_sha256),
        "Native GS save directory differs from the game identity"
    );
    Ok(build)
}

/// Verify the selected native artifact, not the current ordinary build.
/// A later AOT rebuild cannot mix its headers/code into this linked artifact.
pub fn verify_game(ctx: &ContextPaths, id: &str) -> Result<NativeBuild> {
    let _guard = ctx.lock(id)?;
    read(ctx, id)
}

/// Caller holds the game lock across compilation and registration. Publish the
/// receipt last; failed compilation/copy/verification preserves the old one.
pub(crate) fn register(
    ctx: &ContextPaths,
    built: &gs_runner::Build,
    cancel: &AtomicBool,
) -> Result<NativeBuild> {
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "GS registration interrupted; previous receipt retained"
    );
    let normal_bytes = fs::read(ctx.receipt_path(&built.game_id)?)?;
    let receipt = ctx.read_receipt(&built.game_id)?;
    register_prepared(
        ctx,
        built,
        receipt,
        Some(identify::hex(&identify::sha256(&normal_bytes))),
        cancel,
    )
}

pub(crate) fn register_direct(
    ctx: &ContextPaths,
    built: &gs_runner::Build,
    receipt: Receipt,
    cancel: &AtomicBool,
) -> Result<NativeBuild> {
    register_prepared(ctx, built, receipt, None, cancel)
}

fn register_prepared(
    ctx: &ContextPaths,
    built: &gs_runner::Build,
    mut receipt: Receipt,
    normal_hash: Option<String>,
    cancel: &AtomicBool,
) -> Result<NativeBuild> {
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "GS registration interrupted; previous receipt retained"
    );
    let source_elf = receipt.elf.clone();
    let elf_name = source_elf
        .file_name()
        .and_then(|name| name.to_str())
        .context("Native GS boot ELF has no UTF-8 filename")?;
    let origin_bytes = published_origin(&fs::read(&built.origin)?, elf_name)?;
    let origin: Origin = serde_json::from_slice(&origin_bytes)?;
    match (&origin.provenance, normal_hash) {
        (AotSource::Imported(expected), Some(actual)) => ensure!(
            *expected == actual,
            "Ordinary AOT receipt changed before GS registration"
        ),
        (AotSource::Direct(_) | AotSource::Incremental(_), None) => {}
        _ => anyhow::bail!("Native AOT registration source differs from its origin"),
    }
    ensure!(
        sha256(&built.runner)? == origin.runner_sha256,
        "GS build changed before registration"
    );
    let hash = identify::hex(&identify::sha256(&origin_bytes));
    let directory = artifact_dir(ctx, &hash)?;
    receipt.runner = directory.join(runner_name());
    receipt.executable_sha256 = origin.runner_sha256.clone();
    receipt.elf = artifact_elf_path(&directory, origin.boot_elf_name.as_deref())?;
    receipt.build_log = built.log.clone();
    // The final executable already contains the AOT. Its immutable provenance
    // retains the archive/header binding; no mutable archive is loaded at run.
    receipt.aot_binding = None;
    let selected = NativeBuild {
        format: 1,
        backend: built.backend,
        spu2: Some(built.spu2),
        build: receipt,
        origin_sha256: hash,
    };
    validate_origin(&origin, &selected)?;
    for path in [
        ctx.state.join("native-gs"),
        ctx.state.join("native-gs/artifacts"),
    ] {
        gs_source::private_directory(&path)?;
    }
    if !directory.try_exists()? {
        let pending = directory.with_file_name(format!(
            "pending-{}-{}",
            std::process::id(),
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)?
                .as_nanos()
        ));
        fs::create_dir(&pending)?;
        let result = (|| -> Result<()> {
            fs::copy(&built.runner, pending.join(runner_name()))?;
            fs::create_dir(pending.join("disc"))?;
            let pending_elf = artifact_elf_path(&pending, origin.boot_elf_name.as_deref())?;
            fs::copy(&source_elf, &pending_elf)?;
            fs::write(pending.join("origin.json"), &origin_bytes)?;
            fs::create_dir(pending.join("resources"))?;
            for (name, expected) in origin.resources() {
                let source = resource_path(&origin.resource_directory, name, false)?;
                let target = resource_path(&pending.join("resources"), name, true)?;
                ensure!(
                    sha256(&source)? == *expected,
                    "GS source resource changed: {name}"
                );
                fs::copy(source, &target)?;
                ensure!(
                    sha256(&target)? == *expected,
                    "GS resource copy changed: {name}"
                );
            }
            if let Some(bundle) = &origin.library_bundle {
                bundle.copy_to(
                    &built.directory.join("libraries").join(&bundle.identity),
                    &pending.join("libraries"),
                )?;
            }
            if let Some(bundle) = &origin.linux_libraries {
                bundle.copy_to(&built.runner, &pending.join(runner_name()))?;
            }
            ensure!(
                sha256(&pending.join(runner_name()))? == selected.build.executable_sha256
                    && sha256(&pending_elf)? == selected.build.elf_sha256,
                "GS executable/ELF changed during registration"
            );
            fs::rename(&pending, &directory)?;
            Ok(())
        })();
        if let Err(error) = result {
            if pending.try_exists()? {
                fs::remove_dir_all(&pending)?;
            }
            return Err(error);
        }
    }
    verify_artifact(ctx, &selected)?;
    let output = receipt_path(ctx, &built.game_id)?;
    gs_source::private_mutable_file(&output)?;
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "GS registration interrupted; previous receipt retained"
    );
    fsx::write_atomic(&output, serde_json::to_vec_pretty(&selected)?)?;
    Ok(selected)
}

/// macOS launch copies keep the build artifact immutable. Its relative
/// library directory must travel with it, with signatures and hashes intact.
pub(crate) fn prepare_launch_libraries(
    build: &NativeBuild,
    executable: &Path,
) -> Result<Option<String>> {
    let artifact = build
        .build
        .runner
        .parent()
        .context("No GS artifact directory")?;
    let origin_path = artifact.join("origin.json");
    ensure!(
        sha256(&origin_path)? == build.origin_sha256,
        "GS origin changed before launch"
    );
    let origin: Origin = serde_json::from_slice(&fs::read(origin_path)?)?;
    if let Some(bundle) = origin.library_bundle {
        bundle.copy_to(
            &artifact.join("libraries").join(&bundle.identity),
            &executable
                .parent()
                .context("No GS launch directory")?
                .join("libraries"),
        )?;
        Ok(Some(bundle.identity))
    } else {
        Ok(None)
    }
}

pub(crate) fn check_log(
    text: &str,
    backend: Backend,
    scale: u32,
    audio: Option<spu2::Backend>,
) -> Result<()> {
    crate::check_run_log(text)?;
    if let Some(audio) = audio {
        let expected = format!("[spu2] backend={}", audio.name());
        ensure!(
            text.lines()
                .filter(|line| line.starts_with("[spu2] backend="))
                .eq([expected.as_str()]),
            "Native SPU2 backend differs from its receipt or was not reported"
        );
    }
    let report = format!(
        "[gpu] internal scale: requested={scale} effective={scale} backend=GS/{}",
        backend.name()
    );
    let stop = format!("EXPLICIT_STOP: AOT GS/{} returned result=0", backend.name());
    ensure!(
        crate::halt_reason(text).is_some()
            && text.lines().any(|line| line == report)
            && text
                .lines()
                .filter(|line| line.starts_with("EXPLICIT_STOP:"))
                .eq([stop.as_str()])
            && text
                .lines()
                .any(|line| line == "[host-lifecycle] GS and surface destroyed on owner")
            && ![
                "HOST_ERROR:",
                "UNSUPPORTED_HOST_CALL:",
                "uncaptured GPU error",
                "[gpu] error "
            ]
            .iter()
            .any(|error| text.contains(error)),
        "Native GS did not confirm scale, normal stop and owner teardown; check the run log"
    );
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn source_versions_require_their_own_provenance_and_refuse_mixed_shapes() -> Result<()> {
        let hash = "a".repeat(64);
        let imported = serde_json::json!({"format":1,"normal_receipt_sha256":hash});
        assert!(matches!(
            serde_json::from_value::<AotSource>(imported.clone())?,
            AotSource::Imported(_)
        ));
        for bad in [
            serde_json::json!({"format":1}),
            serde_json::json!({"format":2}),
            serde_json::json!({"format":2,"normal_receipt_sha256":hash}),
            serde_json::json!({"format":1,"normal_receipt_sha256":hash,"aot_source":{}}),
            serde_json::json!({"format":2,"aot_source":{"kind":"direct-iso"}}),
            serde_json::json!({"format":3,"normal_receipt_sha256":hash}),
        ] {
            assert!(serde_json::from_value::<AotSource>(bad).is_err());
        }
        Ok(())
    }

    #[test]
    fn named_elfs_are_confined_and_legacy_origins_keep_their_layout() -> Result<()> {
        let directory = Path::new("own-artifact");
        assert_eq!(
            artifact_elf_path(directory, None)?,
            directory.join("boot.elf")
        );
        for name in ["SCUS_973.99", "boot.elf", "Café d'Ação.elf", "ps2run"] {
            assert_eq!(
                artifact_elf_path(directory, Some(name))?,
                directory.join("disc").join(name)
            );
        }
        for name in [
            "",
            ".",
            "..",
            "../escape",
            "/absolute",
            "a/b",
            "a\\b",
            "a/",
            "C:boot",
            "a\0b",
        ] {
            assert!(
                artifact_elf_path(directory, Some(name)).is_err(),
                "{name:?}"
            );
        }
        Ok(())
    }

    #[test]
    fn published_boot_name_keeps_source_provenance() -> Result<()> {
        let source = serde_json::json!({"format":1,"own_future_field":{"keep":[1,2,3]}});
        let bytes = serde_json::to_vec(&source)?;
        let published = published_origin(&bytes, "SMOK_000.00")?;
        let mut decoded: serde_json::Value = serde_json::from_slice(&published)?;
        assert_eq!(decoded["boot_elf_name"], "SMOK_000.00");
        decoded.as_object_mut().unwrap().remove("boot_elf_name");
        assert_eq!(decoded, source);
        assert!(published_origin(&published, "another.elf").is_err());
        assert!(published_origin(b"[]", "own.elf").is_err());
        assert!(published_origin(&bytes, "../escape").is_err());
        Ok(())
    }

    #[test]
    fn old_receipts_and_explicit_audio_keep_separate_contracts() -> Result<()> {
        let mut value = serde_json::json!({"format":1,"backend":"metal","origin_sha256":"own-origin",
            "build":{"format":1,"game_id":"own","source":"own.iso","iso_sha256":"own-disc",
                "elf_sha256":"own-elf","executable_sha256":"own-runner","runtime_rev":"own-runtime",
                "sdk_rev":"own-sdk","host_os":"macos","host_arch":"aarch64","runner":"own-runner",
                "elf":"own.elf","save_dir":"own-saves","build_log":"own.log","generated_units":1,
                "revision_status":"synthetic","exploration_halt":null}});
        let legacy: NativeBuild = serde_json::from_value(value.clone())?;
        assert_eq!(legacy.spu2, None);
        value["spu2"] = serde_json::json!("pcsx2");
        let original: NativeBuild = serde_json::from_value(value.clone())?;
        assert_eq!(original.spu2, Some(spu2::Backend::Pcsx2));
        value["spu2"] = serde_json::json!("unknown");
        assert!(serde_json::from_value::<NativeBuild>(value).is_err());
        let good = "[gpu] internal scale: requested=2 effective=2 backend=GS/metal\n\
                    [ee] halted: frame limit reached\n\
                    [host-lifecycle] GS and surface destroyed on owner\n\
                    EXPLICIT_STOP: AOT GS/metal returned result=0\n";
        let reported = format!("[spu2] backend=pcsx2\n{good}");
        assert!(check_log(&reported, Backend::Metal, 2, Some(spu2::Backend::Pcsx2)).is_ok());
        assert!(check_log(good, Backend::Metal, 2, Some(spu2::Backend::Pcsx2)).is_err());
        assert!(check_log(&reported, Backend::Metal, 2, Some(spu2::Backend::WebRecomp)).is_err());
        assert!(
            check_log(
                &format!("[spu2] backend=pcsx2\n{reported}"),
                Backend::Metal,
                2,
                Some(spu2::Backend::Pcsx2)
            )
            .is_err()
        );
        Ok(())
    }

    #[test]
    fn native_stop_requires_backend_scale_halt_and_owner_cleanup() {
        let good = "[gpu] internal scale: requested=2 effective=2 backend=GS/metal\n\
                    [ee] halted: frame limit reached\n\
                    [host-lifecycle] GS and surface destroyed on owner\n\
                    EXPLICIT_STOP: AOT GS/metal returned result=0\n";
        assert!(check_log(good, Backend::Metal, 2, None).is_ok());
        for (from, to) in [
            ("backend=GS/metal", "backend=GS/wgpu"),
            ("effective=2", "effective=1"),
            ("[ee] halted:", "[no halt]"),
            ("frame limit reached", "missing code at 0x100000"),
            ("surface destroyed on owner", "surface not destroyed"),
            ("returned result=0", "returned result=1"),
            ("EXPLICIT_STOP:", "INCOMPLETE_STOP:"),
        ] {
            assert!(check_log(&good.replace(from, to), Backend::Metal, 2, None).is_err());
        }
        for error in [
            "HOST_ERROR: error",
            "UNSUPPORTED_HOST_CALL: call",
            "uncaptured GPU error",
            "[gpu] error 1",
            "EXPLICIT_STOP: AOT GS/metal exception at frame=2: error",
        ] {
            assert!(check_log(&format!("{good}{error}\n"), Backend::Metal, 2, None).is_err());
        }
        assert!(check_log("", Backend::Metal, 1, None).is_err());
        assert!(check_log(good, Backend::Metal, 1, None).is_err());
    }
}
