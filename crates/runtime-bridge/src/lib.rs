//! Process adapter to the pinned native runtime. No new CPU or renderer.
pub mod ee_fpu;
pub mod gs_backend;
pub mod gs_component;
mod gs_d3d12;
mod gs_direct;
mod gs_incremental;
mod gs_metal;
#[cfg(target_os = "macos")]
mod gs_metal_pipelines;
mod gs_resources;
pub mod gs_runner;
pub mod gs_runtime;
pub mod gs_source;
mod gs_vulkan;
pub mod gs_wgpu;
pub mod gs_windows;
mod linux_libraries;
mod macos_libraries;
mod native_inputs;
pub mod native_tools;
pub mod sdl_windows;
mod source_patch;
pub mod spu2;
mod windows_host;
#[cfg(windows)]
mod windows_process;
use anyhow::{Context, Result, bail, ensure};
use game_manifest::{Manifest, valid_id};
pub use native_inputs::AotBinding;
use rea_launcher::{fsx, identify, instance, log::Log, paths};
use serde::{Deserialize, Serialize};
use std::fs::{self, File, OpenOptions};
use std::path::{Path, PathBuf};
use std::process::{Command, ExitStatus, Stdio};
use std::sync::atomic::{AtomicBool, Ordering};
#[cfg(not(windows))]
use std::time::Instant;
use std::time::{Duration, SystemTime, UNIX_EPOCH};

pub const SDK_REV: &str = "ff00ab96b04789c6b92a2a54c75ad58315da1f2c";
pub const RUNTIME_REV: &str = "e026b971324068773eed88bf502437de9e581b6b";

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Disc {
    pub volume: String,
    pub boot: String,
    pub boot_id: String,
    pub elf_sha256: String,
    pub elf_entry: u32,
    pub layers: usize,
}

#[derive(Debug, Deserialize, Serialize)]
pub struct Inspection {
    pub source: PathBuf,
    pub size: u64,
    pub sha256: String,
    pub disc: Disc,
    pub game_id: Option<String>,
    pub revision_status: String,
}

#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Receipt {
    pub format: u32,
    pub game_id: String,
    pub source: PathBuf,
    pub iso_sha256: String,
    pub elf_sha256: String,
    pub executable_sha256: String,
    pub runtime_rev: String,
    pub sdk_rev: String,
    pub host_os: String,
    pub host_arch: String,
    pub runner: PathBuf,
    pub elf: PathBuf,
    pub save_dir: PathBuf,
    pub build_log: PathBuf,
    pub generated_units: usize,
    pub revision_status: String,
    pub exploration_halt: Option<String>,
    #[serde(default)]
    pub scale_report_version: u32,
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub aot_binding: Option<AotBinding>,
}

pub struct ContextPaths {
    pub project: PathBuf,
    pub state: PathBuf,
}

impl ContextPaths {
    pub fn new(project: &Path, state: Option<&Path>) -> Result<Self> {
        let project = project
            .canonicalize()
            .context("Project folder does not exist")?;
        ensure!(
            project.join("games").is_dir(),
            "Project has no games/ directory; use --project"
        );
        let state = paths::resolve(state.unwrap_or(Path::new(".work/ps2recomp")), &project)
            .map_err(anyhow::Error::msg)?;
        Ok(Self { project, state })
    }

    pub fn upstream(&self) -> PathBuf {
        self.project.join("third_party/ps2-web-recomp")
    }

    fn receipt_path(&self, id: &str) -> Result<PathBuf> {
        ensure!(valid_id(id), "Invalid game id");
        Ok(self.state.join("games").join(id).join("build.json"))
    }

    pub fn read_receipt(&self, id: &str) -> Result<Receipt> {
        let file = self.receipt_path(id)?;
        let receipt: Receipt = serde_json::from_slice(
            &fs::read(&file).with_context(|| format!("No build for {id}. Build your ISO first"))?,
        )?;
        ensure!(
            receipt.format == 1 && receipt.game_id == id,
            "Unsupported or mismatched build receipt"
        );
        Ok(receipt)
    }

    fn lock(&self, id: &str) -> Result<instance::Guard> {
        ensure!(valid_id(id), "Invalid game id");
        let guard = instance::single_at(&self.state.join("locks").join(format!("{id}.lock")))?;
        ensure!(
            guard.is_held(),
            "Cannot lock the runtime folder; refusing a concurrent build or run"
        );
        Ok(guard)
    }
}

pub fn sha256(path: &Path) -> Result<String> {
    Ok(identify::hex(&identify::sha256_file(path).with_context(
        || format!("Cannot hash {}", path.display()),
    )?))
}

pub fn inspect(ctx: &ContextPaths, source: &Path, manifests: &[Manifest]) -> Result<Inspection> {
    let source = source.canonicalize().context("ISO file does not exist")?;
    ensure!(source.is_file(), "Expected an ISO file");
    let output = Command::new(if cfg!(windows) { "python" } else { "python3" })
        .arg("-I")
        .arg(ctx.project.join("scripts/disc_bridge.py"))
        .arg("--upstream")
        .arg(ctx.upstream())
        .arg(&source)
        .output()
        .context("Python 3 is required for the upstream ISO reader")?;
    ensure!(
        output.status.success(),
        "Cannot inspect ISO: {}",
        String::from_utf8_lossy(&output.stderr).trim()
    );
    let disc: Disc =
        serde_json::from_slice(&output.stdout).context("Invalid ISO reader response")?;
    let digest = sha256(&source)?;
    let profile = Manifest::for_disc(manifests, &disc.boot_id, &disc.elf_sha256)?;
    let revision_status = if profile
        .source
        .verified_sha256
        .iter()
        .any(|s| s.eq_ignore_ascii_case(&digest))
    {
        "validated-revision"
    } else {
        "fingerprinted-unverified"
    };
    Ok(Inspection {
        size: fs::metadata(&source)?.len(),
        source,
        sha256: digest,
        disc,
        game_id: Some(profile.game.id),
        revision_status: revision_status.into(),
    })
}

pub fn check_runtime_revision(ctx: &ContextPaths) -> Result<()> {
    let directory = ctx.upstream();
    let output = Command::new("git")
        .arg("-C")
        .arg(&directory)
        .args(["rev-parse", "HEAD"])
        .output()
        .context("Git is required to check the runtime revision")?;
    ensure!(
        output.status.success() && String::from_utf8_lossy(&output.stdout).trim() == RUNTIME_REV,
        "Runtime checkout is missing or not pinned at {RUNTIME_REV}; run scripts/bootstrap.sh"
    );
    let dirty = Command::new("git")
        .arg("-C")
        .arg(directory)
        .args(["status", "--porcelain", "--untracked-files=no"])
        .output()?;
    ensure!(
        dirty.status.success() && dirty.stdout.is_empty(),
        "Runtime source has local changes; review them before building"
    );
    Ok(())
}

