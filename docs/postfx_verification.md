# Post-FX verification (PC)

What was checked of the post-processing pass (`source/sk8/code/render/PostProcessor.cpp`, `render/rpostfx`,
`port/shaders/postfx`, the renderengine PC core) against the Xbox 360 game, how, and what was found. Design:
docs/design_render_pc.md 4.4, 4.5, 5.7. 2026-11-20.

## 1. The programs: GPU against the microcode

All 23 post-FX pixel programs (the 15 machine-translated ones of design 5.7 included) were run **as built** (the RWSH
containers in `port/shaders/out/postfx`: prep_shader.py, dxc, D3D12 DXIL and Vulkan SPIR-V) on the GPU and compared
pixel by pixel with the Xbox microcode executed by the interpreter of `port/shaders/tools/postfx_verify.py`.

    ninja -C <build> re_postfx_verify                       # port/renderengine_pc/test/re_postfx_verify.cpp
    python port/shaders/tools/postfx_gpu.py <build>/port/renderengine_pc/re_postfx_verify.exe [--vulkan] [--cases N] [-v] [names]

* **Harness** (`re_postfx_verify`): the renderengine PC core (`re_pc::Start`, `ProgramInit`, `BindVertexInputs`,
  `SetTexture` / `SetSampler`, `SetFloatConstants`, immediate-mode quad with `quad_VS`, `Resolve`, `TextureReadBack`):
  the same code path the game's PfxHelper draws take, into an A32B32G32R32F target. The spec file is streamed (a
  32-bit process cannot hold all cases' textures).
* **Inputs** (`postfx_gpu.py`), in the formats and PC byte layouts the game binds, at their console sizes:
  scene / bloom / DOF targets A8R8G8B8 1280x720, 320x180, 640x360 (PC bytes B, G, R, A; tfetch xyzw = R, G, B, A);
  the depth / stencil alias as re_pc's `DEPTHBYTES_PS` writes it (x = depth bits 8-15, y = bits 0-7, z = stencil,
  w = bits 16-23), with realistic depths near 1, sky (1.0) and stencil values 0 / 1 / 2 / 128 / 255; the variance
  target G16R16 (tfetch = R, G, 1, 1, the view swizzle `RG11`); the 32x32x32 A8R8G8B8 colour cube volume; the 64x64
  noise. Every CTAB float constant random in a range plausible for its name (camera planes, focal planes,
  near-identity motion / deck matrices, posterize steps 0 or 2..16 with brightness and modulation times the steps as
  PostFX::ApplyFX uploads them, effect switches 0 / 1, ...). Point sampling, clamp addressing (filtering is checked
  in section 2). Pixels whose tap lands exactly on a texel edge (either texel is right) are skipped.
* **Interpreter** additions: float32 rounding of every result (the depth rebuild `X / (depth - Y)` cancels badly in
  double vs float), the Xenos multiply rule **0 * anything = 0 (also inf / NaN)** for mul / mad / dp / muls (as xenia
  emulates it), predicated fetches and `cexec_pred`, `setp_gt`, log2(0) = -inf, rcp(0) = inf.
* **Pass**: a pixel fails above 2e-3 after the unorm target's clamp; a program passes with at most 1 % failing
  pixels (in practice every program is at 0 %; max errors 1e-7 .. 1e-5).

Results (8 cases of 24x24 pixels per program; `port/shaders/postfx/gpu_verify_d3d12.tsv`, `_vulkan.tsv`, also the
GPU check column of docs/shader_build_status.md): **23 / 23 OK on D3D12 and on Vulkan.**

### Found and fixed

1. **visualFX_PS: black pixels wherever a NIS effect's posterize is off.** The program divides by the posterize step
   count (`g_PostQuantise_A/B`); the game uploads 0 steps (and 0 brightness / modulation) for an effect without
   posterize. On the console `rcp(0) = inf` and its multiply rule makes `0 * inf = 0`, so the effect is a clean 0 that
   the NIS depth blend weighs out; IEEE gives NaN and the pixel goes black. Measured with the previous (mechanical)
   translation: 40 % of the test pixels black where the console has colour. The program is now hand-written readable
   HLSL (`port/shaders/postfx/src/visualfx_ps.psh`) whose reciprocals stay finite and give the console's results
   (steps 0 -> 0; an empty NIS distance range -> the step the console computes).
