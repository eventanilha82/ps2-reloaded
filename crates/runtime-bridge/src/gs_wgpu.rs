//! Prepare the audited GS shaders without editing or vendoring PCSX2 sources.
use crate::ContextPaths;
use anyhow::{Context, Result, ensure};
use rea_launcher::{fsx, identify, instance};
use serde::{Deserialize, Serialize};
use std::{collections::BTreeMap, fs, io::Read, path::Path};

const PROVENANCE: &str = include_str!("../../../native/gs_wgpu/provenance.json");
const MAX_SHADER_BYTES: u64 = 512 * 1024;

#[derive(Deserialize)]
struct Provenance {
    pcsx2_commit: String,
    embedded_header: Header,
    shader_resources: Shaders,
}
#[derive(Deserialize)]
struct Header {
    file: String,
    output_sha256: String,
}
#[derive(Deserialize)]
struct Shaders {
    tfx: ShaderChain,
    convert: ShaderChain,
    display: Display,
}
#[derive(Deserialize)]
struct ShaderChain {
    source: String,
    stages: Vec<Step>,
}
#[derive(Deserialize)]
struct Display {
    merge: Step,
    interlace: Step,
}
#[derive(Deserialize)]
struct Step {
    input_sha256: String,
    output_sha256: String,
}

/// A complete, verified resource pack. Paths are relative to its cache directory.
#[derive(Debug, Serialize)]
pub struct ResourcePack {
    pub format: u32,
    pub pcsx2_commit: String,
    pub provenance_sha256: String,
    pub files: BTreeMap<String, String>,
}

fn digest(bytes: impl AsRef<[u8]>) -> String {
    identify::hex(&identify::sha256(bytes.as_ref()))
}

fn replace_once(source: &str, before: &str, after: &str) -> Result<String> {
    ensure!(
        source.matches(before).count() == 1,
        "GS shader interface changed; re-audit upstream"
    );
    Ok(source.replacen(before, after, 1))
}

fn checked_step(
    source: &str,
    step: &Step,
    adapt: impl FnOnce(&str) -> Result<String>,
) -> Result<String> {
    ensure!(
        digest(source) == step.input_sha256,
        "GS shader preimage differs from its pin"
    );
    let output = adapt(source)?;
    ensure!(
        digest(&output) == step.output_sha256,
        "GS shader result differs from its audited hash"
    );
    Ok(output)
}

fn flatten_io(source: &str) -> Result<String> {
    let mut output = source.to_owned();
    for (direction, instance, iip) in [("out", "vsOut", "VS_IIP"), ("in", "vsIn", "PS_IIP")] {
        let start = format!("layout(location = 0) {direction} VSOutput\n{{\n");
        let end = format!("}} {instance};\n");
        ensure!(
            output.matches(&start).count() == 1 && output.matches(&end).count() == 1,
            "GS shader varying block changed"
        );
        let first = output.find(&start).context("Missing GS varying block")?;
        let last = output.find(&end).context("Missing GS varying end")? + end.len();
        ensure!(last > first, "Invalid GS varying block");
        let declarations = format!(
            "layout(location = 0) {direction} vec4 v_t;\n\
             layout(location = 1) {direction} vec4 v_ti;\n\
             #if {iip} != 0\n\
             layout(location = 2) {direction} vec4 v_c;\n\
             #else\n\
             layout(location = 2) flat {direction} vec4 v_c;\n\
             #endif\n\
             layout(location = 3) {direction} float v_inv_cov;\n\
             layout(location = 4) flat {direction} uint v_interior;\n"
        );
        output.replace_range(first..last, &declarations);
        // Longest member name first: `.t` is a prefix of `.ti`.
        for member in ["inv_cov", "interior", "ti", "t", "c"] {
            output = output.replace(&format!("{instance}.{member}"), &format!("v_{member}"));
        }
    }
    Ok(output)
}

