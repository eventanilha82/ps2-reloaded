//! Reproducible GoW I platform gate, separate from the GoW II ABI and saves.
use super::{ContextPaths, native_arch, run_logged, sha256};
use anyhow::{Context, Result, ensure};
use rea_launcher::fsx;
use serde::Serialize;
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::{Component, Path, PathBuf};
use std::process::Command;
use std::sync::atomic::AtomicBool;
use std::time::{Duration, SystemTime, UNIX_EPOCH};

pub const BASE_REV: &str = "c5a9d02573410a2085a4b4b831b0b68ba3515440";
pub const REFERENCE_REV: &str = "2d3c91dc173727058073c267bbfb27b3dab703a1";

#[derive(Debug, Serialize)]
pub struct Patch {
    path: String,
    sha256: String,
}

#[derive(Debug, Serialize)]
pub struct PlatformReport {
    pub format: u32,
    pub game_id: String,
    pub base_revision: String,
    pub reference_revision: String,
    pub host_os: String,
    pub probe_arch: String,
    pub context_available: bool,
    pub diagnostics: BTreeMap<String, String>,
    pub patches: Vec<Patch>,
    pub context_source_sha256: String,
    pub build_log: PathBuf,
    pub probe_log: PathBuf,
    pub report: PathBuf,
    pub scope: String,
}

fn patch_order(script: &str) -> Result<Vec<String>> {
    let mut paths = BTreeMap::new();
    let mut order = Vec::new();
    for line in script.lines().map(str::trim) {
        if let Some((variable, value)) = line.split_once(" = Join-Path $RepoRoot '")
            && let Some(path) = value.strip_suffix('\'')
            && path.ends_with(".patch")
        {
            let path = path.replace('\\', "/");
            ensure!(
                path.starts_with("patches/")
                    && Path::new(&path)
                        .components()
                        .all(|part| matches!(part, Component::Normal(_))),
                "Unsafe upstream patch path"
            );
            ensure!(
                paths.insert(variable.to_lowercase(), path).is_none(),
                "Duplicate upstream patch variable"
            );
        }
        if line.starts_with("Run $git @('apply',") {
            let variable = line
                .rsplit_once('$')
                .and_then(|(_, tail)| tail.strip_suffix(')'))
                .context("Unrecognized upstream apply command")?;
            order.push(format!("${}", variable.to_lowercase()));
        }
    }
    let patches = order
        .iter()
        .map(|name| {
            paths
                .remove(name)
                .context("Upstream patch has no unique path")
        })
        .collect::<Result<Vec<_>>>()?;
    ensure!(
        !patches.is_empty() && paths.is_empty(),
        "Incomplete patch order"
    );
    ensure!(
        patches.iter().collect::<BTreeSet<_>>().len() == patches.len(),
        "Repeated upstream patch"
    );
    Ok(patches)
}

fn checked(command: &mut Command, log: &Path, cancel: &AtomicBool) -> Result<()> {
    ensure!(
        run_logged(command, log, Some(Duration::from_secs(60)), cancel)?.success(),
        "GoW I platform preparation failed; see {}",
        log.display()
    );
    Ok(())
}

fn archive(
    project: &Path,
    name: &str,
    revision: &str,
    stage: &Path,
    log: &Path,
    cancel: &AtomicBool,
) -> Result<PathBuf> {
    let checkout = project.join("third_party").join(name);
    ensure!(
        checkout.join(".git").exists(),
        "Missing pinned {name}; run scripts/fetch_upstreams.py"
    );
    let pins: toml::Value =
        toml::from_str(&fs::read_to_string(project.join("third_party/pins.toml"))?)?;
    ensure!(
        pins["repository"]
            .as_array()
            .context("Missing repository pins")?
            .iter()
            .any(
                |pin| pin.get("name").and_then(toml::Value::as_str) == Some(name)
                    && pin.get("commit").and_then(toml::Value::as_str) == Some(revision)
            ),
        "GoW I source pin changed; re-audit before probing"
    );
    let destination = stage.join(name);
    fs::create_dir(&destination)?;
    let archive = stage.join(format!("{name}.tar"));
    // Archive immutable Git objects; never execute PowerShell or mutate checkouts.
    checked(
        Command::new("git")
            .arg("-C")
            .arg(checkout)
            .args(["archive", "--format=tar", "--output"])
            .arg(&archive)
            .arg(revision),
        log,
        cancel,
    )?;
    checked(
        Command::new("tar")
            .arg("-xf")
            .arg(archive)
            .arg("-C")
            .arg(&destination),
        log,
        cancel,
    )?;
    Ok(destination)
}

