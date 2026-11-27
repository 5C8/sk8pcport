# Skate 1 (sk8_na_zd, Xbox 360) -> PC platform-layer survey

Source surveyed: `<the decomp source as delivered>`
(read-only, 2026-11-17). `packages/xenonsdk` (XDK 2.0.5632 headers + libs) was excluded from
all counts and used only to identify API families. `_types/*.h` (PDB type dumps of XDK/CRT
internals, 79k lines) and `_nosource/` (bulk-build unity .cpp wrappers + PDB-only globals) are
not game code and are excluded from the counts below unless noted.

Tree size: 6932 source files outside xenonsdk (2745 in `sk8/code`, the rest in 66 packages).

Method: regex scan of every `.c/.cpp/.h/.hpp/.inl` for identifier families (scanner kept in the
session scratchpad), then targeted reads of the owning files. "Hits" = identifier occurrences
(calls + types + constants), a proxy for call sites; counts are per family, not de-duplicated
across families (e.g. `XNKID` shows in both the Winsock/XNet and the XOnline rows).

---

## 0. Headline findings

1. **There is essentially no PC code in this tree.** The only Windows-ish directories are
   `eathread/1.10.00/source/pc/` and `dirtysdk/5.4.1/core/source/dirtysock/pc/`, and both are
   the *Xbox 360 builds of the Windows module* (they call `XSetThreadProcessor`, include
   `<winsockx.h>`, hard-code 6 hardware threads). `EABase/eaplatform.h` has been cut down to
   `#error` on anything but Xenon. No package carries `EA_PLATFORM_WINDOWS` branches (8 stray
   `_WIN32` hits are in zlib/lua/bmp-loader contrib code). Everything platform-specific lives in
   `xbox2/`, `xenon/`, `xbox360/`, `*X360*`, `*xb360*` files (list in section 9).
2. **The code is written against Win32 + XTL, not against raw NT.** 435 Win32-threading hits,
   412 Win32 file-I/O hits, 116 Win32 timer hits. On Windows most of these compile as-is against
   `<windows.h>`; the XTL-only extensions (`X*` prefixed) are what must be shimmed. On
   Linux/Android they all go through a thin `platform/` layer.
3. **The hard parts, in order of size:** (a) 7.7k PowerPC/VMX intrinsic hits across 158 files
   (physics solver, audio DSP, anim decompression, image ops, ROPA cloth, VP6, colourcube);
   (b) the Xenon D3D9 renderer (`renderengine_base` xbox2 target, 747 D3D/XG hits, EDRAM
   tiling, pre-compiled Xenos microcode shaders, 159 `.psh/.vsh` HLSL sources available);
   (c) XAudio + hardware XMA decode (rwaudiocore `dac.cpp` + `deceaxma.cpp`);
   (d) big-endian asset data (584 `EndianSwap*` hits already exist as fix-up helpers; the
   loaders expect BE-on-disk and run no swap on 360, so a LE host must enable the swap paths).
4. **The whole online stack (dirtysdk/PlasmaSDK/sk8network/netdriver/massive/GameTalk/Juice)
   can be stubbed for a first boot.** `Net::Network` is constructed in `InitBoot` and
   `Idle()`d every frame, but the boot flow only *disconnects* and pushes presence; nothing
   before the main menu requires a live connection. ~2.5k hits are concentrated in 4 packages.

---

## 1. Kernel / XAPI (Xam*, XUser*, XNotify, XShow*UI, XContent, XEnumerate, launch data)

| Family | Hits | Files | Owners (hits) | Key identifiers |
|---|---|---|---|---|
| Xam*/XUser*/XNotify*/XShow*UI/XEnumerate/XOVERLAPPED/XGetLaunchData | 944 | 76 | dirtysdk 430 (netconnxenon.c 209, dirtyerrxenon.c 162), PlasmaSDK 264 (xb360session.cpp 55, telemetrymanager.cpp 37, xb360messengerinterceptor.cpp 35), sk8/net 58 (xbox2/NetUtil.cpp 28), realmemcard_xenon 55, sk8/fe 52 (SystemHud.cpp 42), sk8/juice 15, massive 14, xcore 13, trap2 11, sk8/main 6, sk8/render 6 | `XNotifyGetNext` 18, `XUserGetSigninState` 16, `XUserCheckPrivilege` 14, `XEnumerate` 13, `XOVERLAPPED` 13, `XUserGetName` 12, `XUSER_ACHIEVEMENT` 11, `XNotifyCreateListener` 9, `XGetOverlappedExtendedError` 9, `XUserGetXUID` 9, `XFlushUtilityDrive` 9, `XUserSetContext` 8, `XUserWriteAchievements` 4, `XShowSigninUI` 2, `XShowDeviceSelectorUI` 1, `XGetLaunchData(Size)`/`XSetLaunchData`/`XLaunchNewImage` (sk8appman.cpp, NetUtil.cpp RebootTitle) |

Game-side owners that matter for boot:
- `sk8/code/fe/SystemHud.cpp` -- `XenonSystemHudMonitor`: one `XNotifyCreateListener(SYSTEM|LIVE|CUSTOM)`, drains `XNotifyGetNext` for `XN_SYS_UI`, `XN_SYS_SIGNINCHANGED`, `XN_SYS_PROFILESETTINGCHANGED`, `XN_LIVE_CONNECTIONCHANGED`, gamer-card custom actions; `XUserGetSigninState/Info/Name`, `XUserReadProfileSettings`, `XShowSigninUI`. `IsCurrentUserSignedIn()` is consulted by `Sk8AppMan::StartApp` and the memcard flow.
- `sk8/code/main/sk8appman.cpp` -- `XGetLaunchDataSize/XGetLaunchData` in `StartApp` (reboot-with-invite), `XSetLaunchData` + `XLaunchNewImage` in `RebootTitle`.
- `sk8/code/net/xbox2/NetUtil.cpp` -- `Xbox2_GetUserIndex`, `XShow{PlayerReview,FriendRequest,GamerCard,MessageCompose,GameInvite,Marketplace,Achievements}UI`, `XUserCheckPrivilege` wrappers (`CanUserPlayOnline`, ...), `XNetGetEthernetLinkStatus`.
- `sk8/code/net/NetAchievements.cpp` -- `XUserWriteAchievements`, `XUSER_ACHIEVEMENT`; `sk8/code/net/xbox2/xlast/skate.spa.h` has the achievement/context IDs.
- `sk8/code/fe/localize/languagemanager.cpp` -- `XGetLanguage`/`XC_LANGUAGE_*` (6 hits) to pick the language big file.
- `sk8/code/render/xbox2graphicsman.cpp` -- `XGetVideoMode`/`XC_VIDEO_STANDARD_*` (5 hits).
- `packages/rwaudiocore/.../usermusicarbiter.cpp` -- `XNotifyCreateListener(XNOTIFY_XMP)`.

**PC replacement:** a `platform/user.h` "local user" service: one always-signed-in local
profile (name from config), `IsSignedIn()==true`, `IsSignedInToLive()==false`, privileges all
granted offline; an event queue replacing `XNotify` (initially never fires); `Show*UI` -> no-op
returning "cancelled"; `XGetLanguage` -> OS locale/config; launch data -> a small file or
command-line (`--relaunch-data`), `XLaunchNewImage` -> re-exec self. Achievements -> local JSON.

