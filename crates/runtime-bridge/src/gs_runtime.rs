//! Register a native GS build without replacing the ordinary AOT receipt.
use crate::{
    ContextPaths, RUNTIME_REV, Receipt, SDK_REV, gs_backend::Backend, gs_runner, gs_source, sha256,
    spu2,
};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify};
use serde::{Deserialize, Serialize};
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
    format: u32,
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
    normal_receipt_sha256: String,
    resource_directory: PathBuf,
    metal_resource_files: BTreeMap<String, String>,
    linked_library_sha256: BTreeMap<String, String>,
    snapshot_format: u32,
    #[serde(default)]
    library_bundle: Option<crate::macos_libraries::Bundle>,
}

fn receipt_path(ctx: &ContextPaths, id: &str) -> Result<PathBuf> {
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
        origin.format == 1
            && build.format == 1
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
    // Other target policies exist, but their builders and resource contracts
    // are not implemented. Refuse rather than execute another backend.
    build
        .backend
        .require_builder(std::env::consts::OS, std::env::consts::ARCH)?;
    ensure!(
        build.backend == Backend::Metal
            && origin
                .spu2
                .unwrap_or_default()
                .supports_snapshot_format(build.backend, origin.snapshot_format)?,
        "Unsupported native GS resource/state contract"
    );
    crate::gs_metal::verify_inventory(&origin.metal_resource_files)?;
    ensure!(
        !origin.linked_library_sha256.is_empty(),
        "Missing GS dependency inventory"
    );
    Ok(())
}

fn verify_artifact(ctx: &ContextPaths, build: &NativeBuild) -> Result<Origin> {
    let directory = artifact_dir(ctx, &build.origin_sha256)?;
    ensure!(
        build.build.runner == directory.join("ps2run"),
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
    for (name, expected) in &origin.metal_resource_files {
        let file = directory.join("resources").join(name);
        private_file(&file)?;
        ensure!(
            sha256(&file)? == *expected,
            "Native GS resource changed: {name}"
        );
    }
    if let Some(bundle) = &origin.library_bundle {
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
    crate::verify(&build.build)?;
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
    let mut receipt = ctx.read_receipt(&built.game_id)?;
    let source_elf = receipt.elf.clone();
    let elf_name = source_elf
        .file_name()
        .and_then(|name| name.to_str())
        .context("Native GS boot ELF has no UTF-8 filename")?;
    let origin_bytes = published_origin(&fs::read(&built.origin)?, elf_name)?;
    let origin: Origin = serde_json::from_slice(&origin_bytes)?;
    ensure!(
        origin.normal_receipt_sha256 == identify::hex(&identify::sha256(&normal_bytes)),
        "Ordinary AOT receipt changed before GS registration"
    );
    ensure!(
        sha256(&built.runner)? == origin.runner_sha256,
        "GS build changed before registration"
    );
    let hash = identify::hex(&identify::sha256(&origin_bytes));
    let directory = artifact_dir(ctx, &hash)?;
    receipt.runner = directory.join("ps2run");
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
            fs::copy(&built.runner, pending.join("ps2run"))?;
            fs::create_dir(pending.join("disc"))?;
            let pending_elf = artifact_elf_path(&pending, origin.boot_elf_name.as_deref())?;
            fs::copy(&source_elf, &pending_elf)?;
            fs::write(pending.join("origin.json"), &origin_bytes)?;
            fs::create_dir(pending.join("resources"))?;
            for (name, expected) in &origin.metal_resource_files {
                let source = origin.resource_directory.join(name);
                let target = pending.join("resources").join(name);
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
            ensure!(
                sha256(&pending.join("ps2run"))? == selected.build.executable_sha256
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
    crate::verify(&selected.build)?;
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
