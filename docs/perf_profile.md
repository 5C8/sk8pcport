# Performance profile (PC, D3D12)

Where the frame time goes in free skate, what was changed, and how to measure. Machine: the user's
(i9-class CPU, RTX 2080 Ti), 3440x1440, MSAA 4x, anisotropy 16. 32-bit RelWithDebInfo (-O2) build.

## How to measure

| Switch | What it does |
|---|---|
| `RE_PC_PASS_TIMING=<s>` | Every `<s>` seconds (printed by a reporter thread, not the render thread): render-thread wall time per section between `PerfMark` calls (GameModule::Render, RenderMan::Render / RenderModeScene, the GPUProfile passes, Present), the GPU time between D3D12 timestamps written at the same marks, and every thread's CPU busy %. re_pc_perf.cpp |
| `RE_PC_PASS_TIMING_GPU=<s>` | GPU timestamps from `<s>` seconds on (default 0); `-1` = CPU only |
| `RE_PC_UNCAPPED_FPS=<n>` + `RE_PC_UNCAPPED_FPS_AFTER=<s>` | Lift the refresh-rate pacing of uncapped mode only after `<s>` s, so loading (the hang-prone 300+ fps frames) stays paced |
| `RHI_FIF_STATS=<frames>` | How many frames each one-frame-in-flight rule hit, and the EndFrame wait per frame |
| `RE_PC_PROFILE=<s>` (`RE_PC_PROFILE_TARGET=main`) | Sampling profiler of the render (main) thread |
| `RE_PC_STATS=<frames>` | fps and draws per interval |

Runs: `sk8pc.exe --data <root> --windowed --size 3440x1440 --render-size 3440x1440 --msaa 4 --anisotropy 16
--fps-cap 0 --no-vsync --offscreen --no-activate --no-saves --no-video-config --no-input-config --config <dir>`,
debug-FE auto start (debugfe.ini World=BAM, Location = `sp_u1_start` (BAM park), `ah_p1_deathrace04_startlocator`
(Old Town street with traffic), `Fn_Start_Library` (Downtown / financial district)), skater idle, NPC skaters on.
fps = median of the last eight 1000-frame intervals in game. Other lanes' game runs and builds were active during
most measurements (the run script waits for a quiet machine before starting but cannot stop others starting):
treat single numbers as +-10 %; base and new runs were interleaved.

## Findings

**The render thread (CPU) is the limit, not the GPU.** At 3440x1440 4x in BAM the GPU is busy ~2.1 ms per frame
(timestamps, one frame in flight) while the render thread needs ~4.3 ms. Main (sim) thread ~10 % busy: 60 Hz
holds. Job threads mostly idle.

GPU per pass, BAM, 3440x1440 4x (ms):

| Pass | GPU ms |
|---|---|
| Shadow maps (CSM) | 0.17 |
| Clear, PostFX begin | 0.04 |
| Scene (render instances, particles) | 0.54 |
| PostFX End: MSAA colour + depth resolves, stencil copy | 0.28 |
| Bloom generation | 0.15 |
| Visual FX | 0.22 |
| Motion blur / DOF generation | 0.23 |
| Uber (tone map, colour cube, grain) | 0.17 |
| Screenshot downsample + blit to device RT | 0.12 |
| Front end (Apt HUD) | 0.04 |
| Final pass (gamma, back buffer) | 0.12 |
| **Total** | **~2.1** |

So GPU-side work (post-FX at full resolution, MSAA resolves, the stencil copy) is not what limits fps today;
it would matter only once the render thread drops below ~2 ms.

