//! Verify and stage the pinned GS source archive; never edit a checkout.
use crate::{ContextPaths, run_logged, sha256, source_patch, tool_path};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{
    collections::BTreeMap,
    ffi::OsStr,
    fs,
    io::Read,
    path::{Path, PathBuf},
    process::Command,
    sync::atomic::{AtomicBool, Ordering},
    time::{Duration, SystemTime, UNIX_EPOCH},
};

const RECIPE: &str = include_str!("../../../native/gs_wgpu/source.json");
const PINS: &str = include_str!("../../../third_party/pins.toml");
const MAX_ARCHIVE_BYTES: u64 = 32 * 1024 * 1024;
// The pinned GS archive can take over a minute to extract on Windows.
const SOURCE_EXTRACT_TIMEOUT: Duration = Duration::from_secs(if cfg!(windows) { 180 } else { 60 });

#[derive(Deserialize)]
struct Recipe {
    format: u32,
    pcsx2_commit: String,
    archive_sha256: String,
    root: String,
    files: u64,
    bytes: u64,
    tree_sha256: String,
    helpers: Vec<Helper>,
    helpers_output_sha256: String,
}
#[derive(Deserialize)]
struct Helper {
    source: String,
    signature: String,
    source_sha256: String,
    function_sha256: String,
}

#[derive(Debug, Serialize)]
pub struct Prepared {
    pub source: PathBuf,
    pub helpers: PathBuf,
    pub frontend: PathBuf,
    pub include_root: PathBuf,
    pub active_source: PathBuf,
    pub active_tree_sha256: String,
    pub active_source_overrides: usize,
    pub(crate) metal_init_source_sha256: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub(crate) metal_pipeline_profile: Option<MetalPipelineHashes>,
}

#[derive(Debug, Serialize)]
pub(crate) struct MetalPipelineHashes {
    patch_sha256: String,
    device_sha256: String,
    header_sha256: String,
}

fn active_source_path(source: &Path) -> Result<PathBuf> {
    active_source_path_for(source, std::env::consts::OS)
}

fn active_source_path_for(source: &Path, target_os: &str) -> Result<PathBuf> {
    let parent = source.parent().context("GS source has no cache parent")?;
    let mut replacements = format!(
        "{}{}{}{}{}{}{}{}",
        source_patch::GS_FRONTEND_PATCH,
        source_patch::GS_CACHE_PATCH,
        source_patch::GS_PRIMITIVE_PATCH,
        source_patch::GS_READBACK_PATCH,
        source_patch::GS_UPLOAD_HISTORY_PATCH,
        source_patch::GS_METAL_INIT_PATCH,
        source_patch::GS_FRAME_HISTORY_PATCH,
        source_patch::GS_VULKAN_FEEDBACK_PATCH
    );
    if target_os == "macos" {
        replacements.push_str(source_patch::GS_METAL_PROFILE_PATCH);
        replacements.push_str(source_patch::GS_METAL_ALPHA_DEPTH_PATCH);
    }
    let revision = digest(replacements);
    if target_os == "windows" {
        // Installed Windows build tools can reject long dependency-header paths.
        // Bind both full identities in one full SHA, without an archive-root or
        // second hash in the active path. Complete tree verification is unchanged.
        let archive = parent
            .file_name()
            .and_then(|p| p.to_str())
            .context("GS archive cache has no identity")?;
        ensure!(
            archive.len() == 64 && archive.bytes().all(|b| b.is_ascii_hexdigit()),
            "Invalid GS archive cache identity"
        );
        let base = parent
            .parent()
            .and_then(Path::parent)
            .context("GS source has no cache root")?;
        return Ok(base
            .join("active")
            .join(digest(format!("{archive}\n{revision}"))));
    }
    Ok(parent
        .join("overrides")
        .join(revision)
        .join(source.file_name().context("GS source has no name")?))
}

