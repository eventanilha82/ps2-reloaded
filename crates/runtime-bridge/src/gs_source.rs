//! Verify and stage the pinned GS source archive; never edit a checkout.
use crate::{ContextPaths, run_logged, sha256, source_patch, tool_path};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    io::Read,
    path::{Path, PathBuf},
    process::Command,
    sync::atomic::{AtomicBool, Ordering},
    time::{Duration, SystemTime, UNIX_EPOCH},
};

const RECIPE: &str = include_str!("../../../native/gs_wgpu/source.json");
const PINS: &str = include_str!("../../../third_party/pins.toml");
const MAX_ARCHIVE_BYTES: u64 = 32 * 1024 * 1024;

#[derive(Deserialize)]
struct Recipe {
    format: u32,
    pcsx2_commit: String,
    archive_sha256: String,
    root: String,
    files: u64,
    bytes: u64,
    tree_sha256: String,
    helpers: Vec<Helper>,
    helpers_output_sha256: String,
}
#[derive(Deserialize)]
struct Helper {
    source: String,
    signature: String,
    source_sha256: String,
    function_sha256: String,
}

#[derive(Debug, Serialize)]
pub struct Prepared {
    pub source: PathBuf,
    pub helpers: PathBuf,
    pub frontend: PathBuf,
}

fn frontend_path(source: &Path) -> Result<PathBuf> {
    Ok(source
        .parent()
        .context("GS source has no cache parent")?
        .join("overrides")
        .join(digest(source_patch::GS_FRONTEND_PATCH))
        .join("GSRendererHW.cpp"))
}

fn verify_frontend(source: &Path) -> Result<()> {
    let path = frontend_path(source)?;
    for parent in [
        path.parent().unwrap(),
        path.parent().unwrap().parent().unwrap(),
    ] {
        let meta = fs::symlink_metadata(parent)?;
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "GS frontend parent must be private"
        );
    }
    regular_or_absent(&path)?;
    ensure!(
        fs::read_to_string(path)? == source_patch::gs_frontend(source)?,
        "GS frontend override differs from its audited result"
    );
    Ok(())
}

fn digest(bytes: impl AsRef<[u8]>) -> String {
    identify::hex(&identify::sha256(bytes.as_ref()))
}

fn recipe() -> Result<Recipe> {
    let recipe: Recipe = serde_json::from_str(RECIPE)?;
    let pins: toml::Value = toml::from_str(PINS)?;
    let pin = pins["reference"]
        .as_array()
        .context("Missing GS source pin")?
        .iter()
        .find(|p| p["name"].as_str() == Some("pcsx2-gs-metal-proof"))
        .context("Missing GS source pin")?;
    ensure!(
        recipe.format == 1
            && pin["commit"].as_str() == Some(&recipe.pcsx2_commit)
            && pin["source_sha256"].as_str() == Some(&recipe.archive_sha256)
            && recipe.root == format!("pcsx2-{}", recipe.pcsx2_commit),
        "GS source recipe differs from its pin"
    );
    Ok(recipe)
}

pub(crate) fn private_directory(path: &Path) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(meta) => ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "GS cache must be a private directory: {}",
            path.display()
        ),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => fs::create_dir(path)?,
        Err(error) => return Err(error.into()),
    }
    Ok(())
}

pub(crate) fn regular_or_absent(path: &Path) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(meta) => ensure!(
            meta.is_file() && !meta.is_symlink(),
            "GS cache file must not be a link or directory: {}",
            path.display()
        ),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => {}
        Err(error) => return Err(error.into()),
    }
    Ok(())
}

pub(crate) fn cache_base(ctx: &ContextPaths) -> Result<PathBuf> {
    let mut path = ctx.project.clone();
    for part in [".work", "gs-wgpu"] {
        path.push(part);
        private_directory(&path)?;
    }
    Ok(path)
}

pub(crate) fn private_mutable_file(path: &Path) -> Result<()> {
    regular_or_absent(path)?;
    if let Ok(meta) = fs::symlink_metadata(path) {
        #[cfg(unix)]
        {
            use std::os::unix::fs::MetadataExt;
            ensure!(
                meta.nlink() == 1,
                "Mutable GS cache file must not be a hardlink: {}",
                path.display()
            );
        }
        #[cfg(not(unix))]
        {
            let _ = meta;
            anyhow::bail!("GS cache writes require the pending Windows hardlink guard");
        }
    }
    Ok(())
}

pub(crate) fn command(ctx: &ContextPaths, base: &Path, program: &str) -> Result<Command> {
    for part in ["home", "tmp", "cache"] {
        private_directory(&base.join(part))?;
    }
    let mut command = Command::new(program);
    command
        .env_clear()
        .env("PATH", tool_path(ctx)?)
        .env("HOME", base.join("home"))
        .env("TMPDIR", base.join("tmp"))
        .env("XDG_CACHE_HOME", base.join("cache"))
        .env("LANG", "en_US.UTF-8");
    Ok(command)
}

#[derive(Debug, PartialEq)]
struct Tree {
    files: u64,
    bytes: u64,
    sha256: String,
}