Render thread per section, BAM, 3440x1440 4x, after the changes below (ms per frame, uncapped, two frames in flight;
another lane's game ran at the same time, so the totals are a little high):

| Section | CPU ms |
|---|---|
| pres: data system restore (interpolation) | 0.18 |
| pres: presentation update, scene end, audio update | 0.19 |
| scene: cull + sort (incl. entity Update) | 0.65 |
| shadow pass (CSM casters) | 0.23 |
| scene: render instances (~880 draws) | 1.32 |
| particles, PostFX end / passes | 0.30 |
| front end (Apt HUD) + audio render | 0.13 |
| EndFrame (submit + frames-in-flight wait) | 0.97 |
| swap chain Present | 0.18 |
| limiter / window / next frame start | 0.12 |
| **Total** | **~4.3 (232 fps)** |

Render thread profile before the changes (BAM, exclusive samples): waits 19 % (EndFrame / jobs), **rhi::HashBytes
9.3 %** (FNV over the pipeline key, vertex binding, strides, sampler and blend / depth / raster states on every
draw: 64-bit multiplies in 32-bit code), **LimitFrameRate 4.5 %** (a bug, below), cWorldShadowMan::FillShadowOLD
4.3 %, matrix_quartet 3.6 %, memcmp 3.3 %, PrepareDraw 3.0 %, DispatchShaderParams 2.8 %, QueryPerformanceCounter
2.3 % (mostly the zd profiler's PROFILE_SCOPE samples), CommitTables 2.0 %, FlushDissolvedViews 1.3 %.

## Changes (no visual change)

- Per-draw memos in re_pc PrepareDraw: same pipeline key as the last draw -> its pipeline (no key hash / cache
  lookup); vertex layout id memo (strides + binding); binding hash memo per binding (reset by BindVertexInputs);
  sampler memo by a 28-byte compare instead of a hash; blend / depth / raster states re-hashed only when their
  content changes; system constant block uploaded only when it differs from the last upload.
- Frame limiter (`LimitFrameRate`): a frame more than a period late no longer waits a whole period (every frame
  slower than two periods paid one more: at the 144 Hz pacing every frame under 72 fps lost 6.9 ms, at a 1000 fps
  ceiling every frame 1 ms); sleeps on a high-resolution waitable timer (Windows 11 drops `Sleep` to 15.6 ms ticks
  for a window it deems invisible: the 144 pacing delivered ~105 fps off screen).
- `DumpTraceTexture` no longer calls getenv per resolve.

## Results (fps in game, median)

Uncapped (`RE_PC_UNCAPPED_FPS=1000` after loading), MSAA 4x, anisotropy 16, skater idle at the start locator,
NPC skaters on; quiet machine (no other lane's run or build during the runs), base = 1519598, new = this change.

| Scene | 3440x1440 before | after | 1920x1080 before | after |
|---|---|---|---|---|
| BAM park (sp_u1_start, ~890 draws) | 191 | 229 (+20 %) | 204 | 255 (+25 %) |
| Old Town street, traffic (ah_p1_deathrace04_startlocator, ~670 draws) | 214 | 232 (+9 %) | 238 | 271 (+14 %) |
| Downtown (Fn_Start_Library, ~830 draws) | 204 | 231 (+13 %) | 215 | 246 (+14 %) |

The resolution barely matters (1080p is 10-15 % faster): CPU bound. The "after" numbers are held back by the
one-frame-in-flight rule for short frames (below): above ~230 fps a third of the frames are under 3.3 ms and then
wait for the GPU.

At the user's default (fps_cap auto / uncapped = paced to 144 Hz) all three scenes hold 144 before and after;
what changed there is the limiter: frames slower than 1/72 s no longer wait an extra 6.9 ms, so dips (streaming,
busy streets) drop to their real rate instead of half the refresh, and an off-screen / occluded window paces at
144 instead of ~105.

## The one-frame-in-flight rules

At the default (uncapped = paced to the display refresh, 144 Hz here) frames are >= 6.9 ms apart, so the
"short frame" rule (< 1/300 s) never fires and costs nothing. It fires only when measuring above ~300 fps: in BAM
at ~230 fps uncapped, 35 % of frames were under 3.3 ms and waited ~0.9 ms each for the GPU (EndFrame row above).
The upload rule fires only while textures stream in (301 of 2000 loading frames, 0 in game).

The D3D12 hang (video_settings.md) reproduced during these measurements in the base build too (uncapped, other
GPU processes running); never with `SK8_RHI_FRAMES_IN_FLIGHT=1` (GPU timestamp runs used it). Runs with GPU
timestamps and two frames in flight hung within ~10 s of the timestamps starting (3 of 3, against 1 hang in 7
uncapped base runs): timestamp queries at the start of each command list seem to make it much more likely, which
may help whoever chases it. Use `SK8_RHI_FRAMES_IN_FLIGHT=1` with `RE_PC_PASS_TIMING_GPU`.

Also seen (not perf, for the owners): a startup crash in Attrib::Database::GetClass when the data root's junctions
are missing (another lane removed them). The MusicSystem::MapStreamChannels NULL read (musicsystem.cpp:3220, once
under a saturated CPU) is not a decomp error (CheckEnvironmentZones and MapStreamChannels match the final build:
no NULL check in either) nor a data race (the stream is made and used on the render thread): CheckEnvironmentZones
ran before any stream existed. In a normal run the stream is made at boot; the PC now skips the remap until it
exists (musicsystem.cpp, SK8_PC).

## Build flags and the zd flavour

- `EA_DEBUG` / `RWDEBUG` gate almost nothing in this tree (10 sites, mostly Apt; the decomp hard-codes the zd
  binary's code, and EA_ASSERT is unconditional), so a build with them off would not change the cost. The zd costs
  live in decompiled code: asserts (cheap compares), PROFILE_SCOPE (two QueryPerformanceCounter calls per scope,
  ~2 % of the render thread), debug-graph and in-game profiler bookkeeping. Removing them means following the final
  (sk8_na_f) binary function by function, not a flag.
- -O3, ThinLTO and PGO: cmake/sk8_optimize.cmake (`SK8_OPT_LEVEL`, `SK8_LTO`, `SK8_PGO`), results and setup below.

## Round 2 (2026-11-20): -O3 + ThinLTO, PGO, render-thread fixes

### -O3 / ThinLTO crash (fixed)

The -O3 + ThinLTO build faulted ~15 s into free skate in LionRECBuilder::DoWork: an aligned 16-byte load
(`vmovaps`) of a particle's mRot at 12 mod 16 (Windows reports the #GP as a read of 0xFFFFFFFF). Plain -O3
inlining inside lionrecbuilder.cpp, not the cross-module step: RenderSprite_2 reads sParticle's cVectors through
`vpu::Vector3 &`, cVector is 4-aligned (`U128 { unsigned int v[4]; }`), and the larger DoWork frame put
EmitterRender's `lParticle[16]` at 4 mod 16. The console moves these vectors with lvx / stvx, so its frames had
the arrays 16-aligned: `struct alignas(16) sParticle` (record layouts of all Lion / lionrec TUs unchanged).
docs/ub_audit.md has the details and the flag checks under LTO.

### Build options (cmake/sk8_optimize.cmake)

| Option | Values |
|---|---|
| `SK8_OPT_LEVEL` | "" (the configuration's -O2) or `-O3` |
| `SK8_LTO` | `OFF` (default) or `THIN` (lld-link does the cross-module step; `/lldltocache` in the build dir) |
| `SK8_PGO` | `AUTO` (default: use `pgo/sk8pc.profdata` when it exists), `GEN`, `USE`, `OFF` |

All apply to every target below the top-level CMakeLists (game libraries, platform, RHI, renderengine_pc).

PGO (clang IR PGO, as sk83 / skate3recomp):

1. LLVM's Windows installer has no i386 profile runtime: `tools/pgo/build_profile_rt.sh` builds
   `clang_rt.profile.lib` from the compiler-rt sources of the installed clang's commit (raw format 11; VS 2022's
   clang 19 runtime writes 10) into `pgo/clang_rt_profile_i386` (`SK8_PGO_RT_DIR`).
2. GEN build in its own directory, same `SK8_OPT_LEVEL` / `SK8_LTO` as the USE build:
   `cmake --preset win32-relwithdebinfo -B out/build/pgogen -DSK8_PGO=GEN -DSK8_OPT_LEVEL=-O3 -DSK8_LTO=THIN`.
   port/sk8pc/pgo_dump.cpp writes `<build>/pgo-raw/sk8pc-<pid>.profraw` every 5 s (test games are killed). It
   starts a Win32 thread (std::thread's allocation during static init created the XAllocator before EAThread:
   crash before main) and writes through kernel32 obtained with GetProcAddress (the file guard refuses the
   runtime's own fopen outside the data root; the runtime's buffer size leaves out the binary-id section).
3. `tools/pgo/pgo_train.ps1 -Exe <gen>/sk8pc.exe -Roots <bam>,<oldtown>,<downtown>` (debug-FE roots as above,
   120 s each, 3440x1440 4x, paced), then
   `llvm-profdata merge -o pgo/sk8pc.profdata <gen>/pgo-raw/*.profraw`.
4. Any build with `SK8_PGO=AUTO` (default) then uses the profile; a new profile rebuilds everything.

Out-of-tree build directories / worktrees: `SK8_SDL3_DIR` and `SK8RHI_VULKAN_DEPS_DIR` default to paths next to
the tree (without SDL3 there is no pad, and the debug-FE auto start waits in the menu for one), and
port/shaders/out (generated, not in git) must be copied: rwgpfxhelper / PostProcessor / shadowmap_csm test it with
`__has_include` and silently fall back (thousands of `m_numConstants != 0` asserts a second, each validating every
heap: ~40 % of the frame).

### Render-thread changes (no visual change)

- cWorldShadowMan::FillShadowOLD (~4 % of the render thread): ReadPixel_RLE decoded the height map row from its
  start for each of the 12 x 16 texels per height map and object; the PC reads each row once (ReadRow_RLE) and
  walks the runs forward as x grows. Bit-identical: 7.2 M random texels (incl. outside rows / columns, long
  runs) give the same float as ReadPixel_RLE.
- vec_skinmesh (character skinning, matrix_quartet): the binary loops once per vertex instead of once per
  quartet; the passes after the last vertex store nothing (count 0) but load, unpack, blend and transform four
  vertices each. The PC stops at the last vertex: 3/4 of the skinning work, same outputs.
- re_pc EnsureDepthBytes: the sample-0 views of a multisampled depth buffer were created and destroyed per
  conversion, and every destroyed view makes the D3D12 device sweep its whole descriptor-table cache
  (FlushDissolvedViews). They are now kept per texture and dropped with it (ForgetMsViews).
- Effect dispatch / PrepareDraw: no faithful win found in this round (DispatchShaderParams' per-parameter work
  already writes straight into the register shadow; the profile under load was dominated by waits).

### Results (fps in game, median, uncapped, 3440x1440 MSAA 4x)

Quiet machine (no other game or build during any run), skater idle at the start locator, NPC skaters on, base =
0324198 at -O2, new = this round's code at -O2, LTO = new at -O3 + ThinLTO, PGO = LTO + the profile above.

| Scene | base | new (-O2) | -O3 + ThinLTO | + PGO |
|---|---|---|---|---|
| BAM park (~890 draws) | 276 | 292 (+6 %) | 297 (+8 %) | 299 (+8 %) |
| Old Town street (~670 draws) | 278 | 305 (+10 %) | 310 (+11 %) | 312 (+12 %) |
| Downtown (~650-880 draws) | 257 | 292 (+13 %) | 298 (+16 %) | 305 (+19 %) |

All three sit near 300 fps, where the one-frame-in-flight rule for frames under 3.3 ms starts to wait for the GPU
(above), so the build-flag gains are compressed: -O3 + ThinLTO adds ~2 %, PGO ~1-2 % more. At the default
(paced to the refresh rate) every build holds 144. The default build stays -O2 without LTO; no profile is
committed (`SK8_PGO=AUTO` does nothing until `pgo/sk8pc.profdata` exists).

### Next candidates

- scene render instances (~1.5 us per draw): effect dispatch (FindBlock per mesh) and re_pc PrepareDraw + D3D12
  calls; CommitTables' binding lookup.
- cull + sort: SceneRenderView::Cull runs PresentationEntity::Update for visible entities (game code).

## Round 3 (2026-11-20): frame-time hitches (user report: "frame drops")

Average fps was fine; the drops were single long frames. A hitch log was added to find them, then the two
render-thread causes that dominated were removed. No change to what any frame shows.

### Hitch log (`RE_PC_HITCH`)

| Switch | What it does |
|---|---|
| `RE_PC_HITCH=<factor>` | Every render-thread frame (frame start to next frame start) longer than `<factor>` x the running median (last 256 frames) and 1 ms more is logged (`re_pc hitch:` lines on stderr, printed by a reporter thread): the sections (PerfMark) furthest above their running average, and the costly events counted in that frame |
| `RE_PC_HITCH_REPORT=<s>` | Summary every `<s>` seconds (default 10): frame-time p50 / p90 / p99 / p99.9 / max, frames over 2x median, and every event's count / time since the start |
| `RE_PC_HITCH_FROM=<s>` | The statistics start `<s>` seconds in (skip loading) |

Events (`rhi::Event`, counted by the D3D12 back end when the log is on, any thread): pipeline / shader /
texture / buffer / view creation, binding-cache view sweeps and evictions, the wait before a submit, the
frames-in-flight wait, new upload pages, Present; file opens / stats / searches per thread kind (render, main,
other: timing hook in the file system guard, `sk8pc::FsSetTimingHook`; a render- or main-thread file call of
0.5 ms or more is logged with its path); the main thread's sim updates (`AppMan::MainLoop`; an update over
16.7 ms is logged). `pres: scene end, audio update` is now two marks (`pres: scene end`, `pres: audio update`).

### Causes found (Old Town street, traffic, scripted pushes / turns / pause menu / backpack, 3440x1440 MSAA 2, anisotropy 2, uncapped, debug overlays on)

1. **Vertex / index buffer creation on the render thread** (by far the largest). The game's static mesh
   buffers get their GPU copy on first draw (re_pc EnsureBuffer); each was a committed resource,
   ~0.2-0.25 ms of CreateCommittedResource. When a district, a car or a pedestrian comes into view hundreds
   are made in one frame: 30-90 ms frames in game (up to 380 ms when the world first appears; 0.85-1.0 s of
   render-thread time per 140 s run).
   Fix: the D3D12 back end sub-allocates kDefault buffers up to 1 MB from shared 4 MB+ blocks (power-of-two
   size classes from 512 bytes; a freed slot is reused when the GPU finished the submission that freed it; one
   tracked state per block; every copy offset adds the buffer's base). ~1 us per buffer.
   `RHI_BUFFER_SUBALLOC=0` restores one committed resource per buffer.
2. **Texture creation at frame start.** Streaming and front-end screens dirty dozens of textures at once;
   DrainQueues created them all on the render thread (~0.3 ms each: 6-20 ms frames, e.g. 57 textures when the
   backpack opens). Fix: re_pc creates the RHI texture of a newly dirtied sampled texture on a worker thread as
   soon as it is dirtied (Device::CreateTexture is thread-safe); EnsureTexture takes it when its description
   still matches, DrainQueues leaves a texture whose creation is still running for a later frame (like the
   upload budget does), and a bind before then creates it as before. Uploads stay where they were.
   `RE_PC_TEXTURE_PRECREATE=0` turns it off.

### Results

Same scripted 150 s run (statistics from 15 s), quiet machine, off / on interleaved (off = both fixes off by
their switches, same build):

| Run | p50 ms | p99 | p99.9 | max | frames > 2x median |
|---|---|---|---|---|---|
| off 1 | 2.96 | 5.01 | 7.82 | 309.3 | 66 |
| on 1 | 3.11 | 5.24 | 5.97 | 14.5 | 38 |
| off 2 | 3.07 | 5.14 | 6.21 | 279.1 | 41 |
| on 2 | 3.08 | 5.13 | 5.77 | 10.9 | 18 |

Buffer creation in game: 0.85-1.0 s of render-thread time -> ~5 ms per run; hitch frames over 8 ms 28-39 ->
14-17. Downtown (same script): max 21 ms, no buffer or texture hitch. Screenshots with the fixes on / off match
(only the moving pedestrians differ).

### What is left (measured, not changed)

- **GPU waits** (`submit wait`): with one command list on the GPU at a time (the driver-hang workaround,
  19b4921) a slow GPU frame shows up as a CPU wait of 3-5 ms, 4-13 frames per run on a quiet machine. Another
  GPU user (a second game) turns this into hundreds of 5-10 ms frames: measure on a quiet machine.
- **Pipeline creation** on first use: 5-6 per run after loading, 2-4 ms each with the driver's shader cache
  warm (131 pipelines in a Downtown session). A D3D12 pipeline library on disk would make them ~0.1 ms; not
  done (small count, the driver cache already covers repeat sessions).
- **`pres: audio update`**: 2-4 frames per run of 3-6 ms (once 58 ms): AudioSystem::Update waits for the audio
  core's Csis lock (`Lock(); Unlock();`, the console code) while another audio thread holds it.
- **Debug overlays** (`fade, debug render`): 1-2 frames per run of 3-11 ms; off in normal play.
- Frames where every section is a little slower at once are other processes taking the CPU (builds, a second
  game), not the game.

## Round 4 (2026-11-20): the smaller drops (GPU submit waits, first-use pipelines, audio update)

User request after round 3: "fix the smaller drops that remain". Same hitch log, scripted runs as round 3
(150 s, statistics from 15 s, 3440x1440 MSAA 2, anisotropy 2, uncapped, debug overlays, windowed offscreen;
Old Town street with traffic, Downtown, BAM; pushes, turns, pause menu, backpack), old / new interleaved in
the same build: old = `RHI_SUBMIT_THREAD=0 SK8_RHI_FRAMES_IN_FLIGHT=2 RHI_PIPELINE_CACHE=0` (round 3's
behaviour), new = the defaults.

### 1. GPU submit waits: a submission thread, three frames in flight

Why the driver hung (19b4921) is still not known exactly, but one cause was ruled out and the condition
narrowed: with a **GPU-side gate** (each list submitted at once behind `ID3D12CommandQueue::Wait` on a fence
that a helper thread signals from the CPU once the previous list's fence completed: the GPU timeline is the
same as with the CPU wait, the list starts only after the CPU saw the previous one finish) the device still
hung (DXGI_ERROR_DEVICE_HUNG ~13 s into a 3440x1440 MSAA 2 run; one run, three frames in flight, another
game on the GPU). So it is most likely not GPU-side overlap of two lists, a missing barrier or a resource the
next list reuses on the GPU (all identical under the gate): the NVIDIA driver fails when
`ExecuteCommandLists` is *called* while the previous list still runs. Control on today's
build: no wait at all (`RHI_WAIT_BEFORE_SUBMIT=0`, 3440x1440 4x, GPU timestamps on) hung after 11 s.

So the rule stays (a list is executed only after the previous one completed), but the render thread no
longer waits for it:

- **Submission thread** (rhi_d3d12.cpp `SubmitThreadMain`): `SubmitInternal` closes the list and queues it;
  the thread waits for the previous list's fence value, calls `ExecuteCommandLists`, signals the list's
  fence value and returns the list to a pool (command lists are pooled now: a list cannot be reset before
  it was executed). `SwapChain::Present` is queued the same way (a Present must follow its frame's list),
  with its own fence value as before; the back buffer index is tracked by the swap chain (flip model hands
  the buffers out in order; re-read from DXGI after creation and Resize, which wait for the queue to drain).
  Fence values are still handed out at record time, so `WaitForSubmission`, retirement, the transient ring,
  allocators and read-backs work unchanged. `RHI_SUBMIT_THREAD=0`: the render thread waits and submits
  as before.
- **Three frames in flight** (re_pc Start; `SK8_RHI_FRAMES_IN_FLIGHT` overrides): the render thread may now
  record up to two frames ahead of the GPU, so a slow GPU frame is absorbed. The render thread is the
  limit, so the queue is normally short and there is no added latency then.
- **Tone-map luminance read-back** (re_pc `TextureReadBack`): PostProcessor reads the 32x16 luminance target
  it rendered two frames earlier (a ring of three). With the CPU two frames ahead that copy could still be
  running, and the render thread waited for it in `GPU_PostFX_BloomGeneration` (the submit wait moved
  there: ~90 such frames per run). The console reads the target's memory as it is: when the GPU has not
  run the resolve yet, the old contents. The PC does the same: the read-back buffer has two slots; when
  the newest copy (recorded by an earlier frame) is not finished, the read takes the older slot's finished
  copy or keeps what the CPU copy holds. A copy recorded this frame, or a first read, still waits.
  `RE_PC_READBACK_WAIT=1` always waits.
- New hitch event **`gpu wait`**: a render-thread wait for a submission outside EndFrame (read-backs, fences,
  resize). `submit wait` is now only counted with `RHI_SUBMIT_THREAD=0`.

Hang soaks with the new defaults (GPU timestamps on, `RE_PC_PASS_TIMING=10`, the condition that made the
hang likeliest), 930 s each, scripted pushes / turns / pause menu: 3440x1440 4x MSAA / aniso 16 uncapped
(313 845 frames, ~340 fps) and 3840x2160 4x MSAA / aniso 16 uncapped (226 029 frames, ~245 fps): no device
removal. Debug layer run: no validation message.

### 2. First-use pipelines: pipeline library + pipeline list, created at start-up

- `DeviceDesc::pipeline_cache_path` (re_pc: `<cache dir>\pipelines_d3d12.bin` / `pipelines_vulkan.bin`, the
  cache dir is `bin\cache` by default and allowed read + write by the file guard).
- D3D12: an `ID3D12PipelineLibrary` from the file (a file of another driver / adapter is replaced),
  pipelines named by a hash of their whole description (shader code, root signature blob, states, input
  layout), written back by a worker 5 s after the last new pipeline and at exit. On the NVIDIA driver this
  alone gained little (load 1.2 ms median against 1.3 ms for a compile: the driver's own shader cache already
  covers the compile; the rest is the PSO object itself).
- So a **pipeline list** (`pipelines_d3d12.bin.list`: each pipeline's description, shaders and root signature)
  is written beside it, and at device creation a worker makes every listed pipeline (from the library)
  while the game loads; `CreateGraphicsPipeline` takes the ready one (same name, same root signature object:
  the runtime returns one object for identical root signature blobs). Old Town, 75 s, second session: 107
  of 127 pipelines taken ready-made (0.005 ms), the rest from the library; render-thread pipeline time
  152 ms -> 1.6 ms, max 4.2 -> 0.2 ms. `RHI_PIPELINE_CACHE=0` (no cache at all), `RHI_PIPELINE_PRECREATE=0`
  (library only), `RHI_PIPELINE_LOG=1` (source and time of each pipeline on stderr).
- Vulkan: a `VkPipelineCache` from the file (header checked against the device and driver UUID), saved the
  same way.

### 3. Audio update: not the Csis lock

Round 3 put the `pres: audio update` frames on AudioSystem::Update's `Lock(); Unlock();`. Measured (a lock
tracer on Csis::System::Lock / Unlock with per-thread hold and wait times, and per-step timing inside
AudioSystem::Update; both temporary, not committed): in clean runs no render-thread wait for the Csis lock
reaches 1 ms (one of 2.6 ms in 140 s); the audio core's output thread (the XAudio2 sink pulling
Dac::PullPacket / ExecuteCommands) holds it for 0.3-2 ms at a time, as the console's mixer thread did.
(A first version of the tracer printed under the lock and itself caused 13 ms waits: do not trust lock
traces that write while holding the lock.) The slow frames are game work on the render thread:
the player mix state manager's `UpdateParams` (eMM_PLAYER, 4-5 ms) and `ProcessMixMap` (3-4 ms), 2-5 frames
per run. Left as they are: console code, no PC-side lock or I/O under it.

### 4. Other: the first game assert froze the game for 1.2-2.7 s

In BAM a bail into a wall fires `SFXObj_Contacts::CheckForBodyCollisions`'s `Assertion '0'` (the zd
build's asserts are on) inside the audio update on the render thread. The PC's DebugBreak handler
(crash_win32.cpp) logs the first two hits of every assert site with a symbolised stack, and the first one
in a session initialised DbgHelp and loaded the executable's PDB on that thread: 1.2 s and 2.7 s frames
(`fopen other` ~2 s); without a PDB beside the executable (the playtest) SymInitialize alone. Now a
background thread loads the symbols at start (CrashInstall), and all DbgHelp calls take one lock (a crash
handler waits for it at most 5 s). BAM, same script: the assert frames are ordinary frames.
`SK8_SYMBOL_PRELOAD=0` turns the preload off.

### Results

Frame times in ms (render thread, frame start to frame start), statistics from 15 s. "old" = round 3's
behaviour in the same build (`RHI_SUBMIT_THREAD=0 SK8_RHI_FRAMES_IN_FLIGHT=2 RHI_PIPELINE_CACHE=0`).

Quiet machine (no other game or build), Old Town, median of 5 old / 4 new runs (before the read-back and
symbol changes: the new runs still had the ~90 luminance read-back waits per run):

| Old Town | p50 | p99 | p99.9 | max | frames > 8 ms | frames > 2x median |
|---|---|---|---|---|---|---|
| old | 2.89 | 5.16 | 6.29 | 16.0 | 13 | 109 |
| new | 2.75 | 4.78 | 5.90 | 16.4 | 8.5 | 116 |

Busy machine (another lane's build running, 19-22 compiler processes), old / new interleaved, final code
(with the read-back change):

| Run | p50 | p99 | p99.9 | max | frames > 8 ms | frames > 2x median |
|---|---|---|---|---|---|---|
| Old Town old | 3.03 | 7.48 | 18.57 | 59.5 | 313 | 570 |
| Old Town new | 2.81 | 6.63 | 12.98 | 30.8 | 132 | 291 |
| Downtown old | 3.16 | 6.59 | 14.22 | 60.5 | 173 | 256 |
| Downtown new | 2.88 | 4.93 | 6.59 | 103.9 | 30 | 99 |

- Submit waits: 17-24 s of render-thread waiting per 150 s run before (old: `submit wait`), none now; the
  render thread waits only when it is two frames ahead (`frame wait`) or for a read-back of this frame.
- Pipelines (render thread, whole run incl. loading): old 19-147 ms (BAM: 108 pipelines, 141 ms, 54 of them
  in one 93 ms frame), new 0.4-1.5 ms.
- p50 is 5-9 % lower (the render thread no longer stops at the submit): ~+6 % fps uncapped.
- The new Downtown max (104 ms) and the Old Town 1.4 s frame of one later run are a world-load tail at 15 s and
  bursts where every section is slower at once (other processes), not GPU or pipeline waits.
- Frames over 2x median are not lower on a quiet machine: with three frames in flight the remaining
  GPU-bound moments show up as a `frame wait` on the frame that runs into the limit. They are short
  (5-7 ms at a 2.8 ms median).
- -O3 / ThinLTO / PGO build (pgo/sk8pc.profdata, same code): runs and holds
  the changes (pipelines 0.1-1.1 ms per run after the first session, no device removal); its frame times
  could not be measured on a quiet machine this round (other lanes' games and builds ran throughout: 22-41
  compiler / game processes), so no PGO numbers are given here.

### Remaining

- `scene: render instances` frames 2-6 ms over when a district's meshes appear (the remaining buffer and
  binding work), and frames where every section is slower at once (other processes).
- The audio mix state work above (game code).
- The driver hang's exact trigger inside the NVIDIA driver (ExecuteCommandLists while the previous list
  runs); `RHI_WAIT_BEFORE_SUBMIT=0` reproduces it in seconds for anyone who wants to chase it further.

## Round 5 (2026-11-23, CPU lane): render-thread CPU per frame

Goal: raise the uncapped maximum fps by cutting render-thread CPU (a parallel lane works on GPU time). Build:
RelWithDebInfo, -O3, ThinLTO, PGO (pgo/sk8pc.profdata; the code changed here runs with
a slightly stale profile). Base = bc88dd6 + the MainHeap fix below (bc88dd6 alone crashes in the CPU-exposed runs).

### Finding: the driver was a fifth of the render thread

The profiler (re_pc_profile.cpp) now splits exclusive time by module, pairs every leaf with its innermost
caller in the executable, and lists the hottest addresses (`RE_PC_PROFILE_ADDRS=<n>`, RVAs for
llvm-symbolizer). BAM, 3440x1440 8x, before: nvwgf2um.dll (NVIDIA user-mode driver) 17.3 %, D3D12Core.dll
3.2 %, VCRUNTIME140 memcmp 7.6 % (5.7 % called from PrepareDraw), memmove 2.8 %, cRECEffectResolver::DispatchEffect
11.9 %, PrepareDraw 7.6 %, SceneRenderView::Render 6.8 %, CmdD3D12::CommitTables 5.7 %. The old export-name
attribution (RtlWow64GetProcessMachines, NtWaitForSingleObject) had hidden the driver share. The address list
put DispatchEffect / SceneRenderView::Render on first touches of scattered objects (parameter flags, the
scope's block hash table, mesh contexts): memory latency, not arithmetic.

### Changes (no visual change)

1. **Deferred command lists (D3D12)** (rhi_d3d12.cpp `ListRec`). Every ID3D12GraphicsCommandList call of the
   back end goes through ListRec. With `RHI_DEFERRED_LIST` (default on whenever the submission thread is on)
   the call is appended to a compact per-list stream holding only the final D3D12 arguments; the submission
   thread resets the allocator and the list, replays the stream, closes the list, then (unchanged) waits for
   the previous list's fence and executes it. The NVIDIA rule "execute a list only after the previous one
   completed" still holds; the replay overlaps the GPU running the previous list. All state tracking stays on
   the render thread at record time (texture / buffer states, barriers, descriptor tables and the binding
   cache, render-target views, retirement), so lifetimes are unchanged: every object, view slot and descriptor
   a stream names is retired against the submission being recorded, and that fence completes only after the
   replay and the execution. Streams and lists are pooled. `RHI_DEFERRED_LIST=0` (or `RHI_SUBMIT_THREAD=0`)
   records directly as before. Vulkan keeps the direct path (unchanged; checked: renders, same fps as base).
2. **Binding lookup** (GetTableBinding): a direct-mapped memo (32-bit hash of the table entries -> the
   unordered_map element, cleared on every erase) in front of the map, and the shader-visible heaps' GPU start
   cached (GetGPUDescriptorHandleForHeapStart was a D3D12Core call per table per draw).
3. **Redundant IA state**: the same vertex / index buffer view as the last one in the list is not re-recorded.
4. **memcmp** (rhi_util.h `BytesEqual`): the per-draw state compares (pipeline key, system constants,
   sampler / blend / depth / raster memos, binding keys) use an inline SSE2 compare instead of the CRT call.
   `RegisterFile::Set` compares register by register, stores only changed registers and marks only that span
   dirty (the uploaded block [0, reg_count) is identical; an upload is skipped only when every change lies
   above it).
5. **Software prefetch** (PC only, game code untouched otherwise): SceneRenderView::Render prefetches the
   pointer chain of the meshes 2 / 4 / 6 sort keys ahead (mesh context, effect list, mesh, instance scope,
   vertex program state, buffers, draw parameters); cRECEffectResolver::DispatchShaderParams touches all of a
   block's parameters and their data before its loop. `SK8_RENDER_PREFETCH=0` / `SK8_PARAM_PREFETCH=0`.
6. **PC MainHeap 206 MB** (console 142; memcategoriessetup.h). Not a perf change, a crash found while
   measuring: uncapped runs at 400-700 fps (1280x720) died after 50-95 s in StompAllocatorLite::MallocAligned
   (NULL block) in base and new builds alike (another lane hit it too). `SK8_MEMCAT_LOG=<s>` (new, appman.cpp:
   the xcore heaps' allocated bytes and the fastest-growing memory categories) showed MainHeap at 144.3-145.3
   of 145.4 MB for the whole run: no leak; the port's own containers (~39 MB in the "Default" category: RHI and
   renderer maps / vectors go through the game's operator new) leave the console budget ~1 MB of headroom.
   With 206 MB: 180 s at ~740 fps, MainHeap steady at ~145 MB.

Checked visually: 3440x1440 8x BAM idle screenshots, base / new / new with `RHI_DEFERRED_LIST=0
SK8_RENDER_PREFETCH=0`, ~32 s in (static camera): no visible difference; the pixel differences (mean 3-5 of
255, ~1-2 % of pixels > 32) are the film grain, the idle animation and the minimap blips, and are no smaller
between the two new configurations than between base and new.

### Results

Measuring conditions were poor: other lanes' games (the GPU lane's sk8, sk8ob, skate3) ran on the same GPU and
up to a dozen compiler processes ran during most of this round. GPU busy per frame at 3440x1440 8x was 4.6-8 ms
(a quiet machine gave 2.9 ms), so **fps at the user's settings is GPU-bound and says nothing about this change
here**; the robust number is the render thread's own work per frame ("work" = render thread ms/frame minus the
EndFrame frames-in-flight wait). Skater idle at the start locator (`run.ps1 -Idle`: a moving skater changes
the view and the draw count from run to run), 100 s runs, the last 20 s report (in game, GPU timestamps on),
base and new interleaved, medians. Base = bc88dd6 + the MainHeap fix (bc88dd6 itself, e.g.
<work>\pace_bin, crashes after 50-95 s at 1280x720).

CPU exposed (1280x720, no MSAA, anisotropy 4):

| Scene | base fps | new fps | base work ms | new work ms | render instances | shadow pass |
|---|---|---|---|---|---|---|
| BAM (3 runs each) | 342 | 551 (+61 %) | 2.88 | 1.78 (-38 %) | 1.41 -> 0.81 | 0.25 -> 0.08 |
| Old Town street (2 each) | 289 * | 839 | 2.17 | 1.18 (-46 %) | 0.85 -> 0.42 | 0.24 -> 0.07 |
| Downtown (2 each) | 498 | 602 (+21 %) | 1.99 | 1.65 (-17 %) | 0.80 -> 0.65 | 0.22 -> 0.10 |

\* base Old Town waited 1.3 ms per frame on the contended GPU (GPU busy 1.8 ms against 0.7 in the new runs);
its fps is not a clean CPU number, its work is.

BAM 1280x720, the parts (same session, 3 runs each, medians):

| Variant | fps | work ms | render instances |
|---|---|---|---|
| base | 342 | 2.88 | 1.41 |
| new, `RHI_DEFERRED_LIST=0` (memcmp, binding memo, IA filter, prefetch only) | 348 | 2.83 | 1.20 |
| new, prefetches off | 543 | 1.82 | 0.93 |
| new (all) | 551 | 1.78 | 0.81 |

The deferred list is almost all of the win. The prefetches take ~0.1 ms off render instances (fps within
noise); the memcmp / memo / IA changes ~0.1-0.2 ms more.

User's settings (3440x1440, 8x MSAA, anisotropy 4), render-thread work per frame (fps GPU-bound, see above):

| Scene | base work ms | new work ms | render instances | shadow pass | Apt HUD + audio render |
|---|---|---|---|---|---|
| BAM | 3.96 | 2.20 (-44 %) | 2.00 -> 1.08 | 0.35 -> 0.10 | 0.18 -> 0.12 |
| Old Town street | 2.86 | 1.87 (-35 %) | 1.15 -> 0.74 | 0.33 -> 0.11 | 0.15 -> 0.12 |
| Downtown | 2.83 | 2.26 (-20 %) | 1.23 -> 0.86 | 0.29 -> 0.15 | 0.14 -> 0.13 |

The submission thread now carries the driver work: 45 % busy at 839 fps (Old Town 720p, ~0.5 ms per frame),
so it has about twice the render thread's rate in hand. GPU timestamps did not change at 720p (0.77 ms
base and new, BAM); at 3440x1440 they varied with the other GPU users by up to 2 ms between runs of the same
build.

Vulkan (`SK8_RHI=vulkan`, unchanged path, only the rhi_util.h compares / register file are shared): renders,
~93 fps in game at 1280x720 4x in base and new alike (the Vulkan back end is far slower than D3D12 already in
base; not looked into).

### Soak

v4 (this branch), 3440x1440 8x, anisotropy 4, uncapped, GPU timestamps on (`RE_PC_PASS_TIMING_GPU=40`, the
condition that made the old driver hang likeliest), BAM with scripted pushes / turns, 740 s, 133 828 frames
(other games on the GPU throughout): no crash, no device removal, no new assert (the SFXObj_Contacts bail
assert, receffects stateman.cpp(545) and the achievementmanager verify appear in base runs too), MainHeap
steady at ~146 of 206 MB (`SK8_MEMCAT_LOG=60`).

### Risks, not done

- The deferred list moves every ID3D12GraphicsCommandList call to the submission thread. Anything new that
  records into the list must go through ListRec (CmdD3D12::list); a direct `list_->` call would be recorded out
  of order. Debug-layer and DRED messages now point at the replay on the submission thread, and the
  breadcrumbs show the same commands in the same order.
- Device hang check was a single 12-minute soak on a busy GPU; the long soaks of round 4 were not repeated.
- At the user's settings the GPU is now the limit (render thread ~2.2 ms of work against ~2.9 ms GPU on a quiet
  machine): the fps gain there needs the GPU lane's work. Not measured on a quiet machine this round.
- Left on the render thread (game code, ~0.9 ms at 720p together): data system restore 0.2, cull + sort 0.15-0.25,
  audio update 0.12-0.15, Apt HUD 0.07-0.12, render instances 0.4-0.8 (DispatchEffect parameter loops,
  PrepareDraw, CommitTables). Moving restore / cull / audio onto job threads changes when the game's state is
  read; not attempted.
- Vulkan is ~93 fps at 1280x720 4x in base and new: a separate problem worth a look (not profiled).

## Round 5 (GPU, 2026-11-23): GPU time per frame

Goal: less GPU time per frame at the user's settings (3440x1440, MSAA 8x, anisotropy 4, uncapped), with no visual
change. Base = bc88dd6. Branch perf-gpu. The render thread (CPU) is still the limit at these settings
(~3.2 ms against ~2.9 ms of GPU work in BAM): fps follows the CPU lane's work; this round makes room for it.

### Measuring

- `RE_PC_PASS_TIMING_FINE=1` (with `RE_PC_PASS_TIMING`): re_pc's own GPU work inside a game section (each resolve /
  copy by kind and size, the depth byte conversion, the resolve clears) is timed as a section of its own; the game's
  section resumes after it.