fn split_sampler(source: &str, set: u32, name: &str, image: &str, sampler: &str) -> Result<String> {
    replace_once(
        source,
        &format!("layout(set = {set}, binding = 0) uniform sampler2D {name};"),
        &format!(
            "layout(set = {set}, binding = 0) uniform texture2D {image};\n\
                  layout(set = {set}, binding = 8) uniform sampler {sampler};\n\
                  #define {name} sampler2D({image}, {sampler})"
        ),
    )
}

fn lower_aem_columns(source: &str) -> Result<String> {
    // Naga's GLSL frontend cannot access a swizzle on a dynamic matrix column.
    // Keep the original alpha arithmetic, using a vector before writing back.
    const BODY: &str = concat!(
        "\t\t#if (PS_AEM_FMT == FMT_24)\n",
        "\t\t\tc[i].a = (PS_AEM == 0 || any(bvec3(c[i].rgb))) ? TA.x : 0.0f;\n",
        "\t\t#elif (PS_AEM_FMT == FMT_16)\n",
        "\t\t\tc[i].a = (c[i].a >= 0.5) ? TA.y : ((PS_AEM == 0 || any(bvec3(ivec3(c[i].rgb * 255.0f) & ivec3(0xF8)))) ? TA.x : 0.0f);\n",
        "\t\t#endif\n",
    );
    let before = format!("\tfor (uint i = 0; i < 4; i++)\n\t{{\n{BODY}\t}}\n");
    let after = format!(
        "\t#if (PS_AEM_FMT == FMT_24) || (PS_AEM_FMT == FMT_16)\n\
         \tfor (uint i = 0; i < 4; i++)\n\t{{\n\
         \t\tvec4 aem_color = c[i];\n{}\
         \t\tc[i] = aem_color;\n\t}}\n\t#endif\n",
        BODY.replace("c[i]", "aem_color")
    );
    // The guard also avoids reading uninitialized columns in the FMT32 fast path.
    replace_once(source, &before, &after)
}

fn use_depth_builtin(source: &str) -> Result<String> {
    // Naga treats the plain redeclaration as a user output. Both GS shader
    // families must write the existing fragment-depth built-in instead.
    replace_once(source, "out float gl_FragDepth;", "")
}

fn apple_shader_depth(source: &str) -> Result<String> {
    let mut output = source.to_owned();
    // Bias each loaded vertex before AA1 computes/extrapolates depth deltas,
    // preserving the operation order in Metal's vs_main_run.
    for position in ["gl_Position", "vtx.p"] {
        let before = format!("{position}.z *= exp2(-32.0f);");
        let after = format!(
            "{before}\n#if PS2_APPLE_SHADER_DEPTH\n\t{position}.z += exp2(-32.0f);\n#endif\n"
        );
        output = replace_once(&output, &before, &after)?;
    }
    replace_once(
        &output,
        "float input_z = gl_FragCoord.z;",
        "float input_z = gl_FragCoord.z;\n\
         #if PS2_APPLE_SHADER_DEPTH\n\
         \tinput_z -= exp2(-32.0f);\n\
         #endif",
    )
}

fn integer_texture_loads(source: &str) -> Result<String> {
    let mut output = source.to_owned();
    // Match Metal's unsigned-coordinate lower saturation, then explicitly
    // return zero past the upper extent instead of WebGPU's redirection.
    for (before, after) in [
        (
            "return texelFetch(Texture, ivec2(uv), 0);",
            "return ps2_load_texel(ivec2(uv));",
        ),
        (
            "vec4 col = texelFetch(Texture, xy, 0);",
            "vec4 col = ps2_load_texel(xy);",
        ),
        (
            "return texelFetch(Texture, xy, 0);",
            "return ps2_load_texel(xy);",
        ),
        (
            "return texelFetch(Texture, uv, 0);",
            "return ps2_load_texel(uv);",
        ),
    ] {
        output = replace_once(&output, before, after)?;
    }
    replace_once(
        &output,
        "vec4 sample_c(vec2 uv)",
        "vec4 ps2_load_texel(ivec2 xy)\n\
         {\n\
         \txy = max(xy, ivec2(0));\n\
         \tif (any(greaterThanEqual(xy, textureSize(Texture, 0))))\n\
         \t\treturn vec4(0.0f);\n\
         \treturn texelFetch(Texture, xy, 0);\n\
         }\n\n\
         vec4 sample_c(vec2 uv)",
    )
}

