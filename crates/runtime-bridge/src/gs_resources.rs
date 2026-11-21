//! Verified copies of original native shader resources, without a shader port.
use crate::{ContextPaths, gs_source, sha256};
use anyhow::{Result, ensure};
use rea_launcher::{fsx, identify};
use std::{
    collections::BTreeMap,
    fs,
    path::{Component, Path, PathBuf},
};
pub(crate) fn stage(
    ctx: &ContextPaths,
    source: &Path,
    files: BTreeMap<String, String>,
    cache_name: &str,
) -> Result<(PathBuf, BTreeMap<String, String>)> {
    ensure!(
        matches!(cache_name, "vulkan-resources" | "direct3d12-resources"),
        "Invalid native resource cache"
    );
    let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&files)?));
    let parent = gs_source::cache_base(ctx)?.join(cache_name);
    gs_source::private_directory(&parent)?;
    let output = parent.join(identity);
    gs_source::private_directory(&output)?;
    for (name, expected) in &files {
        ensure!(
            name.starts_with("shaders/")
                && Path::new(name)
                    .components()
                    .all(|c| matches!(c, Component::Normal(_))),
            "Invalid native shader resource path"
        );
        let original = source.join("bin/resources").join(name);
        let meta = fs::symlink_metadata(&original)?;
        ensure!(
            meta.is_file() && !meta.is_symlink() && sha256(&original)? == *expected,
            "Native shader resource differs from its pin: {name}"
        );
        let mut directory = output.clone();
        for part in Path::new(name).parent().unwrap().components() {
            directory.push(part);
            gs_source::private_directory(&directory)?;
        }
        let target = output.join(name);
        gs_source::private_mutable_file(&target)?;
        if target.try_exists()? {
            ensure!(
                sha256(&target)? == *expected,
                "Cached native shader resource changed: {name}"
            );
        } else {
            fsx::put_in_place(&target, |temporary| {
                fs::copy(&original, temporary).map(|_| ())
            })?;
        }
        ensure!(
            sha256(&original)? == *expected && sha256(&target)? == *expected,
            "Native shader resource changed during staging: {name}"
        );
    }
    Ok((output, files))
}
