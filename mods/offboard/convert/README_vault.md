# OffBoard convert part "vault" (order 20)

C++ port of `tools/data/vault_separate.py build` (+ the `vault_offboard.py` Builder methods it inherits,
`vault_retail.py` Source / Schema, `vault_spec.py`) and of the SkateToolkit code they run (`formats/vault.py`
Vault / Database / Names / EditableVault, `vault_build.py` decompile_row). Output: `data/db/offboard.vlt` +
`offboard.bin` in `State::files` (PC); the Xbox pair is built first, exactly as the Python builds it, then
`pc_vault` (ob_pcfmt.h) converts each file.

## Files
- `mods/sk8mods/convert/s3vault.h/.cpp` - shared vault reader (Skate 3 db.big vaults; any vault pair in Xbox or PC
  byte order): StringHash64, Names, Vault (chunks, exports, PtrN pointers, strings, records), Database (type table,
  fields, rows, `raw_value` = own entry -> parents -> static -> layout), `decompile_row`, `load_skate3_db`. Added to
  sk8convert by one line in convert.cmake.
- `vault_spec.h` - vault_spec.py's lists (NEW_CLASSES, ADD_FIELDS, NEW_ROWS, REFSPEC_ARRAY_FILTER, TYPE_RENAME,
  strip flags), same order.
- `vault_source.h/.cpp` - vault_retail.py: schema from tables/vault_schema.tsv, values from retail db.big, rules 1-5.
- `vault_separate.cpp` - EditableVault, the separate-vault builder, the part registration.
- `vault.cmake` - compiles in tables/vault_schema.tsv + attrib_names_used.txt (configure step writes
  `<build>/offboard_vault/vault_tables.inc`, byte arrays; re-run when a table changes). No EA data is checked in.

## Inputs
- Retail db.big (`Skate3Copy::read_member`, EB v3) skaterschema / skatercollections vlt + bin.
- Skate 1 `<game>/data/db/skater.vlt` + `skater.bin` from the player's PC data (little-endian): read with
  s3vault (kLittle). The build uses only its Vers chunk (re-written in Xbox order), its type table (names + sizes)
  and, for the 9 ADD_FIELDS classes, row keys / parents / key shifts (+ the .bin strings for the row names, as
  vault.py's Database adds them to its names).

## Exactness notes
- Two name dictionaries as in Python: the Source's (build names, retail strings + types, schema names) and Skate 1's
  (build names, skater.bin strings + types); ext row export ids use Skate 1's for Skate 1 rows.
- Vault strings are Latin-1; names are hashed as their UTF-8 text (Python str.encode("utf-8")).
- Python's `bytes.find(b"\0" + s + b"\0", 7, end)` string lookup, the 128-byte StrE growth padding, dict insertion
  orders (needed types, row types, PtrN target order) are mirrored.

## Result (2026-11-27)
Byte-identical to the retail-only Python reference: Xbox `s30/p1a/build/vault/offboard.{vlt,bin}` and PC
`s30/p1a/overlay/mods/offboard/data/db/offboard.{vlt,bin}` (41832 + 52576 bytes): 26 classes, 210 rows, 6 schema
fields without a retail value, 2 filtered arrays (same report as source_report.txt). Part time ~0.17 s (Python
`vault_separate.py build` ~2.6 s).

Not ported (not needed for the output): the merged vault (vault_offboard.py build, verification only), the
verify / headers commands, manifest / classes TSVs.