fn aa1_line_coordinates(source: &str) -> Result<String> {
    // Expand AA1 lines in the original GS/Metal coordinate frame. Apply the
    // API's Y conversion at the output boundary, after expansion.
    let source = replace_once(
        source,
        "\tvtx.p.y = -vtx.p.y;\n",
        "#if VS_EXPAND != VS_EXPAND_LINE_AA1\n\tvtx.p.y = -vtx.p.y;\n#endif\n",
    )?;
    replace_once(
        &source,
        "\tgl_Position = vtx.p;\n",
        "\tgl_Position = vtx.p;\n#if VS_EXPAND == VS_EXPAND_LINE_AA1\n\tgl_Position.y = -gl_Position.y;\n#endif\n",
    )
}

fn read_shader(source: &Path, name: &str) -> Result<String> {
    let path = source.join(name);
    let mut bytes = Vec::new();
    fs::File::open(&path)
        .with_context(|| format!("Reading GS shader {name}"))?
        .take(MAX_SHADER_BYTES + 1)
        .read_to_end(&mut bytes)?;
    ensure!(
        bytes.len() as u64 <= MAX_SHADER_BYTES,
        "GS shader exceeds size limit"
    );
    String::from_utf8(bytes).context("GS shader must be UTF-8")
}

fn plan(source: &Path, provenance: &Provenance) -> Result<Vec<(String, String)>> {
    let shaders = &provenance.shader_resources;
    ensure!(
        shaders.tfx.stages.len() == 8,
        "Unknown TFX adaptation chain"
    );
    let original = read_shader(source, &shaders.tfx.source)?;
    let tfx = checked_step(&original, &shaders.tfx.stages[0], flatten_io)?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[1], |s| {
        split_sampler(s, 1, "Texture", "TextureImage", "TextureState")
    })?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[2], |s| {
        let s = replace_once(
            s,
            "layout(push_constant) uniform cb2",
            "layout(std140, set = 0, binding = 4) uniform cb2",
        )?;
        replace_once(
            &s,
            "layout(depth_less) out float gl_FragDepth;",
            "out float gl_FragDepth;",
        )
    })?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[3], lower_aem_columns)?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[4], use_depth_builtin)?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[5], apple_shader_depth)?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[6], integer_texture_loads)?;
    let tfx = checked_step(&tfx, &shaders.tfx.stages[7], aa1_line_coordinates)?;
    let mut files = vec![("tfx-wgpu.glsl".into(), tfx)];
    ensure!(
        shaders.convert.stages.len() == 2,
        "Unknown conversion shader adaptation chain"
    );
    let convert = checked_step(
        &read_shader(source, &shaders.convert.source)?,
        &shaders.convert.stages[0],
        |s| split_sampler(s, 0, "samp0", "samp0_image", "samp0_state"),
    )?;
    let convert = checked_step(&convert, &shaders.convert.stages[1], use_depth_builtin)?;
    files.push(("convert-wgpu.glsl".into(), convert));
    for (name, block, step) in [
        ("merge", "cb10", &shaders.display.merge),
        ("interlace", "cb0", &shaders.display.interlace),
    ] {
        let original = read_shader(source, &format!("bin/resources/shaders/vulkan/{name}.glsl"))?;
        let adapted = checked_step(&original, step, |s| {
            let s = split_sampler(s, 0, "samp0", "samp0_image", "samp0_state")?;
            replace_once(
                &s,
                &format!("layout(push_constant) uniform {block}"),
                &format!("layout(std140, set = 0, binding = 9) uniform {block}"),
            )
        })?;
        files.push((format!("{name}-wgpu.glsl"), adapted));
    }
    let mut header = String::from(
        "// SPDX-License-Identifier: GPL-3.0-or-later\n// Generated from the pinned PCSX2 shaders. See provenance.json and COPYING.GPLv3.\n#pragma once\nnamespace gswgpu::resources {\n",
    );
    for (name, text) in &files {
        ensure!(
            !text.contains(")GS_WGPU\""),
            "GS shader contains the embedding delimiter"
        );
        let symbol = name
            .strip_suffix("-wgpu.glsl")
            .context("Unexpected shader name")?;
        header.push_str(&format!(
            "inline constexpr char {symbol}[] = R\"GS_WGPU({text})GS_WGPU\";\n"
        ));
    }
    header.push_str("}\n");
    ensure!(
        provenance.embedded_header.file == "gs_wgpu_resources.h"
            && digest(&header) == provenance.embedded_header.output_sha256,
        "GS embedded shader header differs from its audited hash"
    );
    files.push((provenance.embedded_header.file.clone(), header));
    Ok(files)
}

