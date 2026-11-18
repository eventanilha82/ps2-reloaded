# Distribution

[Português (Brasil)](../distribution.md) · **English**

M7 prepares a macOS ARM64 framework package. The candidate contains the
release CLI, publishable project sources, manifests and notices for crates
resolved for the target. It contains no ISOs, BIOS, game-generated code,
game executables, cards or developer caches.

## Local macOS candidate

In a development checkout, `python3 scripts/package_macos.py` builds the CLI,
checks ARM64 and system dependencies, applies an ad hoc signature and writes
a ZIP to `dist/`. The `package.json` inventory records every file's SHA-256
and permissions, source revision, local modifications and licenses.
Verification checks integrity against that inventory; authenticity requires
obtaining the ZIP digest through a trusted channel.

After extracting into a writable folder:

```sh
python3 scripts/package_macos.py --verify .
bash scripts/bootstrap.sh --dependencies-only
./ps2-reloaded doctor
./ps2-reloaded inspect "/path/to/your-game.iso"
./ps2-reloaded build "/path/to/your-game.iso"
./ps2-reloaded run gow2
```

Bootstrap obtains only pinned open-source dependencies and prepares tools in
`.tools/`, `.cache/` and `.work/`. `--dependencies-only` preserves the prebuilt
CLI and requires no Rust/Cargo on the consumer installation. Git, Python 3.11+
and Xcode Command Line Tools must be available on the Mac. Local builds still
require storage, a compiler and the player's own game copy.

Check the inventory before preparation: tools, builds and tests create
additional files. Do not relocate already built caches/receipts; they contain
absolute paths. Cards are persistent and must be preserved when updating.
[Persistence](memory-cards.md).

## Current qualification

The C48 candidate comes from a clean `main`. Extraction into a path containing
an apostrophe and non-ASCII characters retains inventory, permissions and
ad hoc signing. The real bootstrap and synthetic GPU test pass with network
access denied, cached open sources/artifacts and the same installed tools.
Rust/Cargo shims refuse invocation; the packaged CLI retains its hash.
This qualifies local consumption with prepared dependencies, without claiming
a download installation on a clean machine or experimental GS/Metal adoption.
[Artifact, hashes and limits](../evidence/macos-package.json).

## GS/Metal libraries

`build-gs` prepares copies of the eight dylibs actually linked to native GS,
including transitive Brotli and SharpYUV. Installed versions, hashes and
notices are pinned in `pins.toml`; nothing is installed globally. The build
checks the real closure, refuses unknown/ambiguous dependencies and retains
the original developer files.

Copies use `@rpath`/`@loader_path`, receive ad hoc signatures and accompany
the runner in a directory identified by hash. The receipt verifies every
file and notice before execution. Preparation follows
[Apple guidance on relative references](https://developer.apple.com/documentation/xcode/embedding-nonstandard-code-structures-in-a-bundle).

The own fixture runs at 1×/2×/4× with Homebrew/GS-cache reads denied. A copy
outside the project also runs with origin and network blocked; signatures
and the eight libraries' instructions are checked. These probes use dummy
audio and no windows; they do not accept game fidelity or FPS.
[Evidence and limits](../evidence/macos-gs-libraries.json).

This prepares local GS/Metal artifacts. The qualified CLI ZIP above still
covers the previous default runtime; bringing the accepted backend into
bootstrap, installation/update and consumer packaging remains open. GS
builds still require pinned local headers/packages and the source archive.

## Delivery criteria

The ad hoc candidate enables local testing; it has no Developer ID signature
or notarization. macOS distribution requires a configured signing identity,
distribution signing, an actual Apple submission and validation of the
resulting artifact. No Developer ID certificate is available on the current
development host. Linux x86_64 and Windows x86_64 build/execution have their
own criteria; Linux CLI CI does not establish graphics-runtime or game support.

[Package evidence](../evidence/macos-package.json) ·
[Platforms and games](compatibility.md) · [M0–M7 plan](master-plan.md).