2. **dxc fast math.** DXIL float math is "fast" by default, which folded the `0 * x` guards; the post-FX programs'
   DXIL is now built with `-Gis` (IEEE strictness; build_shaders.py). SPIR-V has no such default but Vulkan drivers
   may still assume no inf / NaN (the guards failed on the NVIDIA Vulkan driver), which is why the hand-written
   programs avoid infinities altogether instead of relying on them.
3. **uberPostFX_PS** is hand-written readable HLSL too: fish-eye warp, DOF blend by visual FX alpha, vignette, colour
   cube at (g, 1 - r, b), grunge vignette, film grain (noise channel crossfade), final colour matrix. The warp's
   `exp2(log2(r^2) * power)` at the exact screen centre (r = 0) is the console's value (0, or 1 for power 0) without
   an infinity.
4. **Motion blur length and aspect.** visualFX measures the camera motion as `45 * intensity * |(x * 9/16, y)|` in
   NDC (literals 80, 45, 0.5625): the x factor is the 16:9 aspect. It now uses the render target's aspect
   (`GetDimensions`), the same at 16:9 (exact: 1280 * 9 / (720 * 16) = 1), so a 21:9 screen blurs horizontal motion
   as much as the console does per screen height.

The 13 other mechanical translations (DOF / motion blur downsamples, tap9dof / tap9motionblur / tap9dofmotionblur,
variance blurs) matched the microcode on both back ends as they were; they stay mechanical. Their resolution
dependent literals (e.g. dofdownsample's 1.5 / 720, 0.5 / 1280 tap offsets, tap9motionblur's 1 / 2560) are texel
offsets of the console's 1280x720: at other render sizes they keep the console's footprint in screen proportion
(which is what the look depends on) but the 2x2-in-one bilinear taps no longer land on texel corners. Not changed.

## 2. The pipeline as the console runs it

Checked in PostProcessor.cpp / rwgpfxhelper.cpp / rwgpfxrendertarget.cpp / pc_resize.cpp / re_pc_core.cpp:

| Item | Console | PC | |
|---|---|---|---|
| Pass order | Begin (scene, 4x MSAA) -> End (resolve colour + depth) -> bloom (tap4_minusthreshold to 1/4, alphalum to 1/16 and to the 32x16 luminance target, Blur9 x3, Blur9_combined3) -> tone map from a 2-frame-old luminance target -> visualFX (main -> main2) -> DOF + motion blur (motionblurdofdownsample to 1/2, tap9dofmotionblur, tap9dof) -> uber (main2 + DOF + grunge + noise + cube -> main) -> screenshot downsample -> blit to the device target -> Apt front end / HUD -> present | same code | OK |
| Target sizes | 1280x720, 1/4, 1/16, 32x16 (x3, CPU read back), 1/2 | render size W x H: W/4, W/16, 32x16, W/2, also after a live resize (pc_resize.cpp) | OK |
| Formats | A8R8G8B8 everywhere (EDRAM 8888), D24S8 | B8G8R8A8_UNORM, D24S8; depth / stencil read through the Xbox-byte copy | OK |
| sRGB | none (the game never sets SRGBTEXTURE / SRGBWRITE) | no sRGB format or view anywhere; swap chain B8G8R8A8_UNORM; sampler `srgbTexture` ignored (never set) | OK |
| Samplers | targets: linear, clamp; depth alias: point, clamp; noise: linear, wrap; cube: trilinear, clamp | the same states (Xbox encodings: clamp = 2, point = 0, linear = 1) | OK |
| Half-pixel | D3D9 pixel centres + the game's half-texel uv offsets | raster `halfPixelOffset = 0` emulated in the VS wrapper (-0.5 px), the game's uv offsets unchanged | OK |
| Blend / depth | post passes: blend off, alpha test off, z off; watermark / cheat icon: src alpha | same | OK |
| MSAA | 4x (kbMSAAMode 2), resolved before post-FX; depth resolve = sample 0 | `msaa` setting (default 4), `DEPTHBYTES_MS_PS` takes sample 0 | OK |
| Gamma | SetGammaRamp(ramp_HDfix_Finale, contrast 0, brightness 0) at device start; D3D adjusts it for the HDTV (BT.709) | the same composite as a 256-entry LUT in the final pass, applied once to the whole frame (scene and UI) | fixed (see 4) |
| UI | after post-FX, not post-processed | same (FrontEndManager::Render after PostFX::Apply) | OK |
| Smoothing | per rendered frame at ~30 fps | real time at fx_reference_fps 30 (07a1ecd) | by design |