fn private_directory(path: &Path) -> Result<()> {
    match fs::symlink_metadata(path) {
        Ok(meta) => ensure!(
            meta.is_dir() && !meta.is_symlink(),
            "GS resource cache must be a private directory"
        ),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => fs::create_dir(path)?,
        Err(error) => return Err(error.into()),
    }
    Ok(())
}

fn write_pack(
    project: &Path,
    files: &[(String, String)],
    provenance: &Provenance,
) -> Result<std::path::PathBuf> {
    let mut base = project.to_owned();
    for part in [".work", "gs-wgpu", "resources"] {
        base.push(part);
        private_directory(&base)?;
    }
    let lock = base.join("prepare.lock");
    if let Ok(meta) = fs::symlink_metadata(&lock) {
        ensure!(
            meta.is_file() && !meta.is_symlink(),
            "Invalid GS resource lock"
        );
    }
    let guard = instance::single_at(&lock)?;
    ensure!(guard.is_held(), "Cannot lock the GS resource cache");
    let revision = digest(PROVENANCE);
    let directory = base.join(&revision);
    private_directory(&directory)?;
    // Reject links/directories before replacing anything. Whole-file swaps
    // preserve hard-linked originals and permit repair of a damaged cache.
    for name in files
        .iter()
        .map(|(name, _)| name.as_str())
        .chain(["origin.json"])
    {
        if let Ok(meta) = fs::symlink_metadata(directory.join(name)) {
            ensure!(
                meta.is_file() && !meta.is_symlink(),
                "Invalid GS resource output {name}"
            );
        }
    }
    let receipt = ResourcePack {
        format: 1,
        pcsx2_commit: provenance.pcsx2_commit.clone(),
        provenance_sha256: revision,
        files: files
            .iter()
            .map(|(name, text)| (name.clone(), digest(text)))
            .collect(),
    };
    for (name, text) in files {
        fsx::write_atomic(&directory.join(name), text)?;
    }
    // This is the completion marker; consumers must verify every listed hash.
    fsx::write_atomic(
        &directory.join("origin.json"),
        serde_json::to_vec_pretty(&receipt)?,
    )?;
    Ok(directory)
}

