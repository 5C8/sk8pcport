# Skate 1 (sk8_na_zd) render survey — planning a native PC renderer

Source root surveyed: `<the decomp source as delivered>`
(decompiled/rewritten Xbox 360 C++). Read-only survey; counts are grep results on
`.cpp/.h/.hpp/.inl` with `packages/xenonsdk`, `_types` and `_nosource` excluded unless stated.

---

## 1. Architecture: where the game talks to the GPU

### Layer stack (top to bottom)

| Layer | Namespace / package | Role |
|---|---|---|
| Game frame | `Sk8::Render::RenderMan` (`sk8/code/render/renderman.cpp`, 1304 l.) | Frame orchestration: camera, lighting, CSM shadows, scene cull/sort, instances, particles, PostFX, FE, debug. |
| Game device wrapper | `Sk8::Render::XBox2GraphicsMan` (`sk8/code/render/xbox2graphicsman.cpp`, 3388 l.) | Device params (720p/480/PAL, 960x720 non-widescreen), Begin/EndFrame, Clear, viewport/scissor, gamma ramps, `RenderMesh`/`RenderMeshList`. |
| Material system | `packages/scope` (cScope param blocks) + `packages/materialman` + `packages/receffectmaterialresolver` (`cRECEffectResolver`) | Material params set *by name* into scopes; resolver binds names to shader constant handles and dispatches them. |
| Effect/shader/state managers | `packages/receffects` (`EffectMan`, `ShaderMan`, `StateMan`, `StateShadow`) | Effect = technique/pass = VS+PS ProgramBuffers + Depth/Blend/Raster/Sampler state objects. `StateShadow` dedupes redundant state sets in front of the device. |
| **RenderEngine (the layer to replace)** | `renderengine::` — `packages/renderengine_base/1.01.04` | Thin, static-method HAL over Xbox 360 D3D9: Device, PixelBuffer, Texture*, VertexBuffer, IndexBuffer, VertexDescriptor, ProgramBuffer, state objects, StateBuffer (recorded command stream), DirectDraw (immediate vertices). |
| Xbox 360 D3D9 / XGRAPHICS | `d3d9.h`, `d3d9gpu.h`, `xgraphics.h` (xenonsdk 2.0.5632.2) | Platform. |

Mesh draw path (`XBox2GraphicsMan::RenderMesh`, xbox2graphicsman.cpp:3349):
`scope->DispatchEffect(globalScope)` -> `Device::SetResource(IndexBuffer)` -> `Device::SetResource(VertexBuffer, stream 0)` -> `StateShadow::SetVertexProgramState(...)` -> `Device::Draw(*pMesh->m_DrawParams.m_pDrawIndexedParameters)`.
Mesh data (`pegasus::tRMeshData`, `packages/pegasus/0.0.22/include/pegasus/rmeshdata.h`) holds direct pointers to arena-resident `renderengine::VertexDescriptor/MeshHelper/IndexBuffer/VertexBuffer/DrawIndexedParameters`.

### renderengine_base xbox2 target: source files (28 .cpp, 10,356 lines) and D3D entry points

`packages/renderengine_base/1.01.04/source/`

