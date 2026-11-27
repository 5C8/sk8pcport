# sk8conv: Skate 1 Xbox 360 -> PC asset converter (core)

The PS3 copy of the game is a second source (2026-11-21): PS3 arenas (`.psg`, `.rps3`, RW4 "ps3" with 6 classes) are
put into the Xbox model first (`src/ps3_renderengine.cpp`), PS3 streams / tables / audio layouts are handled in the
same places as the Xbox ones; details and verification in docs/ps3_source.md.

Converts the big-endian Xbox 360 game data into little-endian PC data. Arenas become **RW4w32**
(`.rw4`; magic `89 "RW4" "w32\0" 0D 0A 1A 0A`, endian byte 0, pointer size 32, alignment 4). The
64-bit variant will be RW4w64 (tag `w64`).

Two targets: static library `sk8conv` (to be linked into the game for a first-run conversion with a
progress callback) and the command line tool `sk8convert`. Portable C++17; the only OS-specific code
is the positioned file read in `src/io.cpp` (`#ifdef _WIN32` / POSIX `pread`). Builds 64-bit and
32-bit (checked with `-DCMAKE_CXX_COMPILER_TARGET=i686-pc-windows-msvc`).

## Build

```
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER="C:/Program Files/LLVM/bin/clang++.exe" ^
      -DCMAKE_RC_COMPILER="C:/Program Files/LLVM/bin/llvm-rc.exe" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Usage

```
sk8convert census <root> [--out <dir>]      object type census of every arena (TSV + summary)
sk8convert convert <in> <out> [--dry-run]   loose arenas -> RW4w32; refuses what it cannot convert
sk8convert arena-info <file>                dump an arena (xb2 or w32)
sk8convert arena-convert <in> <out> [--target xb2|w32]
sk8convert types                            registered type descriptions
sk8convert big-list <a.big> | big-unpack <a.big> <dir> | refpack <c|d> <in> <out>
sk8convert big-test <root> [--temp <dir>]   M2 self test      (30 s on the full data set)
sk8convert arena-test <root>                M3 self test      (1.5 min)
sk8convert swap-test <root>                 M5 self test      (2.2 min)
sk8convert refpack-test | typedesc-test     synthetic checks
sk8convert source-info <iso|folder>    identify a game source: Xbox 360 (title id) or PS3 folder (PARAM.SFO), build, data size
sk8convert tree-hash <root> [--out f]   size + hash of every file (comparisons)
sk8convert import <src> <out> --pc-shaders <dir>   first-run import helper (docs/first_run_import.md)
disc images: any input root may be written "<image.iso>::data" (read in place, src/xiso.cpp)
common: --threads N  --quiet  --report <file>
```

`tests/run_tests.ps1 <data root>` (or `run_tests.sh`) runs everything and leaves the reports in
`tests/reports/`. The census output lives in `docs/census/`.

## Architecture

| File | What |
|---|---|
| `endian.h` | byte-shift readers/writers (`be32`, `Endian::r32`...), `Bytes` (bounds-checked view), `Writer` |
| `io.h` | `InputFile` (thread-safe positioned reads; nothing is mapped, so a 32-bit build can walk the 2 GB `.xsf`), atomic `write_file`, sorted `list_files` |
| `job.h` | `parallel_for`, `ProgressFn` / `ProgressReporter` (the callback is never called concurrently) |
| `refpack.h` | RefPack decoder (the game's `RefpackBuf::Decompress`, bounds-checked) and a fast encoder |
| `big.h` | BIGF / BIG4 reader, streaming multi-threaded writer (`write_big` into a `Sink`), `.bh` Viv4 index |
| `stream.h` | `.xsf` record walk, `.xst` ATOC table |
| `source.h` | `DataSet`: the data set as one sorted list of blobs (loose files, `.big` members, `.xsf` records) |
| `arena.h` | RW4 arena container model: `Arena::parse`, `Arena::write(target)`, `remap_resources` |
| `typedesc.h` | field-description framework, type registry, `SwapContext`, `ArenaSwap` |
| `convert.h` | `convert_arena`, `convert_tree`, `pc_output_name` |
| `census.h`, `selftest.h` | census and the data-set self tests |

Determinism: directory listings are sorted (lower-cased path, then exact path), workers store
results by blob index, reports are assembled serially, RefPack output depends only on input and
effort. Two runs give identical files.

### Containers

- `.big`: Skate 1 ships 4 BIGF and 43 BIG4 archives, no "EB" archive, so EB is not implemented
  (`BigArchive::open` names the magic if one turns up). The table has no "compressed" flag; like
  the game (`rwbighandler.cpp:518`) the reader sniffs the RefPack signature. The writer therefore
  never stores a raw member that begins with such a signature.
- `.bh`: the game reads the 16-byte entries with a raw cast (`rwbigfile.cpp`), so the PC build
  needs them little-endian: `BhIndex::build(kLittle)`; header fields stay big-endian (`big_get`).
- RefPack encoder: greedy hash chain, references limited to 131071 bytes (`MAX_LOOKBACK_LONG`, safe
  for the game's 128 KB ring decoders), `0x10FB` + 3-byte size, or `0x90FB` + 4-byte size above
  16 MB, always ends with a `0xFC..0xFF` command.
- `.xsf`: `SFIL` header 0x80, then `tCollectionAsset {u64 id; u32 size; u32 offset; u32 stride}`
  records; in the shipped files every payload is one RefPack stream of the arena's base resources
  (stream format 1). Only read so far; rewriting it (with `.xsm` offsets and `.xst` sizes) is the
  container stage that follows.
- Nested `.big` members exist only in the speech archives (audio headers); they hold no arenas.

### Output names

The game takes its stream extensions from `assman::XenonStream*Ext()`
(`packages/assmanex/dev/include/assmanex/assetstream.h`): `xsf`, `xsm`, `xss`, `xst`, `xmm`; all
five are platform-lettered. `pc_output_name()` follows that scheme: `.csf .csm .css .cst .cmm`, and
`.rx2` -> `.rw4`. The PC build has to change those five functions, the `"*.xss"` pattern in
`sk8/code/main/modules/debugfe.cpp:103`, the file list in `sk8/code/main/hdcacheman.cpp` and the
hard-coded `.rx2` strings (aipathmanager, challengeassetmanager, aptloadingintegration, MiniMap,
juicegamescripting).

### Arena container

`Arena::parse` reads any supported 32-bit flavour into host integers plus one byte block per
object; `Arena::write(target)` lays everything out again (sections, objects per base resource in
their original order honouring each object's alignment, dictionary, subreference records and
dictionary, resource end padding) and can therefore grow, shrink or re-align any object. With
unchanged objects and the source target the output is byte-identical to the input.

Pointers *inside* objects that hold arena-relative offsets are re-targeted: the content swap
records every such slot on its object (`FieldKind::OffsetArena` does it by itself, hooks call
`SwapContext::arena_pointer`), and `Arena::write` computes all new object offsets first, then
rewrites each recorded slot to the new position of the object it pointed into (its own block
first; a pointer to the end of a block stays with that block). ClusteredMesh uses it (mKDTree,
mCluster, KDTree::m_branchNodes).

### Base resource classes (PC output: 4 classes, docs/DECISIONS.md last row)

**Superseded:** the converter writes authentic PC RW4: `target_pc()` = `target_w32_4()`, 4 base
resource descriptors + 5 target resources (Arena struct 0x98, as Spore's PC files and the
AASkate add-on's PC row {4, 5}). `remap_xb2_to_pc()` moves Xbox PHYSICAL (class 2, 0x10031) to
DISPOSABLE (class 1, 0x10030) and throws if an arena uses Xbox classes 1, 3 or 4. Every output
path (`convert_arena(..., target_pc())`, the tree driver, `arena-convert`) uses it, and the
stream / TOC tables are written with 4-entry descriptors. `target_w32()` (5 classes) remains for
round-trip tests. The text below is the earlier reasoning.

xbox2 has five classes (`rwcore/.../xbox2/rw/core/resource/resourcetarget.h`): 0 main memory,
1 disposable (freed after fixup), 2 physical (GPU data: textures, vertex and index buffers),
3 uninitialized, 4 disposable uninitialized; 3 and 4 are never in a file. EA's own PC RW4 (Spore,
`docs/survey_spore_reference.md`) has four and an `Arena` struct of 0x98 bytes instead of 0xAC.

The loader in `packages/rwarena_base` is generic over `BASERESOURCE_NUMBEROFBASERESOURCETYPES`
(every loop in `rwarena.cpp`, `rwarenabaseresources.cpp`, `rwarenasections.cpp`, and the array in
`targetresource.h` use the constant), so the count is purely a property of the target's
`resourcetarget.h`. Dropping to four, however, **requires remapping**: all shipped GPU data
(5.87 GB in 167,763 objects) is in class 2 with type id `0x10031`, which a 4-class target has no
"physical" slot for. Every such dictionary entry would change type id and resource, the `.xst` /
`.toc` `tAssetMapEntry` descriptor (5 x {size, align}, asserted equal to the arena's in
`ProcessArena`) would change size, and about 19 source files call the `Xbox2GetPhysical...`
accessors. So `target_w32()` keeps the five xbox2 classes: the PC `resourcetarget.h` can be a copy
of the xbox2 one and nothing else has to move.

The count is a format parameter all the same (`ArenaTarget::num_resources`; the parser derives it
from the Arena struct size). `target_w32_4()` + `Arena::remap_resources(target, map)` already
produce the 4-class layout (physical joins disposable in `remap_xb2_to_4()`; which class the GPU
data should really join is the render lane's call). `arena-test` runs that remap on every arena
and re-reads the result.

## Field descriptions (`typedesc.h`)

Every object type has a `TypeDesc`:

| Class | Meaning |
|---|---|
| `Described` | a `StructDesc` (field table, optional custom hook) describes the whole object |
| `OwnerDriven` | typeless bytes (base resources `0x10030..`, RAW, NA): the object that references the block must claim its bytes |
| `NoData` | NULL objects |
| `Container` | section types: not dictionary objects, handled by `arena.cpp` |

Field kinds: `U8 U16 U32 U64 F32 F64`, `ObjectId` (arena object id), `OffsetObject` (offset from
the object start, optionally followed to an array of scalars or structs with a count taken from a
sibling field), `OffsetArena` (offset from the arena start, same), `PointerSlot` (pointer-sized
slot holding a number in the file), `Bytes` (opaque), `Struct` (nested), with fixed counts, counts
from a named field, or "to the end of the object". The pointer kinds are what a later RW4w64
widening pass needs; today they swap as 32-bit values.

`SwapContext` swaps one object and tracks every byte: a byte may be claimed once (an identical
second claim, i.e. two pointers to one array, is accepted), reads through `r16/r32` return source
values whether or not the bytes were swapped already. `ArenaSwap::run(strict)` runs all objects
and then reports, per type id with object counts:

- a type without a description,
- a described object with non-zero bytes nothing claimed (incomplete description),
- an owner-driven block with non-zero bytes nothing claimed.

`convert_arena` returns `ok == false` with that list and writes nothing: big-endian data never
passes through silently. `sk8convert convert` prints the blocking types with object and arena
counts.

### Adding a type description

1. Create (or extend) `src/types_<lane>.cpp` and add it to `CMakeLists.txt`.
2. Write the field table against the 32-bit layout, quoting the header and fixup location:

```cpp
#include "sk8conv/typedesc.h"
namespace sk8 {
namespace {
// pegasus::tFoo, include/pegasus/foo.h:40; fixup src/foo.cpp:120
const FieldDesc kFooEntryFields[] = {
    SK8_FIELD("m_uiGuid", 0x00, U64),
    SK8_FIELD("m_pObject", 0x08, ObjectId),
    SK8_FIELD("m_fRadius", 0x0C, F32),
};
SK8_STRUCT_DESC(kFooEntry, "tFooEntry", 16, kFooEntryFields, nullptr);
const FieldDesc kFooFields[] = {
    SK8_FIELD("m_uiNumEntries", 0x00, U32),
    SK8_PTR_OBJ_STRUCT("m_pEntries", 0x04, kFooEntry, "m_uiNumEntries"),   // offset from the object
    SK8_ARRAY("m_Name", 0x08, Bytes, 16),
};
SK8_STRUCT_DESC(kFoo, "tFoo", 24, kFooFields, nullptr);
} // namespace
void register_types_mylane() {
    register_type({0x00EB00FF, "FOO", TypeClass::Described, &kFoo, "pegasus foo.h:40, foo.cpp:120"});
}
} // namespace sk8
```

3. Declare `register_types_mylane()` in `typedesc.h` and call it in `register_all_types()`
   (`typedesc.cpp`). Registering an id twice throws at start-up.
4. For what a table cannot say (unions, variable layouts, data in another object) give the
   `StructDesc` a custom hook `void hook(SwapContext& c, uint32_t offset)`. It uses `c.r32()`,
   `c.swap(off, width, count)`, `c.claim(off, n)`, `c.apply(desc, off, count)`, and for data in
   other objects `c.arena()->resolve(object_id, &index, &offset)` then
   `c.arena()->object(index).swap(...)`. That is how a renderengine type claims its PHYSICAL block
   (texture pixels, vertices by declaration, indices). Examples: `volume_union` in
   `types_simple.cpp`, `atom_table_custom` in `types_core.cpp`.
5. Run `sk8convert swap-test <data>`: the type's row must show `round-trip-fail 0`, `issues 0`.
   "description leaves non-zero bytes unclaimed" means a field is missing; declare real padding
   with garbage in it as `Bytes`.

A type whose object changes size or layout on PC (the renderengine resource types) does not fit
a pure swap: write its converter as a custom hook or as an arena-level pass that replaces
`ArenaObject::data` (and `align`), then let `Arena::write` lay the arena out.

## Verified on <Skate 1 Xbox folder>\data (reports in `tests/reports/`)

- `big-test`: 47 archives (4 BIGF, 43 BIG4), 17 `.bh`; 20,571 members, 14,137 compressed, 2.10 GB
  stored / 2.88 GB unpacked; every decompressed size matches its header and `.bh` entry; rebuild
  from stored members reproduces 47/47 `.big` and 17/17 `.bh` byte for byte; full repack with our
  encoder re-reads 20,571/20,571 members identical, and a transcription of the game's decoder
  agrees on all 16,574 streams we compressed. 0 failures.
- `arena-test`: 58,831 arenas (8,250 loose, 10,686 in `.big`, 39,895 in `.xsf`), 668,524 objects,
  6.2 GB: xb2 rewrite byte-identical, xb2 -> w32 -> xb2 container round trip identical, relayout
  (grow + re-align objects, both targets) re-read intact, 5 -> 4 class remap re-read intact: all
  58,831. 0 failures.
- `swap-test`: MESHHELPER 37,683 objects and VOLUME 5,684 objects: BE -> LE -> BE identical, no
  unclaimed bytes, every aggregate id resolves; converter end to end (xb2 -> w32 -> xb2) on the
  4,041 arenas that contain them, with the undescribed objects blanked: identical.
- `census`: `docs/census/census_summary.txt`. 30 object types ship; no unknown ids; no atom
  tables, RAW objects, external arena references or definition arenas; all 39,895 stream records
  match their `.xst` entry (size and resource descriptor).

## Collision lane (`src/types_collision.cpp`, `cmesh-test`)

`CLUSTEREDMESH` (0x80006) is one block: header 0x60, KDTree 0x30 + branch nodes (32 bytes),
`mCluster[mMaxClusters]`, then clusters (16-byte header, vertices float4 / int32x3 origin + uint16x3
/ int32x3, float4 normals, unit byte stream). The walker (`clustered_mesh_layout`) is driven by the
mesh's own fields and swaps every run by its real width; the unit stream is bytes (2-byte ids are
read `b0 + b1 * 256` by the game on every platform) and is claimed, not swapped. `mKDTree`,
`mCluster` are arena offsets; `KDTree::m_branchNodes` is (offset from the KDTree) + (arena offset of
the object) (`KDTree::Fixup` adds `kdtree - iterator->offset`); with no branch nodes the slot holds
garbage (139 shipped meshes) and is a plain slot. `TRIANGLEKDTREEPROCEDURAL` and `BBOX` are
described from their headers; no shipped object uses them.

`cmesh-test <root> [--out <dir>]`: layout covers each object (typed runs + zero padding = object
size), BE -> LE -> BE identity, LE decode equals BE decode (hash over every value), plausibility
(vertices inside the box within the granularity, vertex ids < cluster vertex count, unit totals,
KD-tree parents / axes / child indices / leaf order as `ClusteredMesh::IsValid`), and a relayout
that moves the meshes (PC 4-class output) and decodes them again. `--out` dumps the meshes for the
toolkit cross-check (`skate_toolkit/formats/collision.py`; it reads the Skate 1 header defaults 2
bytes late, so the check script takes `mDefaultGroupId / mDefaultSurfaceId` from 0x52 / 0x54).

## Container stage and tree driver (`tree.h`)

`sk8convert convert <in> <out> [--verify] [--force] [--dry-run]` converts a whole tree:
loose `.rx2` -> `.rw4`; every `.big` rewritten (members renamed by `pc_output_name`, converted
members re-packed when they were packed, others kept in their stored form; BIG header / table stay
big-endian because `rwbigfile.cpp` reads them with `big_get`; the `.bh` entries are written
little-endian because `FindFileByHash` / `FindFileByIndex` cast them raw, while type / count / hlen
stay big-endian, read with `big_get`); `.xsf` -> `.csf` (little-endian record headers, payloads
re-compressed, records at 0x80 strides) with `.csm` (offsets / sizes from the new records), `.cst`
(sizes + 4-class descriptors of the arenas as written: what `ProcessArena` compares), `.css`,
`.cmm` (swapped); `.toc` ATOC members (entries 56 bytes on PC, name table moved, `.rx2` -> `.rw4` in
the names) from the descriptors of the arenas written for their names. Endian-neutral files are
copied (text, `.r2b` which is little-endian on disc, `.rgb`, `.jpg`); not-yet-handled kinds are listed
as PENDING (a loose one is not written; inside an archive it is carried over unconverted and the
archive is marked incomplete; an archive with nothing convertible is not written). An arena that
cannot be converted yet is never written loose; inside a container it is carried over and the
container is incomplete. Resumable: `<out>/.sk8convert/<rel>.state` (converter stamp, input size
and time, complete flag, descriptors of the arenas) - complete, unchanged outputs are skipped and
incomplete ones redone. Progress (`TreeProgressFn`): files done / total, bytes, current item,
elapsed, ETA. `--verify` re-reads every output container: member names, offsets, bytes (hash of the
in-memory result), `.bh` against the archive, every ATOC entry and every `.cst` record against the
arena actually written, `.csm` collections against the record walk, `.css` / `.cmm` swap back.
`tables-test <root>`: all stream tables and ATOCs rebuild exactly and their PC form reads back.

## Status and limits

- No shipped arena converts yet: every one contains pegasus and/or renderengine objects, whose
  descriptions belong to their lanes. `convert` says so per type.
- Described: `VOLUME` (0x80001), `MESHHELPER` (0x20081), `ARENALOCALATOMTABLE` (0x10010; no shipped
  instance, only a hand-built test). Core NULL / NA / RAW / sections / base resources are
  registered with their classes.
- Not done here: rewriting `.big` / `.xsf` containers with converted members, the `.xsm .xss .xst
  .xmm` table swaps (ATOC parse/build exists), non-arena formats, RW4w64.

## renderengine lane (textures, vertex / index buffers)

Files: `include/sk8conv/renderengine.h`, `src/types_renderengine.cpp` (swap layer, registered
types), `src/texture_xenos.cpp` (Xenos untile -> raw PC texture data), `src/vertex_swap.cpp`,
`src/renderengine_pc.cpp` (one-way PC layout pass, called by `convert_arena` for little-endian
targets), `src/selftest_renderengine.cpp` + `cli/re_main.cpp` (`sk8re` tool), `tests/re_compare.py`,
`tests/run_re_tests.ps1`. Target layouts: `port/renderengine_pc/include/rw4w32_abi.h` (the PC
renderengine objects of Burnout Paradise PC, burnout.wiki; docs/design_render_pc.md 3.3-3.4).

- Swap layer (symmetric, Xbox layouts): TEXTURE swaps its pixel block by the texture's endian
  unit (8in16 for all shipped DXT, 8in32 for A8R8G8B8, none for L8); VERTEXBUFFER swaps its block
  per element by the unit of each element's VertexFormat, the descriptor found through pegasus
  tRMeshData (36,025) and tRBlendShapeData (1,658; stream s of the descriptor = vertex buffer s
  of the MeshHelper); a buffer seen with two different layouts, or with none, is an error;
  INDEXBUFFER swaps 16- or 32-bit indices (all shipped: 16).
- PC pass: Texture 52 -> 28 bytes (`Rw4Texture`: data id, pool 1, PC D3DFORMAT, size, depth,
  mips, type) with its pixel object replaced by raw untiled data (per cube face all mips, rows
  tightly packed, no header, align 16, size = `Rw4TextureDataSize`); VertexDescriptor 16 + 17n ->
  16 + 16n (`Rw4VertexDescriptor`, PC D3DDECLTYPE); VertexBuffer 40 -> 16, IndexBuffer 36 -> 16;
  HEND3N vertex elements re-encoded as DEC3N in place. Arena::write lays main memory out again.
  Every GPU-data block must have exactly one owner or the arena fails naming the block. After
  `remap_xb2_to_pc` all GPU data is class 1 / 0x10030. The swap layer refuses PC-layout objects.
- `sk8re census` (`tests/reports/re-census.txt`): 58,037 textures: DXT1 47,984 + 148 cube, DXT5
  9,901 + 2 linear, L8 1, one 32x32x32 A8R8G8B8 volume (`content/textures/cubemap.rx2`, the colour
  cube); all power-of-two; 312 have level 0 in the packed mip tail (no mip page). The layout's
  extent equals the pixel block size for every texture. 22 vertex layouts.
- `sk8re test`: swap twice identical for all objects and all 167,763 blocks; PC layout written
  (4-class) and re-read for 56,964 arenas; every Rw4Texture checked field by field and its data
  size by the ABI rule; every texture's data also built by the other order (untile the big-endian
  block, then swap) is identical; vertex data equal to an independent per-element swap + HEND3N
  re-encode; descriptors checked field by field; GPU data 5.87 GB -> 4.69 GB (tile padding gone).
  HEND3N -> DEC3N: 15.9 M values, max error 0.00098 (half a DEC3N step).
- `sk8re vertex-stats` (decoding through the PC objects only): positions all inside their
  tRMeshData bounding box, normals / tangents / binormals unit length, skin weights sum to 255,
  all indices < vertex count.
- `tests/re_compare.py`: reads the raw texture data with the Rw4Texture metadata only, compares
  the bytes with SkateToolkit's independent untiler and an own BC1/2/3 / L8 / A8R8G8B8 decoder
  with the toolkit's decoder; 3 textures fail the mip-likeness threshold on content (a noise
  texture; a 64x16 whose 1x4 mips are lighter; tail positions checked by eye).

## Animation databases (`src/fmt_abin.cpp`, `fmt-test --only abin`, `tests/abin_check.py`)

248 `.abin` (21 in `anim.big`, 227 in `scene.big`, 110 MB). Readers: `DataBase::SetDBContent`
(`sk8/code/anim/DataBase.cpp:91`), layouts in `anim/shared/animformats.h` + `animationpart.h`,
frames in `animcmd/extractpacked.cpp`. All raw casts; the PC file is the same bytes with every
value little-endian in its own width (no layout change, sizes identical).

- Container: DBINFO header (its `mSize` covers the file), then `DataHeaderSt {u32 mSize, mType,
  mFormat, mPadding; FastString<36> mName; 8 pad}` records, data at +48, sizes multiples of 16, a
  16-byte record of size 0 ends the file. `Util::FastString<N>` is ceil(N/6) u32 words (base-38,
  compared as integers, so the name maps sort the same on PC). Padding is 0x00 or 0xCD.
- Types shipped: 2241 animations, 363 poses, 247 hierarchies (`Hand_Over_Cam1` has none), 1
  physics-params, 6 blend spaces, 665 phase blends, 92 switch nodes; 24,600 animation parts;
  6,517 attributes (types 0 real, 3 contact; 1 vector handled, 2 has no value layout -> pending).
- 16-bit fields: `HierarchyData::mNbBones/mHasTrajectory`, `HierarchyPart::mIsAnimated/
  mPartNameIndex`, `PoseKey {s16, u16}`; 8-bit: `AttributeHeader_::mAttributeType`. Everything
  else outside the frames is u32 / f32 (blend space volumes: NMatrix, NVector, heights, indexes).
- AnimationPart `{u32 masks[6] (S lo/hi, Q lo/hi, T lo/hi), u32 bitfield, u32 SQT offset}`,
  bitfield: bit 0 channel, 1-6 bones - 1, 7-24 frame size, 25-29 part name index, 30 compressed
  T, 31 float rotations. Channel coefficients (bones x f32, padded to 16) follow when bit 0 is set.
  `AnimationData::mNbFrames` frames (poses: 1) of `frame size` bytes; per bone the selected
  channels: scale 3 x f32, rotation QuatCompress u32 or 4 x f32, translation 3 x s16 / 8191 or
  3 x f32; bone 0 of the part at hierarchy offset 0 (the trajectory) always 3 x f32. The rule is
  checked on every part: the stored frame size matches the computed layout on all 24,600, and the
  hierarchy agrees with the size-derived choice wherever both apply.
- Swap units of the frames on PC: 32-bit for f32 / u32 fields, 16-bit for each int16. The decoders
  must read them that way (docs/DECISIONS.md, "proposed (abin lane)"): `Scalar_ExtractPackedN`
  as is; `Vector_ExtractPackedN` with `VEC_LOAD_UNALIGNED(p) = sk8_vmx_loadu_raw(p)` (fields are
  at 2 mod 4 after a 6-byte translation, so neither `__lvx`+`__lvsl` nor `sk8_vmx_loadu_u8`
  works) and `__vupkhsh(sk8_vmx_halves(t))` for compressed translations. The 16-byte loads stay
  inside the file buffer (records end 16-aligned, the 16-byte end record follows).
- Verify (per file): `FlatSwap` claims every byte once (no unclaimed non-padding bytes), LE -> BE
  round trip identical, every frame decoded (game algorithm) from the BE input and the LE output
  bit-identical, finite, |q| - 1 < 1e-3, bone translations beyond 100 m in < 1 % (three NIS
  scenes hold one or two glitch frames with the whole skater at 50-1800 m), trajectories < 5 km
  (NIS trajectories are world positions), < 10 % of frame steps jump by more than 90 degrees about
  a new axis (shipped: 0.017 %; spinning wheels turn about one axis and are not counted).
- `tests/abin_check.py <be dir> <le dir> --toolkit <SkateToolkit>`: an independent Python walker +
  decoder on both byte orders, and SkateToolkit's own Skate 1 reader on the BE files against it.

## Non-arena formats (`include/sk8conv/fileconv.h`, `src/fmt_*.cpp`, `fmt-test`)

Registry: each `src/fmt_<name>.cpp` registers `{name, reason, source, match, convert, verify}`;
`classify()` turns a matching file into `ItemKind::Convert`, the tree driver writes the result
(loose) or packs it in place of the member; a `Pending` result is never written loose and is
carried over inside its archive (archive incomplete). `src/fmt_util.h` `FlatSwap` claims every
byte once by width (unclaimed non-zero bytes throw); `flat_roundtrip` runs the walker on the
output little-endian and must give the input back. `sk8convert fmt-test <root> [--only <name>]
[--pc-shaders <dir>]` converts and verifies every match (report `tests/reports/fmt-test.txt`),
`fmt-convert <in> <out>` one file, `fmt-list` the table. `convert --pc-shaders <dir>` supplies the
PC shader tree (not part of the converter stamp: use `--force` after a shader rebuild).

| format | files | conversion | game side (PC build) |
|---|---|---|---|
| `vault` skater.vlt + skater.bin | 2 | typed walk of both files from the export records (vault type table, 83 struct layouts), PtrN slots | raw, no swap (`skater_attribsys.cpp:482`, `attribloadandgo.cpp:366,504`); Lua blobs stay as is (`lundump.c:233` swaps by header) |
| `apt`, `apt-const`, `apt-geo` | 682 each | field swap incl. ActionScript operands; character flag bit-fields re-packed | raw casts, no swap (`AptLoad.cpp:683`, `AptAnimation.cpp:99-330`, `aptanimation.cpp:286`) |
| `localizer` LANGUAGE_*.BIN | 48 | kept (little-endian on disc), validated | **must disable** the unconditional `rw::ForcedEndianSwap32/16`: `Localizer.cpp:261,267,291,293,314,318`, `LocalizerChunk.hpp:43-45,75`, `LocalizerHistogram.cpp:21,24` (via `localizer.hpp:28-41`) |
| `locale` LOCH .loc | 5 | kept, validated | none: `little_get` (`locale.cpp:96`), UTF-16 swap only on big-endian hosts (`:108-140`) |
| `ice` ice.bin | 1 | kept, chunk tree validated | none: `EndianSwap32/16` (`icemath.cpp:268,284`) store host values as LE bytes (identity on PC); packed elements are bit streams |
| `subtitle`, `scenebin`, `progress` (.sp) | 1, 1, 3 | field swap | raw casts (`subtitlemanager.cpp`, `scenebindirectory.cpp:296`, `progressionmanager.cpp:1340`) |
| `font` .gfn | 7 | rebuilt with the parts the game reads (header, char table, shape, texels); `tShape` bit-fields re-packed (Xbox top-bit-first); kerning table / FSH attachments dropped (never read) | raw casts (`font.cpp:186-470`) |
| `recipe`, `parts`, `strings` | 84, 2, 2 | ByteStream walk of `CharacterSchema::Unpack`; `CACPart` 8-bit bit-fields are byte-position stable | host-order ByteStream / raw casts |
| `shader` .o in render.big | 318 | replaced by the PC RWSH container of the same name; xboxMicrocodeHash must equal SHA-1[:8] of the shipped debug object | - |

Pending: `data/progression/modified_progress.sp` (record size 976 = an older struct; the game
never loads it and would assert, `progressionmanager.cpp:1336-1373`).
