# Bit-field layout audit (PC, little-endian x86)

The Xbox 360 compiler allocates bit-fields from the most significant bit of their storage unit;
clang (i686-pc-windows-msvc) and MSVC allocate from the least significant bit. Packing rules
(when a new unit starts, type-size changes, signedness of `int` / enum bit-fields) are the
MSVC rules on both, so only the bit *order inside a unit* differs. Named-field access is
therefore always fine; anything that sees the storage another way is not.

Exception: the XDK's own `d3d9types.h` / `d3d9gpu.h` switch to `#pragma bitfield_order(lsb_to_msb)`
on `_M_PPCBE`, so their structs (`D3DBLENDSTATE`, GPU fetch constants) were already LSB-first on
the console. No other header in `source/` or `port/` uses `bitfield_order` (grep), so every EA /
game bit-field was MSB-first on the Xbox.

## How

- Inventory: `tools/bitfield_audit/scan.py bf.json records.txt` (regex over every `.h/.hpp/.inl/.c/.cpp` under `source/` and `port/`,
  comments and strings stripped, records tracked by brace nesting), excluding the XDK
  (`source/packages/xenonsdk`, not on the PC include path) and the HLSL sources
  (`render/shaders/Source`, `: POSITION` semantics). 728 bit-fields in 134 records; the per-package
  counts agree with docs/survey_cpu.md 4.2 (physics 130 vs 123, path 101 per branch, ...).
- Access patterns, per record: unions with a raw word / byte member; `reinterpret_cast` and
  C casts of `&x` to integer / char pointers across the tree (116 sites, all read); memcpy /
  memcmp / memset / Serialize / Write / Read / hash / shift / mask lines that name a bit-field
  record (`tools/bitfield_audit/uses.py bf.json uses.txt`; `table.py bf.json` prints the table below); `operator unsigned` / constructors from integers; shifts and top-bit masks
  in sk8 code; loaders of shipped data (converter `port/converter/src`, Apt, fonts, path, attrib,
  eventsys) and whether any of the records sit in a file image.
- Classes: **a** = in memory, named-field access only (fine). **b** = raw-word access in code
  (must compute what the console computed). **b\*** = the raw word / bytes are written and read
  back by the same PC build (replay buffers, serialised Lua tables, command streams): consistent
  on PC, only a console-made blob would read differently, and none is loaded. **c** = the record
  is read from Xbox-built data.

## Result

| class | records | state |
|---|---|---|
| a | 92 | fine |
| b | 5 | all fixed earlier: Apt GC free block (63a10a2), job_manager PriorityQueueEntry x2 (fe035e7), tEntityLivingWorldID (c94e844); none new |
| b\* | 7 | self-consistent, no change |
| c | 30 | handled: path .mpf structs declared per host order (b58bba3, 24 records incl. both branches), Apt character flag words and font `tShape` re-packed by the converter, `D3DBLENDSTATE` LSB-first on both (XDK pragma) |

No new bit-field layout bug was found in this sweep. Notes per area:

- **Physics / collision / skater state** (privatephysdata.h `ProcessedPhysIn` 72 bits,
  physdata.h `AIPhysicsInput` / `AnimOut` / `AnimTrickBits` / `GrindGeometry` /
  `GrindInvestigation`, physicalplayer.h, externaldata.h, physicsskateboard.h, teleporting.h,
  physout_pathrecording.h, entity skatermotiongraph / iskatermotiongraph / actor /
  actiongraphinputlistener, MotionGraphBehaviours.cpp `::Data` structs): class a. Only named
  fields; the raw operations are `memset(this, 0, ...)` resets (order-neutral) and
  compiler-generated copies. No union, no cast, no file or network image. rwphysics_base has no
  C bit-fields (ClusteredMesh flags, unit types and the triangle user tag are masks on plain
  words; the user-tag byte order was a byte-order bug fixed in df2db7c, not a bit-field). AI
  path (.rx2), navmesh, rain and pegasus data contain no bit-field records. Skating behaviour
  issues are not caused by bit-field order.