| File | Lines | D3D / XG entry points |
|---|---|---|
| `core/target/xbox2/native/rwgdevice.cpp` | 1426 | `Direct3DCreate9`, `CreateDevice`, `Reset`, `Release`, `XGetVideoMode`, `XGSurfaceSize`, `XGNextMultiple`, `SetSurfaces`, `SetVertexDeclaration/SetIndices/SetVertexShader/SetPixelShader/SetStreamSource/SetTexture (NULL unbinds)`, `BlockUntilIdle`, `SynchronizeToPresentationInterval`, `InsertFence`, `IsFencePending`, `Swap`, `BeginTiling`, `Clear`, `ClearF`, `DrawVertices`, `DrawIndexedVertices`, `GetStreamSource`, `GetRenderTarget`, `GetTexture`, `SetRenderTarget`, `SetDepthStencilSurface`, `D3DDevice_SetSamplerState_*` (16 variants) + direct write to `device->m_Constants.TextureFetch[id]` (GPUTEXTURE_FETCH_CONSTANT) via `D3DTagCollection_Set`, `D3DDevice_SetBlendState`, `D3DDevice_SetRenderState_*` (~45 variants incl. HiStencil*, HighPrecisionBlend*, AlphaToMask*, PrimitiveReset*, HalfPixelOffset, ViewportEnable), `D3DDevice_BeginVertexShaderConstantF1/BeginPixelShaderConstantF1/EndShaderConstantF1`, `XMemCpy`, `QueryPerformanceCounter`. |
| `core/target/xbox2/rwgdevicecommon.cpp` | 507 | Arena type-registration for all 22 renderengine object types; no GPU calls. |
| `core/target/xbox2/rwgstates.cpp` | 1203 | State object creation (packed D3D state words), `VertexProgramState` (binds VS to vertex decl), `DirectDraw` via `D3DDevice_BeginVertices`/`EndVertices`. |
| `core/target/xbox2/rwgtexture.cpp` | 1167 | `XGSetTextureHeaderEx/XGSetCubeTextureHeaderEx/XGSetVolumeTextureHeaderEx/XGSetArrayTextureHeaderEx/XGSetLineTextureHeader`, `XGGetTextureDesc`, `XGBitsPerPixelFromFormat`, `LockRect/LockBox/UnlockRect/UnlockBox`, `InvalidateGpuCache`, `XMemGetPageSize`; writes `Format.BaseAddress/MipAddress` (fetch constant) directly. |
| `core/target/xbox2/rwgpixelbuffer.cpp` | 452 | EDRAM + Hi-Z stack allocators (`rwg_Xbox2EDRAMAlloc`, `rwg_Xbox2HierarchicalZAlloc`), `XGSurfaceSize`, `XGHierarchicalZSize`, `XGSetSurfaceHeader`, `Resolve` (`Xbox2ResolveTo`). |
| `core/target/xbox2/rwgprogrambuffer.cpp` | 616 | `XGMicrocodeGetConstantTable`, `XGGetMicrocodeShaderParts`, `XGSetVertexShaderHeader/XGSetPixelShaderHeader`, `XGRegisterVertexShader/XGRegisterPixelShader`, `D3DVertexShader::Bind` (VS<->vertex decl<->PS). |
| `core/target/xbox2/rwgvertexdescriptor.cpp` | 456 | `D3DVERTEXELEMENT9[]` build, `D3DDevice_CreateVertexDeclaration`. |
| `core/target/xbox2/rwgvertexbuffer.cpp` | 328 | `XGSetVertexBufferHeader`, `InvalidateGpuCache`, `D3DVertexBuffer::Release`; fetch-constant `Format.BaseAddress` patched by arena fixup. |
| `core/target/xbox2/rwgindexbuffer.cpp` | 312 | Header filled by hand (`D3DCOMMON_TYPE_INDEXBUFFER`, `GPUENDIAN_8IN16/8IN32`), `D3DIndexBuffer_Lock/Unlock`. |
| `core/target/xbox2/rwgprogramstates.cpp` | 375 | ProgramVariableBuffer/State (constant shadow buffers). |
| `core/target/xbox2/rwgvertexformat.cpp` | 446 | VertexFormat (GPU fetch-constant encodings) stride/component tables. |
| `core/target/xbox2/rwgpixelformat.cpp` | 37 | Pixel format helpers. |
| `core/target/generic/rwgstatebuffer.cpp` / `rwgstatecompilerdevice.cpp` | 787 / 410 | Recorded command stream (token+size+param block) replayed by `Device::Dispatch`. Only used by `rwaudiocore` in this tree (2 refs) and arena types; game does not record state buffers. |
| `core/target/generic/rwggpuprofiler.cpp`, `rwgmemorymanagement.cpp`, `rwgmetrics.cpp` | 138/56/6 | Profiler, allocator hooks. |
| `helpers/*.cpp` (6) + `helpers/target/xbox2/rwgtexturehelper.cpp` (439) + `helpers/target/xbox2/native/rwgprogrambufferhelper.cpp` (114) | | `XGTileTextureLevel`, `XGTileVolumeTextureLevel`, `XGUntileTextureLevel` (CPU tiling of linear image data into tiled textures), `D3DXCompileShader` (program buffer helper; debug only). |
| `imageopadapter/rwgimageoptexturehelper.cpp` (110), `imageopadapter/target/xbox2/rwgtextureformatinfo.cpp` (309) | | imageoperate `Image::Format` <-> `PixelFormat` (tiled/linear variants) table. |

Headers: 56 under `include/` — `include/xbox2/renderengine/device.h` is the public API (static `Device::` methods; `RWGOBJECTTYPE_*` arena ids 131296..131322; `VERTEXFORMAT_*` and `PIXELFORMAT_*` enums).

### Game-side consumption of the HAL