/// The two substitutions are shell portability fixes only. Their preimages
/// are checked so an upstream bump cannot silently change the build pipeline.
pub fn portable_port_script(original: &str) -> Result<String> {
    ensure!(
        original.matches("set -euo pipefail").count() == 1,
        "port.sh shell options changed; re-audit upstream"
    );
    ensure!(
        original.matches("${source_path,,}").count() == 1,
        "port.sh lowercase expression changed; re-audit upstream"
    );
    let patched = original.replace("set -euo pipefail", "set -eo pipefail\n# PS2Recomp-RS: Bash 3.2 treats empty arrays as unset under nounset.")
        .replace("${source_path,,}", "$(printf '%s' \"$source_path\" | tr '[:upper:]' '[:lower:]')");
    let before = "  ninja -C \"$native\" ps2run > \"$native/ninja.log\" 2>&1 || { tail -30 \"$native/ninja.log\"; exit 1; }";
    ensure!(
        patched.matches(before).count() == 1,
        "Native build command changed; re-audit upstream"
    );
    Ok(patched.replace(before, &format!("{before}\n    if [ \"$(uname -s)\" = Darwin ]; then\n      cp \"$native/ps2run\" \"$native/ps2run.signing\"\n      codesign --force --sign - \"$native/ps2run.signing\"\n      mv \"$native/ps2run.signing\" \"$native/ps2run\"\n    fi")))
}

// Bash 3.2 can use the system temp volume for this here-document.
// Pass the original merge program as an argument and preserve its two input paths.
fn macos_discovery_script(script: &str) -> Result<String> {
    const BEFORE: &str =
        "    added=$(python3 -I - \"$game/entries.txt\" \"$game/misses.txt\" <<'EOF'\n";
    const AFTER: &str = "\nEOF\n)";
    let (head, remainder) = script
        .split_once(BEFORE)
        .context("Discovery entry merge changed; re-audit upstream")?;
    ensure!(
        !remainder.contains(BEFORE),
        "Expected one discovery entry merge"
    );
    let (python, tail) = remainder
        .split_once(AFTER)
        .context("Discovery entry merge is missing its end marker")?;
    let argument = python.replace('\'', "'\"'\"'");
    Ok(format!(
        "{head}    added=$(python3 -I -c '{argument}' \"$game/entries.txt\" \"$game/misses.txt\"){tail}"
    ))
}

pub fn portable_cmake(original: &str) -> Result<String> {
    let mut patched = original.to_owned();
    let before = "target_include_directories(ps2runtime PUBLIC runtime/include)";
    ensure!(
        patched.matches(before).count() == 1,
        "Runtime include target changed; re-audit upstream"
    );
    let revision = ee_fpu::revision();
    patched = patched.replace(
        before,
        &format!(
            r#"target_sources(ps2runtime PRIVATE runtime/src/ee_rsqrt.cpp)
target_compile_definitions(ps2runtime PUBLIC "PS2_RELOADED_EE_FPU_REVISION=\"{revision}\"")
{before}"#
        ),
    );
    for shader in ["gs", "blit"] {
        let before = format!("DEPENDS runtime/src/gs/gpu/{shader}.wgsl cmake/embed.cmake)");
        ensure!(
            patched.matches(&before).count() == 1,
            "Shader embedding command changed; re-audit upstream"
        );
        let after = format!(
            "DEPENDS runtime/src/gs/gpu/{shader}.wgsl cmake/embed.cmake\n        VERBATIM)"
        );
        patched = patched.replace(&before, &after);
    }
    let before = "target_sources(ps2runtime PRIVATE runtime/src/gs/gpu/gpu.cpp \"${PS2_GS_WGSL}\" \"${PS2_BLIT_WGSL}\")";
    ensure!(
        patched.matches(before).count() == 1,
        "GS target sources changed; re-audit upstream"
    );
    let after = r#"set(PS2_GS_AA1_WGSL "${CMAKE_BINARY_DIR}/gs_aa1_wgsl.cpp")
    add_custom_command(OUTPUT "${PS2_GS_AA1_WGSL}"
        COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}/runtime/src/gs/gpu/gs_aa1.wgsl -DOUT=${PS2_GS_AA1_WGSL} -DNAME=kGsAA1Shader -P ${CMAKE_SOURCE_DIR}/cmake/embed.cmake
        DEPENDS runtime/src/gs/gpu/gs_aa1.wgsl cmake/embed.cmake
        VERBATIM)
    target_sources(ps2runtime PRIVATE runtime/src/gs/gpu/gpu.cpp "${PS2_GS_WGSL}" "${PS2_BLIT_WGSL}" "${PS2_GS_AA1_WGSL}")"#;
    patched = patched.replace(before, after);
    let before = "target_sources(ps2run PRIVATE host/window.cpp)";
    ensure!(
        patched.matches(before).count() == 1,
        "Native window target changed; re-audit upstream"
    );
    let after = r#"target_sources(ps2run PRIVATE host/window.cpp)
        if(APPLE)
            enable_language(OBJCXX)
            target_sources(ps2run PRIVATE host/macos_window.mm)
            set_target_properties(ps2run PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
        endif()"#;
    Ok(patched.replace(before, after))
}

#[cfg(unix)]
fn link_directory(source: &Path, destination: &Path) -> Result<()> {
    std::os::unix::fs::symlink(source, destination)?;
    Ok(())
}

#[cfg(windows)]
fn link_directory(source: &Path, destination: &Path) -> Result<()> {
    source_patch::copy_owned(source, destination)
}
#[cfg(not(any(unix, windows)))]
fn link_directory(_source: &Path, _destination: &Path) -> Result<()> {
    bail!(
        "Native build staging is currently implemented for Unix hosts; Windows adapter is pending"
    )
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) enum StageGraphics {
    Compute,
    Native,
    NativeImport,
}

// Only build_native changes. Disc extraction, EE discovery, overlays and VU
// generation remain the original port.sh pipeline, including partial stops.
fn native_port_script(original: &str) -> Result<String> {
    native_port_script_for(original, cfg!(windows))
}
fn native_port_script_for(original: &str, windows: bool) -> Result<String> {
    let portable = portable_port_script(original)?;
    let before = "    . \"$here/cxx.sh\"\n    cmake -S \"$ROOT\" -B \"$native\" -G Ninja -DCMAKE_BUILD_TYPE=Release \"${cxx_flags[@]}\" -DPS2_GENERATED=\"$generated\" > /dev/null";
    ensure!(
        portable.matches(before).count() == 1,
        "Native configure command changed; re-audit upstream"
    );
    let script = portable.replace(before, "    cmake -C \"$ROOT/native-host.cmake\" -S \"$PS2_RELOADED_NATIVE_DRIVER\" -B \"$native\" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DPS2_RELOADED_GAME_GENERATED=\"$generated\" > /dev/null");
    if windows {
        source_patch::windows_port_script(&script)
    } else {
        Ok(script)
    }
}

