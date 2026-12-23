# Video settings (PC)

Resolution, aspect ratio, MSAA and the other video options of the PC build. The model is sk83_na_m /
rexglue-skate3 (`skate3_render_resolution.cpp`, `skate3_guest_aspect.cpp`, `skate3_apt_spread.cpp`,
the native renderer's MSAA). Skate 1 is a source port, so the game renders at the chosen size itself:
there is no capture-and-re-render layer.

## Where they come from

`video.ini` in the config directory (next to `input.ini`, default `%APPDATA%\Skate`; builds before 2026-11-21
used `%APPDATA%\Skate1PC`, whose files are copied once when `%APPDATA%\Skate` does not exist yet); written with
the defaults on the first run. A fresh install therefore starts in a 1280x720 window, render size and aspect
following the window at render scale 1 (the options screens show WINDOWED, RESOLUTION: WINDOW, RENDER SCALE 100%,
ASPECT RATIO: WINDOW); values already in video.ini win. The command line overrides it (`sk8 --help`):

| video.ini | Command line | Default | Meaning |
|---|---|---|---|
| `width`, `height` (or `size=WxH`) | `--size WxH` | 1280x720 | Window client size (full screen: the monitor's) |
| `fullscreen` | `--fullscreen`, `--windowed` | false | Borderless full screen (Alt+Enter toggles) |
| `render_size` | `--render-size WxH` | auto | Render size; auto = window size x `render_scale` |
| `render_scale` | `--render-scale f` | 1.0 | 0.25 .. 4 (supersampling above 1) |
| `aspect` | `--aspect a` | auto | auto = the window's; `16:9`, `21:9`, `4:3`, `2.39` ...: the render size is the largest rectangle of that aspect in the window |
| `msaa` | `--msaa n` | 4 | off, 2, 4, 8: sample count of the scene targets; the same setting as the debug menu's MSAA Mode (below) |
| `vsync` | `--vsync`, `--no-vsync` | false | Present on the display's refresh |
| `fps_cap` | `--fps-cap n` | auto | Frame rate limit (high-resolution waitable timer, then spin the last 0.5 ms; a frame more than a period late does not wait: docs/perf_profile.md): auto = the monitor's refresh rate (240 when unknown); 0 = none, but the renderer still stops at 1000 fps |
| `anisotropy` | `--anisotropy n` | 8 | 2..16 for linear-filtered mipmapped textures; 0 = the game's filtering |
| `hud_spread` | `--hud-spread`, `--no-hud-spread` | true | Wider than 16:9: HUD edge elements at the screen edges, else in a centred 16:9 band |
| `motion_blur` | `--video-set motion_blur=false` | true | The game's motion blur post effect, the same switch as the debug menu's Render_PostFx "Enable Motion Blur" (`kbEnableDof`): false sets it off at start, a change sets it at the next frame; left at true the debug menu / startup.ini keep their own value. Depth of field stays on (below) |
| `depth_of_field` | `--video-set depth_of_field=false` | true | The game's depth of field (distance blur). PC only, as the game has no switch of its own for it (`kbEnableDof` is the motion blur one): false sets visual FX's depth of field weight to 0 (`PostFX::Apply`), read every frame (below) |
| `color_tint` | `--video-set color_tint=false` | true | The district colour grade (colour cube), the same switch as the debug menu's Render_PostFx "Enable Color Tint" (`kbEnableTint`), set like `motion_blur` |
| `debug_overlays` (`[debug]`) | `--debug-overlays`, `--no-debug-overlays` | false | The zd build's debug overlays: debug overlay text and shapes, presentation debug draws (physics / state text, sign-up markers, AI paths), heap / frame statistics, FE screen and BE state names. Run time: `sk8pc::SetDebugOverlays(bool)` / `GetDebugOverlays()` (sk8pc/options.h), for the settings menu |
| `fx_reference_fps` (`[debug]`) | | 30 | Post-FX smoothing that the console steps once per rendered frame (~30 fps) runs in real time at this rate: tone map exposure adaptation (factor^(dt*ref)), district colour cube crossfade (0.001*dt*ref per frame, ~33 s), noise scroll, PB pulse phase. dt = frame time, at most 0.1 s. 0 = once per rendered frame as on the console (faster at high frame rates). PostProcessor.cpp PcFxSteps |

`--video-set key=value` sets any key for one run; `--video-config <file>` / `--no-video-config` pick the file.
The log's `[sk8pc] video:` line shows the settings in effect, `[re_pc] device started:` what the renderer applied.

## In the game's options screens

The game's own options screens (the pause menu's GAME SETTINGS and the main menu's OPTIONS, the same Apt movies
and widgets) carry the PC settings as rows like the game's "VIBRATION: ON" (be/bestates/options/pc_settings.cpp;
docs/DECISIONS.md 2026-11-19 "keep this native"):