- Files outside renderengine_base that use `renderengine::`: **86 in `sk8/code`, 34 in `packages`** (lionrec, receffects, receffectmaterialresolver, scaffold, rwcore debug device, tga, pegasus headers).
- Lines calling `renderengine::Device::*` or `StateShadow::*`: **385**. Top methods: `SetState` 76, `SetResource` 60, `BeginShaderStates`/`EndShaderStates` 47 each, `GetD3DDevice` 26, `SetPixelProgram` 25, `UnSetResource` 19, `Draw` 12, `SetViewport` 10, `SetScissorRect` 10, `DirectDraw` 10, `GetBackBuffer` 9, `Clear` 9, `Begin/EndDirectDraw` 5 each, `ShowPixelBuffer` 2.
- Resource creation sites outside renderengine (`*::Initialize(` of RE objects): rwgpfxrendertarget 11, PostProcessor 7, rwgpfxhelper 6, recipehelperfunctions 4, receffects/stateman 4, lionrecmaterial 4, worldshadowman 3, renderhelper 3, font 3, rwgpfxrendertargetdebugger 2, imageoperateman 2, LionRECRender 2, simpledraw/renderman/recutil/VideoRenderer_RwTexture/MiniMap/tga/lionrecbuffers 1 each.

### Direct D3D / XG / D3DX calls that bypass renderengine

**29 call sites in 12 files** (27 GPU-API, 2 pure D3DX math):

| File | Lines | Call |
|---|---|---|
| `sk8/code/render/rpostfx/rwgpfxrendertarget.cpp` | 519, 525, 553, 574, 580, 585, 591, 609, 613 | `BeginTiling`, `ClearF`, `EndTiling`, `SetPredication(D3DPRED_TILE(i))` x2, `Resolve` x4 (D3DRESOLVE_RENDERTARGET0/DEPTHSTENCIL/CLEARRENDERTARGET/CLEARDEPTHSTENCIL/FRAGMENT0/ALLFRAGMENTS) |
| `sk8/code/render/gpuprofile.h` | 66-68, 78-80 | `SetPredication(D3DPRED_ALL_Z\|D3DPRED_ALL_RENDER)` x4, `InsertCallback(D3DCALLBACK_IDLE)` x2 |
| `sk8/code/render/renderman.cpp` | 549, 629 | `SetShaderGPRAllocation` |
| `sk8/code/render/PostProcessor.cpp` | 2288 | `SetShaderGPRAllocation` |
| `sk8/code/render/simpledraw.cpp` | 263, 341 | `BeginIndexedVertices` / `EndIndexedVertices` (indexed immediate draw) |
| `sk8/code/render/xbox2graphicsman.cpp` | 3286 | `SetGammaRamp` (hand-tuned PWL ramps per display type) |
| `sk8/code/main/sk8appman.cpp` | 1058 | `D3DDevice_AcquireThreadOwnership` |
| `packages/scaffold/dev/scaffold/core/appman/appman.cpp` | 419, 427 | `AcquireThreadOwnership` / `ReleaseThreadOwnership` |
| `packages/scaffold/dev/scaffold/core/appman/xbox2main.cpp` | 240, 265 | `ReleaseThreadOwnership` / `AcquireThreadOwnership` |
| `sk8/code/net/NetMassive.cpp` | 604 | `D3DXCreateTextureFromFileInMemory` (Massive ad textures) |
| `sk8/code/render/shadowmap_csm.cpp` | 63 | `D3DXMatrixOrthoOffCenterLH` (math only) |
| `sk8/code/render/viewman.cpp` | 127 | `D3DXMatrixOrthoOffCenterLH` (math only) |

In addition, game code uses **Xbox2-specific renderengine extensions** that have no portable equivalent: `Xbox2ResolveTo` 6, `Xbox2SetBaseEDRAM` 8, `Xbox2SetBaseHierarchicalZ` 5, `Xbox2Bind` 5, `Xbox2GetAddress` 16, `Xbox2GetPhysicalResource*` 58, `Xbox2SetHiStencil*`/`Xbox2SetHighPrecisionBlendEnable`/`Xbox2SetViewportEnable` state params (receffects/stateman.cpp), `D3DFORMAT_TILED_MASK` arithmetic (shadowmap_csm.cpp:47), `D3DMULTISAMPLE_*` (rwgpfxrendertarget.cpp), `D3DDECLUSAGE_*` (lionrec vertex formats), `D3DHSCMP_*` (stateman.cpp:98). Files that `#include <d3d9.h>` outside renderengine: 20 (list in section 1 grep: lionrec x2, receffects x3, sk8appman, NetMassive, cacpresentity, skaterpresentity, gpuprofile.h, renderman, rpostfx x4, shadowmap_csm, simpledraw, viewman, worldshadowman, xbox2graphicsman) — most only for enums/types.