- Each report now also has a per-frame median column (`gpu p50`) per section and for the whole frame.
- `RE_PC_TRACE_FRAME` prints each resolve's rectangle, destination point, flags, alias group and textures, and every
  clear.
- Another lane's game on the same GPU makes every GPU number meaningless: the driver time-slices the two processes
  and the timestamps count the other's time (BAM 8x: 2.8 ms alone, 10 ms with a 3440x1440 game beside it, the
  median as inflated as the mean). Every number below is from runs that started after 30 s without any other
  sk8.exe and had none during the 20 s report used (runner `perf_gpu_runs/qrun.ps1` logs it); runs that overlapped
  were dropped. Off / on runs of the same build (switches below) interleaved.

### Where the GPU time went (8x, BAM, fine sections, quiet)

The MSAA "resolves" section (0.46 ms) was three operations: the depth resolve 8x -> 1x (0.15), the depth byte
conversion from the 8x buffer (0.14), the colour resolve (0.12). Visual FX's 0.34 ms was ~0.12 ms of shader and a
full-size copy (each post pass renders into a pixel buffer and "resolves" = copies it into its texture, the EDRAM
model); in all ~0.45 ms per frame were such copies (two at the render size, ~10 at 1/2 .. 1/16), plus the clears that
come with resolves.

