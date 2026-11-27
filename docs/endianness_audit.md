# Endianness audit (2026-11-20)

Rule (docs/DECISIONS.md, 2026-11-20): data the Xbox wrote in its own byte order is little-endian **on disk**
on PC (the converter writes it) and the PC code reads it natively, without run-time swaps; formats EA defines
as big-endian (or little-endian) on every platform stay as they are and are read with explicit readers.

Test per format: the console reader. An explicit byte-order reader on every platform (`SNDI_getb`,
`ENDIAN::PutUB`, `EA::Endian::big_get`, `rw::ForcedEndianSwap`) means the format defines its byte order:
keep. A raw cast / native read (so the PC needed a swap at load or a PC branch) means Xbox order: convert.
For the audio formats the later EA audio library (EAAudio, 2011-2014, `EAAudio source`,
reference only) settles which formats EA defines as big-endian everywhere.

## Classification

| format | where | console reader (evidence) | class | PC handling before | now |
|---|---|---|---|---|---|
| AEMS module bank (`.abk` module part) | audio `*.big` (186) | raw `AemsDef` structs: `saemsamb.cpp` SNDAEMS_addmodulebank, `saems.cpp` resolvemodulebank / InterpretModule / component updates | convert | `SNDAEMSI_ModuleBankToHostOrder` at load | converter `aems` (fmt_aud_aems.cpp); swap deleted; `platform` = 0x48 marker, unconverted bank refused + logged |
| S10A sample bank offset table (+ serialNumber, numSamples) | inside `.abk` | raw `pSampleOffsets[n]`, `saems.cpp:186` GetSampleInfoFromBank; EAAudio's successor bank is platform order (`EAAudioSampleBank/include/EAAudioSampleBank/bank.h:34`, SBbe / SBle ids) | convert | `ENDIAN::PutUB` PC branch | converter `aems`; native read |
| Csis interface (`.csi`, MOIR) | audio `*.big` (7) | raw casts in `csis.cpp` Csis::System::Subscribe; "Interface files are exported per platform" | convert | Subscribe PC branch | converter `csi` (fmt_aud_path.cpp); branch deleted |
| PathFinder map (`.mpf`, PFDx) | `audio/music` (3) | raw casts / bit-field structs: `pathinit.cpp` PATH_addmapfile, `pathi.h`, `pathnode.cpp`, `pathaction.cpp` | convert | `PATHI_maptohostorder` at load | converter `mpf`; swap deleted (bit-fields stay declared per host order); unconverted map logged |
| PathFinder stream header (`.mus` checksum + PATHNODEOFFSETS table) | `audio/music` (3) | `pathtrack.cpp:646` native checksum; `pathrwaudiocore.cpp` FindSampleOffsets (both) raw structs | convert | byte reads in 3 PC branches | converter `mus` (header + table only); branches deleted |
| SPCH event database (`.evt`) | speech `*.big` (12) | `Spchlib.h` accessors, `spchrslv.c` SPCH_AddEventDB / ResolveData, raw structs | convert | `iSPCH_EventDBToHostOrder` | converter `spch_evt` (fmt_aud_spch.cpp); pad1 = 0x48 marker, checked |
| SPCH bank header (`.hdr`, nested `*hdr.big`) | 4364 | `spchbank.c` SPCH_AddBank, `BANKHDR_*` raw | convert | `iSPCH_BankHdrToHostOrder` | converter `spch_hdr` (nested archives converted in place); pad2 = 0x48 marker |
| speech stream header (`.sth`, nested `*sth.big`): word 0 of each 12-byte entry | 4364 | `speechsystem.cpp:606` `*(int *)&pSth[off]` | convert | PC branch | converter `spch_sth`; branch deleted. The entry's 8-byte SNR header: keep (below) |
| speech subtitle table (`.hla`) | `audio/<lang>` (12) | `sk8speechsystem.cpp` LoadHALData `*(unsigned int *)` | convert | swap at load | converter `hla`; swap deleted |
| splicer bank (`.bnk`) | `splicer*.big` (27) | raw `SPLICE_Data` / `SPLICE_SampleRef`: `audioassetmanager.cpp:416` ResolveData, `splicemanager.cpp` SPLICE_Loader / LoadSpliceData | convert | `SpliceManager::BankToHostOrder` | converter `splice` (fmt_aud_misc.cpp); first pSampleRefList = 1 marker, unconverted bank logged |
| grain bank (`.grain`) | `grains.big` (14) | `AudBoard.cpp` Initialze `*(float *)`, `*(int *)` | convert | `AudBoard::BankToHostOrder` | converter `grain`; word 3 (28) checked, logged |
| emitter volumes (`skate.ems`) | `audio` (1) | `emittersystem.cpp` LoadDataFile raw `tEmitterVolume` | convert | swap at load | converter `ems`; swap deleted |
| Nicotine mix map (`.mxb`) | `audio` (2) | `audiosystem.cpp` InitMap(`int *`) | convert | swap at load | converter `mxb`; swap deleted |
| movie audio SCDl frame count + per-channel sample offsets, SCCl count | `movies/*.vp6` (106; 157,676 SCDl) | `sst.cpp` SNDSTRMI_parsedata `pData[2]`, `pOffsets[ch]` native (SCCl is not read) | convert | `ENDIAN::PutUB` PC branch | converter `vp6` (only those words); branch deleted |
| SndPlayer1 SNR header | in `.abk` S10A, `.snr`, `.sth`, splice / grain banks, `.mus` | bit stream, `SndPlayer1::UnpackHeader` byte reads; EAAudio `sndplayerfileformat.h:21` "always big-endian in the bit stream" | keep | none needed | unchanged |
| SndPlayer1 SNS chunk words | `.sns`, `.dat`, `.mus`, banks | `sndplayer1.cpp` CopyUnaligned32 (native on the console); EAAudio `sndplayer1.cpp:2297` "the values are always stored big endian", `ENDIAN::PutUB` | keep (EA-defined BE) | PC branch reverses (= explicit BE read) | unchanged |
| EA-XMA block / pair header word | in SNS / SCDl payloads | EAAudio `eaxmafileformat.h:87` swizzles on little-endian hosts | keep | `deceaxma_pc.cpp` byte reads | unchanged |
| PCM16 sample payload | codec `SIGN16BIG` | codec defines the payload order (EAAudio `sndplayerfileformat.h:90`, decpcm16big vs decpcm16little) | keep | rwaudiocore `ENDIAN` host-aware | unchanged |
| SND9 tagged patch (SCHl GSTR tags) | `.vp6` | `sgettag.cpp` SNDI_gettag / SNDI_getb (explicit big-endian bytes) | keep | none needed | unchanged |
| SND9 chunk ids (SCHl / SCDl / SCEl) | `.vp6` | four characters compared as a native word | keep (FourCC text) | compared big-endian (`sst.cpp` 423, 576) | unchanged |
| seek tables, AIFF / WAVE / MP3 headers | rwaudiocore | `ENDIAN::PutUB` / `PutUL` (EAAudio `seektable.cpp:39,337`) | keep | rwaudiocore `ENDIAN` host-aware | unchanged |
| EA movie chunks (sizes, MVhd), RIFF / AVI | `.vp6` | rwmovie `EA::Endian::little_*` (explicit LE) | keep (LE) | rwmovie uses the host endian header | unchanged |
| BIG archive header (`BIGF` / `BIG4`) | `*.big` | `rwbighandler.cpp` / `rwbigfile.cpp:188,538` `EA::Endian::big_get` | keep | none needed | unchanged |
| `.bh` index entries (BIGENTRYHASH16) | `*.bh` | raw `toc->offset`, `->size` (`rwbigfile.cpp:407-515`); header `big_get` | convert entries, keep header | converter (already) | unchanged |
| Localizer language packs | `fe/languages` | little-endian on disc, the console swaps with `rw::ForcedEndianSwap` (`localizer.hpp:29-55`) | keep (LE) | swaps compiled for Xenon only | unchanged |
| eacore_locale LOCH | `memcard/*.loc` | `EA::Endian::little_get` | keep (LE) | none | unchanged |
| ROPA `.ropa` / `.r2b` | ropa | little-endian on disc, console `ToBigEndian` (`ropa/Effect.cpp:891`) | keep (LE) | `ToBigEndian` no-op on PC | unchanged |
| ICE `ice.bin` | scene | little-endian, `ICE::PlatEndianSwap` (identity on PC) | keep (LE) | none | unchanged |
| colour cubes `.rgb` | | byte triples | keep | none | unchanged |
| vaults, Apt, fonts, `.sp`, subtitles, scene.bin, CAC, `.abin`, arenas / streams | | raw casts | convert | converter (earlier lanes) | unchanged |
| `rw::EndianSwap` (renderengine, pegasus, arenas) | | `RWENDIANSWAP*` = no-op when host == target (`endianswap.h:31`) | n/a | no-op | unchanged |
| job_manager queue slot, Apt saved input, network (GameTalk, dirtysock) | run time | not file data | n/a | | unchanged |