## 2. Input (XInput, keyboard, XUI)

| Family | Hits | Files | Owners | Notes |
|---|---|---|---|---|
| XInput pads | 27 | 4 | `scaffold/core/input/xenonpad.cpp` 19 (`cXenonPadDevice`: `XInputGetState`, `XInputSetState`, `XINPUT_GAMEPAD_*`), `sk8/code/input/gameinputman.cpp` 2 (button-index comments only) | 4 user indices; polled from the timer thread (`Sk8AppMan::TimerCallback -> PollHardwareForInput`). |
| XInput keyboard | 6 | 2 | `sk8/code/fe/keyboard_usb.cpp` (`XInputGetKeystroke(i, XINPUT_FLAG_KEYBOARD, ...)`) | Debug terminal only. |
| XUI | 0 | 0 | (only type names in `_types/global.h`) | Not used by the game; Apt (Flash-like) is the UI toolkit. |

**PC replacement:** `platform/gamepad.h` backed by XInput 1.4 on Windows (identical struct
layout, so `xenonpad.cpp` can be renamed to a generic `xinputpad.cpp` with a 10-line shim),
SDL2 `SDL_GameController` for Linux/Android. Keyboard via SDL/Win32 messages; map to the pad
for the FE.

## 3. Memory (physical alloc, write-combined, 128-byte ops, VirtualAlloc flags)

| Family | Hits | Files | Owners | Key identifiers |
|---|---|---|---|---|
| XPhysicalAlloc/XMemAlloc/XMemCpy*/XALLOC_* | 184 | 30 | rwcore 56 (`rwxbox2physicallycontiguousallocator.cpp` 48), animcommandsystem 51 (`XMemCpy` in animcommandsystem.cpp/batchedmemcpy.cpp/animtoolsSQT.cpp), xcore 35 (`xallocator.cpp` 22, `physicalstompallocator.h` 9), rwaudiocore 23 (`XMemCpy/XMemSet` in ibase.h, snd9process.cpp), renderengine_base 9, ppmalloc 7, sk8/juice 2, sk8/anim 1 | `XMemCpy` 61, `XALLOC_PHYSICAL_ALIGNMENT_32K` 17, `PAGE_READWRITE` 14, `XPhysicalAlloc` 11, `PAGE_WRITECOMBINE` 7, `XMemSet` 6, `XMemAlloc` 6, `MEM_LARGE_PAGES` 5, `XMemCpyStreaming` 4, `XPhysicalFree` 4, `GlobalMemoryStatus` 4, `XPhysicalProtect` 3 |
| VirtualAlloc(Ex)/HeapAlloc/MEM_* | 44 | 6 | xcore 29 (`stompallocator.h` 19, `xallocator.cpp` 10), ppmalloc 9 (EAGeneralAllocator.cpp), rwcore 6 (eaosglobal.cpp) | `VirtualAlloc` 11, `VirtualAllocEx` 3, `MEM_COMMIT` 6, `MEM_RELEASE` 5, `HeapAlloc` 5 |
| Nt*/Ke*/Ob* kernel exports | 8 | 5 | JuiceConsole 5 (`juicethreadinfonode.cpp`: `ObReferenceObjectByHandle`, `KeEnterCriticalRegion`), eathread 2 (`RtlDeleteCriticalSection`), rwcore 1 | Debug-tooling only. |

360-specific memory assumptions found:
- `xcore/dev/source/xallocator.cpp`: heap table of up to 16 heaps; `kHeapType_Default/StompDetectLite` from `VirtualAllocEx(..., MEM_LARGE_PAGES|MEM_COMMIT, PAGE_READWRITE)`; `kHeapType_Physical` heaps carved from one `XPhysicalAlloc(size, MAXULONG_PTR, 0, MEM_LARGE_PAGES|PAGE_WRITECOMBINE|PAGE_READWRITE)` sized by probing `GlobalMemoryStatus` downward in 64 KB steps, minus `kPhysicalMemoryReserve = 13 MB`; `XALLOCATOR_IS_PHYSICAL(p) = (p & 0x80000000)` and `kPhysicalAddressMask = 0x1FFFFFFF` (pointer-bit tests on the 360 address map!). Fixed sub-heaps: small-block 21 MB, container 16/5/11 MB. `kMemFlagPhysical=0x002` chooses the GPU heap per allocation.
- `rwcore/.../xbox2physicallycontiguousallocator.{h,cpp}`: RenderWare resource allocator over `XPhysicalAlloc` with `XALLOC_PHYSICAL_ALIGNMENT_*` (texture/VB/IB memory must be physically contiguous and write-combined on Xenos).
- `renderengine_base` xbox2: shader microcode and texture data copied into physical memory; `XGSetTextureHeaderEx` produces tiled/packed Xenos texture headers.
- `ppmalloc` (EA GeneralAllocator): `VirtualAlloc` core blocks; `source/xenon/eageneralallocatordebugxenon.cpp` uses `DmCaptureStackBackTrace` for callstack recording.
- `scaffold/core/memory/*`: categories + the XAllocator holder (`TheXAllocator`), no OS calls of their own.

**PC replacement:** `platform/memory.h`: `PhysicalAlloc/Free` -> `VirtualAlloc`/`mmap` (or
plain aligned malloc) with the "physical" flag kept only as a *category* (GPU-upload staging);
drop the `0x80000000` pointer test (replace with a range check against the physical arena
base/size); `XMemCpy/XMemSet/XMemCpyStreaming` -> `memcpy/memset`; `MEM_LARGE_PAGES` dropped;
`GlobalMemoryStatus` -> fixed budget (the 360 had 512 MB total; the heap table hard-codes
~53 MB of fixed sub-heaps plus "remaining" physical). Write-combine semantics are irrelevant
once GPU resources go through a real graphics API upload path.

## 4. Threading, hardware threads, TLS, timers

| Family | Hits | Files | Owners |
|---|---|---|---|
| Win32 threading (CreateThread/_beginthreadex, Events, CS, Semaphores, Sleep, Interlocked*, Tls*) | 435 | 72 | eathread 150 (`pc/eathread_pc.cpp` 29, `powerpc/eathread_atomic_powerpc.h` 27, `pc/eathread_semaphore_pc.cpp` 17, `pc/eathread_thread_pc.cpp` 17), dirtysdk 61 (`voipxenon.cpp` 22, `dirtylibwin.c` 17, `dirtynetwin.c` 13), JuiceConsole 31, job_manager 30 (`wait_on.cpp` 16), rwcore 27 (eaosglobal.cpp 18), scaffold 27 (`xbox2main.cpp` 21: `CreateWaitableTimer`/`SetWaitableTimer`/`WaitForSingleObject`), massive 17, PlasmaSDK 16 (`threadsxb360.cpp`), job_util 12, rwfilesystem 8, sk8/juice 8, csiscore 7 |
| XSetThreadProcessor / GetCurrentProcessorNumber | 10 | 8 | eathread pc (2: `% 6` hardware threads), scaffold `xbox2main.cpp` (timer thread -> HWT 5) + `profiling/impl/Xenon/counter.h`, JuiceConsole 4, sk8/juice 1 |
| PowerPC sync intrinsics (`__lwsync`, `__sync`, `__eieio`, `__lwarx/__stwcx`) | ~60 | ~10 | eathread `powerpc/eathread_atomic_powerpc.h`, `eathread_sync_powerpc.h` (included from `sk8/code/pch.h`), job_util/atomic.cpp |
| Timers (QueryPerformanceCounter/Frequency, GetTickCount, GetSystemTime/LocalTime, FILETIME, `__mftb`) | 116 | 62 | sk8/main 18, massive 13, sk8/fe 12, sk8/be 10, sk8/scene 7, dirtysdk 6, xceedzip 6, realmemcard_xenon 5, sk8/presentation 5, JuiceConsole 4, PlasmaSDK 4, rwtimer 4 (`GetTickCount` 45, `QueryPerformanceCounter` 17, `GetSystemTime` 14, `GetLocalTime` 10, `__mftb` 3) |

