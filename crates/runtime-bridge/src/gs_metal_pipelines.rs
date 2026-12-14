//! Persist bounded GS/Metal hints under the launcher lock for this game.
use crate::{gs_runtime::NativeBuild, gs_source};
use anyhow::{Context, Result};
use rea_launcher::{fsx, identify};
use std::{
    collections::HashSet,
    fs::File,
    io::Read,
    path::{Path, PathBuf},
};

pub(crate) const ENV: &str = "PS2_GS_METAL_PIPELINES";
const VERSION: &str = "PS2R-GS-METAL-PIPELINES-1";
const RECORD: &str = "[GS/Metal-pipeline] ";
const REJECTED: &str = "[GS/Metal-pipeline-rejected] ";
const KEY_BYTES: usize = 45;
const MAX_KEYS: usize = 256;
const MAX_BYTES: u64 = (MAX_KEYS * (KEY_BYTES + 1) + 256) as u64;

pub(crate) struct Profile {
    path: PathBuf,
    identity: String,
    hints: String,
}

impl Profile {
    pub(crate) fn open(state: &Path, build: &NativeBuild, scale: u32) -> Self {
        let path = state
            .join("metal-pipelines")
            .join(format!("{}-{scale}.txt", build.build.game_id));
        // The native receipt binds the runner, ISO, linked libraries and shaders.
        let identity = build.origin_sha256.clone();
        let hints = read_profile(&path, &identity).unwrap_or_default();
        Self {
            path,
            identity,
            hints,
        }
    }

    pub(crate) fn hints(&self) -> &str {
        &self.hints
    }

    pub(crate) fn learn(&self, log: &str) -> Result<()> {
        let hints = update_hints(&self.hints, log);
        if hints == self.hints {
            return Ok(());
        }
        let parent = self.path.parent().context("Metal profile has no parent")?;
        gs_source::private_directory(parent)?;
        gs_source::regular_or_absent(&self.path)?;
        fsx::write_atomic(&self.path, encode(&self.identity, &hints))?;
        Ok(())
    }
}

fn update_hints(hints: &str, log: &str) -> String {
    let rejected: HashSet<_> = log
        .lines()
        .filter_map(|line| line.strip_prefix(REJECTED))
        .filter(|key| valid_key(key))
        .take(MAX_KEYS)
        .collect();
    unique_hints(
        hints
            .lines()
            .filter(|key| !rejected.contains(key))
            .chain(log.lines().filter_map(|line| line.strip_prefix(RECORD))),
    )
}

fn valid_key(key: &str) -> bool {
    key.len() == KEY_BYTES && {
        let mut parts = key.split(' ');
        [2, 16, 16, 8].into_iter().all(|len| {
            parts.next().is_some_and(|part| {
                part.len() == len
                    && part
                        .bytes()
                        .all(|b| b.is_ascii_digit() || (b'a'..=b'f').contains(&b))
            })
        }) && parts.next().is_none()
    }
}

fn unique_hints<'a>(lines: impl Iterator<Item = &'a str>) -> String {
    let mut seen = HashSet::new();
    let mut hints = String::new();
    for key in lines.filter(|key| valid_key(key)) {
        if seen.insert(key) {
            hints.push_str(key);
            hints.push('\n');
            if seen.len() == MAX_KEYS {
                break;
            }
        }
    }
    hints
}

fn encode(identity: &str, hints: &str) -> String {
    let digest = identify::hex(&identify::sha256(hints.as_bytes()));
    format!("{VERSION}\n{identity}\n{digest}\n{hints}")
}

fn decode(text: &str, identity: &str) -> Option<String> {
    let [version, bound_to, hash, hints] =
        text.splitn(4, '\n').collect::<Vec<_>>().try_into().ok()?;
    if version != VERSION || bound_to != identity {
        return None;
    }
    if identify::hex(&identify::sha256(hints.as_bytes())) != hash {
        return None;
    }
    (unique_hints(hints.lines()) == hints).then(|| hints.to_owned())
}

fn read_profile(path: &Path, identity: &str) -> Option<String> {
    gs_source::private_directory(path.parent()?).ok()?;
    gs_source::regular_or_absent(path).ok()?;
    let mut text = String::new();
    File::open(path)
        .ok()?
        .take(MAX_BYTES + 1)
        .read_to_string(&mut text)
        .ok()?;
    if text.len() as u64 > MAX_BYTES {
        return None;
    }
    decode(&text, identity)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn key(number: usize) -> String {
        format!("20 {number:016x} 0400000000000000 080000f1")
    }

    #[test]
    fn retains_first_seen_selectors_and_caps_the_profile() {
        let keys: Vec<_> = (0..300).rev().map(key).collect();
        let hints = unique_hints(
            ["not a key", keys[0].as_str()]
                .into_iter()
                .chain(keys.iter().map(String::as_str)),
        );
        assert_eq!(
            hints.lines().collect::<Vec<_>>(),
            keys[..MAX_KEYS]
                .iter()
                .map(String::as_str)
                .collect::<Vec<_>>()
        );
    }

    #[test]
    fn ignores_corruption_stale_builds_and_noncanonical_keys() {
        let hints = key(10) + "\n";
        let text = encode("build-one", &hints);
        assert_eq!(decode(&text, "build-one"), Some(hints.clone()));
        assert_eq!(decode(&text, "build-two"), None);
        assert_eq!(decode(&text.replace(" 0400", " 0500"), "build-one"), None);
        assert_eq!(
            decode(&encode("build-one", &hints.to_uppercase()), "build-one"),
            None
        );
        assert_eq!(
            decode(&encode("build-one", &hints.repeat(2)), "build-one"),
            None
        );
    }

    #[test]
    fn replaces_a_rejected_entry_without_discarding_unvisited_hints() {
        let keys: Vec<_> = (0..=MAX_KEYS).map(key).collect();
        let previous = unique_hints(keys[..MAX_KEYS].iter().map(String::as_str));
        let log = format!("{REJECTED}{}\n{RECORD}{}\n", keys[0], keys[MAX_KEYS]);
        assert_eq!(
            update_hints(&previous, &log).lines().collect::<Vec<_>>(),
            keys[1..].iter().map(String::as_str).collect::<Vec<_>>()
        );
    }
}
