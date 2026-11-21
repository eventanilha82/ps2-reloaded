//! Original Direct3D shaders consumed by the original GSDevice12.
use crate::ContextPaths;
use anyhow::{Result, ensure};
use serde::Deserialize;
use std::{
    collections::BTreeMap,
    path::{Path, PathBuf},
};
#[derive(Deserialize)]
struct Pins {
    gs_direct3d12: Resources,
}
#[derive(Deserialize)]
struct Resources {
    source_commit: String,
    files: BTreeMap<String, String>,
}
pub(crate) fn prepare(
    ctx: &ContextPaths,
    source: &Path,
) -> Result<(PathBuf, BTreeMap<String, String>)> {
    let pin = toml::from_str::<Pins>(include_str!("../../../third_party/pins.toml"))?.gs_direct3d12;
    ensure!(
        pin.source_commit == "fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3",
        "Direct3D resources and GS revisions differ"
    );
    crate::gs_resources::stage(ctx, source, pin.files, "direct3d12-resources")
}
