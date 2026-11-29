# Saves on PC

Where the PC build keeps save games and how they map onto the console's save code.  Code:
`port/platform/xcontent.cpp` (XContent), `xprofile.cpp` (profile settings), `saves_paths.cpp`
(locations), `fsguard_win32.cpp` (file guard), layout comment in `sk8pc/saves.h`.

## Location

| | |
|---|---|
| Windows | `<Documents>\My Games\Skate\Saves` (the Documents known folder, `SHGetKnownFolderPath(FOLDERID_Documents)`: follows a moved or OneDrive-backed Documents) |
| Linux / Android (later) | `$XDG_DATA_HOME/Skate/Saves`, else `~/.local/share/Skate/Saves` |
| `--saves <dir>` | any folder (tests use a scratch folder) |
| `--no-saves` | no storage device: the console's "no storage device / continue without saving" flow |

Settings files: `video.ini`, `input.ini` in `%APPDATA%\Skate` (until 2026-11-21 `%APPDATA%\Skate1PC`: copied once
into the new folder when it does not exist yet; the old folder is kept, it also holds the old-style saves below).

## Layout

```
Documents\My Games\Skate\Saves\      all saves side by side (no per-gamertag folder)
    profile.ini                     profile settings (controller vibration, ...)
    ALIAS_PLAYERA.sav               a skater's career save: the game's own save data, byte for byte
    ALIAS_PLAYERA.info              what the console keeps in the package header (text, below)
    ALIAS_PLAYERA.png               the save icon the game sets (XContentSetThumbnail)
    ALIAS_OTHER.sav / .info / .png  every other skater the same way
```

One folder (user request 2026-11-21): the PC has one local profile (gamertag SK8_GAMERTAG or the
Windows user name), and the game's several saves are its several skaters, `ALIAS_<name>` each, so
a folder per gamertag only added a level.

