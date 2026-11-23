//! Use pinned installed or packaged GS inputs and produce a signed runtime closure.
//! Only private build/launch copies are edited; installed libraries stay read-only.
use crate::{ContextPaths, gs_source, native_arch, run_logged, sha256};
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{
    collections::{BTreeMap, BTreeSet},
    ffi::OsString,
    fs::{self, File},
    io::{Read, Seek, SeekFrom},
    path::{Component, Path, PathBuf},
    sync::atomic::AtomicBool,
    time::{Duration, SystemTime, UNIX_EPOCH},
};

#[derive(Deserialize, Serialize)]
struct Pins {
    format: u32,
    packages: BTreeMap<String, Package>,
    extra_notices: BTreeMap<String, String>,
}
#[derive(Deserialize, Serialize)]
struct Package {
    version: String,
    license: String,
    url: String,
    prefix: PathBuf,
    libraries: BTreeMap<String, String>,
    notices: BTreeMap<String, String>,
}
#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub(crate) struct Bundle {
    pub format: u32,
    pub identity: String,
    pub files: BTreeMap<String, String>,
    input_files: BTreeMap<String, String>,
    pins_sha256: String,
}

/// Private, relocated libraries shared by component checks and discovery.
/// The Bundle retains the original pins separately from the relocated hashes.
#[derive(Debug, Clone, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub(crate) struct LinkLibraries {
    pub bundle: Bundle,
    pub directory: PathBuf,
}
impl LinkLibraries {
    pub(crate) fn verify(&self) -> Result<()> {
        ensure!(
            self.directory.file_name().and_then(|n| n.to_str()) == Some(&self.bundle.identity),
            "macOS link library directory differs from its identity"
        );
        self.bundle.verify(&self.directory)
    }
    fn inputs(&self) -> BTreeMap<String, Input> {
        self.bundle
            .files
            .iter()
            .filter(|(name, _)| name.ends_with(".dylib"))
            .map(|(name, hash)| {
                (
                    name.clone(),
                    Input {
                        source: self.directory.join(name),
                        hash: hash.clone(),
                        target: name.clone(),
                        library: true,
                    },
                )
            })
            .collect()
    }
}

fn digest(value: &impl Serialize) -> Result<String> {
    Ok(identify::hex(&identify::sha256(&serde_json::to_vec(
        value,
    )?)))
}
fn pins() -> Result<Pins> {
    #[derive(Deserialize)]
    struct Document {
        gs_macos_runtime: Pins,
    }
    let doc: Document = toml::from_str(include_str!("../../../third_party/pins.toml"))?;
    ensure!(
        doc.gs_macos_runtime.format == 1,
        "Unknown macOS library pins"
    );
    Ok(doc.gs_macos_runtime)
}
fn relative(name: &str) -> Result<()> {
    ensure!(
        !name.is_empty()
            && Path::new(name)
                .components()
                .all(|c| matches!(c, Component::Normal(_))),
        "Invalid macOS bundle member: {name}"
    );
    Ok(())
}
fn system(name: &str) -> bool {
    (name.starts_with("/usr/lib/") || name.starts_with("/System/Library/"))
        && Path::new(name)
            .components()
            .all(|c| !matches!(c, Component::ParentDir | Component::CurDir))
}

