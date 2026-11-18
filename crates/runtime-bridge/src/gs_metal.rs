//! Stage the pinned upstream GPU libraries; no emulator install or shader port.
use crate::{ContextPaths, gs_source, sha256};
use anyhow::{Result, ensure};
use rea_launcher::{fsx, identify};
use serde::Deserialize;
use std::{collections::BTreeMap, fs, path::PathBuf};

#[derive(Deserialize)]
struct Pins {
    gs_metal: Resources,
}
#[derive(Deserialize)]
struct Resources {
    source_commit: String,
    resources_dir: PathBuf,
    files: BTreeMap<String, String>,
}

pub(crate) fn verify_inventory(files: &BTreeMap<String, String>) -> Result<()> {
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    ensure!(
        *files == pins.gs_metal.files,
        "Native GS Metal resource inventory differs from the pinned shaders"
    );
    Ok(())
}

pub(crate) fn prepare(ctx: &ContextPaths) -> Result<(PathBuf, BTreeMap<String, String>)> {
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let resources = pins.gs_metal;
    ensure!(
        resources.source_commit == "fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3",
        "Metal shaders and GS source revisions differ"
    );
    let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&resources.files)?));
    let source = ctx.project.join(&resources.resources_dir);
    let parent = gs_source::cache_base(ctx)?.join("metal-resources");
    gs_source::private_directory(&parent)?;
    let output = parent.join(identity);
    gs_source::private_directory(&output)?;
    for (name, expected) in &resources.files {
        ensure!(
            matches!(
                name.as_str(),
                "default.metallib" | "Metal22.metallib" | "Metal23.metallib"
            ),
            "Unexpected Metal resource path"
        );
        let original = source.join(name);
        ensure!(
            sha256(&original)? == *expected,
            "Metal resource differs from its pin: {name}"
        );
        let target = output.join(name);
        gs_source::private_mutable_file(&target)?;
        if target.try_exists()? {
            ensure!(
                sha256(&target)? == *expected,
                "Cached Metal resource changed: {name}"
            );
        } else {
            fsx::put_in_place(&target, |temporary| {
                fs::copy(&original, temporary).map(|_| ())
            })?;
        }
        ensure!(
            sha256(&original)? == *expected && sha256(&target)? == *expected,
            "Metal resource changed during staging: {name}"
        );
    }
    Ok((output, resources.files))
}
