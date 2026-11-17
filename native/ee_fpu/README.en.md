# EE numerical unit

[Português (Brasil)](README.md) · **English**

Integrates the numerical `RSQRT.S` result into the PS2 Web Recomp runtime
using the integer **PS2Float** model by the PCSX2 Dev Team, GitHubProUser67
and contributors. Its source is [PR #12001](https://github.com/PCSX2/pcsx2/pull/12001),
at the revision pinned in [`third_party/pins.toml`](../../third_party/pins.toml).

Bootstrap uses the prebuilt CLI to download and verify two open-source files.
Rust derives one C++ unit using [`source.json`](source.json): the original
square-root/division bodies remain intact, with internal class/helper linkage.
Its single C entry takes two `uint32_t` operands and returns the raw result.
FCR31 flags remain in the EE helper; VU arithmetic stays in the base runtime.

CMake builds the unit into `ps2runtime`. A content revision participates in
compilation commands; AOT inherits the same definitions from that target.
Headers and derived source are checked after building. Only a successful
build records the archive/header binding. GS import refuses an absent or
divergent binding, including after a failed refresh.

`ee_rsqrt.hpp` and derived C++ use **GPL-3.0-or-later**, preserving the original
notices. [Full terms](COPYING.GPLv3). The Rust coordinator retains the
framework licence. Downloads and builds stay ignored; this component includes
no game code.

Contracts and validation: [differential testing](../../docs/en/differential-testing.md).