Skate saves one package per skater ("alias"): beMemoryCard names the package and the one file
inside it `ALIAS_<NAME>` and shows the display name `<NAME> - skater`; career progress and the
skater's game settings are in that file.  Photos and replays are packages of their own with the
same rule (`PHOTO_`, `REPLY_`, downloaded `DLPHO_` / `DLRLY_`), so they become `PHOTO_x.sav` etc.
On PC the package's file named like the package is `<package>.sav`; any other file a
package could hold would go to `<package>.files\` (realmemcard never writes one).  Other content
types would get `Publisher\` / `Marketplace\` subfolders (Skate has none).

`<package>.info`:

```
; Skate save: what the game calls ALIAS_PLAYERA.sav and who made it. Keep it next to that file.
[Save]
DisplayName=PLAYERA - skater
FileName=ALIAS_PLAYERA
Type=SavedGame
Flags=0x00000010
Creator=E000000000000001
Created=2026-11-19T12:37:12Z
```

The package exists while its `.info` does (a `.sav` without one is ignored, and cleared when a
package of that name is made).  The package's name is the file name, so renaming both files
renames the save; `FileName=` is only for people.

**Owner: the local player.**  The PC's one profile has a fixed offline XUID, `E000000000000001`
(xonline.cpp), whatever its gamertag; the gamertag (`SK8_GAMERTAG`, else the Windows user name) is
only the name shown.  Every save in the folder is the local player's: realmemcard opens only
packages the signed-in profile created (`XContentGetCreator`, else `CR_CORRUPTFILE`), and on PC
that call reports the signed-in profile as the creator of every package, as the console does for
packages that profile made.  So a save loads under a renamed Windows account or another
`SK8_GAMERTAG` (user decision 2026-11-21).  `Creator` records the XUID it was made with: builds
before 2026-11-21 derived the XUID from the gamertag (FNV-1a of the name | 1 in the low 32 bits, so
`PlayerA` = `E0000000A1B2C3D4`); such saves load as they are and get the fixed XUID when the game
saves them again (it saves with CREATE_ALWAYS, which rewrites the `.info`).  The save data
itself holds no XUID or gamertag: its signature (beMemoryCard digitalsig.cpp, MD5 chain + RSA)
covers only the data, and the game reads no owner from it.  A `.info` that cannot be read
(no `[Save]`, `Type`, `Creator`) makes the package corrupt (`ERROR_FILE_CORRUPT`), as damaged
content data does on the console; it is still listed under its file name.

Bookkeeping (hidden, in the saves folder; the folders are empty between saves):
`.staging\<package>\` holds files written while a package is mounted; `XContentClose` moves them
over the committed ones (`MoveFileEx` REPLACE_EXISTING | WRITE_THROUGH per file), so a crash keeps
the previous save.  `.trash\` takes a deleted package (the `.info` is renamed first, so the package
is gone in one step).  Both are cleared at start-up.  `.imported` (a file) records that the
earlier builds' saves were imported (below).

The game itself is unchanged: realmemcard_xenon and `XenonMemcardManager` call XContentCreate /
CreateFileA("rmcsave:\ALIAS_X") / FindFirstFileA; the file guard maps "rmcsave:\ALIAS_X" to
`ALIAS_X.sav` (a search reports the console name `ALIAS_X`, not `ALIAS_X.sav`).

## Saves of the per-gamertag layout (2026-11-21)

The builds of 2026-11-21 kept the saves in `Saves\<gamertag>\`.  At every start-up any subfolder
of the saves folder (other than `Publisher`, `Marketplace`, `*.files` and hidden ones) is taken
for such a folder and its files are moved up into `Saves\` (same volume: one rename per file).
Nothing in `Saves\` is ever replaced: the files of one package (`.info`, `.sav`, `.png`,
`.files\`) move together, and when any of their names is already taken by a different file the
whole package stays where it is and the log says so (`[sk8 saves] move to one folder: ... NOT
moved: ... both are kept`); to keep it, rename all its files to a new `ALIAS_<name>` and move them
up.  A file already there byte for byte is not a conflict (the duplicate is removed).  The `.info`
moves first, so an interrupted move finishes at the next start.  Leftover `.staging` / `.trash` /
`*.tmp` there are cleared; the folder is removed once it is empty.  Logged as `[sk8 saves] moved N
file(s) of ... up into ...`.

## Import of earlier builds' saves

Builds before 2026-11-20 kept Xbox-style packages in `%APPDATA%\Skate1PC\saves\<XUID>\savedgame\
<package>\{content.bin, thumbnail.png, files\<package>}`.  At start-up, when the saves folder is
the default one, has no `.imported` file and had no per-gamertag folder (that layout imported
already), the signed-in profile's packages and `profile.ini` are copied straight into `Saves\`:
built in a hidden `.import-legacy` folder (an interrupted copy leaves nothing and runs again next
start), then moved up with the rules above (an existing file is never replaced).  Then `.imported`
is written, so a skater deleted in the game does not come back; delete `.imported` to import
again.  The old folder is never changed or deleted.  Every `<XUID>` folder there is imported
(each was a gamertag of an earlier build; all are the local player's now), in name order; a name
already taken is kept out and logged.  Logged as `[sk8 saves] import: ...` / `imported N save(s) ...`.

TEST ONLY: `SK8_TEST_OLD_SAVES=<dir>` replaces the old folder (and imports into whatever `--saves`
is), `SK8_TEST_DOCUMENTS=<dir>` replaces the Documents folder.  Tests never read or write the
user's real folders.

## Xbox 360 saves

The console's skater saves are big-endian and the PC's little-endian (DECISIONS.md), so the game does
not read them as they are; `tools/saves/xbox_save_to_pc.py` converts one (Xenia folder, payload file
or STFS package) into `ALIAS_<name>.sav` + `.info`: docs/saves_xbox_import.md.

## Tests

- `sk8pc_saves_test` (CMake target, EXCLUDE_FROM_ALL): realmemcard's XenonUtil on the layer in a
  scratch folder: first boot, create / write / enumerate / read / overwrite / read-modify-write,
  file search, corrupt `.info`, delete, odd names, full / removed / no device, profile settings,
  import from a constructed old folder into the flat folder (once only, `.imported`), a
  per-gamertag layout moved up (staging leftovers cleared, name collision keeps both, identical
  duplicate removed, no import over it, the moved 4 MB save opens and reads back, a new skater
  saved flat, second start lists all three).
- Runtime verification (2026-11-20/21): see docs/boot_log.md "2026-11-21: saves in Documents".
- One folder (2026-11-21, offscreen runs, `SK8_TEST_DOCUMENTS` = a test Documents folder holding a
  copy of the user's `Saves\PlayerA\ALIAS_PLAYERA.{info,sav}`, `SK8_TEST_OLD_SAVES` = a copy of the
  old `%APPDATA%` saves): the start moved both files up into `Saves\` and removed `PlayerA\`, no
  import over it (`.imported` written); Skater Select lists PLAYERA, loading it gives CONTINUE
  CAREER and the career loads (The Suburbs). Create Skater "1" (autosave YES) wrote `ALIAS_1.sav` /
  `.info` into `Saves\`; the next start lists 1 and PLAYERA and loads either (1: NEW CAREER,
  PLAYERA: CONTINUE CAREER). An empty Documents folder + the old saves: PLAYERA imported straight
  into `Saves\` (byte-identical), listed and loaded. `--no-saves`: "No storage device selected" as
  before.
- Fixed local XUID (2026-11-21, offscreen, test Documents with a copy of the user's PLAYERA,
  `Creator=E0000000A1B2C3D4`): skater "1" created under `SK8_GAMERTAG=GamerA`, its `.info` then
  stamped with GamerA's old derived XUID `E0000000B2F4998B`, loads under GamerB (NEW CAREER).
  PLAYERA loads under GamerB, CONTINUE CAREER, pause menu SAVE GAME -> overwrite Yes -> "Saving
  PLAYERA - skater": the game rewrote the `.sav`, the `.info` now says `Creator=E000000000000001`;
  it loads again under GamerA (CONTINUE CAREER).
