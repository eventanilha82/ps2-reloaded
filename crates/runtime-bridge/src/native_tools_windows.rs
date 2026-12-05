//! Installed Windows toolchain -> existing EE/VU generators; no guest execution.
use crate::{
    ContextPaths, RUNTIME_REV, check_runtime_revision, gs_source, gs_windows, native_arch, sha256,
    source_patch,
};
use anyhow::{Result, ensure};
use rea_launcher::{fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    path::{Path, PathBuf},
    sync::atomic::{AtomicBool, Ordering},
};

#[derive(Debug, Serialize)]
pub struct Build {
    pub directory: PathBuf,
    pub source: PathBuf,
    pub log: PathBuf,
    pub origin: PathBuf,
    pub eerecomp: PathBuf,
    pub vurecomp: PathBuf,
    pub generator_revision: String,
    pub inputs_sha256: String,
    pub source_tree_sha256: String,
    pub executable_sha256: BTreeMap<String, String>,
    pub configured_md_units: usize,
    pub reused: bool,
}
#[derive(Deserialize, Serialize)]
struct Origin {
    format: u32,
    inputs: serde_json::Value,
    source: gs_source::Tree,
    executable_sha256: BTreeMap<String, String>,
    configured_md_units: usize,
}

pub fn prepare(ctx: &ContextPaths, cancel: &AtomicBool) -> Result<Build> {
    ensure!(
        cfg!(all(windows, target_arch = "x86_64")),
        "Native EE/VU generators require a native Windows x86_64 build host"
    );
    check_runtime_revision(ctx)?;
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "Native generator preparation cancelled"
    );
    let owner = super::workspace(ctx)?;
    ensure!(
        ctx.project.starts_with(&owner),
        "Native generator cache must belong to its source workspace"
    );
    let mut base = ctx.project.clone();
    for part in [".work", "native-tools", "windows-x86_64"] {
        base.push(part);
        gs_source::private_directory(&base)?;
    }
    let revision = super::revision();
    base = gs_windows::compact_build_slot(&base, &revision);
    gs_source::private_directory(&base)?;
    let lock = base.join("build.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Another native generator build is active");
    gs_windows::claim_build_slot(&base, &revision)?;
    let source = base.join("adapted-source");
    let directory = base.join(super::WINDOWS_GENERATOR_BUILD_DIR);
    gs_source::private_directory(&directory)?;
    gs_source::private_tree(&directory)?;
    if source.exists() {
        gs_source::private_tree(&source)?;
    }
    let prefix = base.join("prefix");
    gs_source::private_directory(&prefix)?;
    let log = base.join("build.log");
    gs_source::private_mutable_file(&log)?;
    let origin = directory.join("origin.json");
    gs_source::private_mutable_file(&origin)?;
    let toolchain = gs_windows::toolchain(ctx)?;
    let adapter = [
        include_bytes!("native_tools_windows.rs").as_slice(),
        include_bytes!("native_tools.rs"),
        include_bytes!("source_patch.rs"),
        include_bytes!("gs_windows.rs"),
    ]
    .concat();
    let inputs = serde_json::json!({"format":1, "runtime_rev":RUNTIME_REV, "generator_revision":super::revision(), "adapter_sha256":identify::hex(&identify::sha256(&adapter)), "toolchain":toolchain});
    let inputs_sha256 = identify::hex(&identify::sha256(&serde_json::to_vec(&inputs)?));
    let mut reused = false;
    let mut reused_source = None;
    if origin.is_file() {
        let old = read_cached(&source, &directory, &origin, cancel)?;
        reused = old.inputs == inputs;
        if reused {
            reused_source = Some(old.source);
        }
    }
    source_patch::stage_tools(&ctx.upstream(), &source)?;
    let tree = gs_source::fingerprint(&source, 8192, 256 * 1024 * 1024, cancel)?;
    if let Some(expected) = reused_source {
        ensure!(
            tree == expected,
            "Native generator source derivation changed under the same inputs"
        );
    }
    gs_windows::verify_toolchain(&toolchain)?;
    if !reused {
        gs_windows::checked_run(
            ctx,
            &base,
            &toolchain,
            &gs_windows::configure_args(&source, &directory, &prefix, &toolchain)?,
            &log,
            90,
            cancel,
        )?;
        gs_windows::checked_run(
            ctx,
            &base,
            &toolchain,
            &[
                "--build".into(),
                gs_windows::cmake_path(&directory)?,
                "--target".into(),
                "eerecomp".into(),
                "vurecomp".into(),
                "--parallel".into(),
                "4".into(),
            ],
            &log,
            240,
            cancel,
        )?;
    }
    gs_windows::verify_toolchain(&toolchain)?;
    check_runtime_revision(ctx)?;
    ensure!(
        gs_source::fingerprint(&source, 8192, 256 * 1024 * 1024, cancel)? == tree,
        "Native generator sources changed during compilation"
    );
    let mut executable_sha256 = BTreeMap::new();
    for name in ["eerecomp", "vurecomp"] {
        let executable = directory.join(format!("{name}.exe"));
        ensure!(
            native_arch(&executable)? == "x86_64",
            "Generator executable is not native AMD64"
        );
        executable_sha256.insert(name.into(), sha256(&executable)?);
    }
    let configured_md_units = gs_windows::crt_units(&directory)?;
    let record = Origin {
        format: 1,
        inputs,
        source: tree,
        executable_sha256: executable_sha256.clone(),
        configured_md_units,
    };
    fsx::write_atomic(&origin, serde_json::to_vec_pretty(&record)?)?;
    ensure!(
        directory == super::directory(ctx),
        "Native generator cache differs from its consumers"
    );
    Ok(Build {
        eerecomp: directory.join("eerecomp.exe"),
        vurecomp: directory.join("vurecomp.exe"),
        directory,
        source,
        log,
        origin,
        generator_revision: super::revision(),
        inputs_sha256,
        source_tree_sha256: record.source.sha256,
        executable_sha256,
        configured_md_units,
        reused,
    })
}

// Same validation for warm preparation and read-only inspection.
fn read_cached(
    source: &Path,
    directory: &Path,
    origin: &Path,
    cancel: &AtomicBool,
) -> Result<Origin> {
    let old: Origin = serde_json::from_slice(&fs::read(origin)?)?;
    ensure!(
        old.format == 1 && old.executable_sha256.len() == 2,
        "Unsupported native generator receipt"
    );
    ensure!(
        gs_source::fingerprint(source, 8192, 256 * 1024 * 1024, cancel)? == old.source,
        "Cached native generator sources changed; inspect them before reuse"
    );
    for name in ["eerecomp", "vurecomp"] {
        let executable = directory.join(format!("{name}.exe"));
        ensure!(
            old.executable_sha256.get(name) == Some(&sha256(&executable)?),
            "Cached native generator executable changed; inspect it before reuse"
        );
        ensure!(
            native_arch(&executable)? == "x86_64",
            "Cached generator is not native AMD64"
        );
    }
    Ok(old)
}
pub(super) fn inspect_cached(directory: &Path, cancel: &AtomicBool) -> Result<()> {
    let source = directory.with_file_name("adapted-source");
    gs_source::private_tree(directory)?;
    gs_source::private_tree(&source)?;
    let old = read_cached(&source, directory, &directory.join("origin.json"), cancel)?;
    ensure!(
        old.inputs["runtime_rev"] == RUNTIME_REV
            && old.inputs["generator_revision"] == super::revision(),
        "Native generator receipt uses another runtime/generator revision"
    );
    Ok(())
}
