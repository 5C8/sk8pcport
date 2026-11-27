# Audio and video plan (Skate 1 PC port)

## 0. Implementation status (2026-11-18, option (a) chosen)

| Part | Where | Result |
|---|---|---|
| `sk8xma` on FFmpeg 8.0 | `port/audio/xma` (DLL, `sk8xma_loader` binds it at run time; notice `port/audio/THIRD_PARTY`) | `wmaprodec.c` of n8.0 compiled unmodified, our frame cutter feeds `decode_frame`; FFmpeg 8 timing (first frame + 64 dropped, flush frame, coded end trim). **All 42,062 EA-XMA sounds decode (32-bit) in 38 s; 42,039 to the header count**; the 23 others (22 abk, 1 bnk) have the same length as FFmpeg 8's own decode: their data codes more (or, one, fewer) samples than the header, and the game plays the header count. 108-sound sample vs FFmpeg 8 (`docs/census/xma_reference_compare.tsv`): 142.8 dB median (float rounding); outliers: Church_Bells (FFmpeg 8 loses packet 13) and NIS 99_5005_Tut frame 2619, where packet 454 has first-frame offset 0x4000 and a frame at bit 0 that FFmpeg 8's packet parser glues onto the previous frame (ours decodes it; also FE_Start_Screen.abk). The 4.4-vs-8 difference of the prototype was this parser difference, not the decoder |
| PC `EaXmaDec` | `rwaudiocore source/decoders/pc/deceaxma_pc.cpp` | one sk8xma per pair, blocks fed ahead across requests, drain at stream end, decoder skip, rate noted by `SndPlayer1::SubmitChunk` (the band layout depends on it); the pairs' output FIFOs (a PC addition) come from the CRT heap: free skate's banks fill 28.4-28.6 of the console's 32 MB AudioHeap and the FIFOs peak at 3.9 MB, so on AudioHeap they ran it out (OOM crash in `CreateInstanceEvent` on the Dac thread; reproduced with a 2 MB AudioHeap ballast at 72 s, 0 with the fix; 10-min XAudio2 soak clean) |
| PC `Dac` + sink | `source/plugins/pc/dac_pc.cpp`, `port/audio/pc` | console mixer unchanged; sink thread pulls 256-frame 5.1 packets; XAudio2 2.9 (system DLL), null, `wav:` backends (`SK8_AUDIO_SINK`); 5.1 fold-down to 2 / 1 channels |
| Byte order (2026-11-20, docs/endianness_audit.md) | data the Xbox wrote in its own order is converted to little-endian on disk by the converter (`port/converter/src/fmt_aud_*.cpp`): `.abk` module banks + S10A offset table, `.csi`, `.mpf`, `.mus` header table, spch `.evt` / `.hdr` / `.sth` offsets, `.hla`, splicer `.bnk`, `.grain`, `skate.ems`, `.mxb`, movie SCDl / SCCl words; the PC run-time swaps of those are deleted. EA-defined big-endian parts stay and are read explicitly: SNR header bit stream, SNS chunk words (sndplayer1), EA-XMA pair words, PCM16-big payload, SND9 tags, seek tables (rwaudiocore `ENDIAN` host-aware); FourCC chunk ids compared as characters; rwmovie little-endian chunk sizes | done; tests are converter tests now (`sk8aems_test`, `sk8spch_test`, `sk8mpf_test`, `sk8csis_test`, `sk8splice_test`, `sk8grain_test` read the converter output through the real readers) |
| Still big-endian, read natively (open) | none (unconverted AEMS banks are refused, SPCH / splice / grain / map data logged) | Loading_Screens.abk sample 0 (looped mono 22.05 kHz RAM sample) logs FFmpeg 'reserved bit' / 'spectral RLE overflow' through plain SndPlayer1 too (decoder side, not AEMS) |
| Tests | `sk8audio_path_test` (+ `tools/make_audio_test_cases.py`, `audio_path_check.py`), `sk8audio_sink_test`, `sk8movie_path_test` | bank sound through the mixer bit-exact to the decode; music stream equal except the Dac's clip at ±1; speech 44.1 kHz resampled 48 dB vs an FFT resample; XAudio2 187.5 pulls/s, 0 underruns; movie: 300 frames through rwmovie + jobs, every frame bit-exact to an FFmpeg frame (the player repeats / drops by its clock). movie audio: 6 ch, front -26 dB, surround -35 dB, the player paced at 29.2 fps by the audio clock |

