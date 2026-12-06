//! Build the pinned recompilers in an owned cache, preserving bootstrap tools.
#[path = "native_tools_windows.rs"]
mod windows;
pub use windows::{Build as WindowsBuild, prepare as prepare_windows};
#[path = "native_tools_status.rs"]
mod status;
pub use status::{State, Status, inspect};

use super::{
    ContextPaths, RUNTIME_REV, check_runtime_revision, native_arch, run_logged, sha256,
    source_patch, tool_path,
};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance};
use std::{
    collections::BTreeSet,
    fs,
    path::{Path, PathBuf},
    process::Command,
    sync::atomic::AtomicBool,
    time::Duration,
};

const WINDOWS_GENERATOR_BUILD_DIR: &str = "b";

pub(crate) fn directory(ctx: &ContextPaths) -> PathBuf {
    let base = ctx.project.join(".work/native-tools");
    if cfg!(windows) {
        return windows_directory(&base, &revision());
    }
    host_cache(&base).join("adapted")
}

fn windows_directory(base: &Path, revision: &str) -> PathBuf {
    let parent = base.join("windows-x86_64");
    let current =
        super::gs_windows::compact_cache_slot(&parent, revision).join(WINDOWS_GENERATOR_BUILD_DIR);
    let previous = parent.join(revision).join("adapted");
    let unpublished = match fs::symlink_metadata(&current) {
        Ok(meta) if meta.is_dir() => fs::symlink_metadata(current.join("origin.json"))
            .is_err_and(|error| error.kind() == std::io::ErrorKind::NotFound),
        Err(error) => error.kind() == std::io::ErrorKind::NotFound,
        _ => false,
    };
    if unpublished && previous.is_dir() {
        return previous;
    }
    current
}

pub(crate) fn executable(ctx: &ContextPaths, name: &str) -> PathBuf {
    executable_in(&directory(ctx), name)
}

fn executable_in(directory: &Path, name: &str) -> PathBuf {
    directory.join(if cfg!(windows) {
        format!("{name}.exe")
    } else {
        name.into()
    })
}

fn host_cache(base: &Path) -> PathBuf {
    if cfg!(target_os = "macos") {
        base.to_owned() // Preserve existing warmed Mac caches and consumers.
    } else {
        base.join(format!(
            "{}-{}",
            std::env::consts::OS,
            std::env::consts::ARCH
        ))
    }
}

pub(crate) fn workspace(ctx: &ContextPaths) -> Result<PathBuf> {
    let upstream = ctx.upstream().canonicalize()?;
    let owner = upstream
        .parent()
        .and_then(Path::parent)
        .context("Unexpected upstream layout")?
        .to_owned();
    ensure!(
        ctx.project.starts_with(&owner),
        "Native source cache must belong to this workspace"
    );
    Ok(owner)
}

pub(crate) fn revision() -> String {
    let source = format!("{}\n{}", ee_revision(), vu_revision());
    identify::hex(&identify::sha256(source.as_bytes()))
}

fn ee_revision() -> String {
    let source = format!("{RUNTIME_REV}\n{}", source_patch::EE_CODEGEN_PATCH);
    identify::hex(&identify::sha256(source.as_bytes()))
}

fn vu_revision() -> String {
    let source = format!("{RUNTIME_REV}\n{}", source_patch::VU_CODEGEN_PATCH);
    identify::hex(&identify::sha256(source.as_bytes()))
}

#[cfg(test)]
mod layout_tests {
    use super::*;

    #[test]
    fn previous_windows_generators_are_used_until_the_compact_receipt_is_written() -> Result<()> {
        let base = std::env::temp_dir().join(format!(
            "ps2-reloaded-build-layout-{}-{}",
            std::process::id(),
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)?
                .as_nanos()
        ));
        let revision = revision();
        let parent = base.join("windows-x86_64");
        let compact = crate::gs_windows::compact_cache_slot(&parent, &revision)
            .join(WINDOWS_GENERATOR_BUILD_DIR);
        let previous = parent.join(&revision).join("adapted");
        assert_eq!(windows_directory(&base, &revision), compact);
        fs::create_dir_all(&previous)?;
        assert_eq!(windows_directory(&base, &revision), previous);
        fs::create_dir_all(&compact)?;
        fs::write(compact.join("eerecomp.exe"), b"partial owned build")?;
        assert_eq!(windows_directory(&base, &revision), previous);
        fs::write(compact.join("origin.json"), "{}")?;
        assert_eq!(windows_directory(&base, &revision), compact);
        assert!(previous.is_dir());
        fs::remove_dir_all(base)?;
        Ok(())
    }
}

