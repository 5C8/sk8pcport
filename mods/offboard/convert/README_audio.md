# OffBoard convert part "audio" (order 40)

C++ port of `mods/offboard/tools/data/audio_offboard.py all` as `build_overlay.py` runs it (formats and plan: its
docstring). Output: `data/audio/offboard.big` (PC) in `State::files`.

## Files
- `audio_offboard.cpp` - the part: the readers it needs (csi, splc3, splc3_sample), splice_requests (accessor keys +
  retail vault values via s3vault, incl. vault.dump_class / resolve_value for aud_material), expand / sk1_splice /
  sk1_ref / build_splice_bank, minimal_csi, SkateToolkit big.write_big for a new BIG4 without a base archive, the
  remap header, the PC step.
- `audio.cmake` - embeds `tables/attrib_names_used.txt` and `tables/audio_accessor_keys.tsv` as raw string literals at
  configure time. It also compiles in the checked-in `mods/offboard/src/audio/sk83_offboard_splices.h` (read only).

## Inputs
- Retail `audio/audiofiles.big` (EB v3, `Skate3Copy::read_member`): SK8_AEMS_Foley.csi, fstep_skateshoe1_sm.abk,
  Skate_Collisions.bnk, Skate_Metal.bnk, sk8_foley.bnk (by base name, as the Python does).
- Retail `big/db.big` (`load_skate3_db`, names = attrib_names_used.txt only, as vault_retail.table_names).
- Skate 1 PC `<game>/data/audio/pedestrian.big`: only its archive type (BIG4) is used. The member names have no
  separator, so `sep` makes no difference. No values are byte-order dependent.

## Xbox -> PC
The Python `test` step ran Skate1PC's sk8convert `convert <tree> <tree_pc>` over a scratch tree holding
`audio/offboard.big`. The part makes the same library call in-process: `sk8::convert_data_tree` (tree.h) on
`<scratch>/audio/tree`. That converts each member with the registered audio formats (aems .abk, Csis .csi, splicer
.bnk) and rewrites the archive. A failure or an incomplete member fails the part. port/converter is unchanged.

## Remap table
`sk83_offboard_splices.h` is written to `<scratch>/audio/`. The built table is compared to the compiled-in checked-in
table, and a difference fails the part: the game's FindSplice remap must fit the bank the player builds.

## Not ported (cannot change the shipped file)
- `inventory` (bank_inventory.tsv, csis_classes.tsv: reports over all Skate 1 audio archives).
- splice_map.tsv, build_summary.json (including the LOST field counter).
- The test step's fmt-convert / big-list / fmt-test runs.

Kept from `test`: the bank read-back checks (sizeData, sample refs in range, SNR v0 EA-XMA).

## Result (2026-11-27)
These match the Python reference byte for byte:
- Xbox `offboard.big`, `sk83_offboard.bnk` and `SK83_AEMS_OffBoard.csi` (`offboard_data/build/audio`).
- PC `offboard.big` (overlay, sha1 0cac5f1a...).
- `sk83_offboard_splices.h`, which also equals the checked-in header.

Counts: 440 requests -> 129 sk83 ids -> 479 Skate 1 splices, bank 927976 bytes. The part takes about 0.65 s,
including the PC tree conversion.
