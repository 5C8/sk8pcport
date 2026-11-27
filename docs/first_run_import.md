# First-run import of the Xbox 360 game data

(The PS3 copy is accepted as well since 2026-11-21: "Select game folder" with the extracted PS3 disc's root folder,
PS3_GAME, USRDIR or the data folder; PARAM.SFO is checked instead of default.xex. Since 2026-11-27 also "Select disc
image" with a PS3 .iso (decrypted, or encrypted with its .dkey next to it), read in place like the Xbox image; the
window names the console and region it found ("PlayStation 3 disc image (Europe): ..."). docs/ps3_source.md
"Disc images".)

`sk8.exe` started without `--data` keeps its game data in `<exe dir>\data`. When there is no valid PC
data there, a small window opens before the game window and the renderer exist, asks for the player's
Xbox 360 copy of Skate, converts it for the PC with a progress bar and then starts the game in the same
process. `--data <dir>` (tests, the playtest launchers) skips all of this and behaves as before.

Code: `port/firstrun/firstrun.cpp` (`sk8pc/firstrun.h`; portable C++17 + SDL3, no OS calls), called from
`PlatformStartup` (`port/platform/platform.cpp`) after the log opens and before `PathsInit` / the file guard
/ the game window. Only `sk8.exe` (CMake target `sk8pc`) enables it (`EnableFirstRunImport()` in `port/sk8pc/sk8pc_exe.cpp`),
so the platform test tools never open the window. The import itself is `sk8::import_game`
(`port/converter/include/sk8conv/import.h`, `src/import.cpp`): the same converter library as `sk8convert`.