#[derive(Deserialize)]
struct HeaderIndex {
    format: u32,
    prefix: String,
    packages: BTreeMap<String, HeaderPackage>,
}
#[derive(Deserialize)]
struct HeaderPackage {
    version: String,
    headers: BTreeMap<String, String>,
}
fn header_index() -> Result<HeaderIndex> {
    Ok(serde_json::from_str(include_str!(
        "../../../native/gs_wgpu/dependencies/macos/headers.json"
    ))?)
}
fn inventory(
    directory: &Path,
    root: &Path,
    names: &mut BTreeSet<String>,
    limit: usize,
) -> Result<()> {
    let meta = fs::symlink_metadata(directory)?;
    ensure!(
        meta.is_dir() && !meta.is_symlink(),
        "macOS library directory is not private"
    );
    for entry in fs::read_dir(directory)? {
        let path = entry?.path();
        let meta = fs::symlink_metadata(&path)?;
        ensure!(
            !meta.is_symlink(),
            "macOS library inventory contains a link"
        );
        if meta.is_dir() {
            inventory(&path, root, names, limit)?;
        } else {
            gs_source::private_mutable_file(&path)?;
            ensure!(
                meta.is_file() && names.len() < limit,
                "Unexpected macOS library member"
            );
            names.insert(
                path.strip_prefix(root)?
                    .to_str()
                    .context("Non-UTF8 library member")?
                    .into(),
            );
        }
    }
    Ok(())
}
fn build_prefix_with(project: &Path, pins: &Pins, spec: &HeaderIndex) -> Result<Option<PathBuf>> {
    relative(&spec.prefix)?;
    // Manifest-only checks must not inspect the current working directory.
    if project.as_os_str().is_empty() {
        return Ok(None);
    }
    let mut prefix = project.to_path_buf();
    for component in Path::new(&spec.prefix).components() {
        prefix.push(component);
        match fs::symlink_metadata(&prefix) {
            Ok(meta) => ensure!(
                meta.is_dir() && !meta.is_symlink(),
                "Packaged macOS GS prefix is not a private directory"
            ),
            Err(e) if e.kind() == std::io::ErrorKind::NotFound => {
                let metadata = project.join("package.json");
                match fs::symlink_metadata(&metadata) {
                    Ok(meta) => {
                        ensure!(
                            meta.is_file() && !meta.is_symlink() && meta.len() <= 8 * 1024 * 1024,
                            "Invalid macOS package metadata"
                        );
                        let value: serde_json::Value =
                            serde_json::from_slice(&fs::read(metadata)?)?;
                        ensure!(
                            value
                                .pointer("/native_gs/build_headers_libraries_bundled")
                                .and_then(serde_json::Value::as_bool)
                                != Some(true),
                            "Required packaged macOS GS dependency prefix is missing"
                        );
                    }
                    Err(e) if e.kind() == std::io::ErrorKind::NotFound => {}
                    Err(e) => return Err(e.into()),
                }
                return Ok(None);
            }
            Err(e) => return Err(e.into()),
        }
    }
    ensure!(
        spec.format == 1 && spec.packages.keys().eq(pins.packages.keys()),
        "Invalid macOS GS header inventory"
    );
    let mut expected = BTreeMap::new();
    for (name, pin) in &pins.packages {
        let package = &spec.packages[name];
        relative(name)?;
        ensure!(
            package.version == pin.version && !package.headers.is_empty(),
            "macOS GS headers and library versions differ"
        );
        for (base, files) in [
            ("include".to_owned(), &package.headers),
            ("lib".to_owned(), &pin.libraries),
            (format!("notices/{name}"), &pin.notices),
        ] {
            for (name, hash) in files {
                relative(name)?;
                identify::parse_hex32(hash).context("Invalid macOS GS dependency digest")?;
                ensure!(
                    expected.insert(format!("{base}/{name}"), hash).is_none(),
                    "Duplicate macOS GS development input"
                );
            }
        }
    }
    ensure!(
        !expected.is_empty() && expected.len() <= 256,
        "Excessive macOS GS development inventory"
    );
    let mut actual = BTreeSet::new();
    inventory(&prefix, &prefix, &mut actual, 256)?;
    ensure!(
        actual == expected.keys().cloned().collect(),
        "Packaged macOS GS dependency inventory differs"
    );
    for (name, hash) in expected {
        let file = prefix.join(&name);
        ensure!(
            fs::metadata(&file)?.len() <= 64 * 1024 * 1024 && sha256(&file)? == *hash,
            "Packaged macOS GS dependency differs from its pin: {name}"
        );
    }
    Ok(Some(prefix))
}
pub(crate) fn build_prefix(project: &Path) -> Result<Option<PathBuf>> {
    build_prefix_with(project, &pins()?, &header_index()?)
}

struct Input {
    source: PathBuf,
    hash: String,
    target: String,
    library: bool,
}
fn inputs(project: &Path, pins: &Pins) -> Result<BTreeMap<String, Input>> {
    let packaged = build_prefix_with(project, pins, &header_index()?)?;
    let mut rows = BTreeMap::new();
    for (package, pin) in &pins.packages {
        relative(package)?;
        ensure!(
            !pin.libraries.is_empty()
                && !pin.notices.is_empty()
                && !pin.version.is_empty()
                && !pin.license.is_empty()
                && (pin.url.starts_with("https://") || pin.url.starts_with("http://")),
            "Incomplete macOS library provenance: {package}"
        );
        for (name, hash) in &pin.libraries {
            relative(name)?;
            ensure!(
                Path::new(name).components().count() == 1 && name.ends_with(".dylib"),
                "Invalid dylib filename"
            );
            rows.insert(
                format!("{package}/lib/{name}"),
                Input {
                    source: packaged
                        .as_ref()
                        .unwrap_or(&pin.prefix)
                        .join("lib")
                        .join(name),
                    hash: hash.clone(),
                    target: name.clone(),
                    library: true,
                },
            );
        }
        for (name, hash) in &pin.notices {
            relative(name)?;
            rows.insert(
                format!("{package}/{name}"),
                Input {
                    source: match &packaged {
                        Some(prefix) => prefix.join("notices").join(package).join(name),
                        None => pin.prefix.join(name),
                    },
                    hash: hash.clone(),
                    target: format!("notices/{package}/{name}"),
                    library: false,
                },
            );
        }
    }
    for (name, hash) in &pins.extra_notices {
        relative(name)?;
        rows.insert(
            format!("project/{name}"),
            Input {
                source: project.join(name),
                hash: hash.clone(),
                target: format!("notices/project/{name}"),
                library: false,
            },
        );
    }
    let targets: BTreeSet<_> = rows.values().map(|i| &i.target).collect();
    ensure!(
        targets.len() == rows.len() && rows.len() <= 64,
        "Duplicate or excessive macOS bundle inputs"
    );
    Ok(rows)
}
fn verify_sources(rows: &BTreeMap<String, Input>) -> Result<()> {
    for (key, input) in rows {
        ensure!(
            fs::metadata(&input.source)?.len() <= 64 * 1024 * 1024
                && sha256(&input.source)? == input.hash,
            "Pinned macOS runtime input changed: {key}"
        );
        if input.library {
            ensure!(
                native_arch(&input.source)? == "aarch64",
                "macOS runtime dylib is not ARM64: {key}"
            );
        }
    }
    Ok(())
}

