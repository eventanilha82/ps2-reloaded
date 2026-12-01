//! Continue direct-ISO builds with their recorded inputs and immutable lineage.
use crate::{
    AotBinding, ContextPaths,
    gs_direct::Provenance,
    gs_runtime::{self, AotSource, NativeBuild},
    gs_source,
    native_inputs::collect,
    sha256,
};
use anyhow::{Context, Result, bail, ensure};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    path::{Component, Path, PathBuf},
};

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub(crate) struct AotRevision {
    pub generator_revision: String,
    pub tools: BTreeMap<String, String>,
    pub generated_files: BTreeMap<String, String>,
    pub discovery_files: BTreeMap<String, String>,
    pub aot_binding: AotBinding,
}
impl From<&Provenance> for AotRevision {
    fn from(source: &Provenance) -> Self {
        Self {
            generator_revision: source.generator_revision.clone(),
            tools: source.tools.clone(),
            generated_files: source.generated_files.clone(),
            discovery_files: source.discovery_files.clone(),
            aot_binding: source.aot_binding.clone(),
        }
    }
}
impl AotRevision {
    pub fn validate(&self, units: usize) -> Result<()> {
        ensure!(
            gs_runtime::valid_digest(&self.generator_revision)
                && self
                    .tools
                    .keys()
                    .map(String::as_str)
                    .eq(["eerecomp", "vurecomp"])
                && self.tools.values().all(|s| gs_runtime::valid_digest(s))
                && gs_runtime::valid_manifest(&self.generated_files)
                && units > 0
                && self
                    .generated_files
                    .keys()
                    .filter(|s| s.ends_with(".cpp"))
                    .count()
                    == units
                && gs_runtime::valid_manifest(&self.discovery_files)
                && self.discovery_files.contains_key("entries.txt")
                && self.discovery_files.contains_key("explore.log")
                && self.discovery_files.keys().all(|s| discovery_member(s))
                && self.aot_binding.format == 1
                && gs_runtime::valid_digest(&self.aot_binding.archive_sha256)
                && gs_runtime::valid_manifest(&self.aot_binding.runtime_headers),
            "Invalid native AOT revision/inventory"
        );
        Ok(())
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub(crate) enum Kind {
    #[serde(rename = "incremental-iso")]
    Iso,
}
#[derive(Debug, Clone, Copy, Serialize, Deserialize)]
#[serde(rename_all = "kebab-case")]
pub(crate) enum Operation {
    CompileVu,
    RefreshRuntime,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub(crate) struct Incremental {
    pub kind: Kind,
    pub parent_origin_sha256: String,
    pub operation: Operation,
    // Initial discovery is retained once; repeated updates do not nest history.
    pub initial_discovery: Provenance,
    pub current: AotRevision,
    pub recording_inputs: BTreeMap<String, String>,
}
impl Incremental {
    pub fn validate(&self, units: usize, current_origin: &str) -> Result<()> {
        self.current.validate(units)?;
        ensure!(
            gs_runtime::valid_digest(&self.parent_origin_sha256)
                && self.parent_origin_sha256 != current_origin
                && match self.operation {
                    Operation::RefreshRuntime => self.recording_inputs.is_empty(),
                    Operation::CompileVu => !self.recording_inputs.is_empty(),
                }
                && self.recording_inputs.iter().all(|(name, hash)| {
                    recording_name(name)
                        && gs_runtime::valid_digest(hash)
                        && self.current.discovery_files.get(&format!("vu1/{name}")) == Some(hash)
                })
                && self
                    .initial_discovery
                    .discovery_files
                    .iter()
                    .all(|(name, hash)| { self.current.discovery_files.get(name) == Some(hash) }),
            "Invalid native incremental lineage or recording inventory"
        );
        Ok(())
    }
}

fn discovery_member(name: &str) -> bool {
    let path = Path::new(name);
    !name.contains('\\')
        && path.components().all(|s| matches!(s, Component::Normal(_)))
        && (matches!(name, "entries.txt" | "explore.log")
            || ["modules/", "overlays/", "vu1/"]
                .iter()
                .any(|prefix| name.starts_with(prefix)))
}
pub(crate) fn recording_name(name: &str) -> bool {
    let Some(stem) = name.strip_suffix(".bin") else {
        return false;
    };
    let Some((hash, pc)) = stem.split_once('_') else {
        return false;
    };
    hash.len() == 16
        && pc.len() == 4
        && hash
            .bytes()
            .chain(pc.bytes())
            .all(|b| b.is_ascii_hexdigit())
        && u32::from_str_radix(pc, 16).is_ok_and(|value| value < 16384 && value % 8 == 0)
}

// Read only regular inputs through real directories. Destination files are
// always created in a new stage; no original recording or old build is edited.
fn member(root: &Path, name: &str) -> Result<PathBuf> {
    ensure!(
        !name.contains('\\')
            && !name.is_empty()
            && Path::new(name)
                .components()
                .all(|s| matches!(s, Component::Normal(_))),
        "Invalid native input path"
    );
    let mut path = root.to_path_buf();
    for part in Path::new(name).components() {
        let meta = fs::symlink_metadata(&path)?;
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "Native input directory is an alias"
        );
        path.push(part.as_os_str());
    }
    gs_source::regular_or_absent(&path)?;
    ensure!(path.is_file(), "Missing native incremental input: {name}");
    Ok(path)
}
fn copy_input(source: &Path, target: &Path, hash: &str) -> Result<()> {
    ensure!(sha256(source)? == hash, "Native incremental input changed");
    ensure!(
        !target.try_exists()?,
        "Native incremental destination already exists"
    );
    fs::create_dir_all(target.parent().context("Input has no parent")?)?;
    fs::copy(source, target)?;
    ensure!(sha256(target)? == hash, "Native incremental copy changed");
    Ok(())
}
struct Recording {
    path: PathBuf,
    hash: String,
}
pub(crate) struct Seed {
    pub build: NativeBuild,
    pub initial: Provenance,
    current: AotRevision,
    stage: PathBuf,
    receipt_sha256: String,
    recordings: BTreeMap<String, Recording>,
    operation: Operation,
}
impl Seed {
    // Caller owns the game's lock until the replacement receipt is published.
    pub fn read(ctx: &ContextPaths, id: &str, recordings: Option<&Path>) -> Result<Self> {
        let build = gs_runtime::read(ctx, id)?;
        let (initial, current) = match gs_runtime::aot_source(&build)? {
            AotSource::Imported(_) => bail!(
                "Native incremental updates require a direct-ISO profile; update the ordinary build and import it again"
            ),
            AotSource::Direct(source) => {
                let current = AotRevision::from(source.as_ref());
                (*source, current)
            }
            AotSource::Incremental(source) => {
                let Incremental {
                    initial_discovery,
                    current,
                    ..
                } = *source;
                (initial_discovery, current)
            }
        };
        let stage = build
            .build
            .build_log
            .parent()
            .context("Native build has no stage")?
            .to_path_buf();
        let root = if cfg!(windows) {
            rea_launcher::paths::simplify_extended_length(&ctx.project).join(".work/win-aot")
        } else {
            ctx.state.join("builds")
        };
        ensure!(
            stage.parent() == Some(root.as_path())
                && stage.canonicalize()?.parent() == Some(root.canonicalize()?.as_path()),
            "Native incremental stage is outside its private build root"
        );
        let operation = if recordings.is_some() {
            Operation::CompileVu
        } else {
            Operation::RefreshRuntime
        };
        let mut inputs = BTreeMap::new();
        if let Some(directory) = recordings {
            let directory = directory
                .canonicalize()
                .context("VU recording folder does not exist")?;
            for entry in fs::read_dir(&directory)? {
                let entry = entry?;
                if !entry.file_type()?.is_file()
                    || entry.path().extension().is_none_or(|s| s != "bin")
                {
                    continue;
                }
                let name = entry
                    .file_name()
                    .into_string()
                    .map_err(|_| anyhow::anyhow!("Invalid VU filename"))?;
                ensure!(
                    recording_name(&name)
                        && entry.metadata()?.len() == 16384
                        && inputs.len() < 2048,
                    "Invalid VU recording {name}"
                );
                let path = member(&directory, &name)?;
                let hash = sha256(&path)?;
                if let Some(previous) = current.discovery_files.get(&format!("vu1/{name}")) {
                    ensure!(
                        *previous == hash,
                        "Conflicting VU recording {name}; previous build retained"
                    );
                }
                inputs.insert(name, Recording { path, hash });
            }
            ensure!(!inputs.is_empty(), "No 16 KiB VU recordings were found");
        }
        let receipt_sha256 = sha256(&gs_runtime::receipt_path(ctx, id)?)?;
        let seed = Self {
            build,
            initial,
            current,
            stage,
            receipt_sha256,
            recordings: inputs,
            operation,
        };
        seed.verify(ctx)?;
        Ok(seed)
    }
    pub fn verify(&self, ctx: &ContextPaths) -> Result<()> {
        let id = &self.build.build.game_id;
        ensure!(
            sha256(&gs_runtime::receipt_path(ctx, id)?)? == self.receipt_sha256
                && sha256(&self.build.build.runner)? == self.build.build.executable_sha256
                && sha256(&self.build.build.elf)? == self.build.build.elf_sha256
                && sha256(
                    &self
                        .build
                        .build
                        .runner
                        .parent()
                        .context("Native artifact has no parent")?
                        .join("origin.json")
                )? == self.build.origin_sha256,
            "Previous native selection changed during update"
        );
        let generated = self.stage.join("generated").join(id);
        let mut files = BTreeMap::new();
        collect(&generated, &generated, &mut files)?;
        ensure!(
            files == self.current.generated_files,
            "Previous native generated inventory changed"
        );
        let game = self.stage.join("games").join(id);
        for name in self.current.discovery_files.keys() {
            member(&game, name)?;
        }
        ensure!(
            crate::gs_direct::discovery_inventory(&game)? == self.current.discovery_files,
            "Previous native discovery inventory changed"
        );
        self.current.aot_binding.verify(
            &self
                .stage
                .join(if cfg!(windows) {
                    "b".into()
                } else {
                    format!("build/native-{id}")
                })
                .join(if cfg!(windows) {
                    "ps2game.lib"
                } else {
                    "libps2game.a"
                }),
            &self.stage.join("runtime/include"),
        )?;
        for record in self.recordings.values() {
            ensure!(
                sha256(&record.path)? == record.hash,
                "VU recording changed during update"
            );
        }
        Ok(())
    }
    pub fn copy_to(&self, stage: &Path, id: &str) -> Result<()> {
        let original = self.stage.join("games").join(id);
        let game = stage.join("games").join(id);
        for (name, hash) in &self.current.discovery_files {
            copy_input(&member(&original, name)?, &game.join(name), hash)?;
        }
        for (name, record) in &self.recordings {
            let target = game.join("vu1").join(name);
            if target.try_exists()? {
                ensure!(
                    sha256(&target)? == record.hash,
                    "Conflicting copied VU recording"
                );
            } else {
                copy_input(&record.path, &target, &record.hash)?;
            }
        }
        Ok(())
    }
    pub fn provenance(&self, current: AotRevision) -> Incremental {
        Incremental {
            kind: Kind::Iso,
            parent_origin_sha256: self.build.origin_sha256.clone(),
            operation: self.operation,
            initial_discovery: self.initial.clone(),
            current,
            recording_inputs: self
                .recordings
                .iter()
                .map(|(name, record)| (name.clone(), record.hash.clone()))
                .collect(),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn initial() -> Provenance {
        let hash = "a".repeat(64);
        Provenance {
            kind: crate::gs_direct::DirectKind::Iso,
            iso_size: 2048,
            disc: crate::Disc {
                volume: "OWN".into(),
                boot: "cdrom0:\\SMOK_000.00;1".into(),
                boot_id: "SMOK_000.00".into(),
                elf_sha256: hash.clone(),
                elf_entry: 0x100000,
                layers: 1,
            },
            frames_per_round: 2,
            max_rounds: 1,
            observed_frames: 0,
            observed_cycles: 1,
            observed_halt: "missing code at own address".into(),
            generator_revision: hash.clone(),
            tools: BTreeMap::from([
                ("eerecomp".into(), hash.clone()),
                ("vurecomp".into(), hash.clone()),
            ]),
            generated_files: BTreeMap::from([("own.cpp".into(), hash.clone())]),
            discovery_files: BTreeMap::from([
                ("entries.txt".into(), hash.clone()),
                ("explore.log".into(), hash.clone()),
            ]),
            aot_binding: AotBinding {
                format: 1,
                archive_sha256: hash.clone(),
                runtime_headers: BTreeMap::from([("ps2/cpu.hpp".into(), hash)]),
            },
        }
    }
    fn incremental() -> Incremental {
        let initial = initial();
        Incremental {
            kind: Kind::Iso,
            parent_origin_sha256: "b".repeat(64),
            operation: Operation::RefreshRuntime,
            current: AotRevision::from(&initial),
            initial_discovery: initial,
            recording_inputs: BTreeMap::new(),
        }
    }
    #[test]
    fn incremental_contract_binds_history_operation_and_new_recordings() -> Result<()> {
        let current_hash = "c".repeat(64);
        let original = incremental();
        original.validate(1, &current_hash)?;
        assert!(original.validate(0, &current_hash).is_err());
        assert!(original.validate(2, &current_hash).is_err());
        assert!(
            original
                .validate(1, &original.parent_origin_sha256)
                .is_err()
        );
        let mut bad = original.clone();
        bad.parent_origin_sha256 = "missing".into();
        assert!(bad.validate(1, &current_hash).is_err());
        let mut bad = original.clone();
        bad.operation = Operation::CompileVu;
        assert!(bad.validate(1, &current_hash).is_err());
        let mut bad = original.clone();
        bad.current
            .discovery_files
            .insert("entries.txt".into(), "d".repeat(64));
        assert!(bad.validate(1, &current_hash).is_err());
        let mut updated = original.clone();
        updated.operation = Operation::CompileVu;
        let name = "0123456789abcdef_0000.bin";
        updated.recording_inputs.insert(name.into(), "d".repeat(64));
        assert!(updated.validate(1, &current_hash).is_err());
        updated
            .current
            .discovery_files
            .insert(format!("vu1/{name}"), "d".repeat(64));
        updated.validate(1, &current_hash)?;
        let mut bad = updated.clone();
        bad.operation = Operation::RefreshRuntime;
        assert!(bad.validate(1, &current_hash).is_err());
        let mut bad = updated.clone();
        bad.current.tools.remove("vurecomp");
        assert!(bad.validate(1, &current_hash).is_err());
        Ok(())
    }
    #[test]
    fn origin_versions_keep_direct_and_incremental_shapes_separate() -> Result<()> {
        let direct = serde_json::to_value(initial())?;
        let incremental = serde_json::to_value(incremental())?;
        assert!(matches!(
            serde_json::from_value::<AotSource>(
                serde_json::json!({"format":2,"aot_source":direct})
            )?,
            AotSource::Direct(_)
        ));
        assert!(matches!(
            serde_json::from_value::<AotSource>(
                serde_json::json!({"format":3,"aot_source":incremental})
            )?,
            AotSource::Incremental(_)
        ));
        for value in [
            serde_json::json!({"format":2,"aot_source":incremental}),
            serde_json::json!({"format":3,"aot_source":direct}),
            serde_json::json!({"format":1,"aot_source":incremental}),
            serde_json::json!({"format":3,"aot_source":incremental,"normal_receipt_sha256":"a".repeat(64)}),
        ] {
            assert!(serde_json::from_value::<AotSource>(value).is_err());
        }
        let mut missing = incremental.clone();
        missing
            .as_object_mut()
            .unwrap()
            .remove("parent_origin_sha256");
        assert!(serde_json::from_value::<Incremental>(missing).is_err());
        let mut extra = incremental;
        extra["untracked_history"] = serde_json::json!(true);
        assert!(serde_json::from_value::<Incremental>(extra).is_err());
        Ok(())
    }

    #[test]
    fn recording_names_and_discovery_members_are_confined() {
        assert!(recording_name("0123456789abcdef_3ff8.bin"));
        for name in [
            "../0123456789abcdef_0000.bin",
            "0123456789abcdef_4000.bin",
            "0123456789abcdef_0001.bin",
            "0123456789abcdef_0000.bin/extra",
        ] {
            assert!(!recording_name(name));
        }
        for name in [
            "entries.txt",
            "explore.log",
            "vu1/own.bin",
            "modules/own.irx",
            "overlays/own/one.elf",
        ] {
            assert!(discovery_member(name));
        }
        for name in [
            "/entries.txt",
            "../entries.txt",
            "vu1/../entries.txt",
            "vu1\\own.bin",
            "runtime/own.cpp",
        ] {
            assert!(!discovery_member(name));
        }
    }
}
