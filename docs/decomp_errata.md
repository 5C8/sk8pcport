# Decomp errata (sk8_na_zd "matching" decompilation)

Errors in the third-party decompilation (`source/`) that a compiler cannot catch: wrong
literals and constants. The binary is the authority. Each entry: file:line (in this tree, after
the fix), what the decomp had, what the binary has, and the evidence address in the zd image.

## Which binary

* `<Skate 1 2007-10-11 build>\sk8_na_zd.xex`, decrypted with `rexglue dump-xex` to
  `out/zdimage/sk8_na_zd_82000000_02DC0000.bin` (flat image at 0x82000000; .rdata 0x82000400,
  .text 0x827B4400-0x844AFB56, .data 0x844B0000; PE time stamp 2007-10-12, linker 8.0).
  Its build stamp is **"10/11/2007 4:30:02 PM", changelist 372777**.
* The decomp's own `kBuildDate` is "10/10/2007 10:45:15 AM", same changelist 372777: **the
  decomp's `// 0x8XXXXXXX` comments come from a different zd link of the same source** (a day
  earlier). They are not f-build addresses either (the f image ends at 0x832A0000; the comments
  run to 0x8445F064). In this image the comments do not land on function starts.
* The code is the same changelist, so functions are identical modulo relocation; only the link
  order differs. `tools/decomp_verify/addrmap.py` maps comment addresses onto this image:
  anchors = a literal used by exactly one decomp function and referenced by exactly one image
  function (12,989 after dropping outliers and static-initializer cross-overs), then delta runs
  between agreeing anchors, a size signature (gap to the next comment == pdata length), and
  iteration. Result: 5,006 anchor + 34,976 bracketed + 164 sized = **40,146 of 62,168** comment
  addresses mapped with confirmation (4,273 more "nearest", not used for findings).
  Check: 12,152 / 13,126 (93%) of the literals of anchor-mapped functions are referenced by the
  mapped image function (the rest are mostly literals of file-scope statics attributed to the
  function above them).

Every address below is the **image** (10/11) address of the function, with the decomp's comment
address in brackets.

## Fixed

### Behaviour (game logic)

