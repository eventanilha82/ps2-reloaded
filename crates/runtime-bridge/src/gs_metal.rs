//! Stage the pinned upstream GPU libraries; no emulator install or shader port.
use crate::{ContextPaths, gs_source, sha256};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify};
use serde::Deserialize;
use std::{
    collections::BTreeMap,
    fs,
    path::{Component, Path, PathBuf},
};

#[derive(Deserialize)]
struct Pins {
    gs_metal: Resources,
}
#[derive(Deserialize)]
struct Resources {
    source_commit: String,
    resources_dir: PathBuf,
    package_resources_dir: PathBuf,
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

// A present package input is authoritative. Never hide a damaged package by
// falling back to the developer app or a previously prepared cache.
fn resource_source(project: &Path, resources: &Resources) -> Result<PathBuf> {
    ensure!(
        !resources.package_resources_dir.as_os_str().is_empty()
            && resources
                .package_resources_dir
                .components()
                .all(|c| matches!(c, Component::Normal(_))),
        "Invalid packaged Metal resource directory"
    );
    let mut packaged = project.to_path_buf();
    let mut present = true;
    for component in resources.package_resources_dir.components() {
        packaged.push(component);
        match fs::symlink_metadata(&packaged) {
            Ok(meta) => ensure!(
                meta.is_dir() && !meta.is_symlink(),
                "Packaged Metal resource path contains a link or non-directory"
            ),
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => {
                present = false;
                break;
            }
            Err(error) => return Err(error).context("Cannot inspect packaged Metal resources"),
        }
    }
    let source = if present {
        let mut names = Vec::new();
        for entry in fs::read_dir(&packaged)? {
            let entry = entry?;
            ensure!(
                entry.file_type()?.is_file(),
                "Invalid packaged Metal resource"
            );
            names.push(
                entry
                    .file_name()
                    .into_string()
                    .map_err(|_| anyhow::anyhow!("Packaged Metal resource name must be UTF-8"))?,
            );
        }
        names.sort();
        ensure!(
            names == resources.files.keys().cloned().collect::<Vec<_>>(),
            "Packaged Metal resource inventory differs from its pin"
        );
        packaged
    } else {
        project.join(&resources.resources_dir)
    };
    for (name, expected) in &resources.files {
        ensure!(
            matches!(
                name.as_str(),
                "default.metallib" | "Metal22.metallib" | "Metal23.metallib"
            ),
            "Unexpected Metal resource path"
        );
        let path = source.join(name);
        let meta = fs::symlink_metadata(&path)?;
        ensure!(
            meta.is_file() && !meta.is_symlink(),
            "Metal resource must be a regular file"
        );
        ensure!(
            sha256(&path)? == *expected,
            "Metal resource differs from its pin: {name}"
        );
    }
    Ok(source)
}

pub(crate) fn prepare(ctx: &ContextPaths) -> Result<(PathBuf, BTreeMap<String, String>)> {
    let pins: Pins = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let resources = pins.gs_metal;
    ensure!(
        resources.source_commit == "fd9d310ccbb6b8b62c976da8886a3c8fd3a10ff3",
        "Metal shaders and GS source revisions differ"
    );
    let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&resources.files)?));
    let source = resource_source(&ctx.project, &resources)?;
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

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    struct Temporary(PathBuf);
    impl Temporary {
        fn new() -> Self {
            static NEXT: std::sync::atomic::AtomicU64 = std::sync::atomic::AtomicU64::new(0);
            let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../.work/metal-input-tests");
            fs::create_dir_all(&root).unwrap();
            let path = root.join(format!(
                "{}-{}-{} d'Ação",
                std::process::id(),
                NEXT.fetch_add(1, std::sync::atomic::Ordering::Relaxed),
                SystemTime::now()
                    .duration_since(UNIX_EPOCH)
                    .unwrap()
                    .as_nanos()
            ));
            fs::create_dir(&path).unwrap();
            Self(path)
        }
    }
    impl Drop for Temporary {
        fn drop(&mut self) {
            fs::remove_dir_all(&self.0).unwrap();
        }
    }
    fn fixture(project: &Path) -> Result<Resources> {
        let mut files = BTreeMap::new();
        let directory = project.join("installed");
        fs::create_dir(&directory)?;
        for name in ["default.metallib", "Metal22.metallib", "Metal23.metallib"] {
            let path = directory.join(name);
            fs::write(&path, format!("Own synthetic resource {name}"))?;
            files.insert(name.into(), sha256(&path)?);
        }
        Ok(Resources {
            source_commit: "own".into(),
            resources_dir: "installed".into(),
            package_resources_dir: "share/metal".into(),
            files,
        })
    }
    fn package(project: &Path, resources: &Resources) -> Result<PathBuf> {
        let destination = project.join(&resources.package_resources_dir);
        fs::create_dir_all(&destination)?;
        for name in resources.files.keys() {
            fs::copy(
                project.join(&resources.resources_dir).join(name),
                destination.join(name),
            )?;
        }
        Ok(destination)
    }
    #[test]
    fn packaged_resources_work_without_the_developer_app_and_never_hide_tampering() -> Result<()> {
        let temporary = Temporary::new();
        let resources = fixture(&temporary.0)?;
        assert_eq!(
            resource_source(&temporary.0, &resources)?,
            temporary.0.join("installed")
        );
        let packaged = package(&temporary.0, &resources)?;
        assert_eq!(resource_source(&temporary.0, &resources)?, packaged);
        fs::rename(
            temporary.0.join("installed"),
            temporary.0.join("saved-installed"),
        )?;
        assert_eq!(resource_source(&temporary.0, &resources)?, packaged);
        fs::rename(
            temporary.0.join("saved-installed"),
            temporary.0.join("installed"),
        )?;
        fs::write(packaged.join("default.metallib"), "changed own data")?;
        assert!(
            resource_source(&temporary.0, &resources)
                .unwrap_err()
                .to_string()
                .contains("differs from its pin")
        );
        fs::copy(
            temporary.0.join("installed/default.metallib"),
            packaged.join("default.metallib"),
        )?;
        fs::write(packaged.join("unexpected"), "own extra")?;
        assert!(resource_source(&temporary.0, &resources).is_err());
        fs::remove_file(packaged.join("unexpected"))?;
        fs::remove_file(packaged.join("Metal22.metallib"))?;
        assert!(resource_source(&temporary.0, &resources).is_err());
        Ok(())
    }
    #[cfg(unix)]
    #[test]
    fn packaged_resource_links_are_refused_with_valid_developer_fallback() -> Result<()> {
        use std::os::unix::fs::symlink;
        let temporary = Temporary::new();
        let resources = fixture(&temporary.0)?;
        let packaged = package(&temporary.0, &resources)?;
        fs::remove_file(packaged.join("default.metallib"))?;
        symlink(
            temporary.0.join("installed/default.metallib"),
            packaged.join("default.metallib"),
        )?;
        assert!(resource_source(&temporary.0, &resources).is_err());
        fs::remove_file(packaged.join("default.metallib"))?;
        fs::copy(
            temporary.0.join("installed/default.metallib"),
            packaged.join("default.metallib"),
        )?;
        fs::rename(temporary.0.join("share"), temporary.0.join("own-share"))?;
        symlink(temporary.0.join("own-share"), temporary.0.join("share"))?;
        assert!(resource_source(&temporary.0, &resources).is_err());
        fs::remove_file(temporary.0.join("share"))?;
        fs::create_dir(temporary.0.join("empty-own-share"))?;
        symlink(
            temporary.0.join("empty-own-share"),
            temporary.0.join("share"),
        )?;
        assert!(resource_source(&temporary.0, &resources).is_err());
        Ok(())
    }
}