pub(crate) fn prepare(ctx: &ContextPaths, log: &Path, cancel: &AtomicBool) -> Result<()> {
    if cfg!(windows) {
        let built = prepare_windows(ctx, cancel)?;
        eprintln!("Native generator build log: {}", built.log.display());
        return Ok(());
    }
    check_runtime_revision(ctx)?;
    // Synthetic projects share the existing bootstrap cache through a link.
    // Canonicalizing it keeps a single source/build/lock for those projects.
    let base = ctx
        .project
        .join(".work/native-tools")
        .canonicalize()
        .context("Run scripts/bootstrap.sh first")?;
    let owner = workspace(ctx)?;
    ensure!(
        ctx.project.starts_with(&owner) && base == owner.join(".work/native-tools"),
        "Recompiler cache must belong to this workspace"
    );
    let base = host_cache(&base);
    crate::gs_source::private_directory(&base)?;
    let guard = instance::single_at(&base.join("adapted.lock"))?;
    ensure!(
        guard.is_held(),
        "Another recompilation-tool build is active"
    );
    if cfg!(target_os = "macos") {
        let mut sign = Command::new("python3");
        sign.arg(ctx.project.join("scripts/sign_local_tools.py"));
        ensure!(
            run_logged(&mut sign, log, Some(Duration::from_secs(90)), cancel)?.success(),
            "Cannot prepare build tool signatures"
        );
    }
    let source = base.join("adapted-source");
    let build = base.join("adapted");
    if let Ok(meta) = fs::symlink_metadata(&build) {
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "Adapted build root must be a private directory"
        );
    }
    source_patch::stage_tools(&ctx.upstream(), &source)?;
    for (arguments, limit) in [
        (
            vec![
                "-S".into(),
                source.to_string_lossy().into_owned(),
                "-B".into(),
                build.to_string_lossy().into_owned(),
                "-G".into(),
                "Ninja".into(),
                "-DCMAKE_BUILD_TYPE=Release".into(),
                if cfg!(target_os = "linux") {
                    "-DCMAKE_CXX_COMPILER=clang++-19".into()
                } else {
                    "-DCMAKE_CXX_COMPILER=clang++".into()
                },
            ],
            60,
        ),
        (
            vec![
                "--build".into(),
                build.to_string_lossy().into_owned(),
                "--target".into(),
                "eerecomp".into(),
                "vurecomp".into(),
                "--parallel".into(),
                "4".into(),
            ],
            180,
        ),
    ] {
        let mut command = Command::new("cmake");
        if arguments.first().is_some_and(|arg| arg == "-S") {
            if cfg!(target_os = "linux") {
                command.arg("-DCMAKE_CXX_FLAGS=-stdlib=libc++");
            }
            if cfg!(target_os = "macos") {
                // CMake caches Ninja's absolute path. The shared generator
                // build outlives the synthetic projects that borrow it.
                command.arg(format!(
                    "-DCMAKE_MAKE_PROGRAM:FILEPATH={}",
                    owner.join(".tools/python/bin/ninja").display()
                ));
            }
        }
        command.args(arguments).env("PATH", tool_path(ctx)?);
        ensure!(
            run_logged(&mut command, log, Some(Duration::from_secs(limit)), cancel)?.success(),
            "Cannot build adapted recompilation tools; see {}",
            log.display()
        );
    }
    if cfg!(target_os = "macos") {
        let mut sign = Command::new("python3");
        sign.arg(ctx.project.join("scripts/sign_local_tools.py"))
            .args(["--runtime-tools", "--adapted"]);
        ensure!(
            run_logged(&mut sign, log, Some(Duration::from_secs(90)), cancel)?.success(),
            "Cannot sign adapted tools"
        );
    }
    let ee = build.join("eerecomp");
    let vu = build.join("vurecomp");
    ensure!(
        native_arch(&ee)? == std::env::consts::ARCH && native_arch(&vu)? == std::env::consts::ARCH,
        "Recompiler architecture differs from the host"
    );
    let origin = serde_json::json!({"runtime_rev":RUNTIME_REV,"generator_revision":revision(),"eerecomp_sha256":sha256(&ee)?,"vurecomp_sha256":sha256(&vu)?});
    fsx::write_atomic(
        &build.join("origin.json"),
        serde_json::to_vec_pretty(&origin)?,
    )?;
    Ok(())
}

