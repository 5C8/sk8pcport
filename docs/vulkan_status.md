# Vulkan back end: status (2026-11-27)

`SK8_RHI=vulkan` (port/rhi/src/vulkan/rhi_vulkan.cpp). The Vulkan back end is the only renderer of the Linux
build, so it has to be complete and fast on its own. This round: parity checks on Windows, the render-thread cost
(it ran at 1/7 of D3D12's frame rate in game), and a surface hook for non-Win32 windows.

## Feature parity (Windows, RTX 2080 Ti)

| Feature | Vulkan | How checked |
|---|---|---|
| MSAA off / 2 / 4 / 8, per-sample alpha test | yes | `SK8_TEST_VIDEO` live switches 4 -> 8 -> off -> 2 -> 4 in BAM: every change logged by re_pc (`msaa: N samples`), no RHI error; the per-sample alpha test is shader-side (`re_alpha_coverage`, SV_Coverage = SampleMask, standard sample positions on Vulkan) |
| Render size, render scale, aspect, Resolution = WINDOW | yes | live `render_size=auto`, window 1280x720 -> 1600x900, `aspect=21:9`, `render_scale=0.5` / `1`, `aspect=auto`: targets remade at 1600x900, 1600x686, 800x342; pictures right |
| Window modes (windowed / borderless full screen) | yes | borderless full screen is the window style plus a resize (port/platform/window.cpp): the swap chain sees a resize, the path above. Not run in automation (it would put a window on the desktop) |
| VSync live | yes | `vsync=true` -> FIFO (~140 fps, the display), `vsync=false` -> IMMEDIATE, swap chain recreated between frames |
| Swap chain resize / out of date | yes (fixed) | Resize from the owner, plus recreation at acquire when the surface went out of date at the same window size (restore from minimised, mode switches): before, the swap chain stayed unavailable until the window size changed |
| Screenshots (`RE_PC_SCREENSHOT`) | yes | in-game PNGs from both back ends at the same frame match (skater idle in BAM) |
| GPU pass times (`RE_PC_PASS_TIMING`) | yes (new) | `Cmd::WriteTimestamp` / `ReadFrameTimestamps` with a query pool; the GPU column was empty on Vulkan |
| Costly-event counters (`RE_PC_HITCH`) | yes (new) | pipeline, shader, texture, buffer, view creation, frame / GPU waits, present |
| Pipeline cache file | yes | `pipelines_vulkan.bin` (existing) |
| Validation | not run | no Vulkan SDK / `VK_LAYER_KHRONOS_validation` on this machine (port/rhi/README.md) |

Seen on both back ends alike (not Vulkan): after a live window resize to 1600x900 the sky in `RE_PC_SCREENSHOT`
captures shows banding.

## What changed (port/rhi/src/vulkan/rhi_vulkan.cpp)

1. **Descriptor sets: a content cache instead of a set per change.** Before, every draw whose textures or samplers
   differed from the last draw allocated a set from the frame's pool and wrote all ~56 descriptors of the pixel
   tables (`vkUpdateDescriptorSets` per draw), after building the content key in a heap `std::vector` (the game's
   operator new). Now each set's key (set layout; buffer per constant buffer; per table the count up to the last
   used entry, then per texture `view serial << 4 | image layout`, per sampler the cached sampler object) indexes
   a cache of sets written once and kept across frames (FREE_DESCRIPTOR_SET pools, entries freed after 300 idle
   frames, or 8 when over 4096 entries). View serials are never reused, so a set written with a destroyed view is
   never matched again and ages out. Per-set dirty bits; keys double-buffered; the key hash is a 4-lane 32-bit
   multiply hash, the full key is compared (SSE2) on every hit, behind a 4096-entry direct-mapped memo; the
   default sampler is stored as an empty slot. BAM: ~740 lookups and 0 writes per frame, ~630 live sets, 1 pool.
   Sets are rebound only when the set or its dynamic offsets changed.