Small differences left as they are (no visible effect in play): the screenshot / photo downsample uses a fixed
640x360 viewport into the half size DOF target, which is smaller than that below a 1280x720 render size (photos
cropped there); visualFX reads the bloom target also when bloom is switched off (stale contents, as on the
console).

## 3. Captures

`scratchpad\pfx_lane\runs\<run>\shots\frame_<n>.png` (render size 1280x720, captured before the final pass, i.e.
without the gamma ramp), debug front end free skate at Fn_Start_Library (Downtown), the same place as the console
references. Cvars from startup.ini [Config] (kbEnablePostFX, kbEnableBloom, kbEnableDof, kbEnableTint,
kbEnableFishEye). Console references (ReXGlue recomp of sk8_na_f, Xenos emulation, presented output):
`scratchpad\xbox_ref\recomp_*.png`.

Comparison sheets in `scratchpad\pfx_lane\compare\`:

* `isolated_effects.png`: console Library spawn; PC post-FX off; all on; bloom (+DOF); colour cube (+DOF); fish-eye
  (+DOF); DOF / motion blur only; no flags.
* `motion.png`: console pushing (motion blur) against PC DOF / motion blur and all-on runs while pushing.
* `trace2400.png`: one frame's pipeline (RE_PC_TRACE_FRAME): final image, the stencil byte of the depth copy (the
  skaters at 255, 128 elsewhere), visual FX alpha (the DOF / motion blur weight: 0 on the skaters, high far away),
  visual FX rgb.

What they show:

* All on matches the console's look at the same spot: the idle (low fun meter) near-greyscale grade of the skater
  and ground with the far effect keeping a teal sky (the NIS near / far blend by depth), crushed dark ground, the
  bloom haze on bright buildings and sky, the corner vignette and the fish-eye bulge at the edges, soft distant
  buildings. Mean colour of the spawn shot 79 / 87 / 82 against the console's 75 / 84 / 79 (PC before its gamma
  ramp; with the display gamma of section 4 the PC frame's mean equals the console's).
* Post-FX off is the raw scene (saturated, blue sky with clouds): every grade comes from the post-FX.
* Bloom brightens and washes out the sky and the bright facades (with bloom off the clouds stay visible).
* The character stencil works: the skaters are 255 in the stencil byte and get no DOF / motion blur weight.
* Pushing: motion blur on the ground and the background, colour returning with the fun meter, as on the console.
* **Debug switches with DOF off are not a valid isolation**: without eDof the game does not render the half size
  DOF buffer, so uberPostFX blends towards whatever the buffer holds, which is the previous frame's screenshot
  downsample (DownsampleForScreenshot writes it every frame): a feedback of the finished image (smeared light
  streaks, and with the colour cube a cube-of-cube-of-... grade going black). The console code does the same; the
  shipped game never turns DOF off (kbEnableDof is a debug cvar). The isolations above therefore keep DOF on.
* The skater looked doubled into the background: a misaligned DOF buffer, fixed (section 5).


## 4. Gamma: what the console's TV got (closed 2026-11-20)

* **Which ramp.** The four ramps of xbox2graphicsman.cpp are byte-identical in the shipped image
  (`out/fimage/sk8_na_f`: HD at 0x82122BD8, NTSC 0x821231D8, NTSC-J 0x821237D8, PAL60 0x82123DD8). The only caller
  of `XBox2GraphicsMan::ApplyGammaRamp` is `Init`, with contrast 0 and brightness 0, so the ramp is the HD one
  (`fIsHiDef` on PC) unchanged for the whole game. The game's BRIGHTNESS option does not touch the ramp: it reaches
  `PostFX::SetBrightnessContrast` (PresThreadMsgMan::ReceiveScreenBrightnessMsg) and is the offset of the final colour
  matrix in uberPostFX, before the display LUT on the console as on PC; it keeps working.
* **What the display LUT holds.** D3D's SetGammaRamp on the 360 does not load the game's ramp as it is: it adjusts it
  for the display type the dashboard reports (`VdGetCurrentDisplayGamma`; ReXGlue reports 2 = BT.709 HDTV, the
  default for an HD set). Fitting the recomp's presented Library spawn against the PC's frame before its ramp gives,
  across the whole tonal range, `LUT = OETF_BT709(EOTF_sRGB(ramp))` within about one level (a plain power ~1.2 or
  2.5 / 2.2 fit worse): the frame buffer is treated as sRGB-encoded and re-encoded with the BT.709 transfer function
  for the TV. That darkens the darks: the HD ramp lifts them (power ~0.88), the BT.709 re-encode takes more back.
* **PC equivalent.** The final pass now applies the same composite (re_pc `DisplayGammaEntry`: the game's ramp, then
  sRGB EOTF and BT.709 OETF), always on as the console's LUT is (identity ramp until the game sets one). The PC
  monitor shows that signal as the console's HDTV did (the same thing an emulator shows; an HDTV of the time
  displayed it with a ~2.2 power, like an sRGB monitor). `RE_PC_DISPLAY_GAMMA=none` gives the game's ramp only.
  Library spawn (same frame, `scratchpad\pfx_lane\compare\gamma_before_after.png`): ground console 46, PC before 62,
  after 46; glass 68 / 79 / 66; sky 174 / 185 / 177; mean of the frame 83.5 / 96.3 / 83.5.

## 5. The skater "doubled into the background" (fixed 2026-11-20)

The earlier note here (camera-shot opacity) was wrong. The user's 3440x1440 shot against the reference showed the
background's edges doubled over the skater's arm and shirt. Frame dumps (RE_PC_TRACE_FRAME, the pipeline's
textures) located it: the half size DOF / motion blur buffer that uberPostFX blends in by visual FX alpha was
displaced against the full size image, so where the alpha ramps (skater edges, buildings) a shifted copy of the
background lay over the sharp one. Measured by image registration of each half size pass against visualFX's output:

| | downsample | tap9dofmotionblur | tap9dof (used by uber) |
|---|---|---|---|
| 1280x720, before | -2, -2 px | -4, -4 | -6, -6 |
| 3440x1440 MSAA 2, before | -4, -3 | -6, -5 | -8, -7 |
| 1280x720, after | 0, 0 | 0, 0 | 0, 0 |
| 3440x1440 MSAA 2, after | 0, 0 | 0, 0 | 0, 0 |

Two causes:

1. **D3D9 pixel-centre emulation had the wrong sign** (re_pc_core.cpp, design 2.5). D3D9 pixel i samples the
   primitive at screen coordinate i, D3D12 / Vulkan at i + 0.5, so the geometry has to move half a pixel right and
   down; it moved left and up. Every pass with `halfpixeloffset == 0` (all post-FX, all the game's geometry) was
   one target pixel up-left of the console: in the post-FX chain each half size pass added one more pixel. Now
   `(+1/w, -1/h)` in NDC.
2. **Console texel sizes in the mechanical programs.** The DOF / motion blur downsamples tap at +0.5 / +1.5 texels of
   a 1280x720 source (literals 1/2560, 3/2560, 1/1440, 1/480) and tap9(dof)motionblur fetch depth half a 1280x720
   texel in: at 3440 those land 1.7 px further. ucode_to_hlsl.py now computes those literal components from the
   bound texture's size (`RES_LITERALS`; identical at 1280x720; GPU check 23 / 23 on D3D12 and Vulkan).

MSAA (off / 2 / 4) is not involved: the stencil mask and alpha were right in every dump (skaters 255, alpha 0).
Images: `scratchpad\pfx_lane\compare\ghost_before_after.png` (scene | uber output | visualFX and the DOF buffer
50 / 50, which shows the double image before and coincides after | DOF buffer), `uw_torso.png`, `uw_shoulder.png`.

## 6. PC deviation: no deck AO on the skater and the board (2026-11-20)

* **Symptom (playtest, 3440x1440 MSAA 2):** the skateboard wheels had hard-edged dark bands and notched-looking
  edges, as if a sharp shadow fell on them. The same look is on the console (ReXGlue recomp), so it is not a port
  bug; the user asked for it to go.
* **Cause:** the deck ambient occlusion of visualFX_PS (section 2: "the deck ambient occlusion"). Every screen pixel
  is moved into deck space (`g_Deck_Matrix_row*`) and darkened by `DeckAO_Colour` when it lies inside the deck's
  footprint plus `DeckAO_Radius` and lower than 0.04 above the deck origin (`deck.y - 0.08 > -0.04` cuts it off).
  It is a screen-space contact shadow meant for the ground under the board, but it also hits the lower halves of
  the wheels and trucks, and the cut-off at a fixed deck-space height is a straight hard edge across them. Ruled
  out on the way (A/B screenshots and frame traces): the wheel mesh, its vertex formats and conversion (decoded
  vertices identical to the Xbox data), cull / depth / alpha states, textures, the CSM shadow map (the character
  materials' `shadow_color` is ~1, so the shadow map barely darkens characters) and the world sun-shadow texture.
  With post-FX off (`kbEnablePostFX=0`) the bands are gone; with only the deck AO kept off characters they are gone.
* **Fix (PC only, `port/shaders/postfx/src/visualfx_ps.psh`):** `ao *= 1 - character`, where `character` is the
  program's own full-resolution stencil test (stencil 255: the skater and the board, wheels and trucks included,
  checked in the depth-byte dump of a traced frame). The ground keeps the deck AO; nothing else changes. The
  post-FX programs are compiled into the executable (`port/shaders/out/postfx/*.h`), so no data re-conversion;
  builds need the regenerated `port/shaders/out` (`build_shaders.py`).
* **GPU check:** `postfx_gpu.py visualfx_ps` now differs from the microcode only where its random inputs put a
  stencil-255 pixel inside the deck AO (0.12 % of the pixels, within the tool's 1 % allowance; 0.00 % before).
* **Verified** offscreen (debug FE free skate, 3440x1440 MSAA 2, scripted pushes): before / after
  `out\wheel_shots\wheels_before_after.png` (5x nearest-neighbour zoom of the rear truck: the dark lower halves with
  the straight edge are gone) and `board_before_after.png` (the AO under the board on the ground stays).

## 7. PC deviation: screen-space shapes at other aspects (2026-11-21)

uberPostFX and visualFX compute their screen-space shapes in uv (0..1 across the screen): at 16:9 that is the
console's look, at other aspects the shapes stretch with the screen (at 960x1280 the vignette ring was a tall
ellipse, the grunge texture squeezed to 42 % of its width). Both programs now read the screen's aspect from the bound
target (`GetDimensions`, as the motion blur in section 1) as `k = (w * 9) / (h * 16)`, 1 exactly at 16:9, where every
change below is skipped or multiplies by 1 (the GPU check's outputs are bit-identical to the previous programs':
`postfx_gpu.py --cases 8 uberpostfx_ps visualfx_ps`, all 16 `.f32` result files compared with `cmp`):

| Effect | Console (uv) | PC at other aspects |
|---|---|---|
| Vignette ring (uber, fish-eye radius) | ellipse with the screen's shape | the console's ellipse in screen pixels (16:9 proportions, x scaled by `k`), scaled so that it meets the screen's corners where the console's meets its corners (`(a.x^2 + a.y^2) / (k^2 a.x^2 + a.y^2)` with `a` = `g_adjust_hv_ratio`): corners as dark as on the console, nothing darker; 21:9: lighter top / bottom, slightly darker sides; portrait: darker top / bottom, lighter sides |
| Fish-eye warp (uber) | warp of the uv | unchanged (a warp of the picture; changing it would sample outside the image) |
| Grunge vignette weight (uber), quantise vignette (visualFX) | circle in 2 * uv around the grunge centre | the same rule: `(k, 1) * sqrt(2 / (k^2 + 1))`, corners at the console's distance |
| Grunge texture (uber) | stretched across the screen | covers the screen without stretching: 16:9 scaled to the width on a wider screen (top and bottom cropped), to the height on a narrower one (sides cropped), around the warped coordinate |
| Film grain (uber) | `uv * g_NoiseScale1` | x repeats `k` times as often: square grain |

An earlier try measured the shapes in the 16:9 frame inscribed in the screen (height-relative on wider screens):
at 3440x1440 the fish-eye vignette went black at the sides (the console's corner darkness reached at mid-edge),
so the corner-matched rule was taken instead.

The verifier did not link since the pipeline cache (re_pc_core calls `sk8pc::GetCacheDir`); `re_postfx_verify.cpp`
now has a stub returning no directory. GPU check after the change: 23 / 23 OK on D3D12 and Vulkan
(visualfx_ps 0.07 % over the tolerance: the deck AO deviation of section 6, identical for the previous program).