**Encodings leak through the HAL API**: `renderengine::PixelFormat` values *are* Xbox 360 `D3DFORMAT` bit-fields (tiled/linear/endian/swizzle bits; 150 enumerators in `include/xbox2/renderengine/pixelformat.h`), `VertexFormat` values are GPU fetch-constant encodings (`VERTEXFORMAT_FLOAT4 = 1713062` etc., device.h:1715-1764), and state objects store raw D3D enum values (`D3DBLEND`, `D3DCMPFUNC`, `D3DSTENCILOP`, `GPUCULL`, `D3DTADDRESS`, `D3DTEXF`; `include/xbox2/renderengine/states.h`). A PC renderengine must either keep these numeric encodings as its ABI and translate internally, or every caller's enum use must be re-targeted.

---

## 2. Shaders

### Source files
- `sk8/code/render/shaders/Source/xbox2/`: **100 `.psh` + 59 `.vsh` + 2 `.hlsl`** (`demo_shadow.hlsl`, `textures.hlsl`) **+ 7 `.h` includes** (`common_defines.h`, `environment_defines.h`, `character_defines.h`, `common_lighting.h`, `common_shadow.h`, `in_out_descriptors.h`, `skining_impl.h`). These are **HLSL source** (not microcode / not asm) for the Xbox 360 HLSL compiler. `#define SHADOWMAP`, `SHADOWMAPNEW`, optional `SHADERDEBUG` permutations.
- Xenos-only constructs in the HLSL: `tfetch` 16 uses, `VPOS`/`vpos` 15, `asm { }` blocks 5, `_XBOX` 1. No `memexport`.
- Fixed register bindings exist for shared constants: `common_defines.h` c0 `matVP`, c4 `matV`, c8 `matP`, c12 `lightVP`, c16 `vViewPos`, c17 `proxyClipXZ`, c19 `shader_debug0`, c20 `shadow_bias`; `skining_impl.h` `boneArray[183]` at c19 and `matWorld` at c220; simpledraw/font/minimap VS use c0/c4/c8/c12. Everything else (`vLightDir`, `irradiance[9]`, `spec_*`, `ambient_color`, samplers...) is compiler-assigned and found via the constant table. Only 16 of 168 files use `register()`.
- `sk8/code/render/rpostfx/shaders/xbox360/*.h`: **26 compiled Xenos microcode arrays** (79 KB total; `const unsigned long quad_VS[60]` style with embedded `D3DXSHADER_CONSTANTTABLE`) **linked into the exe**: quad VS x3, basictex/showalpha/tap4/tap9/tap16/variance blur/DOF/motion blur/uber/visualFX PS. Created at runtime through `renderengine::postfx::PfxHelper::CreateProgram` (`rwgpfxhelper.cpp:104-119`) and `PostFX::Init` (`PostProcessor.cpp:430-511`). No HLSL source for these 26 exists in the tree — they must be re-authored from the microcode/disassembly.

### Runtime sourcing
1. **Material shaders: compiled objects loaded as assets.** `EffectMan::UseEffect` (`packages/receffects/dev/source/effectman.cpp:376`) builds effect `<name>` from `"shaders/<vs>.vsh.o"` and `"shaders/<ps>.psh.o"` through `ShaderMan::UseRecShaderHandle` -> `LoadShaderIntoAssman` (`shaderman.cpp:259`, type chosen by `strstr(name,"psh"/"vsh")`) -> assman `cAssetLoader::LoadAsset` (big-file/HD-cache backed) -> `ShaderMan::ProcessShader` wraps the raw file bytes as `tBinaryShaderDefinition::mShaderBinary` -> `MakeRecProgramBuffer` -> `renderengine::ProgramBuffer::Initialize` (microcode copied to physical memory, `XGRegisterVertexShader`). Effect component names come from attribsys data (`effectInstance.Get("VertexShaderName"/"PixelShaderName"/"DepthStencilStateName"/"BlendStateName"/"RasterizerStateName")`) or a predefined table. The game installs `EffectLoader::_loadEffect` (`sk8/code/render/materials/materialeffects.cpp:307,428`) which parses XML effect files (`Technique`/`VertexShader`/`PixelShader`/state tags) and loads `data\render/shaders/debug/<name>.vsh.o/.psh.o`.
2. **PostFX shaders: microcode arrays in the exe** (above).
3. **Arena-resident ProgramBuffers**: `ProgramBuffer` has full arena read/write callbacks (`RWGOBJECTTYPE_PROGRAMBUFFER` = 131308, `rwgprogrambuffer.cpp:243-310`), so `.rx2` arenas *can* carry shaders, but no game code path creates them that way; mesh arenas reference effects by name.