#[derive(Debug, Default, Clone, PartialEq)]
struct MachO {
    id: Option<String>,
    loads: Vec<String>,
    rpaths: Vec<String>,
}
fn parse_macho(text: &str) -> Result<MachO> {
    let mut result = MachO::default();
    let mut command = "";
    ensure!(
        text.contains("Load command ") && text.len() <= 2 * 1024 * 1024,
        "Invalid otool load-command output"
    );
    for line in text.lines().map(str::trim) {
        if let Some(value) = line.strip_prefix("cmd ") {
            command = value;
        }
        let value = match command {
            "LC_RPATH" => line.strip_prefix("path "),
            "LC_ID_DYLIB"
            | "LC_LOAD_DYLIB"
            | "LC_LOAD_WEAK_DYLIB"
            | "LC_REEXPORT_DYLIB"
            | "LC_LAZY_LOAD_DYLIB"
            | "LC_LOAD_UPWARD_DYLIB" => line.strip_prefix("name "),
            _ => None,
        };
        if let Some(value) = value {
            let (name, _) = value
                .rsplit_once(" (offset ")
                .context("Malformed Mach-O dependency name")?;
            ensure!(!name.is_empty(), "Empty Mach-O dependency name");
            match command {
                "LC_RPATH" => result.rpaths.push(name.into()),
                "LC_ID_DYLIB" => ensure!(
                    result.id.replace(name.into()).is_none(),
                    "Multiple Mach-O library identities"
                ),
                _ => result.loads.push(name.into()),
            }
        }
    }
    Ok(result)
}