// Use the same root executable that ISO inspection validated. Parsing BOOT2
// a second time in sed made accepted case/separator variants fail at build time.
fn inspected_boot_script(script: &str) -> Result<String> {
    let before = r#"boot=$(sed -n 's/^BOOT2 *= *//p' "$game/disc/SYSTEM.CNF" | tr -d '\r')
program=${boot#*\\}
program=${program%;*}"#;
    ensure!(
        script.matches(before).count() == 1,
        "Boot extraction command changed; re-audit upstream"
    );
    Ok(script.replace(
        before,
        r#"program="${PS2_RELOADED_BOOT_ELF:?Missing inspected boot executable}"
boot="cdrom0:\\$program;1""#,
    ))
}

pub(crate) fn prepare_stage_for(
    ctx: &ContextPaths,
    stage: &Path,
    graphics: StageGraphics,
) -> Result<()> {
    check_runtime_revision(ctx)?;
    let tools = native_tools::directory(ctx);
    ensure!(
        native_tools::executable(ctx, "eerecomp").is_file()
            && native_tools::executable(ctx, "vurecomp").is_file(),
        "Native tools are not built. Run scripts/bootstrap.sh"
    );
    ensure!(
        graphics == StageGraphics::Native
            || ctx
                .project
                .join(".tools/wgpu-native/lib/libwgpu_native.a")
                .is_file(),
        "wgpu-native is missing. Run scripts/bootstrap.sh"
    );
    ensure!(
        cfg!(windows)
            || ctx
                .project
                .join(".tools/native/lib/cmake/SDL2/SDL2Config.cmake")
                .is_file(),
        "SDL2 is missing. Run scripts/bootstrap.sh"
    );
    fs::create_dir_all(stage.join("scripts"))?;
    fs::create_dir_all(stage.join("build"))?;
    fs::create_dir_all(stage.join("third_party"))?;
    for part in ["cmake", "recomp"] {
        link_directory(&ctx.upstream().join(part), &stage.join(part))?;
    }
    source_patch::stage_host(&ctx.upstream().join("host"), &stage.join("host"))?;
    fs::create_dir_all(stage.join("runtime/src"))?;
    source_patch::stage_headers(
        &ctx.upstream().join("runtime/include"),
        &stage.join("runtime/include"),
    )?;
    let compute = graphics == StageGraphics::Compute;
    for entry in fs::read_dir(ctx.upstream().join("runtime/src"))? {
        let entry = entry?;
        let destination = stage.join("runtime/src").join(entry.file_name());
        if entry.file_name() == "gs" {
            source_patch::stage(&entry.path(), &destination, compute)?;
        } else if entry.file_name() == "iop" {
            source_patch::stage_iop(&entry.path(), &destination)?;
        } else {
            link_directory(&entry.path(), &destination)?;
        }
    }
    source_patch::stage_runtime(
        &ctx.upstream().join("runtime/src"),
        &stage.join("runtime/src"),
        compute,
    )?;
    ee_fpu::stage(ctx, &stage.join("runtime"))?;
    fsx::write_atomic(
        &stage.join("CMakeLists.txt"),
        portable_cmake(&fs::read_to_string(ctx.upstream().join("CMakeLists.txt"))?)?,
    )?;
    for entry in fs::read_dir(ctx.upstream().join("scripts"))? {
        let entry = entry?;
        if entry.file_name() == "port.sh" {
            let original = fs::read_to_string(entry.path())?;
            let text = match graphics {
                StageGraphics::Compute | StageGraphics::NativeImport => {
                    portable_port_script(&original)?
                }
                StageGraphics::Native => native_port_script(&original)?,
            };
            let text = inspected_boot_script(&text)?;
            let text = if cfg!(target_os = "macos") {
                macos_discovery_script(&text)?
            } else {
                text
            };
            fsx::write_atomic(&stage.join("scripts/port.sh"), text)?;
        } else if entry.file_type()?.is_file() {
            link_directory(
                &entry.path(),
                &stage.join("scripts").join(entry.file_name()),
            )?;
        }
    }
    if cfg!(windows) {
        gs_source::private_directory(&stage.join("build/tools"))?;
        for name in ["eerecomp", "vurecomp"] {
            link_directory(
                &native_tools::executable(ctx, name),
                &stage.join("build/tools").join(format!("{name}.exe")),
            )?;
        }
    } else {
        link_directory(&tools, &stage.join("build/tools"))?;
    }
    if graphics != StageGraphics::Native {
        link_directory(
            &ctx.project.join(".tools/wgpu-native"),
            &stage.join("third_party/wgpu-native"),
        )?;
    }
    Ok(())
}

/// Always reap the direct runner, including on Ctrl+C and deadline expiry.
pub fn run_logged(
    command: &mut Command,
    log: &Path,
    timeout: Option<Duration>,
    cancel: &AtomicBool,
) -> Result<ExitStatus> {
    run_logged_inner(
        command,
        log,
        timeout,
        cancel,
        #[cfg(windows)]
        None,
    )
}

fn run_logged_inner(
    command: &mut Command,
    log: &Path,
    timeout: Option<Duration>,
    cancel: &AtomicBool,
    #[cfg(windows)] optional_helper: Option<&Path>,
) -> Result<ExitStatus> {
    if let Some(parent) = log.parent() {
        fs::create_dir_all(parent)?;
    }
    // Give MSYS normal write access to inherited stdout/stderr. Rust append mode
    // deliberately omits that right on Windows. These logs have one owned
    // process tree at a time; reopen without truncation and seek to its end.
    #[cfg(windows)]
    let file = {
        use std::io::{Seek, SeekFrom};
        let mut file = OpenOptions::new()
            .create(true)
            .write(true)
            .truncate(false)
            .open(log)?;
        file.seek(SeekFrom::End(0))?;
        file
    };
    #[cfg(not(windows))]
    let file = OpenOptions::new().create(true).append(true).open(log)?;
    command
        .stdin(Stdio::null())
        .stdout(file.try_clone()?)
        .stderr(file);
    #[cfg(windows)]
    {
        windows_process::run(command, timeout, cancel, optional_helper)
            .with_context(|| format!("Windows process failed; log: {}", log.display()))
    }
    #[cfg(not(windows))]
    {
        #[cfg(unix)]
        {
            use std::os::unix::process::CommandExt;
            command.process_group(0);
        }
        let mut child = command
            .spawn()
            .with_context(|| format!("Cannot start {:?}", command.get_program()))?;
        let start = Instant::now();
        loop {
            match child.try_wait() {
                Ok(Some(status)) => return Ok(status),
                Ok(None) => {}
                Err(error) => {
                    stop_child(&mut child);
                    return Err(error.into());
                }
            }
            if cancel.load(Ordering::Relaxed)
                || timeout.is_some_and(|limit| start.elapsed() >= limit)
            {
                stop_child(&mut child);
                bail!(
                    "Process stopped (interrupted or time limit reached). Log: {}",
                    log.display()
                );
            }
            std::thread::sleep(Duration::from_millis(50));
        }
    }
}

#[cfg(not(windows))]
fn stop_child(child: &mut std::process::Child) {
    #[cfg(unix)]
    {
        // SAFETY: run_logged creates a new process group led by this child.
        // Only that task-owned group is signalled; no process-name matching.
        let group = -(child.id() as libc::pid_t);
        unsafe {
            libc::kill(group, libc::SIGTERM);
        }
        let until = Instant::now() + Duration::from_millis(500);
        while Instant::now() < until {
            std::thread::sleep(Duration::from_millis(25));
        }
        unsafe {
            libc::kill(group, libc::SIGKILL);
        }
    }
    #[cfg(not(unix))]
    let _ = child.kill();
    let _ = child.wait();
}

pub fn native_arch(path: &Path) -> Result<&'static str> {
    use std::io::Read;
    let mut bytes = [0u8; 64];
    let mut file = File::open(path)?;
    file.read_exact(&mut bytes)
        .context("Truncated native executable")?;
    if &bytes[..2] == b"MZ" {
        // Read only the prefix required by the SDK's bounds-checked parser.
        // Reject implausible offsets before allocating an executable-sized buffer.
        let offset = u32::from_le_bytes(bytes[0x3c..0x40].try_into()?) as usize;
        let length = offset
            .checked_add(26)
            .context("PE header offset overflow")?;
        ensure!(length <= 1024 * 1024, "Native PE header exceeds 1 MiB");
        let mut header = bytes.to_vec();
        if length > header.len() {
            header.resize(length, 0);
            file.read_exact(&mut header[64..])
                .context("Truncated native PE header")?;
        }
        let (pe, format) = rea_launcher::pe::format(&header).context("Invalid native PE header")?;
        ensure!(
            format == rea_launcher::pe::Format::Pe32Plus,
            "Native PE must be PE32+"
        );
        return match u16::from_le_bytes(header[pe + 4..pe + 6].try_into()?) {
            0x8664 => Ok("x86_64"),
            0xaa64 => Ok("aarch64"),
            _ => bail!("Unsupported PE CPU"),
        };
    }
    if bytes[..4] == [0xcf, 0xfa, 0xed, 0xfe] {
        return match u32::from_le_bytes(bytes[4..8].try_into()?) {
            0x0100000c => Ok("aarch64"),
            0x01000007 => Ok("x86_64"),
            _ => bail!("Unsupported Mach-O CPU"),
        };
    }
    if &bytes[..4] == b"\x7fELF" && bytes[4] == 2 && bytes[5] == 1 {
        return match u16::from_le_bytes(bytes[18..20].try_into()?) {
            183 => Ok("aarch64"),
            62 => Ok("x86_64"),
            _ => bail!("Unsupported ELF CPU"),
        };
    }
    bail!("Unsupported executable format")
}