### Binding / constant tables
- Names **are** reflected: `ProgramBuffer::Xbox2CreateConstantTable` (`rwgprogrambuffer.cpp:37`) parses the D3DX **CTAB** embedded in the microcode (`XGMicrocodeGetConstantTable`) into `ProgramConstantHandle {m_index (register), m_dataType (register set: FLOAT/INT/BOOL/SAMPLER), m_numConstants, m_name}`.
- Lookup is **by name at bind time**: `cRECEffectResolver::AddShaderParamsToScope` (`receffectresolver.cpp:81`) iterates the table, `pb->GetVariableHandleByName(name, handle)` and stores `handle.GetConstantIndex()` (register) in the scope param. Game code sets params by name (`scope->SetParamPointer(gPixelParam, PooledString("textureSampler"), ...)`, `"matWorld"`, `"matVP"`, `"g_focalConstantsNear"`, ...).
- Dispatch is **register-indexed**: `DispatchShaderParams` -> `Device::BeginShaderStates(handle, it); it.Write(vec4*, n); Device::EndShaderStates` -> `Device::SetState(ProgramVariableState)` -> `D3DDevice_BeginVertexShaderConstantF1(device, index, &ptr, n)` + memcpy (`rwgdevice.cpp:940-970`). Samplers: `DATATYPE_SAMPLER` index = sampler slot; VS samplers offset by `D3DVERTEXTEXTURESAMPLER0`.
- `GetVariableHandleByRegister` also exists (asserts the register is in the CTAB).
- `D3DXCompileShader` appears only in `helpers/target/xbox2/native/rwgprogrambufferhelper.cpp` (3 refs) — a dev-time path; the shipping game never compiles.

---

## 3. Xenos-specific rendering features in use

| Feature | Count (lines / files, excl. xenonsdk/_types) | Owning files |
|---|---|---|
| EDRAM resolve (`Resolve`, `Xbox2ResolveTo`, `D3DRESOLVE_*`) | 11 direct `->Resolve(` lines / 5 files; `Xbox2ResolveTo` 6 game refs | `rwgpixelbuffer.cpp`, `rwgdevice.cpp:669` (present = resolve back buffer to front-buffer texture then `Swap`), `rpostfx/rwgpfxrendertarget.cpp:255,565-613` (color + depth resolves of post-FX targets, per-tile with predication), `PostProcessor.cpp` |
| Predicated tiling (`BeginTiling/EndTiling`, `D3DPRED_TILE`, `SetPredication`) | 16 lines / 5 files; `SetPredication` 32 / 5 | `rwgdevice.cpp:331-468,1043-1136` (auto-tiles when back+depth exceed `GPU_EDRAM_TILES`; first Clear starts tiling), `rwgpfxrendertarget.cpp:519-591`, `gpuprofile.h` |
| MSAA | 81 lines / 13 files | `PostProcessor.cpp:850-864` (`kbMSAAMode` default 2 = **4x MSAA** for the main scene target), `rwgpfxrendertarget.cpp:125-223` (1x/2x/4x EDRAM buffers + `RenderTargetRects` per mode), device back buffer `D3DMULTISAMPLE_NONE`. |
| Hi-Z / Hi-Stencil | 99 lines / 8 files | `rwgpixelbuffer.cpp:78-151` (hierarchical Z tile allocator, `XGHierarchicalZSize`), `rwgdevice.cpp:890-893` (HiStencil render states), `receffects/statedefinitions.h:318-503` + `stateman.cpp:98-101` (`D3DHSCMP_*`), `rwgpfxrendertarget.cpp` (`Xbox2SetBaseHierarchicalZ` x5). |
| Render target / texture formats (`PIXELFORMAT_*` = `D3DFMT_*`) | `D3DFMT_` 206 / 10 files (mostly SDK/imageoperate DDS); game uses `PIXELFORMAT_A8R8G8B8` 11, `LIN_A8R8G8B8` 6, `D24S8` 6, `G16R16(_EDRAM)` 4, `DXT1` 2, `A16B16G16R16(_EDRAM)` 2, `DXT5`/`LIN_DXT5`/`LIN_L8`/`LIN_A8` 1 each | Main scene: A8R8G8B8 + D24S8 (`PostProcessor.cpp:331-414`), bloom/DOF chains A8R8G8B8 at 1/2, 1/4, 1/16 and 32x16, CSM shadow map **2048x512 G16R16 EDRAM -> G16R16 texture + D24S8** (`shadowmap_csm.cpp:75-94`), world shadow DXT1/LIN_A8R8G8B8 (`worldshadowman.cpp:97,121`), fonts LIN_A8/LIN_A8R8G8B8, VP6 video LIN_L8 planes x3, colour cube Texture3D. EDRAM-only formats `*_EDRAM` and `A2B10G10R10F_EDRAM` exist. |
| Texture tiling (`XGTile*/XGUntile*`, `D3DFORMAT_TILED`) | 84 lines / 8 files | `helpers/target/xbox2/rwgtexturehelper.cpp:87-354` (CPU tiling on upload/readback), `rwgtextureformatinfo.cpp` (tiled vs linear variants), `shadowmap_csm.cpp:47`. Arena textures are stored **pre-tiled** (format carries the TILED bit). |
| Vertex declarations / fetch constants | `D3DVERTEXELEMENT9`/`D3DDECL*` 167 / 13; `GPU*`/fetch-constant 971 / 21 | `rwgvertexdescriptor.cpp:208-233`, `rwgvertexbuffer.cpp` (VB *is* a `GPUVERTEX_FETCH_CONSTANT` header), `rwgtexture.cpp` (texture *is* a `GPUTEXTURE_FETCH_CONSTANT` header), `rwgdevice.cpp:794-805` (sampler state written straight into fetch constant). |
| Swizzle | 843 / 42 lines are almost all VMX vector swizzles; **texture-format swizzle** only in `rwgtexture.cpp:655-670` (rebuilds `D3DFORMAT` from `Format.SwizzleX..W`). | |
| memexport | **0** | — |
| GPU fences / blocking | 32 / 5 | `rwgdevice.cpp` (`InsertFence`, `IsFencePending`, `BlockUntilIdle`, `IsFrameFinished`), `rwgtexture.cpp`/`rwgvertexbuffer.cpp` (`InvalidateGpuCache` on unlock). No `CBlocker`. |
| Present (`Swap`, `SynchronizeToPresentationInterval`) | 34 / 19 (`Present(` hits are mostly Presentation code) | `rwgdevice.cpp:655-682` only. Front buffer = separate texture (2 while tiling). |
| Command buffers | 274 / 18 — all SDK headers/`_types`; **no game use of `RunCommandBuffer`**. `StateBuffer` (renderengine command stream) used only by rwaudiocore + arena types. | |
| Shader GPR allocation | 12 / 4 | `renderman.cpp:549,629`, `PostProcessor.cpp:2288` (`SetShaderGPRAllocation(0, 128-pixelGPRs, pixelGPRs)`, cvar `kGPR_Main`). |
| Gamma / PWL | 102 / 13 | `xbox2graphicsman.cpp` (four hand-built `_D3DGAMMARAMP` tables + `SetGammaRamp`). |
| Half-pixel offset / viewport enable / high-precision blend / alpha-to-mask / primitive reset | state words | `rwgdevice.cpp:831-932`, `rpostfx/rwgpfxrendertarget.cpp:649` (`GetHalfPixelOffset`). |
| Immediate-mode vertices | `D3DDevice_BeginVertices`/`BeginIndexedVertices` | `rwgstates.cpp` (DirectDraw), `simpledraw.cpp:263`. |
| Thread ownership | 5 | sk8appman, scaffold appman/xbox2main (render thread handoff). |