## Converter

`port/converter/src/fmt_aud_{aems,spch,path,misc}.cpp` register the formats above; every walker claims every
byte (FlatSwap) and verifies by round trip (`sk8convert fmt-test`). Archives nested in archives (the speech
`*hdr.big` / `*sth.big`) are converted member by member in place (`convert_nested_big`, sizes unchanged), so
the outer archives keep their layout and every stream offset into them stays valid.

## Verification

* `sk8convert fmt-test` on the originals: aems 186, csi 7, mpf 3, mus 3, spch_evt 12, spch_hdr 4364,
  spch_sth 4364, hla 12, splice 27, grain 14, ems 1, mxb 2, vp6 106: all converted and verified, 0 pending.
* The converter's output equals the images the deleted PC swaps produced (the python expected generators the
  swaps were tested against): aems 186 / 186, spch 8752 / 8752, splice 27 / 27, grain 14 / 14.
* The real readers on converted data (tests that used to call the swaps): `sk8aems_test` (186 banks, 2748
  samples through GetSampleInfoFromBank), `sk8spch_test` (8752 files), `sk8mpf_test` (dumps equal to
  `mpf_dump.py` of the originals; `--mus` 3 streams), `sk8csis_test` (7 files, 342 descriptors, 58 game
  InterfaceIds), `sk8splice_test` (27 banks, 1742 splices), `sk8grain_test` (14 banks, 2743 parts),
  `sk8audio_path_test --aems`. (`sk8movie_path_test` crashes in its own set-up on original and converted
  movies alike, also the older build: not usable at the moment; the game run below covers movie audio.)
* Full conversion `<Skate 1 Xbox folder>\data` -> `<converted PC data>` (`sk8convert convert --verify --pc-shaders`):
  8548 files, 58831 arenas, 55 containers re-read and verified, 0 failures; pending only the one older-layout
  `.sp` that v2 has too. French / German `nis.big` hold a member `nis.big` of 14143 zero bytes (never opened):
  carried over as it is.
* Game (HEAD build, data v3): debug front end into free skate (BAM sp_u1_start) with 5.1 audio throughout
  (WAV sink, 110 s: ambience / emitters / music / speech, no "not little-endian" log line); normal boot: EA
  bumper and intro movies with their 6-channel audio, front end sounds.
* Unconverted (stale) data is detected where the format has a free marker: AEMS (refused), SPCH, splice,
  grain, mpf (logged).