struct Tools<'a> {
    ctx: &'a ContextPaths,
    directory: &'a Path,
    log: &'a Path,
    cancel: &'a AtomicBool,
}
impl Tools<'_> {
    fn run(&self, tool: &str, args: &[OsString]) -> Result<String> {
        let offset = match fs::metadata(self.log) {
            Ok(meta) => meta.len(),
            Err(e) if e.kind() == std::io::ErrorKind::NotFound => 0,
            Err(e) => return Err(e.into()),
        };
        let mut command = gs_source::command(self.ctx, self.directory, tool)?;
        command.args(args);
        ensure!(
            run_logged(
                &mut command,
                self.log,
                Some(Duration::from_secs(30)),
                self.cancel
            )?
            .success(),
            "macOS library tool failed: {tool}; see {}",
            self.log.display()
        );
        let mut file = File::open(self.log)?;
        file.seek(SeekFrom::Start(offset))?;
        let mut output = String::new();
        file.take(2 * 1024 * 1024 + 1).read_to_string(&mut output)?;
        ensure!(
            output.len() <= 2 * 1024 * 1024,
            "macOS tool output exceeds its bound"
        );
        Ok(output)
    }
    fn inspect(&self, path: &Path) -> Result<MachO> {
        parse_macho(&self.run("/usr/bin/otool", &["-l".into(), path.as_os_str().into()])?)
    }
    fn sign(&self, path: &Path) -> Result<()> {
        self.run(
            "/usr/bin/codesign",
            &[
                "--force".into(),
                "--sign".into(),
                "-".into(),
                "--timestamp=none".into(),
                path.as_os_str().into(),
            ],
        )?;
        self.run(
            "/usr/bin/codesign",
            &[
                "--verify".into(),
                "--strict".into(),
                path.as_os_str().into(),
            ],
        )?;
        Ok(())
    }
}
fn expand(name: &str, loader: &Path, executable: Option<&Path>) -> Result<PathBuf> {
    if let Some(tail) = name.strip_prefix("@loader_path/") {
        return Ok(loader.parent().context("No loader parent")?.join(tail));
    }
    if let Some(tail) = name.strip_prefix("@executable_path/") {
        return Ok(executable
            .context("Executable-relative load without an executable")?
            .parent()
            .context("No executable parent")?
            .join(tail));
    }
    ensure!(
        Path::new(name).is_absolute(),
        "Unresolved dynamic library path: {name}"
    );
    Ok(name.into())
}
fn resolve(
    name: &str,
    loader: &Path,
    executable: Option<&Path>,
    rpaths: &[String],
) -> Result<PathBuf> {
    let paths = if let Some(tail) = name.strip_prefix("@rpath/") {
        rpaths
            .iter()
            .map(|r| Ok(expand(r, loader, executable)?.join(tail)))
            .collect::<Result<Vec<_>>>()?
    } else {
        vec![expand(name, loader, executable)?]
    };
    let mut found = BTreeSet::new();
    for path in paths {
        match path.canonicalize() {
            Ok(path) => {
                found.insert(path);
            }
            Err(e) if e.kind() == std::io::ErrorKind::NotFound => {}
            Err(e) => return Err(e.into()),
        }
    }
    ensure!(
        found.len() == 1,
        "Unresolved or ambiguous macOS dependency: {name}"
    );
    Ok(found.pop_first().unwrap())
}
struct Image {
    name: Option<String>,
    metadata: MachO,
    rewrites: BTreeMap<String, String>,
}
fn closure(
    tools: &Tools<'_>,
    runner: Option<&Path>,
    rows: &BTreeMap<String, Input>,
) -> Result<Vec<Image>> {
    let libraries: BTreeMap<_, _> = rows
        .values()
        .filter(|i| i.library)
        .map(|i| Ok((i.source.canonicalize()?, i.target.clone())))
        .collect::<Result<_>>()?;
    let mut aliases = BTreeMap::new();
    for source in libraries.keys() {
        let id = tools
            .inspect(source)?
            .id
            .context("Pinned dylib has no install name")?;
        ensure!(
            aliases.insert(id, source.clone()).is_none(),
            "Ambiguous pinned macOS install name"
        );
    }
    let executable = runner.map(Path::canonicalize).transpose()?;
    let mut pending = match &executable {
        Some(path) => vec![path.clone()],
        None => libraries.keys().cloned().collect(),
    };
    let mut images = BTreeMap::new();
    while let Some(source) = pending.pop() {
        if images.contains_key(&source) {
            continue;
        }
        ensure!(
            images.len() <= 32,
            "macOS dependency closure exceeds its bound"
        );
        let metadata = tools.inspect(&source)?;
        let name = libraries.get(&source).cloned();
        ensure!(
            (Some(&source) == executable.as_ref() && metadata.id.is_none())
                || (name.is_some() && metadata.id.is_some()),
            "Unsupported Mach-O dependency type"
        );
        let mut rewrites = BTreeMap::new();
        for load in &metadata.loads {
            if system(load) {
                continue;
            }
            let path = match aliases.get(load) {
                Some(path) => path.clone(),
                None => resolve(load, &source, executable.as_deref(), &metadata.rpaths)?,
            };
            let target = libraries
                .get(&path)
                .with_context(|| format!("Unpinned macOS library: {load}"))?;
            rewrites.insert(load.clone(), target.clone());
            pending.push(path);
        }
        images.insert(
            source.clone(),
            Image {
                name,
                metadata,
                rewrites,
            },
        );
    }
    ensure!(
        images.len() == libraries.len() + usize::from(runner.is_some()),
        "Pinned GS runtime libraries differ from the linked closure"
    );
    Ok(images.into_values().collect())
}
fn edit(tools: &Tools<'_>, path: &Path, image: &Image, bundle_id: Option<&str>) -> Result<()> {
    tools.run(
        "/usr/bin/codesign",
        &["--remove-signature".into(), path.as_os_str().into()],
    )?;
    let mut args: Vec<OsString> = Vec::new();
    if let Some(name) = &image.name {
        args.extend(["-id".into(), format!("@rpath/{name}").into()]);
    }
    for (from, to) in &image.rewrites {
        let to = if image.name.is_some() {
            format!("@loader_path/{to}")
        } else {
            format!("@rpath/{to}")
        };
        args.extend(["-change".into(), from.into(), to.into()]);
    }
    for rpath in image.metadata.rpaths.iter().collect::<BTreeSet<_>>() {
        args.extend(["-delete_rpath".into(), rpath.into()]);
    }
    if let Some(id) = bundle_id {
        args.extend([
            "-add_rpath".into(),
            format!("@loader_path/libraries/{id}").into(),
        ]);
    }
    args.push(path.as_os_str().into());
    tools.run("/usr/bin/install_name_tool", &args)?;
    let after = tools.inspect(path)?;
    let expected_loads: Vec<_> = image
        .metadata
        .loads
        .iter()
        .map(|from| {
            image
                .rewrites
                .get(from)
                .map(|to| {
                    if image.name.is_some() {
                        format!("@loader_path/{to}")
                    } else {
                        format!("@rpath/{to}")
                    }
                })
                .unwrap_or_else(|| from.clone())
        })
        .collect();
    ensure!(
        after.loads == expected_loads
            && after.id == image.name.as_ref().map(|name| format!("@rpath/{name}"))
            && after.rpaths
                == bundle_id
                    .map(|id| vec![format!("@loader_path/libraries/{id}")])
                    .unwrap_or_default(),
        "macOS library relocation did not match the verified plan"
    );
    Ok(())
}