**The conversion runs in a helper process**, `sk8convert.exe import <source> <exe>\data.importing`
next to the executable (built and copied by the game's CMake), started
with `SDL_CreateProcess` (portable; no console window) and followed through its stdout lines (`SOURCE`,
`PROGRESS`, `LOG`, `RESULT`; cancel = a `cancel` line on its stdin, or the end of stdin when the game goes
away). In-process conversion was tried first and crashed: the game's global `operator new` is the console's
XAllocator (`xcore/memory.cpp`), which is not set up before the game starts and is not made for gigabytes of
short-lived blocks on 16 threads (`StompAllocatorLite::MallocAligned` wrote to NULL on a 485 MB music
stream); everything the converter allocated would also have stayed in the game's 4 GB address space. The
game process only reads markers (`check_pc_data`, which needs the converter stamp) and renames the finished
folder. The 32-bit helper peaks at about 1.2 GB working set on 16 threads (ISO and folder, measured), is linked
/LARGEADDRESSAWARE (4 GB address space on 64-bit Windows), and its output is byte-identical to the 64-bit CLI's.

## When it runs

| `<exe dir>\data` | result |
|---|---|
| `sk8_data.txt` (completion marker; `sk8pc_data.txt` of builds before 2026-11-21 is read too) with this executable's converter stamp | valid: the game starts |
| no marker, but `big\` and `content\textures\globaltextures.rw4` | valid (PC data made by `sk8convert` or by hand, e.g. a junction to a CLI tree): used as it is, logged |
| missing or empty | import |
| marker of another converter version | import; the window says why and also offers "Start with old data"; after a successful import the old tree (made by an earlier import) is removed, never through a link |
| anything else (e.g. Xbox data copied there) | import; the old folder is kept as `data.previous` |

The marker is written last, into `data.importing`, and only then is `data.importing` renamed to `data`:
a half import never counts as valid. It records the converter stamp, the data build, the source
(path, default.xex title id / version / media id / link time), the file count and the date.

## The window (SDL3)

Window title "Skate"; dark background, "SKATE" title with "Setting up" under it, an orange rule, 8x8 SDL debug
font at 2x/5x (no art from the game).

1. **Choose**: "Select disc image (.iso)" (`SDL_ShowOpenFileDialog`, filter `*.iso`) or "Select game folder"
   (`SDL_ShowOpenFolderDialog`), Quit. Keyboard: Tab / arrows, Enter, Esc.
2. **Checking**: the choice is opened and checked on a worker thread (`sk8::open_game_source`):
   a disc image must be an Xbox 360 XDVDFS image, a folder must be the disc root (`default.xex` + `data\`) or
   the data folder itself; `default.xex` must be Skate (title id `45410813`); the data folder must have
   `big`, `content`, `audio`, `fe`. A wrong choice shows the reason in red and returns to step 1.
3. **Disk space**: the Xbox data size + 512 MB must be free on the executable's drive (what an interrupted
   import already wrote counts); otherwise a clear message with both numbers.
4. **Converting**: `sk8::convert_data_tree(<source data>, <exe>\data.importing)` in the helper, on all hardware threads,
   with a progress bar (input bytes), phase (scanning / loose files / streams / archives / tables), files
   done / total, GB done / total, elapsed and remaining time, current file, and Cancel. Files that need no
   conversion (movies, audio streams, text, JPEG, ...) are copied by the same driver.
5. **Checks**: any failure, an asset that could not be converted, an incomplete asset table or a pending
   item that is not on the allow list (only `modified_progress.sp`, an older record layout the game never
   loads) fails the import with the first reasons and the path of the full report
   (`data.importing\.sk8convert\import_report.txt`); the data does not become valid.
6. **Done**: the report goes to the game's log line by line and the converter's bookkeeping folder
   (`.sk8convert`: one `.state` file per source file for resuming, ~120 MB, plus the source note and the
   report) is deleted, so the installed `data` holds game data only; then marker, rename, the window closes, `SetDataRoot(<exe>\data)` and the game starts.

Cancel (or closing the window) stops at the next file or archive member; what was written stays in
`data.importing` with the converter's per-file state, so the next import **of the same source resumes**
(complete, unchanged outputs are skipped). An import of a different source starts over (the old
`data.importing` is removed). The same applies to a killed process.

Test switches (not in `--help`): `--import-source <iso|folder>` (no dialogs; a failure or a cancel quits
after 2 s), `--import-shots <dir>` (BMP of the window at each step and every 20 s),
`--import-cancel-after <s>` (presses Cancel after s seconds of conversion). Without SDL3 the import runs
headless with `--import-source` only.

## The mods' optional Skate 3 step (2026-11-27)

Belongs to the mods framework (`mods/sk8mods/firstrun/skate3_step.h/.cpp`, compiled into `sk8_firstrun` by
`mods/mods.cmake` with `SK8PC_MOD_DATA_STEP`); the hooks in `firstrun.cpp`, `firstrun.h`, `options.cpp/.h` and
`platform.cpp` are marked `mods:`. The drawing helpers moved to `port/firstrun/firstrun_ui.h` so both use them.

* After a successful import (and only then: not after "Start with old data"), the window asks the converter
  `sk8convert skate3-steps` which mods need Skate 3. None (both mod folders deleted, or a converter without the
  mods framework): the window closes as before. Otherwise the screen "Skate is ready. / Skate 3 (optional): for the
  OffBoard and High Cam mods" offers "Select disc image (.iso)", "Select game folder" and "Skip".
* A choice runs `sk8convert --skate3 <copy> --game <exe dir>` (a few seconds, mods/sk8mods/convert/mod_data.h).
  A refused copy (another game, Skate 1, a PS3 image, a modified db.big, an unknown version, a folder that is not
  Skate 3) shows the version check's message in red on the same screen; the player picks again or skips. Success:
  "Found Skate 3 Xbox 360 disc image (retail, May 2010): <path>", one "ready" line per mod, "Start Skate".
* Skip: the game starts; the MODS rows show `NEEDS SKATE 3 DATA`. Closing the window quits (the Skate 1 data stays
  installed).
* Later, without a new Skate 1 import: `sk8.exe --skate3-data` opens the window on this step alone (valid data).
* A new import of Skate 1 replaces `data\` and with it `data\mods`; the step is offered again after it. Not
  preserved on purpose: the mods' data is built from the converted Skate 1 data too (anim.big, skater.vlt / .bin,
  miscload.big, pedestrian.big are merged), so an old copy may not match the new Skate 1 data; rebuilding takes
  seconds, and the base import code stays free of mod paths.
* TEST ONLY: `SK8_TEST_SKATE3=<copy>|skip` drives the step without dialogs (with `--import-source` and no
  variable the step is skipped, so other test runs never wait on it); BMPs `skate3_NN.bmp` in `--import-shots`.

## Install folder (2026-11-21)

After the import the install folder holds only what the build put there and `data\`:

```
<install>\sk8.exe            the game (window title, Task Manager: "Skate")
<install>\sk8convert.exe     the import helper (and the developers' converter CLI)
<install>\sk8xma.dll         XMA decoder (FFmpeg, LGPL), loaded by the game
<install>\data\              the converted game data (marker sk8_data.txt)
```

The port's own files are inside the executables:

- **Shaders**: the PC RWSH containers the import puts into `render.big` in place of the Xbox shader objects are
  Windows resources of `sk8convert.exe` (CMakeLists.txt turns `port/shaders/out/data/render/shaders/{debug,final}/*.o`,
  made by `port/shaders/tools/build_shaders.py`, into RCDATA: ID 1 = index, 100.. = files;
  `port/converter/cli/embedded_shaders.cpp` serves them through `FileConvConfig::pc_shader_lookup`). `sk8.exe`
  carries the same resources (2026-11-22) and prefers them to the copies in `data\big\render.big`
  (`port/platform/embedded_shaders.cpp`, receffects `ShaderMan::ProcessShader`, by asset ID), so a shader change
  reaches an installed game with a new executable, without a new import; render.big's copies are what an
  executable without them (tests) uses. `sk8convert --pc-shaders <dir>` still takes a shader tree instead
  (developers). Linux later: the same index with `.incbin` (not done).
- **PlayStation prompt texts**: `port/sk8pc/res/prompts_ps_strings.txt` is compiled into `sk8.exe`
  (`sk8pc/embedded.h`, a generated array); nothing in `data\`, so every data tree (also the playtest roots and
  `--data` trees made before this change) gets them.

Per-user folders (not in the install folder): settings `%APPDATA%\Skate` (`video.ini`, `input.ini`; copied once
from `%APPDATA%\Skate1PC` when the new folder does not exist yet, the old one is kept), saves
`Documents\My Games\Skate\Saves` (docs/saves.md), and `%LOCALAPPDATA%\Skate\cache` (pipeline caches),
`%LOCALAPPDATA%\Skate\logs\sk8.log`, `%LOCALAPPDATA%\Skate\crashes\sk8_<date>_<time>_<pid>.dmp`. The game's own console
log (`sk8printchannelman.cpp`, on the console `d:\logs\<month-1>-<day>-<year>\<time>.log`, which on PC was the
install folder) goes beside the log file: `<log folder>\<month-1>-<day>-<year>\<time>.log` (`sk8pc::GetGameLogDir`;
with `--no-log` it stays in `d:\logs`). `--cache`, `--log`,
`--dumps`, `--config`, `--saves` still override each (tests and the playtest launchers use `--log` / `--dumps`).
POSIX later: `$XDG_CONFIG_HOME/Skate`, `$XDG_CACHE_HOME/Skate`, `$XDG_STATE_HOME/Skate/{logs,crashes}`.

## Disc images (`port/converter/src/xiso.cpp`)

Read in place, nothing is extracted: the XDVDFS volume descriptor ("MICROSOFT*XBOX*MEDIA" at sector 32
and again at +0x7EC) is looked for at the game partition offsets 0 (bare XISO), 0xFD90000 (XGD2),
0x2080000 (XGD3) and 0x18300000 (XGD1); directories are binary trees of
`{u16 left, u16 right, u32 sector, u32 size, u8 attributes, u8 name length, name}`; files are contiguous.
The image is mounted into the converter's file layer (`sk8::mount_image`, io.h) under the prefix
`<image path>::`, so every reader of the converter (listing, positioned reads, archives, streams, copies)
works on `D:\Skate.iso::data` exactly as on a folder; writes into an image are refused. Files of an image
carry the image's own time stamp, so a resumed import sees them unchanged. The CLI takes the same paths:
`sk8convert convert "D:\Skate.iso::data" <out>`, `sk8convert source-info <iso|folder>`,
`sk8convert tree-hash <root> [--out <tsv>]`.

## Retail disc vs the 2007-10-11 build

The executable's code is the 2007-10-11 `sk8_na_zd` tree; `<Skate 1 Xbox folder>` is that build's data
(default.xex linked 2007-10-12 00:00:42 UTC, version 0.0.0.1, no media id). The US retail disc
(`Skate. (USA) (Xbox 360).iso`, XGD2, default.xex linked 2007-08-22 06:59:32 UTC, version 0.0.0.1,
media id 7D3C6C51, disc 1/1) holds 139 data files; the build is recorded as `build` in the marker
(`retail` / `dev-2007-10-11`, from the link time; `sk8::GameSource::build`).

Inventory (file hashes, `sk8convert tree-hash`, both data trees):

| | files |
|---|---|
| identical on both | 134 of the disc's 139: every audio bank and stream, all world streams (BAM, proxy hulls), `content\*.big` (CAC, living world, marquee), `db\skater.vlt` + `skater.bin` (attribsys vault), `fe\screens.big` (Apt), `big\anim.big`, `big\english.big` (the language packs), `big\miscboot/miscgame/miscload/missions/ropa2/aipaths.big`, 30 of 31 movies |
| differ | `big\render.big` + `.bh`, `big\scene.big` + `.bh` (only `data\scene\ice.bin`, same size), `movies\Credits_english_ntsc.vp6` |
| only in the 2007-10-11 folder | French / German / Italian / Spanish speech, archives and movies, the loose `fe\languages\` (the same files are in `big\<language>.big`), test streams (`DIST_Pipeline_Test`, `Test_*`), `content\data\content\...` (a stray extraction of `createacharacter.big` at a path the game never reads), `jobs\` (job DLL + symbols) |
| only on the disc | none |

`render.big` on the disc: its 159 debug shader objects differ from the 2007-10-11 ones only in their
`.updb` link (the build machine's path, a signature word and the header offsets after it); microcode,
constant tables and the rest are identical, and the 159 final objects are byte-identical. The converter
pairs them (`src/fmt_shader_retail.inc`, generated from both builds, every pair checked as above), so the
same PC containers are used. The disc also has seven `*_graffiti` effects (`.fxml` + shaders) that the later
build removed; no data references them, there is no PC shader for them, and `lightmap_graffiti.fxml`
declares `Effect Name="lightmap"`, so the game's preload of every `data\render\*.fxml` could replace the real
lightmap effect: the converter drops them (`container_out.cpp`, listed as dropped in the report).

So the code-bound data (vault / attribute layouts, Apt movies and their ActionScript, animation and
stategraph databases, physics tunables in the vault, progression, save-related data) is byte-identical in
both builds: one executable runs both, no per-build code path.

## Speed (2026-11-21)

The first folder import measured 1516 s (25 min) against 194 s for the disc image. Profiled with
`sk8convert import` and wall-clock timestamps on every `PROGRESS` line, 16 threads, source and output both on
E: (USB hard disk, exFAT: about 60 MB/s when it reads and writes at once, measured with a 2 GB copy E: -> E:):

| where the time went (2007-10-11 folder, before) | s |
|---|---|
| "checking": listing + classification before the first file converts | 76-80 |
| loose `content/data/content/` (8242 arenas, 7676 of them in one directory) | 207-215 |
| other loose files (movies, music streams, tables) | ~70 |
| `BAM.xsf` stream (2 GB) | 54 |
| archives (47) | 50-62 |

Causes and fixes (`port/converter/src/io.cpp`, `tree.cpp`, `big.cpp`, `job.cpp`):

1. **Listing**: `list_files` built each relative path with `fs::relative`, which canonicalises both paths, i.e.
   opens every file and the root again (twice per file; three listings per import: the helper's source check,
   its disk space check on resume and the tree driver). Now `lexically_relative` (no I/O): the walk of the
   8548-file folder takes under 2 s. "Checking" went from 76-80 s to 1.5-2.4 s.
2. **The stray extraction is left out**: `content/data/content/...` holds the 8242 members of
   `content/createacharacter.big` extracted beside the archive (member names are `data\content\...`, paths
   from the game root). The game opens them through the archive (or as `<data>/content/createacharacter/...`),
   never at `<data>/content/data/content/...`; nothing in the source names such a path, and the retail disc
   does not have the folder at all. The tree driver now drops every loose file whose path is
   `<archive dir>/data/<path>` of a member `data\<path>` of an archive in that directory with the same size
   (reported as "copies of archive members extracted beside their archive"). The TOC tables still find those
   arenas: they are registered from the archive's own members, exactly as for the disc image. On exFAT these
   8242 small files (create, rename, state file, rename, in one 7676-entry directory) were most of the time:
   kernel CPU 222-247 s -> 28-35 s.
3. **Write while converting**: archives and the stream wrote in batch barriers (convert 4 x threads members,
   then write them while every worker waited). `ordered_pipeline` (job.h) hands items out in order to the
   workers, at most 4 x threads ahead, and writes each one on the calling thread as soon as it and all
   before it are done: same bytes, same order, same memory bound.
4. **Large loose files** (>= 16 MB: movies, music streams; read whole, a few words changed, written whole)
   run two at a time, largest first, beside the small files on the other workers: sixteen of them at once
   made the disk seek between files and held up to 2.6 GB (largest-first on all workers, measured; the
   32-bit helper must not), and a 485 MB music stream handed out last ran alone at the end of the phase.

Not dropped: the French / German / Italian / Spanish data (movies 2.36 GB, speech 0.72 GB, language packs).
The game reads them when Windows' UI language is one of those (`XGetLanguage` -> `LanguageManager`:
`fe_movieplayer.cpp:176-188`, `sk8speechsystem.cpp:876-900`). They are the main reason a folder import
still takes longer than the disc image: about 3 GB more to read and write. The test streams
(`DIST_Pipeline_Test`, `Test_*`, 130 MB) stay as well: the debug front end lists every `*.css`. `jobs\` was
already dropped.

Results (same machine, output on E:, 32-bit helper as the game runs it, `sk8convert import`; the USB disk's
write speed varies between runs, see the repeat column):

| import | before (HEAD aa502d4) | after | repeat (after) |
|---|---|---|---|
| folder `<Skate 1 Xbox folder>`, total | 470 s (64-bit CLI: 494 s) | 184 s | 233 s (64-bit CLI: 208, 212 s) |
| folder: "checking" (until the first file converts) | 80 s | 2 s | 16 s (folder not in the file cache) |
| folder: loose files / streams / archives | 277 / 59 / 50 s | 63-80 / 35-62 / 22-66 s | |
| folder: kernel CPU | 247 s | 35 s | 43 s |
| disc image, total | 174 s | 55 s | 99 s (before, repeated: 168 s) |
| disc image: `BAM.xsf` | 60-64 s | 25 s | 45 s |

Outputs: the folder import writes 302 game files + marker, all byte-identical to `<converted PC data>` (tree-hash;
v3 also has the 8242 `content/data/content/*.rw4` left out above, nothing else differs); the disc import is
byte-identical before and after. Peak working set 1.19-1.23 GB in every run. The folder import is now limited
by the disk: about 8 GB to write (16.7 GB of disk traffic), against 5 GB for the disc image.

## Verification (2026-11-21)

Test executables in their own folders under `<work>` (RelWithDebInfo, no LTO / PGO), machine
shared with other runs (times are upper bounds).

| check | result |
|---|---|
| CLI `sk8convert convert <Skate 1 Xbox folder>\data` (fresh tree) vs `<converted PC data>` | 8544 / 8544 files byte-identical (v3 is current) |
| first-run import from the **folder** `<Skate 1 Xbox folder>` vs `<converted PC data>` | 8544 / 8544 identical + `sk8pc_data.txt`; 1516 s (162 s checking the 8548-file folder, 1351 s converting) |
| same, after the speed work (2026-11-21, "Speed") | 302 / 302 identical + marker; `content/data/content/` (8242 files) left out on purpose; 184-233 s |
| first-run import in the game (`sk8pc.exe --import-source <Skate 1 Xbox folder>`, HEAD game + this helper, 32-bit) | helper 248 s, data ready at 251 s; 302 / 302 identical to v3; restarted with the debug FE auto start: free skate in BAM (Suburbs), HUD, minimap, 212 FPS |
| CLI convert of the **disc image** (`<iso>::data`, 64-bit) | 139 files in, 138 out, 0 failures, 0 arenas / tables not converted, only `modified_progress.sp` pending; 106 s |
| first-run import from the **disc image** vs that CLI tree | 138 / 138 identical + marker; 194 s |
| 32-bit `sk8convert` (the helper) vs 64-bit, disc image | 138 / 138 identical; peak working set 1.2 GB |
| cancel after 40 s of conversion | stops at the next file (12 s, a 485 MB music stream was in flight), window back at step 1 with the note, `data` not created |
| game killed during the import | the helper sees its stdin end and stops after its in-flight files (70 s) |
| restart after cancel / kill | "resuming an interrupted import": 82 of 139 files skipped; result identical to the CLI tree |
| wrong sources | Skate 3 folder: "another game (title id 454108E6)"; a 64 MB zero file named .iso: not an Xbox 360 disc image; a folder without default.xex or big\: "not the Skate game folder"; no data folder created |
| dialogs | both open (Windows file dialog with the "Xbox 360 disc image (*.iso)" filter; folder dialog) |
| game on imported **disc** data | boots: intro movies, title, profile / name entry menus; debug front end into free skate in BAM: skating, bails, HUD, minimap |
| game on imported **folder** data, same script | same; the assert / missing-file lines of both runs compared: only the disc data has the (expected) failed loose opens of `fe\languages\english\*.BIN` (the game then reads them from `big\english.big`, text shows); the rest are run-to-run differences (which ambient skaters / vehicles spawn) and asserts that the playtest with the CLI data has as well (`SFXObj_Contacts.cpp:1882` on ragdoll contacts, `RibbonPresentation`) |

Not tested: the "Start with old data" button (needs a marker of another converter version), non-ASCII
install paths, Linux.