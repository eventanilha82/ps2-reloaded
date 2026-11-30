//! Pinned EE numerical source preparation; no game or ISA translation.
use crate::{ContextPaths, gs_source, native_tools, run_logged, sha256};
use anyhow::{Context, Result, bail, ensure};
use rea_launcher::{download, fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{
    fs,
    path::{Path, PathBuf},
    sync::atomic::{AtomicBool, Ordering},
    time::Duration,
};

const RECIPE: &str = include_str!("../../../native/ee_fpu/source.json");
pub(crate) const INTERFACE: &str = include_str!("../../../native/ee_fpu/ee_rsqrt.hpp");
const MAX_SOURCE_BYTES: u64 = 64 * 1024;

#[derive(Deserialize)]
struct Recipe {
    format: u32,
    input_pin: String,
    header_inline_tokens: usize,
    ranges: Vec<Range>,
    helper_ranges: Vec<Range>,
    preamble: String,
    wrapper: String,
    output_sha256: String,
}
#[derive(Deserialize)]
struct Range {
    begin: String,
    end: Option<String>,
    sha256: String,
}
#[derive(Deserialize)]
struct ModelPin {
    url: String,
    commit: String,
    license: String,
    source: String,
    source_sha256: String,
    source_bytes: u64,
    header: String,
    header_sha256: String,
    header_bytes: u64,
    helpers: String,
    helpers_sha256: String,
    helpers_bytes: u64,
}

#[derive(Serialize)]
pub struct Prepared {
    pub source: PathBuf,
    pub derived_sha256: String,
}

fn digest(bytes: impl AsRef<[u8]>) -> String {
    identify::hex(&identify::sha256(bytes.as_ref()))
}

/// Content revision forces dependent native objects to rebuild after an
/// arithmetic upgrade, even when a restored cache has newer timestamps.
pub(crate) fn revision() -> String {
    digest(format!(
        "{}\n{}\n{}\n{}\n{}",
        crate::RUNTIME_REV,
        RECIPE,
        INTERFACE,
        include_str!("../../../patches/ps2-web-recomp-fpu-arithmetic.toml"),
        crate::source_patch::VU_EFU_RUNTIME_PATCH
    ))
}

fn configuration() -> Result<(Recipe, ModelPin)> {
    let recipe: Recipe = serde_json::from_str(RECIPE)?;
    let pins: toml::Value = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    let pin: ModelPin = pins["reference"]
        .as_array()
        .context("Missing EE model pin")?
        .iter()
        .find(|pin| pin["name"].as_str() == Some(&recipe.input_pin))
        .context("Missing EE model source")?
        .clone()
        .try_into()?;
    ensure!(
        recipe.format == 2 && pin.license == "GPL-3.0-or-later",
        "Unknown EE source recipe/licence"
    );
    ensure!(
        pin.commit.len() == 40 && pin.commit.bytes().all(|b| b.is_ascii_hexdigit()),
        "Invalid EE source revision"
    );
    ensure!(
        pin.url == "https://github.com/GitHubProUser67/pcsx2",
        "Unknown EE source origin"
    );
    Ok((recipe, pin))
}

fn inputs(pin: &ModelPin) -> Result<[download::Pin; 3]> {
    let input = |path: &str, hash: &str, size| -> Result<download::Pin> {
        ensure!(
            size > 0 && size <= MAX_SOURCE_BYTES,
            "EE source exceeds its bound"
        );
        ensure!(
            Path::new(path)
                .components()
                .all(|p| matches!(p, std::path::Component::Normal(_))),
            "Invalid EE source path"
        );
        Ok(download::Pin {
            url: format!(
                "https://raw.githubusercontent.com/GitHubProUser67/pcsx2/{}/{path}",
                pin.commit
            ),
            sha256: identify::parse_hex32(hash).context("Invalid EE source digest")?,
            size,
            unpacked_size: 0,
        })
    };
    Ok([
        input(&pin.source, &pin.source_sha256, pin.source_bytes)?,
        input(&pin.header, &pin.header_sha256, pin.header_bytes)?,
        input(&pin.helpers, &pin.helpers_sha256, pin.helpers_bytes)?,
    ])
}

fn cache(ctx: &ContextPaths, pin: &ModelPin) -> Result<PathBuf> {
    Ok(native_tools::workspace(ctx)?
        .join(".cache/ee-fpu")
        .join(&pin.commit))
}

fn read_input(directory: &Path, pin: &download::Pin) -> Result<String> {
    let path = directory.join(pin.file_name());
    gs_source::regular_or_absent(&path)?;
    let meta = fs::metadata(&path).context("EE sources are missing; run scripts/bootstrap.sh")?;
    ensure!(
        meta.len() == pin.size && sha256(&path)? == identify::hex(&pin.sha256),
        "EE source changed: {}; inspect it before reuse",
        pin.file_name()
    );
    Ok(fs::read_to_string(path)?)
}

fn append_ranges(output: &mut String, source: &str, ranges: &[Range], inline: bool) -> Result<()> {
    for range in ranges {
        ensure!(
            source.matches(&range.begin).count() == 1,
            "EE source range is not unique"
        );
        let begin = source.find(&range.begin).unwrap();
        let end = match &range.end {
            Some(end) => {
                ensure!(
                    source.matches(end).count() == 1,
                    "EE source range end is not unique"
                );
                source.find(end).unwrap()
            }
            None => source.len(),
        };
        ensure!(begin < end, "EE source range is reversed");
        let body = &source[begin..end];
        ensure!(digest(body) == range.sha256, "EE mathematical body changed");
        if inline {
            output.push_str(&body.replace("__fi ", "inline "));
        } else {
            output.push_str(body);
        }
    }
    Ok(())
}

fn derive(recipe: &Recipe, source: &str, header: &str, helpers: &str) -> Result<String> {
    ensure!(
        header.matches("#pragma once").count() == 1
            && header.matches("__fi ").count() == recipe.header_inline_tokens,
        "EE class adaptation preimage changed"
    );
    let notice_end = source
        .find("#include ")
        .context("Missing EE source notice")?;
    let mut output = format!("{}{}", &source[..notice_end], recipe.preamble);
    append_ranges(&mut output, helpers, &recipe.helper_ranges, true)?;
    output.push_str(
        &header
            .replace("#pragma once", "")
            .replace("__fi ", "inline "),
    );
    output.push('\n');
    append_ranges(&mut output, source, &recipe.ranges, false)?;
    output.push_str(&recipe.wrapper);
    ensure!(
        digest(&output) == recipe.output_sha256,
        "EE derived source differs from the audited recipe"
    );
    Ok(output)
}

fn derived(ctx: &ContextPaths) -> Result<(String, ModelPin)> {
    let (recipe, pin) = configuration()?;
    let inputs = inputs(&pin)?;
    let directory = cache(ctx, &pin)?;
    let source = read_input(&directory, &inputs[0])?;
    let header = read_input(&directory, &inputs[1])?;
    let helpers = read_input(&directory, &inputs[2])?;
    Ok((derive(&recipe, &source, &header, &helpers)?, pin))
}

/// Offline staging. Only private runtime copies are written, never originals.
pub(crate) fn stage(ctx: &ContextPaths, runtime: &Path) -> Result<()> {
    let (source, pin) = derived(ctx)?;
    gs_source::private_directory(&runtime.join("src"))?;
    for (path, text) in [
        (runtime.join("src/ee_rsqrt.cpp"), source),
        (
            runtime.join("src/ee-fpu-source.json"),
            serde_json::to_string_pretty(&serde_json::json!({
                "commit":pin.commit, "license":pin.license,"source_sha256":pin.source_sha256,
                "header_sha256":pin.header_sha256,"helpers_sha256":pin.helpers_sha256,"recipe_sha256":digest(RECIPE),
                "derived_sha256":configuration()?.0.output_sha256
            }))? + "\n",
        ),
    ] {
        gs_source::private_mutable_file(&path)?;
        if fs::read_to_string(&path).ok().as_deref() != Some(text.as_str()) {
            fsx::write_atomic(&path, text)?;
        }
    }
    Ok(())
}

pub(crate) fn verify_stage(ctx: &ContextPaths, runtime: &Path) -> Result<()> {
    crate::source_patch::verify_headers(
        &ctx.upstream().join("runtime/include"),
        &runtime.join("include"),
    )?;
    crate::source_patch::verify_vu_efu(&runtime.join("src"))?;
    ensure!(
        sha256(&runtime.join("src/ee_rsqrt.cpp"))? == configuration()?.0.output_sha256
            && sha256(&runtime.join("include/ps2/ee_rsqrt.hpp"))? == digest(INTERFACE),
        "Staged EE model/interface changed during build"
    );
    Ok(())
}

struct Curl<'a> {
    ctx: &'a ContextPaths,
    directory: PathBuf,
    cancel: &'a AtomicBool,
}

