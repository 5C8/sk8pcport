# OffBoard (mod)

Skate 3's off-board mechanics in Skate 1: Y gets off the board (stand / walk / run / jump), Y gets back on.
Port notes: `docs/PORTING.md`.

## Build

The mod is built when `SK8_MOD_OFFBOARD=ON` (the default; `cmake -DSK8_MOD_OFFBOARD=OFF` builds stock Skate 1).
`SK8_MOD_OFFBOARD_PORT` (default ON) builds the ported decomp sources listed in `port_sources.txt`.

## Data

The mod's data is a folder next to the game's data: `<install>\data\mods\offboard\`. It is made from Skate 3's
animations, graphs, vault rows and sounds, so it is **not shipped**: the player builds it once from their own copy of
Skate 3 for Xbox 360 (disc image `.iso`, XGD2 / XGD3, or the game folder with `default.xex` + `data\`):

    sk8convert.exe --skate3 "<Skate 3 .iso or folder>" [--game <folder holding data\>] [--only offboard]

`--game` defaults to sk8convert.exe's own folder (the install, whose `data\` holds the converted Skate 1 data that the
step also reads). The same command builds the High Cam mod's data. It takes a few seconds and writes
`data\mods\offboard\` (10 files + `offboard.index` + `skate3_source.txt`); an earlier copy is replaced.
`sk8convert.exe skate3-info <copy>` only checks a copy.

Accepted copies: Skate 3 retail for Xbox 360 (May 2010 disc, title id 454108E6; its title update changes no data
file) with unmodified `data\big\miscload.big`, `data\big\db.big` and `data\audio\audiofiles.big` (checked by size
and SHA-1, `mods/sk8mods/convert/mod_data.cpp`). Any other version or a modified file (e.g. a db.big rewritten by a
mod tool) is refused with the file that differs.

Without the data the MODS row shows `OFFBOARD: OFF (NEEDS SKATE 3 DATA)`, the mod cannot be switched on and Skate 1
runs as stock (the log says what to run).

In the game's first-run window: after the Skate 1 import the window offers "Skate 3 (optional): for the OffBoard
and High Cam mods" (pick the Skate 3 disc image or folder, or Skip); it runs the same step and shows the check's
message when a copy is refused. `sk8.exe --skate3-data` opens that step on its own later. A new first-run import
of Skate 1 replaces `data\` and with it the mods' data; the window offers the Skate 3 step again after it
(docs/first_run_import.md, "The mods' optional Skate 3 step").

Code: `convert/` (C++ port of the Python tools, parts anim / vault / graph / audio, `convert/README_*.md`), framework
`../sk8mods/convert/`. The Python tools in `tools/` stay the developers' reference: `tools/build_overlay.py` builds the
same files byte for byte from the same inputs (see `tools/README.txt`).

## Switching it on / off

- In the game: OPTIONS / pause menu > SETTINGS > MODS > OFFBOARD: ON / OFF (saved in `%APPDATA%\Skate\mods.ini`).
- For one run: `sk8.exe --mod offboard=off`.
- Switched off at boot: nothing of the mod is loaded (no overlay, vault, animations or sounds) and Skate 1 runs as
  stock. Switched on later in the same run: takes effect at the next start (`ON (RESTART)`).

## The off-board camera

Off the board the camera is this mod's: Skate 3's normal off-board camera (`src/camera/camera_offboard.cpp`, hooks
H27..H34 and H42..H44). It follows the skater only, never the board: anchor = the skater's damped centre of mass,
subject = the skater's effective root, look target = the centre of mass; the camera's board point, the compass input
and the signed subject speed come from the skater too, so a dropped, thrown or carried board pulls nothing. At a mount /
dismount the on-board anchor is handed over to the skater's (or back) over 0.5 s. The High Cam mod does not change it:
High Cam is the on-board high camera only (`mods/highcam/README.md`, Scope); the off-board camera is the same whether
High Cam is on or off.

## The world around the off-board skater

Skate 1's world systems follow `Actor::GetPosition` / `GetTransform`. These are the streamer focus, the living world's
census (it spawns cars and pedestrians around that point and unloads them beyond 120 m / 90 m, with no view test), the
pedestrians' reactions and the mini map. In Skate 1 that position is the board. Retail Skate 3's Actor answers with the
skater's root instead (PhysOut_Skeleton root matrix). Off board, a dropped or thrown board is left behind, and once the
skater walks away it is hidden 1000 m above him. Before this hook, every car and pedestrian then unloaded at once, even
ones in view right next to him. Hook H50 (`glue/world_focus.cpp`) makes the Actor answer with the skater's root while he
is off board, and in a wipeout that began off board, as retail does. On board, Skate 1's answer is unchanged. In such a
wipeout the ragdoll's root follows the body's centre of mass, not the board, as in retail (H52). Test
trace: `OFFBOARD_TRACE_WORLD=1` (2 = also root and board every update), `glue/world_trace.cpp`.

## The hands off the board

Skate 1's hand poses are a library of 45 per hand; Skate 3 has 62, and its off-board animations grip the carried board
with pose 45 (fingers curled round the deck edge). The converter writes Skate 3's poses 45..61 as Skate 1 hand poses
(`data\anim\SkaterOffBoardLeftHand.abin` / `SkaterOffBoardRightHand.abin`) and hook H54 registers them after Skate 1's,
so the off-board clips keep their pose numbers; Skate 1's own animations never use them (on board unchanged). Without
the hand files the mod still runs, with Skate 1's open hand. Gestures (D-pad) while the board is carried play Skate 1's one-handed gesture on the
free hand and the board hand keeps its grip (hook H55; the user's choice, not retail). Skate 1's one-handed gesture
clips also key the busy hand (pose 0, an open hand), so while the board is carried the gesture channel's blend leaves
that hand's pose stream out and the grip stays through the whole gesture (hook H57, ChannelBlend::EvalBlendPose,
session 37b; trace `OFFBOARD_TRACE_GRIP=1`).

Off board the animated board follows the hand that holds it, as in retail Skate 3 (Skeleton::UpdateOffboardAdjust,
retail 0x82BD8F10; session 38): every update the board is offset by the hand bone relative to its
`RightHand_Reparented` / `LeftHand_Reparented` target (where the animation puts the hand on the board; the left hand
when the animation is mirrored), so the board's grip point sits on the hand as Skate 1's arm draws it (the hand bone's rotation on Skate 1's
rig_Tpose bone lengths, as SkaterPresentation draws it; the clips keep Skate 3's arm, 2-3 cm off; session 38c,
`OFFBOARD_TEST_ANIMHAND=1` = the animated hand). Without it the
board followed the clip's board bone: picking the dropped or thrown board up (LT / RT) drew the board 0.2-0.3 m from the
hand for about 0.3 s, and a fast dismount up to 0.24 m for a few updates. It runs in H09 before the landing-on-deck
adjust, as retail's ProcessData; no hook lines (all in `mods/offboard`, glue/physics_hooks.cpp). Test switch
`OFFBOARD_TEST_NOHANDADJUST=1` (the old behaviour), trace `OFFBOARD_TRACE_PICKUP=1`.

Picking the board up with LT / RT plays retail's retrieve: the hand reaches out open (Into / Cyc, hand pose 5), the board
flies into it at the carry grip spot, and the Out closes the hand into the grip (pose 45) and lowers the board into the
carry over 10 frames before it blends out (ToggleBoard's play-out uses IChannelAnimatable::TimeElapsedInChannel = the
channel animation's own time, as retail 0x82D1D4B8; session 38b). Test switch `OFFBOARD_TEST_OLDELAPSED=1` (the old
measure, which cut the Out and the drop / throw play-out on their first update).

## Walls, gates and narrow openings

Off the board the walking skater is kept out of walls by two collision proxy parts that follow him (sk83 / retail parts
24 and 25), and the Biped steers / slides on what stops them (`src/glue/proxy_collision.cpp`). Their sizes and places
are retail Skate 3's (session 35): the outer part, radius 0.36 m, at 0.95 m above the ground under the COM one update
ahead (Biped::UpdateProxyCentre, retail 0x82D80548), the inner one, radius 0.23 m, 0.54 m above it while walking
(Skeleton::UpdateProxyTransform, retail 0x82BDE310). The mod had sk83_na_m's (Dec 2009) 0.6 m / 0.3 m parts at 1.25 m:
the skater could not pass an opening narrower than 1.2 m and stopped on the sides of gates that he walks through in
Skate 3. Test trace: `OFFBOARD_TRACE_WALL=1` (per update: root, both part centres, push-outs). No hook lines: all in
`mods/offboard`.

## Getting on in the air

Off board Skate 1's post-physics foot IK does not run (hook H56, Skeleton::UpdatePostPhysics_PostWipeoutCheck), as in
retail Skate 3, which skips it in the off-board category. Skate 1's deck push-out there kicked each foot about 0.2 m
off the board for one or two updates while the air-mount animation put it on (session 36). It is also skipped in the air
that follows any mount, where retail has its feet IK on, and the feet IK starts fully blended when that air lands: the
feet no longer jump when the board of a walk / run / air mount meets the ground (session 36b). On board it is unchanged.

## Landing on the dropped or thrown board

Jumping onto the board (803 LANDINGONDECK) blends the animated board onto the physics deck while the skater falls onto
it (sk83 Skeleton::UpdateLandingOnSkateboardAdjust, run in hook H09). It reads the deck from the board body: Skate 1's
PPI deck is only written later in the update, and reading it early lifted the board by the world height wherever the
ground is below y = 0, so the mount threw the skater 50+ m into the sky (session 37). Test switch
`OFFBOARD_TEST_OLDLODADJ=1` (the old read).

## Memory

The mod's data comes out of Skate 1's fixed MainHeap (`scaffold/core/memory/memcategoriessetup.h`, 0x8E00000 = 142 MB).
Measured 2026-11-22 with the player's launch (play bat: windowed 1280x720, the player's video.ini with MSAA 8, saves and
cache), category totals of MainHeap when the world streams in:

| | mod OFF | mod ON | difference |
|---|---|---|---|
| MainHeap in use | 140.7 MB of 142 MB | out of memory (605 KB request, 905 KB free) | |
| Anim category | 19.3 MB | 31.6 MB | +12.3 MB (SkaterOffBoardDB, 13.0 MB file) |
| Audio category (AudioHeap, a separate heap) | 26.8 MB | 28.3 MB | +1.5 MB (offboard.big; AudioHeap has room) |
| Attrib / AssMan | | | +0.06 MB |

Hook HC5 (two marked expressions in memcategoriessetup.h) gives MainHeap 24 MB more (the 12.3 MB plus the graphs,
the per-player systems, fragmentation and margin) and the Anim category budget 13 MB more, only in a build with the
mod. A build without the mod keeps the stock sizes. The offscreen test setup (no video.ini, empty saves) stayed just
under the stock limit, which is why the bring-up runs never hit it.
Since the round 5 performance merge (2026-11-23) the PC stock MainHeap is 0xCE00000 = 206 MB (the port's own containers live there too); HC5 adds its 24 MB on top of that on PC and on top of 142 MB on console.

## Removal

1. Delete `mods/offboard/` (keep `skate1_hooks.diff` first) and `data\mods\offboard\` in installs. The mod's
   data step in sk8convert (`convert/`) goes with the folder: the converter globs `mods/*/convert/*.cmake`.
2. In the tree: `git apply -R mods/offboard/skate1_hooks.diff` (or delete every `SK8_MOD_offboard(...)  // MOD(offboard)`
   line part: `git grep -n "MOD(offboard)"`).
3. Reconfigure and build. A hook left behind is a compile error (the macro is gone), so a complete removal is
   checked by the compiler.

Both mods: this one first, then High Cam with `mods/highcam/skate1_hooks.no_offboard.diff` (mods/highcam/README.md).