EDRAM budget is managed by hand: `rwgpfxrendertarget` and `PostProcessor` call `SetBaseEDRAM(0)`, `SetBaseEDRAM(1024)`, `SetUseSystemMemory(true)` (32x16 bloom targets) to pack scene/bloom/DOF surfaces into the 10 MB EDRAM.

---

## 4. Post-processing and 2D

- **PostFX** (`sk8/code/render/PostProcessor.cpp`, 2891 l.; `postprocessor.h`): bloom (1/4, 1/16, 32x16 chains, `tap4_minusthreshold`), DOF + motion blur downsample, variance blur, uber composite (`uberPostFX_PS`: tone map, colour-cube 3D LUT grading, vignette, FX matrices), `visualFX_PS` (bail/PB/challenge animations), FE brightness, CAC snapshot, screenshot downsample, `RenderShadows_CSM`. Draws through `renderengine::postfx::PfxHelper` (`rpostfx/rwgpfxhelper.cpp`): a 4-vertex screen-quad VB/VertexDescriptor, `Device::SetState/SetResource/Draw`, constants via `ProgramVariableHandle` by name (`PostFxParamList::AddParam(pb, "name", data, n)`, PostProcessor.cpp:236). Render targets via `renderengine::postfx::RenderTarget` (`rpostfx/rwgpfxrendertarget.cpp`) which is where the **direct D3D** Begin/EndTiling, per-tile `Resolve`, `SetPredication` live. Colour cubes: `packages/colourcube` CPU blends up to 6 cubes into a locked `Texture3D` (`colourcubeman.cpp:115-147`, EA job).
- **imageoperate** (`packages/imageoperate_base/5.01.00`, 203 files; `sk8/code/render/imageoperateman.cpp`, 760 l.; `imageoperatefilters.cpp`): pure CPU image library (resize/blur/dxt compress/mipmaps/DDS/BMP/BIF io). GPU contact only via `renderengine::CopyToTexture` (imageopadapter) and `Texture::Lock`. Used for JPEG/screenshot/CAC thumbnails/texture assets. Portable as-is except the tiled-format table.
- **Apt (Flash-like FE)** (`packages/Apt/2.03.00`, 151 files; `sk8/code/fe/apt/`): Apt core has **no renderer**; `aptrenderingintegration.cpp` + `aptrenderingunit.cpp` render shapes as triangle lists through `Sk8::Render::SimpleDraw::Draw_TriListTextured_Fasttrack` / `Draw_TriList` / `Draw_QuadList` / `Draw_LineList`, with receffects state handles (`AutoDepthState/AutoBlendState/AutoRasterizerState`) and `Device::Clear(depth)` for masks. `SimpleDraw` (`simpledraw.cpp`) dispatches a scope (effects `simpledraw*`), then either `Device::BeginDirectDraw`/`EndDirectDraw` (immediate vertices) or the direct `BeginIndexedVertices` path.
- **Fonts** (`sk8/code/render/font/font.cpp`, `fontmanager.cpp`): `.gfn` bitmap fonts -> `Texture2D` (LIN_A8 or LIN_A8R8G8B8, written via `Lock`), effect scope with `"textureSampler"`, VS `font.vsh` (`matVP` c0, `matWorld`), `PRIMITIVETYPE_QUADS` via `Device::BeginDirectDraw` (`font.cpp:553-592`). Quads primitive type must be emulated on PC.
- **MiniMap** (`fe/hud2/components/MiniMap.cpp`): `minimap.rx2` arena textures + `"minimap"` effect + own VertexDescriptor; **VP6 movies** (`fe/movieplayer/VideoRenderer_RwTexture.cpp`): three LIN_L8 plane textures through `"vp6"` effect quad; **Lion particles** (`packages/lionrec`): job-built dynamic VB/IB (`lionrecbuffers.cpp` Lock/Unlock) + `LionREC.vsh/psh`; **debug draw** (`debugdraw.cpp`, `debugobjects.cpp`, `meshDebug.cpp`) via SimpleDraw; **screenshots** (`screenshot.cpp`) via `Device::GetBackBuffer()` + PixelBufferHelper read-back -> JPEG/TGA.

