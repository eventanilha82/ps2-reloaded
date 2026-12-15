//! Build the original GS Windows dependencies from reviewed, pinned archives.
//! No download, global tool installation, GS device or guest CPU execution.
use crate::{ContextPaths, gs_source, run_logged, sha256, tool_path};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance, paths};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    fs,
    io::{Read, Seek, SeekFrom},
    path::{Component, Path, PathBuf},
    sync::atomic::{AtomicBool, Ordering},
    time::{Duration, SystemTime, UNIX_EPOCH},
};

#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct Dependency {
    pub name: String,
    pub version: String,
    pub url: String,
    pub archive: String,
    pub archive_sha256: String,
    pub archive_bytes: u64,
    pub root: String,
    pub files: u64,
    pub bytes: u64,
    pub tree_sha256: String,
    pub license: String,
    pub notices: Vec<String>,
    pub cmake_subdir: String,
    pub cmake_args: Vec<String>,
    pub exclude: Vec<String>,
}
#[derive(Clone, Debug, Deserialize, Serialize)]
pub struct Recipe {
    pub source_commit: String,
    pub dependency: Vec<Dependency>,
}

fn relative(value: &str) -> bool {
    !value.is_empty()
        && !value.contains(['\\', ':'])
        && Path::new(value)
            .components()
            .all(|c| matches!(c, Component::Normal(_)))
}
pub fn recipe() -> Result<Recipe> {
    #[derive(Deserialize)]
    struct Pins {
        gs_windows: Recipe,
    }
    let result: Recipe =
        toml::from_str::<Pins>(include_str!("../../../third_party/pins.toml"))?.gs_windows;
    let original: serde_json::Value =
        serde_json::from_str(include_str!("../../../native/gs_wgpu/source.json"))?;
    ensure!(
        original["pcsx2_commit"].as_str() == Some(&result.source_commit),
        "Windows dependencies and original GS revisions differ"
    );
    ensure!(
        result.dependency.len() == 7,
        "Windows GS dependency closure changed; review its sources"
    );
    validate_dependencies(&result.dependency)?;
    Ok(result)
}

pub(crate) fn validate_dependencies(dependencies: &[Dependency]) -> Result<()> {
    let mut names = std::collections::BTreeSet::new();
    for p in dependencies {
        ensure!(
            relative(&p.name)
                && !p.name.contains('/')
                && names.insert(&p.name)
                && relative(&p.archive)
                && !p.archive.contains('/')
                && relative(&p.root)
                && !p.root.contains('/')
                && (p.cmake_subdir.is_empty() || relative(&p.cmake_subdir))
                && p.archive_bytes > 0
                && p.archive_bytes <= 32 * 1024 * 1024
                && p.files > 0
                && p.files <= 10000
                && p.bytes > 0
                && p.bytes <= 128 * 1024 * 1024
                && !p.notices.is_empty()
                && p.notices.iter().all(|s| relative(s))
                && p.exclude
                    .iter()
                    .all(|s| relative(s) && s.starts_with(&(p.root.clone() + "/")))
                && identify::parse_hex32(&p.archive_sha256).is_some()
                && identify::parse_hex32(&p.tree_sha256).is_some(),
            "Invalid pinned Windows dependency: {}",
            p.name
        );
    }
    Ok(())
}
// Keep compiler basenames (notably clang-cl.exe) intact: driver mode can
// depend on argv[0]. Only existing directory components use their native
// short aliases. Nothing is relocated and no volume setting is changed.
#[cfg(windows)]
fn cmake_native_path(path: &Path) -> Result<PathBuf> {
    use std::os::windows::ffi::{OsStrExt, OsStringExt};
    use windows_sys::Win32::Storage::FileSystem::GetShortPathNameW;

    if !path.is_absolute() {
        return Ok(path.into());
    }
    let mut directory = path;
    let mut suffix = Vec::new();
    loop {
        match fs::metadata(directory) {
            Ok(meta) if meta.is_dir() => break,
            Ok(_) => {}
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => {}
            Err(error) => return Err(error.into()),
        }
        suffix.push(
            directory
                .file_name()
                .context("CMake path has no existing directory")?,
        );
        directory = directory.parent().context("CMake path has no parent")?;
    }
    let mut input: Vec<u16> = directory.as_os_str().encode_wide().collect();
    ensure!(!input.contains(&0), "CMake path contains NUL");
    input.push(0);
    // SAFETY: input is NUL terminated. A null output with zero capacity asks
    // Windows for the required buffer length, including the terminator.
    let capacity = unsafe { GetShortPathNameW(input.as_ptr(), std::ptr::null_mut(), 0) };
    ensure!(
        capacity > 0,
        "Cannot obtain native CMake directory: {}",
        std::io::Error::last_os_error()
    );
    let mut output = vec![0u16; capacity as usize];
    // SAFETY: output has exactly the writable capacity passed to Windows.
    let written = unsafe { GetShortPathNameW(input.as_ptr(), output.as_mut_ptr(), capacity) };
    ensure!(
        written > 0 && written < capacity,
        "Cannot read native CMake directory: {}",
        std::io::Error::last_os_error()
    );
    let mut result = PathBuf::from(std::ffi::OsString::from_wide(&output[..written as usize]));
    for name in suffix.into_iter().rev() {
        result.push(name);
    }
    Ok(result)
}
pub(crate) fn cmake_path(path: &Path) -> Result<String> {
    #[cfg(windows)]
    let native = cmake_native_path(path)?;
    #[cfg(windows)]
    let path = native.as_path();
    Ok(paths::simplify_extended_length(path)
        .to_str()
        .context("CMake path must be Unicode")?
        .replace('\\', "/"))
}