Status: investigation and prototype, 2026-11-18. **The audio codec decision is not taken here**; this
document gives the evidence and a recommendation (section 4). Tools: `port/audio` (census, reference
decoder, `sk8xma` library, `sk8audio_proto`), `port/video` (VP6 PC critical path, `vp6_test`).

## 1. Audio census

`port/audio/tools/audio_census.py <data>/audio docs/census/audio_census.tsv` walks every loose file and
every BIG member (nested BIGs included), finds every sample header through the container that owns it, and
walks each sound's data. Per-sound rows: `docs/census/audio_census.tsv` (42,095 rows); summary:
`docs/census/audio_census_summary.tsv`.

**Result: everything except 33 splicer samples is EA-XMA.** 34.1 hours of sound (66.9 channel-hours),
2,126 MB of sample data. Every sound was checked structurally: each chunk's per-pair XMA sizes add up to the
chunk, and each sound's chunks reach its header's sample count (0 failures).

| Kind (container) | Where | Sounds | Codec | Ch | Rate (Hz) | Hours | Data MB |
|---|---|---:|---|---|---|---:|---:|
| Speech `.sth` headers + `.dat` streams | `<lang>/*speech.big` (sth inside nested `*sth.big`) | 30,590 | EA-XMA | 1, 2 | 44100 | 20.6 | 756 |
| Music `.mus` (header table + SNR + SNS) | `music/*.mus` | 2,449 | EA-XMA | 2 (2324), 6 (100), 1 (25) | 48000 / 44100 | 7.6 | 800 |
| Streamed `.snr` + `.sns` (NIS, ambience) | `<lang>/nis.big` (+ nested `nisresident.big`), `ambience*.big` | 1,726 | EA-XMA | 1, 2, 4, 6 | 48000 / 44100 | 4.5 | 509 |
| AEMS banks `.abk` (`ABKC` + `S10A` SNR table, RAM data) | emitters, crowds, fe, skateboard... | 2,748 | EA-XMA | 1, 2, 4, 6 | 48000, 44100, 36000, 22050 | 1.1 | 50 |
| Splicer `.bnk` (SPLICE table + RAM samples) | `splicer*.big` | 1,839 | EA-XMA 1,806 / **XAS1 33** | 1 | 48000, 44000 | 0.2 | 6 |
| GrainPlayer `.grain` | `grains.big` | 2,743 | EA-XMA | 1 | 44100 / 48000 | 0.1 | 4 |

The other audio files hold no samples: `.hla` (speech header lookup), `.evt` (speech events), `.csi` (AEMS
"MOIR" project), `.mpf` (PathFinder `PFDx` music map), `.mxb` (mix maps), `.ems` (emitter placement),
`.txt`. They are big-endian tables for the converter/endian lanes.

Formats (from the game source):

- **SNR header** (`SndPlayer1::UnpackHeader`): bit fields read a byte at a time, so endian-neutral:
  version 4, codec 4 (0 XAS, 1 EALayer3, 2 PCM16BE, **3 EA-XMA**, **4 XAS1**, 5 EALayer31), channels-1 6,
  rate 18, play type 2 (RAM / stream / gigasample), loop 1, sample count 29, then the optional loop words.
