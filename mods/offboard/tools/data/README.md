# tools/data: Skate 3 OffBoard data -> Skate 1 (lane F)

Run everything from the repository root. The converters import SkateToolkit from
`SkateToolkit` through sys.path; it is not edited.

Inputs are read only:
- sk83: `<sk83_na_m game data>`
- Skate 1: `<Skate 1 Xbox folder>\data`

Details, measured errors and the port file list are in `docs/lane_f.md`.

## Commands

| command | what it does | time |
|---|---|---|
| `python tools/data/anim_convert.py [--float-rot] [--rot-tol 0.5] [--pos-tol 5] [--s1-bone-lengths] [--no-loop-fallback] [--out DIR] [--limit N]` | Builds the OffBoard animation database. | ~45 s |
| `python mods/offboard/tools/data/graph_convert.py --mod [--out DIR]` | Builds the merged Skate 1 graph XML and Lua shots, then verifies them (see "Graph build" below). | ~50 s |
| `python mods/offboard/tools/data/graph_tables.py --check\|--write` | Dev machine only: rescans the sources the graph tables come from and compares (`--check`, exit 1 on a diff) or rewrites `tables/graph_*`. | ~2 min |
| `python tools/data/graph_verify.py GRAPH.xml --kind motion\|action\|camera [--action ACTION.xml]` | Checks one graph file on its own. | |
| `python tools/data/graph_host.py --work <scratch dir>` | Checks that Skate1PC's rwxml parser (copied, built with clang) and the Python model give the same tree. Writes `host_check.txt`. | |
| `python tools/data/vault_offboard.py all\|build\|verify\|headers` | Builds the Skate 1 vault with the OffBoard classes, rows and fields, reads it back and writes the generated headers. | ~15 s |
| `python tools/data/vault_headers_check.py [scratch]` | Compiles the generated headers with Skate1PC's clang i686 flags. | |
| `python tools/data/audio_offboard.py inventory\|build\|test\|all` | Builds the footstep / foley banks and the splice remap. `test` runs Skate1PC's sk8convert (build-endian) into `LANEF_AUDIO_SCRATCH`. | |

## Inputs and outputs

| tool | reads | writes |
|---|---|---|
| `anim_convert.py` | sk83 `big/miscload.big` (OffBoard.abin, OnBoard.abin, SkaterLeftHand.abin); Skate 1 `big/anim.big` (animationDB, SkaterLeftHand, SkaterFaceSim); `SkateToolkit\skate_toolkit\bin\abin_dump.exe` (reference VBR decoder) | `data/out/anim/`: `SkaterOffBoardDB.abin`, `clip_names.txt`, `errors.tsv` (one row per clip), `hand_pose_remap.tsv`, `report.md` |
| `graph_convert.py --mod` (session 30) | retail Skate 3 `big/miscload.big` (graph members, `data/anim/OffBoard.abin`, `OnBoard.abin`); Skate 1 `big/miscload.big` (graph members, `Default_definitions.lua`) and `big/anim.big` (`animationDB.abin`); the anim build's `anim/clip_names.txt`; `tables/graph_*` (code-derived names); camera shots: `graph_camera_shots.py` (retail `db.big.toolkit_original`). Nothing else: no decomp `data/extracted`, no source trees, no sk83_na_m data | `<OUT>/graph/`: `data/state/{MotionGraph,ActionGraph}_OnBoard.xml`, `data/script/camera/{Default_cameragraph.xml,Default_definitions.lua,offboard_shots.lua}`, `ob_renames.tsv`, `ob_class_keys.tsv`, `factory_names_to_add.tsv`, `anim_names_needed.tsv`, `merge_log.tsv`, `verify.tsv`, `names_to_add.tsv`, `report.md` |
| `vault_offboard.py` (scope in `vault_spec.py`) | sk83 `big/db.big`; Skate 1 `db/skater.vlt` + `skater.bin` | `data/out/vault/`: `skater.vlt`, `skater.bin`, `manifest.tsv`, `verify.txt`, `rumble_foot_steps.tsv`, `sk8generated/...` |
| `audio_offboard.py` | sk83 `audio/audiofiles.big`, `big/db.big` and the sk83 image (accessor keys); lane E vault TSVs; Skate 1 `audio/` | `data/out/audio/`: `offboard.big`, `pc/offboard.big`, the members, `sk83_offboard_splices.h`, `splice_map.tsv`, `bank_inventory.tsv`, `csis_classes.tsv`, `build_summary.json` |

## Graph build (session 30): inputs and algorithm, the reference for the C++ port

`graph_convert.py --mod` is the reference. Run as `build_overlay.py` does. The environment variables are
`OFFBOARD_OUT` (output root), `OFFBOARD_CLIP_NAMES` (default `<OUT>/anim/clip_names.txt`) and
`OFFBOARD_SK1_MISCLOAD` (default `<OFFBOARD_SK1_DATA>/big/miscload.big`; `<converted PC data>\big\miscload.big`
gives the same output). Proof run: `OFFBOARD_DECOMP` was set to a missing folder, and an audit hook confirmed
that the only files opened were the inputs listed below.