| file:line | decomp | binary | evidence |
|---|---|---|---|
| sk8/code/physics/skeleton/physicsskeleton.cpp:1612 | `kJumpName("DANGERZONE!")` | `"jump"` | commit e2426a5 (no jump ever started) |
| sk8/code/state/content/MotionGraphBehaviours.cpp (SetPushCoefs::Ramp) | `isNorm = false` | `li r6,1` (true) | commit e2426a5 (pushes ~10x too weak) |
| packages/Apt/2.03.00/source/Apt/AptActionInterpreter.cpp (`_doEnumerate`) | `stack.Pop()` (releases) | only drops the stack count | commit 35cf055, sk8_na_f 0x829B602C (double release, map screen crash) |
| sk8/code/presentation/livingworld/livingworldpresentitymanager.cpp (`UpdateLivingWorldPresentationEntities`, 3 sites) | `Matrix44AffineFromQuaternion(Transform.quat)` (rotation only) | position row loaded too (`FromQuaternionTranslation(quat, pos)`) | commit cbc94d0, sk8_na_f 0x82700F34 / 0x82700F88 / 0x82701288 (every car, pedestrian and prop at the world origin: culled) |
| sk8/code/ai/pathcontroller.cpp (`PathController::PathController`) | no initializer list: `mPath`, `mFilter`, `mTrickPatternNextTrickIndex` left as the heap's new-block fill (StompAllocatorLite: low byte of the time base, e.g. 0x42424242) | cleared before the body (`stw r11 = 0` to this+0xAC4..0xADC: mPathID, mPath, mFilter, mTrickPatternNextTrickIndex) | zd 0x827F81C0..0x827F81D8, f 0x82202D54..0x82202D6C. A new AI controller's first PreUpdate saw `mFilter != filter`, called FindNewPath, whose "no path in radius" fallback printed the name of the unset `mPath`: access violation at 0x42424242 (playtest crash 2026-11-21, after a teleport respawned ambient skaters) |
| packages/ICE/2.95.00/ICE/runtime/common/ICEManager.cpp (`ICEManager::Update`, assembly take with sub-takes) | `subTakeTime = scene->GetTimeElapsed() / GetLength() - TAKE_START` (the assembly take's length) | `/ GetSubTakeLength()`: zd 0x8398C8B4..0x8398C8F0 [0x8393E410] loads the divisor from the take's `pSubTakeData` (+0xC, then its length +0xC) before `fdivs f13, f1, f31`; the non-assembly branch (0x8398CA18) reads `pTakeData` (+0x0); the editor's copy of the mapping (ui/iceauthor.cpp:1234) already divides by `GetSubTakeLength()` | NIS cameras made of cut sub-takes ran at subLength / assemblyLength of the scene clock (Haslam's tutorial: 35.07 / 30.34, 16 % fast) and each cut's `scene->SetTime(subParam * subLength)` jumped the characters to the camera's time; in between the camera drifted seconds ahead of the animated characters, so a skating pro was behind the camera, culled (user report 2026-11-21: "challenge cutscenes showing skating don't render the skater"). Code only, no data change |
| sk8/code/audio/music/musicsystem.cpp:984 (`FindMonoSongStringID`) | `strcat(.., "GARAGE_BAND_")` | `"ENV1CHAN_"` (shipped copy-paste bug, kept) | 0x82891BA8 [0x828C4780]: `addi r10,r11,0x61E8` -> 0x820361E8 "ENV1CHAN_", then the `sPartNames_garage_band` table 0x844B7CFC |
| sk8/code/physics/skateboard/physicsskateboard.cpp:481 (`SetHookDriveStrength`) | `57.6f` (0x42666666) | 0x42666667 = 57.600002f | 0x82ECBE30 [0x82D75B18]: `lfs` 0x821A8FF8 |
| packages/PlasmaSDK/3.5.0.0/source/playnowservice.cpp:784-794 (`PlayNowStatusResult`) | `"new" "active" "complete" "error" "cancelled" "deleted"` | `"NEW" "ACTIVE" "COMPLETE" "ERROR" "CANCELLED" "DELETED"` | 0x83448458 [0x83233B98]: 0x82363504..0x82363530 |
| packages/PlasmaSDK/3.5.0.0/source/theaterservice.cpp:1168 | `strcmp(mPlatform, "xbox")` | `"XBOX"` (the two later sites, 1461/1485, are lowercase in the binary too) | 0x83450BF8 [0x8323C338]: 0x82364AE8 |
| packages/massive/3.3.0.17/source/MassiveBenchmark.cpp:41 | `"CMassiveBenchmark"` (object name) | `"CMassiveBenchMark"` | 0x8241BAB4 (only spelling in the image) |

### Sync-log / debug names (CRC logs, debug draw)

| file:line | decomp | binary | evidence |
|---|---|---|---|
| sk8/code/physics/skeleton/physicsbonedrives.cpp:380 | `"driveParentId"` | `"mDriveParentId"` | 0x82EF4328 [0x82D9E0D8] |
| sk8/code/physics/states/teleporting.cpp:146 | `"teleportReady"` | `"mTeleportReady"` | 0x82F20E18 [0x82DCABC8] |
| sk8/code/physics/systems/physicstrajectoryselector.cpp:2006 | `"numTrajectories"` | `"mNumTrajectories"` | 0x82F2F8A8 [0x82DD9658] |
| sk8/code/physics/systems/headtracking.cpp:157 | `"eulerRot"` | `"mEulerRot"` | 0x82F3B2A0 [0x82DE5050] |

### Messages (log / assert text)

| file:line | decomp | binary |
|---|---|---|
| sk8/code/challenge/progressionmanager.cpp:665 | `mAllChallenges[challengeIndex]->mType` | `mAllChallenges[mChallengeIndex]->mType` (0x820A288C) |
| sk8/code/main/flow/States/StateViewTOS.cpp:149 | `online transaction1 for` | `online transaction for` (0x8216C1A0) |
| sk8/code/physics/systems/physicstrajectoryselector.cpp:770 | `through the traj has` | `through the trajectory has` |
| sk8/code/recipes/characterschema.cpp:835, 882 | `selectedMaterialValue variant` | `material variant` (0x83028B88 [0x82ED5808]) |
| sk8/code/be/map/be_map.cpp:126 | `%f, %f\n` | `%f, %f \n` |
| sk8/code/be/cac/be_cac.cpp:566 | `...database loaded` | `...database loaded?\n` |
| sk8/code/be/bestates/sidekick/bestate_sidekick.cpp:2031 | `...sending start memcard` | `...sending start memcard flow message\n` |
| packages/PlasmaSDK/3.5.0.0/source/transactor.cpp:168, 487, 493, 499, 527, 1006 | one space after `.` | two spaces (`found).  Dropping`, `Block.  ERR_...`, `is only %d.  You`) |
| packages/dataman/dev/source/datatracking/staticdatatracker.cpp:406, 415 | `*\tSDT::Serialization` | `*\tDataSystem::StaticDataTracker::Serialization` (0x824A30C0, 0x824A31E8) |
| packages/rwmovie/2.03.00-skate/source/imaadpcm/utils/cmn/flvimaadpcm.cpp:50 | `samplesLE or less` | `samples or less` (0x82327FD8) |