fn derived_files(source: &Path) -> Result<BTreeMap<String, String>> {
    let (metal_device, metal_header) = source_patch::gs_metal_sources(source)?;
    let mut changes = BTreeMap::from([
        (
            source_patch::GS_FRONTEND_PATH.into(),
            source_patch::gs_frontend(source)?,
        ),
        (
            format!("pcsx2/{}", source_patch::GS_CACHE_HEADER),
            source_patch::gs_cache_header(source)?,
        ),
        (
            format!("pcsx2/{}", source_patch::GS_PRIMITIVE_HEADER),
            source_patch::gs_primitive_header(source)?,
        ),
        (
            format!("pcsx2/{}", source_patch::GS_FRAME_HISTORY_HEADER),
            source_patch::gs_frame_history_header(source)?,
        ),
        (
            source_patch::GS_READBACK_PATH.into(),
            source_patch::gs_readback_source(source)?,
        ),
        (
            source_patch::GS_UPLOAD_HISTORY_PATH.into(),
            source_patch::gs_upload_history_source(source)?,
        ),
        (source_patch::GS_METAL_INIT_PATH.into(), metal_device),
        (
            source_patch::GS_VULKAN_FEEDBACK_PATH.into(),
            source_patch::gs_vulkan_feedback_source(source)?,
        ),
    ]);
    if let Some(header) = metal_header {
        changes.insert(source_patch::GS_METAL_PROFILE_HEADER.into(), header);
    }
    Ok(changes)
}

fn derived_tree(
    source: &Path,
    changes: &BTreeMap<String, String>,
    cancel: &AtomicBool,
) -> Result<Tree> {
    let recipe = recipe()?;
    let mut expected = fingerprint(source, recipe.files, recipe.bytes, cancel)?;
    ensure!(
        expected.sha256 == recipe.tree_sha256,
        "GS source changed while deriving the active tree"
    );
    for (name, text) in changes {
        ensure!(
            expected.rows.contains_key(name),
            "GS adaptation is outside its source inventory"
        );
        expected.bytes =
            expected.bytes - fs::metadata(source.join(name))?.len() + text.len() as u64;
        expected.rows.insert(name.clone(), digest(text));
    }
    expected.sha256 = tree_digest(&expected.rows);
    Ok(expected)
}

fn verify_frontend(source: &Path, cancel: &AtomicBool) -> Result<()> {
    let active = active_source_path(source)?;
    let expected = derived_tree(source, &derived_files(source)?, cancel)?;
    ensure!(
        fingerprint(&active, expected.files, expected.bytes, cancel)? == expected,
        "GS active tree differs from its exact audited inventory"
    );
    Ok(())
}

fn prepare_active(source: &Path, cancel: &AtomicBool) -> Result<(PathBuf, Tree, usize)> {
    let active = active_source_path(source)?;
    let changes = derived_files(source)?;
    let expected = derived_tree(source, &changes, cancel)?;
    let revision = active.parent().unwrap();
    private_directory(revision.parent().unwrap())?;
    private_directory(revision)?;
    match fs::symlink_metadata(&active) {
        Ok(meta) => ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "GS active source must be private"
        ),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => {
            let unique = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
            let stage = revision.join(format!("stage-{}-{unique}", std::process::id()));
            fs::create_dir(&stage)?;
            // A complete private tree also resolves quoted sibling includes and
            // PCH through the same headers. No links back into upstream.
            for name in expected.rows.keys() {
                ensure!(
                    !cancel.load(Ordering::Relaxed),
                    "GS active staging cancelled"
                );
                let target = stage.join(name);
                fs::create_dir_all(target.parent().unwrap())?;
                fs::copy(source.join(name), target)?;
            }
            for (name, text) in &changes {
                fsx::write_atomic(&stage.join(name), text)?;
            }
            ensure!(
                fingerprint(&stage, expected.files, expected.bytes, cancel)? == expected,
                "GS active staging differs from its audited inventory"
            );
            fs::rename(stage, &active)?;
        }
        Err(error) => return Err(error.into()),
    }
    ensure!(
        fingerprint(&active, expected.files, expected.bytes, cancel)? == expected,
        "GS active tree changed; inspect it before reuse"
    );
    Ok((active, expected, changes.len()))
}

