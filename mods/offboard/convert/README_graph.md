# OffBoard convert part "graph" (order 30)

C++ port of `mods/offboard/tools/data/graph_convert.py --mod`, as `build_overlay.py` runs it. The algorithm and its
traps are in `mods/offboard/tools/data/README.md`, section "Graph build (session 30)". The Python stays the reference.

## Files
- `graph_xml.h/.cpp`: graph_xml.py (rwxml parse with partial-parse recovery, StateParser include expansion with
  `$param$` substitution, State::Find, by_path, the writer). Also `Members`, a lazy member map (graph_source.members).
- `graph_build.cpp`: the part. It covers graph_source.py (the .stategraph reader, find_subtree, outside_refs including
  the TSV round trip, check_subtrees), graph_convert.merge (entry points, rename_shadowing_states, close_targets,
  close_mg_intents), graph_mod.py (REWRITES, DROPS, RULES, check_complete), graph_names.skate1_camera_shots and the
  shot list of graph_convert.main.
- `graph.cmake`: adds the sources. At configure time it embeds `tables/graph_skate1_factories.tsv` (for
  check_complete) and `tables/attrib_names_used.txt` (the vault names for camera shots) as raw string literals.
- Shared: `mods/sk8mods/convert/s3camera_shots.h/.cpp` is graph_camera_shots.py (class_rows / resolve_value on
  s3vault, convert, lua_line, write_shots, the Default_definitions.lua assembly). High Cam can use it.
- Framework: `Skate3Copy::read_member` reads Skate 3's EB v3 archives (methods 0 and 1). `Skate3Copy::member_names`
  lists them.

## Inputs read
Retail `big/miscload.big`: the graph members and the three .stategraph files. Retail `big/db.big`: skaterschema /
skatercollections and `skaterschema_summaryreport.txt`. Skate 1 PC `<game>/data/big/miscload.big`: the graph members
and Default_definitions.lua. The two embedded tables.

## Left out (cannot change the shipped files)
- graph_verify.verify and everything that only feeds it: lane_e_to_add, anim_names (OffBoard.abin, OnBoard.abin,
  Skate 1 animationDB.abin, clip_names.txt), graph_params, sk83_parity.
- The report outputs: verify.tsv, names_to_add.tsv, factory_names_to_add.tsv, anim_names_needed.tsv, ob_renames.tsv,
  ob_class_keys.tsv, report.md.

The part therefore does not read `state.clip_names`.

Kept because they can fail the build or change bytes: check_subtrees, check_complete, and the re-read of every
written graph, which must parse to the same tree with no errors. `merge_log.tsv` and `offboard_shots.lua` are written
to `<scratch>/graph/` as diagnostics. Both are byte-identical to the Python's.

## Results (2026-11-27)
Test inputs: s30/skate3_copy, s30/game. All four outputs are byte-identical to the overlay reference and to
s30/p1b/graph: MotionGraph_OnBoard.xml, ActionGraph_OnBoard.xml, Default_cameragraph.xml and
Default_definitions.lua. merge_log.tsv and offboard_shots.lua are also identical. Run time of the part: about 0.5 s
(Python: about 50 s, most of it the verifier).

Dev run: `OFFBOARD_CONVERT_PARTS=graph OFFBOARD_CONVERT_DUMP=<dir> sk8convert --skate3 <copy> --game <game> --only offboard`