pub(crate) fn refresh_ee(
    ctx: &ContextPaths,
    stage: &Path,
    id: &str,
    elf: &Path,
    log: &Path,
    cancel: &AtomicBool,
) -> Result<()> {
    let generated = stage.join("generated").join(id);
    let revision = ee_revision();
    if fs::read_to_string(generated.join("ee-generator.sha256"))
        .ok()
        .as_deref()
        == Some(revision.as_str())
    {
        return Ok(());
    }
    let game = stage.join("games").join(id);
    let entries = game.join("entries.txt");
    ensure!(
        entries.is_file(),
        "Missing original discovered EE entries; rebuild this game"
    );
    let mut command = Command::new(executable(ctx, "eerecomp"));
    command
        .arg(elf)
        .arg("--entries")
        .arg(entries)
        .arg("--out")
        .arg(generated);
    for part in ["modules", "overlays"] {
        if game.join(part).is_dir() {
            command.arg(format!("--{part}")).arg(game.join(part));
        }
    }
    ensure!(
        run_logged(&mut command, log, Some(Duration::from_secs(120)), cancel)?.success(),
        "EE regeneration failed; runner receipt was not updated"
    );
    Ok(())
}

pub(crate) fn refresh_vu(
    ctx: &ContextPaths,
    stage: &Path,
    id: &str,
    log: &Path,
    force: bool,
    cancel: &AtomicBool,
) -> Result<()> {
    let generated = stage.join("generated").join(id);
    let mut previous = vu_units(&generated)?;
    let table = "vu1_table.cpp";
    ensure!(
        previous.is_empty() || previous.contains(table),
        "Missing existing VU registry; rebuild this game from its ISO"
    );
    if !force
        && fs::read_to_string(generated.join("vu-generator.sha256")).ok() == Some(vu_revision())
    {
        return Ok(());
    }
    let recordings = stage.join("games").join(id).join("vu1");
    let count = if recordings.try_exists()? {
        let mut count = 0;
        for entry in fs::read_dir(&recordings)? {
            let entry = entry?;
            if entry
                .path()
                .extension()
                .is_none_or(|extension| extension != "bin")
            {
                continue;
            }
            ensure!(
                entry.file_type()?.is_file()
                    && entry
                        .file_name()
                        .to_str()
                        .is_some_and(crate::gs_incremental::recording_name)
                    && entry.metadata()?.len() == 16384,
                "Invalid cached VU recording: {}",
                entry.path().display()
            );
            count += 1;
        }
        count
    } else {
        0
    };
    if count == 0 {
        ensure!(
            previous.iter().all(|name| name == "vu1_table.cpp"),
            "Missing original VU recordings; rebuild this game from its ISO"
        );
        return Ok(());
    }
    let work = log
        .parent()
        .context("VU generator log has no work directory")?;
    let compiler = work.join(if cfg!(windows) {
        "vurecomp.exe"
    } else {
        "vurecomp"
    });
    fs::copy(executable(ctx, "vurecomp"), &compiler)?;
    if cfg!(target_os = "macos") {
        let status = Command::new("/usr/bin/codesign")
            .args(["--force", "--sign", "-"])
            .arg(&compiler)
            .status()?;
        ensure!(status.success(), "Cannot sign the local VU compiler copy");
    }
    let next = work.join("generated-vu");
    let mut translate = Command::new(&compiler);
    translate.arg(&recordings).arg(&next);
    eprintln!(
        "Compiling VU from {count} recordings. Log: {}",
        log.display()
    );
    ensure!(
        run_logged(&mut translate, log, None, cancel)?.success(),
        "VU compilation failed; see {}",
        log.display()
    );
    let registry = fs::read_to_string(next.join(table))?;
    if previous.contains(table) {
        let entries: BTreeSet<_> = registry.lines().collect();
        let original = fs::read_to_string(generated.join(table))?;
        ensure!(
            original
                .lines()
                .filter(|line| line.trim_start().starts_with("{0x"))
                .all(|line| entries.contains(line)),
            "VU recordings do not reproduce the existing registry; rebuild this game from its ISO"
        );
    }
    for name in vu_units(&next)? {
        let target = generated.join(&name);
        crate::gs_source::private_mutable_file(&target)?;
        let bytes = fs::read(next.join(&name))?;
        if fs::read(&target).ok().as_deref() != Some(bytes.as_slice()) {
            fsx::write_atomic(&target, bytes)?;
        }
        previous.remove(&name);
    }
    for name in previous {
        fs::remove_file(generated.join(name))?;
    }
    Ok(())
}