fn prepare_build_tools(ctx: &ContextPaths, log: &Path, cancel: &AtomicBool) -> Result<()> {
    native_tools::prepare(ctx, log, cancel)
}

pub fn build(
    ctx: &ContextPaths,
    manifest: &Manifest,
    inspected: &Inspection,
    frames: u32,
    rounds: u32,
    cancel: &AtomicBool,
) -> Result<Receipt> {
    manifest.require_buildable()?;
    ensure!(
        inspected.game_id.as_deref() == Some(manifest.game.id.as_str()),
        "This ISO is not recognized as {} (boot id {}). No patches were applied",
        manifest.game.name,
        inspected.disc.boot_id
    );
    ensure!(
        frames > 0 && rounds > 0 && rounds <= 32,
        "Exploration needs positive frames and 1–32 rounds"
    );
    paths::check_separate(&inspected.source, &ctx.state).map_err(anyhow::Error::msg)?;
    let _guard = ctx.lock(&manifest.game.id)?;
    let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
    let stage = ctx.state.join("builds").join(format!(
        "{}-{}-{stamp}",
        manifest.game.id,
        &inspected.sha256[..16]
    ));
    fs::create_dir_all(&stage)?;
    let log = stage.join("build.log");
    prepare_build_tools(ctx, &log, cancel)?;
    prepare_stage_for(ctx, &stage, StageGraphics::Compute)?;
    let sdk_log = Log::new(ctx.state.join("launcher.log"));
    sdk_log.info(&format!(
        "build {} ISO {} ELF {} runtime {}",
        manifest.game.id, inspected.sha256, inspected.disc.elf_sha256, RUNTIME_REV
    ));
    let mut command = Command::new("bash");
    command
        .arg(stage.join("scripts/port.sh"))
        .arg(&manifest.game.id)
        .arg(&inspected.source)
        .args([
            "--native-only",
            "--frames",
            &frames.to_string(),
            "--rounds",
            &rounds.to_string(),
        ])
        .current_dir(&stage)
        .env("PS2_RELOADED_BOOT_ELF", &inspected.disc.boot_id)
        .env("PATH", tool_path(ctx)?)
        .env("CXX", "clang++")
        .env("CMAKE_PREFIX_PATH", ctx.project.join(".tools/native"));
    eprintln!("Building {}. Log: {}", manifest.game.name, log.display());
    let status = run_logged(&mut command, &log, None, cancel)?;
    ensure!(
        status.success(),
        "Native build failed. Log: {}",
        log.display()
    );
    ee_fpu::verify_stage(ctx, &stage.join("runtime"))?;
    ensure!(
        !cancel.load(Ordering::Relaxed),
        "Build interrupted; outputs were retained in {}",
        stage.display()
    );
    ensure!(
        sha256(&inspected.source)? == inspected.sha256,
        "Source ISO changed during build"
    );
    let runner = stage.join(format!("build/native-{}/ps2run", manifest.game.id));
    ensure!(
        native_arch(&runner)? == std::env::consts::ARCH,
        "Runner CPU does not match host"
    );
    let elf = stage
        .join("games")
        .join(&manifest.game.id)
        .join("disc")
        .join(&inspected.disc.boot_id);
    ensure!(
        sha256(&elf)? == inspected.disc.elf_sha256,
        "Extracted ELF differs from the inspected boot executable"
    );
    let generated_units = fs::read_dir(stage.join("generated").join(&manifest.game.id))?
        .filter_map(Result::ok)
        .filter(|e| e.path().extension().is_some_and(|x| x == "cpp"))
        .count();
    ensure!(generated_units > 0, "No C++ units were generated");
    let exploration = stage
        .join("games")
        .join(&manifest.game.id)
        .join("explore.log");
    let exploration_halt = fs::read_to_string(exploration)
        .ok()
        .and_then(|s| halt_reason(&s));
    let save_dir = ctx
        .state
        .join("saves")
        .join(&manifest.game.id)
        .join(&inspected.disc.elf_sha256);
    let aot_binding = AotBinding::capture(
        &runner.parent().unwrap().join("libps2game.a"),
        &stage.join("runtime/include"),
    )?;
    let receipt = Receipt {
        format: 1,
        game_id: manifest.game.id.clone(),
        source: inspected.source.clone(),
        iso_sha256: inspected.sha256.clone(),
        elf_sha256: inspected.disc.elf_sha256.clone(),
        executable_sha256: sha256(&runner)?,
        runtime_rev: RUNTIME_REV.into(),
        sdk_rev: SDK_REV.into(),
        host_os: std::env::consts::OS.into(),
        host_arch: std::env::consts::ARCH.into(),
        runner,
        elf,
        save_dir,
        build_log: log,
        generated_units,
        revision_status: inspected.revision_status.clone(),
        exploration_halt,
        scale_report_version: 1,
        aot_binding: Some(aot_binding),
    };
    native_tools::mark_generated(&stage, &manifest.game.id)?;
    fsx::write_atomic(
        &ctx.receipt_path(&manifest.game.id)?,
        serde_json::to_vec_pretty(&receipt)?,
    )?;
    sdk_log.info(&format!(
        "compiled {} (not gameplay-validated)",
        receipt.runner.display()
    ));
    Ok(receipt)
}

pub fn tool_path(ctx: &ContextPaths) -> Result<std::ffi::OsString> {
    let mut entries = vec![
        ctx.project.join(".tools/python/bin"),
        ctx.project.join(".tools/native/bin"),
    ];
    if let Some(path) = std::env::var_os("PATH") {
        entries.extend(std::env::split_paths(&path));
    }
    Ok(std::env::join_paths(entries)?)
}