- **GAME SETTINGS** (pause menu: Settings; main menu: Options) gets two entries after the game's rows:
  - **VIDEO SETTINGS** (a page drawn with the movie's Display state, titled DISPLAY SETTINGS): Window Mode
    (Windowed / Borderless Fullscreen), Resolution (WINDOW = the window's size, following it, the default; then the
    monitor's modes), Render Scale, Aspect Ratio, Anti-Aliasing (MSAA), VSync, Frame Rate Limit, Anisotropic
    Filtering;
  - **CONTROLLER SETTINGS** (drawn with the Settings state): Rumble Strength, Controller Backend. The game's own
    VIBRATION row stays the on/off switch (the profile's setting).
- **DISPLAY SETTINGS** (the game's page) gets HUD AT SCREEN EDGES, EFFECTS and DEBUG OVERLAYS
  (`sk8pc::SetDebugOverlays`) after the game's rows (at most 5 game rows in game, 3 from the main menu). EFFECTS opens
  its own page (the Display state; B goes back to DISPLAY SETTINGS): MOTION BLUR, DEPTH OF FIELD, COLOR TINT (video.ini
  `motion_blur`, `depth_of_field`, `color_tint`), as the page itself is at the menu's 8 rows in game.

No list grows past the menu's 8 visible rows: the game's lists never scroll, and a refreshed list scrolled past
its 8th row loses the selected row's text. The movie keeps the selected index when the screen state stays the same
and restores a state's last index when it comes back to it, so the selection is moved to the top (the movie's own
Up input, `PcPickerToTop`) before a PC page opens or closes.

Every row cycles like the game's own option rows: A and Right go to the next value, Left to the previous one, both
wrapping round (ON / OFF flips on every press); B goes back. Everything applies at once: MSAA, VSync, frame rate
limit and anisotropy at the renderer's next present (`re_pc::SetLiveVideoSettings`; MSAA recreates the multisampled
targets), resolution, render scale, aspect and window mode through a live render size change (below), the
controller backend by restarting the input drivers (`input::RestartDrivers`).
Every change is written into video.ini / input.ini at once (`sk8pc::SetVideoSetting`, `sk8pc::InputSetSetting`:
the key's line is replaced, comments and the other lines are kept); the game's profile save is not involved. The
labels are English in every language (the Localizer string tables have no PC strings; the rows are "#" literals of
the Apt text fields); On / Off are the game's own localized ID_COMMON_ON / ID_COMMON_OFF.

## How each works

**Render size.** `XGetVideoMode` (port/platform/xvideo.cpp) reports `sk8pc::GetRenderSize()` (window.cpp)
as the display mode; `XBox2GraphicsMan::Init` starts the device with `DISPLAYTYPE_DEFAULT`, i.e. that size
as the back buffer (design_render_pc.md 4.6). Everything sized from the back buffer follows: PostFX's main,
bloom (1/4, 1/16), DOF (1/2) targets and its tiling rectangles (`PostFX::SetRects`, one rectangle on PC),
the viewport / scissor, the screen-space camera. Shadow maps keep their fixed sizes.

**Live render size** (render/pc_resize.cpp). `GetRenderSize` follows the settings and, with Resolution = WINDOW, the
window (resizes, maximise, Alt+Enter, the window mode row). `RenderMan::Render` checks it at the top of each frame
(render thread, nothing recorded yet) and applies a size that has been stable for 150 ms: `XBox2GraphicsMan::ResizePC`
(`Device::Reset`: back buffer and depth buffer made again; screen size, widescreen flag, viewport, scissor,
screen-space cameras), `PostFX::ResizePC` (main, bloom, depth-of-field and device targets resized in place: the
RenderTarget / Texture / PixelBuffer objects stay, so pointers the game handed out stay valid, and their GPU
resources are remade on next use: `re_pc::TextureResized`, `PixelBufferDestroyed`), then
`ViewCamera::RenderSizeGeneration` makes the Apt screens' and movies' cameras and the HUD's edge offset follow.
Everything else reads the screen size per frame (projection aspect, debug text, fonts, movies, cameras' viewports).
A minimised window keeps the size.

**Full-screen menu backgrounds.** On a screen wider (narrower) than the 16:9 stage, an Apt shape that covers the
stage's whole width (height) within 8 stage pixels, i.e. the menus' and the HUD's full-screen backgrounds, dim
overlays, fades, bars and vignettes, is stretched across the whole screen (`AptRenderingIntegration`,
`StretchFullScreenShape`); text, buttons and panels stay in the centred stage. The slack was 2 pixels until
2026-11-21: the front end's paper vignette overlay (main menu, sidekick, options) drifts by up to 2.5 stage pixels
across and 4.75 down and up (logged per draw), so for part of its drift it was not stretched and stayed in the 16:9
middle, a lighter band with hard vertical edges at 21:9 that came and went (user report). The movie
background colour (`RenderBackground`, behind movies, CAC, replays) fills the whole screen too (`drawFullScreenRect`;
it filled the stage only).
Widescreen (`IsWidescreen`, the game's 16:9 layouts) = aspect 1.5 or more; 4:3 and 5:4 get the game's
own 4:3 layouts.

**Aspect (world).** `ViewCamera::SetPerspectiveMatrixRadians` (viewman.cpp) built a 16:9 projection. On PC
it passes the render size's aspect to `SetPerspectiveMatrixRadiansAspect`: wider than 16:9 = Hor+ (same
vertical field of view, more to the sides: x term `1/(fovScale * aspect)`), narrower = Vert+ (the 16:9
horizontal field of view, more above and below: y term scaled by `aspect / (16/9)`); exactly 16:9 is the
console's matrix bit for bit. Culling uses planes from the view-projection matrix, so it follows. Also
adapted: the deck AO field of view (PostProcessor), the camera's near-plane collision sphere
(logicalcamerapositioner), the CAC snapshot (keeps its square projection from the 16:9 one).

Two console 4:3 paths are off on PC, as the scene is already rendered at the screen's aspect (2026-11-20,
user report "the skater gets too wide when the window is more vertical"): `PostFX::Blit_ToDeviceRT` showed only
the middle three quarters of the image across the whole screen when `IsWidescreen` was false (aspect under 1.5:
the console squeezed its 16:9 projection into a 4:3 buffer and undid it there), which stretched the picture 4/3
times across - most visible on the skater, the closest thing to the camera; it now shows the whole image at every
aspect. `GameCameraController`'s lens aspect (`mAspectRatio`, 4:3 there: a ~9 % wider vertical field of view that
made up for the console's crop, and read only once per game) is 16:9 at every aspect, so Vert+ keeps exactly the
16:9 horizontal view and framing below 16:9.

**HUD and menus (Apt).** The Apt screens camera (`AptRenderingIntegration`) keeps the 1280x720 stage's
proportions: wider screens see the whole stage centred with more of it to the sides; narrower ones the
stage's width (4:3 layout: its 4:3 middle) with more above and below. With `hud_spread`, wider screens
also get a negative screen edge offset (`FrontEndManager::SetScreenSize`, the movie's own
`_root.SetScreenEdgeOffset`, which the console used with a positive offset for 4:3): the HUD's
edge-anchored elements move out to the screen edges. Full-screen menus stay a centred 16:9 band.
16:9 (or `hud_spread` off) sends 0, which the movie starts with: the console layout, unchanged.

The movie only stores the offset (`_global.Screen_EdgeOffset`); each HUD movie reads it once, when it makes an
edge clip (`x = x + offset` for a left clip, `x - offset` for a right one): hudbase's constructor places the
trick display (left) and the mini map (right; its MiniMapComponent custom control draws at the clip's vertex
matrix), `PrepareHUDComponent` the components of its `mHUDComponentInfo` table (hudink, hudobjective, race,
onlinerace, X Games: right / left by the table, the timer centred), the challenge overlays their own clips.
So a later change (live window resize, the Aspect Ratio or HUD spread rows of VIDEO SETTINGS) reached only
clips made afterwards: the trick display and mini map, made once for the whole game, stayed where the offset of
the game's start put them. `SetScreenEdgeOffsetPC` (fe.cpp) sends the offset only when it changed and moves
the hudbase clips that exist by the difference, by the movie's own rule (and hudobjective's
`mReplayHUDHack`, the `_x` it puts its clip back to); a clip made later reads the new offset itself. Challenge
overlays open during a change (action overlay, film / skate / tutorial challenge, spectator, online event log)
keep their edges until they are opened again.

Pieces the movies hide by parking them just past an edge (the trick display's action prompt) were cut off by the
console's TV overscan; the PC shows the whole picture, at every aspect. `ParkedOffScreenPC` (aptrenderingintegration.cpp)
skips a shape that is more than half past an edge of the screen and reaches no further in than a tenth of the stage
height.

**Other 2D.** Debug text (`Render::Debug::Text`, `OutlinedText`) is laid out for 1280x720:
`ViewCamera::LayoutToScreen` scales it with the screen height (width when narrower) and centres it, moving
points outside the middle +-256 out with the edges on wide screens; the debug font's base scale follows the
same factor (`cFontManager::ScreenFontScale`), so statistics placed at fractions of the screen keep their
size. The splash and full-screen movies are 16:9 pictures fitted and centred.

**MSAA.** The game renders the scene into PostFX's main target with its own MSAA mode (`kbMSAAMode`, 4x)
and resolves colour and depth for the post effects. On PC the `msaa` setting replaces the sample count of
the game's multisampled pixel buffers (re_pc `PixelBufferTexture`), clamped by the device's support for
the format (logged: `[re_pc] msaa: N samples ...`, or `... not supported ..., M samples used`); `off` gives one
sample (the resolves become copies). Colour resolves average (`ResolveSubresource` / Vulkan resolve: a box
filter of all samples), depth resolves take the minimum (`ResolveSubresourceRegion`, D3D12's stand-in for
sample 0). Every scene pass inside `PostFX::Begin` / `End` (world, alpha, characters, sky, decals, particles)
draws at the target's sample count (the pipeline key takes it from the bound target); shadow maps, bloom, DOF
and the device target stay single-sampled, as on the console.

**One MSAA setting (2026-11-22).** The debug menu's *Render_PostFx / MSAA Mode* (`kbMSAAMode`) and the options
screens' ANTI-ALIASING (MSAA) row are the same setting: NONE / 2X / 4X / 8X = `msaa` off / 2 / 4 / 8 (8X exists
on PC only; the console build keeps NONE, 2X, 4X and its PostFX::Begin). `PcMsaaSync` (render/PostProcessor.cpp,
called from `Sk8AppMan::PreUpdate`, the thread both menus run on) keeps them equal: a change in the debug menu
goes through `sk8pc::SetVideoSetting("msaa", ...)` (video.ini written, applied at the next present), a change
of the setting (start-up, options screens) becomes the debug menu's value. On PC `PostFX::Begin` uses the 1x
buffer for NONE and the multisampled buffer otherwise; re_pc gives that buffer the setting's count. Before, the
debug menu's 2X and 4X both got the setting's count (so 2X looked like 4X) and only NONE changed anything, and
the menu stopped at 4X.

**Cut-outs with MSAA (2026-11-22, user decision: smooth them).** Alpha-tested cut-outs (foliage cards, fences,
power lines: the game's GREATEREQUAL alpha test; the game never enables alpha-to-mask) had whole-pixel edges at
every MSAA setting, as on the console. With MSAA on, the material pixel-shader wrapper now runs the alpha test per
sample (`re_alpha_coverage`, port/shaders/include/re_prelude.hlsl; prep_shader.py makes every material PS output
`SV_Coverage`): the alpha at each sample position is the pixel's alpha moved along its screen gradient
(`a + ddx_fine(a) * dx + ddy_fine(a) * dy`), compared with the game's reference, and the passing samples form the
coverage mask. Edges get sub-pixel coverage like triangle edges; away from them every sample agrees with the
pixel's own test, so foliage keeps its opacity and density (alpha to coverage from the raw alpha was tried before
and rejected: tree alpha sits below 1, the trees turned see-through). The colour written is unchanged.
re_pc passes the bound target's sample count in `re_alphaTest.z` (0 = one sample: exactly the old discard).
Sample positions: `GetRenderTargetSamplePosition` on D3D12, the standard pattern table on Vulkan.

Delivery without a new import: sk8.exe now carries the PC shader containers (the same RCDATA resources as
sk8convert, +9 MB) and receffects `ShaderMan::ProcessShader` prefers them to render.big's copies (log:
`[sk8pc] shaders: 318 built-in PC shader containers ...`; docs/first_run_import.md "Shaders").

Verified: re_postfx_verify (RE_VERIFY_ALPHATEST / RE_VERIFY_SAMPLES) with all 100 material pixel shaders, old vs
new containers, random textures and constants: 1 sample bit-identical with the alpha test off, GREATEREQUAL 128,
GREATER 64, LESSEQUAL 200 (D3D12 and Vulkan); 4x / 8x change only edge pixels, coverage-weighted area within 0.4 %
of 1 sample. In game (3440x1440, Suburbs, offscreen): leaf and fence cut-outs staircased at 8x before, smooth after,
same density; the user confirmed foliage and power lines live. `postfx_gpu.py` 23 / 23 on D3D12 and Vulkan.

**Pipeline caches and 8x.** Each sample count is a pipeline set of its own, so the D3D12 pipeline library grows
(14 MB serialized after a few settings). Its save buffer came from `operator new`, i.e. the game's XAllocator
main heap, and at 3440x1440 8x that heap had no 14 MB block left: a write to NULL in
`StompAllocatorLite::MallocAligned` (crash at 20-25 s, reproducible). The library and the pipeline list are now
saved from the process heap / streamed record by record, the Vulkan cache from `malloc` (rhi_d3d12.cpp
`SavePipelineLibrary` / `SavePipelineList`, rhi_vulkan.cpp `SavePipelineCache`).

Verified 2026-11-22 (own worktree build, debug FE BAM `ah_a1_photo01_MAPStartLocation`, offscreen): every scene draw
of a traced frame at the setting's count (`RE_PC_TRACE_FRAME` now prints the target's and the game's sample count
and the alpha test state; resolves print source samples), colour resolve 4 -> 1 averaged; 3440x1440 D3D12 and
Vulkan at off / 2x / 4x / 8x: staircases on the deck, shoe and lace edges at off, smooth from 2x (crops, 3-4x
nearest zoom: <work>\msaa_shots\z_{d3d12,vulkan}_{board,rail,pole}.png, rows off / 2 / 4 / 8);
the 8x crash above reproduced before and gone after. Live: debug menu 8X -> video.ini `msaa=8`, renderer 8 samples;
options 2 -> debug menu 2X, renderer 2; debug menu NONE -> `msaa=off`, 1 sample; no restart, no device error.
Frame rate (2560x1080, uncapped, CPU-bound): D3D12 off ~250-290, 2x ~400-490, 4x ~400-500, 8x ~380-600; Vulkan
~90-110 at every setting: no measurable cost from the sample count on an RTX 2080 Ti. `postfx_gpu.py`: 23 / 23 on
D3D12 and Vulkan.