fn digest(bytes: impl AsRef<[u8]>) -> String {
    identify::hex(&identify::sha256(bytes.as_ref()))
}

fn recipe() -> Result<Recipe> {
    let recipe: Recipe = serde_json::from_str(RECIPE)?;
    let pins: toml::Value = toml::from_str(PINS)?;
    let pin = pins["reference"]
        .as_array()
        .context("Missing GS source pin")?
        .iter()
        .find(|p| p["name"].as_str() == Some("pcsx2-gs-metal-proof"))
        .context("Missing GS source pin")?;
    ensure!(
        recipe.format == 1
            && pin["commit"].as_str() == Some(&recipe.pcsx2_commit)
            && pin["source_sha256"].as_str() == Some(&recipe.archive_sha256)
            && recipe.root == format!("pcsx2-{}", recipe.pcsx2_commit),
        "GS source recipe differs from its pin"
    );
    Ok(recipe)
}

pub(crate) fn private_directory(path: &Path) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(meta) => ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "GS cache must be a private directory: {}",
            path.display()
        ),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => fs::create_dir(path)?,
        Err(error) => return Err(error.into()),
    }
    Ok(())
}

pub(crate) fn regular_or_absent(path: &Path) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(meta) => ensure!(
            meta.is_file() && !meta.is_symlink(),
            "GS cache file must not be a link or directory: {}",
            path.display()
        ),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => {}
        Err(error) => return Err(error.into()),
    }
    Ok(())
}

pub(crate) fn cache_base(ctx: &ContextPaths) -> Result<PathBuf> {
    let mut path = ctx.project.clone();
    for part in [".work", "gs-wgpu"] {
        path.push(part);
        private_directory(&path)?;
    }
    Ok(path)
}

pub(crate) fn private_mutable_file(path: &Path) -> Result<()> {
    regular_or_absent(path)?;
    if let Ok(meta) = fs::symlink_metadata(path) {
        #[cfg(unix)]
        {
            use std::os::unix::fs::MetadataExt;
            ensure!(
                meta.nlink() == 1,
                "Mutable GS cache file must not be a hardlink: {}",
                path.display()
            );
        }
        #[cfg(windows)]
        {
            use std::{mem::MaybeUninit, os::windows::io::AsRawHandle};
            use windows_sys::Win32::Storage::FileSystem::{
                BY_HANDLE_FILE_INFORMATION, GetFileInformationByHandle,
            };
            let _ = meta;
            let file = fs::File::open(path)?;
            let mut info = MaybeUninit::<BY_HANDLE_FILE_INFORMATION>::uninit();
            // SAFETY: the live File owns this handle; the output points to a
            // correctly sized writable buffer, read only after API success.
            if unsafe { GetFileInformationByHandle(file.as_raw_handle(), info.as_mut_ptr()) } == 0 {
                return Err(std::io::Error::last_os_error().into());
            }
            // SAFETY: GetFileInformationByHandle initialized the output above.
            let links = unsafe { info.assume_init() }.nNumberOfLinks;
            ensure!(
                links == 1,
                "Mutable GS cache file must not be a hardlink: {}",
                path.display()
            );
        }
        #[cfg(not(any(unix, windows)))]
        {
            let _ = meta;
            anyhow::bail!("GS cache link verification is not implemented for this host");
        }
    }
    Ok(())
}