## 10/10 vs 10/11 differences

The 10/11 image and the data in <Skate 1 Xbox folder>\data belong together, so the code follows the
10/11 image where the 10/10 decomp differs. The 10/10 code stays in the source under
`#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (...) */`.

### Changed to match 10/11

| file | 10/10 decomp | 10/11 image | evidence |
|---|---|---|---|
| challenge/progressionmanager.cpp (`IsChallengeCoverageMoment`) | after the 14 photo challenges, `return Name == "jw_test_photo"` | `return false` | 0x82A8FDF8: loop over the table 0x844BD1D0 (14 x 4 bytes), falls out to `li r3,0`; no "jw_test_photo" in the image |
| main/debugmenus/fedebugmenu.cpp/.h (`cFEDebugMenu`) | "Test HUD" enum item (Show/Hide/Load/Unload of the HUD2 test component), member, addItem, `case kFEDMC_TestHUD` | no such item | ctor 0x82B2ACA8: 36 `addItem` calls (decomp 37), last item "Show PS3 Invite Chyron"; onCommand 0x82BBA640: `cmplwi r11,0x22` (cases 0..34, kFEDMC_TestHUD is 35) |
| livingworld/livingworldmanager.cpp (`Manager::Init`) | registers the GameTalk handler "LiveDevClient_LivingWorld" | no registration | 0x82C787A8 (references "LivingWorld Chase Manager"): the InitMemory virtual call, then the animation manager init; no GameTalk call |
| livingworld/debug/livedev.cpp | LiveDev GameTalk messages (PedCreated, LoSimUpdate, ... on "livedev" / "SKATE2_LivingWorld"), request handler | bodies absent; empty LiveDev member functions so the callers link | none of MSGTYPE, ReqPedRefresh, ReqCull, PedCreated, PedDestroyed, LoSimUpdate, PedAIStateUpdate, livedev, SKATE2_LivingWorld is in the image. Not decided: whether 10/11 keeps empty stubs or has no calls at the CensusMan / ILivingEntity / Pedestrian sites (same behaviour: the 10/10 bodies only send while GameTalk is connected) |

### The HUD: no HUD2 in 10/11 (changed, commit 3671fb1)