pub fn verify(receipt: &Receipt) -> Result<()> {
    ensure!(
        receipt.format == 1 && receipt.runtime_rev == RUNTIME_REV && receipt.sdk_rev == SDK_REV,
        "Build uses a different adapter/runtime revision; rebuild"
    );
    ensure!(
        receipt.host_os == std::env::consts::OS && receipt.host_arch == std::env::consts::ARCH,
        "Build belongs to another OS or architecture; rebuild on this host"
    );
    ensure!(
        sha256(&receipt.source)? == receipt.iso_sha256,
        "ISO SHA-256 differs from the build receipt"
    );
    ensure!(
        sha256(&receipt.elf)? == receipt.elf_sha256,
        "Boot ELF SHA-256 differs from the build receipt"
    );
    ensure!(
        sha256(&receipt.runner)? == receipt.executable_sha256,
        "Runner SHA-256 differs from the build receipt"
    );
    ensure!(
        native_arch(&receipt.runner)? == receipt.host_arch,
        "Runner architecture differs from its receipt"
    );
    Ok(())
}

pub fn halt_reason(text: &str) -> Option<String> {
    // A later halt can replace the runtime's first diagnostic. The terminal
    // summary is authoritative when present; the first halt is fallback only.
    if let Some(reason) = text
        .lines()
        .filter_map(|line| {
            line.strip_prefix("[ee] stopped after ")?
                .split_once(" cycles: ")
                .map(|(_, reason)| reason.to_owned())
        })
        .next_back()
    {
        return Some(reason);
    }
    text.lines()
        .find_map(|line| line.strip_prefix("[ee] halted: ").map(str::to_owned))
}

pub fn check_run_log(text: &str) -> Result<()> {
    if let Some(reason) = halt_reason(text) {
        ensure!(
            reason == "Exit" || reason == "frame limit reached" || reason == "window closed",
            "Runtime stopped: {reason}"
        );
    }
    ensure!(
        !text.contains("[ee] no translated code"),
        "Runtime reached untranslated code"
    );
    Ok(())
}

fn launch_binary(ctx: &ContextPaths, receipt: &Receipt) -> Result<PathBuf> {
    if !cfg!(target_os = "macos") {
        return Ok(receipt.runner.clone());
    }
    // Keep the artifact immutable and publish a fresh, signed vnode each time.
    // The game lock covers this one staging path through process termination.
    let mut directory = ctx.state.clone();
    for part in ["runs", receipt.game_id.as_str(), "current"] {
        directory.push(part);
        gs_source::private_directory(&directory)?;
    }
    let executable = directory.join("ps2run");
    fsx::put_in_place(&executable, |temporary| {
        fs::copy(&receipt.runner, temporary)?;
        for (operation, arguments) in [
            ("sign", &["--force", "--sign", "-"][..]),
            ("verify", &["--verify", "--strict"][..]),
        ] {
            let signed = Command::new("/usr/bin/codesign")
                .args(arguments)
                .arg(temporary)
                .output()?;
            if !signed.status.success() {
                return Err(std::io::Error::other(format!(
                    "Cannot prepare local macOS launch signature ({operation}): {}",
                    String::from_utf8_lossy(&signed.stderr)
                )));
            }
        }
        if native_arch(temporary).map_err(std::io::Error::other)? != receipt.host_arch {
            return Err(std::io::Error::other(
                "Launch copy has the wrong architecture",
            ));
        }
        Ok(())
    })?;
    Ok(executable)
}

#[cfg(target_os = "macos")]
fn record_launch_origin(
    receipt: &Receipt,
    executable: &Path,
    log: &Path,
    library_identity: Option<&str>,
) -> Result<()> {
    use std::os::unix::fs::MetadataExt;
    let metadata = fs::metadata(executable)?;
    let origin = serde_json::json!({
        "format": 1, "state": "prepared", "game_id": receipt.game_id,
        "runtime_rev": receipt.runtime_rev, "development_signature": true,
        "artifact_path": receipt.runner, "artifact_sha256": receipt.executable_sha256,
        "launch_path": executable, "launch_sha256": sha256(executable)?,
        "device": metadata.dev(), "inode": metadata.ino(),
        "library_bundle_identity": library_identity, "log": log,
    });
    fsx::write_atomic(
        &log.with_extension("origin.json"),
        serde_json::to_vec_pretty(&origin)?,
    )?;
    Ok(())
}

#[cfg(not(target_os = "macos"))]
fn record_launch_origin(
    _receipt: &Receipt,
    _executable: &Path,
    _log: &Path,
    _library_identity: Option<&str>,
) -> Result<()> {
    Ok(())
}

fn relink_native(
    ctx: &ContextPaths,
    receipt: &Receipt,
    work: &Path,
    log: &Path,
    compile_vu: bool,
    cancel: &AtomicBool,
) -> Result<Receipt> {
    let native = receipt
        .runner
        .parent()
        .context("Runner has no build directory")?;
    let stage = native
        .parent()
        .and_then(Path::parent)
        .context("Unexpected build layout")?;
    ensure!(
        stage.starts_with(ctx.state.join("builds")),
        "Build is outside the private staging directory"
    );
    let receipt_path = ctx.receipt_path(&receipt.game_id)?;
    native_tools::refresh_vu(ctx, stage, &receipt.game_id, log, compile_vu, cancel)?;
    let backup = work.join("ps2run.previous");
    fs::copy(&receipt.runner, &backup)?;
    let mut command = Command::new("cmake");
    ee_fpu::stage(ctx, &stage.join("runtime"))?;
    source_patch::stage_headers(
        &ctx.upstream().join("runtime/include"),
        &stage.join("runtime/include"),
    )?;
    source_patch::stage_host(&ctx.upstream().join("host"), &stage.join("host"))?;
    source_patch::stage_runtime(
        &ctx.upstream().join("runtime/src"),
        &stage.join("runtime/src"),
        true,
    )?;
    source_patch::stage_iop(
        &ctx.upstream().join("runtime/src/iop"),
        &stage.join("runtime/src/iop"),
    )?;
    source_patch::stage(
        &ctx.upstream().join("runtime/src/gs"),
        &stage.join("runtime/src/gs"),
        true,
    )?;
    native_tools::refresh_ee(ctx, stage, &receipt.game_id, &receipt.elf, log, cancel)?;
    let generated_units = fs::read_dir(stage.join("generated").join(&receipt.game_id))?
        .filter_map(Result::ok)
        .filter(|entry| entry.path().extension().is_some_and(|ext| ext == "cpp"))
        .count();
    fsx::write_atomic(
        &stage.join("CMakeLists.txt"),
        portable_cmake(&fs::read_to_string(ctx.upstream().join("CMakeLists.txt"))?)?,
    )?;
    command
        .arg("--build")
        .arg(native)
        .args(["--target", "ps2run", "--parallel", "4"])
        .env("PATH", tool_path(ctx)?)
        .env("CMAKE_PREFIX_PATH", ctx.project.join(".tools/native"));
    let result = (|| -> Result<Receipt> {
        // A rollback can restore an old binary with a fresh timestamp. Force
        // the link output while retaining all reusable compilation objects.
        // The verified backup above restores this owned output on failure.
        fs::remove_file(&receipt.runner)?;
        ensure!(
            run_logged(&mut command, log, None, cancel)?.success(),
            "Native runtime relink failed"
        );
        ee_fpu::verify_stage(ctx, &stage.join("runtime"))?;
        if cfg!(target_os = "macos") {
            let signed = work.join("ps2run.signed");
            fs::copy(&receipt.runner, &signed)?;
            ensure!(
                Command::new("/usr/bin/codesign")
                    .args(["--force", "--sign", "-"])
                    .arg(&signed)
                    .status()?
                    .success(),
                "Cannot sign the updated runner"
            );
            fsx::put_in_place(&receipt.runner, |temporary| {
                fs::copy(&signed, temporary).map(|_| ())
            })?;
        }
        ensure!(
            native_arch(&receipt.runner)? == receipt.host_arch,
            "Updated runner has the wrong architecture"
        );
        let mut updated = receipt.clone();
        updated.executable_sha256 = sha256(&receipt.runner)?;
        updated.aot_binding = Some(AotBinding::capture(
            &native.join("libps2game.a"),
            &stage.join("runtime/include"),
        )?);
        updated.generated_units = generated_units;
        updated.scale_report_version = 1;
        updated.build_log = log.to_owned();
        native_tools::mark_generated(stage, &receipt.game_id)?;
        fsx::write_atomic(&receipt_path, serde_json::to_vec_pretty(&updated)?)?;
        Ok(updated)
    })();
    match result {
        Ok(updated) => Ok(updated),
        Err(error) => {
            fsx::put_in_place(&receipt.runner, |temporary| {
                fs::copy(&backup, temporary).map(|_| ())
            })?;
            Err(error)
                .with_context(|| format!("Previous executable restored. Log: {}", log.display()))
        }
    }
}