/// Compile and execute only the unchanged upstream GS context, never the game.
pub fn probe(ctx: &ContextPaths, cancel: &AtomicBool) -> Result<PlatformReport> {
    ensure!(
        cfg!(target_os = "macos"),
        "This platform probe currently targets macOS"
    );
    let _guard = ctx.lock("gow1")?;
    let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
    let stage = ctx.state.join("probes/gow1").join(stamp.to_string());
    fs::create_dir_all(&stage)?;
    let log = stage.join("build.log");
    let runtime = archive(
        &ctx.project,
        "ps2recomp-gow1",
        BASE_REV,
        &stage,
        &log,
        cancel,
    )?;
    let reference = archive(
        &ctx.project,
        "god-of-war-recomp",
        REFERENCE_REV,
        &stage,
        &log,
        cancel,
    )?;
    let order = patch_order(&fs::read_to_string(reference.join("scripts/compilar.ps1"))?)?;
    ensure!(
        order.len() == 40,
        "Upstream patch stack changed; re-audit it"
    );
    let mut patches = Vec::new();
    for path in order {
        let file = reference.join(&path);
        for check_only in [true, false] {
            let mut command = Command::new("git");
            command.args(["apply", "--no-index", "--ignore-whitespace"]);
            if check_only {
                command.arg("--check");
            }
            command
                .arg(&file)
                .current_dir(&runtime)
                // Without this, Git can find the outer project and skip every
                // patch while returning exit 0 from this ignored subdirectory.
                .env("GIT_CEILING_DIRECTORIES", &stage);
            checked(&mut command, &log, cancel)?;
        }
        patches.push(Patch {
            path,
            sha256: sha256(&file)?,
        });
    }
    let gpu = runtime.join("ps2xRuntime/src/lib/gs/gpu");
    let context = gpu.join("gs_gl.cpp");
    ensure!(
        context.is_file(),
        "Patches did not create the upstream GS context"
    );
    let source = stage.join("context-probe.cpp");
    fsx::write_atomic(
        &source,
        include_str!("../../../tests/native/gow1_context.cpp"),
    )?;
    let executable = stage.join("context-probe");
    checked(
        Command::new("clang++")
            .args(["-std=c++20", "-O2", "-I"])
            .arg(runtime.join("ps2xRuntime/include"))
            .arg("-I")
            .arg(gpu)
            .arg(&source)
            .arg(&context)
            .args(["-framework", "OpenGL", "-o"])
            .arg(&executable),
        &log,
        cancel,
    )?;
    let arch = native_arch(&executable)?;
    ensure!(
        arch == std::env::consts::ARCH,
        "Probe is not native to this host"
    );
    let probe_log = stage.join("probe.log");
    checked(&mut Command::new(executable), &probe_log, cancel)?;
    let diagnostics: BTreeMap<_, _> = fs::read_to_string(&probe_log)?
        .lines()
        .filter_map(|line| {
            line.split_once('=')
                .map(|(key, value)| (key.to_owned(), value.to_owned()))
        })
        .collect();
    let available = diagnostics
        .get("context_available")
        .context("Probe returned no context result")?;
    ensure!(
        available == "true" || available == "false",
        "Invalid context probe result"
    );
    let report = PlatformReport {
        format: 1,
        game_id: "gow1".into(),
        base_revision: BASE_REV.into(),
        reference_revision: REFERENCE_REV.into(),
        host_os: std::env::consts::OS.into(),
        probe_arch: arch.into(),
        context_available: available == "true",
        diagnostics,
        patches,
        context_source_sha256: sha256(&context)?,
        build_log: log,
        probe_log,
        report: stage.join("report.json"),
        scope:
            "Platform context only; no game compilation, boot, audio, saves or gameplay validation"
                .into(),
    };
    fsx::write_atomic(&report.report, serde_json::to_vec_pretty(&report)?)?;
    Ok(report)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn patch_stack_uses_application_order_and_refuses_ambiguous_or_escaping_paths() {
        let script = "$b = Join-Path $RepoRoot 'patches\\second.patch'\r\n$a = Join-Path $RepoRoot 'patches\\first.patch'\r\nRun $git @('apply', '--ignore-whitespace', $a)\r\nRun $git @('apply', $b)\r\n";
        assert_eq!(
            patch_order(script).unwrap(),
            ["patches/first.patch", "patches/second.patch"]
        );
        assert!(
            patch_order(&script.replace("patches\\first.patch", "patches\\..\\outside.patch"))
                .is_err()
        );
        assert!(patch_order(&script.replace("$b)", "$a)")).is_err());
        assert!(patch_order(&script.replace("$b)", "$missing)")).is_err());
        assert!(patch_order("# no executable patch stack").is_err());
    }
}
