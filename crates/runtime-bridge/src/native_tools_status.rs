//! Read-only inspection of the same compiler caches consumed by native builds.
#[cfg(test)]
use super::executable;
use super::{directory, executable_in, revision, windows};
use crate::{ContextPaths, RUNTIME_REV, gs_source, native_arch, sha256};
use anyhow::{Result, ensure};
use serde::Deserialize;
use std::{
    collections::BTreeMap,
    fs,
    path::{Path, PathBuf},
    sync::atomic::{AtomicBool, Ordering},
};

#[derive(Debug, PartialEq, Eq)]
pub enum State {
    Pending,
    Bootstrap,
    Unrecorded,
    Verified,
    Outdated,
}
impl State {
    pub fn name(&self) -> &'static str {
        match self {
            Self::Pending => "pending",
            Self::Bootstrap => "bootstrap",
            Self::Unrecorded => "unrecorded",
            Self::Verified => "adapted-verified",
            Self::Outdated => "adapted-outdated",
        }
    }
}
#[derive(Debug)]
pub struct Status {
    pub state: State,
    pub directory: PathBuf,
    pub tools: BTreeMap<&'static str, PathBuf>,
    pub checks: &'static str,
}
#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct UnixOrigin {
    runtime_rev: String,
    generator_revision: String,
    eerecomp_sha256: String,
    vurecomp_sha256: String,
}
fn exists(path: &Path) -> Result<bool> {
    match fs::symlink_metadata(path) {
        Ok(_) => Ok(true),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => Ok(false),
        Err(error) => Err(error.into()),
    }
}
fn tools(
    paths: impl IntoIterator<Item = (&'static str, PathBuf)>,
) -> Result<BTreeMap<&'static str, PathBuf>> {
    let mut found = BTreeMap::new();
    for (name, path) in paths {
        if exists(&path)? {
            gs_source::private_mutable_file(&path)?;
            found.insert(name, path);
        }
    }
    Ok(found)
}
fn architecture(found: &BTreeMap<&'static str, PathBuf>) -> Result<()> {
    for path in found.values() {
        ensure!(
            native_arch(path)? == std::env::consts::ARCH,
            "Native generator architecture differs from the host: {}",
            path.display()
        );
    }
    Ok(())
}