impl download::Fetch for Curl<'_> {
    fn fetch(
        &self,
        url: &str,
        _from: u64,
        start: &mut dyn FnMut(bool),
        chunk: &mut dyn FnMut(&[u8]) -> bool,
    ) -> std::result::Result<(), String> {
        let fetch = || -> Result<Vec<u8>> {
            ensure!(
                std::env::var("REA_NO_FETCH").as_deref() != Ok("1"),
                "EE source missing while REA_NO_FETCH=1"
            );
            ensure!(
                !self.cancel.load(Ordering::Relaxed),
                "EE source preparation cancelled"
            );
            let body = self.directory.join("body.download");
            let log = self.directory.join("fetch.log");
            gs_source::private_mutable_file(&body)?;
            gs_source::private_mutable_file(&log)?;
            let mut command = gs_source::command(
                self.ctx,
                &self.directory,
                if cfg!(windows) {
                    "curl.exe"
                } else {
                    "/usr/bin/curl"
                },
            )?;
            command
                .args([
                    "--proto",
                    "=https",
                    "--proto-redir",
                    "=https",
                    "--connect-timeout",
                    "10",
                    "--max-time",
                    "30",
                    "--max-filesize",
                    "65536",
                    "--fail",
                    "--silent",
                    "--show-error",
                    "--location",
                    "--output",
                ])
                .arg(&body)
                .arg(url);
            ensure!(
                run_logged(
                    &mut command,
                    &log,
                    Some(Duration::from_secs(35)),
                    self.cancel
                )?
                .success(),
                "EE source download failed; inspect {}",
                log.display()
            );
            ensure!(
                fs::metadata(&body)?.len() <= MAX_SOURCE_BYTES,
                "EE source response is too large"
            );
            Ok(fs::read(&body)?)
        };
        let data = fetch().map_err(|e| format!("{e:#}"))?;
        // Small pinned source files restart in full; SDK owns hash/size/commit.
        start(false);
        if self.cancel.load(Ordering::Relaxed) || !chunk(&data) {
            return Err("EE source preparation cancelled".into());
        }
        Ok(())
    }
}