// Only the filesystem name is compact. The lock holder checks the full
// identity before preparing or reusing any source or build output.
pub(crate) fn compact_cache_slot(parent: &Path, identity: &str) -> PathBuf {
    parent.join(&identity[..16])
}

pub(crate) fn claim_cache_slot(directory: &Path, identity: &str) -> Result<()> {
    let marker = directory.join("identity");
    gs_source::private_mutable_file(&marker)?;
    if marker.try_exists()? {
        ensure!(
            fs::read_to_string(&marker)? == identity,
            "Windows cache directory is already bound to different inputs: {}",
            directory.display()
        );
    } else {
        fsx::write_atomic(&marker, identity)?;
    }
    Ok(())
}

pub(crate) struct WindowsToolDirectory(PathBuf);

impl WindowsToolDirectory {
    #[cfg(windows)]
    pub(crate) fn prepare(ctx: &ContextPaths, slot: &Path) -> Result<Self> {
        use std::io::ErrorKind;

        let root = ctx.project.join(".work/gs-tools");
        match fs::create_dir(&root) {
            Ok(()) => {}
            Err(error) if error.kind() == ErrorKind::AlreadyExists => {
                gs_source::private_directory(&root)?;
            }
            Err(error) => return Err(error.into()),
        }
        let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let base = root.join(format!("{:x}-{stamp:x}", std::process::id()));
        fs::create_dir(&base)?;
        let tools = Self(base);

        // Windows may create system-managed junctions in its process profile.
        // Move legacy scratch directories as a unit outside the checked cache.
        let retired = tools.0.with_extension("previous");
        for name in ["home", "tmp", "cache"] {
            let legacy = slot.join(name);
            match fs::symlink_metadata(&legacy) {
                Ok(meta) => ensure!(
                    meta.is_dir() && !meta.is_symlink(),
                    "Legacy Windows tool directory must be a private directory: {}",
                    legacy.display()
                ),
                Err(error) if error.kind() == ErrorKind::NotFound => continue,
                Err(error) => return Err(error.into()),
            }
            gs_source::private_directory(&retired)?;
            fs::rename(&legacy, retired.join(name)).with_context(|| {
                format!(
                    "Cannot move legacy Windows tool directory {}",
                    legacy.display()
                )
            })?;
        }
        Ok(tools)
    }

    #[cfg(not(windows))]
    pub(crate) fn prepare(_ctx: &ContextPaths, slot: &Path) -> Result<Self> {
        Ok(Self(slot.to_path_buf()))
    }

    pub(crate) fn path(&self) -> &Path {
        &self.0
    }
}

