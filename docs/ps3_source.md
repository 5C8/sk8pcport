# PS3 game files as a converter source

Goal (user request 2026-11-21, docs/DECISIONS.md "Later goal"): `sk8convert` and the first-run import accept the
PlayStation 3 copy of Skate as well as the Xbox 360 one and build the same kind of PC data (RW4w32 etc.) that the
same `sk8.exe` runs.

Source examined: `<extracted PS3 disc>`, an extracted, decrypted US disc: `PS3_DISC.SFB`,
`PS3_GAME\{PARAM.SFO, ICON0.PNG, PIC1.PNG, PS3LOGO.DAT, USRDIR\{EBOOT.BIN, data\}}`. PARAM.SFO: TITLE "skate.",
TITLE_ID `BLUS30059`, VERSION 01.01, CATEGORY DG, PS3_SYSTEM_VER 01.8200; files dated 2007-08-29 (the Xbox retail
disc's `default.xex` was linked 2007-08-22: the same release). `data\` has 142 files, 4.98 GB (Xbox retail disc:
139 files, 5.08 GB). No `jobs\` folder in this copy (SPU jobs are inside EBOOT.BIN; not needed either way).

Method: `sk8convert tree-hash` of both trees, then every archive opened on both sides and compared member by member
(decompressed bytes), arenas object by object in dictionary order (`<work>\ps3_work\scripts`, Python with
SkateToolkit's readers). Xbox side = the retail disc image (render.big, scene.big) and the 2007-10-11 folder for the
134 files that are identical to the disc.

## Summary

| | |
|---|---|
| identical files | 4 `.hla`, `skate.ems`, `BAM.loc`, `DIST_ProxyHulls.loc`, `MEDIASAVEEMPTY.JPG`, 30 of 31 movies (`.vp6`, audio inside included), 20 thumbnails |
| identical archive members | 2984: all 248 `.abin` (anim.big, scene.big incl. `ice.bin` = the retail one), Apt 679 of 682 movies + all 682 `.geo`, 7 fonts, ROPA `.r2b`, CAC `.recipe/.parts/.strings`, every `.xml/.lua/.lef/.pat/.sp/.shk` in miscgame / miscload, 127 effect `.fxml` |
| arenas | same names, `.psg` (PS3) for `.rx2`; Apt textures `.rps3` (PS3) for `.rx2`; world stream `.psf .psm .pss .pst .pmm` for `.xsf .xsm .xss .xst .xmm` |
| differ, same layout (byte order is big-endian on both) | vault `skater.vlt` (same size) + `skater.bin` (+32 bytes), 3 Apt movies + constants, 3 English language packs, `.toc` asset tables (6-class descriptors), memcard `.loc`, colour cubes (Z-curve), `input.cfg` (PS3 pad) |
| audio | every bank and stream differs: **EA Layer 3 (codec 5, `EL31`)** instead of EA-XMA (codec 3); same container formats |
| shaders | 318 Cg objects in `render.big` with exactly the names of the Xbox shader objects (minus the retail-only `_graffiti` ones): every one has a PC container (built-in) |
| only on PS3 | `capture\readme.txt`, `fe\memcard\ICON0.PNG / PIC1.PNG / ICON1.PAM` (PS3 save icons) |
| only on Xbox | `fe\memcard\corrupt1.xbx` (not read by the code), `*.updb` shader debug links (166), the seven `_graffiti` effects, 6 `.grain` banks, 2 `nis.big` streams |

## Per format

### Arenas (RW4)

Magic `\x89RW4ps3\0`, big-endian, 32-bit pointers, **6 base resource classes** (Arena struct 0xC0, sections at 0xC0
instead of 0xAC). All GPU data is class 5 (type id `0x10034`, Xbox: class 2 `0x10031`); class 1 (disposable) is
used for nothing in the shipped files checked so far. Object lists are the same as on Xbox, in the same dictionary
order (checked on all 1,193 marquee arenas), so arena pairs line up object by object:

| object type | Xbox / PS3 size | content |
|---|---|---|
| MESHHELPER, RENDERMODELDATA, RENDERMATERIALDATA, INSTANCEDATA, VERSIONDATA | same | byte-identical |
| TABLEOFCONTENTS (0xEB000B) | same | identical except the GUIDs of some entries (material / mesh entries: the GUID is a build-time hash; internally consistent per platform) |
| STATSDATA (0xEB0015) | same | memory statistics (platform sizes): differ |
| RENDERMESHDATA (0xEB0000) | 0x60 / 0x5C | same up to 0x50; the inline draw parameters differ: Xbox `{prim (D3DPT 4), baseVertex, startIndex, indexCount}`, PS3 `{baseVertex?, indexCount, u8 prim (GCM 5)}` |
| TEXTURE (0x200E8) | 52 / 40 | PS3 `CellGcmTexture` (format, mips, dimension, cube, remap, width, height, depth, pitch, offset = arena id of the pixels) |
| VERTEXDESCRIPTOR (0x200E9) | 16+17n / 16+8n+8 | PS3: `{u8 GCM type, u8 count, u16 offset, u16 stride, u8 RW element (PS3 numbering), u8 stream}`; GCM CMP = Xbox HEND3N bit layout (11:11:10) |
| VERTEXBUFFER (0x200EA) | 40 / 16 | PS3 `{type?, ?, size, ?}` |
| INDEXBUFFER (0x200EB) | 36 / 20 | PS3 `{type, ?, count, width, flags}` |
| GPU data (class 5) | | textures: RSX layout (DXT linear blocks, uncompressed formats Morton-swizzled unless the linear bit 0x20 is set, cube faces 128-aligned); vertices big-endian per element; indices big-endian 16-bit, end padding differs |

Plan: a PS3 -> Xbox-layout normalisation of the renderengine objects, RENDERMESHDATA and the class set before the
existing (verified) Xbox -> PC path, except texture pixels, which go straight to the PC raw layout (no Xenos tiling).

### World streams

`.psf` = SFIL with the records at 0x100 (Xbox 0x80); `.pst` = ATOC with 72-byte entries (6-class descriptors;
Xbox 64); `.psm .pss .pmm` same layouts as the Xbox tables, different stamps. BAM: 7,020 asset entries on PS3, 7,331
on Xbox (the PS3 stream is 1.82 GB against 2.01 GB): the two builds did not pack exactly the same assets.

### Audio

Same container formats as the Xbox (AEMS `.abk` + S10A, `.csi`, `.evt`, nested speech `.big`s, splicer `.bnk`,
`.grain`, `.mpf`, `.mus`, `.sns`/`.snr`), big-endian, but the samples are **EA Layer 3** (SndPlayer1 codec 5 =
`SNDPLAYER_CODEC_EALAYER31_INT` -> `EaLayer31Dec`, 'EL31') instead of EA-XMA (codec 3). The PC build already
compiles and registers rwaudiocore's own EA Layer 3 decoders (`registeralldecoders.cpp`: EaLayer31Dec, EaLayer3Dec,
Layer3Dec, XAS, PCM16, EA-XMA), so PS3 audio needs no re-encode and no extra decoder if that code decodes correctly
on PC (never exercised by the Xbox data: to verify).

`fmt-test` on the PS3 tree with the Xbox converters (first run): converted and verified unchanged: `.hdr` 1472,
`.sth` 1472, `.hla` 4, `.mpf` 3, `.mus` 3, `.bnk` 27, `.ems` 1, `.mxb` 2, `.vp6` 31; refused (PS3 variant fields):
AEMS `.abk` 186 ("run-time header fields not as shipped"), `.csi` 7, `.grain` 8 (word 3 = 29), `.evt` 4.

### Other formats

| format | result of the Xbox converter on the PS3 file | notes |
|---|---|---|
| vault `skater.vlt` / `.bin` | converts and verifies | 147 classes on both, 204,951 attribute values compared: 1 differs (an array entry 0x2E8 vs 0x301); `.bin` is 32 bytes longer |
| Apt `.apt/.const/.geo` | all 682 convert | 3 movies differ: `replay`, `mymediafootage`, `mymediaphoto` (PS3 adds a switch delay timer) |
| Localizer `LANGUAGE_*.BIN` | convert | 3 English packs differ (PS3 wording, e.g. "Xbox LIVE" -> "ONLINE") |
| memcard `LOCALE_*.loc` | convert | **different message set**: the PS3 realmemcard messages (38 strings: "memory card (PS3)", slots, format), the Xbox code indexes the Xbox set (27 strings): open |
| colour cubes `.rgb` | "converts" with the Xenos untile, which is wrong for PS3 | PS3 cubes are Z-curve (docs/DECISIONS.md 2026-11-19): needs the PS3 path |
| `input.cfg` | text | PS3 control scheme: PS3 button numbering, `garg0/garg1` (SixAxis), sensor buttons: the Xbox input code needs its own numbering: to translate |
| shaders `.o` (Cg) | pending (no Xenos hash) | mapped by name to the built-in PC containers |
| `.toc` asset tables | | 6-class descriptors |

## Implementation (converter, commit ae7333c)

| what | where | how it was checked |
|---|---|---|
| source detection: disc root / PS3_GAME / USRDIR / data folder, PARAM.SFO (TITLE_ID BLUS30059 or title "skate."), build `ps3-us` | `src/source.cpp` `open_game_source`, `read_param_sfo` | `sk8convert source-info` on all four folders; Skate 3 PS3 (BLUS30464) refused by name |
| platform of a tree (`.psg` / `.psf` / `.rps3` present) | `fileconv.cpp` `detect_source_platform`, set by the tree driver and fmt-test | |
| RW4 `ps3` target (6 classes) | `arena.cpp` `target_ps3` | all 42,437 PS3 arenas parse |
| PS3 renderengine objects -> Xbox model: VertexDescriptor (GCM type x count -> Xbox VertexFormat, RSX attribute -> ElementType / usage), VertexBuffer, IndexBuffer, tRMeshData draw parameters (12 -> 16 bytes, GCM -> D3D primitive), vertex data (UB256 words reversed, half3 -> FLOAT16_4 w = 0), classes 4 / 5 -> PHYSICAL | `src/ps3_renderengine.cpp` `ps3_to_xb2` (called by `convert_arena`) | mapping measured on every arena pair (scripts/vdmap.py, vbcmp.py); PC output of PS3 and Xbox arenas compared object by object (scripts/pccmp.py): VD / VB / IB / meshes / GPU data identical where the assets are the same |
| PS3 textures -> raw PC data (DXT copied; A8R8G8B8 / 16-bit unswizzled, RSX Morton order incl. 3D; cube faces 128 apart, last unpadded; 36- and 40-byte headers) | `ps3_texture_swap` (types_renderengine.cpp), `renderengine_to_pc`, `ps3_to_pc_data` | particletextures 9/9 textures identical to the Xbox-derived ones; globaltextures 2/3 (the third is a different asset: 1024x512 DXT1 on PS3) |
| streams `.psf .psm .pss .pst .pmm` -> `.csf .csm .css .cst .cmm` (PS3 records at 0x100 strides, header 0x100 -> 0x80; ATOC 72-byte entries) | `tree.cpp` `do_stream`, `stream_out.cpp` `descriptor_xb2_to_pc` (6 classes) | `--verify` re-read of every stream table |
| ATOC `.toc` with 6 classes, `.psg` / `.rps3` names -> `.rw4` (ids re-hashed, name table rebuilt for `.rps3`) | `tree.cpp` `convert_asset_map`, `rename_atoc_arenas` | 9 tables complete, verified against the written arenas |
| shaders: Cg programs (profile SCE_VP/FP_RSX) -> the PC container of the same name | `fmt_shader.cpp` | 318 / 318 |
| colour cubes: PS3 Z-curve -> PC linear | `fmt_colourcube.cpp` | cc_danny = identity within 0.47/255 |
| AEMS banks: LP64 layout (ModuleBank 120, Module 104, MODULEINSTANCE 48, widened states 0, 1, 2, 4, 5, 9, 15, 27, 37, 39, all states 8-aligned) -> Xbox layout | `fmt_aud_aems.cpp` `ps3_to_xbox` (prototype scripts/aems_conv.py) | all 186: byte-identical to the Xbox bank up to the sample bank except 13 banks with per-platform content (sample priorities, one parameter); fixup / interface tables equal modulo the sample bank size |
| `.csi` (8-byte pointer layout, platform 7 -> 5), `.evt` CSIS subscriptions 64 -> 32 bytes, `.grain` word 3 29 -> 28 | `fmt_aud_path.cpp`, `fmt_aud_spch.cpp`, `fmt_aud_misc.cpp` | fmt-test 7 / 4 / 8 verified |
| `input.cfg`: PS3 pad names bound to the Xbox driver's buttons, sensors 0, garg0 / garg1 -> left stick axes | `fmt_inputcfg.cpp` | fmt-test; diff reviewed |
| PS3 save icons (`fe/memcard/*.PNG / .PAM`) dropped | `container_out.cpp` | |

PC output of the PS3 path against the Xbox path (marquee, livingworld, missions, aipaths, screens: 2,447 arenas,
scripts/pcbigcmp.py): all 6,385 Texture objects, 797 / 797 descriptors and meshes, 790 / 790 vertex buffers and
1,594 / 1,594 index buffers identical; GPU data blocks 7,206 identical, 1,563 differ (other assets on PS3, index padding);
the CLUSTEREDMESH collision objects differ only in two run-time pointer slots that hold build-machine garbage.

CLI result (`sk8convert convert <PS3 data> <out> --verify`): 142 files, 4.98 GB in, 42,437 arenas converted, 9 tables
complete, 35 containers verified, 0 failures; pending only `data/progression/modified_progress.sp` (the same older-layout
file the Xbox data has, never loaded). 260-690 s on the USB disk (shared with other builds). The Xbox disc converted with
the same build is byte-identical to the earlier import (138 / 138 files).

## Decisions (user, 2026-11-21; docs/DECISIONS.md)

* **Save / load messages: neutral PC texts** for both consoles' data, built into the game in the 5 languages and keyed
  by the Xbox message ids (MemcardManager.cpp `kPCMemcardTexts`, listed in docs/pc_memcard_texts.md). Before, the PS3
  `LOCALE_*.loc` (the PS3 realmemcard message set, other ids) made the memcard boot check crash (no text for id 0).
* **Button wording follows the pad on either console's data**: prompts_ps_strings.txt now also holds Xbox rows
  (`xbox:` prefix, tools/prompts/make_xbox_strings.py): the Xbox text of every PlayStation row, and for the 70 English
  labels where the US retail PS3 table words buttons / the pad / console services differently (82 differ; 12
  content-only ones are left to the data, listed in the script) the Xbox text and the retail PS3 text.
  pc_prompts.cpp installs the PlayStation rows for a PlayStation pad and the Xbox rows otherwise.
* **Soft wheels roll with the hard-wheel grain banks** where the data has no soft bank (PS3), a PC deviation
  (SFXObj_SkateBoard.cpp, after the banks load); the missing-bank guard stays as a safety net.

## Game-side results (sk8.exe from master + this work, RelWithDebInfo, offscreen 1280x720)

| check | result |
|---|---|
| archive member and asset-table names | the PS3 archives / ATOCs name everything with '/', the Xbox ones (and the paths the game hashes) with '\\': first run crashed in cFont::InitGraphics (no shader found). The converter now writes '\\' for PS3 sources (tree.cpp) |
| EA Layer 3 through the game's own decoder (`sk8audio_path_test`, the same sounds from both converted trees: Church_Bells bank sample, FE.abk sample 0, a maincast speech line) | Xbox EA-XMA vs PS3 EA Layer 3 renders: waveform correlation 0.9997 / 0.978 / 0.9995 per content channel after the codec delay (256 / 2304 samples), equal RMS. No re-encode, no new decoder needed |
| first-run import helper (`sk8convert import <PS3 disc root> <out>`) | SOURCE `ps3-us`, RESULT OK, 142 files, 216 s (resumed after a 30 s first try), marker `build ps3-us`; output identical to the CLI tree |
| first-run import in the game (`sk8.exe --import-source <PS3 disc root> --import-shots`, 32-bit helper) | progress window (phase, files, GB, remaining, Cancel), helper exit OK, 142 files, data ready at 367 s, marker `build ps3-us`, the game then starts and plays the intro movies |
| boot, normal front end | EA / intro movies with audio (EAHD bumper, Skate EA intro), title "Press START", loading |
| debug front end -> free skate (BAM, sp_u1_start) | 170 s skating idle in Suburbs, HUD and minimap, no crash; side by side with the Xbox-derived data: same scene, the PS3 colour grade slightly different (its own cubes) |
| in-game audio | 5.1 output present the whole run, level like the Xbox data (RMS 0.015 vs 0.013) |
| skateboard rolling sound | the PS3 disc has no `*_soft.grain` banks (the vault names them; the Xbox disc has them, neither has `wood_ply_*`): AudBoard read a NULL bank and crashed at 88 s. PC guard in SFXObj_SkateBoard.cpp: no grain player on a missing bank (logged once); since the user's decision soft wheels use the hard-wheel banks on PS3 data |
| normal front end -> career start | **crashes in the memcard boot check** (RealmcCore::Locale::GetString NULL) because the PS3 LOCALE_*.loc lack the Xbox message ids (open point below). With the Xbox English LOCALE dropped in loose for the test only: title -> no storage device -> skater select -> name entry -> main menu -> career -> GameLoad -> Create A Skater, PS3 CAC models fine |

## Verification after the decisions (worktree build of master + these changes, offscreen, no loose Xbox file)

| check | result |
|---|---|
| normal front end on PS3 data, no saves | boot, title, the save check shows the PC text ("Saving is not available. You will not be able to save or load games." / Try again / Continue without saving), no crash |
| normal front end on PS3 data with a saves folder | title -> "no skater profile" -> skater select -> create -> name entry -> autosave YES -> `ALIAS_1.sav` + `.info` written -> main menu -> career -> game load -> Create A Skater, no crash |
| loading | next start: skater select lists "1" -> loaded -> career continues (game load, Create A Skater) |
| audio heap | the first saving run ran out of the console-sized AudioHeap (32 MB) at the career load (Treatments.abk, the PS3 banks are larger); PC heap 48 MB (memcategoriessetup.h): no further failure |
| prompts, SK8_PROMPTS=xbox / playstation | main menu on PS3 data: "Xbox LIVE" with A/B art / "ONLINE" with cross/circle art; on Xbox data the same two results |
| soft wheels on PS3 data | log: "6 soft-wheel grain banks missing (PS3 data): soft wheels use the hard-wheel banks", the missing-bank guard no longer fires (it did at 44 s before), audio RMS rises from 0.012 idle to 0.016-0.022 while pushing (debug FE free skate, Alex Chalmers, soft wheels) |

## Status

Done: converter (CLI + first-run import) for the PS3 folder, 0 failures; boot, movies, audio, menus, saving, loading,
career start and free skate on PS3-derived data; neutral PC save texts, pad-following button texts and the soft-wheel
mapping for both consoles' data. Not done: the other PS3 regions (only the US disc was available); non-English PS3
button wording (the US disc has English only).

Update 2026-11-27: disc images (.iso) are read directly and the European disc (BLES00125) converts and plays
(next section); still unseen: Japanese / Asian PS3 discs.

## Disc images (.iso) and the European disc (2026-11-27)

User request: "make the startup converter work on the ps3 iso". Before this, `sk8convert source-info / import` and the
first-run window refused a PS3 `.iso` ("This file is not an Xbox 360 disc image (no XDVDFS volume ...)"): only the
extracted PS3 folder worked. Test image: `<Skate PS3 EU disc>.iso` (8.7 GB, + a generated `.CUE`), Skate PS3
**Europe, BLES00125**, PARAM.SFO TITLE "skate.", VERSION 01.00, PS3_SYSTEM_VER 01.9000.

### The image

| | |
|---|---|
| file system | ISO 9660 (primary names upper case: `PS3_GAME/USRDIR/DATA/AUDIO/AMBIENCE.BIG;1`) + a Joliet tree (sector 17, `%/@`) with the real-case names, the same as the US folder (`data/audio/ambience.big`) |
| sector 0 / 1 | sector 0 = plain-range table (`u32 BE count`, `u32 0`, then inclusive `{first, last}` sector pairs: here 3 ranges 0-0x5BF, 0x2CB500-0x2CF99F, 0x3EEF20-0x40EF3F); sector 1 = `"PlayStation3"` + disc id `BLES-00125` |
| encryption | 4,105,408 sectors lie outside the plain ranges; on a pressed disc (raw / Redump dumps) they are AES-128-CBC with the per-disc "disc key", IV = sector number big-endian. **This image is already decrypted** (EBOOT.BIN at 0x5C0 starts `SCE`, `.big` files `BIG4`) but keeps the table, as decrypting dumpers do |
| big files | `BAM.psf` (1.82 GB) is two ISO extents (flag 0x80, split at 1 GB), contiguous |
| contents | 250 files; `PS3_GAME/USRDIR/data` 243 files, 8.03 GB; plus `PS3_UPDATE/PS3UPDAT.PUP` (firmware, ignored) |

### European disc vs US disc (file by file, tree-hash of both)

The EU data is the US data plus the other languages: 140 of the 142 US files are **byte-identical**; the extra 101
files are French / German speech (`audio/french|german/*`), French / German movies, `ea_id_*` / `eahd_bumper_*` for
French / German / Italian / Spanish, and the text packs `big/french|german|italian|spanish.big` (+ `.bh`). The only
changed file is `big/render.big` (+ `.bh`): it also carries the seven retail `_graffiti` effects (like the Xbox retail
disc), which the converter already drops (no PC shader; container_out.cpp). Nothing new needed converting.

### Implementation (branch ps3-iso-converter)

| what | where |
|---|---|
| ISO 9660 / Joliet reader as an `ImageFs` (mounted under `<iso>::`, case-insensitive, Joliet names preferred, primary names lower-cased when there is no Joliet tree; multi-extent files joined when contiguous, refused otherwise) | `port/converter/src/ps3iso.cpp`, `include/sk8conv/ps3iso.h` |
| region table; "already decrypted" test: up to 8 files that start in an encrypted range and have a known magic (EBOOT.BIN / .self / .sprx `SCE`, .big `BIG`, .png, .sfo) | `Ps3IsoFs::decide_encryption` |
| encrypted images: disc key from `<image>.dkey`, `<image>.iso.dkey`, `<image>.key` or the only `.dkey` in the folder (32 hex digits or 16 raw bytes), proven on the same magics; sectors decrypted while read (`ImageFs::read_at`, a new virtual with the old behaviour as default, used by `InputFile` for files inside an image) | `ps3iso.cpp`, `io.h` / `io.cpp` |
| messages: no key -> "This PlayStation 3 disc image is encrypted (a raw / Redump-style dump, N encrypted sectors). Put its disc key next to it as "<name>.dkey" ..."; wrong key -> "The disc key in ... does not decrypt this PlayStation 3 disc image" | `source.cpp` `open_ps3_image` |
| detection order in `open_game_source`: folder (PS3, then Xbox), PS3 image (`is_ps3_disc_image`: sector-1 magic, or ISO 9660 with `PS3_GAME/PARAM.SFO`), Xbox image | `source.cpp` |
| BLES00125 known (`is_skate_ps3_title`), build name `ps3-eu` (US stays `ps3-us`); the description / marker says `PS3 disc image BLES-00125, decrypted` (or `encrypted, disc key <file>`) | `source.cpp` |
| first-run window: file filter "Xbox 360 or PlayStation 3 disc image (*.iso)", intro text names both consoles for images and folders, the progress screen says what was found: "PlayStation 3 disc image (Europe): <path>", "Xbox 360 game folder (retail): ...", from the helper's SOURCE build field | `port/firstrun/firstrun.cpp` `source_kind_text` |
| CLI: `sk8convert ps3-iso info <iso>` / `aes-test` / `encrypt-copy <plain.iso> <out.iso> <key>` (test helper: a pressed-disc style copy + `.dkey`); `<iso>::<path>` arguments mount PS3 images too | `cli/src_commands.cpp` |

### Checks

| check | result |
|---|---|
| `ps3-iso aes-test` (FIPS-197 C.1, SP 800-38A F.2.1, sector round trip) | AES OK |
| `source-info skate.ISO` | `disc image ...skate.ISO; PS3 disc image BLES-00125, decrypted; PS3 PARAM.SFO title BLES00125 "skate." version 01.00 system 01.9000; data 243 files 8033.3 MB; build ps3-eu` |
| encrypted copy (`encrypt-copy`, random key, 3.6 min) | `ps3-iso info` finds the `.dkey` and proves it; `tree-hash` of all 250 files (8.3 GB) through the decryption = the plain image's, file for file; without the key / with a wrong key: the two messages above |
| `sk8convert import skate.ISO <out>` (the first-run helper; 32-bit, built-in PC shaders, 16 threads, USB disk) | RESULT OK, 243 files in 237 s, 42,437 arenas, 9 asset tables complete, 48 containers complete + `miscload` with the known never-loaded `modified_progress.sp`, 0 failures; marker `build ps3-eu` |
| PC output of the EU image vs the US folder converted by the same build | the 139 files both have are **byte-identical** (render.big included, since the graffiti members are dropped); the EU tree adds the 101 language files |
| PC output of the EU image vs the Xbox data (`<converted PC data>`, the 2007-10-11 Xbox tree) | the same archives, streams, speech folders (english / french / german) and movie set; the Xbox tree has in addition the dev build's loose `content/data` arenas (8,242), `fe/languages` and 6 more stream sets (dev data, not a PS3 gap) |

### Game on the European data (2026-11-27)

sk8.exe of master 3bbec6f3 (a copy named sk8ps3t.exe; the game code of this branch differs only in the first-run
window), `--data` = the EU-ISO import, offscreen 1280x720, no saves:

| check | result |
|---|---|
| debug FE auto-start (`debugfe.ini` World=BAM, Location=sp_u1_start, Alex_chalmers) | game load done at 23 s, 217 s idle in Suburbs, HUD + minimap, 700-850 fps, no crash, 5.1 audio RMS 0.012-0.016 |
| scripted skating (`--autopress`: pushes, left / right stick turns, right-stick ollies, 35-95 s) | pushes to 16 km/h, steers, ollies; the skater landed a "Switch BS 50-50" grind on a ledge; audio RMS 0.016-0.021 while pushing vs 0.013 idle; no crash in 150 s |
| first-run import inside the game (this branch's sk8.exe as sk8ps3t.exe, `--import-source <Skate PS3 EU disc>.iso --import-shots`) | window: "Converting the game data / PlayStation 3 disc image (Europe): <Skate PS3 EU disc>.iso", data ready at 182 s, marker `build ps3-eu`, then EA intros and the title "Press START to continue" with no crash; the installed data equals the CLI import file for file (built-in shaders vs `--pc-shaders`) |