impl Bundle {
    fn calculated_identity(&self) -> Result<String> {
        digest(&(
            self.format,
            &self.pins_sha256,
            &self.input_files,
            &self.files,
        ))
    }
    pub(crate) fn validate(&self) -> Result<()> {
        let pins = pins()?;
        // No file reads here: these are the build-time pins compiled into the CLI.
        let rows = inputs(Path::new(""), &pins)?;
        let expected: BTreeMap<_, _> = rows
            .iter()
            .map(|(key, i)| (key.clone(), i.hash.clone()))
            .collect();
        let mut names: BTreeSet<_> = rows.values().map(|i| i.target.as_str()).collect();
        names.insert("notices/README.txt");
        ensure!(
            self.format == 1
                && self.pins_sha256 == digest(&pins)?
                && self.input_files == expected
                && self
                    .files
                    .keys()
                    .map(String::as_str)
                    .collect::<BTreeSet<_>>()
                    == names
                && self.identity == self.calculated_identity()?,
            "Native macOS library manifest changed"
        );
        for input in rows.values().filter(|i| !i.library) {
            ensure!(
                self.files.get(&input.target) == Some(&input.hash),
                "Bundled macOS notice differs from its pin"
            );
        }
        for hash in self.files.values() {
            identify::parse_hex32(hash).context("Invalid macOS bundle digest")?;
        }
        Ok(())
    }
    pub(crate) fn verify(&self, directory: &Path) -> Result<()> {
        self.validate()?;
        let mut names = BTreeSet::new();
        inventory(directory, directory, &mut names, 64)?;
        ensure!(
            names == self.files.keys().cloned().collect(),
            "macOS library bundle has missing/extra files"
        );
        for (name, hash) in &self.files {
            ensure!(
                sha256(&directory.join(name))? == *hash,
                "macOS library bundle changed: {name}"
            );
        }
        Ok(())
    }
    /// Install a new immutable directory; existing files are only verified.
    pub(crate) fn copy_to(&self, source: &Path, parent: &Path) -> Result<PathBuf> {
        self.verify(source)?;
        gs_source::private_directory(parent)?;
        let target = parent.join(&self.identity);
        if target.try_exists()? {
            self.verify(&target)?;
            return Ok(target);
        }
        let pending = unique(parent)?;
        let result = (|| -> Result<()> {
            for name in self.files.keys() {
                let destination = pending.join(name);
                fs::create_dir_all(destination.parent().unwrap())?;
                fs::copy(source.join(name), destination)?;
            }
            self.verify(&pending)?;
            fs::rename(&pending, &target)?;
            Ok(())
        })();
        if let Err(error) = result {
            if pending.try_exists()? {
                fs::remove_dir_all(&pending)?;
            }
            return Err(error);
        }
        self.verify(&target)?;
        Ok(target)
    }
}
fn unique(parent: &Path) -> Result<PathBuf> {
    let path = parent.join(format!(
        "pending-{}-{}",
        std::process::id(),
        SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
    ));
    fs::create_dir(&path)?;
    Ok(path)
}

fn prepare_bundle(
    tools: &Tools<'_>,
    packaging: &Path,
    pins: &Pins,
    rows: &BTreeMap<String, Input>,
    images: &[Image],
) -> Result<(Bundle, PathBuf)> {
    gs_source::private_directory(packaging)?;
    let pending = unique(packaging)?;
    let built = (|| -> Result<Bundle> {
        for input in rows.values() {
            let path = pending.join(&input.target);
            fs::create_dir_all(path.parent().unwrap())?;
            fs::copy(&input.source, &path)?;
        }
        let mut credits = String::from(
            "Native GS runtime libraries\n\nExisting installed versions, copied after SHA-256 verification. Dylib load paths and signatures are adapted for relocation. Library implementation code is unchanged.\n\nThis software uses FreeType (https://freetype.org/), by David Turner, Robert Wilhelm, Werner Lemberg and contributors.\nBased in part on the work of the Independent JPEG Group.\n\n",
        );
        for (name, pin) in &pins.packages {
            credits.push_str(&format!(
                "{name} {} — {}\n{}\n\n",
                pin.version, pin.license, pin.url
            ));
        }
        fs::write(pending.join("notices/README.txt"), credits)?;
        for image in images.iter().filter(|i| i.name.is_some()) {
            let path = pending.join(image.name.as_ref().unwrap());
            edit(tools, &path, image, None)?;
            tools.sign(&path)?;
        }
        verify_sources(rows)?;
        let mut files = BTreeMap::new();
        for name in rows
            .values()
            .map(|i| i.target.as_str())
            .chain(["notices/README.txt"])
        {
            files.insert(name.into(), sha256(&pending.join(name))?);
        }
        let mut bundle = Bundle {
            format: 1,
            identity: String::new(),
            files,
            input_files: rows
                .iter()
                .map(|(key, i)| (key.clone(), i.hash.clone()))
                .collect(),
            pins_sha256: digest(pins)?,
        };
        bundle.identity = bundle.calculated_identity()?;
        bundle.verify(&pending)?;
        Ok(bundle)
    })();
    let bundle = match built {
        Ok(b) => b,
        Err(e) => {
            fs::remove_dir_all(&pending)?;
            return Err(e);
        }
    };
    let directory = packaging.join(&bundle.identity);
    if directory.try_exists()? {
        bundle.verify(&directory)?;
        fs::remove_dir_all(&pending)?;
    } else {
        fs::rename(&pending, &directory)?;
    }
    Ok((bundle, directory))
}

