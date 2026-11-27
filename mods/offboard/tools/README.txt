OffBoard mod: data tools
========================

Rebuild the whole data overlay (PC format) with one command, from anywhere:

    python mods\offboard\tools\build_overlay.py [--rebuild-converter] [--skip-anim] [--skip-graph] [--skip-audio]

Takes about 5 minutes (the graph merge is ~3 of them). Output:

    <work>\offboard_data\build\...                 intermediate (Xbox big-endian) outputs + reports
    <work>\offboard_data\overlay\mods\offboard\    the overlay: data\... at the game paths + offboard.index
    <work>\offboard_data\overlay\manifest.tsv      game path, size, sha1 of every overlay file
    mods\offboard\generated\attribsys\classes\*.h             the 26 vault class headers + offboard_vault_types.h

Install = copy overlay\mods\offboard into <install>\data\mods\offboard.

Inputs (read only, never written):
    skate3-offboard-decomp repo    data\extracted (graphs, inventory), census, src   env OFFBOARD_DECOMP
    sk83_na_m game data            big\miscload.big, big\db.big, audio\               (REXGLUE, env OFFBOARD_REX)
    Skate 1 Xbox data              <Skate 1 Xbox folder>\data                               env OFFBOARD_SK1_DATA
    Skate 1 PC data                <converted PC data> (byte-identity check of skater.vlt) env OFFBOARD_SK1_PC
    this tree                      source\ (class / factory / key scans), port\converter (copied, see below)
    SkateToolkit                   imported only

Pieces (all runnable on their own; outputs default to <work>\offboard_data\build, env OFFBOARD_OUT):
    data\anim_convert.py           SkaterOffBoardDB.abin (630 clips, 23 SelectionSpace nodes)
    data\graph_convert.py --mod    merged MotionGraph / ActionGraph / camera graph + Lua; --mod renames the rows that
                                   use keys / values Skate 1's classes do not know to OB_<Class> (data\graph_mod.py)
                                   and writes graph\ob_renames.tsv, ob_class_keys.tsv, factory_names_to_add.tsv
    data\graph_host.py --work DIR  re-parses the outputs with Skate1PC's rwxml (clang) == the Python model
    data\vault_offboard.py         lane F's MERGED skater.vlt (reference for verification only; never shipped)
    data\vault_separate.py all     offboard.vlt/.bin (17 new classes + 9 offboard_ext_<class>), verify against the
                                   merged vault, headers into mods\offboard\generated
    data\vault_headers_check.py    the headers with Skate1PC's clang i686 flags (offboard_build compile_commands.json)
    data\audio_offboard.py all     offboard.big (+ pc\offboard.big through the patched sk8convert)

Converter: build_overlay.py copies port\converter + port\renderengine_pc to <work>\offboard_conv\src,
applies converter_patches\*.patch in this order and builds sk8convert there (Skate1PC's own converter and its
first-run import are not changed):
    sk8convert_fmt_abin_selectionspace.patch   abin type 11 (SelectionSpace) walker            (lane F)
    sk8convert_fmt_vault.patch                 18 sk83 attribute type layouts                   (lane F)
    sk8convert_fmt_vault_typetable.patch       a vault whose type table is an
                                               "OffBoard::TypeTableLoadData" record (offboard.vlt has no
                                               Attrib::DatabaseLoadData, see vault_separate.py)
It then checks that Skate 1's skater.vlt/.bin still convert byte-identically to <converted PC data>\db.