fn fingerprint(root: &Path, max_files: u64, max_bytes: u64, cancel: &AtomicBool) -> Result<Tree> {
    fn walk(
        root: &Path,
        directory: &Path,
        rows: &mut BTreeMap<String, String>,
        bytes: &mut u64,
        max_files: u64,
        max_bytes: u64,
        cancel: &AtomicBool,
    ) -> Result<()> {
        ensure!(
            !cancel.load(Ordering::Relaxed),
            "GS source verification cancelled"
        );
        ensure!(
            fs::symlink_metadata(directory)?.is_dir(),
            "GS source root must be a directory"
        );
        for entry in fs::read_dir(directory)? {
            let path = entry?.path();
            let meta = fs::symlink_metadata(&path)?;
            ensure!(!meta.is_symlink(), "GS source contains a symlink");
            if meta.is_dir() {
                walk(root, &path, rows, bytes, max_files, max_bytes, cancel)?;
            } else {
                ensure!(
                    meta.is_file(),
                    "GS source contains an unsupported file type"
                );
                *bytes = bytes
                    .checked_add(meta.len())
                    .context("GS source size overflow")?;
                ensure!(
                    *bytes <= max_bytes && (rows.len() as u64) < max_files,
                    "GS source exceeds its pinned size/count"
                );
                let name = path
                    .strip_prefix(root)?
                    .components()
                    .map(|p| {
                        p.as_os_str()
                            .to_str()
                            .context("GS source path must be UTF-8")
                    })
                    .collect::<Result<Vec<_>>>()?
                    .join("/");
                rows.insert(name, sha256(&path)?);
            }
        }
        Ok(())
    }
    let mut rows = BTreeMap::new();
    let mut bytes = 0;
    walk(
        root, root, &mut rows, &mut bytes, max_files, max_bytes, cancel,
    )?;
    let entries = rows
        .iter()
        .map(|(name, hash)| format!("{name}\0{hash}\n"))
        .collect::<String>();
    Ok(Tree {
        files: rows.len() as u64,
        bytes,
        sha256: digest(entries),
    })
}

fn verify(source: &Path, recipe: &Recipe, cancel: &AtomicBool) -> Result<()> {
    let tree = fingerprint(source, recipe.files, recipe.bytes, cancel)?;
    ensure!(
        tree.files == recipe.files
            && tree.bytes == recipe.bytes
            && tree.sha256 == recipe.tree_sha256,
        "GS source cache differs from the pinned archive; inspect it before reuse"
    );
    Ok(())
}

fn extract_function(source: &str, helper: &Helper) -> Result<String> {
    ensure!(
        digest(source) == helper.source_sha256,
        "GS helper source differs from its pin"
    );
    let signature = format!("\n{}", helper.signature);
    ensure!(
        source.matches(&signature).count() == 1,
        "GS helper signature changed"
    );
    let first = source.find(&signature).context("Missing GS helper")? + 1;
    let last = source[first..]
        .find("\n}\n")
        .context("Missing GS helper end")?
        + first
        + 3;
    let function = &source[first..last];
    ensure!(
        digest(function) == helper.function_sha256,
        "GS helper body differs from its pin"
    );
    Ok(function.to_owned())
}

fn helpers(source: &Path, recipe: &Recipe) -> Result<String> {
    let mut output = String::from(
        "// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team\n// SPDX-License-Identifier: GPL-3.0-or-later\n// Extracted unchanged from the pinned source.\n#include \"GS/GSExtra.h\"\n#include \"common/StringUtil.h\"\n#include \"SIO/Pad/Pad.h\"\n#include \"SIO/Memcard/MemoryCardFile.h\"\n#include \"GS/Renderers/Common/GSRenderer.h\"\n\n",
    );
    for helper in &recipe.helpers {
        output.push_str(&extract_function(
            &fs::read_to_string(source.join(&helper.source))?,
            helper,
        )?);
        output.push('\n');
    }
    ensure!(
        digest(&output) == recipe.helpers_output_sha256,
        "GS helper output differs from its pin"
    );
    Ok(output)
}