#[cfg(windows)]
impl Drop for WindowsToolDirectory {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

#[derive(Clone, Debug, Deserialize, Serialize)]
struct FileInput {
    path: PathBuf,
    sha256: String,
}
fn file_input(path: &Path) -> Result<FileInput> {
    let path = paths::canonical_existing(path, &std::env::current_dir()?)?;
    Ok(FileInput {
        sha256: sha256(&path)?,
        path,
    })
}
#[derive(Clone, Debug, Deserialize, Serialize)]
pub(crate) struct Toolchain {
    tools: BTreeMap<String, FileInput>,
    sdk_files: BTreeMap<String, FileInput>,
    environment: BTreeMap<String, String>,
    clang_depfiles: FileInput,
}
fn find_tool(ctx: &ContextPaths, name: &str) -> Result<Option<FileInput>> {
    for directory in std::env::split_paths(&tool_path(ctx)?) {
        let candidate = directory.join(name);
        if candidate.is_file() {
            return Ok(Some(file_input(&candidate)?));
        }
    }
    if name == "nasm.exe"
        && let Some(dir) = std::env::var_os("ProgramFiles")
    {
        let candidate = PathBuf::from(dir).join("NASM/nasm.exe");
        if candidate.is_file() {
            return Ok(Some(file_input(&candidate)?));
        }
    }
    Ok(None)
}
pub(crate) fn installed_tool(ctx: &ContextPaths, name: &str) -> Result<PathBuf> {
    Ok(find_tool(ctx, name)?
        .with_context(|| format!("Installed Windows tool is missing: {name}"))?
        .path)
}
pub(crate) fn tool(tc: &Toolchain, name: &str) -> Result<String> {
    cmake_path(
        &tc.tools
            .get(name)
            .context("Missing installed Windows tool")?
            .path,
    )
}
pub(crate) fn toolchain(ctx: &ContextPaths) -> Result<Toolchain> {
    let mut tools = BTreeMap::new();
    for name in [
        "cmake", "ninja", "clang-cl", "link", "lib", "rc", "mt", "ml64",
    ] {
        tools.insert(
            name.into(),
            find_tool(ctx, &format!("{name}.exe"))?
                .with_context(|| format!("Installed Windows tool is missing: {name}"))?,
        );
    }
    #[cfg(windows)]
    let tar = file_input(&gs_source::windows_tar_path()?)?;
    #[cfg(not(windows))]
    let tar = find_tool(ctx, "tar.exe")?.context("Installed Windows tool is missing: tar")?;
    tools.insert("tar".into(), tar);
    if let Some(tool) = find_tool(ctx, "nasm.exe")? {
        tools.insert("nasm".into(), tool);
    }
    let mut environment = BTreeMap::new();
    for key in [
        "PROCESSOR_ARCHITECTURE",
        "VSINSTALLDIR",
        "VCINSTALLDIR",
        "VCToolsInstallDir",
        "VCToolsVersion",
        "WindowsSdkDir",
        "WindowsSDKVersion",
        "UniversalCRTSdkDir",
        "UCRTVersion",
        "INCLUDE",
        "LIB",
        "LIBPATH",
    ] {
        environment.insert(
            key.into(),
            std::env::var(key).with_context(|| {
                format!("Run from the installed x64 MSVC environment: missing {key}")
            })?,
        );
    }
    // CMake reads the native host ISA from these Windows variables. Preserve
    // and bind the real values; do not synthesize a cross-compilation target.
    if let Ok(value) = std::env::var("PROCESSOR_ARCHITEW6432") {
        environment.insert("PROCESSOR_ARCHITEW6432".into(), value);
    }
    for key in ["PROCESSOR_ARCHITECTURE", "PROCESSOR_ARCHITEW6432"] {
        if let Some(value) = environment.get(key) {
            ensure!(
                value.eq_ignore_ascii_case("AMD64"),
                "Windows GS dependencies require native AMD64: {key}={value}"
            );
        }
    }
    let sdk = PathBuf::from(&environment["WindowsSdkDir"]);
    let version = environment["WindowsSDKVersion"].trim_end_matches(['\\', '/']);
    let vc = PathBuf::from(&environment["VCToolsInstallDir"]);
    let mut sdk_files = BTreeMap::new();
    for (name, path) in [
        ("d3d12.h", sdk.join(format!("Include/{version}/um/d3d12.h"))),
        (
            "sdkddkver.h",
            sdk.join(format!("Include/{version}/shared/sdkddkver.h")),
        ),
        (
            "stdio.h",
            sdk.join(format!("Include/{version}/ucrt/stdio.h")),
        ),
        ("vcruntime.h", vc.join("include/vcruntime.h")),
        ("xutility", vc.join("include/xutility")),
        ("msvcrt.lib", vc.join("lib/x64/msvcrt.lib")),
        (
            "kernel32.lib",
            sdk.join(format!("Lib/{version}/um/x64/kernel32.lib")),
        ),
        (
            "ucrt.lib",
            sdk.join(format!("Lib/{version}/ucrt/x64/ucrt.lib")),
        ),
    ] {
        sdk_files.insert(name.into(), file_input(&path)?);
    }
    let rules = ctx
        .project
        .join("native/gs_wgpu/dependencies/windows/clang-cl-depfiles.cmake");
    gs_source::regular_or_absent(&rules)?;
    let clang_depfiles = file_input(&rules)?;
    let expected_rules =
        include_bytes!("../../../native/gs_wgpu/dependencies/windows/clang-cl-depfiles.cmake");
    ensure!(
        clang_depfiles.sha256 == identify::hex(&identify::sha256(expected_rules)),
        "Windows CMake dependency rules differ from the launcher"
    );
    Ok(Toolchain {
        tools,
        sdk_files,
        environment,
        clang_depfiles,
    })
}
/// Inspect the installed build environment without preparing any dependency cache.
pub fn inspect_build_environment(ctx: &ContextPaths) -> Result<()> {
    toolchain(ctx)?;
    Ok(())
}

pub(crate) fn verify_toolchain(tools: &Toolchain) -> Result<()> {
    for item in tools
        .tools
        .values()
        .chain(tools.sdk_files.values())
        .chain(std::iter::once(&tools.clang_depfiles))
    {
        ensure!(
            sha256(&item.path)? == item.sha256,
            "Installed Windows build input changed: {}",
            item.path.display()
        );
    }
    Ok(())
}
pub(crate) fn prepare_sources(
    ctx: &ContextPaths,
    parent: &Path,
    archives: &Path,
    recipe: &Recipe,
    cancel: &AtomicBool,
) -> Result<BTreeMap<String, PathBuf>> {
    let base = parent.join("sources");
    gs_source::private_directory(&base)?;
    let lock = base.join("prepare.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(
        guard.is_held(),
        "Windows dependency source preparation is already active"
    );
    let mut result = BTreeMap::new();
    for p in &recipe.dependency {
        ensure!(
            !cancel.load(Ordering::Relaxed),
            "Windows dependency preparation cancelled"
        );
        let archive = archives.join(&p.archive);
        ensure!(
            fs::metadata(&archive)?.len() == p.archive_bytes,
            "Windows dependency archive size differs: {}",
            p.name
        );
        let mut data = Vec::new();
        fs::File::open(&archive)?
            .take(p.archive_bytes + 1)
            .read_to_end(&mut data)?;
        ensure!(
            data.len() as u64 == p.archive_bytes
                && identify::hex(&identify::sha256(&data)) == p.archive_sha256,
            "Windows dependency archive differs: {}",
            p.name
        );
        let container = compact_cache_slot(&base, &p.archive_sha256);
        gs_source::private_directory(&container)?;
        claim_cache_slot(&container, &p.archive_sha256)?;
        let source = container.join("src");
        if !source.try_exists()? {
            let stage = container.join(format!(
                "unpack-{}-{}",
                std::process::id(),
                SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
            ));
            fs::create_dir(&stage)?;
            let local = stage.join(&p.archive);
            fsx::write_atomic(&local, &data)?;
            let log = container.join("extract.log");
            gs_source::private_mutable_file(&log)?;
            let mut cmd = gs_source::tar_command(ctx, &stage)?;
            for exclude in &p.exclude {
                cmd.arg(format!("--exclude={exclude}"));
            }
            cmd.arg("-xf").arg(&local).arg("-C").arg(&stage);
            ensure!(
                run_logged(&mut cmd, &log, Some(Duration::from_secs(90)), cancel)?.success(),
                "Cannot unpack {}; log: {}",
                p.name,
                log.display()
            );
            gs_source::verify_pinned_tree(
                &stage.join(&p.root),
                p.files,
                p.bytes,
                &p.tree_sha256,
                cancel,
            )?;
            fs::rename(stage.join(&p.root), &source)?;
            fs::remove_dir_all(stage)?; // Only this freshly created unpacking area.
        }
        gs_source::verify_pinned_tree(&source, p.files, p.bytes, &p.tree_sha256, cancel)?;
        result.insert(p.name.clone(), source);
    }
    Ok(result)
}
#[derive(Deserialize, Serialize)]
struct Inputs {
    recipe: Recipe,
    toolchain: Toolchain,
    project: PathBuf,
    builder_sha256: String,
    probe_files: BTreeMap<String, String>,
}
#[derive(Deserialize, Serialize)]
struct Origin {
    format: u32,
    identity: String,
    inputs: Inputs,
    prefix: gs_source::Tree,
    probe_sha256: String,
    imports_sha256: String,
    c_runtime_checked_units: usize,
}
#[derive(Debug, Serialize)]
pub struct Build {
    pub directory: PathBuf,
    pub prefix: PathBuf,
    pub probe: PathBuf,
    pub log: PathBuf,
    pub identity: String,
    pub prefix_tree_sha256: String,
    pub reused: bool,
    pub jpeg_simd_enabled: bool,
    pub c_runtime_checked_units: usize,
    pub api_checks: u64,
    pub probe_arch: &'static str,
    #[serde(skip)]
    pub(crate) toolchain: Toolchain,
}
pub(crate) struct CmakeBuild<'a> {
    ctx: &'a ContextPaths,
    directory: &'a Path,
    program: &'a str,
    log: &'a Path,
    cancel: &'a AtomicBool,
    #[cfg(windows)]
    telemetry: Option<PathBuf>,
}