- **Sample data** = chunks: u32 (bit 31 = last chunk, size including the 8-byte header), u32 samples, payload.
  EA-XMA payload: per stereo pair (and a trailing mono stream) a u32 `bytes << 2 | decoder table`, then XMA
  packets (2048 bytes; EA cuts the last packet of every chunk after its 10th frame, and marks a packet where no
  frame begins with frame offset 0x4000). A chunk is 10 XMA frames = 5120 samples per pair (the first one
  4736). RAM sounds are a single chunk with no last-chunk flag.
- **Endianness on PC** (code fixes, the data can stay as it is): the chunk words and the EA-XMA pair word are
  read natively (`sndplayer1.cpp` `CopyUnaligned32`, `deceaxma.cpp` `*pBlock`) and must become big-endian
  reads; `speechsystem.cpp` reads the `.sth` stream offset as `*(int *)`; the `S10A` offset table, the `.mus`
  `PATHNODEOFFSETS` (28 bytes each) are big-endian, while the `.mus` header's checksum and entry count are
  **little-endian** (the PC authoring tool wrote them; its 32 "reserved" bytes are uninitialised memory).

## 2. Options for the XMA content

Measured on six real sounds (music 6ch and stereo, quad ambience, 6ch NIS cutscene, stereo bank SFX, mono
speech; `port/audio/tools/proto_audio.py`). CPU = share of one core per playing stream, this machine, 32-bit
build. Quality is objective only (no listening): SNR and log-spectral distance (LSD, dB, up to 16 kHz) against
the XMA decode.