**Anisotropy, vsync, frame cap.** re_pc `SamplerOf` raises `max_anisotropy` of samplers with linear
min and mip filters; the vsync setting overrides the game's presentation interval (`SyncIntervalOf`,
rwgdevice.cpp); the frame cap runs after Present (`LimitFrameRate`).

**Render size and memory (2026-11-30).** The post effect targets (`renderengine::postfx::Target`) are GPU
resources of re_pc, filled by resolves; on the console each target's texture also took a CPU copy of its pixels
from the physical heap MainGFX (~213 MB on PC). On PC those copies grew with the render size: main colour, main
depth, the second main colour and depth of field at 5120x2880 (full screen on a 2560x1440 monitor, render scale 2)
took ~190 MB of it, and loading a skater save then ran MainGFX out: `--- OUT OF MEMORY (MainGFX ...)`, then a
NULL block written in `xcore::NonLocalAllocator::MallocAligned` (sk8.exe+0x4E634B in v1.0.0, thread rwfilesys,
~25 s after start; 7680x4320 already at start-up, thread load_thread). Player report 2026-11-29 ("restarted the
game and now I can't load into my profile"; video.ini: fullscreen, render_scale 2.00, msaa 8). Now only the
system-memory targets (the 32x16 luminance the CPU reads back with `Lock`) keep a CPU copy
(`AllocateAndInitializeTexture`, rwgpfxrendertarget.cpp); MainGFX use no longer depends on the render size. A side
effect: after a live resize a target's texture no longer has a CPU copy of the old (smaller) size that re_pc
could upload as the new size.

## Motion blur off

`kbEnableDof` off (the debug menu's Enable Motion Blur, now also video.ini `motion_blur` / MOTION BLUR) drops `eDof`, and
`PostFX::Apply` then skipped the half size depth of field / motion blur buffer. uberPostFX still blends towards that
buffer by visual FX's depth of field weight (which `g_bDOF` does not gate), so it showed the previous frame's
`DownsampleForScreenshot`: a shrunken copy of the picture in the top left, fed back every frame, black sky, see-through
legs (docs/postfx_verification.md 3; the console code does the same, v1.0.0 too). With motion blur off the PC now renders
the depth of field buffer alone (`GenerateDOFBuffers`, the game's own, unused on the console): no motion blur, depth of
field as with it on. Motion blur on runs the unchanged path.

Depth of field off (`depth_of_field=false`) sets `m_lerpScale`, visual FX's depth of field weight, to 0 after
`SetParameters`: uberPostFX then takes the half size buffer only by the motion blur weight. Motion blur on: the buffer is
rendered as before and only moving parts blend it in. Motion blur off too: no buffer is rendered and every weight is 0,
so nothing stale can show.

## Verified (2026-11-19, offscreen captures)

1920x1080, 2560x1080, 1280x1024 and 3840x2160, MSAA off and 4x: world unstretched (Hor+ / Vert+), Apt HUD
proportional and at the edges on 21:9, menus a centred 16:9 band, splash and movies pillarboxed, post
effects (bloom, DOF, colour grading, grunge / fish-eye) at the render size.

2026-11-20, HUD edges after live changes (debug FE free skate, offscreen): live window resizes
1280x720 -> 2560x1080 -> 1280x720 -> 2560x1080 and 2560x1080 -> 960x720 (4:3 layout, +136) -> 2560x1080; the HUD
spread row toggled off and on at 3440x1440. The trick display and mini map end where a game started at that
size puts them (before: they stayed in the 16:9 band after a resize to 21:9, and a return from a narrow window
to 16:9 kept the 4:3 offset, as `SetScreenSize`'s second branch repeated the first one's condition). A game at
16:9 sends no offset at all.

2026-11-20, aspects under 1.5 (debug FE free skate, Downtown `Fn_Start_Library`, offscreen, MSAA off): 1280x720,
1728x1330, 960x1280 and 2560x1080 show the skater, board and wheels in the same proportions (round wheels, deck
length vs width as at 16:9); before, 1728x1330 (and so the 1280x1024 check above) had the whole 3D picture 4/3
times too wide - the 4:3 crop of `Blit_ToDeviceRT`, noticed on the skater. The HUD was right before and after
(Apt draws after that blit). 16:9 and every aspect from 1.5 up take the unchanged code paths. The screen-space
post overlays (vignette ring, grunge), made for 16:9 and elliptical at portrait sizes then, follow the screen's aspect since 2026-11-21 (below).

2026-11-21, full-screen effects at other aspects (offscreen, MSAA off; main menu through the normal front end with a
copied save, free skate and the pause menu through the debug FE; base = b133a1f, after = this change; screenshots in
<work>\vig_runs\F_*):

| Effect | Before | Now |
|---|---|---|
| Main menu / sidekick / options paper vignette (Apt) | centred 16:9 band with hard edges while its drift was past 2 pixels | stretched across the screen like the paper behind it |
| Movie background colour (Apt `RenderBackground`) | stage only | whole screen |
| Pause menu dim, loading screen paper, HUD fades (Apt) | already stretched (bounds exactly the stage) | unchanged |
| Post-FX vignette ring (uberPostFX) | the screen's ellipse (stretched with the aspect) | the console's ellipse in screen pixels, corners as dark as on the console (docs/postfx_verification.md 7) |
| Grunge vignette, quantise vignette | stretched | the same rule |
| Grunge texture | stretched across the screen | covers the screen unstretched (cropped) |
| Film grain | stretched | square |

At 16:9 the Apt paths return before any change (no shape is "wider" or "taller") and the post-FX programs compute
bit for bit what they did (the GPU harness outputs compared with `cmp`). Whole-game screenshots cannot be compared
pixel for pixel between runs (two runs of the same build differ: debug-FE statistics text, timing of animations and
the noise scroll), so at 1280x720 the identity rests on that and on the screenshots looking the same. Left as it
is: decorations that end at the stage's edge (the loading screen's coffee-stain paper on the left, the pause menu's
tip bar at portrait sizes) show their edge on wider / narrower screens; they are layout, not full-screen effects.
The title / skater select screen's big logo layer covers the stage, so at portrait sizes it is stretched 2.4 times
in height like every full-stage shape (unchanged; a uniform scale would move the menus' edge strips off screen).
No sky banding difference at 960x1280 (the sky gradient is the same before and after).

## Open

- High-resolution driver hang (fixed 2026-11-20): at 3440x1440 / 3840x2160 with 4x MSAA the NVIDIA
  driver removed the device (DXGI_ERROR_DEVICE_HUNG) within a minute uncapped, in loading screens and in
  game; DRED: always the start of a frame (the shadow map's two depth clears, then its D24S8 copy or the
  next draw). Hidden by the debug layer / GPU-based validation, never with one frame in flight. Cause: a
  command list queued on the GPU behind the previous frame's still-running list. Fix (rhi_d3d12.cpp
  SubmitInternal): a list is submitted only after the previous list finished on the GPU; recording the
  next frame still overlaps the GPU. Repro (rules off, 1000 fps ceiling, RE_PC_PASS_TIMING on): 11 of 11
  runs hung without the wait, 0 of 6 with it (waiting for the Present as well: 0 of 3); two 15-minute
  3440x1440 4x / aniso 16 / uncapped soaks clean at ~270-310 fps (one frame in flight: ~190). Not the
  cause (each still hung): the stencil-plane copy (RHI_NO_STENCIL_COPY=1), CopyResource instead of
  per-plane copies, a full GPU flush at each list's start, 3 back buffers, no tearing; transient ring
  reuse (a reuse-vs-fence check never fired), foreign-thread recording (RHI_CHECK_OWNER), CPU writes
  during recording (they still overlap with the fix). Switches: RHI_WAIT_BEFORE_SUBMIT=0 off / 1 also
  waits for the Present; the older workarounds are opt-in: RHI_FIF_RULES=1 (one frame in flight for
  frames under 1/300 s or with uploads), RE_PC_UNCAPPED_FPS=<n> (uncapped ceiling, default 1000; under 30
  = the display's refresh rate). Diagnostics: SK8_RHI_DRED=1 (breadcrumbs, page faults, marker contexts),
  RHI_COPY_MARKERS=1 (texture copies named in the list and on stderr), RE_PC_PERF_MARKERS=1.
  Narrowed 2026-11-20 (docs/perf_profile.md round 4): a GPU-side gate (each list submitted at once behind a
  queue Wait on a fence the CPU signals once the previous list completed: the same GPU timeline as the CPU
  wait) still hung, so the trigger is calling ExecuteCommandLists while the previous list runs, not GPU-side
  overlap, barriers or resource reuse between lists. The wait now runs on a submission thread (the list and
  the Present are executed there in order; RHI_SUBMIT_THREAD=0 = the render thread waits as before) and the
  render thread may record two frames ahead (three in flight). Soaks with GPU timestamps on, 930 s each:
  3440x1440 and 3840x2160, 4x MSAA, aniso 16, uncapped: clean; RHI_WAIT_BEFORE_SUBMIT=0 still hangs in 11 s.
- Debug overlays placed at absolute pixel positions outside `Render::Debug::Text` keep their 1280x720
  coordinates (smaller, top left) at other sizes.