- **Apt** (AptValue / AptCIH / AptObject / AptRenderItem / AptCharacterInst / AptPseudoData_t):
  class a, except the GC free-block overlay (b, fixed) and the AptCharacter flag words (c,
  converter). The AptValue type tag / flags / reference count word is **not** in the .apt or
  .const data: `.const` items are `AptConstantTable { AptVirtualFunctionTable_Indices eType;
  value }` with a plain 32-bit `eType` (converter swaps it as a word), and `_parseStream` builds
  the values with `AptInteger::Create` etc. `mnValueData` is only used for its address
  (`AptValueGC_PoolManager::StaticInitialize`). The GC size table `AptValueSizesByVType`
  matches `sizeof` of every PC value class (compile-time check of all 35 classes against the
  table, 0 mismatches; AptMouse / AptStage are not defined in this tree).
- **Apt Backpack MAP crash** (BACK then A, debug-FE root, 70.3 s): reproduced; not a bit-field
  bug. Traced: in a DefineFunction2 frame (9 registers) an `AptObject` (type 19) stored in
  register 1 by StoreRegister (count 1 -> 2) is at count 0 when the frame is cleaned up
  (AptScriptFunction2::CleanupAfterExecution -> Release assert `nRefCount + 1 > 0`), i.e. two
  Releases without a matching AddRef happen while the function runs a loop calling a function
  with string arguments; the freed object is then reused and a later Push reads a NULL value
  (stackPushIndirect AV). Fixed in 35cf055: `_doEnumerate` (for..in) used `stack.Pop()` (releases)
  where the binary only drops the count (`PopNoDec`), then released the object again at the end.
- **Data checked against the converter**: Apt (fmt_apt.cpp re-packs the 16-bit character flag
  words), fonts (fmt_font.cpp re-packs both `tShape` words), path maps (b58bba3, byte-for-byte
  checked), attribsys (`Vault::DataBlock` is built at run time, not in the vault image),
  eventsys pipes (`Group::Deserialize` has no caller outside EventSequencer::RegisterEngines,
  which nothing calls), scaffold input maps (byte code compiled at run time from text).
- **b\* records**: `tSerializedTableVar` (activity Lua state blobs), dataman `FrameHeader` /
  `Subframe` / `StaticDataHeader` (replay buffers), eventsys `Data` / `Group`,
  `CompressedNormal` (ByteStream command records). Would only matter for loading console-made
  saves / replays / recordings, which the port does not do.
- Related, not bit-fields: `SPCH_MakeEventSpec` returns `*(int *)&EventSpec` (bytes ID, dat,
  project), so the int's value differs from the console's; only round-tripped through the same
  struct in this tree.

## Records

