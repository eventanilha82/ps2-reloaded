//! Owned Shaderc payload plus the system ELF ABI required by a Linux build.
//! System libraries remain OS dependencies; their byte hashes are not pinned
//! across OS updates. Resolve the same sonames with loader overrides removed.
use crate::{gs_source, sha256};
use anyhow::{Context, Result, ensure};
use serde::{Deserialize, Serialize};
use std::{
    collections::{BTreeMap, BTreeSet},
    fs,
    io::Read,
    path::{Path, PathBuf},
    process::{Command, Stdio},
    time::{Duration, Instant},
};

const SHADERC: &str = "libshaderc_shared.so.1";

#[derive(Debug, Clone, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub(crate) struct Bundle {
    format: u32,
    files: BTreeMap<String, String>,
    system_sonames: BTreeSet<String>,
}

#[cfg(unix)]
fn capture_limited(program: &str, arguments: &[&Path], limit: Duration) -> Result<String> {
    use std::os::{fd::AsRawFd, unix::process::CommandExt};
    let mut child = Command::new(program)
        .args(arguments)
        .env_clear()
        .env("PATH", "/usr/bin:/bin")
        .env("LC_ALL", "C")
        .stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .process_group(0)
        .spawn()
        .with_context(|| format!("Cannot run {program}"))?;
    let mut stdout = child.stdout.take().unwrap();
    let mut stderr = child.stderr.take().unwrap();
    let result = (|| -> Result<String> {
        for fd in [stdout.as_raw_fd(), stderr.as_raw_fd()] {
            // SAFETY: live task-owned pipe descriptors; no shared file offsets.
            let flags = unsafe { libc::fcntl(fd, libc::F_GETFL) };
            ensure!(
                flags >= 0
                    && unsafe { libc::fcntl(fd, libc::F_SETFL, flags | libc::O_NONBLOCK) } >= 0,
                "Cannot make ELF diagnostic pipes nonblocking"
            );
        }
        fn drain(pipe: &mut dyn Read, bytes: &mut Vec<u8>) -> Result<bool> {
            let mut buffer = [0; 4096];
            loop {
                match pipe.read(&mut buffer) {
                    Ok(0) => return Ok(true),
                    Ok(n) => {
                        bytes.extend_from_slice(&buffer[..n]);
                        ensure!(
                            bytes.len() <= 65536,
                            "ELF diagnostic output exceeds its bound"
                        );
                    }
                    Err(e) if e.kind() == std::io::ErrorKind::WouldBlock => return Ok(false),
                    Err(e) if e.kind() == std::io::ErrorKind::Interrupted => {}
                    Err(e) => return Err(e.into()),
                }
            }
        }
        let (mut output, mut error) = (Vec::new(), Vec::new());
        let started = Instant::now();
        loop {
            let output_done = drain(&mut stdout, &mut output)?;
            let error_done = drain(&mut stderr, &mut error)?;
            let status = child.try_wait()?;
            if output_done
                && error_done
                && let Some(status) = status
            {
                // SAFETY: this group was created above and its leader reaped.
                // Any remaining member is an owned diagnostic descendant.
                let absent = unsafe { libc::kill(-(child.id() as libc::pid_t), 0) } == -1
                    && std::io::Error::last_os_error().raw_os_error() == Some(libc::ESRCH);
                ensure!(
                    absent,
                    "ELF diagnostic left a descendant after its leader exited"
                );
                ensure!(
                    status.success(),
                    "ELF dependency inspection failed: {}",
                    String::from_utf8_lossy(&error)
                );
                return Ok(String::from_utf8(output)?);
            }
            ensure!(
                started.elapsed() < limit,
                "ELF dependency inspection timed out"
            );
            std::thread::sleep(Duration::from_millis(10));
        }
    })();
    if result.is_err() {
        crate::stop_child(&mut child);
    }
    result
}

fn capture(program: &str, arguments: &[&Path]) -> Result<String> {
    #[cfg(unix)]
    {
        capture_limited(program, arguments, Duration::from_secs(15))
    }
    #[cfg(not(unix))]
    {
        let _ = (program, arguments);
        anyhow::bail!("Linux ELF inspection is not implemented on this host")
    }
}

fn parse_dependencies(text: &str) -> Result<BTreeMap<String, PathBuf>> {
    let mut result = BTreeMap::new();
    for line in text.lines().map(str::trim).filter(|l| !l.is_empty()) {
        if line.starts_with("linux-vdso.") {
            continue;
        }
        let (name, path) = if let Some((name, resolved)) = line.split_once(" => ") {
            ensure!(
                !resolved.starts_with("not found"),
                "Missing Linux runtime library: {name}"
            );
            (
                name.to_owned(),
                resolved
                    .rsplit_once(" (")
                    .context("Invalid ELF dependency record")?
                    .0,
            )
        } else {
            let path = line
                .rsplit_once(" (")
                .context("Invalid ELF loader record")?
                .0;
            (
                Path::new(path)
                    .file_name()
                    .and_then(|s| s.to_str())
                    .context("Invalid ELF loader name")?
                    .to_owned(),
                path,
            )
        };
        ensure!(
            Path::new(path).is_absolute() && !name.contains('/') && result.len() < 128,
            "Invalid Linux runtime dependency"
        );
        ensure!(
            result.insert(name, PathBuf::from(path)).is_none(),
            "Duplicate ELF runtime dependency"
        );
    }
    ensure!(
        !result.is_empty(),
        "Missing Linux runtime dependency inventory"
    );
    Ok(result)
}

