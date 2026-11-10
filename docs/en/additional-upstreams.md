# Additional sources

[Português: detailed per-source audit](../additional-upstreams.md) · [Documentation](README.md)

Six sources supplied during testing were audited on November 4, 2026 using
fixed revisions, selected source/build files, licenses and activity samples.
No binaries were installed/executed and no upstream FPS was imported as a local result.

| Source | Audited revision | Applicable decision |
|---|---|---|
| [Tobiichi-Port](https://github.com/YYOzcan/Tobiichi-Port) | `471c83180a8df575cff4abd3fae6c043b5096925` | GPL reference for future GoW I state/audio/VU work; macOS not built locally |
| [CodeAbhi826/God-Of-War-Recomp](https://github.com/CodeAbhi826/God-Of-War-Recomp) | `ea5f61bf61f3faf972a816cf9ba2309b0f9876ef` | Android/Vulkan and ARM64 reference; Android success does not validate Apple Metal |
| [Waffle565/God-Of-War-Native-Port](https://github.com/Waffle565/God-Of-War-Native-Port) | `514f89186f1926edaf4807696a59557679c7d517` | VU flags/audio/state reference; no root LICENSE found, so not assumed permissive; documented translation differences matter |
| [console-skill](https://github.com/Jakeschincariol/console-skill) | `a508929f1e8f5dd6f54afe489fd74340df3b6f74` | MIT investigation/log/timeout and register/memory comparison methods; no global install or gameplay reconstruction |
| [Vnnc1/gow-native-pc](https://github.com/Vnnc1/gow-native-pc) | `d28a63d3fd0f2a412ff9018b52d2a9a3cbdb18fd` | GPL mix overflow, wait metrics and VU replay/codegen references; different ABI and x64 JIT; approximate divergent VU mode not adopted |
| [GoW2-nativo-PS2](https://github.com/cxldsakeb/GoW2-nativo-PS2) | `5145dad446d2deb9276238e8d646c915bce988fb` | Strong GoW II clock/IOP/ADMA/GS reference; Windows and pinned PS2Recomp base do not replace the working native path without measurements |

The local profiler independently found interpreted VU work and 424 missing
programs in the first arena. Existing PS2 Web recording, static compilation
and `PS2_VU_CHECK` were reused through `compile-vu`. No GPL runtime code was
copied into the MIT adapter/runtime.

Wide multiplication in another mixer was a concrete lead, not proof of our
audio cause. The equivalent local overflow was reproduced separately.
On November 10 the owner selected the shared PS2 Web Recomp → wgpu → Metal
base for GoW I too. KIexster/PS2Recomp remain references; their ABI, renderer,
overrides, presets or game logic changes are not imported.

Reproduce the source inventory with `python3 scripts/audit_upstreams.py --additional`.
Shared evidence: [additional-upstreams.json](../evidence/additional-upstreams.json).

## Additional reference — November 9, 2026

[exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp/tree/830c7c33f8fc82d23825c019716563602fe5afd9),
revision `830c7c33f8fc82d23825c019716563602fe5afd9`, MIT, belongs to the same
runtime family. License/README and selected FPU/SIO2/SPU2 functions were read;
other downloaded files were inventoried only. This is not a full source audit.
The README credits petarsti with a complete GoW II campaign; not reproduced here.

Decision **REFERENCE**, without changing pins, installing binaries, executing
remote scripts or importing code. Leads include COP1 semantics, card recovery
and SPU2 routing/reverb; reverb is absent from our pinned runtime. A private
probe extracted the exact reference `mul15` function and used original
synthetic sums: the 16,384 control passed; 786,408 with coefficient 32,767
triggered signed overflow under UBSan. This checks one arithmetic path, not
its occurrence in the campaign or full DSP fidelity. Arithmetic, routing and
state require validation before adoption.

Revision, file hashes/URLs, scope and results:
[native-recomp-reference.json](../evidence/native-recomp-reference.json).