---

## 5. Vertex / index / texture resource creation from arena data

- Arena format: RenderWare 4 arenas (`packages/rwarena_base/1.00.01`, `rwcore`): `ArenaFileHeader` = 12-byte magic + `isBigEndian`, `pointerSizeInBits`, `pointerAlignment`, major/minor version, build no. (`arena.h:104-128`), followed by section manifest / types / external arenas / subreferences / atoms. Game files: `*.rx2` (`data\content\textures\globaltextures.rx2`, `particletextures.rx2`, `missingtexture.rx2`, `splashtextures.rx2`, `cubemap.rx2`, `<world>_Textures.rx2`, `DIST_skybox.rx2`, `DIST_ProxyWorld.rx2`, `visual_treatments.rx2`, `data\content\missions\*.rx2`, `data\maps\minimap.rx2`, character `.rx2` in `recipes/characterschema.cpp`) loaded through assman `LoadArenaAsset` (`texturepackmanager.cpp`, `sk8/code/main/modules/gameload.cpp:444-691`). Shaders/effects/states are *not* arena objects in practice; textures, VB/IB, vertex descriptors, mesh helpers, draw params are.
- **Yes: D3D resource headers are stored inside the arenas.** All 22 renderengine object types are arena types with Unfix/Refix/Fixup callbacks (`rwgdevicecommon.cpp:50-102`):
  - `Texture` *is* a `D3DBaseTexture` (common header + 24-byte `GPUTEXTURE_FETCH_CONSTANT` `Format`). Fixup: `texture->Format.BaseAddress = IdToObject(id) >> GPU_TEXTURE_ADDRESS_SHIFT; MipAddress += BaseAddress` (`rwgtexture.cpp:738-814`). Pixel data is a separate typeless physical-memory object; stored **tiled, big-endian, Xbox 360 `D3DFORMAT` encoding** (DXT1/3/5/DXN, A8R8G8B8, L8, etc. with tiled bit). Parameters are *read back from the header* via `XGGetTextureDesc` (`rwgtexture.cpp:419-640`), so the converter must either rewrite headers to a PC-native descriptor or the PC renderengine must decode Xenos fetch constants.
  - `VertexBuffer` *is* a `D3DVertexBuffer` (`Common` + `GPUVERTEX_FETCH_CONSTANT Format`; `Format.BaseAddress` holds the arena id while unfixed, `rwgvertexbuffer.cpp:190-237`). Vertex data: separate physical object, big-endian, in GPU `VERTEXFORMAT_*` component encodings (FLOAT16_2/4, DEC3N, UBYTE4N, SHORT4N, D3DCOLOR...; see `device.h:1715-1764`), described by the arena `VertexDescriptor` (element type/format/stream/offset; D3D usage table at `rwgvertexdescriptor.cpp:24-50`; the D3D declaration object itself is created at fixup by `D3DDevice_CreateVertexDeclaration`).
  - `IndexBuffer` *is* a `D3DIndexBuffer` (`Address`, `Size`, `Common` with `D3DINDEXBUFFER_INDEX32` and `GPUENDIAN_8IN16/8IN32`; `rwgindexbuffer.cpp:31-61,190-237`). Indices big-endian 16/32-bit.
  - `MeshHelper` (`RWGOBJECTTYPE_MESHHELPER` 131201) = used index/vertex slots; `DrawIndexedParameters`/`DrawParameters` arena blocks hold primitive type (`D3DPRIMITIVETYPE` incl. quads/rects), base vertex, start index, index count.
  - `pegasus::tRMeshData` (arena) points at all of the above; `tRMaterialData`/`cMaterialData` carry effect names + param values resolved into scopes at load (`sk8/code/recipes`, `render/materials/scopeman.cpp`).