| | (a) Keep XMA, decode at runtime | (b) First-run convert to XAS1 | (c) First-run convert to Opus |
|---|---|---|---|
| Disk, all audio | **2.1 GB as shipped, +0** | **6.5 GB** (2.5x to 5.2x per sound; +4.4 GB if the originals stay) | **1.4 GB** at 48 kbit/s/ch, **1.9 GB** at 64 kbit/s/ch |
| Decode CPU per stream | 0.36 % stereo, 0.55 % quad, ~1.0 % 5.1 (about 0.18 % per channel; plain C, no SIMD) | 0.02 to 0.1 % | 0.5 to 1.7 % (FFmpeg's Opus, x64) |
| Quality | the original; two independent decoders agree at 63 dB SNR, length exact to the header | second lossy generation: SNR 34 to 50 dB, but LSD 8 to 16 dB (ADPCM noise floor in quiet or band-limited material); loud music must be clipped first (XMA output peaks at +1.8 dBFS, the 3.02 encoder does not clip: 14 to 16 dB SNR unclipped) | second lossy generation: LSD 3.5 to 6.5 dB, SNR 9 to 27 dB (perceptual codec, SNR says little) |
| Code size | `sk8xma` DLL 0.8 MB (about 125 FFmpeg C files, 1 decoder) + 230-line wrapper | game's own encoder (`encxas1.cpp`) and decoder; nothing new at runtime | libopus (BSD) + a new rwaudiocore decoder plug-in |
| Engine changes | a PC `EaXmaDec` (same GUID 'EXm0') over `sk8xma`, endian fixes above | none in the decoders; codec field 3 -> 4 | new Decoder subclass, codec 6 in `SndPlayer1::sDecoderGuidLut`, seek-data support |
| Converter work | none for sample data | rewrite every offset into the sample data: `.mus` SNR/SNS offsets (16/128-byte units), `.sth` stream offsets, `S10A` tables, splicer/grain offsets, loop stream offsets, seek tables, BIG TOCs | same as (b), plus resampling of 44.1/44/36/22.05 kHz to 48 kHz, which changes every sample count and loop point |
| XMA decoder needed | in the game | **in the converter** (it runs on the user's machine at first run) | **in the converter** |
| Licence | FFmpeg LGPL-2.1+, as a separate DLL / .so the user can replace (plus the LGPL source offer) | the same FFmpeg code ships, inside the converter | the same, plus libopus (BSD) |
| Conversion time | none | roughly 10 to 15 min on one core for all 67 channel-hours (decode about 0.2 % + encode about 0.1 % of real time), a few minutes threaded | similar |

Licence-wise the three options are the same: the only open XMA decoder is FFmpeg's WMA Pro / XMA code
(LGPL), and options (b) and (c) still run it, inside the first-run converter. Avoiding it needs a new XMA
decoder written from scratch (a WMA Pro-class MDCT codec, about 2,000 lines), which is not planned. Patent
status of decoding XMA / WMA Pro has not been assessed; it is the same exposure Xenia and vgmstream builds carry.

## 3. Recommendation: (a), keep the XMA files and decode at runtime

It costs no disk, keeps the original quality, needs no rewrite of any audio offset, and its CPU cost (about
1 % of a core for the 5.1 music stream, a fraction of that per SFX voice) fits the budget. The FFmpeg
dependency is unavoidable in every option, and (a) keeps it in one replaceable DLL. Option (b) is the fallback
if a runtime without FFmpeg ever becomes a requirement: no engine change, but +4.4 GB and audible-risk ADPCM
noise. Option (c) gives the smallest files but has the most work (decoder plug-in, offset rewrite, resampling)
for a second lossy generation.

### What the runtime decoder looks like (prototype: `port/audio/xma`, `port/audio/proto`)

- `sk8xma` (C API, `xma/sk8xma.h`) is built as a shared library from the rexglue SDK's FFmpeg fork
  (libavcodec 58.134, pure C, every `ARCH_*` off, so the same sources build for x86, x64, ARM64; config generated
  in `port/audio/CMakeLists.txt`). One instance per EA pair: `sk8xma_feed(packet)` -> planar float callback.
- **It cuts XMA frames itself** and feeds them to the fork's `xmaframes` decoder (Xenia's approach). FFmpeg's
  own xma2 packet parser (both 4.4 and 8.0) loses about 5,000 samples on `emitters.big Church_Bells.abk`
  (packet 13 starts a frame at bit 0 right after the previous frame ended on the packet boundary); the frame
  cutter decodes it completely. It also handles EA's 0x4000 "no frame starts here" offset and the byte padding
  of EA's shortened packets.
- `sk8audio_proto decode` = the shape of a PC `EaXmaDec`: split each chunk by the pair words, feed 2048-byte
  pieces, collect output.
- Before shipping: (1) vendor a current FFmpeg wmaprodec (8.x) with the `xmaframes` entry instead of the 4.4
  fork: in 13,713 frames of the NIS stream one frame (ch 1, frame 2619) decodes differently in 4.4 and 8.0;
  (2) add an end-of-stream flush to `xmaframes` (sounds currently end up to about 100 samples early, zero-filled);
  (3) the start trim is 576 samples for the fork's frame decoder (measured against FFmpeg 8, whose output length
  equals the SNR sample count exactly); the console's `XMA_INVALID_SAMPLES` (384) is a hardware figure and does
  not apply; (4) seeking: on a seek or loop the decoder resets and drops `decoderSkip` samples, as `EaXmaDec` does.

### Prototype results (32-bit `sk8xma` vs FFmpeg 8 reference)

