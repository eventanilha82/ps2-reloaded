//! Original Vulkan resources from the verified GS source, with no shader port.
use crate::{ContextPaths, gs_source, sha256};
use anyhow::{Result, ensure};
use rea_launcher::{fsx, identify};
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
    let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&resources.files)?));
    let parent = gs_source::cache_base(ctx)?.join("vulkan-resources");
    gs_source::private_directory(&parent)?;
    let output = parent.join(identity);
    gs_source::private_directory(&output)?;
    for (name, expected) in &resources.files {
        ensure!(
            name.starts_with("shaders/")
                && Path::new(name)
                    .components()
                    .all(|c| matches!(c, Component::Normal(_))),
            "Invalid Vulkan resource path"
        );
        let original = source.join("bin/resources").join(name);
        let meta = fs::symlink_metadata(&original)?;
        ensure!(
            meta.is_file() && !meta.is_symlink() && sha256(&original)? == *expected,
            "Vulkan resource differs from its pin: {name}"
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
                "Cached Vulkan resource changed: {name}"
            );
        } else {
            fsx::put_in_place(&target, |temporary| {
                fs::copy(&original, temporary).map(|_| ())
            })?;
        }
        ensure!(
            sha256(&original)? == *expected && sha256(&target)? == *expected,
            "Vulkan resource changed during staging: {name}"
        );
    }
    Ok((output, resources.files))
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