impl<'a> CmakeBuild<'a> {
    pub(crate) fn new(
        ctx: &'a ContextPaths,
        directory: &'a Path,
        tc: &'a Toolchain,
        log: &'a Path,
        cancel: &'a AtomicBool,
    ) -> Result<Self> {
        let program = tc.tools["cmake"]
            .path
            .to_str()
            .context("Invalid CMake tool path")?;
        Ok(Self {
            ctx,
            directory,
            program,
            log,
            cancel,
            // CMake may invoke the selected linker during configuration and build.
            #[cfg(windows)]
            telemetry: crate::windows_host::optional_linker_telemetry(ctx, directory, tc, cancel),
        })
    }

    pub(crate) fn run(&self, args: &[String], limit: u64) -> Result<()> {
        let mut cmd = gs_source::command(self.ctx, self.directory, self.program)?;
        cmd.args(args);
        let status = crate::run_logged_inner(
            &mut cmd,
            self.log,
            Some(Duration::from_secs(limit)),
            self.cancel,
            #[cfg(windows)]
            self.telemetry.as_deref(),
        )
        .with_context(|| format!("CMake invocation {args:?}"))?;
        ensure!(
            status.success(),
            "CMake invocation {args:?} exited with {status}; log: {}",
            self.log.display()
        );
        Ok(())
    }
}
pub(crate) fn configure_args(
    source: &Path,
    build: &Path,
    prefix: &Path,
    tc: &Toolchain,
) -> Result<Vec<String>> {
    let mut args = vec![
        "-S".into(),
        cmake_path(source)?,
        "-B".into(),
        cmake_path(build)?,
        "-G".into(),
        "Ninja".into(),
    ];
    for flag in [
        "CMAKE_BUILD_TYPE=Release",
        "BUILD_SHARED_LIBS=OFF",
        "BUILD_TESTING=OFF",
        "CMAKE_POLICY_DEFAULT_CMP0091=NEW",
        "CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL",
        "CMAKE_EXPORT_COMPILE_COMMANDS=ON",
        "CMAKE_FIND_USE_PACKAGE_REGISTRY=OFF",
        "CMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF",
        "CMAKE_FIND_USE_CMAKE_ENVIRONMENT_PATH=OFF",
        "CMAKE_FIND_USE_SYSTEM_ENVIRONMENT_PATH=OFF",
    ] {
        args.push(format!("-D{flag}"));
    }
    for (name, key) in [
        ("CMAKE_C_COMPILER", "clang-cl"),
        ("CMAKE_CXX_COMPILER", "clang-cl"),
        ("CMAKE_LINKER", "link"),
        ("CMAKE_AR", "lib"),
        ("CMAKE_RC_COMPILER", "rc"),
        ("CMAKE_MT", "mt"),
        ("CMAKE_MAKE_PROGRAM", "ninja"),
    ] {
        args.push(format!("-D{name}={}", cmake_path(&tc.tools[key].path)?));
    }
    args.push(format!("-DCMAKE_PREFIX_PATH={}", cmake_path(prefix)?));
    args.push(format!("-DCMAKE_INSTALL_PREFIX={}", cmake_path(prefix)?));
    // Match CMake's upstream clang-cl depfile rules. Ninja reads dependencies
    // from the compiler's file instead of normalizing /showIncludes output.
    args.push(format!(
        "-DCMAKE_USER_MAKE_RULES_OVERRIDE={}",
        cmake_path(&tc.clang_depfiles.path)?
    ));
    Ok(args)
}
pub(crate) fn crt_units(build: &Path) -> Result<usize> {
    #[derive(Deserialize)]
    struct Unit {
        file: String,
        command: String,
    }
    let units: Vec<Unit> = serde_json::from_slice(&fs::read(build.join("compile_commands.json"))?)?;
    let mut count = 0;
    for unit in units {
        if matches!(
            Path::new(&unit.file).extension().and_then(|s| s.to_str()),
            Some("c" | "cc" | "cpp" | "cxx")
        ) {
            let args: Vec<_> = unit.command.split_whitespace().collect();
            ensure!(
                args.iter().any(|s| matches!(*s, "/MD" | "-MD"))
                    && !args
                        .iter()
                        .any(|s| matches!(*s, "/MT" | "-MT" | "/MTd" | "-MTd" | "/MDd" | "-MDd")),
                "Windows dependency did not use Release /MD: {}",
                unit.file
            );
            count += 1;
        }
    }
    ensure!(
        count > 0,
        "Missing effective Windows C/C++ compile commands"
    );
    Ok(count)
}
fn verify_imports(prefix: &Path, file: &Path) -> Result<()> {
    let prefix = prefix.canonicalize()?;
    let lines = fs::read_to_string(file)?;
    let mut count = 0;
    for line in lines.lines().filter(|s| !s.is_empty()) {
        let path = Path::new(line).canonicalize()?;
        ensure!(
            path.starts_with(&prefix)
                && path
                    .extension()
                    .and_then(|s| s.to_str())
                    .is_some_and(|s| s.eq_ignore_ascii_case("lib")),
            "Dependency import is outside the private static prefix: {}",
            path.display()
        );
        count += 1;
    }
    ensure!(
        count == 9,
        "Windows dependency static import closure changed"
    );
    Ok(())
}
fn verify_sources(
    sources: &BTreeMap<String, PathBuf>,
    recipe: &Recipe,
    cancel: &AtomicBool,
) -> Result<()> {
    for p in &recipe.dependency {
        gs_source::verify_pinned_tree(&sources[&p.name], p.files, p.bytes, &p.tree_sha256, cancel)?;
    }
    Ok(())
}
pub fn prepare(ctx: &ContextPaths, archives: &Path, cancel: &AtomicBool) -> Result<Build> {
    ensure!(
        cfg!(all(target_os = "windows", target_arch = "x86_64")),
        "Windows GS dependencies require a native Windows x86_64 build host"
    );
    let recipe = recipe()?;
    let tc = toolchain(ctx)?;
    let jpeg_simd_enabled = tc.tools.contains_key("nasm");
    let project = ctx.project.join("native/gs_wgpu/dependencies/windows");
    let probe_files = ["CMakeLists.txt", "packages.cmake", "probe.cpp"]
        .into_iter()
        .map(|n| Ok((n.to_owned(), sha256(&project.join(n))?)))
        .collect::<Result<BTreeMap<_, _>>>()?;
    let inputs = Inputs {
        recipe,
        toolchain: tc,
        project: paths::simplify_extended_length(&ctx.project),
        builder_sha256: identify::hex(&identify::sha256(include_bytes!("gs_windows.rs"))),
        probe_files,
    };
    let component_toolchain = inputs.toolchain.clone();
    let identity = identify::hex(&identify::sha256(&serde_json::to_vec(&inputs)?));
    let base = gs_source::cache_base(ctx)?.join("windows-deps");
    gs_source::private_directory(&base)?;
    let sources = prepare_sources(ctx, &base, archives, &inputs.recipe, cancel)?;
    let directory = compact_cache_slot(&base, &identity);
    gs_source::private_directory(&directory)?;
    let lock = directory.join("build.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(
        guard.is_held(),
        "Windows dependency build is already active"
    );
    claim_cache_slot(&directory, &identity)?;
    let tools = WindowsToolDirectory::prepare(ctx, &directory)?;
    gs_source::private_tree(&directory)?;
    let prefix = directory.join("prefix");
    gs_source::private_directory(&prefix)?;
    let probe_dir = directory.join("probe");
    gs_source::private_directory(&probe_dir)?;
    let probe = probe_dir.join("ps2_gs_windows_dependencies.exe");
    let imports = probe_dir.join("imports.txt");
    let log = directory.join("build.log");
    gs_source::private_mutable_file(&log)?;
    let origin_path = directory.join("origin.json");
    gs_source::private_mutable_file(&origin_path)?;
    let reused = origin_path.try_exists()?;
    let units = if reused {
        let origin: Origin = serde_json::from_slice(&fs::read(&origin_path)?)?;
        ensure!(
            origin.format == 1
                && origin.identity == identity
                && serde_json::to_value(&origin.inputs)? == serde_json::to_value(&inputs)?
                && gs_source::fingerprint(
                    &prefix,
                    origin.prefix.files,
                    origin.prefix.bytes,
                    cancel
                )? == origin.prefix
                && sha256(&probe)? == origin.probe_sha256
                && sha256(&imports)? == origin.imports_sha256,
            "Cached Windows GS dependencies changed; inspect them before reuse"
        );
        verify_imports(&prefix, &imports)?;
        origin.c_runtime_checked_units
    } else {
        let cmake = CmakeBuild::new(ctx, tools.path(), &inputs.toolchain, &log, cancel)?;
        let mut total = 0;
        for p in &inputs.recipe.dependency {
            let build = directory.join(format!("b-{}", p.name));
            gs_source::private_directory(&build)?;
            let mut args = configure_args(
                &sources[&p.name].join(&p.cmake_subdir),
                &build,
                &prefix,
                &inputs.toolchain,
            )?;
            for arg in &p.cmake_args {
                args.push(format!("-D{arg}"));
            }
            if matches!(p.name.as_str(), "png" | "freetype") {
                args.extend([
                    "-DZLIB_USE_STATIC_LIBS=ON".into(),
                    format!("-DZLIB_LIBRARY={}", cmake_path(&prefix.join("lib/zs.lib"))?),
                    format!(
                        "-DZLIB_INCLUDE_DIR={}",
                        cmake_path(&prefix.join("include"))?
                    ),
                ]);
            }
            if p.name == "freetype" {
                args.extend([
                    format!(
                        "-DPNG_LIBRARY={}",
                        cmake_path(&prefix.join("lib/libpng16_static.lib"))?
                    ),
                    format!(
                        "-DPNG_PNG_INCLUDE_DIR={}",
                        cmake_path(&prefix.join("include"))?
                    ),
                ]);
            }
            if p.name == "jpeg" {
                let enabled = if jpeg_simd_enabled { "ON" } else { "OFF" };
                args.extend([
                    format!("-DWITH_SIMD={enabled}"),
                    format!("-DREQUIRE_SIMD={enabled}"),
                ]);
                if let Some(nasm) = inputs.toolchain.tools.get("nasm") {
                    args.push(format!(
                        "-DCMAKE_ASM_NASM_COMPILER={}",
                        cmake_path(&nasm.path)?
                    ));
                }
            }
            cmake.run(&args, 120)?;
            total += crt_units(&build)?;
            cmake.run(
                &[
                    "--build".into(),
                    cmake_path(&build)?,
                    "--parallel".into(),
                    "2".into(),
                ],
                600,
            )?;
            cmake.run(&["--install".into(), cmake_path(&build)?], 90)?;
            for notice in &p.notices {
                let relative = Path::new("share/ps2-reloaded/licenses")
                    .join(&p.name)
                    .join(notice);
                let target = prefix.join(relative);
                fs::create_dir_all(target.parent().unwrap())?;
                gs_source::private_mutable_file(&target)?;
                fsx::write_atomic(&target, fs::read(sources[&p.name].join(notice))?)?;
            }
            gs_source::verify_pinned_tree(
                &sources[&p.name],
                p.files,
                p.bytes,
                &p.tree_sha256,
                cancel,
            )?;
        }
        let mut args = configure_args(&project, &probe_dir, &prefix, &inputs.toolchain)?;
        args.push(format!("-DPS2_GS_PRIVATE_PREFIX={}", cmake_path(&prefix)?));
        cmake.run(&args, 120)?;
        total += crt_units(&probe_dir)?;
        cmake.run(
            &[
                "--build".into(),
                cmake_path(&probe_dir)?,
                "--parallel".into(),
                "2".into(),
            ],
            120,
        )?;
        verify_imports(&prefix, &imports)?;
        total
    };
    let probe_arch = crate::native_arch(&probe)?;
    ensure!(
        probe_arch == "x86_64",
        "Windows dependency probe is not native AMD64"
    );
    // A cached library set still has to pass the same real API roundtrips.
    let log_offset = fs::metadata(&log).map_or(0, |m| m.len());
    let mut check = gs_source::command(
        ctx,
        tools.path(),
        probe.to_str().context("Invalid dependency probe path")?,
    )?;
    ensure!(
        run_logged(&mut check, &log, Some(Duration::from_secs(30)), cancel)?.success(),
        "Windows dependency API probe failed; log: {}",
        log.display()
    );
    let mut probe_output = fs::File::open(&log)?;
    probe_output.seek(SeekFrom::Start(log_offset))?;
    let mut bytes = Vec::new();
    probe_output.take(16 * 1024).read_to_end(&mut bytes)?;
    let result: serde_json::Value =
        serde_json::from_slice(&bytes).context("Missing Windows dependency API report")?;
    ensure!(
        result["format"] == 1
            && result["passed"] == true
            && result["static_dependency_groups"] == 7
            && result["checks"] == 102
            && result["GS_or_guest_CPU_started"] == false,
        "Incomplete Windows dependency API report"
    );
    let api_checks = result["checks"]
        .as_u64()
        .context("Missing dependency check count")?;
    verify_sources(&sources, &inputs.recipe, cancel)?;
    verify_toolchain(&inputs.toolchain)?;
    for (name, expected) in &inputs.probe_files {
        ensure!(
            sha256(&project.join(name))? == *expected,
            "Windows dependency probe source changed"
        );
    }
    let tree = gs_source::fingerprint(&prefix, 20000, 128 * 1024 * 1024, cancel)?;
    let prefix_tree_sha256 = tree.sha256.clone();
    if !reused {
        fsx::write_atomic(
            &origin_path,
            serde_json::to_vec_pretty(&Origin {
                format: 1,
                identity: identity.clone(),
                inputs,
                prefix: tree,
                probe_sha256: sha256(&probe)?,
                imports_sha256: sha256(&imports)?,
                c_runtime_checked_units: units,
            })?,
        )?;
    }
    Ok(Build {
        directory,
        prefix,
        probe,
        log,
        identity,
        prefix_tree_sha256,
        reused,
        jpeg_simd_enabled,
        c_runtime_checked_units: units,
        api_checks,
        probe_arch,
        toolchain: component_toolchain,
    })
}