| Sound | Ch / Hz / s | XMA kbit/s | Decoded = header | SNR vs reference | CPU/stream | XAS1 size, SNR, LSD | Opus 64 size, LSD |
|---|---|---:|---|---:|---:|---|---|
| World_Stream.mus #50 | 6 / 48000 / 58.2 | 519 | yes | 63.1 dB | 1.06 % | 2.63x, 33.7 dB, 8.4 | 0.84x, 5.4 |
| Ipod_Stream.mus #1169 | 2 / 48000 / 17.6 | 169 | yes | 63.1 dB | 0.36 % | 2.70x, 39.9 dB, 8.2 | 0.90x, 4.1 |
| speech L1004_07 (mono) | 1 / 44100 / 3.1 | 83 | yes | 62.4 dB | 0.2 % | 2.52x, 46.6 dB, 9.8 | n/a (44.1 kHz) |
| ambience 00_Quad_Tunnels | 4 / 48000 / 78.8 | 174 | yes | 64.5 dB | 0.55 % | 5.24x, 50.3 dB, 16.3 | 1.51x, 3.5 |
| NIS 99_5005_Tut | 6 / 48000 / 48.8 | 331 | yes (97 short, tail) | 32.8 dB (one frame differs, see above; 63 dB elsewhere) | 0.87 % | 4.13x, 47.0 dB, 13.0 | 1.31x, 3.7 |
| Church_Bells.abk (RAM) | 2 / 48000 / 19.8 | 143 | yes; FFmpeg 8 fails (packet 13) | 63 dB up to the reference's failure | 0.3 % | 3.18x, 49.9 dB, 14.3 | 1.08x, 4.3 |

Signal sanity on the decodes: finite, peaks -20 to +1.8 dBFS, 99 % energy bandwidth 0.3 to 6 kHz (quiet
ambience to music), mean sample step at chunk boundaries 0.99 to 1.1 times the overall mean (no clicks).

## 4. The decision for the user

Every option ships FFmpeg's LGPL XMA decoder, because even converting the audio means decoding the XMA once on
the user's machine. So the choice is only **where** it runs:

- **Decode at runtime (recommended):** no extra disk, original sound, about 1 % of a CPU core for the music
  stream; the game ships a replaceable LGPL DLL.
- **Convert at first run:** the game itself runs without FFmpeg, but the converter still uses it once, the
  audio is re-compressed (a second generation of loss) and the data grows by 4.4 GB (XAS1) or stays about the
  same (Opus, with the most code).

## 5. Output path: PC Dac

The console `Dac` plug-in (`plugins/dac.cpp`) mixes 256-frame packets of **6 channels float at 48 kHz**
(`XENON_PACKET_BYTES` 6144 = 256 x 6 x 4) into two XAudio packets refilled by `Dac::XenonThread`, so output
latency is about 10.7 ms. The mixer (`dacprocess.cpp`) is platform-neutral.

Design: keep the mixer, replace the voice and thread with a pull-model sink behind one interface.

```
struct AudioSink {                        // port/platform/audio
  bool open(int rate /*48000*/, int channels /*6*/, int framesPerBuffer /*256*/, PullFn fn, void *user);
  int  deviceChannels() const;            // 2 on most PCs, 6/8 with a 5.1/7.1 device
  void start(); void stop(); void close();
};
// PullFn(user, float *interleaved, frames): ExecuteCommandsLock -> ExecuteCommands -> Mix -> downmix -> Unlock
```

- Windows: **XAudio2 2.9** (`xaudio2_9redist.dll`, ships with the game, works on Windows 7+): one float source
  voice, 3 buffers of 256 frames, refilled from `OnBufferEnd` (the Burnout PC bridge works this way: device
  buffer = mixer quantum). Alternative with no redistributable: WASAPI shared event mode.
- Linux: SDL3 audio stream or PipeWire/PulseAudio; Android: AAudio (OpenSL ES on old devices).
- Channel handling in the sink: 5.1 straight through when the device has 6+ channels; otherwise the Dac's own
  stereo / Pro Logic II downmix (`XenonDownMix` already exists for those modes) selected from `deviceChannels()`.
- The Dac's "external DAC" style (no thread of its own, the device callback drives one mixer step) avoids the
  console's double buffering. XMA decoding runs inside the mixer step (decoder `DecodeEvent`), so the sink
  callback is the audio thread; with about 1 % per 5.1 stream it stays well under a 5.3 ms quantum.

## 6. Video (`.vp6`)

Census of all 106 movies (3,491 MB): every one is **VP6 (`vp60`), 1280x720, 29.97 fps**; audio is an SND9
generic stream (`SCHl` with a `GSTR` patch): **EA-XA ADPCM** (sample representation 10, the default), 48 kHz,
6 channels (101 movies) or 2 (5); 1.46 hours. No XMA in the movies.

