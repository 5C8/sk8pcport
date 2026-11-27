# High Cam (mod)

Skate 3's "High Cam" camera option for Skate 1: OPTIONS / pause menu > SETTINGS > MODS > HIGH CAM: ON / OFF.

**Scope: High Cam is exactly Skate 3's high on-board camera, nothing else.** It changes the camera only while the skater
is on the board. Off the board (the OffBoard mod's states) the camera is always the OffBoard mod's, Skate 3's normal
off-board camera, whether High Cam is on or off: Skate 3's high graph has its own off-board shots (high_offboard_ground,
high_runout), and they are deliberately not used.

## What Skate 3 does

The reference is retail Skate 3 (the TU default.xex, recompiled as skate3recomp); the mod was first built against the
dev build sk83_na_m, whose camera code and data differ (see "Retail Skate 3" below). Skate 3 (sk83_na_m) has a profile setting for the camera height (festate_options.cpp, 0x82755868: profile settings
+180 = 1 "Camera_High" / 0 "Camera_Low"). CameraManager (0x82695AA0) copies it into the camera options every frame,
and the camera state graph `script/camera/Default_cameragraph.xml` picks one of two included graphs with the
condition IsCameraTypeActive (0x830E58A0): `cameragraph_low.xml` (type 0, the default) or `cameragraph_high.xml`
(type 1). The two graphs have the same states and differ only in the shots (vault class camera_shots) they choose:

| state (both graphs) | low shot | high shot |
|---|---|---|
| OnBoard/Ground/Forwards (and Turning, Road, OllieAnticipation, which the high graph does not have) | bl_chase, bl_turning, bl_road... | bl_high_chase |
| OnBoard/Ground/Manual | bl_manual | high_manual |
| OnBoard/Air (all but LowOllie and re-entry) | bl_air | bl_high_air |
| OnBoard/Grinding (ledge left / right / default) | bl_grind_ledge_*, bl_grind | high_grind_left / high_grind_right / high_grind (retail; sk83 offered both side shots on every grind) |
| OffBoard/Default | offboard_ground | high_offboard_ground (not used: see Scope) |
| OffBoard/RunningOut | runout | high_runout (not used: see Scope) |

## What the mod does

