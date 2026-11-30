# EE numerical unit

[Português (Brasil)](README.md) · **English**

Integrates `ADD/ADDA/SUB/SUBA/MUL/MULA/MADD/MADDA/MSUB/MSUBA` and
`DIV.S/SQRT.S/RSQRT.S` results into PS2 Web Recomp. The integer **PS2Float**
mathematics by the PCSX2 Dev Team, GitHubProUser67 and contributors comes
from [PR #12001](https://github.com/PCSX2/pcsx2/pull/12001), at the revision
pinned in [`third_party/pins.toml`](../../third_party/pins.toml).

Bootstrap verifies `PS2Float.cpp`, `PS2Float.h` and `common/BitUtils.h`.
Rust derives one C++ unit through [`source.json`](source.json), retaining
original bodies and notices for Add/Sub, Booth multiplication, MAC composition,
square-root/division and bit helpers. Eight entries have explicit C linkage;
Add/Sub/Mul/MAC return the raw encoding in bits 0–31, overflow in bit 32
and underflow in bit 33 of a `uint64_t`. Mathematical bodies remain original.

Hidden ACC overflow travels with the CPU and its thread context. Only
instructions targeting ACC update it; FPR results preserve both ACC and
its history. The EE adapter replaces O/U causes and accumulates SO/SU in
FCR31, preserving I/D, their sticky bits and the condition. ABS/NEG/MIN/MAX
clear O/U without changing the selected encodings. ACC history is
independent of FCR31.
Reconstructing history from raw ACC bits would be incorrect: the same
saturated value can originate with or without overflow.

CMake builds the unit into `ps2runtime`. Its revision invalidates runtime/AOT
objects together; source and headers are checked after building. Receipts
bind archive and headers only after success. GS import refuses absent or
mismatched bindings. Update older runners through `refresh-runtime`.

In the VU1 EFU, `ERCPR`, `ESQRT` and `ERSQRT` reuse divide and square
root. `ESADD`, `ERSADD`, `ELENG`, `ERLENG` and `ESUM` also use addition
and, where needed, multiplication. `ESIN` combines addition and multiplication with
microVU coefficients (© 2002–2026 PCSX2 Dev Team, GPL-3.0-or-later).
AOT and the interpreter pass raw operands and publish the result word in
P. Q latency and EE flags have their own suites. P latency still needs
validation.
[EFU results](../../docs/evidence/vu-efu-sine.json) · [Pins](../../third_party/pins.toml).

Current snapshot formats 24–33 carry history in CPU and thread fields.
Legacy readers retain their exact previous lengths and initialize absent
history to zero. This preserves readable compatibility without recovering
information old files never contained. [Formats and limits](../../docs/en/architecture.md#snapshots-and-ee-threads).

`ee_rsqrt.hpp` and derived C++ use **GPL-3.0-or-later**, preserving original
PS2Float and BitUtils notices. [Terms](COPYING.GPLv3). The Rust coordinator
retains the framework license; downloads/builds remain ignored by Git.

[Regressions and provenance](../../docs/evidence/ee-accumulator.json): 380
published numerical rows in 430 AOT contexts, plus history, context and
persistence controls. The division gate retains 359 cases/380 values.
[EE flags](../../docs/evidence/ee-arithmetic-flags.json): seven published FCR31
values stay separate from own status, alias and persistence contracts.
These finite sets do not qualify full arithmetic flags, timing, VU or
whole-game fidelity, which keep their own acceptance criteria.