/// Refresh the runtime, regenerating EE and VU for their own generator revisions.
pub fn refresh_runtime(ctx: &ContextPaths, id: &str, cancel: &AtomicBool) -> Result<Receipt> {
    let _guard = ctx.lock(id)?;
    let receipt = ctx.read_receipt(id)?;
    verify(&receipt)?;
    check_runtime_revision(ctx)?;
    let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
    let work = ctx
        .state
        .join("runtime-builds")
        .join(format!("{id}-{stamp}"));
    fs::create_dir_all(&work)?;
    let log = work.join("refresh.log");
    prepare_build_tools(ctx, &log, cancel)?;
    eprintln!(
        "Refreshing native runtime for {id}; checking the EE and VU generator revisions. Log: {}",
        log.display()
    );
    relink_native(ctx, &receipt, &work, &log, false, cancel)
}

pub fn compile_vu(
    ctx: &ContextPaths,
    id: &str,
    recordings: &Path,
    cancel: &AtomicBool,
) -> Result<Receipt> {
    let _guard = ctx.lock(id)?;
    let receipt = ctx.read_receipt(id)?;
    verify(&receipt)?;
    check_runtime_revision(ctx)?;
    let native = receipt
        .runner
        .parent()
        .context("Runner has no build directory")?;
    let stage = native
        .parent()
        .and_then(Path::parent)
        .context("Unexpected build layout")?;
    ensure!(
        stage.starts_with(ctx.state.join("builds")),
        "Build is outside the private staging directory"
    );
    let recordings = recordings
        .canonicalize()
        .context("VU recording folder does not exist")?;
    let mut inputs = Vec::new();
    for entry in fs::read_dir(&recordings)? {
        let entry = entry?;
        if !entry.file_type()?.is_file() || entry.path().extension().is_none_or(|e| e != "bin") {
            continue;
        }
        let name = entry
            .file_name()
            .into_string()
            .map_err(|_| anyhow::anyhow!("Invalid VU filename"))?;
        ensure!(
            gs_incremental::recording_name(&name) && entry.metadata()?.len() == 16384,
            "Invalid VU recording {name}"
        );
        inputs.push((name, entry.path()));
    }
    ensure!(!inputs.is_empty(), "No 16 KiB VU recordings were found");
    let vu = stage.join("games").join(id).join("vu1");
    fs::create_dir_all(&vu)?;
    for (name, source) in &inputs {
        let target = vu.join(name);
        if !target.exists() {
            fsx::put_in_place(&target, |temporary| fs::copy(source, temporary).map(|_| ()))?;
        }
    }
    let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
    let work = ctx.state.join("vu-builds").join(format!("{id}-{stamp}"));
    fs::create_dir_all(&work)?;
    let log = work.join("compile.log");
    prepare_build_tools(ctx, &log, cancel)?;
    relink_native(ctx, &receipt, &work, &log, true, cancel)
}

fn check_scale_log(text: &str, scale: u32) -> Result<()> {
    if scale > 1 {
        let expected = format!("[gpu] internal scale: requested={scale} effective={scale}");
        ensure!(
            text.lines().any(|line| line == expected)
                && !text.contains("[gs] WebGPU unavailable, using the software renderer")
                && !text.contains("[gpu] error "),
            "Requested {scale}x internal scale was not confirmed by the GPU; check the log for fallback/device limits"
        );
    }
    Ok(())
}

#[derive(Default)]
pub struct RunOptions {
    pub headless: bool,
    pub frames: Option<u32>,
    pub seconds: Option<u64>,
    pub scale: Option<u32>,
    pub native_gs: bool,
}

// Keep artwork in the launcher so packages and arbitrary working directories
// do not depend on a source-tree path. Older hosts safely ignore the variable.
#[cfg(target_os = "macos")]
fn application_icon(ctx: &ContextPaths) -> Result<PathBuf> {
    const ICON: &[u8] = include_bytes!("../../../assets/branding/ps2-reloaded.png");
    let path = ctx.state.join("branding/ps2-reloaded.png");
    fs::create_dir_all(path.parent().context("Icon has no parent")?)?;
    if fs::read(&path).ok().as_deref() != Some(ICON) {
        fsx::write_atomic(&path, ICON)?;
    }
    Ok(path)
}