pub(crate) fn command(
    ctx: &ContextPaths,
    base: &Path,
    program: impl AsRef<OsStr>,
) -> Result<Command> {
    for part in ["home", "tmp", "cache"] {
        private_directory(&base.join(part))?;
    }
    let mut command = Command::new(program);
    command
        .env_clear()
        .env("PATH", tool_path(ctx)?)
        .env("HOME", base.join("home"))
        .env("TMPDIR", base.join("tmp"))
        .env("XDG_CACHE_HOME", base.join("cache"))
        .env("LANG", "en_US.UTF-8");
    #[cfg(windows)]
    {
        // Native Windows tools need OS discovery and, when configured, the
        // installed MSVC/SDK environment. Do not inherit unrelated credentials.
        for name in [
            "SystemRoot",
            "WINDIR",
            "COMSPEC",
            "PATHEXT",
            "ProgramFiles",
            "ProgramFiles(x86)",
            "ProgramW6432",
            "PROCESSOR_ARCHITECTURE",
            "PROCESSOR_ARCHITEW6432",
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
            if let Some(value) = std::env::var_os(name) {
                command.env(name, value);
            }
        }
        command
            .env("USERPROFILE", base.join("home"))
            .env("APPDATA", base.join("cache"))
            .env("LOCALAPPDATA", base.join("cache"))
            .env("TEMP", base.join("tmp"))
            .env("TMP", base.join("tmp"));
    }
    Ok(command)
}

#[cfg(windows)]
pub(crate) fn windows_tar_path() -> Result<PathBuf> {
    use std::{ffi::OsString, os::windows::ffi::OsStringExt};
    use windows_sys::Win32::{
        Foundation::MAX_PATH, System::SystemInformation::GetSystemDirectoryW,
    };

    let mut directory = [0u16; MAX_PATH as usize];
    // SAFETY: the API receives the capacity of the writable UTF-16 buffer.
    let length =
        unsafe { GetSystemDirectoryW(directory.as_mut_ptr(), directory.len() as u32) } as usize;
    ensure!(
        length > 0 && length < directory.len(),
        "Cannot locate the Windows system directory for archive extraction"
    );
    // The pinned dependencies include ZIPs. Use Windows' libarchive tar
    // even if Git Bash puts GNU tar ahead of it on PATH.
    let tar = PathBuf::from(OsString::from_wide(&directory[..length])).join("tar.exe");
    ensure!(
        tar.is_file(),
        "Windows system archive tool is missing: {}",
        tar.display()
    );
    Ok(tar)
}

pub(crate) fn tar_command(ctx: &ContextPaths, base: &Path) -> Result<Command> {
    #[cfg(windows)]
    let tar = windows_tar_path()?;
    #[cfg(not(windows))]
    let tar = Path::new("tar");
    command(ctx, base, tar)
}

pub(crate) fn private_tree(directory: &Path) -> Result<()> {
    for entry in fs::read_dir(directory)? {
        let path = entry?.path();
        let meta = fs::symlink_metadata(&path)?;
        ensure!(
            !meta.is_symlink(),
            "GS build cache contains a symlink: {}",
            path.display()
        );
        if meta.is_dir() {
            private_tree(&path)?;
        } else {
            ensure!(
                meta.is_file(),
                "GS build cache contains an unsupported file type"
            );
            private_mutable_file(&path)?;
        }
    }
    Ok(())
}

#[derive(Debug, PartialEq, Deserialize, Serialize)]
pub(crate) struct Tree {
    pub(crate) files: u64,
    pub(crate) bytes: u64,
    pub(crate) sha256: String,
    pub(crate) rows: BTreeMap<String, String>,
}

fn tree_digest(rows: &BTreeMap<String, String>) -> String {
    digest(
        rows.iter()
            .map(|(name, hash)| format!("{name}\0{hash}\n"))
            .collect::<String>(),
    )
}

