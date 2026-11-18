# Candidate SPU2 component

[Português (Brasil)](README.md) · **English**

Reuses pinned PCSX2 mixing, ADSR, interpolation, reverb, registers, DMA and
Freeze/Thaw. Original units are included/compiled without changing their
calculations; source.json verifies the consumed files. The bridge supplies
live existing-IOP RAM/registers, IRQs, scheduling and PCM to the existing SDL sink.

System.cpp adds voice-referenced decoded blocks, cache relationships,
pending IRQs and unsubmitted PCM to snapshots. Host addresses are not
persisted. Experimental component format 2 is neither a complete game state
nor a replacement for the runner's state format.

Explicit ps2_reloaded_spu2_routing_checks, ps2_reloaded_spu2_state_checks and
ps2_reloaded_iop_dma_irq_checks targets use own data and the real runtime,
without executing guest CPUs or opening windows/physical audio. This subdirectory is excluded from default
builds. The previous mixer remains the default; build-gs --spu2 pcsx2
selects the candidate explicitly with GS/Metal and its own v13 snapshots.
Default adoption remains pending.

The first candidate refuses transfers crossing the contiguous IOP RAM end;
mirrored mapping still requires implementation/qualification. Cancellation,
other MMIO/DMA forms and DSP domains need more coverage. Game adoption requires
backend/state identity, packaged builds, compatibility, listening, AV sync
and performance qualification.

Usage/limits: [audio](../../docs/en/audio-timing.md).
License: [GPL-3.0-or-later](../gs_wgpu/COPYING.GPLv3), crediting the PCSX2 Dev
Team. Uses the pinned GS source archive; no game, BIOS or commercial data included.

The IRQ target checks DICR reads/writes and masked completion with
acknowledgement/late enable against the pinned original controller. Its
fixture compares complete streams, without recreating a result model.

Producer finalization submits the partial PCM batch before host EOF without
executing new cycles or changing gain/DSP. The explicit
ps2_reloaded_spu2_eof_checks target covers every residue modulo32, including
empty output, WAV and the actual transport drain; the gate checks original PCM.