| record | file:line | bit-fields | class | storage access | decision |
|---|---|---|---|---|---|
| `BasicCommand` | source/packages/animcommandsystem/0.00.01/source/CmdLib/cmn/userCmds.h:59 | 8 | a | anim command words built and read by the ACS job through the named fields; every command class has mType:5 first, so GetType through any of them reads the same bits | fine |
| `DataCommand` | source/packages/animcommandsystem/0.00.01/source/CmdLib/cmn/userCmds.h:112 | 6 | a | as BasicCommand | fine |
| `FetchCommand` | source/packages/animcommandsystem/0.00.01/source/CmdLib/cmn/userCmds.h:156 | 7 | a | as BasicCommand | fine |
| `_AptValueGC_MemItem::<anon union@99>::<anon struct@101>` | source/packages/Apt/2.03.00/include/Apt/AptValueGCAllocator.h:104 | 2 | b | free GC block shares the AptValue flag word: bIsAllocated overlays AptValue::mbIsAllocated (both bit 0 on PC, bit 31 on Xbox); DOGMA writes nSize as a plain word | fixed earlier (63a10a2): GetSize shifts on PC |
| `_AptValueGC_MemItem::<anon union@99>::<anon struct@108>` | source/packages/Apt/2.03.00/include/Apt/AptValueGCAllocator.h:110 | 2 | b | as above | fixed earlier (63a10a2) |
| `AptObject` | source/packages/Apt/2.03.00/include/Apt/AptObject/AptObject.h:133 | 3 | a | named fields only | fine |
| `AptValue::<anon union@131>::<anon struct@133>` | source/packages/Apt/2.03.00/include/Apt/AptValue/AptValue.h:135 | 10 | a | union with mnValueData; mnValueData is only used for its address (StaticInitialize offset probe); flags/refcount/type via the named fields; never in file data (.const items are AptConstantTable {eType; value} plain words, converter-swapped) | fine; overlap with the GC free-block word checked (bit 0 = allocated on both views) |
| `AptCharacterInst` | source/packages/Apt/2.03.00/source/Apt/AptCharacterInst.h:328 | 1 | a | named field (enum bit-field, signed: values <= 17) | fine |
| `AptCharacterSpriteInstBase` | source/packages/Apt/2.03.00/source/Apt/AptCharacterInst.h:402 | 4 | a | named fields | fine |
| `AptRenderItem` | source/packages/Apt/2.03.00/source/Apt/AptRenderItem.h:366 | 10 | a | named fields | fine |
| `AptRenderItemDynamicText` | source/packages/Apt/2.03.00/source/Apt/AptRenderItem.h:883 | 9 | a | named fields | fine |
| `AptCharacterShapeData_t` | source/packages/Apt/2.03.00/source/Apt/AptCharacter/AptCharacter.h:153 | 2 | c | 16-bit flag word of AptCharacter in .apt data | converter re-packs the bits (fmt_apt.cpp flags()) |
| `AptCharacterBitmapData_t` | source/packages/Apt/2.03.00/source/Apt/AptCharacter/AptCharacter.h:161 | 2 | c | as above | converter re-packs |
| `AptCharacterData_t` | source/packages/Apt/2.03.00/source/Apt/AptCharacter/AptCharacter.h:169 | 1 | c | as above | converter re-packs |
| `AptCIH` | source/packages/Apt/2.03.00/source/Apt/AptValue/AptCIH.h:738 | 13 | a | named fields | fine |
| `AptPseudoData_t` | source/packages/Apt/2.03.00/source/Apt/Display/AptDisplayListState.h:161 | 2 | a | named fields (pool object built at runtime) | fine |
| `Vault` | source/packages/attribsys/1.1.0.0/attribsys/runtime/common/attribloadandgo.cpp:298 | 2 | a | named fields only (in-memory state) | fine |
| `tSerializedTableVar` | source/packages/challenge/0.00.02/challenge/lua/luabindutil.h:34 | 5 | b* | whole byte written into / read from the Lua table serialisation buffer (activity state blobs) | self-consistent: written and read by the PC build only; a console save blob would not read back (not supported anyway) |
| `DataProvider` | source/packages/dataman/dev/include/dataman/dataprovider.h:57 | 3 | a | named fields | fine |
| `IRestoreable::RestoreData::StaticFrameRestoreData` | source/packages/dataman/dev/include/dataman/irestoreable.h:63 | 1 | a | named fields | fine |
| `IRestoreable::RestoreData` | source/packages/dataman/dev/include/dataman/irestoreable.h:79 | 1 | a | named fields | fine |
| `DataBuffer` | source/packages/dataman/dev/include/dataman/datatracking/databuffer.h:83 | 2 | a | named fields | fine |
| `FrameHeader` | source/packages/dataman/dev/include/dataman/datatracking/frameheader.h:34 | 11 | b* | replay frame headers in the dataman buffers; serialised whole by Serializer (replay save/upload) | self-consistent (PC writes and reads) |
| `StaticDataTracker::Implementation::StaticDataHeader` | source/packages/dataman/dev/include/dataman/datatracking/staticdatatracker.h:40 | 5 | b* | as FrameHeader | self-consistent |
| `Subframe` | source/packages/dataman/dev/include/dataman/datatracking/subframe.h:25 | 4 | b* | as FrameHeader | self-consistent |
| `ref_count_sp` | source/packages/EASTL/1.05.01/include/EASTL/shared_ptr.h:48 | 2 | a | named fields | fine |
| `vechashmap_base` | source/packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsysinternal.h:495 | 2 | a | named fields | fine |
| `Data` | source/packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsyspipe.h:40 | 5 | b* | eventsys pipe group; Serialize/Deserialize of pipe buffers; the only loader (EventSequencer::RegisterEngines) has no caller in the game | self-consistent; no shipped data reaches it |
| `Group` | source/packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsyspipe.h:213 | 6 | b* | eventsys pipe group; Serialize/Deserialize of pipe buffers; the only loader (EventSequencer::RegisterEngines) has no caller in the game | self-consistent; no shipped data reaches it |
| `Connection` | source/packages/GameTalk/1.8.0/include/gametalk/dirtysock/easytcp.h:128 | 2 | a | named fields | fine |
| `GameTalkProtocol::Flags` | source/packages/GameTalk/1.8.0/include/gametalk/dirtysock/gametalkprotocol.h:34 | 3 | a | named fields | fine |
| `PriorityQueueEntry::<anon union@108>::<anon struct@114>` | source/packages/job_manager/2.00.04/include/job_manager/detail/priority_queue_entry.h:117 | 4 | b | union with the 64-bit mValue/mSubmissionId compared/CAS-ed as a word | fixed earlier (fe035e7): declared bottom-up on little-endian hosts |
| `PriorityQueueEntry::<anon union@108>::<anon struct@123>` | source/packages/job_manager/2.00.04/include/job_manager/detail/priority_queue_entry.h:125 | 4 | b | Xbox branch of the above | fixed earlier (fe035e7) |
| `cParticleBucket` | source/packages/Lion/dev/include/particlebucket.h:48 | 1 | a | named field | fine |
| `PATHACTBRANCHTO` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:150 | 3 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTCALC` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:157 | 3 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTCALLBACK` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:164 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTCONDITION` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:170 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTDRYFADE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:176 | 4 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTEVENT` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:184 | 1 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTFADE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:189 | 4 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTPAUSE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:197 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTPITCHFADE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:203 | 4 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTSETVALUE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:211 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTSFXFADE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:217 | 4 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTSTRETCHFADE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:225 | 4 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTWAITBEAT` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:233 | 4 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTWAITTIME` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:241 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHLOADBANK` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:247 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHACTION` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:278 | 18 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHBEATINFO` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:330 | 3 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHEVENT` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:362 | 18 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHNODEBEATS` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:476 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHNODECHANNEL` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:482 | 2 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHNODEEVENT` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:488 | 1 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHFINDNODE` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:502 | 16 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `(anon)` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:521 | 16 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `PATHTRACK` | source/packages/path/5.03.00-sk8/source/cmn/pathi.h:645 | 16 | c | PathFinder .mpf music map structs, read in place | fixed earlier (b58bba3): declared per host order, byte-for-byte checked |
| `ref_count_sp` | source/packages/PlasmaSDK/3.5.0.0/packages/eastl/include/eastl/shared_ptr.h:53 | 2 | a | named fields | fine |
| `ClubImpl` | source/packages/PlasmaSDK/3.5.0.0/source/include/fesl/internal/clubmanager/clubimpl.h:39 | 2 | a | named fields only (in-memory state) | fine |
| `CommGameInviteUserImpl` | source/packages/PlasmaSDK/3.5.0.0/source/include/fesl/internal/communicator/commuserimpl.h:49 | 2 | a | named fields only (in-memory state) | fine |
| `CommLocalUserImpl` | source/packages/PlasmaSDK/3.5.0.0/source/include/fesl/internal/communicator/commuserimpl.h:526 | 8 | a | named fields only (in-memory state) | fine |
| `PresenceInfo` | source/packages/PlasmaSDK/3.5.0.0/source/include/fesl/internal/communicator/plasmauserimpl.h:171 | 4 | a | named fields only (in-memory state) | fine |
| `PPM_API::HandleInfo::<anon struct@121>` | source/packages/ppmalloc/1.11.03/include/ppmalloc/EAHandleAllocator.h:123 | 4 | a | named fields | fine |
| `SNDPACKET` | source/packages/rwaudiocore/3.02.00/include/snd/sndo.h:579 | 2 | a | filled field by field by the stream players | fine |
| `SNDPACKETENTRY` | source/packages/rwaudiocore/3.02.00/source/9/cmn/sndcmn.h:581 | 2 | a | named fields | fine |
| `FoldDownMapper::FoldDownMap` | source/packages/rwaudiocore/3.02.00/source/cmn/folddownmapper.h:52 | 3 | a | named fields | fine |
| `tInputOpCodeBase` | source/packages/scaffold/dev/scaffold/core/input/inputparse.h:69 | 2 | a | input-map byte code compiled at runtime from text; union members all start with opcode:6 | fine |
| `tInputOpCodeBinary` | source/packages/scaffold/dev/scaffold/core/input/inputparse.h:75 | 4 | a | as above | fine |
| `tInputOpCodeBranch` | source/packages/scaffold/dev/scaffold/core/input/inputparse.h:83 | 3 | a | as above | fine |
| `tInputOpCodeLoad` | source/packages/scaffold/dev/scaffold/core/input/inputparse.h:95 | 3 | a | as above | fine |
| `tInputOpCodeUnary` | source/packages/scaffold/dev/scaffold/core/input/inputparse.h:102 | 4 | a | as above | fine |
| `Queue::EventDataQueue` | source/packages/scaffold/dev/scaffold/profiling/impl/queue.h:69 | 1 | a | named field | fine |
| `FRAG_INFO` | source/packages/vp6/2.01.00/source/decode/cmn/codec_common.h:169 | 3 | a | named fields | fine |
| `_tokenorptr` | source/packages/vp6/2.01.00/source/decode/cmn/Huffman.h:22 | 2 | a | union with char l/r, but only .left/.right (named) are read | fine |
| `_DcUnpackLut` | source/packages/vp6/2.01.00/source/decode/cmn/Huffman.h:46 | 5 | a | named fields | fine |
| `AIOut_Audio` | source/sk8/code/ai/skater/output/data/aiout_audio.h:26 | 19 | a | named fields only (in-memory state) | fine |
| `SkaterAnim` | source/sk8/code/anim/skateranim.h:55 | 9 | a | named fields only (in-memory state) | fine |
| `ChannelBlend` | source/sk8/code/anim/animtree/channelblend.h:47 | 7 | a | named fields only (in-memory state) | fine |
| `PhaseBlend` | source/sk8/code/anim/animtree/phaseblend.h:75 | 1 | a | named fields only (in-memory state) | fine |
| `SettableAtt` | source/sk8/code/anim/animtree/settableatt.h:25 | 1 | a | named fields only (in-memory state) | fine |
| `TransitionBlend` | source/sk8/code/anim/animtree/transitionblend.h:42 | 3 | a | named fields only (in-memory state) | fine |
| `PartRecord` | source/sk8/code/be/cac/be_cac.h:474 | 2 | a | named fields only (in-memory state) | fine |
| `CACPart` | source/sk8/code/be/cac/cacpart.h:37 | 14 | a | named fields only (in-memory state) | fine |
| `GameCameraController` | source/sk8/code/camera/controllers/game/gamecameracontroller.h:126 | 11 | a | named fields only (in-memory state) | fine |
| `Rig` | source/sk8/code/camera/controllers/game/rig.h:172 | 10 | a | named fields only (in-memory state) | fine |
| `CamPlayerData` | source/sk8/code/camera/controllers/game/shotparameterdefinitions.h:96 | 1 | a | named fields only (in-memory state) | fine |
| `CompressedNormal::<anon struct@105>` | source/sk8/code/command/commandData.cpp:107 | 3 | b* | union; .value written to / read from Sk8::ByteStream (sim command records, debug recordings) | self-consistent (PC writes and reads); no shipped data |
| `DerivedControllerInput::RawControllerInput` | source/sk8/code/entity/actiongraphinputlistener.h:51 | 12 | a | named fields only (in-memory state) | fine |
| `Actor` | source/sk8/code/entity/actor.h:125 | 6 | a | named fields only (in-memory state) | fine |
| `SlidingState::SlideState` | source/sk8/code/entity/iskatermotiongraph.h:113 | 3 | a | named fields only (in-memory state) | fine |
| `SlidingState` | source/sk8/code/entity/iskatermotiongraph.h:135 | 2 | a | named fields only (in-memory state) | fine |
| `PushState` | source/sk8/code/entity/iskatermotiongraph.h:217 | 1 | a | named fields only (in-memory state) | fine |
| `SkaterMotionGraph` | source/sk8/code/entity/skatermotiongraph.h:53 | 7 | a | named fields only (in-memory state) | fine |
| `PatternNode` | source/sk8/code/input/recognizer.h:91 | 6 | a | named fields only (in-memory state) | fine |
| `Matcher` | source/sk8/code/input/recognizer.h:276 | 1 | a | named fields only (in-memory state) | fine |
| `TransitionParams` | source/sk8/code/interfaces/ianimatable.h:146 | 2 | a | named fields only (in-memory state) | fine |
| `tVehicleReplayData` | source/sk8/code/livingworld/datatypes.h:443 | 3 | a | named fields (replay data provider) | fine |
| `tEntityLivingWorldID` | source/sk8/code/livingworld/entity/livingworldentitytypes.h:23 | 2 | b | operator unsigned int / constructor from unsigned int read the raw word | fixed earlier (c94e844) |
| `SecurityGuard` | source/sk8/code/livingworld/entity/pedestrian/securityguard.h:62 | 4 | a | named fields only (in-memory state) | fine |
| `tPedestrianStateStorage` | source/sk8/code/livingworld_ai/state/pedestrianaistate.h:93 | 13 | a | named fields only (in-memory state) | fine |
| `AIPhysicsInput` | source/sk8/code/physics/physdata.h:110 | 7 | a | named fields only (in-memory state) | fine |
| `AnimOut` | source/sk8/code/physics/physdata.h:144 | 5 | a | named fields only (in-memory state) | fine |
| `AnimOutTrickData::AnimTrickBits` | source/sk8/code/physics/physdata.h:167 | 12 | a | named fields only (in-memory state) | fine |
| `GrindGeometry` | source/sk8/code/physics/physdata.h:514 | 4 | a | named fields only (in-memory state) | fine |
| `GrindInvestigation` | source/sk8/code/physics/physdata.h:572 | 7 | a | named fields only (in-memory state) | fine |
| `PhysicalPlayerHiLOD` | source/sk8/code/physics/physicalplayer.h:95 | 10 | a | named fields only (in-memory state) | fine |
| `ProcessedPhysIn` | source/sk8/code/physics/privatephysdata.h:115 | 72 | a | named fields only (in-memory state) | fine |
| `PhysOutConditionerExternalInput` | source/sk8/code/physics/output/conditioners/externaldata.h:30 | 7 | a | named fields only (in-memory state) | fine |
| `PhysOut_PathRecording` | source/sk8/code/physics/output/data/physout_pathrecording.h:70 | 1 | a | named fields only (in-memory state) | fine |
| `Skateboard` | source/sk8/code/physics/skateboard/physicsskateboard.h:261 | 3 | a | named fields only (in-memory state) | fine |
| `PhysState_Teleporting` | source/sk8/code/physics/states/teleporting.h:38 | 2 | a | named fields only (in-memory state) | fine |
| `AudioPresentation::GlobalData` | source/sk8/code/presentation/PresentationObjects.h:179 | 6 | a | named fields only (in-memory state) | fine |
| `AudioPresentation::SkaterData` | source/sk8/code/presentation/PresentationObjects.h:211 | 38 | a | named fields only (in-memory state) | fine |
| `AudioPresentation::PedestrianData` | source/sk8/code/presentation/PresentationObjects.h:288 | 6 | a | named fields only (in-memory state) | fine |
| `RibbonPresentation` | source/sk8/code/presentation/ribbon/ribbonpresentation.h:60 | 1 | a | named fields only (in-memory state) | fine |
| `cRibbonRaceGate` | source/sk8/code/presentation/ribbon/ribbontypes.h:103 | 2 | a | named fields only (in-memory state) | fine |
| `cRibbonSpotGate` | source/sk8/code/presentation/ribbon/ribbontypes.h:121 | 2 | a | named fields only (in-memory state) | fine |
| `SkaterPresentation::Data` | source/sk8/code/presentation/skater/skaterpresentation.h:116 | 8 | a | named fields only (in-memory state) | fine |
| `SkaterPresentation::DataPostBlend` | source/sk8/code/presentation/skater/skaterpresentation.h:136 | 7 | a | named fields only (in-memory state) | fine |
| `VDWriter_Signup` | source/sk8/code/presentation/visualdirector/vddata.h:81 | 1 | a | named fields only (in-memory state) | fine |
| `VD_BailInfo` | source/sk8/code/presentation/visualdirector/vddata.h:116 | 1 | a | named fields only (in-memory state) | fine |
| `VD_Gate` | source/sk8/code/presentation/visualdirector/vddata.h:148 | 3 | a | named fields only (in-memory state) | fine |
| `VD_PersonalBestInfo` | source/sk8/code/presentation/visualdirector/vddata.h:211 | 1 | a | named fields only (in-memory state) | fine |
| `VD_RaceGate` | source/sk8/code/presentation/visualdirector/vddata.h:236 | 4 | a | named fields only (in-memory state) | fine |
| `tShape` | source/sk8/code/render/RenderView.h:464 | 9 | c | font .gfn shape header read by a raw cast | converter re-packs both words (fmt_font.cpp); re_arena_viewer.cpp copy is a tool |
| `Sequence` | source/sk8/code/score/score2/types/sequence.h:44 | 3 | a | named fields only (in-memory state) | fine |
| `TimedArcLengthScorable` | source/sk8/code/score/score2/types/timedarclengthscorable.h:42 | 3 | a | named fields only (in-memory state) | fine |
| `FakieHeadChannel::Data` | source/sk8/code/state/content/MotionGraphBehaviours.cpp:1062 | 1 | a | named fields only (in-memory state) | fine |
| `ComputeFirstPushStrength::Data` | source/sk8/code/state/content/MotionGraphBehaviours.cpp:1875 | 3 | a | named fields only (in-memory state) | fine |
| `PowerSliding::Data` | source/sk8/code/state/content/MotionGraphBehaviours.cpp:3976 | 3 | a | named fields only (in-memory state) | fine |
| `PlayAnimation` | source/sk8/code/state/content/MotionGraphBehaviours.cpp:4742 | 2 | a | named fields only (in-memory state) | fine |
| `_D3DBLENDSTATE` | port/renderengine_pc/include/re_pc_d3d9_compat.h:301 | 6 | c | blend words of RWG_BLENDSTATE arena objects, also decoded by RW4_BLEND_* masks | PC header declares SrcBlend first = the Xenos register order from bit 0 (the XDK header lists them top-down for the MSB-first compiler); converter swaps the word |
| `tShape` | port/renderengine_pc/tools/re_arena_viewer.cpp:987 | 9 | c | font .gfn shape header read by a raw cast | converter re-packs both words (fmt_font.cpp); re_arena_viewer.cpp copy is a tool |