pub(crate) fn fingerprint(
    root: &Path,
    max_files: u64,
    max_bytes: u64,
    cancel: &AtomicBool,
) -> Result<Tree> {
    fn walk(
        root: &Path,
        directory: &Path,
        rows: &mut BTreeMap<String, String>,
        bytes: &mut u64,
        max_files: u64,
        max_bytes: u64,
        cancel: &AtomicBool,
    ) -> Result<()> {
        ensure!(
            !cancel.load(Ordering::Relaxed),
            "GS source verification cancelled"
        );
        ensure!(
            fs::symlink_metadata(directory)?.is_dir(),
            "GS source root must be a directory"
        );
        for entry in fs::read_dir(directory)? {
            let path = entry?.path();
            let meta = fs::symlink_metadata(&path)?;
            ensure!(!meta.is_symlink(), "GS source contains a symlink");
            if meta.is_dir() {
                walk(root, &path, rows, bytes, max_files, max_bytes, cancel)?;
            } else {
                ensure!(
                    meta.is_file(),
                    "GS source contains an unsupported file type"
                );
                *bytes = bytes
                    .checked_add(meta.len())
                    .context("GS source size overflow")?;
                ensure!(
                    *bytes <= max_bytes && (rows.len() as u64) < max_files,
                    "GS source exceeds its pinned size/count"
                );
                let name = path
                    .strip_prefix(root)?
                    .components()
                    .map(|p| {
                        p.as_os_str()
                            .to_str()
                            .context("GS source path must be UTF-8")
                    })
                    .collect::<Result<Vec<_>>>()?
                    .join("/");
                rows.insert(name, sha256(&path)?);
            }
        }
        Ok(())
    }
    let mut rows = BTreeMap::new();
    let mut bytes = 0;
    walk(
        root, root, &mut rows, &mut bytes, max_files, max_bytes, cancel,
    )?;
    Ok(Tree {
        files: rows.len() as u64,
        bytes,
        sha256: tree_digest(&rows),
        rows,
    })
}

fn verify(source: &Path, recipe: &Recipe, cancel: &AtomicBool) -> Result<()> {
    let tree = fingerprint(source, recipe.files, recipe.bytes, cancel)?;
    ensure!(
        tree.files == recipe.files
            && tree.bytes == recipe.bytes
            && tree.sha256 == recipe.tree_sha256,
        "GS source cache differs from the pinned archive; inspect it before reuse"
    );
    Ok(())
}

fn extract_function(source: &str, helper: &Helper) -> Result<String> {
    ensure!(
        digest(source) == helper.source_sha256,
        "GS helper source differs from its pin"
    );
    let signature = format!("\n{}", helper.signature);
    ensure!(
        source.matches(&signature).count() == 1,
        "GS helper signature changed"
    );
    let first = source.find(&signature).context("Missing GS helper")? + 1;
    let last = source[first..]
        .find("\n}\n")
        .context("Missing GS helper end")?
        + first
        + 3;
    let function = &source[first..last];
    ensure!(
        digest(function) == helper.function_sha256,
        "GS helper body differs from its pin"
    );
    Ok(function.to_owned())
}

fn helpers(source: &Path, recipe: &Recipe) -> Result<String> {
    let mut output = String::from(
        "// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team\n// SPDX-License-Identifier: GPL-3.0-or-later\n// Extracted unchanged from the pinned source.\n#include \"GS/GSExtra.h\"\n#include \"common/StringUtil.h\"\n#include \"SIO/Pad/Pad.h\"\n#include \"SIO/Memcard/MemoryCardFile.h\"\n#include \"GS/Renderers/Common/GSRenderer.h\"\n\n",
    );
    for helper in &recipe.helpers {
        output.push_str(&extract_function(
            &fs::read_to_string(source.join(&helper.source))?,
            helper,
        )?);
        output.push('\n');
    }
    ensure!(
        digest(&output) == recipe.helpers_output_sha256,
        "GS helper output differs from its pin"
    );
    Ok(output)
}

/// Verify another pinned native source tree using the same bounded inventory.
pub(crate) fn verify_pinned_tree(
    root: &Path,
    files: u64,
    bytes: u64,
    expected: &str,
    cancel: &AtomicBool,
) -> Result<()> {
    let actual = fingerprint(root, files, bytes, cancel)?;
    ensure!(
        actual.files == files && actual.bytes == bytes && actual.sha256 == expected,
        "Native source tree differs from its exact pin: {} (expected {files} files/{bytes} bytes/{expected}; found {} files/{} bytes/{})",
        root.display(),
        actual.files,
        actual.bytes,
        actual.sha256
    );
    Ok(())
}