2. **Submission thread** (the D3D12 deferred command lists, for Vulkan). Every command-buffer call goes through
   `CmdRec`: appended to a compact per-frame-context stream, replayed by the `rhi_vk_submit` thread into the
   command buffer, which it then submits and presents, in order. State tracking, descriptor sets and retirement
   stay at record time; an object a stream names is retired against the submission being recorded, whose
   timeline value is signalled only after the replay and the execution. Users of the queue or the swap chain
   (acquire, resize, recreation, device wait idle, destruction) drain the thread first. The driver's recording
   cost (~19 % of the render thread) and `vkQueueSubmit` / `vkQueuePresentKHR` left the render thread.
3. **Swap chain**: one image more than asked without vsync (with two, each acquire waited for the presentation
   engine: the front end ran at ~1900-2500 fps against D3D12's ~4900); the acquire semaphore is waited at colour
   output / transfer instead of all commands (the frame's earlier work no longer waits for the image);
   SUBOPTIMAL recreates only when the surface size changed (some drivers report it on every present); recreation
   at acquire when out of date (above); mode / size logged.
4. Redundant vertex / index buffer binds and unchanged dynamic state (viewport, scissor, stencil ref, blend
   constants) are not recorded; clears go into the open or bound pass when it has the target (no pass restart),
   clear rectangles are clamped to the render area.
5. Timestamps and event counters (above).

Switches (A/B): `RHI_VK_SUBMIT_THREAD=0` (record, submit and present on the render thread),
`RHI_VK_SET_CACHE=0` (a descriptor set per change, freed after the submission), `RHI_VK_SWAP_IMAGES=<n>`,
`RHI_VK_STATS=<frames>` (descriptor cache lookups / writes per frame on stderr).

## Numbers

Uncapped fps (`--fps-cap 0 --no-vsync`, `RE_PC_UNCAPPED_FPS=5000` to lift the renderer's 1000 fps stop),
offscreen windowed, anisotropy 16, median of the last eight 1000-frame `RE_PC_STATS` intervals of a 70 s run,
configurations interleaved, two rounds (r1 / r2). base = master 3bbec6f3, new = branch linux-vulkan, same build
settings (RelWithDebInfo -O2, own build dir). Free skate = debug-FE auto start in BAM (`sp_u1_start`, skater idle);
front end = boot with `--autopress START@18+300` (stays on the "saving is not available" dialog over the title).

| Scene, settings | Vulkan base | Vulkan new | Vulkan new, `RHI_VK_SUBMIT_THREAD=0` | D3D12 base | D3D12 new |
|---|---|---|---|---|---|
| Free skate BAM, 1280x720 4x | 128 / 127 | 711 / 711 | 571 / 571 | 889 / 984 | 955 / 928 |
| Front end, 1280x720 4x | 1883 / 1880 | 4255 / 4000 | 4255 / 4255 | 4926 / 4926 * | 4926 / 4926 * |
| Free skate BAM, 3440x1440 8x (one round) | 114 | 311 | | | 364 |

\* the 5000 fps ceiling (D3D12 waits in the frame limiter).

Render thread per frame (`RE_PC_PASS_TIMING`, BAM 1280x720 4x): Vulkan base 7.84 ms (render instances 6.31 ms),
Vulkan new ~1.30-1.44 ms (render instances ~0.62-0.69), D3D12 ~1.04-1.06 ms (0.47). GPU busy ~0.6 ms on both
(Vulkan before: not measurable). Vulkan new: the `rhi_vk_submit` thread is ~28 % busy at ~700 fps.
D3D12 code is unchanged (base and new within the run-to-run spread).

## Linux: the surface of a non-Win32 (SDL3) window

The swap chain takes its `VkSurfaceKHR` from the window's `rhi::NativeWindow` (port/rhi/include/rhi/rhi.h):

- `NativeWindow::create_vk_surface` (+ `user`): a callback `bool (*)(void* vk_instance, const NativeWindow&,
  uint64_t* vk_surface)`. When set it is used for any window kind. For SDL3:

  ```cpp
  static bool CreateSdlSurface(void* instance, const rhi::NativeWindow& w, uint64_t* surface) {
    VkSurfaceKHR s = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(w.handle), static_cast<VkInstance>(instance),
                                  nullptr, &s))
      return false;
    std::memcpy(surface, &s, sizeof(s));
    return true;
  }
  // rhi::Window::native() of the SDL window:
  rhi::NativeWindow n;
  n.kind = rhi::NativeWindow::Kind::kSdl3;
  n.handle = sdl_window;              // created with SDL_WINDOW_VULKAN
  n.create_vk_surface = &CreateSdlSurface;
  ```

- `NativeWindow::Kind::kSdl3` without a callback: the back end calls `SDL_Vulkan_CreateSurface` itself when sk8rhi
  was built with SDL3 on a non-Windows host (port/rhi/CMakeLists.txt: `SK8RHI_WITH_SDL3`, default ON, links
  `SDL3::SDL3-static` or `SDL3::SDL3` when either target exists at the end of configure and defines
  `SK8RHI_SDL3=1`). Windows builds are unchanged (Win32 surfaces).
- Instance extensions: on non-Windows hosts every surface extension the loader offers is enabled
  (`VK_KHR_surface`, `VK_KHR_xlib_surface`, `VK_KHR_xcb_surface`, `VK_KHR_wayland_surface`,
  `VK_KHR_android_surface`), so whatever SDL picks is there; `DeviceDesc::vk_instance_extensions` /
  `vk_instance_extension_count` add more (e.g. the list from `SDL_Vulkan_GetInstanceExtensions`).
- The queue family is chosen by graphics support on non-Windows hosts; the swap chain checks
  `vkGetPhysicalDeviceSurfaceSupportKHR` for the surface and fails cleanly (logged) when it cannot present.
- Other portability bits: the owner-thread check uses `std::thread::id`, the submission thread is named with
  `pthread_setname_np` on Linux, the pipeline cache is replaced with `std::rename` off Windows. All sk8rhi sources
  compile with Ubuntu g++ 15 (`-std=c++17 -Wall -Wextra`, `SK8RHI_D3D12=0 SK8RHI_SDL3=1`) without a warning
  (syntax-only check in WSL; nothing was linked or run on Linux).

## Testing aid: SK8_TEST_VIDEO (TEST ONLY)

`SK8_TEST_VIDEO="<seconds>:<key>=<value>;..."` (port/platform/input.cpp) changes video settings live at those times
through `sk8pc::SetVideoSetting`, as the options screens do (`fullscreen` also switches the window mode,
`window=WxH` resizes the client area). It fires from the autopress poll, so it works with or without
`--autopress`. The run above:
`35:msaa=8;43:msaa=off;51:msaa=2;59:render_size=auto;62:window=1600x900;72:aspect=21:9;80:render_scale=0.5;88:render_scale=1;90:aspect=auto;94:vsync=true;102:vsync=false;106:window=1280x720;110:msaa=4`.

## Remaining gaps

- In-game the render thread is still ~25 % slower per draw than D3D12's (render instances ~0.62 against ~0.47 ms
  in BAM at 1280x720): the remaining cost is the descriptor key build / lookup per material change and the record
  stream. A further step would be keys maintained incrementally in SetTexture / SetSampler, or per-material
  descriptor sets kept by the renderer above the RHI.
- The front end is bound by the windowed present rate of the Vulkan swap chain on Windows (~4000-4300 presents/s
  against D3D12's ~4900 at the 5000 fps ceiling); on Linux this is the window system's.
- No validation-layer run (no SDK here), no Linux run (only compiled).
- Exclusive full screen is not a mode of the game (borderless only), so it is not handled by either back end.
