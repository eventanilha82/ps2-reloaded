//! Installed Windows tools and verified original GS/SDL host dependencies.
use crate::{ContextPaths, gs_source, gs_windows, sdl_windows, sha256};
use anyhow::{Context, Result, ensure};
use rea_launcher::paths;
use std::{
    collections::BTreeMap,
    path::{Path, PathBuf},
    process::Command,
    sync::atomic::AtomicBool,
    time::{Duration, SystemTime, UNIX_EPOCH},
};

pub(crate) struct Prepared {
    pub graphics: gs_windows::Build,
    pub sdl: sdl_windows::Build,
    archives: PathBuf,
    bash: PathBuf,
    python: PathBuf,
    git_bin: PathBuf,
    tools: BTreeMap<PathBuf, String>,
}
impl Prepared {
    pub fn prepare(ctx: &ContextPaths, archives: &Path, cancel: &AtomicBool) -> Result<Self> {
        ensure!(
            cfg!(all(windows, target_arch = "x86_64")),
            "Windows AOT host requires native Windows x86_64"
        );
        let git = gs_windows::installed_tool(ctx, "git.exe")?;
        let git_root = git
            .parent()
            .and_then(Path::parent)
            .context("Installed Git has no root")?;
        let bash = git_root.join("bin/bash.exe");
        let git_bin = git_root.join("usr/bin");
        ensure!(
            bash.is_file() && git_bin.join("cygpath.exe").is_file(),
            "Installed Git for Windows Bash is required; WSL is not selected"
        );
        let python = gs_windows::installed_tool(ctx, "python.exe")?;
        let mut tools = BTreeMap::new();
        for path in [
            git,
            bash.clone(),
            python.clone(),
            git_bin.join("cygpath.exe"),
        ] {
            tools.insert(path.clone(), sha256(&path)?);
        }
        let graphics = gs_windows::prepare(ctx, archives, cancel)?;
        let sdl = sdl_windows::prepare(ctx, archives, cancel)?;
        let result = Self {
            graphics,
            sdl,
            archives: archives.into(),
            bash,
            python,
            git_bin,
            tools,
        };
        // A preparation can overlap another game's preparation. Give its
        // mutable shell environment and log their own owned directory.
        let probes = ctx.state.join("probes");
        gs_source::private_directory(&probes)?;
        let directory = probes.join(format!(
            "windows-bash-{}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        std::fs::create_dir(&directory)?;
        let mut probe = result.command(ctx, &directory)?;
        probe.current_dir(&directory);
        probe.args([
            "--noprofile",
            "--norc",
            "-c",
            "case $(uname -s) in MINGW*|MSYS*) ;; *) exit 2;; esac; command -v cygpath >/dev/null",
        ]);
        ensure!(
            crate::run_logged(
                &mut probe,
                &directory.join("process.log"),
                Some(Duration::from_secs(15)),
                cancel
            )?
            .success(),
            "Installed Bash is not Git for Windows/MSYS"
        );
        Ok(result)
    }
    pub fn command(&self, ctx: &ContextPaths, directory: &Path) -> Result<Command> {
        let mut command = gs_source::command(
            ctx,
            directory,
            self.bash
                .to_str()
                .context("Git Bash path must be Unicode")?,
        )?;
        let mut path = vec![self.git_bin.clone()];
        path.extend(std::env::split_paths(&crate::tool_path(ctx)?));
        command
            .env("PATH", std::env::join_paths(path)?)
            .env("LANG", "C.UTF-8")
            .env("LC_ALL", "C.UTF-8")
            .env("PS2_VU_JIT", "0")
            .env("PS2_RELOADED_PYTHON", gs_windows::cmake_path(&self.python)?)
            .env(
                "PS2_RELOADED_CMAKE",
                gs_windows::tool(&self.graphics.toolchain, "cmake")?,
            )
            .env(
                "PS2_RELOADED_NINJA",
                gs_windows::tool(&self.graphics.toolchain, "ninja")?,
            );
        Ok(command)
    }
    #[cfg(windows)]
    pub fn optional_linker_telemetry(
        &self,
        ctx: &ContextPaths,
        directory: &Path,
        cancel: &AtomicBool,
    ) -> Option<PathBuf> {
        use std::os::windows::ffi::OsStringExt;
        use windows_sys::Win32::{
            Foundation::{MAX_PATH, S_OK},
            UI::Shell::{
                CSIDL_COMMON_APPDATA, CSIDL_PROGRAM_FILESX86, SHGFP_TYPE_CURRENT, SHGetFolderPathW,
            },
        };

        let known_folder = |folder| {
            let mut buffer = [0u16; MAX_PATH as usize];
            let null = std::ptr::null_mut();
            // SAFETY: the writable buffer has the MAX_PATH capacity required by the API.
            let result = unsafe {
                SHGetFolderPathW(
                    null,
                    folder,
                    null,
                    SHGFP_TYPE_CURRENT as u32,
                    buffer.as_mut_ptr(),
                )
            };
            if result != S_OK {
                return None;
            }
            let end = buffer.iter().position(|&unit| unit == 0)?;
            let path = PathBuf::from(std::ffi::OsString::from_wide(&buffer[..end]));
            path.is_absolute().then_some(path)
        };
        let program_files = known_folder(CSIDL_PROGRAM_FILESX86 as i32)?;
        let program_data = known_folder(CSIDL_COMMON_APPDATA as i32)?;
        let vswhere = program_files.join("Microsoft Visual Studio/Installer/vswhere.exe");
        if !std::fs::symlink_metadata(&vswhere).ok()?.is_file() {
            return None;
        }
        // Require a registered installation independently of the developer shell's PATH.
        let linker = PathBuf::from(gs_windows::tool(&self.graphics.toolchain, "link").ok()?)
            .canonicalize()
            .ok()?;
        let log = directory.join("vswhere.log");
        let mut locate = gs_source::command(ctx, directory, vswhere.to_str()?).ok()?;
        // Setup Configuration keeps the registered instances under the Windows data folder.
        locate
            .current_dir(directory)
            .env("ProgramData", &program_data)
            .env("ALLUSERSPROFILE", &program_data)
            .args([
                "-products",
                "*",
                "-utf8",
                "-find",
                r"VC\Tools\MSVC\*\bin\Hostx64\x64\link.exe",
            ]);
        if !crate::run_logged(&mut locate, &log, Some(Duration::from_secs(5)), cancel)
            .ok()?
            .success()
            || !std::fs::read_to_string(log).ok()?.lines().any(|line| {
                let path = Path::new(line.trim_start_matches('\u{feff}').trim_end());
                path.is_absolute() && path.canonicalize().ok().as_ref() == Some(&linker)
            })
        {
            return None;
        }
        let helper = linker.with_file_name("vctip.exe");
        if !std::fs::symlink_metadata(&helper).ok()?.is_file() {
            return None;
        }
        let helper = helper.canonicalize().ok()?;
        (helper.parent() == linker.parent())
            .then_some(rea_launcher::paths::simplify_extended_length(&helper))
    }
    pub fn definitions(
        &self,
        ctx: &ContextPaths,
        values: &mut BTreeMap<String, String>,
    ) -> Result<()> {
        for name in [
            "PS2_RELOADED_WEB_STAGE",
            "PS2_RELOADED_GS_COMPONENT_BUILD",
            "PS2_RELOADED_PCSX2_SOURCE",
            "PS2_RELOADED_GS_NATIVE_RESOURCES",
        ] {
            if let Some(value) = values.get(name) {
                values.insert(name.into(), gs_windows::cmake_path(Path::new(value))?);
            }
        }
        for flag in gs_windows::configure_args(
            &ctx.project,
            &ctx.project,
            &self.graphics.prefix,
            &self.graphics.toolchain,
        )? {
            if let Some((key, value)) = flag.strip_prefix("-D").and_then(|s| s.split_once('=')) {
                values.insert(key.into(), value.into());
            }
        }
        values.insert(
            "PS2_GS_PRIVATE_PREFIX".into(),
            gs_windows::cmake_path(&self.graphics.prefix)?,
        );
        values.insert(
            "PS2_RELOADED_SDL_PREFIX".into(),
            gs_windows::cmake_path(&self.sdl.prefix)?,
        );
        // Keep room for CMake's hash below the native librarian's path limit.
        values.insert("CMAKE_OBJECT_PATH_MAX".into(), "240".into());
        Ok(())
    }
    pub fn verify(&self, ctx: &ContextPaths, cancel: &AtomicBool) -> Result<()> {
        for (path, expected) in &self.tools {
            ensure!(
                sha256(path)? == *expected,
                "Installed Windows host tool changed"
            );
        }
        let graphics = gs_windows::prepare(ctx, &self.archives, cancel)?;
        let sdl = sdl_windows::prepare(ctx, &self.archives, cancel)?;
        ensure!(
            graphics.identity == self.graphics.identity
                && graphics.prefix_tree_sha256 == self.graphics.prefix_tree_sha256
                && sdl.identity == self.sdl.identity
                && sdl.prefix_tree_sha256 == self.sdl.prefix_tree_sha256,
            "Windows host dependencies changed during compilation"
        );
        Ok(())
    }
}
pub(crate) fn stage_directory(ctx: &ContextPaths, identity: &str) -> Result<PathBuf> {
    let mut root = paths::simplify_extended_length(&ctx.project);
    for name in [".work", "win-aot"] {
        root.push(name);
        gs_source::private_directory(&root)?;
    }
    let stage = gs_windows::compact_cache_slot(&root, identity);
    // Each direct or incremental attempt owns a fresh stage. A compact-name
    // collision must fail before the previous attempt's files can be touched.
    std::fs::create_dir(&stage)
        .with_context(|| format!("Cannot create fresh Windows AOT stage: {}", stage.display()))?;
    gs_windows::claim_cache_slot(&stage, identity)?;
    Ok(stage)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;

    #[test]
    fn windows_aot_stages_are_short_and_never_reuse_an_existing_attempt() -> Result<()> {
        let project = std::env::temp_dir().join(format!(
            "ps2-reloaded-win-stage-{}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        fs::create_dir(&project)?;
        let ctx = ContextPaths {
            state: project.join("state"),
            project,
        };
        let identity = format!("{}{}", "1".repeat(16), "2".repeat(48));
        let conflicting = format!("{}{}", "1".repeat(16), "3".repeat(48));
        let stage = stage_directory(&ctx, &identity)?;
        let root = paths::simplify_extended_length(&ctx.project).join(".work/win-aot");
        assert_eq!(stage, root.join(&identity[..16]));
        let legacy = root.join(&identity);
        fs::create_dir(&legacy)?;
        let prior = legacy.join("build.log");
        fs::write(&prior, b"legacy stage")?;
        let owned = stage.join("build.log");
        fs::write(&owned, b"first attempt")?;
        assert!(stage_directory(&ctx, &identity).is_err());
        assert!(stage_directory(&ctx, &conflicting).is_err());
        assert_eq!(fs::read_to_string(stage.join("identity"))?, identity);
        assert_eq!(fs::read(&owned)?, b"first attempt");
        assert_eq!(fs::read(&prior)?, b"legacy stage");
        fs::remove_dir_all(&ctx.project)?;
        Ok(())
    }
}