/// Stage the exact archive in a private cache and validate all source files.
/// A modified warm tree is refused rather than overwritten. No download occurs.
pub fn prepare(ctx: &ContextPaths, archive: &Path, cancel: &AtomicBool) -> Result<Prepared> {
    let recipe = recipe()?;
    let mut bytes = Vec::new();
    ensure!(
        fs::metadata(archive)?.is_file(),
        "GS source archive must be a regular file"
    );
    fs::File::open(archive)
        .context("Pinned PCSX2 source archive is missing")?
        .take(MAX_ARCHIVE_BYTES + 1)
        .read_to_end(&mut bytes)?;
    ensure!(
        bytes.len() as u64 <= MAX_ARCHIVE_BYTES && digest(&bytes) == recipe.archive_sha256,
        "PCSX2 source archive differs from its pin"
    );
    let mut base = cache_base(ctx)?;
    for part in ["source", &recipe.archive_sha256] {
        base.push(part);
        private_directory(&base)?;
    }
    let lock = base.join("prepare.lock");
    regular_or_absent(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Cannot lock the GS source cache");
    let source = base.join(&recipe.root);
    if fs::symlink_metadata(&source).is_err() {
        let unique = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let stage = base.join(format!("unpack-{}-{unique}", std::process::id()));
        fs::create_dir(&stage)?;
        let extraction = (|| -> Result<()> {
            let archive_copy = stage.join("source.tar.gz");
            fsx::write_atomic(&archive_copy, &bytes)?;
            let log = base.join("extract.log");
            private_mutable_file(&log)?;
            let mut tar = tar_command(ctx, &stage)?;
            tar.arg("-xf").arg(&archive_copy).arg("-C").arg(&stage);
            ensure!(
                run_logged(&mut tar, &log, Some(SOURCE_EXTRACT_TIMEOUT), cancel)?.success(),
                "Cannot extract pinned GS source; see {}",
                log.display()
            );
            let unpacked = stage.join(&recipe.root);
            verify(&unpacked, &recipe, cancel)?;
            fs::rename(unpacked, &source)?;
            Ok(())
        })();
        let cleanup = fs::remove_dir_all(&stage); // This invocation owns the unpacking directory.
        extraction?;
        cleanup.with_context(|| format!("Cannot remove GS source scratch: {}", stage.display()))?;
    }
    verify(&source, &recipe, cancel)?;
    let frontend = source_patch::gs_frontend(&source)?;
    let cache_header = source_patch::gs_cache_header(&source)?;
    let primitive_header = source_patch::gs_primitive_header(&source)?;
    let frame_history_header = source_patch::gs_frame_history_header(&source)?;
    let readback_source = source_patch::gs_readback_source(&source)?;
    let upload_history_source = source_patch::gs_upload_history_source(&source)?;
    let metal_init_source_sha256 = digest(source_patch::gs_metal_init_source(&source)?);
    let vulkan_feedback_source = source_patch::gs_vulkan_feedback_source(&source)?;
    let (active_source, active_tree, active_source_overrides) = prepare_active(&source, cancel)?;
    let metal_pipeline_profile = if cfg!(target_os = "macos") {
        Some(MetalPipelineHashes {
            patch_sha256: digest(source_patch::GS_METAL_PROFILE_PATCH),
            device_sha256: sha256(&active_source.join(source_patch::GS_METAL_INIT_PATH))?,
            header_sha256: sha256(&active_source.join(source_patch::GS_METAL_PROFILE_HEADER))?,
        })
    } else {
        None
    };
    let frontend_path = active_source.join(source_patch::GS_FRONTEND_PATH);
    let include_root = active_source.join("pcsx2");
    let helper_path = base.join("gs_helpers.cpp");
    regular_or_absent(&helper_path)?;
    fsx::write_atomic(&helper_path, helpers(&source, &recipe)?)?;
    let origin = base.join("origin.json");
    regular_or_absent(&origin)?;
    fsx::write_atomic(
        &origin,
        serde_json::to_vec_pretty(&serde_json::json!({
            "format":1,"pcsx2_commit":recipe.pcsx2_commit,"archive_sha256":recipe.archive_sha256,
            "files_verified":recipe.files,"bytes_verified":recipe.bytes,"tree_sha256":recipe.tree_sha256,
            "helpers_sha256":recipe.helpers_output_sha256,"recipe_sha256":digest(RECIPE),"source_files_changed":0,
            "active_source_overrides":active_source_overrides,"frontend_source":source_patch::GS_FRONTEND_PATH,
            "frontend_patch_sha256":digest(source_patch::GS_FRONTEND_PATCH),"frontend_sha256":digest(&frontend),
            "cache_header_patch_sha256":digest(source_patch::GS_CACHE_PATCH),"cache_header_sha256":digest(&cache_header),
            "primitive_header_patch_sha256":digest(source_patch::GS_PRIMITIVE_PATCH),"primitive_header_sha256":digest(&primitive_header),
            "frame_history_patch_sha256":digest(source_patch::GS_FRAME_HISTORY_PATCH),"frame_history_header_sha256":digest(&frame_history_header),
            "readback_patch_sha256":digest(source_patch::GS_READBACK_PATCH),"readback_source_sha256":digest(&readback_source),
            "upload_history_patch_sha256":digest(source_patch::GS_UPLOAD_HISTORY_PATCH),"upload_history_source_sha256":digest(&upload_history_source),
            "metal_init_patch_sha256":digest(source_patch::GS_METAL_INIT_PATCH),"metal_init_source_sha256":metal_init_source_sha256,
            "metal_pipeline_profile":metal_pipeline_profile,
            "metal_alpha_depth_patch_sha256":cfg!(target_os = "macos").then(|| digest(source_patch::GS_METAL_ALPHA_DEPTH_PATCH)),
            "vulkan_feedback_patch_sha256":digest(source_patch::GS_VULKAN_FEEDBACK_PATCH),"vulkan_feedback_source_sha256":digest(&vulkan_feedback_source),
            "active_tree_sha256":active_tree.sha256,"active_tree_files":active_tree.files,"active_tree_bytes":active_tree.bytes
        }))?,
    )?;
    Ok(Prepared {
        source,
        helpers: helper_path,
        frontend: frontend_path,
        include_root,
        active_source,
        active_tree_sha256: active_tree.sha256,
        active_source_overrides,
        metal_init_source_sha256,
        metal_pipeline_profile,
    })
}

/// Recheck source identity after external build tools have run.
pub fn verify_prepared(source: &Path, cancel: &AtomicBool) -> Result<()> {
    verify(source, &recipe()?, cancel)?;
    verify_frontend(source, cancel)
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn source_recipe_agrees_with_the_pinned_archive() -> Result<()> {
        recipe().map(|_| ())
    }

    #[test]
    fn windows_active_tree_paths_retain_full_identity_without_header_path_bloat() -> Result<()> {
        let base = Path::new("workspace/.work/gs-wgpu");
        let archive_a = "a".repeat(64);
        let archive_b = format!("{}b", "a".repeat(63));
        let source = |id: &str| {
            base.join("source")
                .join(id)
                .join("pcsx2-0123456789012345678901234567890123456789")
        };
        let a = source(&archive_a);
        let mac = active_source_path_for(&a, "macos")?;
        let linux = active_source_path_for(&a, "linux")?;
        // The Metal profile has its own source identity on macOS.
        assert_ne!(mac, linux);
        assert!(mac.starts_with(a.parent().unwrap().join("overrides")));
        assert_eq!(mac.file_name(), a.file_name());
        let win = active_source_path_for(&a, "windows")?;
        assert!(win.starts_with(base.join("active")));
        assert_eq!(win.file_name().unwrap().to_str().unwrap().len(), 64);
        let shared_revision = linux.parent().unwrap().file_name().unwrap();
        assert_eq!(
            win,
            base.join("active").join(digest(format!(
                "{archive_a}\n{}",
                shared_revision.to_string_lossy()
            )))
        );
        assert_ne!(win, active_source_path_for(&source(&archive_b), "windows")?);
        let header = "pcsx2/GS/Renderers/HW/GSTextureCache.h";
        assert!(win.join(header).as_os_str().len() + 100 < mac.join(header).as_os_str().len());
        assert!(active_source_path_for(&source("invalid"), "windows").is_err());
        Ok(())
    }

    #[test]
    fn helpers_require_the_exact_original_function() -> Result<()> {
        let source = "// Own fixture\nint sample()\n{\n\tif (true) { return 7; }\n}\n";
        let body = "int sample()\n{\n\tif (true) { return 7; }\n}\n";
        let helper = Helper {
            source: String::new(),
            signature: "int sample(".into(),
            source_sha256: digest(source),
            function_sha256: digest(body),
        };
        assert_eq!(extract_function(source, &helper)?, body);
        assert!(extract_function(&source.replace('7', "8"), &helper).is_err());
        let wrong = Helper {
            function_sha256: digest("wrong extraction"),
            ..helper
        };
        assert!(extract_function(source, &wrong).is_err());
        Ok(())
    }

    #[cfg(windows)]
    #[test]
    fn windows_cache_checks_actual_link_count_and_closes_its_handle() -> Result<()> {
        use std::os::windows::fs::OpenOptionsExt;
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/gs-source-tests")
            .join(format!(
                "windows-links-{}-{}",
                std::process::id(),
                SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
            ));
        fs::create_dir_all(&root)?;
        let original = root.join("original");
        let alias = root.join("alias");
        fs::write(&original, "owned source bytes")?;
        private_mutable_file(&original)?;
        fs::hard_link(&original, &alias)?;
        assert!(private_mutable_file(&alias).is_err());
        assert!(private_mutable_file(&original).is_err());
        assert_eq!(fs::read_to_string(&original)?, "owned source bytes");
        fs::remove_file(&alias)?;
        private_mutable_file(&original)?;
        // An exclusive open would fail if the diagnostic retained a handle.
        let exclusive = fs::OpenOptions::new()
            .read(true)
            .share_mode(0)
            .open(&original)?;
        drop(exclusive);
        private_mutable_file(&root.join("not-created"))?;
        fs::remove_dir_all(root)?;
        Ok(())
    }

    #[test]
    fn file_tree_detects_changes_missing_and_extra_files() -> Result<()> {
        let base = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../.work/gs-source-tests");
        fs::create_dir_all(&base)?;
        let unique = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let root = base.join(format!("{}-{unique} espaço d'água", std::process::id()));
        fs::create_dir(&root)?;
        let cancel = AtomicBool::new(false);
        fs::write(root.join("b"), "two")?;
        fs::write(root.join("a"), "one")?;
        let original = fingerprint(&root, 2, 6, &cancel)?;
        assert_eq!(original.files, 2);
        fs::write(root.join("a"), "six")?;
        assert_ne!(original, fingerprint(&root, 2, 6, &cancel)?);
        fs::remove_file(root.join("b"))?;
        assert_ne!(original, fingerprint(&root, 2, 6, &cancel)?);
        fs::write(root.join("b"), "two")?;
        fs::write(root.join("extra"), "")?;
        assert!(fingerprint(&root, 2, 6, &cancel).is_err());
        fs::remove_file(root.join("extra"))?;
        #[cfg(unix)]
        {
            std::os::unix::fs::symlink(root.join("a"), root.join("link"))?;
            assert!(fingerprint(&root, 4, 12, &cancel).is_err());
        }
        cancel.store(true, Ordering::Relaxed);
        assert!(fingerprint(&root, 4, 12, &cancel).is_err());
        fs::remove_dir_all(root)?;
        Ok(())
    }
}