- Runtime-created resources go through `GetResourceDescriptor` -> physical allocator (`Xbox2PhysicallyContiguousAllocator`, `Xbox2NativeSystemAllocator`, 28+15 game refs) -> `Initialize(resource, params)`. Dynamic updates use `Lock/Unlock` (fonts, video planes, colour cubes, lion particles, world shadow, imageoperate, tga).
- CPU skinning: `sk8/code/render/skinning/skinning.cpp` + `vectorskinning_sk8vertexformats.h` skin into vertex buffers on the CPU (VMX, EA job) in the sk8 character format (position FLOAT16/packed normals) — the PC renderer only needs to upload the result, but the VMX code needs an SSE port and the big-endian packed formats must match.

---

## 6. Summary for the port

**Layer to replace:** `renderengine::` (packages/renderengine_base, 28 .cpp / 10.4k lines xbox2 target, static-method API in `include/xbox2/renderengine/device.h`) plus **29 direct D3D call sites in 12 game/package files** (dominated by `rpostfx/rwgpfxrendertarget.cpp` tiling/resolve, `gpuprofile.h` predication callbacks, GPR allocation, immediate indexed vertices, gamma ramp, thread ownership, one D3DX texture load) and the `Xbox2*` extension methods the game calls (resolve, EDRAM/Hi-Z base placement, VS/decl bind). Everything above that (RenderMan, materials/scope, receffects, PostFX logic, Apt, fonts, SimpleDraw, imageoperate, colourcube, lionrec) talks to the HAL and is portable if the HAL keeps its API shape — but note the API's enums (`PixelFormat`, `VertexFormat`, state words) are raw Xbox 360 D3D/GPU encodings.

**Shaders:** 161 HLSL sources (100 PS / 59 VS / 2 hlsl + 7 headers) for materials, FE, particles, shadows; compiled offline to `.vsh.o/.psh.o` Xenos microcode and loaded as assets by name (`shaders/<name>.vsh.o`). 26 post-FX shaders exist only as microcode arrays in the exe. Binding is CTAB-name -> register at effect bind, register-indexed float4 uploads at dispatch; sampler slots from CTAB. Shared constants have fixed registers (c0-c20, bones c19-c201, matWorld c220).

**Big risks:**
1. EDRAM model (resolve-to-texture present, predicated tiling, per-tile depth/colour resolves, manual EDRAM/Hi-Z placement, `*_EDRAM` formats, 4x MSAA default) is woven into PostFX render-target code outside renderengine.
2. Asset converter must rewrite Xenos fetch-constant headers for textures/VBs/IBs inside `.rx2` arenas (tiled textures, big-endian packed vertex formats, DEC3N/FLOAT16, quad/rect primitives) while keeping arena ids/fixup intact.
3. 26 post-FX shaders have no source (microcode only); material HLSL uses `tfetch`/`VPOS`/`asm{}` and Xbox-only semantics (vertex-texture samplers, hi-stencil driven passes).
4. HAL API ABI is D3D-encoded enums; either emulate the encodings or touch 120 consumer files.
5. Hand-tuned PWL gamma ramps, GPR allocation, D3DCALLBACK_IDLE GPU profiling, quads primitive, immediate-mode `BeginVertices` paths need PC equivalents or stubs.