pub fn run_game(
    ctx: &ContextPaths,
    id: &str,
    options: &RunOptions,
    cancel: &AtomicBool,
) -> Result<PathBuf> {
    let _guard = ctx.lock(id)?;
    let RunOptions {
        headless,
        frames,
        seconds,
        scale,
        native_gs,
    } = *options;
    let selected = if native_gs {
        Some(gs_runtime::read(ctx, id)?)
    } else {
        None
    };
    let receipt = if let Some(native) = &selected {
        &native.build
    } else {
        // Keep this value alive until the owned process has exited.
        // The native profile has its own source/ELF/runner receipt.
        &ctx.read_receipt(id)?
    };
    let manifests = game_manifest::load_all(&ctx.project)?;
    let scale = scale.unwrap_or_else(|| {
        manifests
            .iter()
            .find(|m| m.game.id == id)
            .map_or(1, |m| m.graphics.resolution_scale)
    });
    ensure!((1..=8).contains(&scale), "Internal scale must be 1..8");
    ensure!(
        scale == 1 || receipt.scale_report_version >= 1,
        "{id}: cached runner needs refresh-runtime before using --scale"
    );
    ensure!(
        !headless || frames.is_some(),
        "Headless runs need --frames to keep the probe bounded"
    );
    ensure!(
        frames.is_none_or(|n| n > 0) && seconds.is_none_or(|n| n > 0),
        "Frame and time limits must be positive"
    );
    if !native_gs {
        verify(receipt)?;
    }
    fs::create_dir_all(&receipt.save_dir)?;
    let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
    let log = ctx.state.join("logs").join(format!("{id}-{stamp}.log"));
    let executable = launch_binary(ctx, receipt)?;
    let library_identity = if let Some(native) = &selected {
        gs_runtime::prepare_launch_libraries(native, &executable)?
    } else {
        None
    };
    record_launch_origin(receipt, &executable, &log, library_identity.as_deref())?;
    let mut command = Command::new(&executable);
    command
        .arg(&receipt.elf)
        .arg("--disc")
        .arg(&receipt.source)
        .arg("--memcard")
        .arg(receipt.save_dir.join("card.ps2"))
        .env("PS2_SCALE", scale.to_string())
        .current_dir(receipt.runner.parent().context("Runner has no parent")?);
    if let Some(native) = &selected {
        command.env("PS2_GS", "off").env(
            "PS2_GS_RESOURCES",
            native.build.runner.parent().unwrap().join("resources"),
        );
        if cfg!(target_os = "linux") {
            // Match the loader environment used by Linux dependency verification.
            command
                .env_remove("LD_LIBRARY_PATH")
                .env_remove("LD_PRELOAD")
                .env_remove("LD_AUDIT");
        }
    }
    if !headless {
        command.arg("--window");
        #[cfg(target_os = "macos")]
        match application_icon(ctx) {
            Ok(path) => {
                command.env("PS2_RELOADED_APP_ICON", path);
            }
            Err(error) => eprintln!("Application icon unavailable: {error}"),
        }
    }
    #[cfg(target_os = "macos")]
    let pipeline_profile = {
        command.env_remove(gs_metal_pipelines::ENV);
        selected
            .as_ref()
            .filter(|native| !headless && native.backend == gs_backend::Backend::Metal)
            .map(|native| {
                let profile = gs_metal_pipelines::Profile::open(&ctx.state, native, scale);
                command.env(gs_metal_pipelines::ENV, profile.hints());
                profile
            })
    };
    if let Some(n) = frames {
        command.arg("--frames").arg(n.to_string());
    }
    eprintln!("Running {id}. Log: {}", log.display());
    let status = run_logged(&mut command, &log, seconds.map(Duration::from_secs), cancel)?;
    ensure!(
        status.success(),
        "Runner exited with {status}. Log: {}",
        log.display()
    );
    let text = fs::read_to_string(&log)?;
    if let Some(native) = &selected {
        gs_runtime::check_log(&text, native.backend, scale, native.spu2)
            .with_context(|| format!("See {}", log.display()))?;
    } else {
        check_run_log(&text).with_context(|| format!("See {}", log.display()))?;
        check_scale_log(&text, scale).with_context(|| format!("See {}", log.display()))?;
    }
    #[cfg(target_os = "macos")]
    if let Some(profile) = pipeline_profile
        && let Err(error) = profile.learn(&text)
    {
        eprintln!("Could not save Metal pipeline profile: {error}");
    }
    Log::new(ctx.state.join("launcher.log")).info(&format!(
        "process exited for {id}; log {} (no gameplay certification)",
        log.display()
    ));
    Ok(log)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[cfg(windows)]
    #[test]
    #[ignore = "Explicit installed Git Bash contract executed by native Windows CI"]
    fn installed_git_bash_preserves_logged_output_and_status() -> Result<()> {
        let bash = PathBuf::from(
            std::env::var_os("PS2_RELOADED_TEST_GIT_BASH")
                .context("Native Bash test needs an explicit installed Git Bash path")?,
        );
        ensure!(
            bash.is_file() && bash.is_absolute(),
            "Installed Bash is missing"
        );
        let root = std::env::temp_dir().join(format!(
            "ps2-bash-log-{}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        fs::create_dir(&root)?;
        let script = root.join("Own Script.sh");
        fs::write(
            &script,
            "set -e\nprintf 'script-out\\n'\nprintf 'script-err\\n' >&2\nexit \"${1:-0}\"\n",
        )?;
        let command = |inline: bool, exit: u32| {
            let mut cmd = Command::new(&bash);
            cmd.args(["--noprofile", "--norc"]).current_dir(&root);
            if inline {
                cmd.args(["-c", "printf 'inline-out\\n'; printf 'inline-err\\n' >&2"]);
            } else {
                cmd.arg(script.to_string_lossy().replace('\\', "/"))
                    .arg(exit.to_string());
            }
            cmd
        };
        let cancel = AtomicBool::new(false);
        // Observe the former handle mode without requiring a platform bug to
        // persist forever. The positive gate below is always mandatory.
        let old_log = root.join("append-only.log");
        fs::write(&old_log, "prior-log\n")?;
        let file = OpenOptions::new()
            .create(true)
            .append(true)
            .open(&old_log)?;
        let mut old = command(false, 0);
        old.stdin(Stdio::null())
            .stdout(file.try_clone()?)
            .stderr(file);
        let baseline =
            windows_process::run(&mut old, Some(Duration::from_secs(15)), &cancel, None)?;
        let baseline_text = fs::read_to_string(&old_log)?;
        let log = root.join("production.log");
        fs::write(&log, "prior-log\n")?;
        let mut exits = Vec::new();
        for (inline, exit) in [(true, 0), (false, 0), (false, 23)] {
            let status = run_logged(
                &mut command(inline, exit),
                &log,
                Some(Duration::from_secs(15)),
                &cancel,
            )?;
            ensure!(
                status.code() == Some(exit as i32),
                "Installed Bash status differs: {status}"
            );
            exits.push(status.code().unwrap());
        }
        let text = fs::read_to_string(&log)?;
        ensure!(
            text.starts_with("prior-log\n"),
            "Log reopening truncated earlier output"
        );
        for (marker, count) in [
            ("prior-log", 1),
            ("inline-out", 1),
            ("inline-err", 1),
            ("script-out", 2),
            ("script-err", 2),
        ] {
            ensure!(
                text.lines().filter(|line| *line == marker).count() == count,
                "Installed Bash lost or duplicated {marker}: {text:?}"
            );
        }
        println!(
            "WINDOWS_BASH_LOG_RESULT {}",
            serde_json::json!({
            "passed":true,"Bash_SHA256":sha256(&bash)?,"append_only_exit_code":baseline.code(),
            "append_only_log_bytes":baseline_text.len(),"append_only_stdout_observed":baseline_text.contains("script-out"),
            "append_only_stderr_observed":baseline_text.contains("script-err"),"production_exit_codes":exits,
            "inline_and_script_stdout_stderr_preserved":true,"existing_log_preserved":true,
            "same_production_Job_supervisor":true,"guest_CPU_or_game_started":false})
        );
        fs::remove_dir_all(&root)?;
        Ok(())
    }

    #[test]
    fn windows_native_script_preserves_audited_discovery_without_unix_links() -> Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../..")
            .canonicalize()?;
        let original = fs::read_to_string(root.join("third_party/ps2-web-recomp/scripts/port.sh"))?;
        let windows = native_port_script_for(&original, true)?;
        assert!(
            windows.contains("CORE.GT4")
                && windows.contains("windows.py")
                && windows.contains("--entries")
        );
        assert!(
            windows.contains("eerecomp.exe")
                && windows.contains("vurecomp.exe")
                && windows.contains("cygpath -w")
        );
        assert!(!windows.contains("ln -s") && !windows.contains("python3 -I"));
        assert!(native_port_script_for(&(original.clone() + "\nchanged"), true).is_err());
        assert_eq!(
            fs::read_to_string(root.join("third_party/ps2-web-recomp/scripts/port.sh"))?,
            original
        );
        Ok(())
    }

    #[test]
    fn native_arch_checks_pe_and_preserves_macho_elf() -> Result<()> {
        use rea_launcher::pe::{Format, synthetic};
        let work = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/tests")
            .join(format!(
                "native-arch-{}-{}",
                std::process::id(),
                SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
            ));
        fs::create_dir_all(&work)?;
        let path = work.join("own-header");
        let pe = synthetic::image(
            Format::Pe32Plus,
            0x140000000,
            &[(".text", 0x1000, &[0xc3], synthetic::CODE)],
        );
        let (offset, _) = rea_launcher::pe::format(&pe)?;
        fs::write(&path, &pe)?;
        assert_eq!(native_arch(&path)?, "x86_64");
        let mut arm = pe.clone();
        arm[offset + 4..offset + 6].copy_from_slice(&0xaa64u16.to_le_bytes());
        fs::write(&path, &arm)?;
        assert_eq!(native_arch(&path)?, "aarch64");
        let mut unsupported = pe.clone();
        unsupported[offset + 4..offset + 6].copy_from_slice(&0x14cu16.to_le_bytes());
        let mut signature = pe.clone();
        signature[offset] ^= 1;
        let mut magic = pe.clone();
        magic[offset + 24..offset + 26].copy_from_slice(&0x107u16.to_le_bytes());
        let mut excessive = pe.clone();
        excessive[0x3c..0x40].copy_from_slice(&u32::MAX.to_le_bytes());
        for invalid in [
            synthetic::image(Format::Pe32, 0x400000, &[]),
            unsupported,
            signature,
            magic,
            excessive,
            pe[..offset + 25].to_vec(),
            vec![0; 63],
            vec![0; 64],
        ] {
            fs::write(&path, invalid)?;
            assert!(native_arch(&path).is_err());
        }
        // Native probes also use the pre-existing Mach-O and ELF readers.
        for (machine, expected) in [(0x0100000cu32, "aarch64"), (0x01000007, "x86_64")] {
            let mut bytes = [0u8; 64];
            bytes[..4].copy_from_slice(&[0xcf, 0xfa, 0xed, 0xfe]);
            bytes[4..8].copy_from_slice(&machine.to_le_bytes());
            fs::write(&path, bytes)?;
            assert_eq!(native_arch(&path)?, expected);
        }
        for (machine, expected) in [(183u16, "aarch64"), (62, "x86_64")] {
            let mut bytes = [0u8; 64];
            bytes[..6].copy_from_slice(b"\x7fELF\x02\x01");
            bytes[18..20].copy_from_slice(&machine.to_le_bytes());
            fs::write(&path, bytes)?;
            assert_eq!(native_arch(&path)?, expected);
        }
        fs::remove_dir_all(work)?;
        Ok(())
    }

    #[test]
    fn scaled_runs_require_confirmation_of_the_effective_gpu_scale() {
        assert!(
            check_scale_log("[gs] WebGPU unavailable, using the software renderer\n", 1).is_ok()
        );
        assert!(check_scale_log("[gpu] internal scale: requested=8 effective=8\n", 8).is_ok());
        assert!(check_scale_log("[gpu] internal scale: requested=8 effective=4\n", 8).is_err());
        assert!(check_scale_log("[gpu] internal scale: requested=3 effective=3\n", 8).is_err());
        assert!(check_scale_log("[gpu] internal scale: requested=2 effective=1\n", 2).is_err());
        assert!(
            check_scale_log(
                "[gpu] internal scale: requested=8 effective=8\n[gpu] error 1: invalid buffer\n",
                8
            )
            .is_err()
        );
        assert!(check_scale_log("[gpu] internal scale: requested=8 effective=8\n[gs] WebGPU unavailable, using the software renderer\n", 8).is_err());
        assert!(
            check_scale_log("[gs] WebGPU unavailable, using the software renderer\n", 8).is_err()
        );
    }

    #[test]
    fn state_is_private_and_resolves_relative_to_the_selected_project() {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../..")
            .canonicalize()
            .unwrap();
        let ctx = ContextPaths::new(&root, None).unwrap();
        assert_eq!(ctx.state, root.join(".work/ps2recomp"));
        let ctx = ContextPaths::new(&root, Some(Path::new("alternate"))).unwrap();
        assert_eq!(ctx.state, root.join("alternate"));
    }

    #[test]
    fn zero_exit_does_not_hide_missing_code() {
        assert!(check_run_log("[ee] halted: missing code at 0x100000\n").is_err());
        assert!(check_run_log("[ee] halted: deadlock: every thread waits\n").is_err());
        assert!(check_run_log("[ee] halted: frame limit reached\n").is_ok());
        assert!(check_run_log("[ee] halted: window closed\n[ee] stopped after 1 frames, 1 cycles: memory card write failed\n").is_err());
        assert!(check_run_log("[ee] halted: Exit\n").is_ok());
        assert!(check_run_log("[ee] halted: Exit\n[ee] stopped after 0 frames, 1 cycles: missing code at 0x100000\n").is_err());
    }

    #[cfg(unix)]
    #[test]
    fn a_timeout_stops_and_reaps_the_owned_process_group() {
        let work = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/tests")
            .join(format!(
                "process-{}-{}",
                std::process::id(),
                SystemTime::now()
                    .duration_since(UNIX_EPOCH)
                    .unwrap()
                    .as_nanos()
            ));
        fs::create_dir_all(&work).unwrap();
        let log = work.join("process.log");
        let heartbeat = work.join("heartbeat");
        let mut command = Command::new("/bin/sh");
        command
            .args([
                "-c",
                "(while :; do printf x >> \"$1\"; sleep 0.03; done) & wait",
                "probe",
            ])
            .arg(&heartbeat);
        let error = run_logged(
            &mut command,
            &log,
            Some(Duration::from_millis(150)),
            &AtomicBool::new(false),
        );
        assert!(error.is_err());
        let length = fs::metadata(&heartbeat).unwrap().len();
        assert!(length > 0, "The child must be active before the timeout");
        std::thread::sleep(Duration::from_millis(200));
        assert_eq!(
            fs::metadata(&heartbeat).unwrap().len(),
            length,
            "A descendant was left running after the timeout"
        );
        fs::remove_dir_all(work).unwrap();
    }

    #[test]
    fn upstream_shell_patch_requires_its_exact_preimage() {
        let ctx =
            ContextPaths::new(&Path::new(env!("CARGO_MANIFEST_DIR")).join("../.."), None).unwrap();
        let original = fs::read_to_string(ctx.upstream().join("scripts/port.sh")).unwrap();
        let patched = portable_port_script(&original).unwrap();
        assert!(!patched.contains("${source_path,,}"));
        assert!(portable_port_script(&patched).is_err());
        let macos = macos_discovery_script(&patched).unwrap();
        assert!(macos.contains("added=$(python3 -I -c '"));
        assert!(macos_discovery_script(&macos).is_err());
        // Bind after the Windows adaptation, whose audited preimage stays intact.
        for text in [patched, native_port_script_for(&original, true).unwrap()] {
            let bound = inspected_boot_script(&text).unwrap();
            assert!(bound.contains("PS2_RELOADED_BOOT_ELF:?"));
            assert!(!bound.contains("program=${boot#"));
            assert!(inspected_boot_script(&bound).is_err());
        }
        // On Apple's Bash 3.2 the upstream expression fails, while the
        // adapter handles spaces, apostrophes and accented characters.
        let output = Command::new("/bin/bash").args(["-c", "set -eo pipefail; source_path=\"/tmp/Jogos d'Ação.ISO\"; case \"$(printf '%s' \"$source_path\" | tr '[:upper:]' '[:lower:]')\" in *.iso) printf ok;; esac"]).output().unwrap();
        assert!(output.status.success());
        assert_eq!(output.stdout, b"ok");
    }
}