### Inputs (exact)

| input | members / content | used for |
|---|---|---|
| retail Skate 3 `data/big/miscload.big` (EB v3) | `data/state/MotionGraph_OnBoard.xml`, `data/state/ActionGraph_OnBoard.xml`, `data/script/camera/Default_cameragraph.xml`, plus every member they include (below `data/state/`, `data/script/camera/`); `data/state/{MotionGraph,ActionGraph}_OnBoard.stategraph`, `data/script/camera/Default_cameragraph.stategraph` | the Skate 3 graphs (XML expanded); the subtree check, the entry points and the lane E to-add list (`.stategraph`) |
| same archive | `data/anim/OffBoard.abin`, `data/anim/OnBoard.abin` | record and attribute names (verifier and `anim_names_needed.tsv` only) |
| Skate 1 `data/big/miscload.big` (BIG4 + .bh) | the same three graph XML roots and their includes; `data/script/camera/Default_definitions.lua` | the base graphs; Skate 1's shot names; the base of the output Lua |
| Skate 1 `data/big/anim.big` | `data/anim/animationDB.abin` | names (verifier) |
| `<OUT>/anim/clip_names.txt` | one record name per line | names (verifier). If the file is missing, the OffBoard.abin record names are used instead |
| `tables/graph_*.{tsv,txt}` | code-derived names (`graph_tables.py`) | verifier, `graph_mod.check_complete`, lane E to-add list |
| retail `db.big.toolkit_original` | vault class `camera_shots` | `graph_camera_shots.py` (P1a) |

Members are looked up case-insensitively. All 113 Skate 1 members below `data/state/` and `data/script/camera/` are
byte-identical between the Xbox and PC copies.

The tables hold program-code names only: factory registrations, attribute keys, string literals and enum literals
scanned from the Skate1PC source and from the decomp's `src/` + `census/sk83_state_factory.tsv`. Each one has a header
comment naming its origin. `graph_tables.py --check` proves they match the scans. The build never imports the scan
code paths.

### Algorithm

1. **Load (graph_xml.py + graph_source.py).** Wrap each file's text (latin-1) as `"<stategraph>\n" + text +
   "</stategraph>\n"`, then parse it with the rwxml rules in graph_xml's docstring:
   - A leading `<?xml ?>` is skipped. Comments, CDATA and text are skipped.
   - Names use the gAlphaNumeric charset. Values are raw: no entity decoding.
   - A parse error stops the parse and keeps the elements built so far. Skate 1's `wipeout.xml` and
     `Default_cameragraph.xml` hit this, and the output is well formed anyway.

   `<include filename=F a=..>` is replaced by the top-level elements of F, resolved relative to the ROOT graph's
   directory, with `\` changed to `/`. When the include has more than one attribute, every `$name$` in F's text is
   replaced by that attribute's value before parsing. Retail's missing `debuganimations.xml` include is skipped
   (missing_ok, Skate 3 only).

   Elements are (tag, ordered attribute list, children). A duplicate key keeps both entries in the list;
   `get` returns the last one. The root is the first top-level `state`.

   The `merge_log.tsv` labels for parse errors are the root's file name, or the include's filename normalized to
   `\` separators.
2. **Stategraph port.** Each node is `{tag\0, u32 nattr, [key\0 value\0 u32 u8]*, u32 nchild, children}`, big
   endian. Attributes act as a dict: a repeated key keeps its first position and takes the last value.
   - *Subtree check:* the .stategraph subtrees Motion.OffBoard / Mount / Dismount, Action.OffBoard and
     Camera.CameraLow / CameraHigh.OffBoard must equal (tag, attributes in order, children) the expanded XML's
     states at the same path. To find each part of the path, take the first descendant state with that name, in
     document order, at any depth.
   - *outside_refs:* walk the 3 .stategraphs (Motion, Action, Camera) in document order. Skip elements inside the 11
     `SUBTREES` and every `state` / `expression`. Keep an element when an attribute value other than true / false
     matches `KEY` (case-insensitive), or when it is a transition whose target's first dotted part is OffBoard,
     Mount or Dismount. Each row is (graph, state path with `?` for unnamed, tag, `k=v` joined by single spaces).
   - *lane E to-add:* the condition / behaviour / hook names used inside the 11 subtrees that are not in the
     registered-names table (case-sensitive). Iterate graphs sorted, then names sorted; the dict key is the lower
     case name and the last one wins.
3. **Merge (`graph_convert.merge`), in this order.** All list inserts use `child_index_after`: after the last
   sibling of the same tag that precedes the element in Skate 3 and exists in Skate 1, else before the first child
   of that tag, else before the first state, else at the end.
   - Motion: insert Skate 3's Mount, Dismount and OffBoard (cloned, unchanged) at the first state index of Motion.
     Delete every transition with target `DebugAnimations`.
   - Action: build OnBoardGeneral from Skate 3's attributes and its non-state children. For each Skate 3 state
     child, in order: move Skate 1's ForceBrake, NoInputBrake and OnBoard into it; clone the others. Insert it at
     the old position of the first moved state, then insert Skate 3's Action.OffBoard right after it.
   - Camera: insert Skate 3's `Camera.CameraLow.OffBoard` at the first state index.
   - Entry points (action, then motion): the outside_refs rows of that graph, *stably* sorted by (tag order
     state 0 / transition 1 / behaviour 2 / condition 3 / other 9, number of dots in the path). See
     `apply_entry_points` for the skip, copy, add, replace_transition and replace_expression rules and the
     `OFFB_STATE` / `ONBOARD_SK83` regexes.
   - For each graph (motion, action, camera): `rename_shadowing_states`, then `close_targets`. The latter runs at
     most 10 passes and resolves with `State::Find`: split at the LAST `.`, parent search for the head, children
     only for the tail.
   - `close_mg_intents`: intents iterated sorted, holders `Action`, then `Action.OnBoardGeneral`.
4. **Mod pass (`graph_mod.apply`).**
   - REWRITES: remove the key and append the replacement pairs at the END of the attribute list.
   - DROPS: remove the rows.
   - RULES: rename `name` in place, keeping its position.
   - `check_complete` must return nothing, or the build fails.
5. **Serialize (`graph_xml.write_graph`).**
   - Two header lines, each `<!-- text -->` with `--` replaced by `- -`. The texts are in `graph_convert.main` and
     are part of the bytes.
   - Then the tree, at 4 spaces per depth. A start tag is `<tag k="v" k2="v2">` in list order, with no space
     before `>`. A value containing `"` is quoted with `'` instead; a value containing both kinds of quote is an
     error.
   - An element with no children is written `<tag .../>`.
   - Line ends are CRLF, including the last line. The encoding is latin-1, with no BOM and no XML declaration.
   - The written file is read back and must parse to the same tree.