fn dependencies(runner: &Path, library: &Path) -> Result<BTreeSet<String>> {
    let mut names = BTreeSet::new();
    for file in [runner, library] {
        for (name, resolved) in parse_dependencies(&capture("/usr/bin/ldd", &[file])?)? {
            ensure!(
                resolved.is_file(),
                "Missing Linux runtime library {}",
                resolved.display()
            );
            names.insert(name);
        }
    }
    Ok(names)
}

impl Bundle {
    pub(crate) fn prepare(runner: &Path, expected_shaderc: &str) -> Result<Self> {
        let directory = runner
            .parent()
            .context("Runner has no parent")?
            .join("libraries");
        let library = directory.join(SHADERC);
        ensure!(
            sha256(&library)? == expected_shaderc,
            "Linux Shaderc copy differs from its GS component"
        );
        let dynamic = capture("/usr/bin/readelf", &[Path::new("-d"), runner])?;
        ensure!(
            dynamic
                .lines()
                .filter(|s| s.contains("(RUNPATH)") || s.contains("(RPATH)"))
                .eq(dynamic
                    .lines()
                    .filter(|s| s.contains("(RUNPATH)") && s.contains("[$ORIGIN/libraries]")))
                && dynamic.contains("[$ORIGIN/libraries]"),
            "Linux runner requires its relative library RUNPATH"
        );
        let bundle = Self {
            format: 1,
            files: BTreeMap::from([(SHADERC.into(), expected_shaderc.into())]),
            system_sonames: dependencies(runner, &library)?,
        };
        bundle.verify(runner)?;
        Ok(bundle)
    }

    pub(crate) fn verify(&self, runner: &Path) -> Result<()> {
        ensure!(
            self.format == 1 && self.files.len() == 1 && self.files.contains_key(SHADERC),
            "Unsupported Linux library inventory"
        );
        let directory = runner
            .parent()
            .context("Runner has no parent")?
            .join("libraries");
        let meta = fs::symlink_metadata(&directory)?;
        ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "Linux library directory is not private"
        );
        let actual: BTreeSet<_> = fs::read_dir(&directory)?
            .map(|e| Ok(e?.file_name().to_string_lossy().into_owned()))
            .collect::<Result<_>>()?;
        ensure!(
            actual == self.files.keys().cloned().collect(),
            "Linux libraries have missing/extra files"
        );
        let library = directory.join(SHADERC);
        gs_source::private_mutable_file(&library)?;
        ensure!(
            sha256(&library)? == self.files[SHADERC],
            "Linux library bundle changed"
        );
        ensure!(
            dependencies(runner, &library)? == self.system_sonames,
            "Linux runtime library ABI differs from its build; rebuild for this system"
        );
        Ok(())
    }

    pub(crate) fn copy_to(&self, source_runner: &Path, target_runner: &Path) -> Result<()> {
        self.verify(source_runner)?;
        let source = source_runner.parent().unwrap().join("libraries");
        let target = target_runner.parent().unwrap().join("libraries");
        gs_source::private_directory(&target)?;
        for name in self.files.keys() {
            gs_source::private_mutable_file(&target.join(name))?;
            rea_launcher::fsx::put_in_place(&target.join(name), |temporary| {
                fs::copy(source.join(name), temporary).map(|_| ())
            })?;
        }
        self.verify(target_runner)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[cfg(unix)]
    #[test]
    fn inspection_deadline_includes_descendants_holding_pipes() -> Result<()> {
        let work = PathBuf::from(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work")
            .join(format!(
                "elf-inspection-{}-{}",
                std::process::id(),
                std::time::SystemTime::now()
                    .duration_since(std::time::UNIX_EPOCH)?
                    .as_nanos()
            ));
        fs::create_dir_all(&work)?;
        let pid = work.join("group.txt");
        let started = Instant::now();
        let result = capture_limited(
            "/bin/sh",
            &[
                Path::new("-c"),
                Path::new("echo \"$$\" > \"$1\"; sleep 30 & exit 0"),
                Path::new("own-inspection"),
                &pid,
            ],
            Duration::from_millis(150),
        );
        assert!(result.unwrap_err().to_string().contains("timed out"));
        assert!(started.elapsed() < Duration::from_secs(3));
        let group: libc::pid_t = fs::read_to_string(pid)?.trim().parse()?;
        let until = Instant::now() + Duration::from_secs(2);
        loop {
            // SAFETY: probe only the recorded group of the completed own helper.
            let gone = unsafe { libc::kill(-group, 0) } == -1
                && std::io::Error::last_os_error().raw_os_error() == Some(libc::ESRCH);
            if gone {
                break;
            }
            assert!(
                Instant::now() < until,
                "Diagnostic descendant remains in its process group"
            );
            std::thread::sleep(Duration::from_millis(20));
        }
        Ok(())
    }
    #[test]
    fn elf_dependency_inventory_accepts_paths_and_rejects_missing_or_ambiguous_entries()
    -> Result<()> {
        let good = "linux-vdso.so.1 (0x123)\nlibz.so.1 => /usr/lib/a path/libz.so.1 (0x456)\n/lib/ld-linux.so.2 (0x789)\n";
        let parsed = parse_dependencies(good)?;
        assert_eq!(parsed.len(), 2);
        assert_eq!(parsed["libz.so.1"], Path::new("/usr/lib/a path/libz.so.1"));
        for invalid in [
            "",
            "libz.so.1 => not found",
            "statically linked",
            "libz.so => relative (0x1)",
            "a => /lib/a (0x1)\na => /lib/b (0x2)",
        ] {
            assert!(parse_dependencies(invalid).is_err(), "{invalid}");
        }
        Ok(())
    }
}