/// Prepare once before any component or host link. The raw package prefix is
/// immutable; only these private copies receive relative IDs and signatures.
pub(crate) fn prepare_for_link(ctx: &ContextPaths, cancel: &AtomicBool) -> Result<LinkLibraries> {
    ensure!(
        cfg!(all(target_os = "macos", target_arch = "aarch64")),
        "macOS link library preparation requires ARM64 macOS"
    );
    let pins = pins()?;
    let rows = inputs(&ctx.project, &pins)?;
    verify_sources(&rows)?;
    let base = gs_source::cache_base(ctx)?.join("macos-libraries");
    gs_source::private_directory(&base)?;
    // Bump the recipe revision if the preparation algorithm changes.
    let recipe = digest(&(1_u32, digest(&pins)?))?;
    let parent = base.join(recipe);
    gs_source::private_directory(&parent)?;
    let lock = parent.join("prepare.lock");
    gs_source::private_mutable_file(&lock)?;
    let guard = instance::single_at(&lock)?;
    ensure!(
        guard.is_held(),
        "Another macOS library preparation is active"
    );
    let manifest = parent.join("link.json");
    gs_source::private_mutable_file(&manifest)?;
    let packaging = parent.join("runtime-packaging");
    if manifest.try_exists()? {
        ensure!(
            fs::metadata(&manifest)?.len() <= 1024 * 1024,
            "Excessive macOS link manifest"
        );
        let prepared: LinkLibraries = serde_json::from_slice(&fs::read(&manifest)?)?;
        ensure!(
            prepared.directory == packaging.join(&prepared.bundle.identity),
            "macOS link manifest points outside its build cache"
        );
        prepared.verify()?;
        verify_sources(&rows)?;
        return Ok(prepared);
    }
    let log = parent.join("prepare.log");
    gs_source::private_mutable_file(&log)?;
    let tools = Tools {
        ctx,
        directory: &parent,
        log: &log,
        cancel,
    };
    let images = closure(&tools, None, &rows)?;
    let (bundle, directory) = prepare_bundle(&tools, &packaging, &pins, &rows, &images)?;
    let prepared = LinkLibraries { bundle, directory };
    prepared.verify()?;
    fsx::write_atomic(&manifest, serde_json::to_vec_pretty(&prepared)?)?;
    Ok(prepared)
}

pub(crate) fn prepare(
    ctx: &ContextPaths,
    runner: &Path,
    log: &Path,
    cancel: &AtomicBool,
    linked: Option<&LinkLibraries>,
) -> Result<(Bundle, PathBuf)> {
    ensure!(
        std::env::consts::OS == "macos" && std::env::consts::ARCH == "aarch64",
        "macOS runtime packaging requires ARM64 macOS"
    );
    let pins = pins()?;
    let rows = inputs(&ctx.project, &pins)?;
    verify_sources(&rows)?;
    let parent = runner.parent().context("GS runner has no directory")?;
    let tools = Tools {
        ctx,
        directory: parent,
        log,
        cancel,
    };
    let (images, bundle, directory) = if let Some(linked) = linked {
        linked.verify()?;
        let images = closure(&tools, Some(runner), &linked.inputs())?;
        (images, linked.bundle.clone(), linked.directory.clone())
    } else {
        // Existing developer builds and legacy receipts retain their path.
        let images = closure(&tools, Some(runner), &rows)?;
        let (bundle, directory) = prepare_bundle(
            &tools,
            &parent.join("runtime-packaging"),
            &pins,
            &rows,
            &images,
        )?;
        (images, bundle, directory)
    };
    let executable = images
        .iter()
        .find(|i| i.name.is_none())
        .context("No executable in library closure")?;
    edit(&tools, runner, executable, Some(&bundle.identity))?;
    bundle.copy_to(&directory, &parent.join("libraries"))?;
    verify_sources(&rows)?;
    if let Some(linked) = linked {
        linked.verify()?;
    }
    Ok((bundle, directory))
}

#[cfg(test)]
mod tests {
    use super::*;
    #[cfg(unix)]
    #[test]
    fn packaged_build_prefix_is_authoritative_and_never_falls_back() -> Result<()> {
        struct Temporary(PathBuf);
        impl Drop for Temporary {
            fn drop(&mut self) {
                let _ = fs::remove_dir_all(&self.0);
            }
        }
        let root = Temporary(std::env::temp_dir().join(format!(
            "ps2-gs-prefix-{}-{}",
            std::process::id(),
            SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
        )));
        fs::create_dir(&root.0)?;
        let installed = root.0.join("installed");
        let package = Package {
            version: "own-1".into(),
            license: "MIT".into(),
            url: "https://example.invalid/own".into(),
            prefix: installed.clone(),
            libraries: BTreeMap::from([("libown.1.dylib".into(), digest(&"own library")?)]),
            notices: BTreeMap::from([("LICENSE".into(), digest(&"own notice")?)]),
        };
        let pins = Pins {
            format: 1,
            packages: BTreeMap::from([("own".into(), package)]),
            extra_notices: BTreeMap::new(),
        };
        let spec = HeaderIndex {
            format: 1,
            prefix: "share/gs-macos".into(),
            packages: BTreeMap::from([(
                "own".into(),
                HeaderPackage {
                    version: "own-1".into(),
                    headers: BTreeMap::from([("own.h".into(), digest(&"own header")?)]),
                },
            )]),
        };
        assert!(build_prefix_with(&root.0, &pins, &spec)?.is_none());
        let prefix = root.0.join(&spec.prefix);
        for (name, text) in [
            ("include/own.h", "own header"),
            ("lib/libown.1.dylib", "own library"),
            ("notices/own/LICENSE", "own notice"),
        ] {
            let target = prefix.join(name);
            fs::create_dir_all(target.parent().unwrap())?;
            fs::write(target, serde_json::to_vec(&text)?)?;
        }
        assert_eq!(
            build_prefix_with(&root.0, &pins, &spec)?,
            Some(prefix.clone())
        );
        fs::write(
            root.0.join("package.json"),
            br#"{"native_gs":{"build_headers_libraries_bundled":true}}"#,
        )?;
        let parked = root.0.join("parked-prefix");
        fs::rename(&prefix, &parked)?;
        assert!(build_prefix_with(&root.0, &pins, &spec).is_err());
        fs::rename(&parked, &prefix)?;

        // A valid developer header must never conceal damaged packaged bytes.
        fs::create_dir_all(installed.join("include"))?;
        fs::write(
            installed.join("include/own.h"),
            serde_json::to_vec("own header")?,
        )?;
        let header = prefix.join("include/own.h");
        fs::write(&header, "corrupt")?;
        assert!(build_prefix_with(&root.0, &pins, &spec).is_err());
        fs::remove_file(&header)?;
        assert!(build_prefix_with(&root.0, &pins, &spec).is_err());
        fs::write(&header, serde_json::to_vec("own header")?)?;
        let extra = prefix.join("extra.h");
        fs::write(&extra, "owned extra")?;
        assert!(build_prefix_with(&root.0, &pins, &spec).is_err());
        fs::remove_file(extra)?;
        #[cfg(unix)]
        {
            fs::remove_file(&header)?;
            std::os::unix::fs::symlink(installed.join("include/own.h"), &header)?;
            assert!(build_prefix_with(&root.0, &pins, &spec).is_err());
        }
        Ok(())
    }