## Cross-thread writers of one storage unit (2026-11-19)

After 2cc9a6d (DataProvider: the main thread's compression flags and the render thread's restore
counter in one word, lost update), every bit-field write was measured per thread:

- `tools/bitfield_audit/instrument_writes.py bf.json <worktree> sites.tsv` rewrites each write
  statement of a bit-field name (1,944 sites in 384 files of `source/`, a superset: names shared
  with plain members are included) as `SK8_BFW2(site, &object), <statement>` (TEST ONLY, never
  committed: in a scratch worktree with a census `sk8_bfw2` in port/platform/log.cpp and thread tags
  at the AppMan / PCExecutionMan thread entries + EAThread names). Per written object the last
  writer thread is kept; an object whose writer alternates between threads 16 times is logged with
  both threads and sites. `census_report.py` joins the logs with the sites.
- Runs: debug-FE free skate (pushes, flicks, Backpack, map), and the normal front end (title ->
  memcard -> skater select -> free skate -> Backpack), ~140 s each. The method finds the
  DataProvider case (dataprovider.h:114 vs :125, load_thread/main vs render_thread) by itself.

Objects written alternately by two threads (bit-field records only; the other hits were plain
members sharing a name: rwasync mStatus / mPriority, ppmalloc mnSize, collision `volume`, ...):