/// Validate all four upstream shaders and every intermediate/result hash, then
/// stage GLSL, an embeddable C++ header and a receipt in the workspace cache.
/// Reads the source only; does not download, build or select a game backend.
pub fn prepare_resources(ctx: &ContextPaths, pcsx2_source: &Path) -> Result<std::path::PathBuf> {
    let source = pcsx2_source
        .canonicalize()
        .context("Pinned PCSX2 source folder does not exist")?;
    let provenance: Provenance = serde_json::from_str(PROVENANCE)?;
    let files = plan(&source, &provenance)?;
    write_pack(&ctx.project, &files, &provenance)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::path::PathBuf;

    struct Scratch(PathBuf);
    static NEXT_SCRATCH: std::sync::atomic::AtomicU64 = std::sync::atomic::AtomicU64::new(0);
    impl Scratch {
        fn new() -> Result<Self> {
            let base = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../.work/gs-resources-tests");
            fs::create_dir_all(&base)?;
            let unique = std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)?
                .as_nanos();
            let sequence = NEXT_SCRATCH.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
            let root = base.join(format!(
                "{}-{unique}-{sequence} espaço d'água",
                std::process::id()
            ));
            fs::create_dir(&root)?;
            Ok(Self(root))
        }
    }
    impl Drop for Scratch {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    #[test]
    fn unknown_source_and_bad_adaptation_are_refused() -> Result<()> {
        let step = Step {
            input_sha256: digest("own fixture"),
            output_sha256: digest("adapted"),
        };
        assert!(
            checked_step("changed", &step, |_| panic!(
                "unknown source must not be adapted"
            ))
            .is_err()
        );
        assert!(checked_step("own fixture", &step, |_| Ok("wrong".into())).is_err());
        assert!(replace_once("repeat repeat", "repeat", "new").is_err());
        assert!(replace_once("missing", "repeat", "new").is_err());
        assert_eq!(
            checked_step("own fixture", &step, |_| Ok("adapted".into()))?,
            "adapted"
        );
        Ok(())
    }

    #[test]
    fn damaged_cache_is_repaired_without_changing_linked_originals() -> Result<()> {
        let scratch = Scratch::new()?;
        let provenance = serde_json::from_str(PROVENANCE)?;
        let files = vec![("tfx-wgpu.glsl".into(), "own synthetic shader\n".into())];
        let directory = write_pack(&scratch.0, &files, &provenance)?;
        let output = directory.join(&files[0].0);
        let modified = output.metadata()?.modified()?;
        assert_eq!(write_pack(&scratch.0, &files, &provenance)?, directory);
        assert_eq!(
            output.metadata()?.modified()?,
            modified,
            "warm preparation must avoid rewrites"
        );
        fs::write(&output, "damaged")?;
        let original = scratch.0.join("original");
        fs::hard_link(&output, &original)?;
        write_pack(&scratch.0, &files, &provenance)?;
        assert_eq!(fs::read_to_string(original)?, "damaged");
        assert_eq!(fs::read_to_string(output)?, files[0].1);
        let receipt: serde_json::Value =
            serde_json::from_slice(&fs::read(directory.join("origin.json"))?)?;
        assert_eq!(receipt["files"]["tfx-wgpu.glsl"], digest(&files[0].1));
        Ok(())
    }

    #[cfg(unix)]
    #[test]
    fn cache_links_and_concurrent_preparation_are_refused() -> Result<()> {
        let scratch = Scratch::new()?;
        let provenance = serde_json::from_str(PROVENANCE)?;
        let files = vec![("tfx-wgpu.glsl".into(), "own synthetic shader\n".into())];
        let outside = scratch.0.join("outside");
        fs::create_dir(&outside)?;
        std::os::unix::fs::symlink(&outside, scratch.0.join(".work"))?;
        assert!(write_pack(&scratch.0, &files, &provenance).is_err());
        assert_eq!(fs::read_dir(&outside)?.count(), 0);
        fs::remove_file(scratch.0.join(".work"))?;
        let directory = write_pack(&scratch.0, &files, &provenance)?;
        let output = directory.join(&files[0].0);
        fs::remove_file(&output)?;
        let original = outside.join("original");
        fs::write(&original, "original")?;
        std::os::unix::fs::symlink(&original, &output)?;
        assert!(write_pack(&scratch.0, &files, &provenance).is_err());
        assert_eq!(fs::read_to_string(&original)?, "original");
        fs::remove_file(&output)?;
        let _guard = instance::single_at(&directory.parent().unwrap().join("prepare.lock"))?;
        assert!(write_pack(&scratch.0, &files, &provenance).is_err());
        assert!(!output.exists());
        Ok(())
    }
}