/// Stage the exact archive in a private cache and validate all source files.
/// A modified warm tree is refused rather than overwritten. No download occurs.
pub fn prepare(ctx: &ContextPaths, archive: &Path, cancel: &AtomicBool) -> Result<Prepared> {
    let recipe = recipe()?;
    let mut bytes = Vec::new();
    ensure!(
        fs::metadata(archive)?.is_file(),
        "GS source archive must be a regular file"
    );
    fs::File::open(archive)
        .context("Pinned PCSX2 source archive is missing")?
        .take(MAX_ARCHIVE_BYTES + 1)
        .read_to_end(&mut bytes)?;
    ensure!(
        bytes.len() as u64 <= MAX_ARCHIVE_BYTES && digest(&bytes) == recipe.archive_sha256,
        "PCSX2 source archive differs from its pin"
    );
    let mut base = cache_base(ctx)?;
    for part in ["source", &recipe.archive_sha256] {
        base.push(part);
        private_directory(&base)?;
    }
    let lock = base.join("prepare.lock");
    regular_or_absent(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Cannot lock the GS source cache");
    let source = base.join(&recipe.root);
    if fs::symlink_metadata(&source).is_err() {
        let unique = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let stage = base.join(format!("unpack-{}-{unique}", std::process::id()));
        fs::create_dir(&stage)?;
        let archive_copy = stage.join("source.tar.gz");
        fsx::write_atomic(&archive_copy, &bytes)?;
        let log = base.join("extract.log");
        private_mutable_file(&log)?;
        let mut tar = command(ctx, &stage, "tar")?;
        tar.arg("-xf").arg(&archive_copy).arg("-C").arg(&stage);
        ensure!(
            run_logged(&mut tar, &log, Some(Duration::from_secs(60)), cancel)?.success(),
            "Cannot extract pinned GS source; see {}",
            log.display()
        );
        let unpacked = stage.join(&recipe.root);
        verify(&unpacked, &recipe, cancel)?;
        fs::rename(unpacked, &source)?;
        fs::remove_dir_all(stage)?; // Only this freshly created unpacking directory.
    }
    verify(&source, &recipe, cancel)?;
    let frontend = source_patch::gs_frontend(&source)?;
    let frontend_path = frontend_path(&source)?;
    private_directory(frontend_path.parent().unwrap().parent().unwrap())?;
    private_directory(frontend_path.parent().unwrap())?;
    regular_or_absent(&frontend_path)?;
    if fs::read_to_string(&frontend_path).ok().as_deref() != Some(&frontend) {
        fsx::write_atomic(&frontend_path, &frontend)?;
    }
    let helper_path = base.join("gs_helpers.cpp");
    regular_or_absent(&helper_path)?;
    fsx::write_atomic(&helper_path, helpers(&source, &recipe)?)?;
    let origin = base.join("origin.json");
    regular_or_absent(&origin)?;
    fsx::write_atomic(
        &origin,
        serde_json::to_vec_pretty(&serde_json::json!({
            "format":1,"pcsx2_commit":recipe.pcsx2_commit,"archive_sha256":recipe.archive_sha256,
            "files_verified":recipe.files,"bytes_verified":recipe.bytes,"tree_sha256":recipe.tree_sha256,
            "helpers_sha256":recipe.helpers_output_sha256,"recipe_sha256":digest(RECIPE),"source_files_changed":0,
            "active_source_overrides":1,"frontend_source":source_patch::GS_FRONTEND_PATH,
            "frontend_patch_sha256":digest(source_patch::GS_FRONTEND_PATCH),"frontend_sha256":digest(&frontend)
        }))?,
    )?;
    Ok(Prepared {
        source,
        helpers: helper_path,
        frontend: frontend_path,
    })
}

/// Recheck source identity after external build tools have run.
pub fn verify_prepared(source: &Path, cancel: &AtomicBool) -> Result<()> {
    verify(source, &recipe()?, cancel)?;
    verify_frontend(source)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn source_recipe_agrees_with_the_pinned_archive() -> Result<()> {
        recipe().map(|_| ())
    }

    #[test]
    fn helpers_require_the_exact_original_function() -> Result<()> {
        let source = "// Own fixture\nint sample()\n{\n\tif (true) { return 7; }\n}\n";
        let body = "int sample()\n{\n\tif (true) { return 7; }\n}\n";
        let helper = Helper {
            source: String::new(),
            signature: "int sample(".into(),
            source_sha256: digest(source),
            function_sha256: digest(body),
        };
        assert_eq!(extract_function(source, &helper)?, body);
        assert!(extract_function(&source.replace('7', "8"), &helper).is_err());
        let wrong = Helper {
            function_sha256: digest("wrong extraction"),
            ..helper
        };
        assert!(extract_function(source, &wrong).is_err());
        Ok(())
    }

    #[test]
    fn file_tree_detects_changes_missing_and_extra_files() -> Result<()> {
        let base = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../.work/gs-source-tests");
        fs::create_dir_all(&base)?;
        let unique = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let root = base.join(format!("{}-{unique} espaço d'água", std::process::id()));
        fs::create_dir(&root)?;
        let cancel = AtomicBool::new(false);
        fs::write(root.join("b"), "two")?;
        fs::write(root.join("a"), "one")?;
        let original = fingerprint(&root, 2, 6, &cancel)?;
        assert_eq!(original.files, 2);
        fs::write(root.join("a"), "six")?;
        assert_ne!(original, fingerprint(&root, 2, 6, &cancel)?);
        fs::remove_file(root.join("b"))?;
        assert_ne!(original, fingerprint(&root, 2, 6, &cancel)?);
        fs::write(root.join("b"), "two")?;
        fs::write(root.join("extra"), "")?;
        assert!(fingerprint(&root, 2, 6, &cancel).is_err());
        fs::remove_file(root.join("extra"))?;
        #[cfg(unix)]
        {
            std::os::unix::fs::symlink(root.join("a"), root.join("link"))?;
            assert!(fingerprint(&root, 4, 12, &cancel).is_err());
        }
        cancel.store(true, Ordering::Relaxed);
        assert!(fingerprint(&root, 4, 12, &cancel).is_err());
        fs::remove_dir_all(root)?;
        Ok(())
    }
}