| record (word) | threads | concurrent? | decision |
|---|---|---|---|
| dataman `DataProvider` (flags + restore counter) | main / load_thread vs render_thread | yes | fixed in 2cc9a6d (counter has its own word on PC); the census still sees the counter itself written by both threads (`mIsReadyToRestore`, not a bit-field question) |
| Apt `AptValue` flag word (refcount 12 + GC root 6 + flags) | main (AptUpdate) vs render_thread (AptFile unload from render-tree destruction: Render_GetSibling -> ~AptRenderItem -> ~AptFile -> Unresolve -> StringPool::RemoveFromPool / Release) | no | serialised by AptIntegration::mAptMutex: Render and Update both take it, in the console build too (sk8_na_f AptIntegration::Render 0x823FE5B8 and Update 0x823FE660 call Mutex::Lock first; the unload runs inside AptRenderingIntegration::Render, i.e. the console design, not a PC threading difference). Measured: a test build checking mAptMutex.HasLock() in every AptValue word writer (Increment / Decrement, inc / decGCRoot, setGCMark, Set / ClearReleaseAtEnd) through the normal FE, free skate, Backpack and map (180 s): the only unlocked writes are the initialisation ones at 1.0 s on the creating thread, before Update / Render run; none afterwards on any thread; 0 Apt asserts. No change. |
| camera `GameCameraController`, `Rig` | Job vs main | no | the controller is updated in a camera job or, when that is off, on the main thread (CameraManager); one update at a time per controller |
| vp6 `_DcUnpackLut` (DC unpack table entries) | Job workers | no | each frame's table is built whole by one decode job; successive frames land on different workers |
| path `PATHBEATINFO` / `PATHTRACK` | audio thread / render_thread | no | PathFinder API and update run under PATHI_lock |

Every other bit-field record was written by one thread, or handed over (built on the load thread,
used on main) without alternation. No new `: 0` split was needed. Coverage is what the two runs
exercised: online, replays / video upload, challenges and races were not run.