    #[cfg(all(target_os = "macos", target_arch = "aarch64"))]
    #[test]
    fn private_libraries_can_link_and_execute_without_the_original_prefix() -> Result<()> {
        struct Temporary(PathBuf);
        impl Drop for Temporary {
            fn drop(&mut self) {
                let _ = fs::remove_dir_all(&self.0);
            }
        }
        let root = Temporary(
            Path::new(env!("CARGO_MANIFEST_DIR"))
                .join("../../.work/macos-library-tests")
                .join(format!(
                    "link-{}-{} d'Ação",
                    std::process::id(),
                    SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
                )),
        );
        fs::create_dir_all(&root.0)?;
        let original = root.0.join("original");
        let relocated = root.0.join("relocated");
        fs::create_dir(&original)?;
        fs::create_dir(&relocated)?;
        let ctx = ContextPaths {
            project: root.0.clone(),
            state: root.0.join("state"),
        };
        let cancel = AtomicBool::new(false);
        let log = root.0.join("tools.log");
        let tools = Tools {
            ctx: &ctx,
            directory: &root.0,
            log: &log,
            cancel: &cancel,
        };
        let a = original.join("libown_a.dylib");
        let b = original.join("libown_b.dylib");
        let source = root.0.join("own.c");
        fs::write(&source, "int own_a(void) { return 17; }\n")?;
        tools.run(
            "/usr/bin/clang",
            &[
                "-dynamiclib".into(),
                source.as_os_str().into(),
                "-o".into(),
                a.as_os_str().into(),
                "-Wl,-install_name".into(),
                format!("-Wl,{}", a.display()).into(),
            ],
        )?;
        fs::write(
            &source,
            "extern int own_a(void); int own_b(void) { return own_a()+25; }\n",
        )?;
        tools.run(
            "/usr/bin/clang",
            &[
                "-dynamiclib".into(),
                source.as_os_str().into(),
                a.as_os_str().into(),
                "-o".into(),
                b.as_os_str().into(),
                "-Wl,-install_name".into(),
                format!("-Wl,{}", b.display()).into(),
            ],
        )?;
        let original_hashes = [sha256(&a)?, sha256(&b)?];
        let rows: BTreeMap<_, _> = [&a, &b]
            .into_iter()
            .map(|path| {
                let name = path.file_name().unwrap().to_str().unwrap().to_owned();
                Ok((
                    name.clone(),
                    Input {
                        source: path.clone(),
                        hash: sha256(path)?,
                        target: name,
                        library: true,
                    },
                ))
            })
            .collect::<Result<_>>()?;
        // Prepare the transitive closure before an executable exists.
        let images = closure(&tools, None, &rows)?;
        assert_eq!(images.len(), 2);
        for image in &images {
            let name = image.name.as_ref().unwrap();
            let path = relocated.join(name);
            fs::copy(original.join(name), &path)?;
            edit(&tools, &path, image, None)?;
            tools.sign(&path)?;
        }
        assert_eq!(original_hashes, [sha256(&a)?, sha256(&b)?]);
        // Removing access to the old install prefix catches absolute imports.
        fs::rename(&original, root.0.join("parked-original"))?;
        fs::write(
            &source,
            "#include <stdio.h>\nextern int own_b(void); int main(void) { printf(\"%d\\n\", own_b()); return 0; }\n",
        )?;
        let runner = root.0.join("own-runner");
        tools.run(
            "/usr/bin/clang",
            &[
                source.as_os_str().into(),
                relocated.join("libown_b.dylib").into_os_string(),
                "-o".into(),
                runner.as_os_str().into(),
                "-Wl,-rpath".into(),
                format!("-Wl,{}", relocated.display()).into(),
            ],
        )?;
        tools.sign(&runner)?;
        let rows: BTreeMap<_, _> = ["libown_a.dylib", "libown_b.dylib"]
            .into_iter()
            .map(|name| {
                Ok((
                    name.into(),
                    Input {
                        source: relocated.join(name),
                        hash: sha256(&relocated.join(name))?,
                        target: name.into(),
                        library: true,
                    },
                ))
            })
            .collect::<Result<_>>()?;
        let images = closure(&tools, Some(&runner), &rows)?;
        assert_eq!(images.len(), 3);
        assert!(tools.run(runner.to_str().unwrap(), &[])?.contains("42\n"));
        // Final packaging replaces the temporary build rpath by a relative one.
        let identity = "own-bundle";
        let installed = root.0.join("libraries").join(identity);
        fs::create_dir_all(&installed)?;
        for name in rows.keys() {
            fs::copy(relocated.join(name), installed.join(name))?;
        }
        let executable = images.iter().find(|i| i.name.is_none()).unwrap();
        edit(&tools, &runner, executable, Some(identity))?;
        tools.sign(&runner)?;
        fs::rename(&relocated, root.0.join("parked-relocated"))?;
        assert!(tools.run(runner.to_str().unwrap(), &[])?.contains("42\n"));
        Ok(())
    }