/// Explicit developer/bootstrap fetch; builds and game launches never fetch.
pub fn fetch(ctx: &ContextPaths, cancel: &AtomicBool) -> Result<Prepared> {
    crate::check_runtime_revision(ctx)?;
    let (_, pin) = configuration()?;
    let mut directory = native_tools::workspace(ctx)?;
    for name in [".cache", "ee-fpu", &pin.commit] {
        directory.push(name);
        gs_source::private_directory(&directory)?;
    }
    let lock = directory.join("prepare.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Another EE source preparation is active");
    let job_dir = directory.join("fetch");
    gs_source::private_directory(&job_dir)?;
    let curl = Curl {
        ctx,
        directory: job_dir,
        cancel,
    };
    fetch_inputs(&directory, &inputs(&pin)?, &curl, cancel)?;
    let (output, _) = derived(ctx)?;
    Ok(Prepared {
        source: directory,
        derived_sha256: digest(output),
    })
}

fn fetch_inputs(
    directory: &Path,
    inputs: &[download::Pin],
    fetcher: &dyn download::Fetch,
    cancel: &AtomicBool,
) -> Result<()> {
    for input in inputs {
        ensure!(
            !cancel.load(Ordering::Relaxed),
            "EE source preparation cancelled"
        );
        let file = directory.join(input.file_name());
        gs_source::private_mutable_file(&file)?;
        gs_source::private_mutable_file(&directory.join(format!("{}.part", input.file_name())))?;
        if file.exists() {
            read_input(directory, input)?; // A changed warm input is never hidden by a download.
            continue;
        }
        match download::download(
            input,
            directory,
            &|_| None,
            fetcher,
            &download::Job::default(),
        ) {
            download::Phase::Done(_) => {
                read_input(directory, input)?;
            }
            phase => bail!("EE source preparation failed: {phase:?}"),
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::cell::Cell;

    struct Temporary(PathBuf);
    impl Temporary {
        fn new() -> Self {
            static NEXT: std::sync::atomic::AtomicU64 = std::sync::atomic::AtomicU64::new(0);
            let base = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../.work/ee-source-tests");
            fs::create_dir_all(&base).unwrap();
            let path = base.join(format!(
                "{}-{}-{} d'Ação",
                std::process::id(),
                NEXT.fetch_add(1, Ordering::Relaxed),
                std::time::SystemTime::now()
                    .duration_since(std::time::UNIX_EPOCH)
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
    struct Fake<'a> {
        data: &'a [u8],
        calls: Cell<usize>,
    }
    impl download::Fetch for Fake<'_> {
        fn fetch(
            &self,
            _: &str,
            _: u64,
            start: &mut dyn FnMut(bool),
            chunk: &mut dyn FnMut(&[u8]) -> bool,
        ) -> std::result::Result<(), String> {
            self.calls.set(self.calls.get() + 1);
            start(false);
            assert!(chunk(self.data));
            Ok(())
        }
    }
    fn synthetic_pin(data: &[u8]) -> download::Pin {
        download::Pin {
            url: "https://example.invalid/own-source.cpp".into(),
            sha256: identify::sha256(data),
            size: data.len() as u64,
            unpacked_size: 0,
        }
    }

    #[test]
    fn warm_sources_never_fetch_or_hide_edits() -> Result<()> {
        let work = Temporary::new();
        let data = b"synthetic numerical source\n";
        let pin = synthetic_pin(data);
        let fetcher = Fake {
            data,
            calls: Cell::new(0),
        };
        let cancel = AtomicBool::new(false);
        fetch_inputs(&work.0, std::slice::from_ref(&pin), &fetcher, &cancel)?;
        assert_eq!(fetcher.calls.get(), 1);
        let path = work.0.join(pin.file_name());
        let metadata = fs::metadata(&path)?.modified()?;
        fetch_inputs(&work.0, std::slice::from_ref(&pin), &fetcher, &cancel)?;
        assert_eq!(fetcher.calls.get(), 1);
        assert_eq!(fs::metadata(&path)?.modified()?, metadata);
        fs::write(&path, b"user-edited source content\n")?;
        let edited = fs::read(&path)?;
        assert!(fetch_inputs(&work.0, &[pin], &fetcher, &cancel).is_err());
        assert_eq!(fs::read(path)?, edited);
        assert_eq!(fetcher.calls.get(), 1);
        Ok(())
    }

    #[test]
    fn complete_tail_ranges_reject_appended_or_changed_math() -> Result<()> {
        let source = "notice\nfunction() { return 1; }\n";
        let body = "function() { return 1; }\n";
        let range = Range {
            begin: "function()".into(),
            end: None,
            sha256: digest(body),
        };
        let mut output = String::new();
        append_ranges(&mut output, source, std::slice::from_ref(&range), false)?;
        assert_eq!(output, body);
        for changed in [
            source.to_owned() + "extra",
            source.replace("return 1", "return 2"),
            source.to_owned() + "function()",
        ] {
            assert!(
                append_ranges(
                    &mut String::new(),
                    &changed,
                    std::slice::from_ref(&range),
                    false
                )
                .is_err()
            );
        }
        Ok(())
    }

    #[test]
    fn cancellation_does_not_start_a_fetch() -> Result<()> {
        let work = Temporary::new();
        let data = b"own synthetic fixture";
        let fetcher = Fake {
            data,
            calls: Cell::new(0),
        };
        assert!(
            fetch_inputs(
                &work.0,
                &[synthetic_pin(data)],
                &fetcher,
                &AtomicBool::new(true)
            )
            .is_err()
        );
        assert_eq!(fetcher.calls.get(), 0);
        assert_eq!(fs::read_dir(&work.0)?.count(), 0);
        Ok(())
    }

    #[cfg(unix)]
    #[test]
    fn linked_cache_files_are_refused_without_changing_the_target() -> Result<()> {
        let work = Temporary::new();
        let cache = work.0.join("cache");
        fs::create_dir(&cache)?;
        let data = b"own source outside the cache";
        let outside = work.0.join("user-source");
        fs::write(&outside, data)?;
        let pin = synthetic_pin(data);
        let path = cache.join(pin.file_name());
        let fetcher = Fake {
            data,
            calls: Cell::new(0),
        };
        std::os::unix::fs::symlink(&outside, &path)?;
        assert!(
            fetch_inputs(
                &cache,
                std::slice::from_ref(&pin),
                &fetcher,
                &AtomicBool::new(false)
            )
            .is_err()
        );
        fs::remove_file(&path)?;
        fs::hard_link(&outside, &path)?;
        assert!(fetch_inputs(&cache, &[pin], &fetcher, &AtomicBool::new(false)).is_err());
        assert_eq!(fs::read(outside)?, data);
        assert_eq!(fetcher.calls.get(), 0);
        Ok(())
    }
}
