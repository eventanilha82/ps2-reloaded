//! Bind an AOT archive to the runtime headers used by its successful build.
use crate::sha256;
use anyhow::{Context, Result, ensure};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    path::{Path, PathBuf},
};

pub(crate) fn collect(
    root: &Path,
    directory: &Path,
    files: &mut BTreeMap<String, String>,
) -> Result<()> {
    fn walk(
        root: &Path,
        directory: &Path,
        files: &mut BTreeMap<String, String>,
        seen: &mut std::collections::BTreeSet<PathBuf>,
    ) -> Result<()> {
        ensure!(
            seen.insert(directory.canonicalize()?),
            "GS source inventory contains a directory cycle/alias"
        );
        for entry in fs::read_dir(directory)? {
            let path = entry?.path();
            let meta = fs::metadata(&path)?;
            if meta.is_dir() {
                walk(root, &path, files, seen)?;
            } else {
                ensure!(
                    meta.is_file() && files.len() < 2048 && meta.len() <= 16 * 1024 * 1024,
                    "GS host source inventory exceeds its file/type bound"
                );
                let name = path
                    .strip_prefix(root)?
                    .components()
                    .map(|part| {
                        part.as_os_str()
                            .to_str()
                            .context("GS source filename is not UTF-8")
                    })
                    .collect::<Result<Vec<_>>>()?
                    .join("/");
                files.insert(name, sha256(&path)?);
            }
        }
        Ok(())
    }
    walk(
        root,
        directory,
        files,
        &mut std::collections::BTreeSet::new(),
    )
}
#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct AotBinding {
    pub format: u32,
    pub archive_sha256: String,
    pub runtime_headers: BTreeMap<String, String>,
}

impl AotBinding {
    pub(crate) fn capture(archive: &Path, include: &Path) -> Result<Self> {
        let mut headers = BTreeMap::new();
        collect(include, include, &mut headers)?;
        ensure!(!headers.is_empty(), "AOT runtime has no headers");
        Ok(Self {
            format: 1,
            archive_sha256: sha256(archive)?,
            runtime_headers: headers,
        })
    }

    pub(crate) fn verify(&self, archive: &Path, include: &Path) -> Result<()> {
        ensure!(self.format == 1, "Unsupported AOT runtime binding");
        let current = Self::capture(archive, include)?;
        ensure!(
            self.archive_sha256 == current.archive_sha256
                && self.runtime_headers == current.runtime_headers,
            "AOT archive/runtime binding changed; refresh-runtime before GS import"
        );
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn changed_headers_or_archive_cannot_reuse_a_successful_binding() -> Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/aot-binding-tests")
            .join(format!(
                "{}-{}",
                std::process::id(),
                std::time::SystemTime::now()
                    .duration_since(std::time::UNIX_EPOCH)?
                    .as_nanos()
            ));
        let headers = root.join("headers");
        fs::create_dir_all(&headers)?;
        let header = headers.join("own.hpp");
        let archive = root.join("own.a");
        fs::write(&header, "own legacy header")?;
        fs::write(&archive, "own compiled legacy archive")?;
        let binding = AotBinding::capture(&archive, &headers)?;
        binding.verify(&archive, &headers)?;
        fs::write(&header, "own new header written by failed refresh")?;
        assert!(binding.verify(&archive, &headers).is_err());
        fs::write(&header, "own legacy header")?;
        fs::write(&archive, "own new archive left by a failed link")?;
        assert!(binding.verify(&archive, &headers).is_err());
        fs::remove_dir_all(root)?;
        Ok(())
    }
}