/// Read artifact presence, recorded revisions/hashes and native architecture.
/// Does not prepare caches, take build locks, compile or rewrite receipts.
/// Source checkout availability and build-environment readiness are separate.
pub fn inspect(ctx: &ContextPaths, cancel: &AtomicBool) -> Result<Status> {
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "Native tool inspection cancelled"
    );
    let directory = directory(ctx);
    if exists(&directory)? {
        let meta = fs::symlink_metadata(&directory)?;
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "Native generator cache is not a private directory"
        );
    }
    let found =
        tools(["eerecomp", "vurecomp"].map(|name| (name, executable_in(&directory, name))))?;
    let origin = directory.join("origin.json");
    if exists(&origin)? {
        gs_source::private_mutable_file(&origin)?;
        ensure!(found.len() == 2, "Recorded native generator is missing");
        let (state, checks) = if cfg!(windows) {
            windows::inspect_cached(&directory, cancel)?;
            (
                State::Verified,
                "recorded source fingerprint, revisions, executable SHA-256 and native architecture",
            )
        } else {
            let record: UnixOrigin = serde_json::from_slice(&fs::read(&origin)?)?;
            let hash = |value: &str, size| {
                value.len() == size && value.bytes().all(|c| c.is_ascii_hexdigit())
            };
            ensure!(
                hash(&record.runtime_rev, 40) && hash(&record.generator_revision, 64),
                "Malformed runtime/generator revisions in native generator receipt"
            );
            for (name, expected) in [
                ("eerecomp", record.eerecomp_sha256),
                ("vurecomp", record.vurecomp_sha256),
            ] {
                ensure!(
                    sha256(&found[name])? == expected,
                    "Cached native generator executable changed: {name}"
                );
            }
            architecture(&found)?;
            if record.runtime_rev == RUNTIME_REV && record.generator_revision == revision() {
                (
                    State::Verified,
                    "runtime/generator revisions, executable SHA-256 and native architecture",
                )
            } else {
                (
                    State::Outdated,
                    "recorded executable SHA-256 and native architecture; rebuild needed for current runtime/generator revision",
                )
            }
        };
        ensure!(
            !cancel.load(Ordering::Relaxed),
            "Native tool inspection cancelled"
        );
        return Ok(Status {
            state,
            directory,
            tools: found,
            checks,
        });
    }
    if !found.is_empty() {
        architecture(&found)?;
        return Ok(Status {
            state: State::Unrecorded,
            directory,
            tools: found,
            checks: "native architecture only; adapted origin.json is missing",
        });
    }
    // Mac bootstrap creates original tools before the first adapted build.
    if cfg!(target_os = "macos") {
        let bootstrap = ctx.project.join(".work/native-tools");
        let found = tools(["eerecomp", "vurecomp"].map(|name| (name, bootstrap.join(name))))?;
        if !found.is_empty() {
            architecture(&found)?;
            return Ok(Status {
                state: State::Bootstrap,
                directory: bootstrap,
                tools: found,
                checks: "native architecture only; original bootstrap tools, no adapted receipt",
            });
        }
    }
    Ok(Status {
        state: State::Pending,
        directory,
        tools: found,
        checks: "adapted tools are prepared by the first native ISO build",
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    // Owned file/receipt fixtures, not a qualification of compiler semantics.
    struct Fixture {
        ctx: ContextPaths,
        passed: bool,
    }
    impl Fixture {
        fn new() -> Result<Self> {
            let project = Path::new(env!("CARGO_MANIFEST_DIR"))
                .join("../..")
                .canonicalize()?
                .join(".work/native-tool-inspection-tests")
                .join(format!(
                    "{}-{}",
                    std::process::id(),
                    SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
                ));
            fs::create_dir_all(project.join("games"))?;
            Ok(Self {
                ctx: ContextPaths {
                    state: project.join("state"),
                    project,
                },
                passed: false,
            })
        }
        fn install(&self, recorded: bool) -> Result<()> {
            fs::create_dir_all(directory(&self.ctx))?;
            for name in ["eerecomp", "vurecomp"] {
                fs::copy(std::env::current_exe()?, executable(&self.ctx, name))?;
            }
            if recorded {
                self.record()?;
            }
            Ok(())
        }
        fn record(&self) -> Result<()> {
            let ee = sha256(&executable(&self.ctx, "eerecomp"))?;
            let vu = sha256(&executable(&self.ctx, "vurecomp"))?;
            let record = if cfg!(windows) {
                let source = directory(&self.ctx).with_file_name("adapted-source");
                fs::create_dir_all(&source)?;
                fs::write(
                    source.join("own-source.txt"),
                    b"owned cache validation fixture\n",
                )?;
                let tree = gs_source::fingerprint(&source, 8, 1024, &AtomicBool::new(false))?;
                serde_json::json!({"format":1,"inputs":{"runtime_rev":RUNTIME_REV,"generator_revision":revision()},
                    "source":tree,"executable_sha256":{"eerecomp":ee,"vurecomp":vu},"configured_md_units":1})
            } else {
                serde_json::json!({"runtime_rev":RUNTIME_REV,"generator_revision":revision(),
                    "eerecomp_sha256":ee,"vurecomp_sha256":vu})
            };
            fs::write(
                directory(&self.ctx).join("origin.json"),
                serde_json::to_vec_pretty(&record)?,
            )?;
            Ok(())
        }
        fn bootstrap(&self) -> Result<()> {
            if cfg!(target_os = "macos") {
                let root = self.ctx.project.join(".work/native-tools");
                fs::create_dir_all(&root)?;
                for name in ["eerecomp", "vurecomp"] {
                    fs::copy(std::env::current_exe()?, root.join(name))?;
                }
            }
            Ok(())
        }
        fn inspect(&self) -> Result<Status> {
            inspect(&self.ctx, &AtomicBool::new(false))
        }
    }
    impl Drop for Fixture {
        fn drop(&mut self) {
            if self.passed {
                fs::remove_dir_all(&self.ctx.project).expect("Remove only completed owned fixture");
            }
        }
    }
    #[test]
    fn missing_cache_is_pending_without_creating_directories() -> Result<()> {
        let mut f = Fixture::new()?;
        let status = f.inspect()?;
        assert_eq!(status.state, State::Pending);
        assert!(status.tools.is_empty());
        assert!(!f.ctx.project.join(".work").exists());
        assert!(!f.ctx.state.exists());
        f.passed = true;
        Ok(())
    }
    #[test]
    fn original_mac_bootstrap_is_available_without_adapted_receipt() -> Result<()> {
        let mut f = Fixture::new()?;
        f.bootstrap()?;
        let status = f.inspect()?;
        assert_eq!(
            status.state,
            if cfg!(target_os = "macos") {
                State::Bootstrap
            } else {
                State::Pending
            }
        );
        assert!(!directory(&f.ctx).exists());
        f.passed = true;
        Ok(())
    }
    #[test]
    fn unrecorded_adapted_tools_are_not_replaced_by_bootstrap_status() -> Result<()> {
        let mut f = Fixture::new()?;
        f.bootstrap()?;
        f.install(false)?;
        let status = f.inspect()?;
        assert_eq!(status.state, State::Unrecorded);
        assert_eq!(status.tools.len(), 2);
        assert!(!directory(&f.ctx).join("origin.json").exists());
        f.passed = true;
        Ok(())
    }
    #[test]
    fn recorded_cache_checks_all_bytes_without_rewriting_any_file() -> Result<()> {
        let mut f = Fixture::new()?;
        f.install(true)?;
        let stop = AtomicBool::new(false);
        let before = gs_source::fingerprint(&f.ctx.project, 16, 256 * 1024 * 1024, &stop)?;
        let paths = [
            executable(&f.ctx, "eerecomp"),
            executable(&f.ctx, "vurecomp"),
            directory(&f.ctx).join("origin.json"),
        ];
        let times: Vec<_> = paths
            .iter()
            .map(|p| fs::metadata(p)?.modified())
            .collect::<std::io::Result<_>>()?;
        let status = f.inspect()?;
        assert_eq!(status.state, State::Verified);
        assert_eq!(
            gs_source::fingerprint(&f.ctx.project, 16, 256 * 1024 * 1024, &stop)?,
            before
        );
        let after: Vec<_> = paths
            .iter()
            .map(|p| fs::metadata(p)?.modified())
            .collect::<std::io::Result<_>>()?;
        assert_eq!(times, after);
        assert!(!f.ctx.state.exists());
        f.passed = true;
        Ok(())
    }
    #[test]
    fn changed_recorded_executable_is_refused() -> Result<()> {
        let mut f = Fixture::new()?;
        f.install(true)?;
        let path = executable(&f.ctx, "eerecomp");
        let mut bytes = fs::read(&path)?;
        *bytes.last_mut().unwrap() ^= 1;
        fs::write(path, bytes)?;
        let error = f.inspect().unwrap_err();
        assert!(format!("{error:#}").contains("Cached native generator executable changed"));
        f.passed = true;
        Ok(())
    }
    #[test]
    fn malformed_record_is_not_hidden_by_valid_bootstrap() -> Result<()> {
        let mut f = Fixture::new()?;
        f.bootstrap()?;
        f.install(true)?;
        fs::write(directory(&f.ctx).join("origin.json"), b"{")?;
        assert!(f.inspect().is_err());
        f.passed = true;
        Ok(())
    }
    #[test]
    fn missing_recorded_tool_is_not_reported_as_pending() -> Result<()> {
        let mut f = Fixture::new()?;
        f.install(true)?;
        fs::remove_file(executable(&f.ctx, "vurecomp"))?;
        let error = f.inspect().unwrap_err();
        assert!(format!("{error:#}").contains("Recorded native generator is missing"));
        f.passed = true;
        Ok(())
    }
    #[test]
    fn foreign_architecture_is_refused_even_when_receipt_hashes_match() -> Result<()> {
        let mut f = Fixture::new()?;
        f.install(false)?;
        // An owned header fixture: no foreign machine code is executed.
        let mut header = [0u8; 64];
        header[..4].copy_from_slice(&[0xcf, 0xfa, 0xed, 0xfe]);
        let cpu: u32 = if std::env::consts::ARCH == "aarch64" {
            0x01000007
        } else {
            0x0100000c
        };
        header[4..8].copy_from_slice(&cpu.to_le_bytes());
        fs::write(executable(&f.ctx, "eerecomp"), header)?;
        f.record()?;
        assert!(f.inspect().is_err());
        f.passed = true;
        Ok(())
    }

    fn old_revision(f: &Fixture) -> Result<()> {
        let path = directory(&f.ctx).join("origin.json");
        let mut record: serde_json::Value = serde_json::from_slice(&fs::read(&path)?)?;
        if cfg!(windows) {
            record["inputs"]["generator_revision"] = "0".repeat(64).into();
        } else {
            record["generator_revision"] = "0".repeat(64).into();
        }
        fs::write(path, serde_json::to_vec_pretty(&record)?)?;
        Ok(())
    }
    #[test]
    fn prior_revision_is_distinguished_from_corruption_for_its_layout() -> Result<()> {
        let mut f = Fixture::new()?;
        f.bootstrap()?;
        f.install(true)?;
        old_revision(&f)?;
        let result = f.inspect();
        if cfg!(windows) {
            assert!(result.is_err());
        } else {
            let status = result?;
            assert_eq!(status.state, State::Outdated);
            assert_eq!(status.tools.len(), 2);
        }
        f.passed = true;
        Ok(())
    }
    #[test]
    fn corrupted_old_revision_cache_is_still_refused() -> Result<()> {
        let mut f = Fixture::new()?;
        f.install(true)?;
        old_revision(&f)?;
        let path = executable(&f.ctx, "vurecomp");
        let mut bytes = fs::read(&path)?;
        *bytes.last_mut().unwrap() ^= 1;
        fs::write(path, bytes)?;
        let error = f.inspect().unwrap_err();
        assert!(format!("{error:#}").contains("Cached native generator executable changed"));
        f.passed = true;
        Ok(())
    }

    #[test]
    fn cancellation_does_not_create_cache_or_state() -> Result<()> {
        let mut f = Fixture::new()?;
        assert!(inspect(&f.ctx, &AtomicBool::new(true)).is_err());
        assert!(!f.ctx.project.join(".work").exists());
        assert!(!f.ctx.state.exists());
        f.passed = true;
        Ok(())
    }
}