Hard-coded hardware-thread placement (the thing a PC port must re-map, not emulate):
- `scaffold/core/appman/xbox2main.cpp` `XBox2ExecutionMan`: timer thread on **HWT 5** (waitable timer paces the main loop at `TimerHz`), render thread (owns the D3D device via `D3DDevice_AcquireThreadOwnership`), load thread; file system thread `mnProcessor = 5` (`systemInit`).
- `sk8/code/job/jobmanager.cpp`: 3 job threads on **HWT 5 (any affinity), 1 (affinity 0), 3 (affinity 2)**.
- `sk8/code/audio/music/musicsystem.cpp`: PathLib file thread "on the audio core's processor"; rwaudiocore DAC output thread.
- `packages/rwtimer/1.00.01/source/stopwatch.cpp`: constants `49875000` Hz QPC and `3192000000` Hz CPU hard-coded (`GetFrequencies`); `inlines.h` multiplies QPC ticks by 64 for "CPU cycles".
- `sk8/code/main/sk8appman.cpp`: `rw::math::SeedRandom(__mftb())`.

**PC replacement:** eathread already has the Win32 shape; make `pc/*` truly generic
(`SetThreadAffinityMask`/`pthread_setaffinity_np` or ignore the processor index; atomics via
`<atomic>`/`_Interlocked*`; `__lwsync` -> `std::atomic_thread_fence`). Waitable timer ->
`CreateWaitableTimerEx`/`timerfd`/`std::condition_variable::wait_until`. rwtimer: read
`QueryPerformanceFrequency`/`clock_gettime` instead of the constants. `__mftb` -> `__rdtsc`/QPC.

## 5. File system, HD cache, big files