fn vu_units(generated: &Path) -> Result<BTreeSet<String>> {
    let mut units = BTreeSet::new();
    for entry in fs::read_dir(generated)? {
        let entry = entry?;
        let name = entry.file_name().to_string_lossy().into_owned();
        if name.starts_with("vu1_") && name.ends_with(".cpp") {
            crate::gs_source::private_mutable_file(&entry.path())?;
            units.insert(name);
        }
    }
    Ok(units)
}

pub(crate) fn mark_generated(stage: &Path, id: &str) -> Result<()> {
    let generated = stage.join("generated").join(id);
    fsx::write_atomic(&generated.join("ee-generator.sha256"), ee_revision())?;
    fsx::write_atomic(&generated.join("vu-generator.sha256"), vu_revision())?;
    Ok(())
}

#[cfg(all(test, unix))]
mod tests {
    use super::*;
    use std::{
        env,
        os::unix::fs::PermissionsExt,
        time::{SystemTime, UNIX_EPOCH},
    };

    #[test]
    fn rejects_unverified_sources_before_tool_preparation() {
        if let Some(root) = env::var_os("REA_TOOL_PREFLIGHT_CHILD") {
            let root = PathBuf::from(root);
            let ctx = ContextPaths::new(&root, None).unwrap();
            let error =
                prepare(&ctx, &root.join("prepare.log"), &AtomicBool::new(false)).unwrap_err();
            let expected = if env::var("REA_TOOL_PREFLIGHT_MODE").unwrap() == "wrong-pin" {
                "not pinned"
            } else {
                "local changes"
            };
            assert!(
                error.to_string().contains(expected),
                "Unexpected preflight error: {error:#}"
            );
            assert!(!root.join(".work/native-tools/adapted.lock").exists());
            return;
        }
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let stamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let work = root.join(".work").join(format!("tool-preflight-{stamp}"));
        for part in [
            "games",
            ".work/native-tools",
            "third_party/ps2-web-recomp",
            "bin",
        ] {
            fs::create_dir_all(work.join(part)).unwrap();
        }
        let git = work.join("bin/git");
        fs::write(&git, format!("#!/bin/sh\ncase \"$3\" in\nrev-parse) if [ \"$REA_TOOL_PREFLIGHT_MODE\" = wrong-pin ]; then printf '0000000000000000000000000000000000000000\\n'; else printf '{RUNTIME_REV}\\n'; fi;;\nstatus) printf ' M recomp/analysis.cpp\\n';;\n*) exit 9;;\nesac\n")).unwrap();
        fs::set_permissions(&git, fs::Permissions::from_mode(0o755)).unwrap();
        let mut statuses = Vec::new();
        for mode in ["wrong-pin", "dirty"] {
            let mut child = Command::new(env::current_exe().unwrap());
            child
                .args([
                    "--exact",
                    "native_tools::tests::rejects_unverified_sources_before_tool_preparation",
                    "--nocapture",
                ])
                .env_clear()
                .env("REA_TOOL_PREFLIGHT_CHILD", &work)
                .env("REA_TOOL_PREFLIGHT_MODE", mode)
                .env(
                    "PATH",
                    format!(
                        "{}:/usr/bin:/bin:/usr/sbin:/sbin",
                        work.join("bin").display()
                    ),
                )
                .env("LC_ALL", "C")
                .env("TMPDIR", &work)
                .env("PYTHONDONTWRITEBYTECODE", "1")
                .env("PYTHONNOUSERSITE", "1");
            let log = work.join(format!("{mode}.log"));
            let status = run_logged(
                &mut child,
                &log,
                Some(Duration::from_secs(10)),
                &AtomicBool::new(false),
            )
            .unwrap();
            statuses.push((mode, status.success(), fs::read_to_string(log).unwrap()));
        }
        fs::remove_dir_all(&work).unwrap();
        for (mode, passed, log) in statuses {
            assert!(passed, "Preflight {mode} failed: {log}");
        }
    }
}