The 10/10 decomp has a HUD2 component system (`fe/hud2/`: HUDManager2, AptHUDComponent,
HUDFactory, TestComponent, MiniMap, MiniMapIconManager, TimerHUD, ObjectiveHUD,
HUDComponentsCmdTranslator) and four screen-table rows for it (TestHUD, MiniMap, TimerHUD,
ObjectiveHUD on hud2/*.swf). The 10/11 image has none of it, and neither has the final build
(`sk8_na_f`, whose map and PDB name everything; decrypted to `out/fimage`, flat at 0x82000000):

* gScreenTemplate in the image (0x844BDB50, first row "Ignore") ends with `{ "ESRB", "main/esrb.swf", 2 }`
  at 0x844BE1A4; gTransitionLUT follows directly. 136 rows; the final PDB's eSk8FEScreenState has
  Max = 136, Unknown = 137.
* No HUD2 source path, no "hud_component", "HUDComponents", "hud2", "TimerHUD"/"ObjectiveHUD" in the image.
* Instead both builds have the older front-end mini map, `fe_minimap.cpp` / `fe_minimap_icon_manager.cpp`
  (zd source paths `c:\mywork\sk82\main\code\fe\...`; f fe_lib.obj 0x82442120-0x82445A50,
  FrontEndMiniMap / FrontEndMiniMapIconManager / FrontEndMiniMapIcons / MiniMapIcon). HUD2's MiniMap
  is a move of that code (same cvars, textures, bodies; the icon manager's source lines are even the
  same). The decomp only had the types (fe_thumbnail.h, from the PDB).

What the 10/11 code does, now in the source (10/10 code kept under `#if 0` or as a same-line
`// 10/10 (HUD2): ...` comment where a `#line`-aligned file must keep its line count):

| site | 10/11 (evidence: sk8_na_f function by map name, zd for assert lines) |
|---|---|
| fe/fe_minimap.cpp, fe/fe_minimap_icon_manager.cpp (new) | FrontEndMiniMap: Initialize = the HUD2 Load body, Shutdown = Unload body, Update without the screen refresh, Update/InitializeMiniMapDistrict -> HudManager::RefreshMiniMap (f 0x82444478, 0x824444B0); no Show / Refresh / Load / Unload. Asserts on the zd lines (GenerateAssetHashTable 158/159, GetTileAssetHash 587/588: `#line 148`, `#line 585`; icon list 607 / print 629 unchanged). Sk8::FE::STANDARD_UV is defined here (the final map has one; fe_indicator.cpp's copy is `#if 0`) |
| fe/fe.h, fe/fe.cpp | `FrontEndMiniMap mMiniMap` at +0x0C0 (f PDB), `GetMiniMap()`; LoadCoreComponents / UnloadCoreComponents / Update call its Initialize / Shutdown / Update after the HudManager's (f 0x8243CE38, 0x8243CEFC, 0x8243C930); StartInGame InitializeMiniMapDistrict + HudManager::ShowMiniMap(true); WorldPainter district key -> UpdateMiniMapLook |
| fe/hud/hudmanager.* | `mbMiniMapShown`, `mbRefreshMiniMap` (f +0x59A/+0x59B); ShowMiniMap (f 0x8244B4D8: HUD base states 4 show / 5 hide, party play hides, single player and tutorial need the basic tutorials, other modes follow the profile option and do nothing when it is off; showing sets the refresh), RefreshMiniMap, GetMiniMapStatus; Update sends state 6 when a refresh is pending; CloseHUDs hides the map |
| fe/apt/aptrenderingintegration.cpp | the "MiniMapComponent" custom control draws `GetMiniMap()->Render` (f 0x82403FBC) |
| 18 bestates, progressionmanager (2), FrontEndManager | HUD2 MiniMap Show / Refresh / IsVisible -> HudManager ShowMiniMap / RefreshMiniMap / GetMiniMapStatus: 31 ShowMiniMap calls, 7 refreshes, 1 status in f, each in the same function with the same argument (tools: f callers of ShowMiniMap, stores to +0x12423 / +0x59B) |
| bestate_challenge101.cpp OnOutroDone | `ShowMiniMap(mMiniMapShown)` (f 0x82327024 loads +0x39); 10/10 `Show(true)` |
| bestate_followmechallenge.cpp | no timer / objective HUD (Load / Unload / Show / Refresh / SetTimerMode / SetFailed gone); Countdown sets its screen state before showing the map (f 0x82343C78) |
| Presentation.cpp (RegArena, UpdateDeferredArena, DRegArena), mapcmdtranslator, skatejuicemessaging | the tile add / remove and district reads go to `GetMiniMap()` (f 0x826DB6EC, 0x826DBABC, 0x826DC228) |
| fe_lib.cpp, sk8cmdtranslatorman.cpp, fedebugmenu | hud2 sources not built; no HUDComponents command translator; no Test HUD item |
| fe/apt/aptloadingintegration.cpp | the PC bobhack give-back for failed movie loads (blocker 11, a workaround for the absent hud2 movies) is `#if 0`; the console-faithful failed-load fall-through (blocker 8 fix) stays |

Address comments in the two new files are final-build addresses (`// f 0x...`); zd addresses where noted.

### Other

* `debug/Manager.cpp:13` `kBuildDate`: the image's is "10/11/2007 4:30:02 PM" (different link, see above).

## Coverage and method limits

* String sweep (`tools/decomp_verify/strscan.py`, raw-source scanner with `#if` tracking):
  45,459 char/wide literals, 44,233 found in the image byte-exact; 1,226 absent, triaged by
  per-function comparison (`strfunc.py`, `strpair.py`): most are macro concatenations
  (`"x" EXT`), stringized asserts (`false && "msg"`), PC-port text, or package code not linked.
  `strpair.py` also pairs a function's unreferenced decomp literals with its unaccounted image
  strings, which found substitutions whose wrong text exists elsewhere (the PlayNow states).
* Float sweep (`fltcmp.py`): 2,148 confirmed-mapped functions in `sk8/code`, 11,445 float
  literals; all but 91 are loaded by the mapped image function (allowing compile-time folds
  v, -v, 1/v, 2v, v/2); the 91 were reviewed: folds of expressions (`PI * 0.75f`, `1/8191`),
  file-scope statics, debug-draw sizes, and the one real difference (57.6f).
* Integer sweep (`intcmp.py`, physics/state/anim/camera/input/score): 541 functions, 2,239
  integer literals, 38 unmatched, all reviewed as noise (indices, template sizes, lis/ori pairs).
* Not done: a byte-matching compile. The build used XDK 2.0.5632 (`packages/xenonsdk`), linker
  8.0; only the XDK 9328 compiler (cl 15.00.8153) is available, which does not reproduce an
  older cl 14 code stream, so per-function byte matching was not attempted. Bool / small-int
  call arguments (the `isNorm` class) are therefore only checked where the value is unique in
  the function; a call-site-aligned check would need that compiler.
* Constructor-store sweep (2026-11-21, `tools/decomp_verify/ctorsweep/`, after the PathController
  crash): for every constructor the binary has, the members it stores to (zeroing, constants,
  copies, inlined base / member constructors, a global's constructor in its static initializer)
  compared with the decomp constructor (initializer list, body, default member initializers, the
  member functions it calls three levels deep in its own and base classes, the constructors of the
  classes on the member's path, union alternatives at the same offset).
  * f image (`sk8_na_f` map + PDB layouts): 10,724 `??0` symbols; 8,900 compared (803 of them
    compiler-generated / source class without a written constructor), 856 copy constructors, 394
    without a PDB layout, 574 without any source (XDK libraries: xgraphics, d3dx9, xaudio, d3d9,
    CRT / C++ library; the macro-built camera `...ShotParameter` classes were checked separately).
    Source overload matched by argument count where a class has several.
    3,996 of the 4,458 source classes with a written constructor have an f constructor symbol
    (game code: 2,187 of 2,355); the rest are always inlined in f.
  * zd image (decomp `// 0x...` comments through `addrmap.py`): 2,989 constructor comments mapped,
    1,711 compared (39 of them classes without an f symbol; with "nearest" mappings 50). zd objects
    carry debug-only members, so its offsets often do not match the f PDB layout: zd candidates are
    only taken when the class has no f constructor, and checked by hand.
  * Self-test: run on the pre-fix `pathcontroller.cpp` (69f670d) it reports PathController
    mPath and mFilter (mPathID is set by AIPathID's constructor, mTrickPatternNextTrickIndex by
    FullReset, which the constructor calls).
  * Result: **no further mismatch**. The 128 f / 38 zd candidates were all reviewed as tool
    artefacts: macro-generated members (PHYSOUT_* / AIOUT_* lists, PhysOut / PhysicsOutput /
    PhysOutConditioners / GlobalAttributeCollection, whose zero stores are the nothrow `new`
    null path), unions (TrickPatternItemValue, tHeadTrackingTargetStackInfo, Fesl::FunctorBase),
    string copies into char arrays and fixed_string terminators, FastString arrays, eastl /
    MS STL internals, vector-constant tables (vec_converter_11_11_10), zd layout shifts
    (SkaterAnim, AudioSystem, StateLoading, ... all clean in f) and same-name classes picked for
    zd (Body::CollisionInfo vs SkateboardBody::CollisionInfo, PrintChannelMan::tChannel vs
    pegasus::tRMaterial::tChannel).
  * Inverse (decomp sets in its initializer list, binary never stores; note only): none confirmed;
    the 36 candidates are members set through out-of-line calls and map names that the linker's
    identical-code folding put on another body (GPInstance's constructor symbol is a lone `blr`,
    AnimCmdSys::MatrixList's an allocating function).
  * Not covered: constructors inlined everywhere in f and without a mapped zd comment (~460
    classes, 168 in game code); value-initialisation at allocation sites (`new X()` that the binary
    follows with a memset, written `new X` in the decomp); Init() / Reset() functions on their own.
  * The members the UBSan run saw as invalid bools (ub_audit.md: SpeechInstance::mJustFinished, ...)
    are not stored by the binary's constructors either (f 0x82297098 sets the neighbours +0x93 /
    +0x94, not +0x92): console-faithful, left.