pub(crate) fn component_args(
    build: &Build,
    source: &Path,
    directory: &Path,
) -> Result<Vec<String>> {
    let mut args = configure_args(source, directory, &build.prefix, &build.toolchain)?;
    args.push(format!(
        "-DCMAKE_ASM_MASM_COMPILER={}",
        cmake_path(&build.toolchain.tools["ml64"].path)?
    ));
    args.push(format!(
        "-DPS2_GS_PRIVATE_PREFIX={}",
        cmake_path(&build.prefix)?
    ));
    Ok(args)
}
pub(crate) fn cmake_program(build: &Build) -> Result<&str> {
    build.toolchain.tools["cmake"]
        .path
        .to_str()
        .context("Invalid installed CMake path")
}

#[cfg(test)]
mod compact_cache_tests {
    use super::*;

    #[test]
    fn compact_cache_rejects_conflicting_full_identity_before_reusing_outputs() -> Result<()> {
        let root = std::env::temp_dir().join(format!(
            "ps2-reloaded-build-identity-{}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        fs::create_dir(&root)?;
        let identity = format!("{}{}", "1".repeat(16), "2".repeat(48));
        let conflict = format!("{}{}", "1".repeat(16), "3".repeat(48));
        let slot = compact_cache_slot(&root, &identity);
        assert_eq!(slot, compact_cache_slot(&root, &conflict));
        fs::create_dir(&slot)?;
        claim_cache_slot(&slot, &identity)?;
        let marker = slot.join("identity");
        let stamp = fs::metadata(&marker)?.modified()?;
        claim_cache_slot(&slot, &identity)?;
        assert!(claim_cache_slot(&slot, &conflict).is_err());
        assert_eq!(fs::read_to_string(&marker)?, identity);
        assert_eq!(fs::metadata(&marker)?.modified()?, stamp);
        fs::remove_dir_all(root)?;
        Ok(())
    }

    #[test]
    fn pinned_dependency_is_extracted_and_reused_in_a_short_source_directory() -> Result<()> {
        let project = std::env::temp_dir().join(format!(
            "ps2-reloaded-source-{}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        let ctx = ContextPaths {
            state: project.join("state"),
            project,
        };
        let cancel = AtomicBool::new(false);
        let mut recipe = recipe()?;
        recipe.dependency.retain(|item| item.name == "freetype");
        let [dependency] = recipe.dependency.as_mut_slice() else {
            anyhow::bail!("Missing FreeType recipe for the source layout regression");
        };
        let checkout = ctx.project.join("owned");
        let original = checkout.join(&dependency.root);
        let header = Path::new("include/freetype/internal/services/owned.h");
        fs::create_dir_all(original.join(header.parent().context("Missing header directory")?))?;
        fs::write(original.join(header), b"/* own header */\n")?;
        let tree = gs_source::fingerprint(&original, 1, 1024, &cancel)?;
        dependency.files = tree.files;
        dependency.bytes = tree.bytes;
        dependency.tree_sha256 = tree.sha256;
        #[cfg(windows)]
        let (archive_name, archive_flags) = ("owned.zip", "-caf");
        #[cfg(not(windows))]
        let (archive_name, archive_flags) = ("owned.tar", "-cf");
        dependency.archive = archive_name.into();
        dependency.exclude.clear();
        let archive = ctx.project.join(&dependency.archive);
        let mut tar = gs_source::tar_command(&ctx, &checkout)?;
        #[cfg(windows)]
        {
            let system = Path::new(tar.get_program())
                .parent()
                .context("Missing Windows system archive directory")?;
            let project_tools = ctx.project.join(".tools/native/bin");
            fs::create_dir_all(&project_tools)?;
            // Give the project tool path a usable executable that cannot unpack the ZIP.
            fs::copy(system.join("where.exe"), project_tools.join("tar.exe"))?;
        }
        assert!(
            tar.arg(archive_flags)
                .arg(&archive)
                .arg("-C")
                .arg(&checkout)
                .arg(&dependency.root)
                .status()?
                .success()
        );
        dependency.archive_bytes = fs::metadata(&archive)?.len();
        dependency.archive_sha256 = sha256(&archive)?;
        let identity = dependency.archive_sha256.clone();
        let parent = ctx.project.join("dependencies");
        let legacy = parent
            .join("sources")
            .join(&identity)
            .join(&dependency.root);
        fs::create_dir_all(&legacy)?;
        fs::write(legacy.join("old-local-file"), b"preserve previous layout")?;

        let expected = parent.join("sources").join(&identity[..16]).join("src");
        let staged = prepare_sources(&ctx, &parent, &ctx.project, &recipe, &cancel)?;
        assert_eq!(staged["freetype"], expected);
        assert_eq!(fs::read(expected.join(header))?, b"/* own header */\n");
        let marker = expected.with_file_name("identity");
        assert_eq!(fs::read_to_string(&marker)?, identity);
        let initial_header = fs::metadata(expected.join(header))?.modified()?;
        assert_eq!(
            prepare_sources(&ctx, &parent, &ctx.project, &recipe, &cancel)?,
            staged
        );
        assert_eq!(
            fs::metadata(expected.join(header))?.modified()?,
            initial_header
        );
        assert_eq!(
            fs::read(legacy.join("old-local-file"))?,
            b"preserve previous layout"
        );
        fs::remove_dir_all(ctx.project)?;
        Ok(())
    }
}

#[cfg(all(test, windows))]
mod tests {
    use super::*;
    use std::os::windows::ffi::OsStrExt;

    #[test]
    fn cmake_path_preserves_native_file_and_output_identity() -> Result<()> {
        let root = std::env::temp_dir().join(format!(
            "ps2-reloaded CMake d'Ação {}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        ));
        fs::create_dir(&root)?;
        let result = (|| -> Result<()> {
            let source = root.join("clang-cl.exe");
            fs::write(&source, b"Owned path fixture\0\xff")?;
            let before = (sha256(&source)?, fs::metadata(&source)?.modified()?);
            let alias = PathBuf::from(cmake_path(&source)?);
            ensure!(
                alias.canonicalize()? == source.canonicalize()?,
                "CMake alias changed file identity"
            );
            ensure!(
                alias.file_name() == source.file_name(),
                "Compiler basename changed"
            );
            let future = root.join("not created/output file.lib");
            let future_alias = PathBuf::from(cmake_path(&future)?);
            ensure!(
                !future.exists() && !future.parent().unwrap().exists(),
                "Path conversion created output data"
            );
            fs::create_dir(future_alias.parent().unwrap())?;
            fs::write(&future_alias, b"Owned future output")?;
            ensure!(
                fs::read(&future)? == b"Owned future output",
                "Future output reached another directory"
            );
            ensure!(
                before == (sha256(&source)?, fs::metadata(&source)?.modified()?),
                "Read-only source changed"
            );
            ensure!(
                cmake_path(Path::new("relative/output.lib"))? == "relative/output.lib",
                "Relative path changed"
            );
            let original = paths::simplify_extended_length(&root)
                .as_os_str()
                .encode_wide()
                .count();
            let native = cmake_path(&root)?.encode_utf16().count();
            println!(
                "WINDOWS_CMAKE_PATH_RESULT {}",
                serde_json::json!({
                    "passed":true,"cases":4,"existing_file_and_mtime_preserved":true,
                    "executable_basename_preserved":true,"absent_output_reaches_same_directory":true,
                    "relative_path_preserved":true,"original_directory_UTF16_units":original,
                    "native_directory_UTF16_units":native,"short_aliases_available":native < original,
                    "files_relocated_or_volume_configuration_changed":false
                })
            );
            Ok(())
        })();
        fs::remove_dir_all(&root)?;
        result
    }
}