6. **Lua (`graph_camera_shots.write_shots`).** The shot names are every `shotN` attribute value of camera behaviours,
   then conditions. Keep those whose lower case form is not one of Skate 1's `Shot{ name = "..." }` names, then sort.
   - Convert them, plus the blend shots they reference, in FIFO order.
   - `offboard_shots.lua`: the comment lines, `Group( "OffBoard" )`, one `    Shot{ name = "...", K = V, ..., }` per
     shot with fields in ORDER, then `EndGroup()`. Lines end in CRLF.
   - `Default_definitions.lua`: Skate 1's file with CRLF changed to LF, `rstrip()`, then `"\n\n"` and the group,
     with every LF changed to CRLF.
7. **Side outputs.** These are TSV / Markdown with LF line ends, UTF-8 and tab separators: `ob_renames.tsv`,
   `ob_class_keys.tsv`, `factory_names_to_add.tsv`, `anim_names_needed.tsv`, `merge_log.tsv`, `verify.tsv`,
   `names_to_add.tsv` and `report.md`. They are diagnostics; the overlay ships only the 3 XML files and
   `Default_definitions.lua`.

### Traps for a C++ port

- **Order is semantic.** Children and attributes are ordered lists. Several steps must reproduce Python's exact
  behaviour: the stable sort of the entry points, sorted iteration of intents, document-order walks, and the
  "first match" searches (`cand[:1]`, the first descendant in `find_subtree`). No hashing is involved, and the
  graph part never iterates over a set.
- **Python containers.** Attribute dicts from the `.stategraph` keep the first position of a key. `Elem.set`
  replaces the value in place and appends only when the key is new.
- **Text handling.** Read as latin-1 bytes. Never decode entities and never re-escape on output (no `&amp;`).
  Choose the quote character per value.
- **Partial parses.** A parse error is not fatal for Skate 1's base files: keep the partial tree, as the game does.
- **`$param$` substitution** happens on the text of the whole wrapped file, before parsing, and only when the
  include has more than one attribute.
- **Lua floats.** Angles are `"%.6f"` of `degrees * (pi / 180)`, where Python's `math.radians` multiplies by
  `pi/180` in double precision. Other floats are `"%.2f"`. Vault float32 values are widened to double before any
  arithmetic; COMWeight is the sum of two widened values. Rounding is correct rounding of the binary value, and
  `-0.00` is printed for small negative values; MSVC's printf matches since VS2015. Ints use `%d`; bools are
  `true` / `false`.

## Converter patches

These are patch files, not edits to Skate1PC:
- `data/out/anim/sk8convert_fmt_abin_selectionspace.patch`: SelectionSpace records (type 11).
- `data/out/vault/sk8convert_fmt_vault.patch`: 18 attribute type layouts.

Check with a patched scratch build of `port/converter`:
```
sk8convert fmt-convert data/out/anim/SkaterOffBoardDB.abin <scratch>/x.abin
sk8convert fmt-convert data/out/vault/skater.vlt <scratch>/skater.vlt
```
Each command must report `converted` and pass its verifier. The stock `port\converter\build-endian\sk8convert.exe` handles the audio as it is.
