//! Game knowledge only; runtime settings remain owned by the runtime.
use anyhow::{Context, Result, bail, ensure};
use serde::{Deserialize, Serialize};
use std::path::Path;

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Manifest {
    pub game: Game,
    pub source: Source,
    pub runtime: Runtime,
    pub graphics: Graphics,
    pub compatibility: Compatibility,
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Game {
    pub id: String,
    pub name: String,
    pub platform: String,
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Source {
    #[serde(rename = "type")]
    pub kind: String,
    #[serde(default)]
    pub boot_ids: Vec<String>,
    // Empty until a particular revision has actually been tested.
    #[serde(default)]
    pub verified_sha256: Vec<String>,
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Runtime {
    pub engine: String,
    pub status: String,
    #[serde(default = "default_exploration_frames")]
    pub exploration_frames: u32,
}

fn default_exploration_frames() -> u32 {
    3600
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Graphics {
    pub resolution_scale: u32,
    pub widescreen: bool,
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Compatibility {
    pub preserve_timing: bool,
}

pub fn valid_id(id: &str) -> bool {
    !id.is_empty()
        && id.len() <= 48
        && id
            .bytes()
            .all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || b == b'-')
}

impl Manifest {
    /// Known profiles add metadata/settings; valid discs need no catalog entry.
    pub fn for_disc(known: &[Self], boot_id: &str, elf_sha256: &str) -> Result<Self> {
        ensure!(
            elf_sha256.len() == 64 && elf_sha256.bytes().all(|b| b.is_ascii_hexdigit()),
            "Invalid boot ELF SHA-256"
        );
        if let Some(profile) = known.iter().find(|m| {
            m.source
                .boot_ids
                .iter()
                .any(|boot| boot.eq_ignore_ascii_case(boot_id))
        }) {
            return Ok(profile.clone());
        }
        ensure!(
            !boot_id.is_empty()
                && boot_id
                    .bytes()
                    .all(|b| b.is_ascii_alphanumeric() || b"._-".contains(&b)),
            "Invalid root boot ELF name"
        );
        let stem: String = boot_id
            .bytes()
            .take(24)
            .map(|b| {
                if b.is_ascii_alphanumeric() {
                    char::from(b.to_ascii_lowercase())
                } else {
                    '-'
                }
            })
            .collect();
        let digest = elf_sha256.to_ascii_lowercase();
        Ok(Self {
            game: Game {
                id: format!("ps2-{stem}-{}", &digest[..16]),
                name: boot_id.to_owned(),
                platform: "ps2".into(),
            },
            source: Source {
                kind: "iso".into(),
                boot_ids: vec![boot_id.to_owned()],
                verified_sha256: Vec::new(),
            },
            runtime: Runtime {
                engine: "ps2-web-recomp-native".into(),
                status: "experimental".into(),
                exploration_frames: default_exploration_frames(),
            },
            graphics: Graphics {
                resolution_scale: 1,
                widescreen: false,
            },
            compatibility: Compatibility {
                preserve_timing: true,
            },
        })
    }

    pub fn load(path: &Path) -> Result<Self> {
        let text = std::fs::read_to_string(path)
            .with_context(|| format!("Cannot read manifest {}", path.display()))?;
        Self::parse(&text).with_context(|| format!("Invalid manifest {}", path.display()))
    }

    pub fn parse(text: &str) -> Result<Self> {
        let manifest: Self = toml::from_str(text)?;
        ensure!(
            valid_id(&manifest.game.id),
            "Game id must contain lowercase letters, digits or hyphens"
        );
        ensure!(
            manifest.game.platform == "ps2" && manifest.source.kind == "iso",
            "Only PS2 ISO images are supported"
        );
        ensure!(
            manifest.compatibility.preserve_timing,
            "Timing changes are not implemented"
        );
        ensure!(
            (1..=8).contains(&manifest.graphics.resolution_scale) && !manifest.graphics.widescreen,
            "Internal scale must be 1..8; widescreen changes are not implemented"
        );
        for digest in &manifest.source.verified_sha256 {
            ensure!(
                digest.len() == 64 && digest.bytes().all(|c| c.is_ascii_hexdigit()),
                "Invalid SHA-256 in manifest"
            );
        }
        Ok(manifest)
    }

    pub fn require_buildable(&self) -> Result<()> {
        if self.runtime.engine != "ps2-web-recomp-native" || self.runtime.status != "experimental" {
            bail!(
                "{} uses {}. This adapter is not implemented; see docs/research.md",
                self.game.name,
                self.runtime.engine
            );
        }
        Ok(())
    }
}

pub fn load_all(root: &Path) -> Result<Vec<Manifest>> {
    let mut paths = std::fs::read_dir(root.join("games"))?
        .map(|entry| entry.map(|e| e.path()))
        .collect::<std::io::Result<Vec<_>>>()?;
    paths.sort();
    let manifests = paths
        .iter()
        .filter(|p| p.extension().is_some_and(|s| s == "toml"))
        .map(|p| Manifest::load(p))
        .collect::<Result<Vec<_>>>()?;
    for (index, manifest) in manifests.iter().enumerate() {
        ensure!(
            !manifests[..index]
                .iter()
                .any(|m| m.game.id == manifest.game.id),
            "Duplicate game id {}",
            manifest.game.id
        );
        for boot in &manifest.source.boot_ids {
            ensure!(
                !manifests[..index].iter().any(|m| m
                    .source
                    .boot_ids
                    .iter()
                    .any(|b| b.eq_ignore_ascii_case(boot))),
                "Ambiguous boot id {boot}"
            );
        }
    }
    Ok(manifests)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn generic_discs_have_stable_safe_defaults_and_distinct_revision_ids() -> Result<()> {
        let hash = "Ab".repeat(32);
        let a = Manifest::for_disc(&[], "SMOK_000.00", &hash)?;
        let b = Manifest::for_disc(&[], "smok_000.00", &hash.to_ascii_lowercase())?;
        assert_eq!(a.game.id, b.game.id);
        assert!(valid_id(&a.game.id));
        assert!(a.game.id.starts_with("ps2-smok-000-00-"));
        assert_eq!(a.source.boot_ids, ["SMOK_000.00"]);
        assert!(a.source.verified_sha256.is_empty());
        assert_eq!(a.graphics.resolution_scale, 1);
        assert!(!a.graphics.widescreen);
        assert!(a.compatibility.preserve_timing);
        a.require_buildable()?;
        Manifest::parse(&toml::to_string(&a)?)?.require_buildable()?;
        assert_ne!(
            a.game.id,
            Manifest::for_disc(&[], "SMOK_000.00", &"cd".repeat(32))?
                .game
                .id
        );
        assert_ne!(
            a.game.id,
            Manifest::for_disc(&[], "ELSE_000.00", &hash)?.game.id
        );
        assert!(valid_id(
            &Manifest::for_disc(&[], &"A".repeat(300), &hash)?.game.id
        ));
        for boot in [
            "",
            "../escape",
            "a/b.elf",
            "a\\b.elf",
            "a:boot",
            "bad name",
            "é.elf",
        ] {
            assert!(Manifest::for_disc(&[], boot, &hash).is_err());
        }
        for hash in ["", "00", &"x".repeat(64)] {
            assert!(Manifest::for_disc(&[], "SMOK_000.00", hash).is_err());
        }
        Ok(())
    }

    #[test]
    fn known_profiles_keep_their_ids_and_settings() -> Result<()> {
        let known = load_all(&Path::new(env!("CARGO_MANIFEST_DIR")).join("../.."))?;
        let a = Manifest::for_disc(&known, "scus_974.81", &"11".repeat(32))?;
        assert_eq!(a.game.id, "gow2");
        assert_eq!(a.runtime.exploration_frames, 12000);
        assert_eq!(a.game.name, "God of War II");
        assert!(a.source.verified_sha256.is_empty());
        Ok(())
    }

    #[test]
    fn manifests_do_not_turn_recognition_into_revision_validation() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let manifests = load_all(&root).unwrap();
        assert_eq!(manifests.len(), 2);
        assert!(
            manifests
                .iter()
                .all(|m| m.source.verified_sha256.is_empty())
        );
        for id in ["gow1", "gow2"] {
            let manifest = manifests.iter().find(|m| m.game.id == id).unwrap();
            assert_eq!(manifest.runtime.engine, "ps2-web-recomp-native");
            assert!(manifest.require_buildable().is_ok());
        }
        let text = std::fs::read_to_string(root.join("games/gow2.toml")).unwrap();
        assert!(
            Manifest::parse(&text.replace("preserve_timing = true", "preserve_timing = false"))
                .is_err()
        );
        for scale in [1, 2, 3, 4, 5, 6, 7, 8] {
            assert!(
                Manifest::parse(&text.replace(
                    "resolution_scale = 1",
                    &format!("resolution_scale = {scale}")
                ))
                .is_ok()
            );
        }
        for scale in [0, 9, u32::MAX] {
            assert!(
                Manifest::parse(&text.replace(
                    "resolution_scale = 1",
                    &format!("resolution_scale = {scale}")
                ))
                .is_err()
            );
        }
        assert!(Manifest::parse(&text.replace("widescreen = false", "widescreen = true")).is_err());
        assert!(!valid_id("../gow2"));
    }
}