    #[test]
    fn load_commands_preserve_spaces_weak_imports_and_separate_the_id() -> Result<()> {
        let text = "file:\nLoad command 0\n cmd LC_ID_DYLIB\n name /a dir/lib.dylib (offset 24)\nLoad command 1\n cmd LC_LOAD_WEAK_DYLIB\n name @rpath/other lib.dylib (offset 24)\nLoad command 2\n cmd LC_RPATH\n path @loader_path/a dir (offset 12)\n";
        let info = parse_macho(text)?;
        assert_eq!(info.id.as_deref(), Some("/a dir/lib.dylib"));
        assert_eq!(info.loads, ["@rpath/other lib.dylib"]);
        assert_eq!(info.rpaths, ["@loader_path/a dir"]);
        assert!(parse_macho("not a Mach-O").is_err());
        assert!(
            parse_macho(&format!(
                "{text}cmd LC_ID_DYLIB\nname duplicate (offset 24)\n"
            ))
            .is_err()
        );
        assert!(relative("../escape").is_err());
        assert!(relative("/absolute").is_err());
        assert!(!system("/usr/lib/../../outside"));
        assert!(system("/usr/lib/libSystem.B.dylib"));
        Ok(())
    }
    #[test]
    fn bundle_manifest_binds_every_library_notice_and_input() -> Result<()> {
        let pins = pins()?;
        let rows = inputs(Path::new(""), &pins)?;
        let mut files: BTreeMap<_, _> = rows
            .values()
            .map(|i| {
                (
                    i.target.clone(),
                    if i.library {
                        "00".repeat(32)
                    } else {
                        i.hash.clone()
                    },
                )
            })
            .collect();
        files.insert("notices/README.txt".into(), "11".repeat(32));
        let mut good = Bundle {
            format: 1,
            identity: String::new(),
            files,
            input_files: rows
                .iter()
                .map(|(key, i)| (key.clone(), i.hash.clone()))
                .collect(),
            pins_sha256: digest(&pins)?,
        };
        good.identity = good.calculated_identity()?;
        good.validate()?;
        let mut bad = good.clone();
        bad.input_files.pop_first();
        bad.identity = bad.calculated_identity()?;
        assert!(bad.validate().is_err());
        let mut bad = good.clone();
        let notice = rows.values().find(|i| !i.library).unwrap();
        bad.files.insert(notice.target.clone(), "22".repeat(32));
        bad.identity = bad.calculated_identity()?;
        assert!(bad.validate().is_err());
        let mut bad = good.clone();
        bad.files.insert("../outside.dylib".into(), "33".repeat(32));
        bad.identity = bad.calculated_identity()?;
        assert!(bad.validate().is_err());
        Ok(())
    }

    #[test]
    fn unresolved_or_ambiguous_rpaths_are_refused_without_fallback() -> Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/macos-library-tests")
            .join(format!(
                "{}-{} d'Ação",
                std::process::id(),
                SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
            ));
        for part in ["a dir", "b dir", "bin"] {
            fs::create_dir_all(root.join(part))?;
        }
        let loader = root.join("bin/tool");
        fs::write(root.join("a dir/lib fixture.dylib"), "own fixture one")?;
        fs::write(root.join("b dir/lib fixture.dylib"), "own fixture two")?;
        let paths = vec![
            "@loader_path/../a dir".into(),
            "@executable_path/../b dir".into(),
        ];
        assert!(resolve("@rpath/lib fixture.dylib", &loader, Some(&loader), &paths).is_err());
        assert!(resolve("@rpath/missing.dylib", &loader, Some(&loader), &paths).is_err());
        let found = resolve(
            "@rpath/lib fixture.dylib",
            &loader,
            Some(&loader),
            &paths[..1],
        )?;
        assert_eq!(found, root.join("a dir/lib fixture.dylib").canonicalize()?);
        assert!(expand("relative-unbound.dylib", &loader, Some(&loader)).is_err());
        assert!(expand("@executable_path/lib fixture.dylib", &loader, None).is_err());
        Ok(())
    }
}