| Family | Hits | Files | Owners |
|---|---|---|---|
| Win32 file I/O | 412 | 80 | massive 158 (`SetLastError` 146 -- massive's own error plumbing, not real I/O), rwfilesystem 79 (`xenon/rwxenondriver.cpp` 44: `CreateFile`, `ReadFile`, `WriteFile`, `SetFilePointerEx`, `GetFileSizeEx`, `FILE_FLAG_NO_BUFFERING`/`SEQUENTIAL_SCAN`; `rwdirectory.cpp` 11: `FindFirstFileA/FindNextFileA`), realmemcard_xenon 67, xcore 15 (`cacheharddrive.cpp`), xceedzip 12, PlasmaSDK 11, sk8/main 10, sk8/state 9, Apt 8 |
| Utility drive / file cache | 5 | 3 | `xcore/dev/source/cacheharddrive.cpp` (`XMountUtilityDrive(bForceClear, clusterSize, fileCacheSize)`, `XFlushUtilityDrive` x9, search location `"CACHE:"`), rwfilesystem/rwasync.cpp 1 |

Layout facts: `systemInit` sets CWD and search path to `"d:"`; `HardDiskCache` copies the
~30 files listed in `sk8/code/main/hdcacheman.cpp` (big/miscload, anim.bh, missions, aipaths,
livingworld, marquee, audio .big/.ems/.mpf, DIST_* .rx2 ...) to `CACHE:` and prepends it to the
search path. `BigFileMan` mounts `data\big\render.big`, `miscboot.big`, `scene.big`,
`data\content\assettoc.big` at boot, `<language>.big` in InitApp, `miscload/anim` on load,
`miscgame/missions/aipaths` in game, `livingworld/marquee/ropa2/createacharacter` for
characters. Paths mix `\` and `/`; `rwxenondriver.cpp` has a `ReplaceSlash` helper.

**PC replacement:** `rwfilesystem` gets a `pc/rwpcdriver.cpp` (same API as the xenon driver:
CreateFile/fopen/open) registering `d:` -> game data dir and `cache:` -> a writable
cache dir (or make `HardDiskCache::MountDrive` a no-op and `IsCacheDriveAvailable()==false`
so the install step is skipped). `XFlushUtilityDrive` -> no-op. Case-insensitive path lookup is
needed on Linux/Android.

## 6. Debug / profiling / crash

| Family | Hits | Files | Owners |
|---|---|---|---|
| xbdm Dm*, OutputDebugString, DebugBreak, `debugchannel` | 231 | 55 | path 147 (`debugchannel` -- PathLib's own channel macro, not xbdm), JuiceConsole 21 (`DmGetXboxName`, `DmCaptureStackBackTrace`, `DmGetThreadInfoEx`, `DmWalkLoadedModules`, `DmCrashDump`, `DmReboot`, `DmSetTitleEx`), xcore 14, ppmalloc 8 (`DmCaptureStackBackTrace`), eaassert 7, sk8/juice 5, eathread 4 (`SetThreadName` via exception 0x406D1388), PlasmaSDK 3 |
| PIX / PMCPB / XTraceRecording | 476 | 28 | renderengine_base 369 (**mostly `PIXELFORMAT_*` enum false-positives**; real PIX use: `PIXBeginNamedEvent/PIXEndNamedEvent` 5+5 in `rwgdevice.cpp`, `rwgpfxrendertarget.cpp`, `shadowmap_csm.cpp`), scaffold 26 (`profiling/impl/Xenon/Counter.cpp`: `PMCInstallSetup`, `PMCGetCounter*`, `PMCSource*`; `trace.cpp`: `XTraceStartRecording/StopRecording`), sk8/render 39, sk8/code/pch.h includes `<pmcpbsetup.h>`, `<tracerecording.h>` |
| SEH / RaiseException / UnhandledExceptionFilter | 15 | 9 | JuiceConsole 6 (`juiceexceptionxenon.cpp`), eathread 4, sk8/juice 4, ppmalloc 1 |

**PC replacement:** all optional for boot. `Dm*` -> stubs returning `XBDM_NOERR` or compile
out JuiceConsole's thread/exception reporters; PIX events -> `D3DPERF_*`/RenderDoc markers or
no-ops; PMC counters -> no-op; `SetThreadName` -> `SetThreadDescription`/`pthread_setname_np`;
callstacks -> `CaptureStackBackTrace`/`backtrace()`.

## 7. Audio

| Family | Hits | Files | Owners | Notes |
|---|---|---|---|---|
| XAudio (XAudioInitialize, XAudioCreateSourceVoice, XAudioSourceVoice_*, XAudioCreateEvent/WaitForSingleObject, XAUDIOENGINEINIT) | 33 | 6 | **rwaudiocore 30** (`plugins/dac.cpp` 26 + `dac.h` 4), PlasmaSDK telemetrymanager 2, sk8/audio/audiocore.cpp 1 (`XAudioSetDebugPrintLevel`) | `Dac` plug-in: one float **6-channel (5.1) 48 kHz** source voice, `XENON_NUM_XAUDIO_PACKETS` packet ring, own output thread (`XenonThread`) woken by XAudio events, `XAUDIOSOURCEFLAGS_NOPITCH`. The mixer itself (`dacprocess.cpp`) is platform-neutral. |
| XMA hardware decoder (XMACreateContext, XMAInitializeContext, XMAEnable/DisableContext, XMASetInputBuffer*, XMAGetOutputBuffer*) | 79 | 10 | **rwaudiocore 72** (`decoders/deceaxma.cpp` 62, `eaxmafileformat.h` 7); massive 5 + sk8 2 are false positives (`XMALLOC`, `XMA_` macros) | `EaXmaDec` ('EXm0'): pool of hardware XMA contexts fed EA-XMA blocks; also has a 379-hit VMX inner loop. The other decoders are software: XAS/XAS1 ADPCM (`decxas*.cpp`, used by `sk8sampleplayerfactory.cpp`), EA Layer3 / MP3 (`declayer3*.cpp`, `ealayer30/31`), PCM16 BE/LE. Which assets are XMA vs XAS is a data question; sndplayer1 registers both. |
| XHV voice chat | 28 | 2 | dirtysdk `voip/xenon/voipxenon.cpp` only (`XHVCreateEngine`, `IXHVEngine`); referenced from PlasmaSDK gamemanager | Not used before the main menu; `sk8/code/audio/microphone.cpp` has no XHV calls. |
| XMP user music | 9 | 5 | sk8/audio: `audiosystem.cpp` (`XMPOverrideBackgroundMusic`/`XMPRestoreBackgroundMusic`), `sk8speechsystem.cpp` 3, `music/musicsystem.cpp` 1; rwaudiocore `usermusicarbiter.cpp` 2 (`XMPTitleHasPlaybackControl`, XMP notify listener) | Guide-music ducking only. |
| X3DAudio / XACT / xcompress | 0 | 0 | -- | Not used. |

Package roles: **rwaudiocore** (3.02.00) is the whole audio engine and the only XAudio/XMA
user (plus `snd9`/AEMS sample system under `source/9`). **Nicotine** (dynamic mixer),
**GrainPlayer** (AudBoard granular player), **spch** (speech bank/rule system), **path**
(PathLib music pathfinder) are platform-neutral consumers of rwaudiocore and use no XDK APIs
(PathLib only has its `debugchannel` macro).

**PC replacement:** replace `Dac::XenonThread`'s XAudio voice with a platform output sink
(XAudio2 `IXAudio2SourceVoice` float 48 kHz on Windows; `AAudio`/OpenSL on Android; ALSA/PulseAudio or SDL audio on Linux) -- the packet-ring design maps 1:1 onto XAudio2's
`SubmitSourceBuffer` + `OnBufferEnd`. Downmix 5.1 -> stereo in the DAC when the device lacks
6 channels. XMA: either (a) a software XMA2 decoder (FFmpeg's `xma2` decoder, or a port of
`libxma`/Xenia's) behind the same `EaXmaDec` request interface, or (b) a content pipeline step
re-encoding EA-XMA streams to XAS/EALayer3 (both already decode in software here). XHV -> stub
(`VoipStartup` returns failure). XMP -> no-op (always "title has control").

## 8. Video / GPU

| Family | Hits | Files | Owners | Key identifiers |
|---|---|---|---|---|
| Xenon D3D9 / XGraphics / FXL | 747 | 58 | **renderengine_base 639** (`core/target/xbox2/native/rwgdevice.cpp` 149, `rwgtexture.cpp` 99, `rwgstates.cpp` 54, `rwgpixelbuffer.cpp` 49, `helpers/target/xbox2/rwgtexturehelper.cpp` 48, `include/xbox2/renderengine/stateparams.h` 39), sk8/render 81 (`xbox2graphicsman.cpp`, `rpostfx/*`, `imageoperateman.cpp`, `shadowmap_csm.cpp`, `screenshot.cpp`), lionrec 8, scaffold 6, sk8/net 4 (D3DX texture decode of ads), imageoperate_base 2, receffects 2, rwarena_base 2 | `D3DDevice` 85, `D3DDevice_SetRenderState_*`/`SetSamplerState_*` (Xenon C-style device API, ~80 distinct), `D3DDevice_Begin/EndVertexShaderConstantF1`, `D3DDevice_AcquireThreadOwnership`, `Direct3DCreate9`+`CreateDevice`, `XGGetTextureDesc` 11, `XGSetTextureHeaderEx`, `XGMicrocodeGetConstantTable`, `XGGetMicrocodeShaderParts` (`rwgprogrambuffer.cpp`), `D3DXCompileShader(vs_3_0/ps_3_0)` (`rwgprogrambufferhelper.cpp`, runtime HLSL compile), `GPU_EDRAM_TILES`/`XGNextMultiple` (predicated tiling), `Xbox2ResolveTo` (EDRAM resolve present), `SetGammaRamp` |
| XGetVideoMode / XVIDEO_MODE | 13 | 4 | sk8/render `xbox2graphicsman.cpp` 6 (1280x720 widescreen else 960x720; NTSC/NTSC-J/PAL60 gamma ramps), renderengine `rwgdevice.cpp` 3, PlasmaSDK telemetry 4 | |
| VP6 Xenon decode | 9 + 329 VMX | 7 | `vp6/2.01.00/source/decode/xenon/` (`criticalpath.c`, `DSystemDependant.c`, `uoptsystemdependant.c`, `xenonfilter/idct/reconstruct.inl`) | The `decode/cmn/*.c` is the generic C decoder; the xenon dir is the VMX fast path selected at build time. `rwmovie/.../videodecoder_vp6.cpp` prefetches with `__dcbt` and asserts a job scheduler ("VP6 decoding on XENON needs a job scheduler"). |
| rwmovie | 92 endian hits | -- | `rwmovie/2.03.00-skate` (movielib player/decoder/renderer, vp6 + snd9 decoders, avi/flv/eachunk utils) | No D3D in rwmovie itself; the FE plays movies through Apt (`TheAptIntegration::getAptMovieInt()->Init(...)`, `fe_movieplayer.cpp`). Intro movies are `*_<lang>_ntsc`. |

Shaders: `sk8/code/render/shaders/Source/xbox2/` holds **100 `.psh` + 59 `.vsh` + 33 `.h`
HLSL sources** (plus 2 `.hlsl` in `rpostfx/shaders/xbox360`), so shader source is available;
the runtime, however, consumes pre-compiled Xenos microcode from the arenas (`ProgramBuffer`
"always holds microcode") and rebuilds constant tables via `XGMicrocodeGetConstantTable`.

**PC replacement:** a new `renderengine_base/source/core/target/pc/` implementing the
`renderengine::Device/Texture/VertexBuffer/IndexBuffer/ProgramBuffer/PixelBuffer/States`
interfaces (the `include/cmn` headers define the platform-neutral API; `include/xbox2` is the
target layer) on D3D11 (Windows first) and later Vulkan/GLES. Compile the `.psh/.vsh` offline to
DXBC/SPIR-V and have the asset pipeline replace the microcode blobs (the arena fix-up callbacks
in `rwgprogrambuffer.cpp` show where the blob is resolved). Textures: untile/unswizzle Xenos
layouts and endian-swap at load (`rwgtexture.cpp` `EndianSwapFixup` is a no-op on 360 and must
do work on PC; `pixelformat.h` maps `PIXELFORMAT_*` -> `D3DFORMAT`). EDRAM
tiling/resolve collapses to ordinary render targets + present. `xbox2graphicsman.cpp` gamma ramps
-> a post-process LUT or dropped.

## 9. Storage / saves

| Family | Hits | Files | Owners |
|---|---|---|---|
| XContent* / XCONTENT_* / device selector / XSaveGame | 66 | 7 | **realmemcard_xenon 63** (`source/lib/xenon_util.cpp` 58: `XShowDeviceSelectorUI`, `XContentGetDeviceData/State`, `XContentCreate` on root `"rmcsave:"`, `XContentGetCreator`, `XContentClose`, `XContentSetThumbnail`, `XContentCreateEnumerator`+`XEnumerate`, `XContentDelete/Flush`, then plain `CreateFileA("rmcsave:\\<name>")`), PlasmaSDK telemetry 3 |

Layering: `realmemcard_core` (1.00.03, platform-neutral task/message framework) <-
`realmemcard_xenon` (5.00.02) <- `sk8/code/be/beMemoryCard` (`XenonMemcardManager.cpp`,
`memcardmanager.hpp`, `datakey/signkeyx360.cpp` -- empty PDB-only stub) <-
`sk8/code/main/flow/States/memcard/*` (19 flow states; `StateMemcardXenon.cpp` gates every
operation on "a player is signed in"). The boot flow (`StateBootFlow::Splash4State ->
MemcardBootFlow`) runs the memcard boot check and **continues with no device on failure**
(`mMemcardContinueWithNoDevice`), so saves can be stubbed to "no device" for a first boot.

**PC replacement:** a `realmemcard_pc` implementing `XenonUtil`'s dozen functions over a
`saves/<profile>/<name>` directory (packages = folders, thumbnail = png side file),
device selector -> always device 1.

## 10. Network / online

| Family | Hits | Files | Owners |
|---|---|---|---|
| Winsock + XNet (`socket`, `WSA*`, `XNetStartup`, `XNKID/XNADDR/XNKEY`, `XNetGetTitleXnAddr`, `XNetQos*`, `IPPROTO_VDP`) | 763 | 91 | dirtysdk 261 (`pc/dirtynetwin.c` 123 -- the Winsock socket layer; `xenon/netconnxenon.c` 52; `xenon/protopingxenon.c` 20), PlasmaSDK 181 (`lantheaterinterceptor.cpp` 22, `theaterservice.cpp` 18, `address.cpp`), trap2 84 (`xenon/rwhostsockets.cpp` 78), sk8/juice 82 (`juicexnet.cpp` 80), massive 67 (`MassiveSocketX360.cpp` 49), Apt 35 (false positives: Mersenne-twister `SO_RAND_*`), sk8/net 15, netdriver 9, GameTalk 7 |
| XOnline / Live (XUserGetSigninState, XOnlineGetServiceInfo, XTitleServerCreateEnumerator/XLSP, XSession*, XFriends*, XPresence, XUserSetContext, XStorage) | 756 | 72 | dirtysdk 369 (`dirtyerrxenon.c` 162 error-code table, `netconnxenon.c` 161, `dirtylspxenon.c`, `voipxenon.cpp` 16), PlasmaSDK 283 (`gamemanager/xb360session.cpp` 53: `XSessionCreate/Join/Start/ArbitrationRegister/SearchByID`, `xb360messengerinterceptor.cpp` 33: `XFriendsCreateEnumerator`, `XONLINE_FRIEND`; `address.cpp` 16; `xb360connection.cpp`), sk8/net 60 (`xbox2/NetUtil.cpp` 32, `xbox2/NetPresence.cpp`), sk8/fe 25, massive 10, sk8/be 5, realmemcard_xenon 2, sk8network 2 |
| XConfig | 32 | 5 | PlasmaSDK telemetry 12, dirtysdk netconnxenon 9, sk8/fe languagemanager 6, sk8/render 5 |

Packages and what they are:
- **dirtysdk 5.4.1** (EA DirtySock): platform dirs `dirtysock/pc` (Winsock layer, 360 flavour), `dirtysock/xenon` (NetConn = sign-in/XNet/LSP/friends glue), `dirtysock/xbox` (`dirtyaddrxbox.c`, `dirtylsp.h`), `proto/xenon/protopingxenon.c`, `voip/xenon|xbox`. Generic: comm/crypt/proto(http/ssl/aries/tunnel/upnp)/game/util/misc(telemetry).
- **PlasmaSDK 3.5.0.0** (EA "Fesl"/Blaze predecessor): 355 files; 360-specific: `threadsxb360.cpp`, `xb360util.cpp`, `connection/xb360connection*.cpp`, `gamemanager/xb360session*.cpp`, `xb360demangler.cpp`, `xb360messengerinterceptor.cpp`, `xb360profanityfilterinterceptor.cpp`, `telemetrymanager.cpp` (XConfig/XGetVideoMode/XUser telemetry), `include/fesl/xboxtypes.h`. Bundles its own EASTL copy.
- **sk8network** (19 files): serialization/messages/attributes, no XDK calls (2 `XUID` type hits).
- **netdriver** (5 files): `DirtysockConnection` -- the `remote:` file device to a host PC over DirtySock (dev tooling; `net.cpp` creates it only when a host dir is configured).
- **GameTalk 1.8.0**: EA live-tuning channel over DirtySock TCP (`EasyTCP.cpp`); consumers: `livingworld`, `audio/emittersystem`, `skater_attribsys`, `consolevarman.h`, Nicotine `NFSLiveLink`. Dev-only.
- **massive 3.3.0.17** (Massive in-game ads): `MassivePlatformX360.cpp`, `MassiveSocketX360.cpp`, `MassiveThreadX360.cpp`, `MassiveCriticalSectionX360.cpp`, `MassiveDNSX360Secure.cpp`; game side `sk8/code/net/NetMassive.cpp` (disabled by `data\NoAds.txt` or cvar `kbMassiveEnable`).
- **JuiceConsole 1.7.6a + sk8/code/juice**: EA's remote debugging/scripting console; `juicexnet.cpp` opens a TCP socket (`XNetStartup`+`WSAStartup`) in `InitBootDebug` (`SkateJuiceExtension::InitJuice`), retries, then continues when unconnected.
- **trap2**: EA test-automation API over host sockets (`Tests::PerformTests` parses `-test` args); dev-only.
- **sk8/code/net**: `Net::Network` (net.cpp: `OnlineInit`, `Fesl::Allocator::Init`, `XNetStartup(XNET_STARTUP_BYPASS_SECURITY)`, `NetConnStartup`, HTTP file device, Plasma title params/hub; `Idle()` pumps Plasma + Massive), `Impl/NetOfflineNetwork.cpp` / `NetDevNetwork.cpp` / `NetOnlineNetwork.cpp` (game-session transports), `xbox2/NetPresence.cpp`, `xbox2/NetUtil.cpp`, achievements/ranking/blobs/http-file/play-now/progression/uploadable transactions.
- **sk8/code/fe/online** (common + `xbox2/messengermanager.cpp`), **sk8/code/be/be_online.cpp**: UI/back-end over the above.

**Can networking be stubbed for a first boot? Yes.** Boot-time entry points that must exist:
1. `Net::Network::Network()` / `Instance()` (InitBoot) -> make `OnlineInit`, `XNetStartup`, `NetConnStartup`, `Fesl::*` hub creation no-ops or compile a `NetOfflineNetwork`-only build; keep `HttpFileDevice` registration optional.
2. `Net::Network::Idle()` (every `PreUpdate`) -> no-op; `mMassive.Update()` -> gated off (`NoAds.txt` already does this).
3. `Net::PushPresence(...)` / `PostEvent(InputEvent_Disconnect())` (StateBootFlow::OnEnterState) -> no-ops returning a dummy handle.
4. `Net::IsNetworkCableConnected()`, `Xbox2_GetUserIndex()`, `CanUser*()`, `IsUserGuest()` (NetUtil.cpp) -> constants.
5. `XenonSystemHudMonitor::IsCurrentUserSignedIn()` -> true (local profile).
6. `SkateJuiceExtension::InitJuice` -> return immediately (it already tolerates no server).
7. `Tests::PerformTests` -> return 0.
8. `Massive::Massive()` -> disabled.
Everything else in dirtysdk/PlasmaSDK/sk8network can be excluded from the first build
(~2.6k hits across ~450 files disappear). Later, a real PC online layer would compile
dirtysdk's generic code with a true Winsock/BSD `dirtynetwin.c`/`dirtynetunix.c` and a
`netconnpc.c` replacing `netconnxenon.c`'s sign-in/LSP, and PlasmaSDK with
`connection/pcconnection.cpp` replacing `xb360connection.cpp` (both are the standard EA
layering, so upstream PC versions existed historically, but none are in this tree).

## 11. CPU ISA: PowerPC/VMX intrinsics and endianness

| Family | Hits | Files | Owners (hits) |
|---|---|---|---|
| VMX128 / PPC intrinsics (`__vector4` 2716, `__vmaddfp` 754, `__vmulfp` 536, `__vspltw` 463, `__vperm` 368, `__dcbt` 340, `XMVECTOR` 316, `__vsel` 227, `__lvlx/__lvrx/__stvlx/__stvrx` ~200, `__lwsync` 43, `__fsel` 42 ...) | 7720 | 158 | rwphysics_base 2005 (`solver/host/xbox2/rwphorus.cpp` 374, `rwpjointjacobian.cpp` 274; `rigidbody/host/xbox2`), rwaudiocore 1027 (`deceaxma.cpp` 379, DSP plug-ins), animcommandsystem 745 (`include/animcmd/vectorutilities_xenon.h` 337, `source/animlib/xbox360`), imageoperate_base 721 (`dxtcompress/dxtcommon.cpp` 443, `blend/blend.cpp` 257), sk8/ropa 646 (`ConstraintsSets.cpp` 541), scaffold 566 (`core/math/Trig.cpp` 560), colourcube 477 (`fastblend.h` 403), sk8/anim 462 (`animcmd/extractpacked.cpp` 408), vp6 329, sk8/render 264 (skinning), rwmath 260, sk8/net 50, sk8/physics/skeleton, sk8/livingworld, sk8/util, sk8/presentation/cac |
| Platform macros (`_XBOX`, `_M_PPC`, `EA_PLATFORM_XENON`, `RWMATH_VPU_*`) | 448 | 67 | rwmath 359 (`vpu/detail/xbox2/vector_intrinsic_operation_macros.h` 229 -- the VMX back end of rw::math), EABase 39, xceedzip 19, csiscore 6 |
| Endian helpers (`EndianSwap` 132, `EA::Endian` 119, `ToBigEndian` 77, `EndianSwapUnfix/Fixup` 46+46, `RWENDIANSWAP*`) | 584 | 130 | renderengine_base 110 (`device.h`, `states.h`, `rwgdevicecommon.cpp`), rwmovie 92 (`aviutils.cpp` 50), sk8/ropa 76 (`Effect.cpp` 75), rwcore 60 (`endianswap.h` 42), imageoperate_base 43, rwmath 26, rwphysics_base 26, GameTalk 25, Localizer 25, eacore_locale 20, rwaudiocore 15, rwbigfile 13 |

Scalar fallbacks: `rwmath` ships `fpu/`, `vpl/`, `vpu/` back ends but **every `detail/`
sub-dir is `xbox2` only** (the generic fpu files are absent). `rwphysics_base` solver and
rigid-body have only `host/xbox2`. `animcommandsystem` has `animlib/cmn` + `animlib/xbox360`
and a `vectorutilities_xenon.h` (no generic twin). `vp6` has `decode/cmn` (portable C) plus the
xenon fast path. `colourcube/fastblend.h`, `imageoperate_base` DXT/blend, `scaffold/Trig.cpp`,
`sk8/ropa`, `sk8/anim/extractpacked.cpp`, `sk8/render/skinning` are VMX-only.

**PC replacement:** a `platform/simd/vmx128.h` compatibility header that maps `__vector4` and
the ~80 distinct `__v*`/`__lv*`/`__stv*` intrinsics onto SSE2/SSE4.1 (and NEON on Android);
`__dcbt/__dcbz/__dcbf` -> `_mm_prefetch`/no-op; `__fsel` -> ternary; `__lwsync/__sync` ->
fences; `XMVECTOR` -> DirectXMath. rw::math gets a generic `fpu` detail (or an SSE `vpu`).
Endianness: the loaders already carry `EndianSwapFixup`/`ToBigEndian` paths that are no-ops on
360 (e.g. `Texture::EndianSwapFixup`); on PC either enable them for BE-on-disk arenas, or
(better long term) byte-swap assets offline and keep the runtime little-endian. Bitfield
order differs (PDB types in `_types/*.h` are MSB-first); packed render-state structs
(`stateparams.h`, `D3DFORMAT` field packing in `rwgtexture.cpp` 657-668) need explicit
shift/mask code.

## 12. Per-package platform status

| Package | Files | 360-specific code | PC path in tree? | Boot-critical? | Plan |
|---|---|---|---|---|---|
| scaffold | 95 | `core/appman/xbox2main.cpp` (entry point, ExecutionMan), `core/input/xenonpad.*`, `profiling/impl/Xenon/*`, `core/math/Trig.cpp` (VMX) | no | yes | new `pcmain.cpp` + `pcpad.cpp`; profiling stubs; scalar/SSE Trig |
| xcore | 54 | `xallocator.cpp` (XPhysicalAlloc, VirtualAllocEx, GlobalMemoryStatus), `physical*allocator.h`, `stompallocator.h`, `cacheharddrive.cpp` (utility drive) | no | yes | memory shim; cache no-op |
| eathread 1.10.00 | 33 | `source/pc/*` (Win32 shape but `XSetThreadProcessor % 6`), `powerpc/*atomic/sync*` | partial (Win32) | yes | fix affinity, add x86 atomics; Linux pthread port |
| ppmalloc 1.11.03 | 25 | `source/xenon/eageneralallocatordebugxenon.cpp` (Dm stack trace), VirtualAlloc in GeneralAllocator | no | yes | trivial |
| coreallocator | 2 | none | n/a | yes | as-is |
| job_manager / job_util | 48 | processor indices via eathread; `__lwsync` in atomic.cpp; `dma.h` (SPU stub) | no | yes | as-is once eathread is fixed |
| rwcore 1.01.00 | 108 | `include/xbox2/*`, `source/.../host/xbox2/*` (CRT debug heap, critical section), `rwxbox2physicallycontiguousallocator.cpp` | no | yes | `host/pc` twins (mostly CRT calls) |
| rwfilesystem 1.04 | 38 | `source/xenon/rwxenondriver.cpp` (Win32 file API, `d:`/`cache:` drivers) | no | yes | `pc/rwpcdriver.cpp` |
| rwtimer | 3 | hard-coded 49.875 MHz / 3.192 GHz | no | yes | query real frequency |
| rwstdc | 24 | `source/host/xenon/rwmemcpy.cpp` | no | yes | memcpy |
| rwmath 1.04 | 154 | all `detail/xbox2` (VMX128) | no | yes | SSE/scalar detail |
| rwphysics_base 5.01 | 138 | `solver/host/xbox2`, `rigidbody/host/xbox2`, `xenonconstants.h`, VMX | no | yes (gameplay; FE boot without sim is possible) | SIMD shim first, scalar port later |
| renderengine_base 1.01.04 | 87 | `include/xbox2/*`, `source/*/target/xbox2/*` (whole device layer) | no | yes | new `target/pc` (D3D11) |
| rwarena_base | 34 | `include/xbox2` (targarena types) | no | yes | little-endian arena load + swap |
| animcommandsystem | 46 | `animlib/xbox360`, `vectorutilities_xenon.h`, `XMemCpy` | no | yes (FE skater) | SIMD shim |
| imageoperate_base 5.01 | 203 | VMX in dxtcompress/blend/convert; `PIXELFORMAT` tables in renderengine adapter | no | yes (texture conversion at load) | SIMD shim |
| colourcube | 6 | `fastblend.h` VMX | no | no (post-fx) | SIMD shim / disable |
| vp6 2.01 | 76 | `decode/xenon/*` | portable `decode/cmn` | no (intro movies skippable) | build cmn path |
| rwmovie 2.03 | 126 | `__dcbt`, job-scheduler assert, endian | no | no | trivial |
| rwaudiocore 3.02 | 539 | `plugins/dac.cpp` (XAudio), `decoders/deceaxma.cpp` (XMA hw), VMX DSP, `usermusicarbiter.cpp` (XMP) | no | partial (`AudioCore::InitializeAudioCore` runs in InitApp; can run with a null DAC) | XAudio2/SDL sink; software XMA or re-encode |
| Nicotine, GrainPlayer, spch, path | 18/2/18/22 | none (path: `debugchannel` macro) | n/a | yes | as-is |
| realmemcard_core | 40 | none | n/a | yes | as-is |
| realmemcard_xenon 5.00.02 | 47 | all (`xenon_util.cpp`, `task_xenon_runnabletask.cpp`, `xenon_message_filter.cpp`) | no | stubbable ("no device") | `realmemcard_pc` |
| dirtysdk 5.4.1 | 71 | `dirtysock/xenon|xbox`, `dirtysock/pc` (360 flavour), `proto/xenon`, `voip/*` | partial (Winsock layer) | no | exclude; later real PC port |
| PlasmaSDK 3.5 | 355 | `*xb360*` files, `telemetrymanager.cpp`, `threadsxb360.cpp` | no | no | exclude |
| sk8network, netdriver, GameTalk, massive, trap2, JuiceConsole | 19/5/8/93/16/80 | massive `*X360.cpp`, JuiceConsole `juiceexceptionxenon.cpp`, trap2 `xenon/*` | no | no | exclude/stub |
| Apt 2.03 (Flash UI) | 151 | none found (AptRand `SO_*` are RNG constants) | n/a | yes | as-is (rendering goes through sk8/fe/apt -> renderengine) |
| ICE 2.95, Lion, lionrec, pegasus, assman, attribsys, challenge, dataman, eventsys, materialman, receffects, csiscore, Localizer, eacore_locale, lua, xceedzip, EASTL, EABase, eaassert, endian, tga, unit, scope | -- | none or trivial (`_MSC_VER` guards; EABase cut to Xenon-only; lionrec uses renderengine types) | n/a | mostly yes | restore EABase platform detection; as-is |
| sk8/code | 2745 | `render/xbox2graphicsman.*`, `render/shaders/Source/xbox2`, `render/rpostfx/shaders/xbox360`, `fe/SystemHud.cpp`, `fe/keyboard_usb.cpp`, `fe/online/xbox2`, `net/xbox2`, `be/beMemoryCard/.../Xenon*`, `main/flow/States/memcard/StateMemcardXenon.cpp`, VMX in ropa/anim/render/skinning/physics/skeleton, `pch.h` (`<xtl.h>`, `<pmcpbsetup.h>`, `<tracerecording.h>`, `<xmadecoder.h>`) | no | -- | platform headers behind `platform/` |

## 13. Boot sequence (what must work to reach the title screen)

Entry: `packages/scaffold/dev/scaffold/core/appman/xbox2main.cpp`
```
main(ac, av)
  systemInit():  xcore::UseDefaultPrintManager; XAllocator::SetAsDefaultAllocator;
                 rw::core::debug::Manager; rw::core::filesys::Manager (6 search locations,
                 fs thread on HWT5, CWD/search path "d:")
  XBox2ExecutionMan ex;  AppMan::GetAppMan()->Run(&ex, ac, av)
    ex.Init(TimerHz): CreateWaitableTimer, start load thread + timer thread (HWT5)
    AppMan::Init -> Sk8AppMan::Init -> InitBoot(argc, argv)          [sk8appman.cpp]
    ex.InitRenderThread(): hands D3D device to render thread running AppMan::RenderLoop
    main loop: ex.Update(); module->PreUpdate/Update; ex.Wait() (woken by timer thread)
```
`Sk8AppMan::InitBoot` (order matters; each is a singleton the later ones use):
1. EAThread assert hook, xcore assert callback
2. `TheFileLoader` (xcore::FileLoader)
3. `TheEventManager.InitEventSystem()`
4. `SimThreadMsgMan`, `PresThreadMsgMan`
5. **`TheNetwork::Instance()`** -- `Net::Network` ctor: OnlineInit, Plasma allocator, Juice-Plasma, XNetStartup, NetConnStartup, HTTP file device, Plasma hub (**stub target**)
6. `BigFileMan` + `MountBigFileGroup(kMount_Group_Boot)` (render.big, miscboot.big, scene.big, assettoc.big)
7. `ArenaSystem::InitInstance()`
8. `TheGameAssetManager`, `TheProcessTextureManager`, `TheLooseTextureManager`, `TheTexturePackManager`
9. `TheAttribSys.LoadAttributeSystemVault("data\db/skater.vlt")`, `InitAttributeSystemSupport`; `TheGlobalAttributeCollection`
10. `EA::Jobs::SetAllocator`; `TheJobManager.Init()` (3 job threads, HWT 5/1/3)
11. **`Render::GraphicsManCreate(params)` + `GfxMan->Init()`** -> `XBox2GraphicsMan`: `XGetVideoMode`, `renderengine::Device` create (Direct3DCreate9/CreateDevice, EDRAM setup), gamma ramp
12. **`Input::InputManager.Init()`** -> `cPadDevice::Construct` (4 `cXenonPadDevice`), input maps from `data\state`
13. `FE::LanguageManager::Initialize()` (`XGetLanguage`)
14. `SplashMan`, `HDCacheMan`
15. `InitBootDebug(argc, argv)`: `PrintChannelMan` + channels, `TheCVarMan` + `data\startup.ini`, **`SkateJuiceExtension::InitJuice`** (TCP connect attempt, tolerates failure), **`Tests::PerformTests`** (trap2), Juice messaging + sim/pres/FE Juice managers
16. `SetNextModule(new InstallModule())`

Module chain (`sk8/code/main/modules`): **InstallModule** (`HDCacheMan::MountDrive` ->
`XMountUtilityDrive`; `Install()`; waits for pre-install; renders splash) -> **AppInitModule**
(`Load()` = `Sk8AppMan::InitApp()`; `Update` pumps FE until `AreTemplatesRegistered`,
`LoadCoreComponents`, HUD ready and 4 s elapsed, then `StartApp()`) -> **BootFlowModule**
(renders FE + splash until the first movie plays) -> GameModule/GameLoad/DebugFE.

`Sk8AppMan::InitApp` (AppInitModule::Load): `SeedRandom(__mftb())`; `FontManager.LoadAll`;
**`EA::Memcard::MemcardManager::Init()`**; `Flow::Manager`; **`AudioCore.InitializeAudioCore()`**
(XAudio DAC start); `DataSysMan`; asset TOCs; `TrickDatabase`; `RenderMan`; `SchemaManager`;
mount `<language>.big` + `LoadLanguage`; `SplashMan.ShowLoad`; `BE::BackEndManager::Init()`
(17 back ends incl. `OnlineBackEnd`, `ProfileBackEnd`); `ProgressionManager`;
`BackEndStateManager.Initialize`; `LivingWorldRecipeManager`; pre-game textures; AI path/skater
managers; `SceneManager.Init`; `SubtitleManager`; `DebugOverlay`; `LoadingMan`;
**`FrontEndManager.Initialize()`** (Apt); `SpeechSystem`, `MusicSystem.Initialize`,
`AudioAssetManager`, `AudioSystem.Initialize`, `MicrophoneMan`.

`Sk8AppMan::StartApp`: `kbDebugFE` -> `StateMessage_EnterDebugFE`; else reads launch data
(`XGetLaunchDataSize/XGetLaunchData`), checks `XenonSystemHudMonitor::IsCurrentUserSignedIn`,
sends `StateMessage_EnterBootFlow(showSplash)`.

`StateBootFlow` (`main/flow/States/StateBootFlow.cpp`): `OnEnterState` posts
`Net::InputEvent_Disconnect` + `Net::PushPresence("stateBootFlow")`; `LoadBootFlow` ->
`SetupState` (pushes `eSk8HUDState_Idle`) -> [`SplashLegal` (ESRB, demo only) ->]
`Splash1State` (EA intro movie, HD only) -> `Splash2State` (skate intro movie) ->
`Splash4State` (timed splash / press start; starts loading GameModule in the background;
runs **`MemcardBootFlow`** sub-state, which tolerates "no device") -> `MainFEState` sends
`StateMessage_EnterMainFE` -> **main menu**.

Minimal set for a first PC boot to the title screen (press-start / main menu):
memory shim, eathread/x86, rwfilesystem PC driver, renderengine PC target (even a stub device
that accepts all calls renders black), Apt FE (platform-neutral), input (XInput), timers, a null
audio DAC (or XAudio2), stubbed `Net::Network`/Juice/trap2/Massive, local-user stubs for
`XenonSystemHudMonitor`/`NetUtil`, memcard "no device", VMX shim for whatever the FE touches
at load (imageoperate texture conversion, animcommandsystem for the menu skater, rwmath
everywhere), endian handling for arena/big-file loading.

## 14. Proposed platform-layer module list

| Module | Replaces | First-boot scope |
|---|---|---|
| `platform/entry` (pcmain.cpp, PcExecutionMan) | `scaffold xbox2main.cpp` | full |
| `platform/memory` | XPhysicalAlloc/XMemAlloc/VirtualAllocEx flags, GlobalMemoryStatus | full |
| `platform/thread` (eathread pc/posix fix-ups, affinity map, atomics, fences) | eathread pc + powerpc headers, `XSetThreadProcessor` | full |
| `platform/time` | QPC constants in rwtimer, `__mftb`, GetTickCount/GetSystemTime (Linux) | full |
| `platform/fs` (`rwpcdriver.cpp`, path case folding, `cache:` no-op) | rwxenondriver, cacheharddrive | full |
| `platform/simd/vmx128.h` (+ rwmath SSE detail) | 7.7k intrinsic hits | as much as the FE needs, then physics |
| `platform/endian` (enable fix-up paths or offline swap tool) | BE-on-disk arenas/bigfiles | full |
| `platform/gfx` (renderengine `target/pc`, D3D11; shader recompile pipeline) | renderengine xbox2 target, xbox2graphicsman | stub -> real |
| `platform/input` (XInput 1.4 / SDL) | xenonpad, keyboard_usb | full |
| `platform/audio` (XAudio2/SDL sink in Dac; XMA software decoder or re-encode) | dac.cpp XAudio, deceaxma.cpp, XMP, XHV | null DAC -> real |
| `platform/user` (local profile, notify queue, Show*UI no-ops, achievements file) | Xam/XUser/XNotify/XShow*UI, launch data | full |
| `platform/save` (`realmemcard_pc`) | realmemcard_xenon | "no device" -> real |
| `platform/net` (stub Network/Juice/Massive/trap2; later dirtysdk+Plasma PC) | dirtysdk xenon, PlasmaSDK xb360, juicexnet, massive X360 | stub |
| `platform/debug` (Dm*, PIX, PMC, SetThreadName, stack trace) | xbdm, pix, pmcpb, tracerecording | no-ops |