### Changes (no visual change)

1. **Resolve by swap** (re_pc_core.cpp, "resolve by swap"). A whole-surface resolve of a single-sample buffer into a
   texture of the same size and format exchanges the two GPU textures instead of copying (and their shader views
   travel with them: no view is made or destroyed per frame). The buffer (its EDRAM alias group) then holds the
   destination's old texture and is marked stale: by the copy rule its contents are the destination's. A stale
   buffer gets them back (the old copy) before any use that may read them: a draw not known to cover it, a partial
   clear, a resolve elsewhere, the Present. `PfxHelper::RenderQuad` tells re_pc that the next draw is the post-FX
   full-screen quad (positions -1..1), and re_pc checks the state (whole-target viewport and scissor, replace blend,
   all channels written, no alpha / depth / stencil test, no cull, viewport transform on): then nothing needs
   restoring. Before the destination is written again (the next frame's MSAA resolve into the main texture) or gives
   its texture away while a group depends on it, the textures are exchanged back (whole write) or copied (partial).
   Steady state in BAM per frame: ~6 swaps, ~5 quads that replace a stale buffer, 1 copy back (the screenshot
   downsample draws 640x360 into the 1720x710 depth-of-field buffer), 1 exchange (main texture).
   `RE_PC_RESOLVE_SWAP=0` copies as before; `=2` verify: every stale buffer is cleared to magenta before a quad
   replaces it, and now and then the result is read back and searched for magenta (none in a 100 s run; a quad
   that left the first column or row, the risk of the D3D9 half-pixel shift, would show).
2. **Lazy multisample depth resolve.** The main target's 8x depth was resolved into its depth texture every frame,
   but nothing reads that texture: the post-FX read its A8R8G8B8 alias, whose byte copy is converted from the 8x
   buffer itself (sample 0 with stencil). The resolve is skipped while the texture has only such aliases (no other
   alias, no CPU read-back); anything else that reads it resolves it then, while the source is unchanged
   (`depthSerial`: bound, cleared, destroyed), else it logs once and resolves eagerly from then on.
   In game code only the alias is ever bound (`GetDepthStencilTextureReal` has no caller, the depth target is never
   shared). `RE_PC_LAZY_DEPTH=0`.
3. **Deferred multisample clears.** After the colour resolve the game clears the 8x colour and depth
   (D3DRESOLVE_CLEARRENDERTARGET | CLEARDEPTHSTENCIL: free in EDRAM) and clears both again at the next frame's
   PostFX::Begin. The resolve's clears are now recorded at the buffer's next use (drawn into, resolved, presented,
   partly cleared) and dropped when that use is a full clear of the same planes: 2 per frame dropped.
   `RE_PC_DEFER_CLEAR=0`.
4. **No-alpha-test pixel shader variants** (port/shaders/tools, re_pc). Every material pixel shader writes
   SV_Coverage and may discard (the per-sample alpha test of 3990030), so the GPU tested depth after the shader for
   every scene draw, though 701 of 822 scene draws in BAM have the alpha test off. build_shaders.py now compiles each
   material pixel shader a second time with `RE_NO_ALPHA_TEST` (no coverage output, no discard) and appends it to the
   RWSH container (`RePcShaderVariant`, flag `RE_PC_SHADER_NO_ALPHA_TEST_VARIANT`); re_pc uses it for pipelines whose
   alpha test is off (the alpha test is part of the pipeline key's blend hash). With the test off the old shader wrote
   full coverage and never discarded, so the pixels are the same; the depth test simply runs first (early Z). The
   main DXIL and SPIR-V of all 185 shaders are byte-identical to before (370 objects compared); 100 variants; the
   containers are embedded in sk8.exe as before (no re-import). `RE_PC_NO_ALPHA_TEST_VARIANT=0`.
5. **Pipeline cache memory (crash fix, found here).** From ~53 s into every scripted run the game ran out of its main
   heap (`OUT OF MEMORY (MainHeap)`, write to NULL in StompAllocatorLite::MallocAligned while spawning a
   pedestrian), base build included, at every resolution and MSAA setting: the D3D12 pipeline list
   (`%LOCALAPPDATA%\Skate\cache\pipelines_d3d12.bin.list`, 22.6 MB after sessions at several MSAA settings) was
   kept in memory from operator new, i.e. the game's console-sized XAllocator heap (plus two transient copies at
   load), and the library file too. They now live on the process heap. The user's own cache grows the same way.

### Results

BAM free skate with the scripted pushes / turns (run.ps1 route), 3440x1440 window (render 3440x1420), anisotropy
4, uncapped, -O3 + ThinLTO + PGO build (same flags as pace_bin). Per-frame median GPU ms per section, median over
the quiet 20 s reports from 40 s on (2-5 per cell), "off" = this build with `RE_PC_RESOLVE_SWAP=0 RE_PC_LAZY_DEPTH=0
RE_PC_DEFER_CLEAR=0 RE_PC_NO_ALPHA_TEST_VARIANT=0` (= base bc88dd6's GPU work; base itself crashes at ~53 s, item
5), "post" = changes 1-3 only, "on" = all. Off / on interleaved; run-to-run spread of the totals ~0.07 ms.

| GPU ms per frame | 8x off | 8x post | 8x on | 4x off | 4x on | MSAA off: off | MSAA off: on |
|---|---|---|---|---|---|---|---|
| shadow generation | 0.183 | 0.152 | 0.150 | 0.181 | 0.145 | 0.178 | 0.143 |
| render params, clear, PostFX begin | 0.066 | 0.068 | 0.068 | 0.043 | 0.042 | 0.022 | 0.021 |
| scene: render instances | 0.959 | 0.877 | 0.849 | 0.700 | 0.557 | 0.487 | 0.500 |
| PostFX End (MSAA resolves) | 0.386 | 0.223 | 0.215 | 0.263 | 0.145 | 0.327 | 0.256 |
| bloom | 0.118 | 0.091 | 0.090 | 0.117 | 0.091 | 0.115 | 0.092 |
| visual FX | 0.255 | 0.186 | 0.187 | 0.254 | 0.179 | 0.250 | 0.178 |
| motion blur / DOF | 0.206 | 0.135 | 0.135 | 0.205 | 0.133 | 0.200 | 0.130 |
| uber | 0.191 | 0.123 | 0.123 | 0.190 | 0.120 | 0.182 | 0.119 |
| screenshot downsample | 0.047 | 0.050 | 0.050 | 0.046 | 0.050 | 0.045 | 0.049 |
| blit to device target | 0.059 | 0.051 | 0.051 | 0.059 | 0.049 | 0.058 | 0.047 |
| front end (Apt HUD) | 0.043 | 0.043 | 0.043 | 0.043 | 0.042 | 0.042 | 0.041 |
| final pass | 0.117 | 0.117 | 0.116 | 0.115 | 0.114 | 0.114 | 0.114 |
| **frame (median)** | **2.98** | **2.23** | **2.19** | **2.56** | **1.69** | **2.24** | **1.74** |

8x: -0.79 ms (-27 %), 4x: -0.87 ms (-34 %), MSAA off: -0.50 ms (-22 %). A second 8x pair (c2) gave 3.05 -> 2.24.
Fine sections at 8x (off -> on): the full-size copies 0.14 -> 0, the smaller copies 0.17 -> 0.04, the 8x depth
resolve 0.11 -> 0, the resolve clears 0.05 -> 0; the 8x colour resolve (0.08) and the depth byte conversion (0.14)
remain. The variant (on vs post) is worth ~0.03 ms at 8x (scene 0.877 -> 0.849) and ~0.14 ms at 4x; at 1x the scene
was 0.49 / 0.50 (noise): there the per-sample test never ran and the discard alone did not cost much.

fps (uncapped, same runs; the render thread is the limit, so they move with the CPU and the GPU waits): 8x off
287 / 287, on 345 / 345 / 372 (+20-30 %: at 8x the GPU had been the limit on part of the frames: render thread
3.47 -> 2.89 ms, the difference is the frames-in-flight wait); 4x 318 -> 338; MSAA off 315 -> 303 (CPU-bound, noise).

### Checks

- `RE_PC_RESOLVE_SWAP=2` (verify): no magenta texel in any checked quad target (100 s, 8x).
- Steady state per 10000 frames (logged): 60-78 k swaps, 50-65 k replaced by a quad, 5-6.5 k copies back, as many
  exchanges, depth resolves skipped every frame and never needed late, 2 clears deferred and dropped per frame.
- D3D12 debug layer (`SK8_RHI_DEBUG=1`, 100 s at 8x): no validation message. Vulkan (`SK8_RHI=vulkan`, 90 s 8x):
  runs, same counters, pictures right.
- Soak: 690 s at 3440x1440 8x / aniso 4 uncapped (part of it with another lane's game on the GPU): no device
  removal, no assert, no out-of-memory.
- Pictures: whole-game screenshots of two runs are not comparable pixel for pixel (timing; video_settings.md); the
  loading screen frames match off vs on as closely as off vs off (0.02 % of pixels differ either way, the animated
  spinner). The argument is structural: every texture and buffer holds what the copies gave it (swap: the verify
  mode, the restore / exchange rules), the skipped depth resolve's texture is never read, the dropped clears are
  overwritten by full clears of the same planes before any use, and the variant shaders are the same shaders minus
  an all-ones coverage output and a discard that never happens. In-game screenshots off / on look the same.

### Not done / next

- The depth byte conversion from the 8x buffer (0.14 ms) stays: it needs the 8x depth as a shader resource
  (decompression). Writing the bytes during the scene (MRT) would avoid it, but changes the scene shaders.
- The 8x colour resolve (0.08) and the final pass (0.12, gamma LUT + clear) are near their bandwidth cost.
- Visual FX (0.19) and the MB/DOF chain (0.13) are now shader time; neutral-effect shortcuts would have to be
  bit-exact.
- The resolve swap and the lazy depth resolve follow the existing convention that texture / pixel buffer
  destruction happens on the render thread (TextureDestroyed from another thread mid-frame would race, as the
  existing textureExtra code already would).

## Vulkan back end (2026-11-27, branch linux-vulkan)

The Vulkan back end (`SK8_RHI=vulkan`, the Linux build's only renderer) ran at ~1/7 of D3D12's frame rate in game:
the render thread spent 6.3 ms per frame in `scene: render instances` (descriptor sets allocated and fully written
per material change, content keys in heap vectors, all driver recording and submission on the render thread).
Now: a content-keyed descriptor set cache kept across frames, a submission thread that replays recorded command
streams (the D3D12 deferred lists, for Vulkan), a third swap-chain image when uncapped, filtered redundant binds,
GPU timestamps. BAM 1280x720 4x uncapped: Vulkan 128 -> 711 fps (D3D12 ~930-980); 3440x1440 8x: 114 -> 311
(D3D12 364); front end 1880 -> 4000-4255 (D3D12 at the 5000 ceiling). Details, switches, parity checks and the
non-Win32 (SDL3) surface hook: docs/vulkan_status.md.
