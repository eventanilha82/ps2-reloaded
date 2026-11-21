//! Original Vulkan resources from the verified GS source, with no shader port.
use crate::{ContextPaths, gs_source, sha256};
use anyhow::{Result, ensure};
use serde::{Deserialize, Serialize};
use std::sync::atomic::AtomicBool;
use std::{
    collections::BTreeMap,
    fs,
    path::{Component, Path, PathBuf},
};

#[derive(Deserialize)]
struct Pins {
    gs_vulkan: Resources,
}
#[derive(Deserialize)]
struct Resources {
    source_commit: String,
    files: BTreeMap<String, String>,
    shaderc: CompilerPin,
}

pub(crate) fn verify_inventory(files: &BTreeMap<String, String>) -> Result<()> {
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    ensure!(
        *files == pins.gs_vulkan.files,
        "Native Vulkan resource inventory differs from its pin"
    );
    Ok(())
}

pub(crate) fn prepare(
    ctx: &ContextPaths,
    source: &Path,
) -> Result<(PathBuf, BTreeMap<String, String>)> {
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let resources = pins.gs_vulkan;
    ensure!(
        resources.source_commit == "fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3",
        "Vulkan resources and GS source revisions differ"
    );
    crate::gs_resources::stage(ctx, source, resources.files, "vulkan-resources")
}

#[derive(Deserialize)]
struct CompilerPin {
    source_dir: PathBuf,
    files: u64,
    bytes: u64,
    tree_sha256: String,
    api_sha256: String,
}
#[derive(Debug, Eq, PartialEq, Serialize)]
pub(crate) struct CompilerSource {
    pub source: PathBuf,
    pub tree_sha256: String,
    pub api_sha256: String,
}
pub(crate) fn compiler_source(ctx: &ContextPaths, cancel: &AtomicBool) -> Result<CompilerSource> {
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let pin = pins.gs_vulkan.shaderc;
    ensure!(
        !pin.source_dir.as_os_str().is_empty()
            && pin
                .source_dir
                .components()
                .all(|part| matches!(part, Component::Normal(_))),
        "Invalid native shader compiler source path"
    );
    let mut source = ctx.project.clone();
    for part in pin.source_dir.components() {
        source.push(part);
        let meta = fs::symlink_metadata(&source).map_err(|error| anyhow::anyhow!(
            "Prepare the pinned Shaderc source with scripts/prepare_gs_vulkan.py before Vulkan builds: {error}"))?;
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "Shaderc source path must not contain a link"
        );
    }
    gs_source::verify_pinned_tree(&source, pin.files, pin.bytes, &pin.tree_sha256, cancel)?;
    ensure!(
        sha256(&source.join("libshaderc/src/shaderc.cc"))? == pin.api_sha256,
        "Shaderc C API source differs from its pin"
    );
    Ok(CompilerSource {
        source,
        tree_sha256: pin.tree_sha256,
        api_sha256: pin.api_sha256,
    })
}
