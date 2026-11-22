# EE numerical unit

[Português (Brasil)](README.md) · **English**

Integrates the multiplication product of all six EE `MUL/MULA/MADD/MADDA/MSUB/MSUBA`
opcodes and `DIV.S`, `SQRT.S` and `RSQRT.S` results into the PS2 Web Recomp runtime
using the integer **PS2Float** model by the PCSX2 Dev Team, GitHubProUser67
and contributors. Its source is [PR #12001](https://github.com/PCSX2/pcsx2/pull/12001),
at the revision pinned in [`third_party/pins.toml`](../../third_party/pins.toml).

Bootstrap uses the prebuilt CLI to download and verify two open-source files.
Rust derives one C++ unit using [`source.json`](source.json): the original
square-root/division and Booth multiplication bodies retain internal
class/helper linkage. Four C entries take `uint32_t` operands and return raw
result bits. All six EE opcodes that multiply use the same product, preserving
operand order. `MADD`/`MSUB` variants retain their existing Add/Sub stage;
this integration does not implement the hidden ACC latch.

FCR31 and the Add/Sub stage remain in existing EE helpers. The hidden ACC
overflow latch and complete MAC arithmetic retain separate acceptance;
reconstructing ACC from raw bits alone loses that latch. VU retains its
previous arithmetic.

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
The [EE unit gate](../../docs/evidence/ee-divunit-results.json) checks
359 cases/380 values against published SCPH-90000 observations. Flags,
VU behavior and timing remain outside this numerical claim.

The [multiplication gate](../../docs/evidence/fpu-mul.json) checks 72 published
lines in 148 AOT contexts, including four own cancellation controls. The
broader diagnostic retains 16 MAC differences across 308 lines; flags, the
ACC latch and timing remain open.
