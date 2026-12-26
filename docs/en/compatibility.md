# Compatibility

[Português (Brasil)](../compatibility.md) · **English**

The platform targets PS2 games in general. Titles in this matrix are
validation cases and do not restrict which games enter the build. GoW I/II
remain regression references; each new engine extends shared-runtime coverage.
[Supported input and limits](development.md#generic-identification-and-builds).

Recent validation uses EE/VU AOT execution and GS/Metal on ARM64 macOS.
The default internal scale is 1×. The local `9160551` packages recompile
and reopen both GoWs headlessly at 1× and 2× on Mac with Metal and in VMs
with Vulkan/Lavapipe on Linux and D3D12/WARP on Windows. Results apply to
the recorded edition, target, and scenario. [Distribution](distribution.md).

In the macOS ZIP `677d06f`, the ordinary CLI reopens both GoW profiles
created by the `5e4574b` package. All four 1× and 2× boots complete 1,500
frames in GS/Metal, preserve the cards and repeat the reference cycles and
counters. [C1058](../evidence/macos-retail-default-cache-c1058.json).

The macOS ZIP from `b8cb4dd` refreshes both Metal runners through the
default CLI and preserves the cards. Six headless boots at 1×, 2× and 4×
each complete 600 frames with the same cycles and qwords as the control
boots. [C1136](../evidence/macos-metal-drawable-package-c1136.json).

In the Linux TAR.GZ `677d06f`, `verify` and `run` reopen both GoW profiles
registered by the `5e4574b` package. Each game completes 600 frames at 1× and
2× from cache, preserves its card, and repeats the previous Vulkan/Lavapipe
cycles and counters. [C1056](../evidence/linux-retail-default-cache-c1056.json).

| Criterion | GoW I — SCUS_973.99 | GoW II — SCUS_974.81 |
|---|---|---|
| Build | Compiled | Compiled |
| ARM64 executable | Verified | Verified |
| Native boot | Executed | Executed |
| Menu | New/Load work | New/Load work |
| Gameplay | From Shipwrecked Vessel (Mortal), continuous GS/Metal 2× and PCSX2 SW 1× replays climb the nets, cross the rope, acquire Poseidon's Rage and reach The Hydra Attacks. [Native](../evidence/gow1-the-hydra-attacks.json) · [Reference](../evidence/gow1-pcsx2-continuous-hydra.json) | Reloaded and PCSX2 cross the Eastern Ramparts bridge and reach the arena in continuous replays. GS/Metal defeats the Colossus and reaches the altar after Hades in a continuous run. PCSX2 reaches the altar by restores. [Bridge](../evidence/gow2-pcsx2-eastern-bridge.json) · [Native altar](../evidence/gow2-return-from-hades.json) · [Reference altar](../evidence/gow2-pcsx2-return-from-hades.json) |
| Rendering | Cinematic/gameplay observed; tearing fixed; full fidelity open | General AA1/PCRTC/sampling. Tutorial compared at 1×. Hades copy seams fixed in the 2× and 4× replays. [GS evidence](../evidence/gs-sprite-copy-coverage.json) |
| Audio | User heard no clicks in the interactive session; C20 validates window transitions; extended coverage and AV sync remain open | Clean listening in cinematics/combat; short capture-session shortage unattributed; extended coverage/AV sync open |
| Input | Scripts and keyboard available | Bluetooth DualShock 4 on macOS, with SDL2 panel and gameplay testing. [C499](../evidence/macos-dualshock4-physical.json) |
| Saves | Bidirectional exchange at Shipwrecked Vessel and in slot 4 at The Hydra Attacks. At the Hydra altar, each runtime writes to its own card copy, and both load both saves from the game menu in fresh processes. [Shipwrecked Vessel](../evidence/gow1-save-slot-interop.json) · [The Hydra Attacks](../evidence/gow1-pcsx2-continuous-hydra.json) | GS/Metal: native/reference write exchange at Bathhouse/Palace. Eastern Ramparts adds a native write to an empty slot, loaded by both in fresh boots; old slots also load natively. Canonical cards preserved. [Exchange](../evidence/gow2-save-slot-interop.json) · [Eastern Ramparts](../evidence/gow2-eastern-ramparts-save.json). At Return from Hades, each runtime writes slot 4 to its card copy and both load both saves. Native AOT also loads the three earlier slots. [Native save](../evidence/gow2-return-from-hades.json) · [Reference save](../evidence/gow2-pcsx2-return-from-hades.json) At The Hand Cavern, both runtimes write slot 5, load both saves from the menu in fresh processes, and return to the altar. [Cavern](../evidence/gow2-hand-cavern-save.json). At Fire of Olympus, each runtime writes to empty slot 6 on its own copy, and both load both saves in fresh processes. Reloaded also writes in a continuous replay from slot 5. [Reloaded](../evidence/gow2-fire-of-olympus-continuous.json) · [PCSX2](../evidence/gow2-pcsx2-fire-of-olympus-save.json) |
| Timing | At The Hydra Attacks, two independent replays count 480 vblanks and 480 last-job entries. EE intervals differ by two cycles. Full timing acceptance remains open. [Altar](../evidence/gow1-hydra-altar-timing.json) | The boots reach different phases at the same raw frame. Generator state differs before menu commands and remains distinct at the slot-3 altar. Timing and AV sync remain open. [Boot phase](../evidence/gow2-boot-rng-phase.json) |
| Complete campaign | Pending | Pending |

In GoW I, resumed replays pin both side heads in Reloaded and PCSX2. The
two runtimes reach the mast and damage the main Hydra. The same scheduled
opening inputs take the meter from 100 to 88 in Reloaded and from 100 to 97
in PCSX2. Circle pulses trigger the first strike against the mast in both
runtimes. In Reloaded, the single-process and resumed interaction match the
final snapshot, stop cycle and five captures after aligning the first pulse.
Both runtimes also reach the second impact. Reloaded repeats it with matching
snapshots and six captures. Both PCSX2 replays reach the impact, with differences
in all 13 shared captures after the restore. The third impact breaks the
mast and exposes the spike in both runtimes. In Reloaded, 30 captures, the
snapshot and the stop match between single-process and resumed runs.
Reloaded defeats the Hydra by answering both Circle prompts in the
finisher and accepts new input after the scene. Kratos enters the Hydra's
mouth in the movement replay.
[Platforms](../evidence/gow1-hydra-platform-progression.json) · [Mast entry](../evidence/gow1-hydra-main-fight-entry.json) · [First impact on PCSX2](../evidence/gow1-hydra-mast-circle.json) · [First impact on Reloaded](../evidence/gow1-hydra-mast-recovery.json) · [Second impact](../evidence/gow1-hydra-second-strike.json) · [Mast break](../evidence/gow1-hydra-mast-break.json).

In Reloaded, R2 starts the captain scene. The game confirms the key on
screen, and Cross and the following jumps return Kratos to the deck.
Neutral input leaves the R2 prompt active. PCSX2 defeats the Hydra with
two Circle windows and repeats key acquisition and the return to the
deck with the Reloaded inputs. Both runtimes climb the crates and net,
catch the rope and reach the altar on the other ship. Each runtime
saves in the fourth slot of a card copy. Both load both saves through
the main menu and return to the altar.
[Captain's key](../evidence/gow1-hydra-captain-key.json) · [PCSX2 victory](../evidence/gow1-hydra-reference-finish.json) · [Climb to the rope](../evidence/gow1-hydra-rope-platform.json) · [Crossing and save](../evidence/gow1-hydra-rope-save.json).

From the post-Hydra altar, both runtimes cross the archer deck, climb the
net and enter the captain's cabin after using the key. The runs with
the same movement and no R2 stop at the closed door.
The resumed segments pass the second door, complete the cinematic and
reach the next altar once the player regains control.
[Captain's door](../evidence/gow1-captains-cabin.json).
At that altar, both save Docks of Athens in the fourth slot of their
copies. Canceling preserves the card byte for byte. Each runtime loads
both saves from the main menu and returns to the altar with the card intact.
[Docks of Athens save](../evidence/gow1-docks-of-athens-save.json).
In continuous menu replays from the same save, both runtimes refill magic,
climb to the deck, speak to Athena and cross the gangplank to the dock.
Blocking helps on both, with different health readings. With the same
combat inputs, an enemy is still visible on PCSX2 after Kratos reaches
the barrier.
[The Gates of Athens](../evidence/gow1-gates-of-athens-dock.json).

Resumed runs from the dock checkpoint cross the bridge and reach the wooden
walkway. Reloaded reaches the top of the first lift with R2. On PCSX2, the
same jump falls into the water and the same lever approach leaves the lift
at the lower level. Adjusting movement, jump and R2 pulses to the reference
position takes Kratos to the top on PCSX2 as well.
[First Athens lift](../evidence/gow1-athens-first-lift.json).

After the lift, both runtimes enter the first Minotaur encounter. For the
first finisher, Cross closes the tutorial and Circle pulses deliver the
finishing move and recover health. In the Cross-only control, the Minotaur
throws Kratos. Both reach the blue chest using sequences adjusted to their
positions during the remaining fight. Single-process runs from the arena
checkpoint repeat the first finisher with different final health readings
from the segmented runs.
[Minotaur encounter](../evidence/gow1-athens-minotaur-encounter.json).
From the blue chest to the courtyard, both replays open the chest with R2,
take the second lift and pass the gate cutscene. Both respond to movement
afterward, including in single-process runs from the after-battle checkpoints.
[Athens courtyard](../evidence/gow1-athens-courtyard.json).
In the next encounter, both defeat the Cyclopes and enter the stone hallway.
On Reloaded, replaying the four-button finisher in one process preserves the
final state, cycles and 11 common captures.
[Athens Cyclopes](../evidence/gow1-athens-cyclopes.json).
From the hallway, both reach the crate room with matching relative inputs.
Within each runtime, the attack and neutral replays start from the same
state and last 600 frames. A crate falls after the attacks and stays
supported in the neutral control. The double jump leaves Kratos beside the
crate rim. [Crate room](../evidence/gow1-athens-crates.json).
From the rim, Cross puts Kratos on top of the first crate in both runtimes.
In the neutral replay, Kratos keeps hanging. Both tested jumps from the
top end between the crates. [First crate](../evidence/gow1-athens-first-crate.json).
From the floor, matching strikes reveal the stepped platforms in both runtimes.
The control with matching stick input retains the prior arrangement. The
checkpoints preserve the room after the strikes. [Athens platforms](../evidence/gow1-athens-platform-support.json).
From the post-strike checkpoints, both climb onto the low crate, the double
stack and the chest crate. The neutral controls leave Kratos hanging from
each rim. The same inputs take him up the ladder and onto the upper ledge.
[Athens ladder](../evidence/gow1-athens-ladder-crest.json).
In both runtimes, releasing the stick in time keeps Kratos on the adjacent
crate. The jump reaches the net. At the upper lip, two Cross presses leave
Kratos at the top.
[Athens net](../evidence/gow1-athens-netting.json).
Striking the wooden support near the wall lowers the stack and exposes the
doorway in both runtimes. The control without strikes keeps the support
intact. The same input route crosses the doorway, triggers the Aphrodite
scene and reaches the Medusa fight. Each runtime has a checkpoint before
petrification.
[Athens doorway](../evidence/gow1-athens-crate-doorway.json).
Reloaded and PCSX2 defeat Medusa and acquire the magic using their
respective input routes and analog rotation prompts. With the same opening
input, Kratos keeps fighting in Reloaded and dies from petrification in
PCSX2. The test starts from separate checkpoints and the cause of the
difference remains open. Both petrify Minotaurs with L2 and Square and
shatter the statues.
[Medusa](../evidence/gow1-athens-medusa.json).
Reloaded clears the training, crosses the passage and climbs to the
ballista room. The altar writes *Fortress of Athens* to slot 4 on an
isolated card. Declining the overwrite preserves the control card.
Reloaded and PCSX2 load the save from the game menu in fresh processes
and return to the altar.
[Fortress of Athens](../evidence/gow1-athens-fortress-save.json).
Restarting after defeat in PCSX2 returns to training with 100 health and
Medusa’s Gaze. PCSX2 clears the fight, crosses the doorway opened by
Aphrodite and writes *Fortress of Athens* to slot 4 on a card copy.
Declining preserves the control card. Both runtimes load the save from
the menu in fresh processes and return to the altar.
[Reference-authored save](../evidence/gow1-athens-fortress-terrace.json).
From the Fortress save, the same input grabs the ballista and fires through
the side wall in both runtimes. The R2 control keeps the ballista loaded.
After operating the lever, the same input breaks the first wooden door
and reaches the corridor ladder.
The continuous 4,344-frame replay reaches the same point in each runtime.
Reloaded's final state matches the segmented replay. The PCSX2 states
differ in components including EE RAM.
[Fortress ballista](../evidence/gow1-athens-fortress-ballista.json).
Both runtimes jump onto the terrace and fight the patrol. At frame 9,576,
the segmented route records 60 health in Reloaded and 61 in PCSX2. Each
runtime repeats its input from its own initial state in the continuous
run. Reloaded preserves the final state. PCSX2 records 64 health. The
continuous run with a second PCSX2 state saved at the same frame goes
through a different courtyard. The cause of the divergence remains open.
[Fortress terrace](../evidence/gow1-athens-fortress-terrace.json).
The evidence from C544 onward confirms three lateral jumps and a live
landing on the lower ledge in both runtimes.
At the second gap, the same input sequence works from each runtime's
own checkpoint. Reloaded's first long descent records 172 interpreted
VU1 calls. Recording seven blocks preserves the final state, stop and
all 16 captures from that replay.
[Fortress wall](../evidence/gow1-athens-fortress-wall.json).
In the continuation, the same R2 sequence topples the statue from each
runtime's own starting state. Both regain control after the scene, descend
the ladder and reach the damaged gate. R2 opens the same message.
[Fortress statue](../evidence/gow1-athens-fortress-statue.json).
The same input reaches the fallen head and climbs both ladders in both
runtimes. On the upper terrace, the first pillar breaks in both. The
uninterrupted replay preserves Reloaded’s full final state. PCSX2 reaches
the same area with the same cycles and differs in its saved state across
the two runs.
[Fortress ladders](../evidence/gow1-athens-fortress-high-ladder.json).
The same attacks lower the second pillar. The successful first climb in the
reference uses a wait and adjusted steering. Both runtimes use the same
jumps and Cross at the taller pillar’s ledge to reach the roof. Both reach
the ballista and show R2. The patrol interrupts the attempt to load it.
[Fortress rooftop](../evidence/gow1-athens-fortress-rooftop.json).
After upgrading the Blades of Chaos to level 2 and activating Rage,
both replays clear the second ballista platform. The same input fires
the bolt and sets the rope. A double jump with forward movement grabs
the rope from below. Both replays enter the suspended fight. The
far-side landing remains open.
[Second ballista](../evidence/gow1-athens-second-ballista.json).
In runs resumed from different points on the rope, Square followed by
Circle throws an enemy and leaves Kratos hanging in both profiles. In the
660-frame extension, the final capture shows another grab in Reloaded
and Kratos hanging freely in PCSX2. The far-side platform and next save
remain open. [Rope combat](../evidence/gow1-athens-rope-combat.json).

In later replays from the main Athens hallway, both runtimes drop through
the shaft at the second ladder and reach the outdoor terrace. The cutscene
begins in both runs with movement toward the center. The neutral control
stays on the terrace for 120 frames and both memory cards remain unchanged.
[Athens terrace](../evidence/gow1-athens-lower-ladder-c747.json).

Both runtimes cross the bridge and write slot 4 on separate copies of the
card at the lookout altar in *The Road to Athens*. Each runtime loads both
saves from the menu in fresh processes and returns to the altar.
[The Road to Athens save](../evidence/gow1-road-to-athens-save-c748.json).

From that save, the same inputs trigger the Ares cutscene and reach the
Minotaur room in both runtimes. Both finish the cutscene, reproduce the
impact that closes the entrance and reopen inside the room in fresh
processes.
[Minotaur room](../evidence/gow1-athens-minotaur-room-c753.json).

The floor switch raises the gate in both runtimes. After the cast, Reloaded
reaches the chest past the gate and reopens in the passage. With the same
inputs, PCSX2 remains in the room. The difference repeats without restoring
between inputs. Both checkpoints remain available for continued testing.
[Floor switch and gate](../evidence/gow1-athens-pressure-plate-c754.json).

On the approach before the cast, the saves show the PCSX2 health field
drop from 100 to 98 between frames 8492 and 8493. Reloaded stays at 100.
After delaying movement by 16 frames, both show 100 in the frame-8506
save. Crossing with the delayed input remains in validation.
[Approach](../evidence/gow1-athens-approach-c758.json).

With the delay applied to the full sequence, final captures put both
replays on the room side. A PCSX2 variation records the gate open at
frame 8928 and closed at 8976. The checkpoint before closure reopens
with the card intact.
[Gate opening](../evidence/gow1-athens-gate-replay-c759.json).

In PCSX2, Kratos shatters a Minotaur, opens the magic chest and returns
to the switch. Resuming by the switch preserves the card. The trials
with a jump or dodge and a second cast end on the room side.
[Fight and magic chest](../evidence/gow1-athens-minotaur-lure-c762.json).

In PCSX2, the second original Minotaur shatters and a replacement appears
near the gate. Resuming during the Circle finisher ends with Kratos
standing and his health restored. The gate is closed in the final
capture.
[Replacement Minotaur and finisher](../evidence/gow1-athens-replacement-c764.json).

In PCSX2, petrifying the replacement on the switch keeps the gate open
as Kratos crosses. Two paths reach the health chest beyond it. The
control with the same movement and no spell stays on the room side of
the closed gate.
A fresh process resumes beside the chest and preserves the card.
PCSX2 reaches the C754 archway and exits to the street. State and
timing equivalence remain in validation.
[PCSX2 crossing](../evidence/gow1-athens-reference-crossing-c766.json).

Both runtimes resume at the archway and reach the colonnade with the
same input. The neutral controls stay at the archway. Both reach the
archers beyond the debris. The health meter ends at 100 in Reloaded
and 93 in PCSX2, which records 98 with L1. Both reach the first Gorgon
through the street with 94 health. Attack timing and the next save
remain in validation.
[Athens street in both runtimes](../evidence/gow1-athens-paired-street-c767.json).

On the Reloaded continuation, alternating the stick breaks petrification.
Neutral input leads to the death screen. PCSX2 resumes as the previous
attack finishes and orbs appear. Both reach the same arched
door by adjusted paths. With the same follow-up input at the door, PCSX2
enters the building. Adding the escape gesture in Reloaded preserves
the capture before the gesture and keeps Kratos alive on the steps.
Crossing in Reloaded and the next save remain open.
[Petrification and arched door](../evidence/gow1-athens-gorgon-recovery-c771.json).

The same backward roll and movement return both runtimes to the street.
Neutral input keeps both views on the doorway. Adjusted routes bring both to
the armored Minotaurs beyond the bend. Fresh processes resume combat
with the same retreat and guard sequence. The Gorgon remains present in
Reloaded and the next in-game save still needs validation.
[Armored Minotaurs](../evidence/gow1-athens-armored-minotaurs-c773.json).

Medusa’s Gaze against a Gorgon opens the immunity notice in both runtimes.
Retreat input keeps the notice visible. Adding Cross closes it and restores
movement. Both advance until the roadblock comes into view. PCSX2 breaks
the planks, descends and resumes there in a fresh process. In the first
Reloaded attempt, petrification precedes death near the roadblock.
[Medusa notice and roadblock](../evidence/gow1-athens-immunity-roadblock-c775.json).

From the same Reloaded checkpoint, alternating the analog stick breaks
petrification. In another pair, adding strikes is the only input change.
The planks give way, and a fresh process goes through the opening and
descends to the lower area observed in PCSX2. The reference repeats the
start of the break up to a checkpoint before the descent, with three captures
matching the previous replay.
[Breaking and passing the roadblock](../evidence/gow1-athens-roadblock-crossing-c776.json).

From the open-roadblock checkpoint, two Cross presses take Reloaded to
the first rope. The same movement without the jumps reaches the lower area.
In fresh processes, Cross dismisses the tutorial and Circle starts the
swing. Adding direction and a second Cross press during the jump takes
Kratos to the second rope. Reloaded resumes on that rope, lands on the street
beyond it and reopens after landing. The replay proceeds to the road in front
of the stairs.
[Rope crossing](../evidence/gow1-athens-rope-crossing-c777.json).

In PCSX2, retreating and moving sideways reaches the right end of the
roadblock. With the same movement, only the added strikes break the
planks. Two Cross presses grab the first rope, and the variant without
jumps descends to the lower area. From the first rope, the same swing,
jump, landing and stair inputs take both runtimes to Athens Town Square
and the first Cyclops.
[Athens Town Square](../evidence/gow1-athens-town-square-c778.json).
Both runtimes show the Circle prompt above the Cyclops and resume combat
in fresh processes.
[Cyclops fight](../evidence/gow1-athens-cyclops-c781.json).
A longer sequence reaches the wave with two Cyclopes. Both runtimes reopen
that wave in fresh processes.
[Two-Cyclops wave](../evidence/gow1-athens-cyclops-wave-c782.json).
Both clear the wave, cross the square exit and resume through the corridor
to the mural room. Both climb its stairs and reach the first exterior
balcony.
[Square exit](../evidence/gow1-athens-square-exit-c783.json).
Both reach the lower courtyard in the jump attempts and climb the ladder
back to the starting balcony. The checkpoints preserve the card and
reopen for further attempts. [Balcony return](../evidence/gow1-athens-balcony-recovery-c787.json).
Matching inputs take both runtimes across the gap and up the stairs to the
*Athens Town Square* save. Each runtime writes to a card copy. Cross-loading
from the menu returns to the save point in fresh processes.
[Athens Town Square save](../evidence/gow1-athens-balcony-save-c789.json).
Both resume at the balcony, descend into the square and obtain the key.
A separate path to the hatch reproduces the locked message before the
pickup in both runtimes. [Athens key and hatch](../evidence/gow1-athens-square-key-c790.json).
Returning with the key takes both runtimes to the shielded guards in the
mural room. The same attacks produce different health and hit counters,
and the retained states preserve the fight in progress.
[Mural-room guards](../evidence/gow1-athens-mural-shields-c793.json).
With the key collected, both runtimes climb to the Gorgons and reach the
archer balcony. The same two jumps cross the gap. The stick-only
controls fall into the lower courtyard. The retained checkpoints
preserve positions on both sides of the gap.
[Crossing with the key](../evidence/gow1-athens-key-balcony-crossing-c794.json).
In both runtimes, R2 at the hatch brings up the key confirmation.
Accepting releases the lock. Approaching the handle and tapping R2
opens the lid. The same descent inputs reach the lower gate, with
checkpoints retained.
[Athens hatch](../evidence/gow1-athens-key-hatch-c796.json).
In the tunnel, both runtimes raise the gates with R2, reproduce the
closed-gate controls, and reach the next staircase. Each writes
*Tunnel Passage* on a card copy and loads the other runtime's save
through the title menu, returning to the same save point.
[Athens tunnel](../evidence/gow1-athens-tunnel-passage-c797.json).
Reloaded and PCSX2 climb the stairs to *Rooftops of Athens* and ascend
the ivy-covered wall. Cross dismisses the tutorial in both runtimes.
Matching stick input and two Cross presses clear the gap and leave
Kratos holding the ivy on the opposite wall. The checkpoints preserve
both sides of the jump. [Athens rooftops](../evidence/gow1-athens-rooftops-c799.json).
From the opposite ivy, both runtimes climb and jump back to the right-side
wall. Two Cross presses reach higher than the single-press control.
A fresh process in each runtime resumes from that point and climbs up
the ivy. [Second rooftop wall jump](../evidence/gow1-athens-second-wall-jump-c802.json).
From the upper right-side ivy, two Cross presses take Kratos to
the rooftop with the chests in both runtimes. With matching stick input
and one press, Kratos ends up holding the ivy below the platform. Each
runtime reloads the rooftop checkpoint in a fresh process and walks
through the doorway into the room.
[Crossing to the rooftop chests](../evidence/gow1-athens-upper-landing-c804.json).
In the rooftop room, matching inputs trigger the enemy introduction,
return control, and land hits in both runtimes. The final C806 captures
show the barrier. In C810, dodges bring Kratos closer to the chest while
combat continues in the sampled captures. The saved states record
different health values. In C811, both C810 states reopen and new
approaches reach the closed chest. Clearing the fight and reaching the
next save remain open.
[Fight entry](../evidence/gow1-athens-rooftop-encounter-c806.json) ·
[Chest approach](../evidence/gow1-athens-rooftop-fight-c810.json) ·
[Resume beside the chest](../evidence/gow1-athens-rooftop-chest-c811.json).
On the outside landing, both runtimes resume the C804 states and open the
health and magic chests with matching movement and sustained R2 presses.
The retained states record 100 health before entering the room.
[Supplies on the landing](../evidence/gow1-athens-rooftop-supplies-c812.json).
After replenishment, both runtimes reopen, pass the cinematic, and use
Poseidon's Rage in the encounter. The final captures show the fight
underway. The checkpoints record 82 health in Reloaded and 100 in PCSX2.
[Fight after replenishment](../evidence/gow1-athens-recharged-fight-c813.json).
From the combat checkpoints, Reloaded leaves the corner by the barrier
and reaches the foot of the wooden stairs. The ascent inputs take Kratos
onto the stairs in PCSX2. In Reloaded, the same inputs start at a
different position and Kratos returns to the foot after the jump.
[Rooftop room stairs](../evidence/gow1-athens-wraith-grabs-c814.json).
On the next replay, Reloaded goes around the foot of the stairs and
climbs. Both runtimes reach the upper wooden landing and continue to
the opening by the torch. Both continuation points are retained.
[Upper landing](../evidence/gow1-athens-stair-landing-c815.json).
Both runtimes cross between pillars, climb onto the bridge and enter the
save room. Each runtime writes *Treasure Room* to its own card copy and
loads the other runtime's save through the menu in a fresh process. Both
return to the same save point and preserve the card hashes.
[Pillar transfer](../evidence/gow1-athens-second-pillar-c879.json) ·
[Bridge and road](../evidence/gow1-athens-east-road-c882.json) ·
[PCSX2 → Reloaded](../evidence/gow1-athens-treasure-room-save-c884.json) ·
[Reloaded → PCSX2](../evidence/gow1-athens-treasure-room-reciprocal-c886.json).

At *Treasure Room*, both replays use the same card authored by Reloaded.
Each runtime reaches the ladder, climbs through the hatch and steps onto
the roof. In fresh runs, both return to the foot of the ladder. The
checkpoints preserve the test card.
[Ascent](../evidence/gow1-athens-treasure-ladder-c898.json) ·
[Descent](../evidence/gow1-athens-treasure-roof-return-c899.json).
On the way back across the floor, Reloaded crosses the entrance and stops
outside. PCSX2 stops beside the vases inside the room.
[Treasure Room entrance](../evidence/gow1-athens-treasure-room-entrance-c900.json).
PCSX2 then breaks the vases and also exits. Both runtimes climb the
archers’ bridge. PCSX2 continues to the courtyard with the card intact.
[Archers’ bridge](../evidence/gow1-athens-archers-bridge-c901.json).
Reloaded also reaches the courtyard. Both runtimes grip and release the
first ballista with the same R2 sequence and preserve the memory cards.
[Ballista interaction](../evidence/gow1-athens-ballista-grip-c902.json).
Both also push the ballista across the courtyard to the corridor entrance
with the same inputs.
[Ballista transport](../evidence/gow1-athens-ballista-transport-c903.json).
The cart goes through the doorway in both runtimes. The tutorial appears
and the R2 and Cross sequence sends the ballista down the ramp.
[Ramp kick](../evidence/gow1-athens-ballista-corridor-c904.json).
Both then walk through the right-hand opening to the rotation chamber.
[Rotation chamber](../evidence/gow1-athens-rotation-chamber-c905.json).
From the corridor entrance, both hold R2 and push the ballista down the
ramp. The turn attempt ends against the wall, still in the corridor.
[Transport to the corner](../evidence/gow1-athens-ballista-corner-c912.json).
The same backing and alignment inputs center the cart in front of the
opening in both runtimes. The cart is still on the corridor side.
[Landing alignment](../evidence/gow1-athens-ballista-central-landing-c913.json).
A short pull back and a longer lateral input move the cart across the
threshold. Both retain checkpoints on the chamber side of the entrance.
[Doorway crossing](../evidence/gow1-athens-ballista-doorway-c914.json).
The interior view confirms the ballista in the rotation chamber in both
runtimes. New checkpoints stop by the left wall, short of the plate.
[Ballista inside the chamber](../evidence/gow1-athens-ballista-chamber-c916.json).
The same lateral and forward inputs put the ballista base on the plate in
both runtimes. It stays on the disk after the cart is released.
[Ballista on the plate](../evidence/gow1-athens-ballista-on-plate-c917.json).
Both runtimes retreat before the enemy charge and end with combat still
active. In separate replays from the handles, both jump into the side
chamber and show the R2 prompt with their starting health preserved.
Lever actuation and platform rotation remain under validation.
[Side chamber](../evidence/gow1-athens-helmet-side-room-c908.json) ·
[Chamber interaction](../evidence/gow1-athens-helmet-lever-probes-c910.json).
The samples with the ballista on the plate do not show the door opening.
In a separate resume at the handle with the plate empty, both runtimes
open the door, show Poseidon's Rage, and finish in active combat with
their test cards intact.
[Combat by the plate](../evidence/gow1-athens-helmet-wave-c920.json).
At the Treasure Room entrance, both runtimes open the chest while it is
green and retain checkpoints with 100 health for the next attempt.
[Health refill](../evidence/gow1-athens-treasure-refill-c921.json).
Replays from those checkpoints cross the archers' bridge and reach the
first ballista with 100 health in Reloaded and 98 in PCSX2.
[Return to the courtyard](../evidence/gow1-athens-refilled-bridge-c922.json).
Both retain those health values while pushing the ballista through the
doorway, displaying the Kick instruction, and sending it down the ramp.
[Ballista in the corridor](../evidence/gow1-athens-refilled-ramp-c923.json).
Both retain their health and cards on returning to the rotation chamber.
Reloaded stops in the center aisle and PCSX2 by the handle.
[Chamber entry](../evidence/gow1-athens-refilled-chamber-c924.json).
Both open the door, show Poseidon's Rage, and remain in combat after
resuming. The final states retain 76 health in Reloaded and 89 in PCSX2.
[Combat continuation](../evidence/gow1-athens-refilled-combat-c925.json).
After two new matched combat sequences, the final samples show a clear area
around Kratos. Both cards are preserved.
[Rotation chamber combat](../evidence/gow1-athens-legionnaire-waves-c926.json).
Both reach the open doorway after combat. Reloaded enters and displays the
R2 prompt while passing near the lever.
[Return to the doorway](../evidence/gow1-athens-post-combat-door-c927.json).
Both runs reach the interior of the side room. The lever retains its prior
position in the samples of the R2 probe.
[Inside the side room](../evidence/gow1-athens-side-room-switch-c928.json).
R2 on approach turns the empty plate and lowers the ladder in Reloaded.
In the same test, PCSX2 finishes beside the lever, which stays in its
initial position in the samples. [First turn](../evidence/gow1-athens-empty-turntable-c929.json).
The alignment between the tracks in C930 lets PCSX2 turn the empty plate
and lower the ladder. Both runtimes preserve the lowered ladder in their
checkpoints. [Reference turn](../evidence/gow1-athens-turntable-reference-c930.json).
The second activation turns the empty plate back and retracts the ladder
in both runs. [Plate return](../evidence/gow1-athens-turntable-reset-c931.json).
Both runtimes then recover the ballista from the corridor and bring it
to the edge of the plate with the same inputs.
[Corridor return](../evidence/gow1-athens-return-to-ramp-c932.json) ·
[Transport](../evidence/gow1-athens-ballista-return-c933.json) ·
[Plate approach](../evidence/gow1-athens-ballista-near-reset-disc-c934.json).
Both move the ballista farther onto the ring and return to the lever.
The lever stays at rest in the samples from that approach.
[Lever approach](../evidence/gow1-athens-loaded-disc-lever-approach-c935.json).
The entrance-side approach activates the lever in both runtimes. The
ballista changes orientation on the plate and the ladder descends.
[First turn with the ballista](../evidence/gow1-athens-first-loaded-turn-c937.json).
Both runtimes park the ballista in the hall and return to the lever.
Activating it turns the empty plate back and retracts the ladder.
[Ballista removal](../evidence/gow1-athens-ballista-off-disc-c939.json) ·
[Plate return](../evidence/gow1-athens-empty-disc-with-cart-parked-c940.json).
Both runs activate the lever again with the ballista by the plate.
In Reloaded, the bolt now points along the hall. In PCSX2, it remains
transverse with this placement.
[Ballista reload](../evidence/gow1-athens-ballista-reloaded-c941.json) ·
[Second turn](../evidence/gow1-athens-second-loaded-turn-c942.json).
Reloaded aligns the ballista and opens the reinforced door with a shot.
In PCSX2, the adjusted placement and front-side approach turn
the ballista to face along the hall.
[Door and placement](../evidence/gow1-athens-reloaded-door-and-reference-seat-c944.json) ·
[Turn after reseating](../evidence/gow1-athens-reference-turn-after-reseat-c945.json).
PCSX2 aligns the ballista and opens the same door. Both cross the arch
and preserve continuation states inside the passage.
[Door opening in both runs](../evidence/gow1-athens-ballista-door-both-runtimes-c946.json) ·
[Crossing](../evidence/gow1-athens-paired-arch-crossing-c947.json).
Both continue along the corridor, reach the reflective floor, open the
mural inscription, and trigger the Zeus cutscene. Both acquire Zeus's Fury
and reach the tutorial. The checkpoints retain 80 health in Reloaded and
90 in PCSX2.
[Corridor](../evidence/gow1-athens-inner-corridors-c948.json) ·
[Mural](../evidence/gow1-athens-zeus-mural-c949.json) ·
[Cutscene](../evidence/gow1-athens-zeus-scene-c950.json) ·
[Magic and tutorial](../evidence/gow1-athens-zeus-fury-award-c951.json).
After the cutscene, shortening the vertical input through the camera change
lets both cross the doorway and reach the aim tutorial outside.
[End of cutscene and control](../evidence/gow1-athens-zeus-door-control-c954.json) ·
[Crossing and aim](../evidence/gow1-athens-zeus-aim-tutorial-c956.json).
After confirming the tutorial with Cross, both aim with L2 and fire with
Square. The bolt appears and the blue meter shortens in both replays.
The checkpoints are after the cast, with the hit counter at zero.
[Tutorial control](../evidence/gow1-athens-zeus-aim-confirm-c957.json) ·
[Cast and magic meter](../evidence/gow1-athens-zeus-first-cast-c958.json).
Both runtimes record the return from the courtyard to the ballista hall
through the side passage. Jumping the rubble ahead brings both to the
bridge with the combat prompt and rooftop archers visible.
[Courtyard and corridor](../evidence/gow1-athens-zeus-exterior-c959.json) ·
[Return to the hall](../evidence/gow1-athens-ballista-hall-return-c961.json) ·
[Bridge entrance](../evidence/gow1-athens-zeus-archer-bridge-c962.json).
Both runs hit the archers. The first series ends at six hits in Reloaded
and two in PCSX2. With further casts, the cutscene shows the barrier open
and returns to the bridge in both runtimes. The checkpoints precede
traversal through the open doorway.
[Hit comparison](../evidence/gow1-athens-rooftop-archer-hits-c963.json) ·
[Open doorway](../evidence/gow1-athens-archer-gate-cleared-c965.json).
Back in the courtyard, both cross the rubble. PCSX2 enters the Zeus room
on the first schedule. Reloaded enters after aligning stick input with
the center of the doorway. The passage opened in the cutscene is to its right.
[Courtyard return](../evidence/gow1-athens-archer-bridge-return-c966.json) ·
[Doorway traversal](../evidence/gow1-athens-courtyard-door-c968.json).
Both runners reach the doorway shown in the cutscene via the right side
of the courtyard. Both then cross the threshold and keep checkpoints inside.
[Cleared gate](../evidence/gow1-athens-cleared-gate-c970.json) ·
[Corridor](../evidence/gow1-athens-cleared-passage-c971.json).
At the other end of the bridge, both save at *Treasure Room* and resume
from the title menu using the test card written by the other runtime.
[Save and cross-load](../evidence/gow1-athens-post-archer-save-c977.json).
From those two loads, the same inputs take both runtimes through the
opening, up the ladder and into rooftop combat. Both test cards and both
rooftop checkpoints are preserved.
[Treasure Room exit](../evidence/gow1-athens-treasury-exit-c981.json).
With the direct jump, Reloaded takes a hit near the edge and falls, and
PCSX2 lands on the second roof. Guarding first and jumping later takes
both runtimes to the second roof. The same attacks break the barrier,
and each runtime retains a checkpoint.
[Second roof](../evidence/gow1-athens-next-roof-c983.json).
On the same third-roof jump, PCSX2 lands and Reloaded grabs the ledge.
The next input completes the climb, and both preserve checkpoints with
the Minotaur active and their cards intact.
[Third roof](../evidence/gow1-athens-third-roof-c987.json).
Both runtimes show `+15 Crushed!` after shattering a petrified Minotaur.
Reloaded reaches this point on a replay with a longer spell cast and
an adjusted position. The rooftop encounter is still in validation.
[Petrification](../evidence/gow1-athens-minotaur-shatter-c988.json).
Different input sequences break the stone barrier and expose the vine
wall in both runtimes. The tested jumps from the opening end in falls.
Both retained checkpoints are before the jump.
[Stone barrier](../evidence/gow1-athens-stone-barrier-c989.json).
A double jump with two Cross presses 30 frames apart takes both to the
ledge on the vine wall. On resume, forward movement and Cross take them
onto the opposite roof. Both head toward the blue chest and staircase.
[Opposite roof](../evidence/gow1-athens-opposite-roof-c990.json).
Both open the blue chest and refill their magic. The same inputs take
them up the ramp to the R2 prompt at the bridge. The checkpoints are by
the broken column, with interaction and crossing still pending.
[Drawbridge](../evidence/gow1-athens-drawbridge-approach-c991.json).
On resume, R2 triggers the guard scene. After the dialogue, both cast
Zeus’s Fury using the same inputs. The door opens and the bridge starts
lowering. The crossing remains open. [Guard](../evidence/gow1-athens-drawbridge-guard-c992.json).
The bridge then finishes lowering in both runtimes. Forward movement
crosses it to the lever and ends at the entrance. The lateral adjustment
and double jump take both into the two-chest hall, with both cards intact.
[Crossing](../evidence/gow1-athens-drawbridge-crossing-c993.json).
The same inputs take both into the next corridor. Enemies attack in
PCSX2. Reloaded reaches the water with unchanged health and no enemies
in the sampled images. Encounter parity remains open.
[Corridor](../evidence/gow1-athens-corridor-encounter-c994.json).
C995 repeats the inputs in one 1,512-frame run. Reloaded matches the
segmented run's final state and three shared captures. PCSX2 still
shows combat and ends at 64 health.
[Continuous replay](../evidence/gow1-athens-corridor-continuous-c995.json).
C996 starts during bridge lowering and runs for 2,760 frames in one
process per runtime. Reloaded repeats the water-room snapshot. Attacks
continue in PCSX2, which ends at 63 health. The cause remains open.
[Replay from the bridge](../evidence/gow1-athens-bridge-to-corridor-c996.json).
In C997, the earlier turn and subsequent advance take both runtimes
into combat. Reloaded still shows the encounter with only the initial
lateral lead-in removed. Both cast Poseidon’s Rage and the fight remains open.
[Earlier turn](../evidence/gow1-athens-corridor-encounter-route-c997.json).
From the combat checkpoints, the same dodge, jump, and advance inputs
take both runtimes into the flooded room. PCSX2 shows pursuit in the
water. In the lateral sequence Reloaded returns to the corridor entrance
and PCSX2 stays in the water. Encounter completion and the next save remain open.
[Flooded room](../evidence/gow1-athens-water-room-c998.json).
A control reduces the first rightward hold on the C995 route from 277 to
90 frames. The position changes, and the captures still show the encounter
difference. Reloaded reaches the water. PCSX2 remains under attack in the corridor.
[Turn duration](../evidence/gow1-athens-right-turn-duration-c999.json).
Adding 214 frames of forward input after the short turn takes Reloaded
along the left wall to the brazier and then to the water. PCSX2 shows
attacks in the corridor. Both end at 58 health with different combat states.
[Advance after the turn](../evidence/gow1-athens-post-turn-advance-c1001.json).
Starting the turn at relative frame 241 keeps its 90-frame duration and
overlaps the initial forward hold by 35 frames. Both reach the water.
PCSX2 shows attacks and pursuit on the way there.
[Turn onset](../evidence/gow1-athens-turn-onset-c1002.json).

After the Oracle scene, Reloaded and PCSX2 cross the beam, reach the
platform, and save at *Return to Town Square* on separate card copies.
Each loads the other runtime's save from the menu and returns to the save point.
[Platform](../evidence/gow1-athens-save-platform-c1030.json) ·
[Save and cross-load](../evidence/gow1-athens-return-to-town-square-save-c1031.json).

On the passage above the stairs, both regain control after the grab with
the same horizontal left-stick alternation. The test retains in-combat
checkpoints and intact cards.
[Grab escape](../evidence/gow1-athens-upper-stair-grab-c1039.json).

Both follow the same route past the torch and up the second staircase to
the Temple of the Oracle entrance. Both captures show the green chest.
Resuming onto the platform displays the temple title in both runtimes.
[Staircase](../evidence/gow1-athens-temple-approach-c1040.json) ·
[Platform](../evidence/gow1-athens-temple-entrance-c1041.json).

From the checkpoints beside the chest, both cross the bridge, pass the
statues, and trigger the courtyard cinematic. The cards stay intact,
with 21 health in Reloaded and 28 in PCSX2.
[Bridge and courtyard](../evidence/gow1-athens-temple-bridge-c1043.json).

The courtyard checkpoints reopen in both runtimes and the harpy fight
begins. The HUD records starting magic of 19 in Reloaded and 85 in
PCSX2. Both finish the last replay with 19 magic, health at 17 and 38,
and enemies still active.
[Courtyard fight](../evidence/gow1-athens-temple-courtyard-c1044.json).

Starting with equal magic reserves, both encounter the Gorgon.
The sequence reproduces petrification, death and a return to combat
through the menu. Alternating the stick after the sampled petrified
frame also ends in death. The pre-gaze states are preserved.
[Petrification and restart](../evidence/gow1-athens-temple-gorgon-c1045.json).

Starting the horizontal alternation 104 frames earlier frees Kratos
in both runtimes. The two following sequences use matching inputs and
reach the post-fight cinematic with cards intact.
[Escape and combat exit](../evidence/gow1-athens-temple-gaze-timing-c1046.json).

Reloaded and PCSX2 resume the gravedigger scene and return to the
courtyard. Both go around the wall, climb the stairs and reach the
save light. R2 and Cross open the memory card file list in both.
[Stairs](../evidence/gow1-athens-temple-stair-base-c1047.json) · [Save menu](../evidence/gow1-athens-temple-save-menu-c1048.json).

Each runtime writes *Temple of the Oracle* to the first file on its
card copy. In fresh processes, both load the other runtime’s save
through the menu and return to the temple light.
[Save and cross-load](../evidence/gow1-athens-temple-save-roundtrip-c1049.json).

Starting from the cross-loaded saves, matching inputs take both
through the portico and interior stairs to the Harpy Hall introduction.
Both resume control, cross the pool and reach the platform during combat.
Both follow their own routes to bring the statues to the main floor and
preserve the cards. The right statue stays at the opening. The left shield
positions match across runtimes within 0.00055 game unit. Both lift
the gate beside the entrance, climb the stairs and balance on the first
rafter. The placement tests record the right entry in both runtimes.
The frontal push also triggers the left sensor and preserves the right
event. Both pass the gate and retain checkpoints on the stairs. From
those stair checkpoints, both reach the first junction at beam height
with their stair checkpoint health intact. From the junction, matching
diagonal input takes both onto the transverse beam with health intact
through the turn. In longer attempts, both end up hanging or fall to
the floor. The centered controls with and without L1 finish with
65 health in Reloaded and 91 in PCSX2, down from 70 and 92.
In new resumes, both return to the center of the beam from opposite
edges and reach the second junction. Attempting the right turn into
the broken span leaves both hanging. With the leftward input, the
final positions lie more than 140 game units beyond the junction
along X. Reloaded finishes on the beam. The retained PCSX2 capture at
frame 22,144 shows Kratos on the floor. In later resumes, both retain
new checkpoints on the beam. In PCSX2, two jumps from the second
junction preserve health and allow progress to resume. The reference
retains a farther checkpoint on the beam and reaches a side platform in
a separate attempt. Reloaded resumes from a different checkpoint and
takes damage and drops. The refreshed Reloaded profile repeats the same
42-frame jump as the previous runner with identical state and captures.
In a later replay, Kratos settles on a lower ledge.
After sealing both openings, the same attack sequence changes the right
destruction field in Reloaded and PCSX2. Both later resumes reach the
first junction with their health intact. Walking on the crossbeam incurs
damage in both. An early jump leaves Kratos hanging less than 0.003 game
unit apart. In the next resume, Reloaded regains support at Y 992.006
and moves 113.31 game units west with health intact. PCSX2 retains two
additional checkpoints in separate branches, on the side platform and on
the beam. Both runtimes later cross the hall and write *The Path to the
Oracle* on the balcony. Each loads the other’s card in a fresh process
and returns to the balcony. [C1149](../evidence/gow1-athens-balcony-roundtrip-c1149.json).
In C1153, both leave the balcony, cross the guarded corridor, climb
the stairs and reach the garden entrance. Each runtime preserves
its arrival checkpoint and the input card. [C1153](../evidence/gow1-athens-oracle-garden-c1153.json).
In C1155, both pass the garden cutscene and descend with the first statue
on the moving platform using the same inputs. The checkpoints preserve
the descent.
[C1155](../evidence/gow1-athens-oracle-lift-c1155.json).
In C1156, both double-jump back to the terrace and pull the second
statue. The checkpoints retain the first statue on the lift at the lower
landing and the second clear of its base. [C1156](../evidence/gow1-athens-oracle-second-statue-c1156.json).
In C1157, both stack the statues and start raising them on the lift with
the pieces aligned. The rescue remains open.
[C1157](../evidence/gow1-athens-oracle-statue-stack-c1157.json).
In C1158, both move the stack off the lift and pull the two statues
together on the courtyard floor with the cards intact.
[C1158](../evidence/gow1-athens-oracle-garden-floor-c1158.json).
In C1159, both park the stack at the fountain and reach the pavilion roof
via the lower roof. [C1159](../evidence/gow1-athens-oracle-pavilion-c1159.json).
The uninterrupted replay reaches the roof edge in both runtimes.
[C1160](../evidence/gow1-athens-oracle-pavilion-edge-c1160.json).
Both runtimes jump onto the stack and climb the vines to trigger the scene
before the rescue. [C1161](../evidence/gow1-athens-oracle-vine-climb-c1161.json).
The timed route crosses the first wheel and reaches the second wheel's edge
in both runtimes. [C1162](../evidence/gow1-athens-oracle-timed-first-wheel-c1162.json).
At the second wheel, the same jump reaches the next vines in Reloaded
and ends in a fall in PCSX2.
[C1163](../evidence/gow1-athens-oracle-second-wheel-c1163.json).
The difference appears in the 24-frame sample and recurs in a replay
with no intermediate restore.
[C1164](../evidence/gow1-athens-oracle-wheel-jump-onset-c1164.json).
C1165 confirms matching game-visible controller values in three early
samples. The fall occurs in both PCSX2 EE modes.
[C1165](../evidence/gow1-athens-oracle-wheel-input-ee-c1165.json).
With the jump at the same relative frame, both runtimes fall on the three
approach routes, including the edge position about 40 units lower.
[C1166](../evidence/gow1-athens-oracle-wheel-height-c1166.json).
Both runtimes cross the second wheel with different jump timings and
pass the wide wheel set. [C1167](../evidence/gow1-athens-oracle-wheel-crossings-c1167.json).
Both runtimes cross the spike platform and reach the wall opposite
the rope with 21 seconds in the final captures.
[C1168](../evidence/gow1-athens-oracle-rope-approach-c1168.json).
Both runtimes grab the first rope and land in front of the beams
with the same controller inputs.
[C1169](../evidence/gow1-athens-oracle-first-rope-c1169.json).
Both runtimes pass the round platform and reach the beam exit
with 1 second in the final captures.
[C1170](../evidence/gow1-athens-oracle-beams-c1170.json).
With the shorter climb and adjusted jump, both reach the stone
landing before the second rope. The final captures show 3 seconds.
[C1171](../evidence/gow1-athens-oracle-fast-rope-c1171.json).
A single jump brings Kratos near the second rope in both runtimes.
Retained states support a follow-up check for attachment.
[C1172](../evidence/gow1-athens-oracle-second-rope-c1172.json).
Both runtimes grab the second rope and reach the basin,
where the Oracle cutscene starts.
[C1173](../evidence/gow1-athens-oracle-rope-followup-c1173.json).
The cutscene ends at the timeout failure menu. Both runtimes
return to the vines on restart and cross the first wheel again
with more time remaining.
[C1174](../evidence/gow1-athens-oracle-timeout-retry-c1174.json).
On the fresh attempt, both clear the second wheel with an
immediate jump and the wide wheel set with two jumps after
waiting 42 frames. Final captures show 51 seconds.
[C1175](../evidence/gow1-athens-oracle-retry-wheels-c1175.json).
Reloaded resumes at the second-rope landing with 9 seconds in
the capture. In PCSX2, the jump closer to the wall clears the
spikes with 33 seconds and leaves a checkpoint on the next vines.
[C1176](../evidence/gow1-athens-oracle-retry-vines-c1176.json).
The fresh route completes the rescue in both runtimes. Both
reach the basin before time expires and trigger the Oracle dialogue.
[C1177](../evidence/gow1-athens-oracle-retry-rescue-c1177.json).
After the rescue cutscene, both resume in front of the door
opened by the Oracle.
[C1178](../evidence/gow1-athens-oracle-after-rescue-c1178.json).
Both cross the passage and reach the terrace entrance with
the next save point in view.
[C1179](../evidence/gow1-athens-oracle-exit-save-c1179.json).
On the terrace, each runtime writes *Suicide Bluff* to its own card copy.
Both load the other runtime’s save from the title menu in fresh processes
and return to the base of the marker.
[C1180](../evidence/gow1-athens-oracle-next-save-c1180.json).
From the two menu loads, the same inputs take Kratos across the
statue bridge and down the spiral stairs to the flooded floor at
the sewer entrance. Both final states are retained.
[C1182](../evidence/gow1-suicide-bluff-sewer-entry-c1182.json).
In *The Sewers of Athens*, both enter the corridor and reach the gate
with the same inputs. The first encounter costs five health points
in Reloaded and seven in PCSX2. Reloaded double-jumps onto the gallery
above the gate. PCSX2 reaches it after adjusting the approach.
[C1184](../evidence/gow1-sewers-upper-gallery-c1184.json).
Both pass through the arch and follow the lower channel to the second
climb. The resume with matching inputs begins at different heights.
Reloaded moves along the platform. In PCSX2, Kratos remains hanging
and reaches the same platform in a separate resume that includes Cross.
[C1188](../evidence/gow1-sewers-lower-reach-c1188.json).
From the platform, the first walk with matching inputs ends about 0.1
game units apart. In the Cyclops chamber, damage differs and each
runtime proceeds up a different ladder. The checkpoints preserve both
arrivals at the top and both cards.
[C1192](../evidence/gow1-sewer-cyclops-ladders-c1192.json).
Both checkpoints reopen. Across 292 frames with matching inputs,
the measured EE intervals total 1,436,675,040 cycles in each runtime.
Both return to the canal floor via separate routes. The Cyclops fight
and sewer exit remain open. [C1194](../evidence/gow1-sewer-cyclops-floor-c1194.json).
Matching inputs over 630 frames differ by one EE cycle. Health drops
from 17 to 1 in Reloaded and from 23 to 21 in PCSX2. In later
branches, Reloaded retries after dying and PCSX2 reaches the grate.
The sewer exit still needs validation. [C1195](../evidence/gow1-sewer-cyclops-retry-c1195.json).
PCSX2 crosses the grate with Cross and climbs into the exit shaft.
Reloaded resumes in the earlier canal beside the chests. The next
checkpoints preserve each position and both cards. [C1197](../evidence/gow1-sewer-grate-shaft-c1197.json).
PCSX2 finishes climbing the ladder and advances up the spiral
staircase. Reloaded advances beside the closed chest in the lower
canal. The lever and exterior are the next reference checks. [C1198](../evidence/gow1-sewer-spiral-staircase-c1198.json).
In the native continuation, the chest restores magic from 1 to 100.
Reloaded climbs the barrier, passes the waterfall, and preserves a canal
checkpoint before the second ladder with health 16 and magic 100. [C1205](../evidence/gow1-sewer-magic-upper-canal-c1205.json).
In separate continuations, Reloaded climbs the second ladder and crosses
the exit grate. Over 285 frames with matching controls and different
starting states, the canal positions go from 28.88 to 2.26 units apart.
At the grate, the sequence with a revised stick approach and jump timing
reaches the exit ladder corridor. [C1207](../evidence/gow1-sewer-exit-grate-c1207.json).
Reloaded and PCSX2 climb the shaft, pull the lever with R2 and emerge
at *The Road to Athens*. The 13 matched segments use the same relative
controls from the corridor beyond the grate.
[PCSX2 exit](../evidence/gow1-sewer-exterior-reference-c1200.json). [Reloaded exit](../evidence/gow1-sewer-exterior-native-c1211.json).
Reloaded and PCSX2 each write *Athens Battleground* at the overlook on
a separate card copy. Both runtimes load both cards from the title menu
in fresh processes and spawn at the save point. [PCSX2 card](../evidence/gow1-athens-battleground-save-c1202.json) · [Reloaded card](../evidence/gow1-athens-battleground-native-card-c1213.json).
With the same relative controls from the C1202 checkpoints, Reloaded
on Metal at 2× and PCSX2 in software at 1× cross the Athens exit.
Both terminal checkpoints are on the desert side. [C1217](../evidence/gow1-desert-gate-c1217.json).
The chest by the passage restores health in its green phase and magic in
its blue phase in both runtimes. The replays retain the full-magic
checkpoints before Athena. [C1225](../evidence/gow1-desert-gate-supply-c1225.json).
Both runtimes resume the Athena cutscene and return control in the
desert. With the same inputs they reach the first Siren introduction
on the temple steps. Each retains an encounter checkpoint.
[C1218](../evidence/gow1-desert-siren-c1218.json).
In combat, the same input opens the chest and restores magic in both
runtimes. The first spell registers 13 hits in each. With the same
follow-up inputs, Reloaded records 26 and PCSX2 records 19. The
checkpoints preserve the fight. [C1219](../evidence/gow1-desert-siren-combat-c1219.json).
Both runtimes reopen combat and defeat the first Siren with Circle.
The captures show the soul release and the checkpoints preserve
the scene. Two Sirens and temple access remain.
[C1220](../evidence/gow1-desert-siren-first-soul-c1220.json).
After the first soul, both return to player control and reach the next
Siren. The first hit moves the observed actor field from 10,000 to 9,994
in both. The captures show the Siren and a Minotaur in the ambush.
[C1221](../evidence/gow1-desert-second-siren-ambush-c1221.json).
C1223 checks the in-game retry after defeat in both runtimes. Both return
to the temple steps with 25 health, refill magic from 1 to 100 and reach
the ruins with the same inputs. Returning to the fight remains open.
[C1223](../evidence/gow1-desert-siren-restart-c1223.json).
Using magic from the gate, both return from the Athena scene and defeat
the first Siren while leaving the temple chest closed. Each retains a
checkpoint at the soul release. [C1227](../evidence/gow1-desert-siren-sealed-chest-c1227.json).
From the first soul, both return to the temple chest and refill magic from
0 to 100 with R2 in the blue phase. A separate replay from the same Reloaded
checkpoint verifies the green phase, with 100 health and zero magic. The
cards remain intact. [C1228](../evidence/gow1-desert-temple-refill-c1228.json).
After refilling, both reach the second ambush with the same inputs. The
combat paths follow each runtime's Siren. Both finish with Circle and retain
a checkpoint at the release of the second soul.
[C1229](../evidence/gow1-desert-second-soul-c1229.json).
Both display the final Siren prompt and return to player control. The same
inputs move Kratos in both runtimes while preserving health and cards.
[C1230](../evidence/gow1-desert-final-siren-start-c1230.json).
Restarting after defeat restores health and magic. The next victory
shows the two-Siren prompt in both runtimes. The route that retains
both souls has checkpoints near the final Siren.
[C1231](../evidence/gow1-desert-restart-counter-c1231.json).
The grouped C1233 inputs reproduce all three native cutpoints byte for
byte. Combat diverges in the third PCSX2 block. Adjusted inputs reach the
two-Siren prompt.
[C1233](../evidence/gow1-desert-compact-recovery-c1233.json).
On the resumed route, both release the second and third souls and see
the path reveal prompt. The same entry controls take Reloaded and PCSX2
to the same inner temple room. The isolated cards retain their hashes.
[C1234](../evidence/gow1-desert-recovered-last-siren-c1234.json).
At the temple save point, each runtime writes *Desert of Lost Souls* to
a separate card copy. Each loads the card written by the other through
the main menu and returns to the save point. Loading leaves both written
card hashes unchanged.
[C1237](../evidence/gow1-desert-temple-card-roundtrip-c1237.json).
From the temple card exchange, matching inputs take both runtimes to
the conveyor, move the block and break the grab. PCSX2 reaches the
alcove first. After the next segment, the positions by the chest are
less than 0.001 units apart. The retained checkpoints precede the refill attempt.
[C1241](../evidence/gow1-desert-temple-conveyor-c1241.json).

In C1248, matching inputs take both runtimes from the alcove back to
the conveyor floor. The block descends and moves in Reloaded. The sampled
block position stays in the alcove in PCSX2. Both continuation states
are retained. The refill and ascent to the ledge remain in validation.
[C1248](../evidence/gow1-desert-temple-conveyor-return-c1248.json).

In C1254, the same replay reaches the conveyor roller in both runtimes.
Dodging preserves health, and the neutral-input control confirms that
the conveyor remains active. The checkpoints precede moving the block.
[C1254](../evidence/gow1-desert-temple-roller-control-c1254.json).

In C1266, both runtimes open the gate and pull the block onto the conveyor.
The two block positions after the first pull are 0.081 units apart.
The 210-frame push reproduces position, HUD and image within each runtime.
The serialized PCSX2 state differs between repeats. Ascent to the ledge
remains open.
[C1266](../evidence/gow1-desert-temple-block-push-c1266.json).

In C1267, matching inputs bring both replays to within about 0.001 units
at the foot of the ledge. Both return to the floor after the double jump.
The C1266 checkpoints retain the earlier block position for the ascent.
[C1267](../evidence/gow1-desert-temple-ledge-control-c1267.json).

In C1279, both replays pass behind the block in 119 frames with matching
inputs and finish less than 0.001 units apart. Both return to the front
with the block in its initial position. Two pulls move it about 81 units
back along the Z axis. After going around the block, both pass through
the gate and reach the chest. Refilling during combat and reaching the
upper ledge remain open. [C1279](../evidence/gow1-desert-temple-gate-reentry-c1279.json).

[Right sensor](../evidence/gow1-athens-harpy-sensors-c1104.json) · [Frontal placement](../evidence/gow1-athens-harpy-frontal-seat-c1107.json).
[Junction checkpoints](../evidence/gow1-athens-rafters-sealed-route-c1109.json) · [Turn and controls](../evidence/gow1-athens-rafter-turn-c1110.json).
[Second junction](../evidence/gow1-athens-transverse-beam-c1111.json) · [Beam resumes](../evidence/gow1-athens-rafter-advances-c1112.json).
[West beam and side platform](../evidence/gow1-athens-rafter-west-span-c1113.json).
[Refreshed profile and lower ledge](../evidence/gow1-athens-harpy-west-c1117.json).
[Combat after sealing both openings](../evidence/gow1-athens-harpy-sealed-combat-c1118.json).
[Rafter resumes after combat](../evidence/gow1-athens-post-combat-rafters-c1119.json).
[West crossbeam advance](../evidence/gow1-athens-west-rafter-turn-c1120.json).
[Side platform and beam resume](../evidence/gow1-athens-rafter-corridor-c1121.json).
[Hall entrance](../evidence/gow1-athens-temple-interior-c1050.json) · [Pool crossing](../evidence/gow1-athens-harpy-hall-pool-c1051.json) · [Altar steps](../evidence/gow1-athens-harpy-hall-altar-c1052.json) · [Right statue](../evidence/gow1-athens-harpy-hall-centered-push-c1086.json) · [Left statue descent](../evidence/gow1-athens-harpy-hall-left-statue-grip-c1088.json) · [Alignment](../evidence/gow1-athens-harpy-hall-left-contact-c1091.json) · [Gate passage](../evidence/gow1-athens-harpy-hall-gate-lift-c1093.json) · [First rafter](../evidence/gow1-athens-rafters-entry-c1094.json).

Both also lift the side door and trigger the first wave. Combat remains
under validation, with checkpoints at the door opening.
[Door and combat](../evidence/gow1-athens-helmet-door-encounter-c907.json).

In GoW II, Fire of Olympus slot 6 leads to the first fight in Typhon's
Cavern. Reloaded and PCSX2 complete the climb and swing. Analog stick input
ends petrification in the resumed tests.
[C208](../evidence/gow2-typhon-gorgon-entry.json). PCSX2 clears the room
using checkpoint restores, opens the passage, and writes slot 7 at Typhon's
Cavernous Prison. Both runtimes load that save from the menu in fresh
processes and return to the altar. A Reloaded write on that first arrival remains open.
[C216](../evidence/gow2-typhon-slot7-reference-save.json).
From the slot-7 menu, both runtimes reproduce the fall in the first gust and
the return to the passage with the recovery sequence. A separate Reloaded
replay reaches the second shelter and survives the gust. [C244](../evidence/gow2-typhon-ledges.json).
Reloaded crosses the last walkway and reaches the wide platform in a
continuous replay from the slot-7 menu. PCSX2 reaches the same platform using
checkpoint restores. Both runtimes lower the stone bridge and acquire
Typhon's Bane with the same relative controls on the ascent. The Reloaded
firing run reaches the base of the ramp on the way back. [C247](../evidence/gow2-typhon-platform.json) · [C250–C251](../evidence/gow2-typhon-platform-bridge.json) · [C253–C256](../evidence/gow2-typhon-bane.json).
After firing and descending in PCSX2, the same relative inputs bring both
runtimes to the guard encounter. The first combat trial has different
outcomes. Both return to the bow tutorial from their respective defeats.
A Reloaded route reaches the first swing over the gap.
[C258–C262](../evidence/gow2-typhon-guard-encounter.json).
Reloaded crosses the gap and writes to slot 8 at Typhon's Cavernous Prison
on the return to the altar. Both runtimes load the save from the menu in
fresh processes. [C265–C268](../evidence/gow2-typhon-slot8-reloaded-save.json).
Reloaded also writes slot 8 in one process from the ramp after aligning
the phase of 15 axis inputs. [C269](../evidence/gow2-typhon-slot8-continuous.json).
From the slot-8 menu, both runtimes cross the chain on the way back and
reach the two chests. In restored trials, extending the diagonal approach
to the jump ends in defeat in both. [C270–C275](../evidence/gow2-typhon-slot8-return-chain.json).
Both runtimes open the red chest, return to the snow, and reach Prometheus's
cutscene. The IPU input DMA fix lets Reloaded finish the cutscene and receive
Rage of the Titans, as in PCSX2. The 2× replay runs from the pulley to the
award in one process. [C286–C294](../evidence/ipu-dma-normal-zero.json).
The FIFO fix preserves the award on the same Metal 2× replay, with
differences in sampled captures and PCM for the segment.
[C378](../evidence/gow2-prometheus-ipu-fifo.json).
After the award, the same relative inputs in each segment progress through
the Rage of the Titans tutorial, activate the ability, and produce attacks
with visible hit counts in both runtimes. [C296–C300](../evidence/gow2-post-prometheus-rage.json).
After defeat, both runtimes use the game menu to return to the tutorial
and reactivate Rage. Circle pulses complete a Minotaur finisher. In the
no-input control, Kratos is thrown off in both runtimes.
[Restart and finisher](../evidence/gow2-prometheus-restart-finisher.json).
The `c4ed8b1` Metal package runner continues combat from the v27 checkpoint
and saves as v47. Resuming from v47 matches the final state, stop cycle count
and PCM from the continuous replay on the same runner.
[Package resume](../evidence/gow2-prometheus-metal-package-resume.json).
Reloaded and PCSX2 unlock level 2 of Typhon's Bane through the original menu.
The combat routes bring down the barrier and both reach the brazier beyond
the arena. The run retains one checkpoint per runtime and preserves the cards.
[Arena after Prometheus](../evidence/gow2-prometheus-arena-clear.json).
From the Fire of Olympus, both runtimes climb the two snowy ledges, open
the health chest and reach the rope base.
[Rope base](../evidence/gow2-prometheus-rope-base.json).
After retreating to the chest and jumping on the move, both replays grab
the rope, climb to the pulley and jump to the stone shelf on the right.
Each runtime retains its own checkpoint and preserves the card.
[Ascent](../evidence/gow2-prometheus-rope-ascent.json).
The next steps lead to the scaffold. Both replays grab the chain from the
front, fight during the crossing and descend into the Rage door area.
[Crossing](../evidence/gow2-prometheus-rage-door.json).
Both replays break the door with Rage, grapple across the cavern and reach
the altar area.
[Cavern](../evidence/gow2-prometheus-hand-cavern.json).
After Prometheus, Reloaded writes The Hand Cavern in slot 9 and PCSX2
writes it in slot 10 on a copy. Both runtimes load each save from the
menu in fresh processes and return to the altar. The original card and
the copies used for reading retain their hashes.
[Slot 9](../evidence/gow2-hand-cavern-card.json) · [Slot 10](../evidence/gow2-hand-cavern-slot-ten.json).
From the slot 10 checkpoints, matched inputs take both runtimes to the wall
and trigger a finishing move during the climb. Both reach the stalactites in
separate attempts. Each runtime returns to the altar after confirming a
restart following defeat. [Climb and restart](../evidence/gow2-hand-cavern-wall.json).
From their own checkpoints, PCSX2 and Reloaded cross the gap and land under
the Titan's hand. Reloaded repeats the arrival in one process from the
ceiling checkpoint.
[PCSX2](../evidence/gow2-hand-cavern-crossing.json) · [Reloaded](../evidence/gow2-hand-cavern-native.json).
C556 shows PCSX2 freeing Pegasus, returning control and reaching the steps
below the ledge. Reloaded raises the fingers in separate legs.
[Release in PCSX2](../evidence/gow2-pegasus-release.json).
In the `c4ed8b1` Metal 2× runner, adding Cross to the attacks from the
floor produces a jump and reveals the circular indicator. Adding L3+R3
on resumption leaves the finger down through the last sample in both arms.
[Jump](../evidence/gow2-pegasus-floor-hit.json) · [L3+R3](../evidence/gow2-pegasus-rage-chord.json).
PCSX2 repeats the jump above the steps and returns to the lower stance
in the continuation with and without Cross.
[Steps and ledge](../evidence/gow2-pegasus-ledge-c586.json).
C599 reaches the platform, mounts Pegasus with R1 and starts the second
flight in PCSX2. Takeoff occurs both in one process and in segmented
replays. The final states differ. Resuming the flight confirms steering
in opposite directions. [C599](../evidence/gow2-pegasus-flight-c599.json).
In Reloaded, the C590 ZIP CLI refreshes a copy of the C566 profile. With
the C589 MFIFO sources, the headless replay at the Titan's hand preserves
the cycles, final state, PCM and ten captures from C566.
[C600](../evidence/gow2-hand-cavern-metal-refresh-c600.json).
In 21 replays with this runner, C603 shows that L3+R3 turns Rage off
during the descent from the thumb. From the same floor checkpoint, the
chord restarts Rage and retracts the finger during the attack. The control
leaves it down. The continuation records another finger raised and reaches
the left finger by the short route. Early arrival leaves that finger down
as another lowers on the right. C604 compiles one VU1 program and repeats
the six attack replays with identical state, PCM, cycles and images.
[Progression](../evidence/gow2-pegasus-current-route-c603.json) ·
[VU1](../evidence/gow2-pegasus-contact-vu-c604.json).

In C605, Reloaded on GS/Metal 2× frees Pegasus, accepts player input again
and climbs to the platform. On the same approach, R1 triggers mounting
and takeoff. The two horizontal stick extremes steer Pegasus in opposite
directions. The floor route and right-steered flight repeat in a single
process from frame 16,614 to the limit at 20,082 with identical final state,
cycles, card, six shared captures and final-segment PCM.
[Second flight in Reloaded](../evidence/gow2-pegasus-native-flight-c605.json).

C607 reaches the cave exit and crosses the rider cinematic in both
runtimes, with Cross activating the forward dash. Both show the Typhon's
Bane tutorial. Holding L2 and adding a single Square press reduces the
magic gauge in both runtimes. Enemy defeat, cross-runtime timing and full
campaign validation remain open. [First shot](../evidence/gow2-pegasus-air-combat-c607.json).

In C609, both runtimes land the dash, answer the Cross prompt in Reloaded
and the Triangle prompt in PCSX2, and finish the Raven with Circle. The
game displays the 25-orb award and returns control of Pegasus. Shots hit
the Harpies, and alternating the horizontal stick dislodges the first
rider to board Pegasus. The replay preserves checkpoints at the start
of the Griffin encounter. [C609](../evidence/gow2-pegasus-first-wave-c609.json).

In C611, Circle lets Kratos board the first wounded Griffin in both
runtimes. Two Metal routes show Triangle or Circle. The first Griffin
shows Cross in the PCSX2 route. The displayed input earns 25 orbs and
Kratos returns to Pegasus. Reloaded defeats the second Griffin with
strikes, and PCSX2 uses Triangle. Both defeat the second Raven after
Triangle and repeated Circle presses. The retained checkpoints start the
next wave.
[C611](../evidence/gow2-pegasus-griffins-c611.json).

C612 reaches the altar after the Dark Rider from those checkpoints.
Both runtimes clear the chase, follow their individual prompts, and earn
the 25-orb bonus at the end of the fight. Cross catches the wall. The R1
and neutral controls pass the prompt and fall. The climb ends on the
balcony of The Temple of Lahkesis. Each runtime writes The Cliffs of
Lahkesis to slot 10 of its own card copy. Both load both saves through the
menu and return to the altar in fresh processes. The original cards and
the input cards for each load retain their hashes.
[C612](../evidence/gow2-island-flight-c612.json).

C614 starts from the two title-menu loads of The Cliffs of Lahkesis.
Left-stick movement to the left takes Kratos from the ceiling onto the
broken face of the balcony in both runtimes. Rightward movement leaves
him hanging from the ceiling. At the lip, one Cross press brings him
onto the guardian balcony in both runs. The control with the same stick
input and no button ends at the lip. Both fights continue in the final
checkpoints and the cards retain their hashes.
[C614](../evidence/gow2-lahkesis-walkway-c614.json).

In C615, Reloaded crosses the balcony to the foot of the ladder after
combat. On PCSX2, the sequence ends in defeat. Cross restarts at the altar
with the card intact. The PCSX2 checkpoint still in combat was preserved.
[C615](../evidence/gow2-lahkesis-guardians-c615.json).

C627 reaches the hound courtyard on the C610 runner (Metal 2×, PCSX2 mixer)
and the PCSX2 reference from each runtime's own checkpoint. Metal climbs
with up input and stays on the ladder in the neutral control. On PCSX2,
both attempts start at the same lip with identical Cross and forward input.
At frame 11,837, the one with 22 frames of leftward movement is in the
courtyard and the one with 12 is on the lower balcony. The cards retain
their hashes. [C627](../evidence/gow2-lahkesis-ladder-c627.json).

In C628, the `bae1ffe` release runner (Metal 2×, `web-recomp`) loads save
10 written by PCSX2 from the menu for memory card slot 1. The control
without confirmation leaves save 10 selected. The v46 resume reaches the
guardian balcony, and the stick-matched control without Cross stays
hanging from the lip.
Separate replays on C610 and PCSX2 reach the hall with hanging bodies.
The lift passage and reaching the courtyard on the release runner remain
open. [C628](../evidence/gow2-lahkesis-release-card-c628.json).

C629 resumes the fight on `bae1ffe` from the same v46 state in two runs
with the same stick inputs. The attack sequence reaches a ten-hit combo.
At frame 6,752 the guards are still visible in the no-attack control. They
appear again in frame 6,913 of the attack run's continuation. The attempt
reaches the side of the ladder. The last captured frame, 10,382, shows
Kratos on the lower balcony. The courtyard remains open on the release runner.
[C629](../evidence/gow2-lahkesis-release-guards-c629.json).

In C657, `bae1ffe` at Metal 2× resumes on the lower floor in Lahkesis.
The body on the plate keeps the first gate open. The crank opens the
second gate, which closes after release. A stick correction in the corridor takes Kratos through to the courtyard. Frame 23,673 reloads in the courtyard.
The PCSX2 reference shows another wave of hounds in the hall above.
The gates still require a comparison across both runtimes.
[C657](../evidence/gow2-lahkesis-crank-c657.json).

In C658, PCSX2 reaches the lower floor on the empty lift. Kratos opens the
first gate by standing on the plate. It closes when he steps off, as in
the Reloaded control in C657. [C658](../evidence/gow2-lahkesis-reference-c658.json).

In C659, PCSX2 repeats the pickup, lift transport, and operation of both
gates observed in Reloaded. Traversal uses the same C657 analog sequence.
The frame 29,390 checkpoint reopens in the courtyard. [C659](../evidence/gow2-lahkesis-reference-gates-c659.json).

From the courtyard, the same input sequence takes both runtimes to the
drawbridge. R1 lowers the bridge, and walking onto it triggers the cutscene.
After the scene, Reloaded frame 35,132 and PCSX2 frame 40,862 reopen at the
tip of the bridge. Kratos moves back with stick input and stays at the tip
with neutral input. [C669](../evidence/gow2-lahkesis-bridge-c669.json).

In C670, both runtimes return to the junction. On the side balcony, R1 opens
the Gorgon Eye chest and X closes the message. The control leaves the chest
closed. Two jumps cross the gap in the crumbling walkway. The stick-only
control ends in a fall. Another set of jumps reaches the Cerberus courtyard.
Checkpoints 37,414 and 43,150 reopen at the start of combat. The same attack
sequence produces combos in both runtimes.
[C670](../evidence/gow2-lahkesis-cerberus-c670.json).

In C673, Circle grabs and throws the smaller hounds in both runtimes.
After death, X selects restart and returns Kratos to the bridge. The C670
inputs cross the passage again and reopen the fight. The same approach and
R1 input open the green chest in both runtimes. Checkpoints 44,217 and
48,628 preserve combat after replenishing health and reopen in fresh
processes. The card hash stays the same.
[C673](../evidence/gow2-cerberus-retry-c673.json).

In C674, both runtimes open the blue chest and complete all three Cerberus
takedowns. In each runtime, alternating the left stick during the grab
frees Kratos earlier than the control with the same button inputs.
Both post-victory checkpoints reopen in fresh processes, with smaller
hounds still active and the card intact. Both reach the wall of statues.
[C674](../evidence/gow2-cerberus-takedown-c674.json).

In C675, Reloaded breaks the decorative statue at the end of the wall
with Triangle. The control that omits that strike leaves it standing.
After the victory, both runtimes break the statue in the recess that
releases the pedestal. In Reloaded, R1 and the stick move the pedestal
out of the recess. The control that omits that R1 input leaves it by
the wall. Both checkpoints reopen by the pedestal with the card intact.
[C675](../evidence/gow2-garden-pedestal-c675.json).

In C676, PCSX2 moves the pedestal out of its recess. The control that omits
the second R1 input leaves it by the wall. Both runtimes resume in fresh
processes with the block displaced and Kratos responding to the controller.
The card hash stays the same. Reaching the altar, saving and loading from
the menu remain open. [C676](../evidence/gow2-pedestal-movement-c676.json).

In C678, both runtimes defeat hounds with Circle inputs and continue
through the courtyard. The controlled pair in each runtime varies only
those inputs. The runs without the presses end in death. Retrying returns
to the bridge before the arena and both resumes preserve the card.
[C678](../evidence/gow2-lahkesis-hound-control-c678.json).

In C682, Reloaded and PCSX2 move the pedestal around the chests and stand
on it by the Cerberus ledge. The control with the same analog inputs keeps
Kratos on the ground when the two jumps are omitted. The checkpoints reopen
with the card intact.
[C682](../evidence/gow2-lahkesis-pedestal-route-c682.json).

In C684, both runtimes climb past the ledge and save at the Garden of
Lahkesis altar on separate card copies. Reloaded and PCSX2 load each slot 10
write through the original menu in fresh processes. Controls that omit the
final confirmation preserve the card byte for byte.
[C684](../evidence/gow2-lahkesis-altar-save-c684.json).

In C685, both runtimes resume at the altar, climb down the outer wall and
reach the ceiling sentries by the lower walkway ladder. Omitting the lateral
wall move returns Kratos to the upper balcony. With earlier grabs, both
pass the first sentries. Attacks break the cracked arch, and the checkpoints
reopen on the other side with the card intact.
[C685](../evidence/gow2-lahkesis-wall-ceiling-c685.json).

In C686, both runtimes resume before the arch and clear the second sentry
group. With the same button presses, leaving the stick in neutral or moving
forward ends in a fall. Turning keeps Kratos on the ceiling. The follow-up
attacks defeat the last sentry in both runtimes. Both traverse the rest
of the ceiling, climb the side wall, and reach the top of the bridge
with one Cross press. The checkpoints reopen there in fresh processes.
The card hash matches across all runs.
[C686](../evidence/gow2-lahkesis-second-sentries-c686.json).

In C687, both runtimes use the same rolls to pass the bridge hounds.
After separate approaches to the ledge, both use the same jumps to reach
the archers' walkway. One stick input adjusts the Reloaded landing.
Each runtime's landing checkpoint reopens on the walkway. Both block
with L1, advance through the fight, and climb through the rubble to the
upper terrace. The checkpoints reopen on the terrace in fresh processes.
The test card retains its hash.
[C687](../evidence/gow2-lahkesis-broken-bridge-c687.json).

In C688, both runtimes reach the replenisher chest on the terrace.
Holding R1 releases green orbs. The control with the same movement
leaves the chest shut. Both enter the sentry corridor by the lift
with restored health. Fresh runs continue the descent to the chain
chamber. The same movement triggers the first Siren scene in both
runtimes with the test card intact.
[C688](../evidence/gow2-lahkesis-terrace-c688.json).

In C689, the same attacks reach the first Siren's scream in both runtimes,
with blur and an on-screen stick prompt. Within each runtime, the trials
start from the same checkpoint during the scream and vary only the left
stick. The sampled frames show a change in subsequent movement and a
return to combat with the stick at rest as well. After death in each
runtime, Cross returns to the chain chamber entrance. The control
runs stay in the menu. Stun duration and winning the encounter remain open.
[C689](../evidence/gow2-lahkesis-sirens-c689.json).

In C690, both runtimes resume at the entrance and open the menu with
Start. Holding Cross spends the displayed 2,750 orbs and unlocks level 2
for Athena's Blades. The idle controls keep the orb balance and level 1.
Both reenter the chamber, and the move unlocked by L1 + Circle lands hits
on the first Siren. Each runtime defeats her after a separate combat
sequence, collects the orbs and reopens during the next fight. In PCSX2,
both trials from the finisher prompt end with the Siren's defeat. One adds
a Circle press. Clearing the whole chamber remains open.
[C690](../evidence/gow2-lahkesis-siren-takedown-c690.json).

In C691, both runtimes reopen the fight and defeat another Siren in
separate sequences. In Reloaded, the same route reaches the chest in
both runs. Holding R1 opens it, releases green orbs, and replenishes
health. The run without R1 leaves the chest shut. A later finisher
shows the wall cracking. The fight continues with two Sirens. In
fresh processes, Reloaded resumes after the crack and PCSX2 resumes
after the second defeat. Leaving the chamber remains open.
[C691](../evidence/gow2-lahkesis-chain-chamber-c691.json).

In C692, each runtime reaches the finisher prompt through its own
route. Within each pair of trials, the checkpoint and movements are
identical. Adding Circle triggers the grab and the wall-cracking scene.
The runs that omit Circle remain in combat in the arena during the
sampled window. Another finisher opens the passage in PCSX2. Kratos
crosses the corridor, reaches the altar, and opens the save confirmation
with R1. The idle run stays on the platform. The trial stops before
confirmation with the card intact. Crossing the exit in Reloaded still
requires validation.
[C692](../evidence/gow2-lahkesis-siren-finalizers-c692.json).

In C693, two Reloaded runs start from the same checkpoint with L1 held.
Frame 99835 is identical. Adding alternating left-stick movements
restores control by frame 99958, when the other run is still stunned.
In PCSX2, the outdoor altar changes 11,381 bytes in a card copy. The run
without confirmation leaves its copy intact. In fresh processes,
selecting slot 10 loads *Pathway to the Steeds* and returns Kratos to the
altar. Leaving slot 9 selected loads *The Hand Cavern*. Both loads
preserve the written card. Reloaded ends this trial in the arena.
[C693](../evidence/gow2-lahkesis-pathway-save-c693.json).

In C694, Reloaded focuses the arrows on one Siren until the Circle
prompt appears. Before the finisher, the trials share the checkpoint,
approach, and capture at frame 100408. The Circle press triggers the
scene that breaks the panel. The control stays in combat in the arena.
Kratos crosses the corridor and reaches the outdoor altar. Confirming
the overwrite changes 11,386 bytes in the card copy. Fresh processes on
both runtimes load slot 10 at the same altar from their own and the
other runtime's card. In PCSX2, changing the stick direction after the
camera turn lets Kratos cross the chain to *The Steeds of Time*. Keeping the
previous direction takes him back to the first links. A continuous
4,390-frame PCSX2 run reaches the same platform and final cycle count
as the segmented run. The raw capture hashes at frame 107250 differ.
[C694](../evidence/gow2-lahkesis-chain-crossing-c694.json).

In Reloaded, walking left and then forward from the preserved altar
position lines Kratos up with the first links. The control that holds
the same direction after the camera turn returns along the chain.
Changing direction takes Kratos under the steed and onto *The Steeds of
Time* platform. Both runtimes resume on the platform in fresh processes
with the cards intact. In Reloaded, the continuous 4,303-frame replay
matches the segmented run's final cycles, one shared raw capture and the
complete checkpoint. [C696](../evidence/gow2-steeds-platform-c696.json).

Across the 495 frames before the platform, the C697 profile preserves
cycles, six captures, PCM and the card. The checkpoint differs in the
VU1 MAC and STATUS registers. With the C699 correction, Metal 2× AOT
matches the interpreter's complete state with zero interpreted calls.
[C697](../evidence/gow2-steeds-vu-aot-c697.json) · [C699](../evidence/vu1-mac-status-c699.json).

Reloaded with the C699 runner and PCSX2 climb the Steeds wall, replenish
health from the green chest, and receive the key prompt at the locked door.
R1 pulses at the lever lower the rope in both runtimes. The checkpoints
reopen on the wooden landing at the foot of the stairs with the cards
intact.
[C700](../evidence/gow2-steeds-rope-c700.json).

In C701, a short move to the right and a jump while the rope is down take
Kratos to the opposite steed. With the same input 368 frames later, he
ends on the original landing in both runtimes. Both play the Theseus scene,
register two hits with the blades and resume during the fight. Defeating
the boss remains open.
[C701](../evidence/gow2-steeds-theseus-c701.json).

In C702, L3 and R3 activate Rage of the Titans in both runtimes. In Reloaded,
moving the stick from up to down through the left side frees Kratos from
Theseus's grab. The prompt remains visible at the corresponding frame
with the stick neutral. Both runtimes resume in guard with the card intact.
[C702](../evidence/gow2-theseus-duel-c702.json).

In C703, PCSX2 displays the semicircle on the right. Kratos escapes and
throws Theseus down when he follows the arrow. Both runtimes register bow
hits and return to combat from the death menu. The cards stay intact.
[C703](../evidence/gow2-theseus-ice-c703.json).

In C706, the hit counters reach 11 in Reloaded and 12 in PCSX2 in separate
sequences. Both return to combat after restarting from the death menu.
The final PCSX2 resume uses the earlier active checkpoint because the
longer route ends in defeat. The rooftop phase remains in qualification.
[C706](../evidence/gow2-theseus-defense-c706.json).

Reloaded reaches the first minotaur wave. In a separate test, both runtimes
restart the ground duel from the defeat menu under the same controller
sequence and reopen in combat. The rooftop phase in PCSX2, victory, and
state and timing equivalence remain open.
[Minotaur wave](../evidence/gow2-theseus-minotaurs-c719.json) ·
[Restart comparison](../evidence/gow2-theseus-matched-retry-c720.json).

The default mixer retains the routing and envelope differences measured in
the diagnostic and still lacks reverb. The opt-in PCSX2 mixer matches the
synthetic inter-core and reverb cases. Listening and DSP fidelity still need
per-game validation. [Diagnostic](../evidence/spu2-routing.json) ·
[Routing and reverb](../evidence/spu2-core1-routing.json).

**M4 completes initial functional GoW I integration.** The matrix retains
full per-game acceptance. Synthetic fixtures and frame-limit stops do not
certify campaigns or complete PS2 semantics.

**Experimental GS/Metal + AOT:** Rust/CMake builds both games with coherent
AOT. C48 checks real menu loads and 2× captures; GoW I adds slot 3 creation
and slot 2 overwrite. The original core loads all three and rewrites the third;
both runtimes load that write through menus in fresh boots. One save point,
without whole-state/timing equivalence.
[Interoperability](../evidence/gow1-save-slot-interop.json).
The earlier GoW II prototype received owner approval of observed quality and
smoothness at 2×/4×; the current build still needs focused audio/window-transition
acceptance before adoption. The ordinary wgpu matrix and other platforms
retain separate acceptance gates. [Build](../evidence/gs-metal-build.json),
[C48](../evidence/video-timing.json), [saves](../evidence/gow1-save-slots.json).

In the C111 Metal surface update, both game runners were updated through the
CLI, preserving generated EE/VU code and discovery. Paired 2× continuations with unchanged
input and a changed control match prior runners in whole state, PCM, cycles
and two images. Cache/cards are preserved; windows/listening/FPS and campaigns
retain separate acceptance. [Update regression](../evidence/metal-surface-games.json).

The current EE/ACC revision regenerates EE for both games while retaining
VU, discovery, Metal resources and cards. Two 2× input sequences per game
preserve PCM, cycles and two images against C112, with zero interpreted VU
calls. Format 27 reads format 17; older files have no hidden ACC history,
so the reader initializes it to zero. New direct/resumed continuations match
the entire state, cycles and images in both games. No raw equality between
formats 17/27 or independent PS2 accuracy is claimed. Window/listening/FPS
and campaigns remain open.
[Arithmetic and persistence](../evidence/ee-accumulator.json).

Direct `build-gs --iso` has an own-ISO proof on Mac and Linux x86_64/
Lavapipe CI: EE/VU discovery, AOT, execution, FIFO and whole-state continuation.
Linux includes normal/warm virtual X11 windows and dummy audio; it does not
qualify physical GPU/audio or performance. Both GoWs' short 2× legacy-import
replays retain images/PCM/cycles; they do not qualify games through the new
direct mode or Linux. [Scope](../evidence/native-iso-build.json).

In a local Linux VM, the extracted CLI at `c4ed8b1` generates separate
AOT for GoW I and II from the read-only retail ISOs. On Vulkan/Lavapipe,
each game reaches 1,500 frames at 1× and 2×, with matching cycles across
scales and intact caches. Gameplay, window behavior, physical audio and
performance retain separate acceptance.
[GoWs in the Linux VM](../evidence/linux-x86-retail-local-vm.json).

The C595 TAR.GZ also builds both games through `build-gs --iso` in a fresh
extraction. In the VM with Vulkan/Lavapipe and dummy audio, each game's
cache stops at the 600-frame limit at 1× and 2×. Cycle counts match per
game, and cards and cache files are preserved. [C606](../evidence/linux-x86-current-retail-c606.json).

GoW II/SCUS_974.81 also passed the direct flow on Mac: 12,000-frame discovery
to the initial Rhodes combat, AOT/registration/verification, incremental VU
and refresh. Between snapshots3005 and3030 at 2×, whole
state, PCM, cycles and two sampled images match the imported runner;
interpreted VU calls fall from 283 to zero. The input control changes state,
images and PCM. Two public CLI launches retain the cache. Listening,
window/FPS, campaigns and other targets retain separate acceptance.
[Edition, execution and limits](../evidence/gow2-native-iso-lifecycle.json).

GoW I/SCUS_973.99 also completes the direct cycle on Mac, with 12,000-frame
discovery through ship combat. Two input sequences at 2× retain whole state,
PCM, cycles and two images against the C76 candidate. Actual recordings extend
VU AOT; both unchanged input and control reach zero interpreted calls while
retaining results after refresh and cached launch. These are comparisons
between snapshots; campaigns, listening, windows and FPS retain separate acceptance.
[Edition, execution and limits](../evidence/gow1-native-iso-lifecycle.json).
The same cycle also passed through an extracted GS/Metal package on a prepared
Mac, with fresh AOT and a preserved persistent card. [Mac consumption](../evidence/macos-native-consumer.json).

The public Windows x86_64/D3D12 flow passed with an owned ISO and WARP,
with both mixers, Win32 with dummy audio, and state and SIO2 persistence.
In the prepared VM, the `f96a410` ZIP registers GoW I and II from ISO and
reopens each cache for 300 frames at 1× and 2×. GoW II also completes 600
frames in a Win32 window with virtual WASAPI and 138 audio queue underruns.
Performance and testing on physical GPUs and audio devices remain open.
[Owned ISO proof](../evidence/windows-aot-host.json) ·
[GoW I](../evidence/windows-x86-package-f96a410-retail-gow1-vm.json) ·
[GoW II](../evidence/windows-x86-package-f96a410-retail-gow2-vm.json) ·
[GoW II window](../evidence/windows-x86-package-f96a410-retail-gow2-wasapi-completion.json).

The GoW I candidate with extended VU AOT retains the previous 500 entries
and adds seven through the existing compiler. Qualified 2× replays have
zero VU1 fallbacks while retaining entire state, PCM, cycles and sampled
images. Campaigns, performance and adoption retain their own acceptance.
[VU scope](../evidence/vu-aot-gow1.json).

GoW II coverage through the bridge entrance reached 628 VU recordings and
705 AOT entries through the
existing compiler. The extension preserves all 704 previous functions,
121 non-VU files and 13 headers. A ladder-to-Colossus-bridge continuation,
with one initial snapshot and no intermediate restores, reduces interpreted
VU calls from 59 to zero at 2×. Positive and no-R1 control pairs retain whole
state, PCM/WAV, cycles, image and card against the previous candidate.
Original discovery and Metal resources remain bound by hash. Campaigns,
independent comparison and window/AV/FPS retain their own acceptance.
[Palace](../evidence/vu-aot-gow2.json) · [Bridge extension](../evidence/gow2-eastern-behavior.json).

On the current EE revision, boot through the menu reaches Eastern Ramparts
upper-floor combat at 2×. Saving snapshot 25,740 and resuming retains every
one of the 45,489,502 final-state bytes at frame 31,620, cycles and six captures.
Removing the pull-up input changes state/PCM and both later captures. The
historical checkpoint retains its SU flag difference without normalization.
This snapshot gate does not qualify independent timing, campaigns or AV/FPS.
[Resume and limits](../evidence/gow2-ramparts-traversal.json).

Checkpoint continuation crosses the beams and writes empty slot 3 at the
Eastern Ramparts altar. Fresh AOT and original-core boots load the same card
through the menu and return to the altar; Bathhouse/Palace also still load
natively. The complete Palace→altar route has not been replayed without
intermediate snapshots. Independent state/timing, campaigns and AV/FPS
retain their own acceptance.
[Save and loading](../evidence/gow2-eastern-ramparts-save.json).

After this load, the same relative recipe reproduces ladder and chain
traversal in native and reference; without movement, both remain at the altar.
Combat followed by the R1/Circle interaction passes the gate to the bridge
in both executables. The five/four-Hits difference and later 1,849/1,848 orbs
remain recorded. Initial memory, including the state of a numeric generator
identified in the ELF, already differs before combat; its causality is not
established and timing is not qualified.
[Method and limits](../evidence/gow2-eastern-behavior.json).

In the guard-room comparison from boot, both engines show 5 Hits and 1,849
orbs in baseline samples. With the same combat schedule after a 120-frame
wait before menu commands, the last captures show 1,848 orbs in Reloaded and
1,837 in PCSX2. Omitting the attacks leaves guards visible in both, with
1,795 orbs. [Scope](../evidence/gow2-guard-menu-wait.json).

From a fresh boot of the GS/Metal candidate at 2×, the menu loads Eastern
Ramparts and the route crosses the bridge. Kratos completes the first Blade
charge. After defeat, the game checkpoint resumes on the stairs beyond the
bridge. The original PCSX2 core also reaches the arena and restarts on the
same stairs after defeat in a continuous replay from the same slot. In a
separate test starting at the defeat screen, the no-input control stays
there. [Comparison](../evidence/gow2-pcsx2-arena-restart.json).

The continued cold reference replay re-enters the arena, stuns the Colossus
and takes the red orb count to zero during the first Blade charge. Later
charges and the victory in the reference retain separate validation.
[First charge](../evidence/gow2-pcsx2-blade-transfer.json).

In another continuous slot-3 replay, PCSX2 opens the chests by the gate,
fills the health and magic meters, and crosses the bridge during the
collapse to reach the arena. [Refill route](../evidence/gow2-pcsx2-refilled-arena.json).

With restores along this route, PCSX2 stuns the Colossus and drains the orbs
in the first Blade charge with magic left. The recomposed movie from boot
stops at the same frame and cycle with the Colossus hand still in the arena.
The first common capture after the restore differs during the neutral-input
interval.
[Comparison](../evidence/gow2-pcsx2-refilled-first-charge.json).

The adjusted replay from boot reduces the orb count to zero with magic
left on the original core. The run stops at frame 15,040. Its final state
resumes the fight after the transfer. [Continuous route](../evidence/gow2-pcsx2-cold-first-charge.json).

Restores from that state reach the second charge. At frame 17,250, the
adjusted approach shows `R1 Hold` and starts the blue transfer. At frame
17,580, the magic gauge is depleted. Continuous execution from slot 3
reaches the same transfer and stops at frame 17,610. Its final state
resumes the fight with magic depleted.
[Checkpoint restores](../evidence/gow2-pcsx2-second-blade-charge.json) · [Continuous run](../evidence/gow2-pcsx2-cold-second-charge.json).

In the reference, a replay resumed after the second charge starts
`R1 Hold` when attempting the third charge. The slam's shockwave interrupts the
interaction with the button held. The double jump brings Kratos back within
reach of the Blade.
[Input comparison](../evidence/gow2-pcsx2-third-charge-window.json).

Later restores land hits on the flank, complete the third charge and show
the Blade of Olympus acquisition confirmation in PCSX2. The Blade remains
planted at the frame limit in the continuous replay. Continuous acquisition
and victory in the reference remain open.
[Third charge](../evidence/gow2-pcsx2-third-blade-charge.json) · [Continuous route](../evidence/gow2-pcsx2-cold-third-charge.json).

In PCSX2, the four samples after the first splice differ between the
continuous boot and restore with neutral controllers. Loading the checkpoint
during boot without a movie reproduces the restored images.
[Neutral control](../evidence/gow2-pcsx2-splice-neutral.json).

After acquisition by restores, Kratos uses Circle and reaches the inside of
the Colossus in PCSX2. The matched movement control stays in the arena.
[Interior entry](../evidence/gow2-pcsx2-colossus-interior.json).

The interior restores in PCSX2 clear the second jump and reach the top
of the platform near the blue beam. A double jump lands Kratos on the
far walkway. A fresh process resumes walking on that platform.
[Jump and climb](../evidence/gow2-pcsx2-colossus-platforms.json).
[Blue beam](../evidence/gow2-pcsx2-colossus-blue-beam.json).

At the first central structure, R1 drains the energy and disables the
beams. The restored replay shows the game's confirmation and responds
to stick input.
[First mechanism](../evidence/gow2-pcsx2-colossus-first-mechanism.json).

The restores reach the mesh platform, climb to the left edge, and use R1
to reach the upper walkway.
[Mesh and walkway](../evidence/gow2-pcsx2-colossus-mesh.json).

From the upper walkway, the replay jumps to grab the rope, crosses the
shaft, and uses R1 to land on the opposite scaffold.
[Rope crossing](../evidence/gow2-pcsx2-colossus-rope.json).

From the opposite scaffold, the restores get past the guards, cross the
beam junction, and use R1 to drain the second mechanism.
[Second mechanism](../evidence/gow2-pcsx2-colossus-second-mechanism.json).

On the return route, Kratos climbs the upper mesh and hangs below the
energized beam to get around the structure. R1 drains the third mechanism.
The sequence ends beside the vertical rope.
[Third mechanism](../evidence/gow2-pcsx2-colossus-third-mechanism.json).

In PCSX2, the restores climb the vertical rope, pass the pendulum, disable
the core, and leave through the Colossus's mouth. The reference returns to
the Rhodes arena and responds to stick input after a fresh resume.
[Escape and return to Rhodes](../evidence/gow2-pcsx2-colossus-escape.json).

In PCSX2, further restored runs pass Zeus, traverse Hades, and return to the
Rhodes altar. The game writes `Return from Hades` to empty slot 4. PCSX2
and Reloaded GS/Metal at 2× load that save from the game menu in fresh
processes and return to the altar.
[Save written by the reference](../evidence/gow2-pcsx2-return-from-hades.json).

In a continuous boot from Eastern Ramparts, the candidate defeats the
Colossus, returns from Hades and writes empty slot 4 at the altar. A fresh
boot loads that save from the game menu and returns to the same altar in
both native AOT and the original PCSX2 2.8.2 core.
[Return from Hades](../evidence/gow2-return-from-hades.json).

From slot 4, Reloaded defeats the large bird and lands in the Titan's
cavern in one continuous run. PCSX2 reaches the first aerial encounter in
a continuous boot and lands through checkpoint restores. Its continuous
cavern attempt ends on the death menu with the same final frame and EE cycle
as the segmented landing. State equivalence and the next save remain
open. [Flight from Rhodes](../evidence/gow2-rhodes-flight.json).

At the first Hades wall, GS copy coverage removes the vertical lines
at 2× and 4×. The continuous 4× replay preserves cycles and PCM.
[GS evidence](../evidence/gs-sprite-copy-coverage.json).

The compiler adds three VU entries used in the arena, reaching 631
recordings and 708 functions. Both matched routes retain whole state, PCM,
cycles, image and card. [VU coverage](../evidence/vu-aot-gow2.json).

C77 preserves both games' short 2× replays and checks snapshots saved exactly
at halt, with whole-state continuation equal to uninterrupted execution.
This is same-runtime consistency; it adds no game save point, campaign or
window/audio acceptance. [Contract](differential-testing.md#snapshot-requests-and-shutdown).

**Experimental GS + wgpu:** the component reuses PCSX2 GS and already
presents GoW II through the existing SDL/audio host at 1×/2×/4×. The native
GS/Metal 2× control was observed as fluent. The current wgpu 2× evaluation
was the owner's best version so far, but still showed stutter or audio flaws:
21 underruns over 4,500 frames, with focus in all 78 host samples. Counters
cover loading, menus and gameplay. Sustained 2× acceptance precedes new 4×
measurements. The current product runner matrix remains unchanged.
[Evaluation and limits](../evidence/gs-resource-reuse.json).

Presentation, upload, blending, AA1, PCRTC and depth fixtures pass a finite
set; strict HW/SW points retain 18 differences. The C35 fixture materializes
the Metal ColorClip clear; its archived control retains the C36 failures.
Native GS/Metal uses the [C65 divisor fix](../evidence/gs-metal-colorclip-clear.json).
The candidate's 2× frames retain their pixels after optimization, but are not
identical to Metal. This does not accept other scenes, campaigns, extended
AV sync or other platforms. [Contracts, comparison and limits](../evidence/gs-wgpu-host.json).

The experimental library completes own GoW I (3,000 frames) and II (2,700)
replays at 2×/1024×896. GS-command/register digests agree with native Metal;
FIFO returns were not exercised. Sampling every 100 frames covers 30 GoW I
and 27 GoW II images. C40 reduces GoW I's maximum channel delta from 35
to 2 by retaining AA1-line expansion coordinates. GoW II preserves all 27
previous captures, with maximum delta 3. No sample has a delta above 5;
residual differences and complete coverage remain open. Headless captures
do not accept windowed audio or FPS.
[Results and limits](../evidence/gs-wgpu-aa1-coordinates.json).

The C41 public GS/AOT session retains all 57 2× captures and GS commands in these replays. Its snapshots use bounded Freeze v9; pending FIFO reads are refused. Normal builds and the matrix above remain separate. [Original contract](../evidence/gs-wgpu-aot-session.json).

C42 compiles both games' experimental hosts from source, importing existing
AOT. The 2× replays preserve the same 57 captures and GS commands. This checks
the build and sampled integration; it adds no FPS/audio, restore or platform
acceptance. [Build and limits](../evidence/gs-wgpu-aot-build.json).

C43 corrects clear-alpha quantization; C44 retains native dimensions, MRU
and age. The GS2 envelope omits physical target pixels. Upscaled histories
and the first post-load frame retain differences, including the original
Metal control. These limits still apply to GS/wgpu and legacy files; they
do not describe the new GS/Metal GS3 envelope.
[C43](../evidence/gs-rta-clear.json) · [C44](../evidence/gs-target-history.json) ·
[Original control](../evidence/gs-state-reference.json).

C56 adds color, depth/stencil, cache, epochs, transfers and GIF in GS/Metal
GS3. In both games' 2× intervals, all 61 post-load images, entire final
snapshot, cycles and PCM match continuous execution. The first frame is
included; the input control changes 28/29 images. These are finite intervals
on the same runtime, without campaign, independent timing, listening,
window or sustained-FPS acceptance.
[C56 evidence](../evidence/gs-metal-target-state.json).

C57 also retains unfinished vertices/cursors in GS4 and repeats all
61 post-load frames, state and PCM for both games at 2×. C66 adds cache
coherence and passes the strict Flush suite. Current-C66 restores also
retain all 61 images, entire final state, cycles and PCM in new processes;
changed input alters 28/29 images, state and audio. This is a same-runtime
snapshot test, without new save points, independent fidelity, campaign,
window or FPS acceptance.
[C66](../evidence/gs-target-coherence.json) · [C57 scope](../evidence/gs-primitive-state.json).

The C60/GS4 package updates the runtime using both games' retained AOT
and preserves cards/previous artifacts. In the same C60 runner, restores
at 2× retain all 61 post-load images, entire final state, cycles and PCM.
C59/C60 replays retain images/WAV/cycles; raw states differ by eleven
Thread-padding bytes per game, with all other bytes equal. This is finite
qualification on the same prepared Mac, without new campaign, independent
timing, window or FPS acceptance. [Package/update](../evidence/macos-c60-update.json).

C59 corrects interrupt/MARK flags in the shared decoder using six published
console observations and state/role controls. It changes neither game code
nor save layout. GS/Metal replays with the original DSP at 2×/3,001 frames
preserve ten captures and WAV per game. Raw states differ in MRK/padding;
specific visual impact, FIFO and timing remain open. [Scope](../evidence/vif-interrupts.json).

The broader VIF diagnostic retains format/filling differences, including
  components documented as indeterminate. No lane normalization or private
  candidate was adopted. VIF semantics remain open; no game visual defect
  has been attributed to these differences. [Scope](../evidence/vif-formats.json).

The [EE oracle](../evidence/ee-differential.json) compares an original
52-case fixture with both EE modes of PCSX2 2.8.2. All 896 bytes match
native AOT; independent game-state and timing acceptance remains open.

Instruction-boundary captures check GPR/FPR/HI/LO/SA and own RAM before/after
one store. In GoW I, eight consecutive TIMER0/vblank observations per runtime
include a wrap but start from different checkpoints and disagree in
registers/RAM. The same PC does not accept whole-game state or timing.
[Scope](../evidence/ee-pc-alignment.json).

Two GoW I math functions were compared on identical captured input. One
matches all 171 fields/32 MiB; the other retains 13 differing fields/eight
bytes, isolated to different SQRT models. No independent console expectation
is available for these new operands. Normal AOT translation is preserved.
[Scope](../evidence/gow1-leaf-state.json).

C22 adds [77 FPU control cases](../evidence/fpu-control.json) based on
third-party published hardware observations. This covers CFC1/CTC1 transfers,
without certifying arithmetic exceptions or complete FPU fidelity.

C23 validates [a finite DIV.S set](../evidence/fpu-div.json), including
extreme values, flags and destination aliases. C24 adds
[46 SQRT.S cases](../evidence/fpu-sqrt.json) and validates AOT cache upgrade/rollback.
C25 checks [47 RSQRT.S flag cases](../evidence/fpu-rsqrt-flags.json).
C45 integrates original PS2Float numerical results into new builds/refreshes:
all 125 slots/2,064 bytes pass, with 14 differences in the previous control.
Successful receipts bind AOT and headers; GS import requires that binding.

Private C45 2× replays retain 30 GoW I and 27 GoW II images, plus GS inputs.
Snapshots differ in 51/77 bytes, including 40/64 EE RAM bytes: entire-state
equivalence is not established. Normal runners, cards and the earlier graphical
candidate remain preserved. This checks finite integration without accepting
complete accuracy, timing, FPS/audio or campaigns.
[C45 evidence](../evidence/fpu-rsqrt-runtime.json).

C47 reuses that numerical unit for EE DIV.S/SQRT.S in new builds and
refreshes. All 359 cases/380 values pass, against 77 differing cases/81
values in the baseline. It includes 21 actual SQRT→DIV sequences; flags and
VU retain their contracts. This is finite validation against third-party
observations; game progression, timing and performance need their own evidence.
[C47 scope](../evidence/ee-divunit-results.json).

On identical original input, one function per game agrees on every captured
register and all RAM; a second function per title retains strict numerical
differences. These are local comparisons without global state, physics or
timing acceptance.
[GoW I](../evidence/gow1-leaf-state.json) · [GoW II](../evidence/gow2-leaf-state.json).

The private C47 replay revalidates the second Hydra and transition into the
submerged ship area from a checkpoint. The original PCSX2 core reaches the
same area using its recorded pad input. Starting points and frames differ:
this is qualitative progression; state and timing remain open.
[Revalidation and cadence limit](../evidence/gow1-hydra-c47.json).

Normal C47/v7 snapshots were checked through continuous and resumed
1,200-frame intervals per game: entire final files, cycle counts and ten
post-split captures match. An input control detects actual differences.
This is finite internal consistency; independent PS2 comparison and
experimental GS state retain separate acceptance. [Method and limits](../evidence/game-state-roundtrip.json).

C46 checks 570 VIF cases and 164,224 bytes against published observations,
plus 84 own state/format contracts. The baseline differs in 58 cases.
This gate covers normal DMA transfers and registers, with first-lane STCYCL
signatures. Unmasked filling, partial consumption, chains/IRQs, concurrency
and timing remain open.
Telemetry for these segments records zero filling-write transfers among
31,189,204 UNPACK commands.
Private 2× replays retain all 57 images and GS inputs. EE CPU, RAM and
scratchpad match C45 snapshots; other sections differ in 11/14 bytes, without
field attribution. This does not establish entire-state equivalence or
window/audio acceptance.
[C46 evidence and limits](../evidence/vif-differential.json).

C49 checks 80 partial UNPACK VIF-register cases against the original core
and removes 48 NUM differences, retaining the prior 570 cases and 156 own
controls. Both games pass 600-frame GS/Metal boots at 2×; gameplay effects,
partial VU-memory visibility and timing remain open.
[Scope](../evidence/vif-partial-num.json).

V4_32 continuation adds 160 register/ROW/memory observations, with 46,144
bytes matching both original EE modes. Aborted-reset oracle history remains
separate; this gate changes no runtime and does not accept physical visibility,
timing or gameplay. [Scope](../evidence/vif-stream.json).

The CLIP gate adds 28 published VU0 reads and VU1 AOT/fast/exact projections.
All 9,280 bytes match, with registration/selection controls. FCGET observes
12 bits; this does not accept complete states, timing or games.
[VU scope](../evidence/vu-clip.json).

The Q-latency test checks 321 published VU0 vectors, VU1 projections and
input controls. The sequences reproduce reads before and after `WAITQ`.
Exception flags, complete state, and game timing remain open.
[C190](../evidence/vu-fdiv-delay.json).

Thirteen VU1 EFU instructions pass 208 published reads in AOT and both
interpreters, including 48 arctangent reads and 16 for `EEXP`. The
reference fixes the operands and observes the result after `WAITP`.
[C239](../evidence/vu-efu-exp.json).

Seven original sequences check P visibility across `WAITP`, the
`ESQRT` boundary, a dynamic jump, and `MSCNT`. The timing reference is
PCSX2 with microVU1. Physical-console latency and game progression
retain separate criteria. [C234](../evidence/vu-p-timing.json).

Both Metal 2× slot-4 replays retain cycles, PCM and memory cards in this
revision. The isolated ERLENG control reproduces the C191 snapshots and
captures. Game comparison remains scoped to these replays.
[C192](../evidence/vu-efu-vector.json).

In the 14,100-frame GoW I 1× replay, the current control and C45/C46 retain
117 equal captures, with matching final frame and cycle count. They differ in 33 bytes: one in FPR7
and 32 in EE RAM. The historical executable reproduces Hydra victory; the
current control still shows the Hydra active in the last compared capture (frame 65,280). The
first tested differing short revision is C23, without complete causality
assigned. Classification requires an independent reference; this does not
prove inability to progress or justify reverting corrections to satisfy an
old controller script. [States, media and frontier](../evidence/gow1-precision-replay.json).

Opt-in 1–8× scaling: components passed on Metal at every scale; real-load
scene captures of both games checked at 2×/3× and 4096×3584 at 8×.
**Above 1× is experimental.** C34 fixes eligible rendered-source bilinear.
C164 verifies synthetic UV/STQ point identity and perspective STQ at 2–8×.
[Sampling](../evidence/gs-point-triangle.json). GoW II's bathhouse
segment at 2× measured 47.9/47.8 FPS with audio failures on C34; the 60 FPS
target was not met. [Conditions and limits](performance.md#c34-upscaled-filtering-cost).
Dimensions and
native-grid equality do not certify enhanced
fidelity. Sustained speed, UHD presentation, multiple monitors and
Linux/Windows execution remain open.
[C26 evidence and controls](../evidence/internal-resolution.json).

Selected evidence: [GoW I](../evidence/gow1-shared-runtime.json),
[GoW I progression and current frontier](../evidence/gow1-progression.json),
[native beam replay](../evidence/gow1-beam-replay.json),
[native deck replay](../evidence/gow1-deck-replay.json),
[second Hydra and independent control](../evidence/gow1-second-hydra.json),
[GoW I saves](../evidence/gow1-save-cycle.json),
[GoW I interoperability](../evidence/gow1-save-interop.json),
[qualitative PCSX2 control](../evidence/gow1-reference-control.json),
[GoW II/saves](../evidence/gow2-save-cycle.json), [presentation](../evidence/gs-vsync.json).
Method: [differential testing](differential-testing.md).
Next gates: [plan](master-plan.md).
The [macOS candidate](distribution.md) packages the framework; ad hoc signing
and synthetic installation tests do not certify distribution or games.

GoW I: native macOS fullscreen with ⌃⌘F: entering/exiting confirmed by the user.
This cycle does not certify prolonged use, multiple monitors or AV sync.
[Evidence](../evidence/macos-fullscreen.json).

[C20: AppKit availability, controls and limits](../evidence/presentation-lifecycle.json).

C48 checks steady cadence in six CRT modes against the original core and
restoration of their events in own fixtures. It changes neither clocks nor
game code and does not close game timing/AV sync or the per-game matrix.
[Scope](../evidence/video-timing.json).

## Generalization test set

[M8](master-plan.md#m8--generalization) uses this test set.
All candidates below are **untested in this project**. The order is an
engineering recommendation to diversify mechanisms; GoW I/II stay in
regression. PCSX2 reports guide scenarios and investigation without
establishing that an issue remains in its current revision or in our runtime.

| Proposed order | Game | Mechanism and initial scenario |
|---|---|---|
| 1 | Jak and Daxter | VIF and EE/VU interaction: collect orbs at locations associated with the [VIF command report](https://github.com/PCSX2/pcsx2/issues/4759). Add movement, jumping and collisions along the same route. |
| 2 | Gran Turismo 4 — PAL, SCES_517.19 for the cited case | Loading, cadence and GS: race/replay and braking in license B-2. [Shadow/light report](https://github.com/PCSX2/pcsx2/issues/13921); the author stopped reproducing it in gameplay on a later revision while retaining the difference in the dump. |
| 3 | Metal Gear Solid 3 | GS/channel shuffle and post-processing, [documented by the PCSX2 team](https://github.com/PCSX2/pcsx2/discussions/4109). Compare scenes with effects active, transitions and HUD at 1× before raising resolution. |
| 4 | Shadow of the Colossus — SCUS_974.72 for the cited case | FPU, movement and GS effects. The [charged-attack drift report](https://github.com/PCSX2/pcsx2/issues/11528) includes hardware video indicating original behavior; preserve that movement when confirmed. |

For each title, record its edition/ISO and scenes before testing; start
without prior AOT, build through the CLI and reach gameplay. Check image,
audio/AV sync, controls and behavior, save/load through the menu and relaunch
from cache with the same card. This is the complete contract applied to each
game; the table's scenarios add mechanism-specific coverage.
Compare movement, collisions, camera, AI and animation alongside image and
sound. Record original cadence, FPS and execution speed separately: PAL or
30 FPS game logic does not receive a universal 60 FPS target.

Fix differences in the shared component and repeat prior-game regression.
Unexpected results require an independent reference before changing the
implementation: original behavior can include visual limitations, FPS
fluctuations and physics peculiarities.
