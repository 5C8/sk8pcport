# sk8rhi: the rendering hardware interface of the Skate 1 PC port

Design: `docs/design_render_pc.md` section 6 (layering 6.1, lift list 6.2, new
parts 6.3, threading 6.4, bring-up 6.5). This library is the `rhi::` layer of
6.1: the renderengine PC target (`renderengine::Device` and the resource
classes, not written yet) records into it; below it sit a D3D12 and a Vulkan
back end and a small window layer.

Static library `sk8rhi`, C++17, clang, 32-bit Windows (`i686-pc-windows-msvc`,
the game's target) and x64.

## Layout

| Path | Content |
|---|---|
| `include/rhi/rhi.h` | The API: handles, descriptors, `Cmd`, `SwapChain`, `Device`, `CreateDevice` |
| `include/rhi/rhi_format.h` | `rhi::Format` (values = DXGI_FORMAT numbers), format info, row math |
| `include/rhi/rhi_util.h` | Texture / buffer upload through the frame ring, `RegisterFile`, `PipelineKey` + `PipelineCache` |
| `include/rhi/rhi_prim.h` | Primitive emulation: QUADS, TRIANGLEFAN, RECTS (design 2.6), `PrimitiveHelper` |
| `include/rhi/rhi_dds.h` | DDS parsing (DX10 148-byte header and legacy headers) and texture creation |
| `include/rhi/rhi_window.h` | Window / input interface + `CreatePlatformWindow` |
| `src/common/` | Device factory, logging, format table, slot allocator, frame ring, utilities |
| `src/d3d12/rhi_d3d12.cpp` | D3D12 back end (the only file using D3D12 / DXGI) |
| `src/vulkan/` | Vulkan back end (volk + VMA), `rhi_vulkan_deps.cpp` holds the VMA implementation |
| `src/platform/window_win32.cpp` | Win32 window (`#ifdef _WIN32`; other platforms get `nullptr` until SDL / Android exist) |
| `THIRD_PARTY/` | rexglue-skate3 BSD-3 licence |
| `../rhi_test/` | Self-checking test program |

## What was lifted, from where

From `rexglue-skate3` (BSD 3-Clause, Tom Clay; portions Xenia, Ben
Vanik and contributors; notices kept in the lifted files, licence text in
`THIRD_PARTY/rexglue-skate3-LICENSE.txt`):

| rexglue source | Here |
|---|---|
| `include/rex/graphics/native_rhi.h` | `rhi.h`: opaque handles, D3D12-style resource states, latched `Cmd`, deferred destruction against the submission counter, the thread contract, 256-byte pitch / offset alignment, `GetSupportedSampleCount` |
| `src/graphics/d3d12/native_rhi_d3d12.cpp` | `rhi_d3d12.cpp`: resource creation, staging + shader-visible descriptor heaps with the view-tuple binding cache, `SlotAllocator` (now in `rhi_common.cpp`), retirement with the release thread, placed-footprint copies, binding defaults for every root parameter (the AMD unbound-root-argument hang), zeroed attachments (the AMD DCC/HTILE hang), batched view dissolution |
| `src/ui/d3d12/d3d12_provider.cpp` | adapter choice by GPU preference, debug layer, GPU validation, DRED, info-queue filter |
| `src/ui/d3d12/d3d12_presenter.cpp` | flip-discard swap chain, tearing support, `MakeWindowAssociation` |
| `src/ui/d3d12/d3d12_submission_tracker.cpp` | the fence-based submission timeline (folded into the device) |
| `src/graphics/vulkan/native_rhi_vulkan.cpp` | `rhi_vulkan.cpp`: state -> (stage, access, layout) table, lazily begun classic render passes with external dependencies, framebuffer cache, negative-height viewport with D3D winding, dynamic-offset uniform buffers |
| `thirdparty/vulkan-headers`, `volk`, `vulkan-memory-allocator` | used in place (not copied), see `SK8RHI_VULKAN_DEPS_DIR` |

Not lifted: the emulator command processors the nrhi back ends were built on,
`DeferredCommandList`, the presenter's paint path, the profiler buckets, the
D3DCompile shader path (no compiler runs at run time here).

## Written new (design 6.3)

- The device owns its queue, command lists / buffers, fence or timeline
  semaphore and the swap chain: `CreateSwapChain(window)`, `AcquireBackBuffer`,
  `Present(sync_interval)` (0 = no vsync, tearing where allowed), `Resize`.
- Frame loop `BeginFrame` / `Submit` (mid-frame flush) / `EndFrame` with
  `max_frames_in_flight` (MaxFramesToBuffer = 2), submission counters,
  `WaitForSubmission`, `WaitIdle`.
- Formats: every host format of `re_pc_format_tables.h` plus sRGB twins;
  enumerator values are DXGI numbers so the table's `dxgi` column casts
  directly (`FormatFromDxgi`). Typeless depth resources, depth and stencil
  read views (`ViewAspect::kStencil`, delivered in `.r` on both back ends),
  format-cast textures for sRGB views, view swizzles.
- Textures 2D / cube / 3D with mips, MSAA 1/2/4/8, render-target views of any
  mip / slice, read-only depth views (`kDepthRead`: depth test + sample in one
  pass).
- Blend: all 15 D3DBLEND factors (enum values = Xbox values), 5 ops, separate
  alpha, write masks, 4 targets, blend factor, alpha to coverage. Depth /
  stencil: 8 functions, 8 stencil ops (= Xbox values), two-sided stencil,
  dynamic stencil reference, depth bias, depth clip.
- Topologies point / line / line strip / triangle / triangle strip, strip cut,
  16- and 32-bit indices, 16 vertex streams, per-instance streams.
- Binding model of design 5.3: constant buffers (root CBV / dynamic UBO),
  texture tables and sampler tables up to 32 entries filled slot by slot,
  null entries = zero texture / default sampler. Samplers cached by content.
- `Cmd::ResolveTexture` (colour average; depth min / max / sample 0 via
  `ResolveSubresourceRegion` on D3D12 and a depth-resolve render pass on
  Vulkan), `CopyTextureRegion` with rectangles, `CopyBuffer`,
  buffer <-> texture copies.
- Tracked resource states: `Cmd::Transition(texture, after)` only names the
  new state; barriers are batched and folded.
- Frame ring (`AllocTransient`): mapped upload pages recycled by submission,
  used for per-draw constants, immediate-mode vertices / indices and upload
  staging (`UploadTextureSubresource`, `UploadBufferData`).
- `RegisterFile`: the 256 x float4 register shadow per stage, uploaded to the
  ring only when the used range changed, otherwise the previous upload is
  rebound.
- `PipelineCache`: the 6.3 key (shader ids, layout id, topology class, blend /
  depth-stencil / raster content hashes, formats x4, count, depth format,
  samples, strip cut) hashed to 64 bits in a flat open-addressing map, misses
  created synchronously and appended to a key log for warm-up.
- Primitive emulation helpers (quads, fans, rects) with shared static index
  buffers and ring remaps for indexed draws.
- GPU debug markers (`BeginEvent` / `EndEvent` / `SetMarker`: PIX ANSI events
  on D3D12, debug-utils labels on Vulkan), debug names.
- Validation: `DeviceDesc::debug` turns on the D3D12 debug layer (messages are
  printed as they happen through `ID3D12InfoQueue1` and counted, never raised
  as exceptions) or the Khronos layer when installed;
  `ValidationErrorCount()`.

## Threading (design 6.4)

`CreateBuffer`, `CreateTexture`, `Map`, `Unmap`, `InvalidateForRead`,
`DestroyDeferred` are thread-safe (loader threads, jobs). Everything else and
all of `Cmd` / `SwapChain` belong to the owner thread, the last caller of
`AcquireThreadOwnership` (asserted in debug builds on D3D12 and Vulkan). One
`Cmd` per device, valid between `BeginFrame` and `EndFrame`; the game's render
thread records into it directly. Destruction is deferred to the completion of
the submission being recorded.

## Building and running the test

```
cd port/rhi
cmake --preset win32-debug          # also win32-relwithdebinfo, win64-debug, win64-relwithdebinfo
cmake --build --preset win32-debug
out/build/win32-debug/rhi_test/rhi_test.exe --frames 8 --screenshot out.png
out/build/win32-debug/rhi_test/rhi_test.exe --backend vulkan --frames 8
```

Options: `--backend d3d12|vulkan`, `--frames N` (0 = run until closed),
`--screenshot file.png`, `--hidden`, `--debug` / `--no-debug` (debug builds
default to validation on), `--no-resize`.

Shaders are compiled at build time by dxc (default
`dxc.exe`, override `SK8RHI_DXC`) to DXIL and SPIR-V
and embedded. The test renders a 640x360 image every frame: clear, a coloured
triangle, BC1 (DX10 header, 4 mips) and RGBA8 (legacy header) DDS images made
in code, a 4x MSAA pass resolved and sampled, 1000 quads from the frame ring in
one draw, a depth test, a D24S8 depth buffer and a resolved MSAA D32 depth
buffer read as textures, the stencil plane read as a texture, blending, a
register at c40, a cube face and a 3D slice. It reads the image back on the
first and last frame, checks 33 pixels plus the MSAA edge, resizes the swap
chain mid-run, presents with and without vsync, and checks that the pipeline
cache and register files skip redundant work. Exit code 0 only when every
check passed and the validation layer reported no error.

Results on this machine (RTX 2080 Ti), all PASS: win32-debug and
win64-debug (D3D12 debug layer on), win32-relwithdebinfo and
win64-relwithdebinfo, each with both back ends.

## Not done / known gaps

- Vulkan validation: no Vulkan SDK / `VK_LAYER_KHRONOS_validation` is
  installed here, so the Vulkan runs are unvalidated (pixels verified only).
  Install the layer and run with `--debug` before trusting it further.
- No shader-based resolve for formats `ResolveSubresource` cannot handle
  (integer formats) and no sample-0 depth resolve on D3D12 (kMin stands in).
- Pipeline warm-up: the key log is written and readable, but the worker that
  pre-creates pipelines at boot (and the D3D12 pipeline library / Vulkan
  `VkPipelineCache` file) is not written.
- Timestamp queries (GPU profiler): both back ends (Vulkan: a query pool,
  reset at a frame's first timestamp, read when the frame completed).
- Front-buffer read-back, gamma LUT final pass, scaling / letterbox: those
  belong to the renderengine PC target above (design 4.5); the test does its
  own plain scaled copy.
- `DestroyDeferred(Texture / TextureView)` from a non-owner thread while the
  owner is recording also clears latched `Cmd` references on Vulkan without a
  lock; the renderengine must keep destruction of bound objects on the owner
  thread or defer it to `FrameBegin` (its MPSC queues do).
- Window layer: Win32 only. SDL and Android implementations of
  `rhi::Window` are not written. The Vulkan back end takes a surface from
  any window through `NativeWindow::create_vk_surface` (a callback the
  window owner supplies, e.g. around `SDL_Vulkan_CreateSurface`), and
  creates it itself for `NativeWindow::Kind::kSdl3` (handle = `SDL_Window*`)
  when sk8rhi was built with an SDL3 target on a non-Windows host
  (`SK8RHI_SDL3`). On non-Windows hosts every surface extension the loader
  offers is enabled; `DeviceDesc::vk_instance_extensions` adds more.
  docs/vulkan_status.md.
- The Vulkan back end needs Vulkan 1.2 with timeline semaphores, plus 1.3 or
  `VK_EXT_extended_dynamic_state` (dynamic topology). Android devices
  without these, and BC transcoding for Android (design 7 q10), are open.
- The D3D12 debug layer emits warning #679 for depth-only pipelines whose
  pixel shader writes a colour (the test's stencil pass); harmless.
- Not wired into the root `CMakeLists.txt` yet (it builds stand-alone from
  `port/rhi`; `add_subdirectory(port/rhi)` works when the game build wants it).