Container: EA chunks, id + **little-endian** size (`MVhd`, `MV0K` key frame, `MV0F` frame, `SCHl`, `SCCl`,
`SCDl`, `SCEl`); `MVhd` fields are little-endian. The VP6 bitstream is byte-oriented. **One platform-order part:**
inside `SCDl`, the frame count and the per-channel sample offsets are big-endian and
`sst.cpp SNDSTRMI_parsedata` reads them natively. Superseded 2026-11-20: the converter makes them (and the SCCl
count) little-endian on disk and the PC reads them natively (docs/endianness_audit.md). Earlier plan: a code fix on PC (read them with `SNDI_getb`), not a data
rewrite. The XA frames decode with FFmpeg's `adpcm_ea_r2` once those words are swapped (checked on
`Attract_english_ntsc.vp6`: 4.67 M samples in the first 64 MB, channel levels -25 dB front, -34 dB surround,
-36 dB LFE), so the game's own EA-XA decoder (`coda/eaxadecf.cpp`, software) plays them.

**decode/cmn alone is not a decoder**: the per-macroblock critical path (`VP6_DecodeMacroBlock`, the
reconstruction, prediction filters, IDCT and the decoder tables) exists only in `decode/xenon` (VMX). The
main build already compiles the 17 cmn files; `port/video/vp6_pc/criticalpath_pc.cpp` (150 lines) supplies the
rest: it includes the same cmn `.inl` files as `criticalpath.c` and maps the `*_Xenon` calls to the portable
On2 integer IDCTs (`idctpart.c`), the C bilinear filters (`vputil.c`) and plain saturating reconstruction.
`vp6_test` (32-bit) decoded the first 60 frames of `Attract_english_ntsc.vp6` **bit-exact against FFmpeg's VP6
decoder** (all three planes, all 60 frames) at 1.5 ms per frame. Frames come out bottom-up (VP6 stores them
that way; the renderer flips them, as on the console). The test stubs the EA::Jobs entry points (only the
console's job decode uses them) and the decoder's two semaphores (posted and waited on the same thread in the
synchronous path; the game has eathread). Checked visually: frame 30 shows the EA logo intro correctly once
flipped.

## 7. Files

| Path | What |
|---|---|
| `port/audio/tools/eabig.py`, `eaaudio.py` | BIG reader, SNR / chunk / EA-XMA structure parser |
| `port/audio/tools/audio_census.py` | the census (section 1) |
| `port/audio/tools/eaxma_ref.py` | reference EA-XMA decoder over PyAV (FFmpeg 8), host-only |
| `port/audio/tools/proto_audio.py` | the option measurements (section 2/3); bulk output belongs on `a scratch folder` |
| `port/audio/xma/sk8xma.{h,c}`, `xma/override/libavcodec/codec_list.c` | the LGPL decoder library |
| `port/audio/proto/` | `EaXmaSoft` (PC EaXmaDec shape), XAS1 encoder/decoder port, `sk8audio_proto` |
| `port/video/vp6_pc/criticalpath_pc.cpp`, `stubs_pc.cpp`, `vp6_test.cpp` | VP6 PC critical path and test |
| `port/video/tools/vp6_compare.py` | compares against FFmpeg's VP6, writes PNGs, decodes the movie audio |
| `docs/census/audio_census.tsv`, `audio_census_summary.tsv` | census output |

Build (own build dirs; clang, 32-bit):

```
cmake -S port/audio -B port/audio/build-audio -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
      -DCMAKE_RC_COMPILER=llvm-rc -DCMAKE_C_COMPILER_TARGET=i686-pc-windows-msvc -DCMAKE_CXX_COMPILER_TARGET=i686-pc-windows-msvc
cmake -S port/video -B port/video/build-video (same flags)
```