Skate 1 has one camera graph, close to Skate 3's low one, with its shots in `camera\Default_definitions.lua`. The
mod keeps Skate 1's graph and, while switched on, offers Skate 3's high shot wherever Skate 1's graph offers the
shot it replaces (`src/highcam.cpp`, kShotMap). The high shots are Skate 3's camera_shots rows converted to Skate 1
Lua shots (`data/script/camera/highcam_definitions.lua`, built from the player's Skate 3 copy, see Build / data), loaded
into the same shot database after Skate 1's file. Switched off, nothing is offered differently: stock Skate 1.

Off the board nothing of this mod acts (`src/highcam.cpp` SkaterOffBoard: a physics state of the OffBoard mod, 800 and up,
so it is never true without that mod). The off-board shots are never mapped, the high-shot weight that drives HC6 / HC7 /
HC10..HC15 blends to 0 with the shot transition into the off-board shot and at the latest within 0.5 s (an S curve; the
off-board shots that clone the previous one would otherwise keep it), the drop predictor (HC8 / HC9) runs no tests and
its offset returns to 0, so the on-board high camera blends into the normal off-board camera at a dismount and back at a
mount, and switching High Cam while off the board changes nothing.

Hooks in Skate 1 (marked `// MOD(highcam)`, listed in `skate1_hooks.diff`):

| hook | file | what |
|---|---|---|
| HC1 | main/sk8appman.cpp | OnBoot: register (mods.ini `highcam = on|off`, `--mod highcam=on|off`, MODS row), data overlay |
| HC2 | camera/controllers/game/ShotDatabase.cpp | Load: the high shot file into the same database |
| HC3 | camera/controllers/game/ShotManager.cpp | AddShotChoice: the high shot for the low one (and the offered names kept) |
| HC4 | camera/controllers/game/ShotManager.cpp | UpdateTime: when the setting changed, the kept names are offered again (live switch); the high-shot weight (off board: to 0) |
| HC5 | camera/controllers/game/ShotManager.cpp | SetShot: the transition Skate 3's high graph uses leaving the previous state (retail: air 1.0 s, re-entry air 0.5 s, LowOllie 0.5 s, grinds 0.3 s; into grinds 1.0 / 0.5 s) when Skate 1's graph gives none (the manager is passed to tell re-entry airs apart) |
| HC6 | camera/controllers/game/GameCameraController.cpp | anchor update: while a converted high shot plays, the skateboard anchor moves 0.7 m down the up vector (Skate 3's 0.3 m arm pivot instead of Skate 1's 0.5 + 0.5), and a change to the grind anchor takes the new anchor point at once without a velocity (Skate 3's CameraMan::UpdateRigSubjectMatrix; Skate 1 blends the anchor points over up to 0.5 s) and flags HC14; other anchor changes carry the gap over 0.5 s |
| HC7 | camera/controllers/game/FrameComposer.cpp | CalculateReferencePoint: x the high-shot weight, the board point is the deck itself (Skate 1 keeps it from rising above the last ground position; retail frames the deck) and the board / grind point move 1.0 m along the up vector (Skate 3's ReferenceBoardOffset) |
| HC8 | camera/controllers/game/GameCameraController.cpp | UpdateRig: runs Skate 3's drop predictor (`src/droppredictor.cpp`) for the converted chase shots |
| HC9 | camera/controllers/game/Rig.cpp | UpdateCameraPositioner: the drop predictor's elevation offset added after the elevation tracker (as Skate 3's rig elevation offset) |
| HC10 | camera/controllers/game/Rig.cpp | UpdateCameraPositioner: binds the positioner to this camera for the update (a converted high shot plays?) with Skate 3's collision starts (centre of mass, head, root + 0.15 m up) |
| HC11 | camera/controllers/game/logicalcamerapositioner.cpp | AttemptPositionCamera: while a converted high shot plays, Skate 3's arm test (`src/armcollision.cpp`: lines from the collision starts, not from the lowered pivot; any clear line keeps the camera) |
| HC12 | camera/controllers/game/logicalcamerapositioner.cpp | PositionCamera: no move to the avoidance heading / elevation for a too-close camera while HC11 runs (Skate 3 has none) |
| HC13 | camera/controllers/game/logicalcamerapositioner.cpp | UpdateDistanceTracker: while HC11 runs, nothing more (retail's arm tracker already ran before positioning, HC14) |
| HC14 | camera/controllers/game/Rig.cpp, logicalcamerapositioner.cpp | UpdateCameraPositioner (with HC10) / Update before PositionCamera: on a change to the grind anchor (and when High Cam is switched on live) Skate 3's Rig::UpdateAnchorChange: heading, elevation and arm re-derived from the camera (moved on by its last step unless it collided) to the new anchor, trackers at rest; otherwise retail's arm tracker (both ways, speed 7 / acceleration 10 / smoothing 0.8) before this update's position, from the arm a colliding camera snapped to |
| HC15 | camera/controllers/game/Rig.cpp | CorrectElevation: while HC13 runs, the arm it tracks instead of the requested one; during a live switch on, the bias that keeps the low shot's side at the camera's elevation from the high pivot |
| HC16 | camera/controllers/game/Rig.cpp | UpdateReferenceHeight: retail's reference height follows its target at once (Skate 1 / sk83: 0.3 per update, grinds 0.05) x the high-shot weight |
| HC17 | camera/controllers/game/shotinstance.cpp | GetBlendRawValue (speed): for the converted shots retail's |velocity . forward| (Skate 1: the subject speed) |

## Matching Skate 3's framing

Measured 2026-11-23 with the presented camera matrix of both games (Skate 3: CameraPresentation, vtable 0x821E1BE0,
current CameraFrame; Skate 1: the camera presentation matrix), on board standing with the high chase shot:

| | distance behind the deck | height above the deck | pitch |
|---|---|---|---|
| Skate 3 | 2.60 m | 1.80 m | -14.1 deg |
| mod, shots converted as is | 2.80 m | 2.08 m | -34.3 deg |
| mod, with the rig compensation | 2.60 m | 1.80 m | -14.9 deg |

Skate 3 hangs the arm 0.3 m along the board's up axis and looks at the deck + ReferenceBoardOffset (1.0 m on every high
shot, also along the up axis); Skate 1's rig hangs it from the deck + 1.0 (anchor 0.5 + rig YOffset 0.5) and looks at the
deck itself. Session 8 compensated this in the converter (arm / elevation / FramingY), which only holds on flat ground: up a
quarter pipe the up axis turns towards the camera, and the camera dropped to 0.74 m above the deck and pitched to +4 deg at
take-off (hdm1; Skate 3 eqp1: 1.42 m, -23 deg). Since session 11 the hooks HC6 / HC7 move Skate 1's pivot and reference
point to Skate 3's while a converted shot plays (a weight per camera that follows the shot transitions; shots that clone
the previous one keep it), and `tools/build_highcam_data.py` only undoes Rig::CorrectElevation (Elevation = e + asin(0.5 cos e
/ L)); arm, framing and the rest are Skate 3's values. Skate 1's graph also maps
LowAir (re-entry, Air_Up) and its airborne BL_GrindExit to bl_high_air, as in Skate 3's high graph (sk83's GrindingDefault
offered both side shots on every grind; retail's offers high_grind, session 31).

## Retail Skate 3 (session 31)

Measured in retail Skate 3 (skate3recomp, `Camera Angle: High` in Video Settings) with a read-only sampler of the Iris
camera (vtable 0x8232A830, matrix at +16) and the player (PhysicalPlayerHiLOD vtable 0x82328688, PPI +0x70C, deck +0x70):
standing / rolling on flat ground 2.43-2.80 m behind the deck, 1.75-1.80 m above it, pitch -12..-14 deg (standing 2.60 /
1.80 / -14.1, the same as sk83). The mod after session 31b: standing 2.60 / 1.80 / -14.2, rolling 2.60-2.79 /
1.79-1.80 / -14.0..-14.3; switching High Cam on live, the camera rises from 0.48 m (retail from 0.52 m). Retail's camera code differs from sk83's in what the mod ports (static comparison of the
listings, retail addresses in the sources):

- Drop predictor (droppredictor.cpp): the target is the angle down to the largest drop ahead (at most 70 deg, used from
  15 deg), stepped by 0.1..1.6 deg per update and scaled by 0.9..1 at speed; sk83's curves / tracker / 0.5 deg cap are
  gone. The clear-path line has a 0.01 m radius.
- Collision (armcollision.cpp): no push-out / retry of a start that is hit; a lift raises the arm when the ideal camera
  position is blocked within 2.5 m; the elevation is clamped to +-80 deg; the anchor change leaves the drop and lift
  offsets out of the rig elevation.
- Reference height (HC16): follows at once.
- Graph: default grinds use retail's `high_grind` (in 0.5 s), ledge grinds one side shot each (in 1.0 s), all grinds
  leave with 0.3 s (sk83 0).
- Data: retail's bl_high_chase tree (incline -> down (speed) / flat / up -> left / right leaves, 18 shots), grind arm
  2.9 m, air elevation 10 deg, downhill arm 3.5 m; the converted shot list is read from the overlay's shot file.

Session 31b also ported: the speed blend (HC17), the anchor-change camera extrapolation and the arm tracker before
positioning (HC14), the lift's sign flip (on the ground with the right stick pulled down past 0.2 the lift lowers the arm:
retail reads Iris::Subject::GetLookStickPosition, subject +480), the re-entry airs' 0.5 s transitionOut (HC5), the
look-at point (HC7: the 1.1 deg pitch difference standing was Skate 1's ground clamp of the board point, ~5 cm low) and
a live switch on without the dip (Skate 1's low camera hangs from a 1.0 m pivot at -16 deg; the rig is re-derived around
the high pivot at the switch and the low shot's side keeps the camera's elevation, HC14 / HC15).

Session 31c, air spins: the camera turned with 180 / 360 spins and swung the wrong way after the landing. Skate 1 does
not blend a shot's Heading through a blend tree (ShotInstance::UpdateBlended keeps the parent's own), and the shots that
clone the current one (LowOllie, the landing blend back from it) took the blended parents' own heading, 0 deg: the camera
was asked to the front of the skater for the whole air. Skate 3 slerps heading / elevation through its blend trees and
its compass (CameraCompass, retail 0x82DF39B0 / 0x82DF3FA8, the same velocity / trajectory heading as Skate 1's) never
follows the board's spin, so the converter now gives the blended parents their leaves' heading too (the mean direction).
spin2 -> spin3 (s12_drop, ollie with the left stick, ~180 deg spin, landed fakie): the requested heading stays behind the
velocity through the air (was 180 deg off), after the landing the camera follows the velocity (up to 29 deg behind while
it turns 44 -> 83 deg) instead of first swinging 58 deg the other way.

## Build / data

- Built when `SK8_MOD_HIGHCAM=ON` (the default; `cmake -DSK8_MOD_HIGHCAM=OFF` leaves it out).
- Data: Skate 3's values are not shipped. The player builds the overlay from their retail Skate 3 copy with
  `sk8convert --skate3 <Skate 3 .iso | folder>` (the data step `mods/highcam/convert/highcam_data.cpp`, registered as
  `highcam`; `--only highcam` builds only this one). It writes `<install>\data\mods\highcam\` = `highcam.index` +
  `data\script\camera\highcam_definitions.lua` (the converted shots) + `data\script\camera\highcam_droppredictor.txt`
  (Skate 3's camera_droppredictor row "default" and the shots that use the predictor, read by `src/droppredictor.cpp`
  at boot). It reads only retail `big/db.big` (camera_shots, camera_droppredictor, the schema summary report) and the
  vault name table `tools/highcam_names.txt` (identifiers, no values; made once by `tools/make_highcam_names.py`), and
  nothing of the OffBoard mod, so either mod builds and works without the other.
- `tools/build_highcam_data.py --out DIR` is the Python reference of that step (byte-identical output; dev tool,
  `--out DIR --deploy <install>\data\mods` copies a build into an install).
- The data counts as loaded only when the overlay lists files, the shot file is there and the drop predictor file
  parses (every value present); otherwise the mod stays inactive and the drop predictor never runs.
- Default OFF, like Skate 3. The shots are loaded at boot whatever the setting, so the MODS row switches the camera
  live (in game, and on returning from the pause menu): each camera's last offered shots are offered again with the
  new mapping and the camera moves with the chosen shot's own transition, as Skate 3's graph does when its option
  changes. Test runs can flip it with HIGHCAM_TEST_TOGGLE="s1,s2,..." (seconds after the first camera update).

## Removal

1. Delete `mods/highcam/` (keep `skate1_hooks.diff` first) and `data\mods\highcam\` in installs.
2. `git apply -R mods/highcam/skate1_hooks.diff` (or delete every `SK8_MOD_highcam(...)  // MOD(highcam)` line).
3. Reconfigure and build: a hook left behind does not compile.

Both mods: remove OffBoard first (its README), then High Cam with `skate1_hooks.no_offboard.diff` in place of
`skate1_hooks.diff` (the same hooks, made against a tree without OffBoard: two High Cam hooks sit next to OffBoard
hooks, in Rig.cpp and sk8appman.cpp, so the normal diff no longer matches there).
