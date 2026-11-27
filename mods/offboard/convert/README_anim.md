# OffBoard convert part "anim" (order 10): SkaterOffBoardDB.abin, SkaterOffBoardLeftHand.abin, SkaterOffBoardRightHand.abin

C++ port of `mods/offboard/tools/data/anim_convert.py` with its default options (as `build_overlay.py` runs it).
The Xbox database is built first, byte-identical to the Python output, then `offboard_conv::pc_abin` (Skate1PC's
fmt_abin + the SelectionSpace addition) makes `state.files["data/anim/SkaterOffBoardDB.abin"]`; `state.clip_names`
= the sorted record names (= `clip_names.txt`). The two hand databases (session 34) go the same way into
`state.files["data/anim/SkaterOffBoard<Side>Hand.abin"]`.

## Files
- `anim_db.h/.cpp`: the parts of SkateToolkit `skate_toolkit/formats/abin.py` the tool uses: Database (records,
  hierarchy, clips / poses in the toolkit's map order: last record of a name, sorted by the name words read
  little-endian from the Xbox bytes), FastString36 names, decoders: VBR (`vbr_decode_part`, float32 as the toolkit /
  SkateNisViewer `abin_dump.exe`), RD (`rd_frame`), Skate 1 parts (`sk81_frames`, the toolkit's reading incl. its
  4/32768 translation step and frame size from bits 8..15), the toolkit's `quat_decompress` (double libm cos/sin,
  float32 products: numpy 2 casts the Python float to float32). Either byte order: the Skate 1 inputs are the
  player's PC files (fmt_abin swaps every field in place, so the values equal the Xbox ones).
- `anim_convert.cpp`: the part (compose / decompose onto the two RIG_TPOSEs, masks, QuatCompress with the 27-neighbour
  search, --rot-tol / --pos-tol greedy f32 switch, `align_rotation_storage` DP with Python dict order, part / clip /
  node records, the hand pose databases (`hand_poses` / `hand_database`), the Skate 1 hierarchy record swapped back to
  its Xbox bytes).
- `anim.cmake`: the fragment. `anim_check.py`: dev check of the VBR decode against `abin_dump.exe`.

## Inputs
Skate 3 `big/miscload.big`: `data/anim/OffBoard.abin`, `OnBoard.abin`, `SkaterLeftHand.abin` / `SkaterRightHand.abin`
(RD, 62 poses). Skate 1
`<game>/data/big/anim.big` (PC): `data/anim/animationDB.abin` (hierarchy, RIG_TPOSE, names for the collision check),
`SkaterLeftHand.abin` / `SkaterRightHand.abin` (45 hand poses), `SkaterFaceSim.abin` (face frame count check). No tables, no EA data in code.

## Bit-exactness notes
- numpy float64 arrays -> double in the Python's operation order; reductions over the last axis are numpy's pairwise
  sum from 0.0 (measured: `((a0+a1)+a2)+a3` for 3/4 elements, 8 accumulators for 16 / 45).
- `anim_convert.quat_decompress` runs numpy's own float32 sin / cos (loops_trigonometric.dispatch.cpp, Highway FMA3
  path, the one numpy 2.5.3 picks on this machine): ported as `np_sincos_f32` with std::fma, tabulated per yaw /
  pitch field. With the C library's cosf / sinf instead, 2872 bytes of the output differ.
- float64 atan2 / asin / acos / cos / sin / log are the C library's (numpy and CPython call the UCRT too).
- `struct.unpack('>f')` -> `pack` round trips are copied as bits (a signalling NaN would come back quiet: mirrored).

## Results (2026-11-27, retail Skate 3 copy <Skate 3 folder>, Skate 1 PC <Skate 1 install>)
- fresh Python run (OFFBOARD_OUT scratch) == the build reference (abin, clip_names.txt, errors.tsv, hand remap).
- 2026-11-28 (session 34, hand databases): C++ == Python for SkaterOffBoardDB.abin (48a803ed4309), SkaterOffBoardLeftHand.abin
  (f155537a4468), SkaterOffBoardRightHand.abin (ac79d86f7e8c), clip_names.txt, hand_pose_keys.tsv; with step 2 (aim):
  LeftHand 8e435bd0a166, RightHand c514be29d49e, identical.
- C++ Xbox file sha1 4f96a0c5b3512789bf53573c81c0e792587c775f == Python; PC file sha1
  8df8a64d5c1445320ff1c06019a3f7a408e5f4eb == the overlay's; clip_names.txt and hand_pose_remap.tsv identical.
- VBR decode: all 665 clips bit-identical to `abin_dump.exe` (`OFFBOARD_ANIM_DECODE_DUMP=<file>` then
  `python anim_check.py <file>`).
- time: ~1.2 s warm (4.2 s first run, cold file cache) vs 52 s for the Python.

## Reports
Written into `ctx.scratch/anim/` (kept with `--keep`): the Xbox `SkaterOffBoardDB.abin` and hand databases,
`clip_names.txt`, `hand_pose_keys.tsv`, `report.txt`. Not ported: `errors.tsv` / `report.md` (measurement only: decode of the written
records, error statistics; they do not affect the output).

## Open
- Other machines: the output depends on the UCRT's double atan2 / asin / acos / cos (as the Python did); numpy's
  float32 sin / cos are reproduced exactly on any CPU (std::fma). Values decide only tie-near QuatCompress choices and
  thresholds, so a CRT that differs in the last ulp would rarely change bytes, but it is not proven.

## Hand poses (session 34)
Skate 1's hand pose clips have 45 poses, Skate 3's 62; Skate 3's off-board clips key pose 45 (the hand curled round the
deck edge while carrying: 495 right-hand + 58 left-hand keys) and 51 (3). Until session 34 the converter replaced those
keys with the nearest Skate 1 pose (34, an open hand). Now the keys are kept and `SkaterOffBoard<Side>Hand.abin` holds
Skate 3's poses 45..61 as Skate 1 hand clip values (clip `OB_POSES`, one part, f32 rotations of the 17 bones, no
translations, Skate 1's hand hierarchy record); hook H54 registers them after Skate 1's poses. The values: Skate 3's raw
rotations (re-basing onto the RIG_TPOSEs as the body does is 28 / 58 degrees per finger off Skate 1's own poses on the
45 shared poses, the raw values 7), mirrored for the right hand (quaternion x, y negated: Skate 1 stores the right hand
mirrored, Skate 3 the left hand's values), times a constant per-bone correction measured over the shared poses (the
normalized sum of conj(m(q83)) q81, sign-aligned): 34 / 25 / 15 degrees for the wrist / thumb bones, 2-7 for the fingers.
Then (step 2, after the user saw the fingers through the deck) each finger bone with a child is turned, root to tip,
by the shortest rotation that points it (Skate 1's bone, from Skate 1's joint) at Skate 3's child joint (Skate 3's rig +
pose) in the wrist frame: the presentation draws only rotations with Skate 1's finger lengths, and Skate 3's board is
held where Skate 3's fingers are. Plain-float arithmetic in a fixed order in
both tools. `hand_pose_keys.tsv`: the keys past Skate 1's poses.
