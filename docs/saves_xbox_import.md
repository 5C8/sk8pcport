# Importing an Xbox 360 skater save

`tools/saves/xbox_save_to_pc.py` turns a Skate Xbox 360 career save (`ALIAS_<name>`) into a PC save
(`ALIAS_<name>.sav` + `.info`, docs/saves.md).  Python 3, standard library only.

```
python tools/saves/xbox_save_to_pc.py <input> [--out <saves dir>] [--name <new name>] [--force]
```

- `<input>`: a Xenia content folder (any folder above `45410813\00000001\ALIAS_*\ALIAS_*`; the display
  name comes from `45410813\Headers\00000001\ALIAS_*.header`), the payload file itself (starts with
  `MC02`), or an STFS package (`CON ` / `LIVE` / `PIRS`, as exported from a console, Horizon or
  Velocity: its `ALIAS_*` file is extracted, every block checked against the package's SHA-1 tables).
- `--out`: the saves folder; default the game's (`<Documents>\My Games\Skate\Saves`,
  `$XDG_DATA_HOME/Skate/Saves` or `~/.local/share/Skate/Saves` elsewhere, as saves_paths.cpp).
- An existing save of that name is left alone unless `--force`; then it is copied to
  `<saves>\xbox_import_backup\<time>\` first.
- `--name`: a new skater name (1-9 letters / digits): file name, header name and the profile name
  chunk; default keep the console's.

The game lists the save in Skater Select at its next start.  The `.info` is stamped with the PC's
fixed local XUID (`E000000000000001`); the PC never checks the creator anyway (xcontent.cpp).

## Why a conversion

The console writes the save from memory as it is, big-endian; the PC build runs the same code and
writes little-endian (DECISIONS.md), so every multi-byte field is swapped and the checksums are made
again.  Nothing else differs: same layout, same sizes, same chunk order (the PC and Xbox saves of the
same game version have identical chunk trees).

## The format

```
file    RealmcCore::FileHeader, 7 x u32: 'MC02', file size (0x400040), user header size (36),
        user body size (0x400000), CRC of the user header, CRC of the body, CRC of the first 24
        bytes of this header (realmemcard_core Crc32: CRC-32/MSB 0x04C11DB7, first 4 bytes as the
        inverted seed; LoadTask checks all three)
header  MemcardProfileHeader: vptr slot (never read), mBinaryDataSize (16), mVersion (2),
        mDataVersion (0), mProfileName[10], 2 pad, mHeroPath, mAntiHeroPath (floats 50, 25)
body    DigitalSig (16 bytes; zero for skater saves, never checked), the chunk tree, zero fill to 4 MB
chunk   u32 id, i32 size, bool nested + 3 zero bytes, then the data padded to 4 bytes
tree    MEMCARD_ROOT
          UNLOCKABLES    the save version chunk (one int, 0x400), written by the first savable
          UNLOCKABLES    unlock count, (category, id, isNew) x MAX_UNLOCKABLES
          CAC            colours, part ids (u64), owned parts, CACRecordData, thumbnail JPEG
          SKATER_PROFILE settings, cash, names, sponsors, 14 magazine-cover JPEGs (76800 bytes each),
                         progression per game mode, playlists, incoming calls
          STATISTICS     achievements, stats, milestones, PBs, injuries, trick counts (4-byte values)
```

Ids are djb2 hashes seeded with 0xFFFFFFFF of the savable / field name (MemcardChunk::StringHash,
LocalizerManager::StringHash: the same function).  Data chunks by kind:

| kind | chunks | conversion |
|---|---|---|
| int / float / bool (4 bytes) | everything not below | byte swap |
| u64 | `CACBackend::PartModel`, `PartTexture` | 8-byte swap |
| byte strings | profile name, nickname, sponsors, promo codes, starting location, playlist names, browser file names | kept |
| JPEG | `CoverageMagBUFFER` (covers), `CACBackend::Thumbnail` | kept |
| struct | `CACBackend::CACRecordData` (8272 bytes) | below |

`CACRecordData` is memcpy'd: `recipeData[8192]` holds `CharacterSchema::Pack` output (version 4: length-
prefixed strings, u32 counts, u64 asset ids, u8 lod index, trailing u32 size; Sk8::ByteStream does not
swap), then `recipeDatasize`, `validMorphes` + 3 pad, `morphes[11]`, `tuningValues[2]`, hat / stance /
style / gestures, padding int.  The script walks the recipe stream and swaps each field; it stops
with an error on anything it does not recognise (an unknown chunk size, a recipe that does not end
where its size says) rather than guess.

## Verification (a real console save, Xenia layout, skater `SY`)

- Reverse: the script's PC output converted back (`--to-xbox`, a test switch) is byte-identical to the
  console file; a PC-made save converted to Xbox and back is byte-identical too.  Decoded
  values are sane (all bool chunks 0/1, all floats finite; cash 61865, hero/anti-hero 260/180, rank 3,
  starting location `suburbs_subway1002_maploc`, sponsor etnies).
- Game (sk8.exe, `--saves <scratch>`, normal boot flow, no debug FE): Skater Select
  lists SY, "Loading SY - skater", main menu CONTINUE CAREER, the career loads in The Suburbs, the
  backpack shows TOTAL CASH $61,865 (the console value).
- Round trip: in that career, pause menu SAVE GAME -> overwrite Yes -> "Saving SY - skater".  The game's
  file against the script's: same sizes, same 7969 chunks in the same order, byte-identical except
  - the file header CRCs (they cover what follows),
  - the user header's first 4 bytes (the vptr slot: the PC writes a stale pointer, the console 0;
    never read),
  - two STATISTICS floats: Time_Played 4127.8 -> 4249.1 s and Time_Played_In_FreeSkate 556.3 -> 676.6 s
    (the two minutes of the test run),
  - 13 of the 14 magazine-cover buffers after their JPEG (`CoverageMagSize` = 4307 bytes): the game saves
    the whole 76800-byte buffer, whose tail is uninitialised memory; load copies only the JPEG.
  Everything else (cash, progression, CAC record + recipe, unlocks, other stats) came back unchanged.

## Limits

- Only skater saves (`ALIAS_*`).  Photos and replays (`PHOTO_`, `REPLY_`, `DLPHO_`, `DLRLY_`) are other
  formats (thumbnail headers, replay keyframes with floats and matrices) and are not converted.
- Achievements and gamerscore live in the Xbox profile, not in the save; the save's own achievement
  flags (STATISTICS) come across.
- Saves of other games or of a different Skate build (another save / data version) are refused by
  the game itself (`MEMCARD_SAVE_VERSION`, profile version 2).
