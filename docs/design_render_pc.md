# Skate 1 PC renderer design: the `renderengine` PC target

Status: design, 2026-11-18. No game source was changed. Inputs: `docs/survey_render.md`,
`survey_assets.md`, `survey_platform.md`, `survey_build.md`, `survey_spore_reference.md`,
`DECISIONS.md`; the pristine source `<the decomp source as delivered>`
(called `S` below); the Skate 3 native renderer `sk83_na_m` and its SDK
`rexglue-skate3`; the Burnout Paradise decomp `b5-decomp` (reference only).

Headers delivered with this document, in `port\renderengine_pc\include\`:

| File | Content | Checked |
|---|---|---|
| `rw4w32_abi.h` | In-arena layout of every renderengine object for RW4w32 (and RW4w64 by `RW4_ABI_POINTER_BITS=64`), DDS image header, `RwPtr<T>` | compiles as C11 and C++17 for i686 and x86_64, both ABI variants; all size/offset asserts pass |
| `re_pc_format_tables.h` | Generated tables: 145 `PixelFormat` values and 48 `VertexFormat` values to DXGI / Vk, plus blend / address / topology tables | same; values generated from the enum values in the source headers |
| `re_pc_shader_blob.h` | `RWSH` shader container with the CTAB-equivalent constant table, binding plan, system constants | same |

Confidence markers: **[code]** read in the source, **[measured]** counted or compiled in this session,
**[decision]** a choice made here, **[open]** not settled.

---

## 0. Decisions in one page

1. **Keep the HAL API and its Xbox-encoded enum values; translate inside the PC target.**
   `PixelFormat`, `VertexFormat`, `PrimitiveType`, blend/compare/stencil/cull/fill/address/filter
   values stay numerically what they are. About 120 consumer files stay untouched. The Burnout PC
   port made the same choice (it switches on the same codes, e.g. `0x2A23B9` for FLOAT3, in
   `src/pc/gcm/renderengine/ImmediateMode.cpp:185`).
2. **New target directory, same class names.** `packages/renderengine_base/1.01.04/include/pc/renderengine/*.h`
   and `source/core/target/pc/*.cpp` replace `include/xbox2` and `target/xbox2`. The headers must be
   new because the Xbox ones inline D3D calls (`m_device->SetTexture(...)` in `device.h`).
3. **`GetD3DDevice()` returns a shim object** with exactly the 13 methods game code calls
   (tiling, resolve, predication, GPR allocation, callbacks, gamma ramp, indexed immediate draw,
   thread ownership). The direct D3D call sites then compile unchanged, except `NetMassive.cpp`
   (rewritten) and `xbox2main.cpp` (replaced by a PC main). The implementation itself lives inside
   `renderengine::Device` and the resource classes, not at a D3D shim level.
4. **RW4w32 is authentic PC RW4** (`rw4w32_abi.h`, revised 2026-11-18 on the user's request).
   Texture, VertexDescriptor, VertexBuffer and IndexBuffer use the PC `renderengine` layouts of
   EA's own PC builds of the engine family (Burnout Paradise PC, burnout.wiki) with PC D3D9
   codes: Texture 28 bytes (`data`, D3DPOOL, PC `D3DFORMAT`, width, height, depth, mips, type,
   flags), VertexDescriptor 16 + 16n with PC `D3DDECLTYPE`, VertexBuffer and IndexBuffer 16
   bytes each. Those objects shrink, so the converter lays main memory out again (object ids do
   not change). GPU data is PC class 1 (type 0x10030). Other renderengine objects keep their Xbox
   size and pointer positions.
5. **Texture pixels are raw** (no header, as Spore PC / Burnout PC / PS3 RW4): untiled
   little-endian mips, per cube face all mips largest first, rows of blocks tightly packed; the
   texture object's fields are the whole description (`Rw4TextureLevelSize`,
   `Rw4TextureDataSize`). The game API still sees Xbox `PixelFormat` values: the PC target maps
   the stored `D3DFORMAT` back through `g_rw4TextureFormats`.
6. **Vertex data is in PC `D3DDECLTYPE` encodings.** Every shipped Xbox type has the PC type's
   bits after a byte swap, except HEND3N (11:11:10, Xbox only), which the converter re-encodes in
   place as DEC3N (10:10:10, same 4 bytes: strides and offsets stay; max error 0.00098, half a
   DEC3N step). This supersedes the earlier "keep Xbox encodings" decision: the CPU code that
   reads or writes 11:11:10 normals (skinning, ROPA cloth output, morphs, meshDebug,
   renderhelper) needs PC branches for 10:10:10.
7. **Shaders: dxc, HLSL to DXIL and SPIR-V, offline.** A preprocessing tool turns each D3D9-style
   source into SM6 HLSL whose float cbuffer is the register file (`packoffset(cN)`), using the
   original Xbox CTAB of the shipped `.vsh.o/.psh.o` as the register map. Output is an `RWSH`
   container under the same asset name.
8. **EDRAM model collapses to ordinary render targets**: `PixelBuffer` = render target texture,
   `Xbox2ResolveTo` / `D3DDevice::Resolve` = MSAA resolve or copy, tiling = one pass.
9. **One RHI, two backends**, forked from rexglue's `nrhi` (BSD-3). Game render thread records
   directly into it.

---

## 1. The public surface the PC target must implement

Counts are occurrences in `S\sk8` and `S\packages` outside `renderengine_base` and `xenonsdk`,
comments stripped **[measured]**. `Nf` = number of files. Device counts only see calls written
`renderengine::Device::X`; the 385-line figure in `survey_render.md` also includes unqualified calls.
Treatment: **I** implement, **E** emulate (different mechanism, same visible result), **N** no-op,
**R** rewrite the call site.

### 1.1 `renderengine::Device` (static class, `include/xbox2/renderengine/device.h`)

| Method | Uses | PC | Notes |
|---|---|---|---|
| `SetState(const ProgramVariableState*)` etc. (7 overloads: BlendState, DepthStencilState (+ref), RasterizerState, RenderTargetState, SamplerState (id / handle), VertexProgramState, ProgramVariableState) | 69 / 7f | I | Latches state into the device shadow; the pipeline object is resolved at draw time (section 6.3). |
| `SetResource(Texture*, id / handle)`, `SetResource(VertexBuffer*, stream, offset)`, `SetResource(IndexBuffer*, id)` | 60 / 8f | I | NULL unbinds. Texture ids 0..25. |
| `BeginShaderStates(handle, FloatShaderStateIterator&)` / `EndShaderStates` | 47 + 47 / 3f | I | `m_dest` points into the PC constant shadow `c[stage][index]`; End marks the range dirty. Int and Bool iterators write the system block. |
| `SetPixelProgram(const ProgramBuffer*)` | 25 / 6f | I | |
| `GetD3DDevice()` | 22 / 10f | E | Returns `renderengine::pc::D3DDeviceShim*` (1.6). |
| `DirectDraw::Parameters`, `DirectDraw::BatchIterator`, `BeginDirectDraw`, `EndDirectDraw` | 10 + 5 + 5 / 4f | E | `BeginBatch` hands out memory from the per-frame vertex ring; `EndBatch` draws from it. Quads are remapped (2.6). |
| `Draw(DrawIndexedParameters / DrawParameters / DrawInstancedParameters / DrawIndexedInstancedParameters)` | 10 / 3f | I | |
| `Device::Parameters` (+ `DisplayType`, setters) | 10 / 3f | I | Same fields; `multiSampleType`, `scaler`, `colorSpace`, EDRAM sizes ignored. Back buffer size becomes the *render* size (4.6). |
| `SetViewport`, `SetScissorRect` | 10 + 10 / 4f | I | |
| `Clear` (3 overloads) | 6 / 3f | I | The Xbox "first Clear starts tiling" behaviour disappears. |
| `GetBackBuffer`, `GetDepthStencilBuffer`, `GetDefaultRenderTargetState` | 5 + 1 + 4 | I | Back buffer is an off-screen render target at render size, not the swap chain image. |
| `Initialize`, `Release`, `Start`, `Stop`, `Reset`, `GetParameters`, `GetState` | 1 + 1 + 1 + 4 | I | `Start` creates the RHI device, swap chain and the back/depth buffers. |
| `ShowPixelBuffer(PixelBuffer*)` | 1 (`xbox2graphicsman.cpp:3320`) | E | Final pass: scale to the window, apply the gamma LUT, present (4.5). |
| `FrameBegin`, `FrameEnd` | 0 + 1 | I | `FrameEnd` also retires the frame ring buffers. |
| `InsertFence`, `IsFencePending`, `BlockUntilFence`, `BlockUntilIdle`, `Flush`, `IsFrameFinished`, `GetCurrentFrameIndex` | 1 + 0 + 1 + 1 | E | Fence = RHI submission number (`CurrentSubmission` / `CompletedSubmission`). `BlockUntilIdle` submits and waits. |
| `CreateTimeStamp` / `SetTimeStamp` / `ReadTimeStamp` / `GetTimeStampFrequency` | 0 | E | GPU timestamp queries; frequency reported as the RHI's. Low priority. |
| `LockFrontBuffer` / `UnlockFrontBuffer` | 0 | E | Reads back the last presented render-size image (screenshots use `GetBackBuffer` + `PixelBufferHelper`). |
| `UnSetResource(...)` (7 overloads) | 1 | I | Clears matching shadow slots before a resource dies. |
| `DisableSamplerState`, `DisableBlendState`, `DisableDepthStencilState`, `DisableRasterizerState`, `DisableRenderTargetState`, `DisableVertexProgramState` | 0 | I | Reset to defaults. |
| `Dispatch(const StateBuffer*)` | 0 | I (late) | Only `rwaudiocore` references `StateBuffer`; keep the generic implementation, replay through the calls above. |
| `BeginConditionalRenderQuery` family, `BeginConditionalRendering` | 0 | N | Return false / draw unconditionally. |
| `Xbox2IsTiling`, `Xbox2GetFrontBuffer`, `Xbox2SetPresentationInterval`, `Xbox2SetPresentationImmediateThreshold`, `Xbox2SetVideoScalarParameters` | 0 | N / E | `IsTiling` false; presentation interval maps to vsync. |
| `ShadowDevice` (same surface, shadowed) | 0 direct | I | Keep as a thin subclass; receffects has its own `StateShadow`. |
| constants `MaxNumVertexBuffers` 16, `MaxNumSamplerStates` / `MaxNumTextures` 26, `MaxNumIndexBuffers` 1 | 1 | keep | |

`receffects::StateShadow` (`FlushStates` 10, `SetState` 7, `SetVertexProgramState` 6,
`GetStateFactoryInstance` 6, `SetPixelProgram` 3, `SetVertexProgram` 3) is game-package code on top
of `Device`; it needs no change. `stateshadow.h:198` asks for 'physical' memory through
`Xbox2GetPhysicalResourceDescriptor`, covered in 1.5.

### 1.2 Resource classes

| Class | Members used by game code (uses / files) | PC |
|---|---|---|
| `Texture` (282 refs / 48f) | `Parameters` 22, `GetResourceDescriptor` 9, `Initialize` 9, `Locked` 31, `Lock`/`Unlock` (`LOCK_WRITE` 21, `LOCK_READ` 4), `GetPixelDataSize` 4, `TYPE_2D` 13, `FLAG_DONTALLOCATE` 1, `FLAG_RENDERABLE` 1, `GetParameters`, `GetWidth/Height/Depth/NumMipLevels/Format`, `Release`/`Destruct`, `AddRef`/`RemoveRef`, arena `Fixup` | I. `Lock` returns the CPU copy (the DDS pixel area for arena textures, a system-memory block for run-time ones); `Unlock` queues an upload of that level. `GetPixelDataSize` returns the PC size (DDS payload, no tiling padding). |
| `Texture2D` (24 / 8f) | `Parameters` 7, `GetResourceDescriptor` 4, `Initialize` 4, `Lock` | I |
| `Texture3D` (5 / 2f) | `Parameters`, `GetResourceDescriptor`, `Initialize` (colour cube) | I |
| `Texture1D`, `Texture2DArray`, `TextureCube` | 0 direct (cube maps come from arenas as `Texture`) | I (thin) |
| `VertexBuffer` (76 / 13f) | `Parameters` 7, `GetResourceDescriptor` 2, `Initialize` 2, `BatchIterator` 12, `Lock`/`Unlock` (`LOCK_WRITE` 7, `LOCK_READWRITE` 5, `LOCK_READ` 1), `BeginBatch`/`EndBatch` 16 each, `Destruct`, `GetBufferSize`, `GetVertexFormatSize` | I. Lock returns the CPU copy; Unlock marks it dirty (6.4). |
| `IndexBuffer` (56 / 9f) | `Parameters` 6, `GetResourceDescriptor` 4, `Initialize` 4, `Locked` 10, `Lock`/`Unlock` (`LOCK_WRITE` 6, `LOCK_READ` 4), `Destruct` 2, `GetNumIndices`, `GetDepth` | I. `Locked::format` keeps returning `D3DFMT_INDEX16/32` values (1 and 6). |
| `VertexDescriptor` (134 / 28f) | `Parameters` 19, `GetResourceDescriptor` 9, `Initialize` 9, `ELEMENTTYPE_*` (31 names), `Element`, `GetStride`, `GetNumElements`, `GetElements`, `Destruct`; pegasus reads `m_elements`, `m_numElements`, `m_typesFlags` | I. Layout unchanged; `GetD3DVertexDeclaration()` is removed (no outside caller). |
| `PixelBuffer` (32 / 3f) | `Parameters` 3, `GetResourceDescriptor` 6, `Initialize` 6, `TYPE_RENDERTARGET` / `TYPE_DEPTHSTENCIL`, `FLAG_DONTALLOCATE` 2, `GetWidth`/`GetHeight`, `Xbox2SetBaseEDRAM` 6, `Xbox2SetBaseHierarchicalZ` 3, `Xbox2ResolveTo` 1 | I / E / N (section 4) |
| `ProgramBuffer` (104 / 19f) | `Parameters` 2, `GetResourceDescriptor` 2, `Initialize` 2, `TYPE_PIXEL` 26, `TYPE_VERTEX` 5, `GetVariableHandleByName` 53 / 4f, `GetNumStates` 3, `GetStateNameByIndex` 2, `GetType` | I. Parses the `RWSH` container instead of microcode (5.4). `GetVariableHandleByRegister` (0 outside users) implemented the same way. |
| `ProgramVariableHandle` (77 / 9f) | `DATATYPE_SAMPLER` 6, `DATATYPE_FLOAT/INT/BOOL/NA`, getters | keep (4 bytes, same values) |
| `ProgramVariableBuffer`, `ProgramVariableState` | 2 refs | I (generic code is portable) |
| `VertexProgramState` (33 / 14f) | `Parameters` 4, `GetResourceDescriptor` 5, `Initialize` 5 | E: binds VS inputs to descriptor elements (5.5) instead of patching microcode. |
| `SamplerState` (138 / 24f) | `Parameters`, `GetResourceDescriptor` 10, `Initialize` 10, `ADDRESSINGMODE_*`, `FILTERMODE_*` | I |
| `BlendState` (92 / 32f), `DepthStencilState` (68 / 33f), `RasterizerState` (32 / 13f), `RenderTargetState` (55 / 10f) | `Parameters`, `GetResourceDescriptor` 3 / 3 / 3 / 1, `Initialize` 3 / 3 / 3 / 1, all enum values | I |
| `MeshHelper` (24 / 9f) | `Parameters` 15, `GetResourceDescriptor` 2, `Initialize` 2, `Destruct`, `RegisterArenaReadCallbacks` | keep (generic, pointer array) |
| `DrawParameters` 10, `DrawIndexedParameters` 6, `ViewportParameters` 9, `ScissorRectParameters` 9, `ClearColorParameters` 2, `ClearDepthStencilParameters` 2, `RGBA32` 5, `RGBA8` 3 | | keep; the D3D types inside (`_D3DPRIMITIVETYPE`, `_D3DVIEWPORTF9`, `tagRECT`) come from the compat header (1.7) |
| Vertex iterators: `VertexTypeFloat4` 19, `VertexTypeFloat2` 10, `VertexTypeFloat3` 5, `VertexTypeFloat1` 5, `VertexTypeUByte4N` 2, `VertexIterator2/3/4`, `VertexIteratorBaseClass`, `FloatShaderStateIterator` 13 | | keep. The Xbox `drvvertexiterator.h` writes big-endian values with VMX stores; the PC version writes little-endian floats. |
| `RegisterArenaReadCallbacks()` (22 types) | 1 | I, same list (section 3) |

### 1.3 Helpers (`include/cmn/renderengine`)

| Helper | Uses | PC |
|---|---|---|
| `TextureHelper::Fill` / `Extract` | 11 refs / 5f | I. Plain memcpy per level; the Xbox `XGTileTextureLevel` / `XGUntileTextureLevel` calls go away. |
| `PixelBufferHelper` (read-back for screenshots) | 2 / 1f | E. Copy render target to a read-back buffer, wait for the submission. |
| `VertexBufferHelper` (`Parameters`, `GetResourceDescriptor`, `Initialize`, `Lock`, `Unlock`, `EndianSwap`) | 10 / 3f | I. `EndianSwap` becomes a no-op. |
| `StateHelper::Initialize` and default states | 1 | I |
| `VertexProgramStateFactory` | 3 / 1f | I (generic) |
| `CopyToTexture` (imageoperate adapter), `TextureFormatInfo::Convert*` | 2 + 3 | I. `rwgtextureformatinfo.cpp` gets a PC table: imageoperate formats map to the `LIN_` values only; the tiled values are accepted as synonyms. |
| `ProgramBufferHelper` (`D3DXCompileShader`) | 0 in shipping paths | N in release; optional dev path through dxc. |
| `GPUProfiler` | internal | I (late) |

### 1.4 Xbox2-specific extensions

| Extension | Game uses | PC treatment |
|---|---|---|
| `PixelBuffer::Xbox2ResolveTo(tex, flags, srcX, srcY, level, slice, clearColor, clearZ, clearStencil)` | 1 (`rwgpfxrendertarget.cpp:255`) + `Device::ShowPixelBuffer` + `PixelBufferHelper` inside renderengine | **E**: resolve / copy into the texture's GPU resource (4.2). |
| `PixelBuffer::Xbox2SetBaseEDRAM(base)` | 6 (`rwgpfxrendertarget.cpp`) | **E**: stored as an alias key only (4.1). |
| `PixelBuffer::Xbox2SetBaseHierarchicalZ(base)` | 3 | **N**: stored, ignored. |
| `ProgramBuffer::Xbox2Bind(vd, ps)`, `VertexProgramState::Xbox2Bind()` | 0 outside renderengine (called from `VertexProgramState::Initialize`) | **E**: becomes the input binding of 5.5. Not public on PC. |
| `Texture::Xbox2GetAddress()` / `Xbox2SetAddress()` | 1 + 1 (`rwgpfxrendertarget.cpp:190`: an A8R8G8B8 'stencil texture' aliased onto the D24S8 depth texture) | **E**: `Xbox2SetAddress(other->Xbox2GetAddress())` is recognised as "alias the GPU resource of `other`" (`RW4_RES_ALIAS`); see 4.4. `Xbox2GetAddress` returns the CPU data pointer. |
| `SamplerState::Parameters::Xbox2Set*` (aniso bias, gradient bias, Z filters, tri-linear threshold, border options) | 0 | **N** (accepted, ignored) |
| `BlendState::Parameters::Xbox2SetHighPrecisionBlendEnable` | 1 (`stateman.cpp:214`) | **N** |
| `DepthStencilState::Parameters::Xbox2SetHiStencil{Enable,WriteEnable,Function,Reference}` | 4 (`stateman.cpp:98-102`) | **N**. Hi-stencil is only an early-out; results are the same without it. `D3DHSCMP_*` come from the compat header. |
| `RasterizerState::Parameters::Xbox2SetViewportEnable` | 1 (`lionrecmaterial.cpp:205`) | **E**: when 0, the VS wrapper converts pixel-space positions to clip space (5.2). |
| `RasterizerState::Parameters::Xbox2SetHalfPixelOffsetEnable` | 0 | **E**: same wrapper constant. |
| `rw::ResourceDescriptor::Xbox2GetPhysicalResourceDescriptor()`, `rw::Resource::Xbox2GetPhysicalResource()`, `rw::Xbox2PhysicalResourceDescriptor` | 5 + 3 (4 files) | Keep the names in rwcore's PC `resourcetarget.h` as accessors of the GPU-data base resource (platform lane owns the allocator: plain heap, 16-byte aligned). |
| `D3DFORMAT_TILED_MASK` arithmetic (`shadowmap_csm.cpp:47`) | 1 | Works unchanged: clearing the tiled bit gives the `LIN_` value, which the PC tables accept. |

### 1.5 The 29 direct D3D / XG / D3DX call sites

| # | Site | Call | PC |
|---|---|---|---|
| 1 | `rwgpfxrendertarget.cpp:519` | `BeginTiling(0, n, rects, &clear, 1.0f, 0)` | **E** shim: clears colour to `clear`, depth 1, stencil 0 on the bound targets. With the PC rect tables (4.3) `n` is 1. |
| 2 | `:525` | `ClearF(D3DCLEAR_ZBUFFER, NULL, &c, 1.0f, 0)` | **E** shim: depth clear. |
| 3 | `:553` | `EndTiling(...)` | **N** shim. |
| 4, 5 | `:574`, `:591` | `SetPredication(D3DPRED_TILE(i))`, `SetPredication(0)` | **N** shim. |
| 6-9 | `:580`, `:585`, `:609`, `:613` | `Resolve(flags, rect, texture, point, 0, 0, &clear, z, stencil, NULL)` | **E** shim: resolve / copy of the current colour or depth target into `texture`, honouring `rect` and `point`; `D3DRESOLVE_CLEARRENDERTARGET` / `CLEARDEPTHSTENCIL` clear afterwards; `FRAGMENT0` on depth = take sample 0 (4.2). |
| 10-13 | `gpuprofile.h:66,68,78,80` | `SetPredication(...)` | **N** shim. |
| 14, 15 | `gpuprofile.h:67,79` | `InsertCallback(D3DCALLBACK_IDLE, fn, ctx)` | **E** shim: the callback runs on the render thread when the command stream reaches that point, which on PC is immediately; `GPUProfile` then measures CPU submission time. Real GPU timings come later through timestamp queries feeding the same callbacks at frame end. |
| 16, 17 | `renderman.cpp:549,629` | `SetShaderGPRAllocation` | **N** shim. |
| 18 | `PostProcessor.cpp:2288` | `SetShaderGPRAllocation` | **N** shim. |
| 19, 20 | `simpledraw.cpp:263,341` | `BeginIndexedVertices(prim, 0, vcount, icount, ifmt, stride, &idata, &vdata)` / `EndIndexedVertices()` | **E** shim: returns pointers into the frame vertex and index rings; End draws indexed with the current state. |
| 21 | `xbox2graphicsman.cpp:3286` | `SetGammaRamp(0, 0, &ramp)` | **E** shim: the 3 x 256 16-bit ramp is uploaded into a 256 x 1 `R16G16B16A16_UNORM` LUT used by the final pass (4.5). |
| 22 | `sk8appman.cpp:1058` | `D3DDevice_AcquireThreadOwnership(device)` | **E**: inline free function in the compat header forwarding to the shim; records the owner thread id for asserts. |
| 23, 24 | `scaffold/.../appman.cpp:419,427` | `AcquireThreadOwnership` / `ReleaseThreadOwnership` | **E** shim (owner bookkeeping). |
| 25, 26 | `scaffold/.../xbox2main.cpp:240,265` | same | **R**: `xbox2main.cpp` is replaced by a PC main anyway (platform lane); the new file calls the shim. |
| 27 | `NetMassive.cpp:604` | `D3DXCreateTextureFromFileInMemory` | **R**: decode with the in-tree image code (imageoperate / jpeg) into a `Texture2D`; Massive ads are dead online content, so stage 1 stubs it to "no ad texture". |
| 28 | `shadowmap_csm.cpp:63` | `D3DXMatrixOrthoOffCenterLH` | **R** (or compat inline): six lines of math; provide `inline D3DXMatrixOrthoOffCenterLH` in the compat header writing the same row-major matrix. |
| 29 | `viewman.cpp:127` | `D3DXMatrixOrthoOffCenterLH` | same |

Rewrites that are needed in addition, because of data rather than calls:

| Site | Change |
|---|---|
| `PostProcessor.cpp:285` `PostFX::SetRects` | PC version: one rectangle of the full render size for the 1x, 2x and 4x tables, viewport = render size (4.3). |
| `PostProcessor.cpp:417-418` `m_screenWidth = 1280; m_screenHeight = 720` | Take the render size from `Device::GetBackBuffer()`. |
| `PostProcessor.cpp:430-511`, `shadowmap_csm.cpp:95+`, `rwgpfxhelper.cpp:104-119` | No code change: the 26 symbols (`quad_VS`, `uberPostFX_PS`...) become `RWSH` arrays (5.7). |
| `xbox2graphicsman.cpp` device parameter setup (`XGetVideoMode`, 1280x720 / 960x720) | PC `GraphicsMan` variant reads the window / settings (platform lane). |

### 1.6 `renderengine::pc::D3DDeviceShim` (what `GetD3DDevice()` returns)

Declared in the PC `device.h` as `struct D3DDevice`, so `D3DDevice *device = renderengine::Device::GetD3DDevice();`
compiles unchanged:

```
void    BeginTiling(DWORD flags, DWORD count, const D3DRECT *rects, const D3DVECTOR4 *clearColor, float z, DWORD stencil);
HRESULT EndTiling(DWORD resolveFlags, const D3DRECT *, D3DBaseTexture *, const D3DVECTOR4 *, float, DWORD, void *);
void    ClearF(DWORD flags, const D3DRECT *rect, const D3DVECTOR4 *color, float z, DWORD stencil);
void    SetPredication(DWORD mask);
void    Resolve(DWORD flags, const D3DRECT *src, D3DBaseTexture *dst, const D3DPOINT *dstPoint,
                UINT level, UINT slice, const D3DVECTOR4 *clearColor, float z, DWORD stencil, const void *params);
void    SetShaderGPRAllocation(DWORD flags, DWORD vertexCount, DWORD pixelCount);
void    InsertCallback(DWORD type, void (*fn)(DWORD), DWORD context);
void    SetGammaRamp(DWORD, DWORD flags, const D3DGAMMARAMP *ramp);
HRESULT BeginIndexedVertices(D3DPRIMITIVETYPE, INT baseVertex, UINT numVertices, UINT numIndices,
                             D3DFORMAT indexFormat, UINT stride, void **indexData, void **vertexData);
void    EndIndexedVertices();
void    AcquireThreadOwnership();
void    ReleaseThreadOwnership();
DWORD   InsertFence();   // used by DirectDraw::BatchIterator::BeginBatch in the header
```

`D3DBaseTexture` is a typedef of `renderengine::Texture` on PC (the Xbox `Texture` derives from it).

### 1.7 `re_pc_d3d9_compat.h` (names game code still spells)

Only what the 20 files that include `<d3d9.h>` outside renderengine actually use **[measured]**:
`D3DRECT`, `D3DPOINT`, `D3DVECTOR4`, `D3DGAMMARAMP` (3 x 256 `WORD`), `D3DVIEWPORTF9`, `RECT`,
`D3DPRIMITIVETYPE`, `D3DFORMAT` with `D3DFMT_INDEX16 = 1`, `D3DFMT_INDEX32 = 6`,
`D3DFORMAT_TILED_MASK = 0x100`, `D3DMULTISAMPLE_NONE / _2_SAMPLES / _4_SAMPLES = 0 / 1 / 2`,
`D3DCLEAR_ZBUFFER = 0x10`, `D3DCLEAR_STENCIL = 0x20`, `D3DRESOLVE_RENDERTARGET0 = 0`,
`D3DRESOLVE_DEPTHSTENCIL = 4`, `D3DRESOLVE_ALLFRAGMENTS = 0`, `D3DRESOLVE_FRAGMENT0 = 0x10`,
`D3DRESOLVE_CLEARRENDERTARGET = 0x100`, `D3DRESOLVE_CLEARDEPTHSTENCIL = 0x200`,
`D3DPRED_TILE(i)`, `D3DPRED_ALL_Z`, `D3DPRED_ALL_RENDER`, `D3DCALLBACK_IDLE = 0`,
`D3DDECLUSAGE_POSITION = 0 / TEXCOORD = 5 / COLOR = 10` (full enum), `D3DDECLMETHOD_DEFAULT`,
`D3DHSCMP_EQUAL = 0 / NOTEQUAL = 1`, `D3DXMATRIX` + `D3DXMatrixOrthoOffCenterLH`,
`D3DDevice_AcquireThreadOwnership`. It lives in `port/renderengine_pc/include` and is reached
through a stub `d3d9.h` on the PC include path so the `#include <d3d9.h>` lines stay.

---

## 2. Strategy: keep the Xbox encodings as the ABI, translate with tables

### 2.1 Rationale **[decision]**

- The values are part of *data*, not only code: `Rw4VertexElement::format` in every arena,
  `DrawIndexedParameters::primType`, state values in attribsys effect definitions
  (`receffects/statedefinitions.h`). Changing the enum would mean rewriting data as well as about
  120 files (86 in `sk8/code`, 34 in packages).
- Game code does arithmetic on the values (`format & ~D3DFORMAT_TILED_MASK`), switches on them
  (`meshDebug.cpp:199-292`, `renderhelper.cpp:255-267`), and passes them through imageoperate tables.
- The encodings are self-describing bit fields (texture format, endian, sign, swizzle), which makes
  the translation a table lookup plus, for vertex formats, a shader-side decode driven by the value
  itself.
- Cost: one 145-row and one 48-row table (generated, in `re_pc_format_tables.h`) and five small
  state tables. Lookups happen at resource and pipeline creation, not per draw.
- Precedent: the Burnout Paradise PC port keeps the console object layouts and codes and puts
  native objects in side tables (`TextureResource.h`: "resource entries own native D3D textures
  separately from the console-style heap bytes"); the real EA PC RenderWare 4 (Spore) instead
  stores `D3DFORMAT` / `D3DDECLTYPE` directly because its API was D3D9. We are in the first
  situation: an Xbox-shaped API with PC back ends.

The tiled bit: `PIXELFORMAT_X` and `PIXELFORMAT_LIN_X` are treated as the same PC format
everywhere. Nothing is tiled on PC.

### 2.2 Pixel formats

`PixelFormat` bit layout **[code]** (`d3d9types.h:1722-1748`): bits 0-5 `GPUTEXTUREFORMAT`, 6-7
endian (0 none, 1 8in16, 2 8in32, 3 16in32), 8 tiled, 9-16 signs, 17 number format, 18-29 swizzle
(3 bits per output channel: 0-3 = X Y Z W of the fetched texel, 4 = zero, 5 = one).

Endianness rule for the converter: swap the pixel data by the endian field's unit (DXT blocks are
8in16: swap every 16-bit word; 8_8_8_8 is 8in32; 16_16 is 8in16 and so on). After that swap the
numeric value of every texel word is preserved, and the 'DXGI_FORMAT' column below is the host
format whose bit layout matches. `LE_` variants need no swap.

Columns: PC = N native bits, S native plus a view swizzle (D3D12
`Shader4ComponentMapping` / Vulkan `VkComponentMapping`), C the converter transcodes because no host
format exists, R render target only, D depth, X unsupported (fails loudly; no use in the game).
The game itself names only: `A8R8G8B8` 11, `LIN_A8R8G8B8` 6, `D24S8` 6, `DXT1` 2, `G16R16` 2,
`G16R16_EDRAM` 2, `A16B16G16R16` 1, `A16B16G16R16_EDRAM` 1, `DXT5` 1, `LIN_DXT5` 1, `LIN_A8` 1,
`LIN_L8` 1 **[measured]**; arena textures add whatever the census finds (expected DXT1/3/5, DXN,
A8R8G8B8, L8, A8L8).

| PIXELFORMAT_ | value | GPU fmt | endian | Xenos swizzle (xyzw) | DXGI_FORMAT | VkFormat | PC | view swizzle | note |
|---|---|---|---|---|---|---|---|---|---|
| DXT1 | 0x1A200152 | 18 | 8in16 | XYZW | BC1_UNORM | BC1_RGBA_UNORM_BLOCK | N | - |  |
| DXT2 | 0x1A200153 | 19 | 8in16 | XYZW | BC2_UNORM | BC2_UNORM_BLOCK | N | - | DXT3 has the same code |
| DXT4 | 0x1A200154 | 20 | 8in16 | XYZW | BC3_UNORM | BC3_UNORM_BLOCK | N | - | DXT5 has the same code |
| DXN | 0x1A200171 | 49 | 8in16 | XYZW | BC5_UNORM | BC5_UNORM_BLOCK | N | - | X = red block, Y = green block |
| A8 | 0x04900102 | 2 | none | 000X | R8_UNORM | R8_UNORM | S | 000R | Xenos swizzle RZZZ |
| L8 | 0x28000102 | 2 | none | XXX1 | R8_UNORM | R8_UNORM | S | RRR1 | fonts, VP6 planes |
| R5G6B5 | 0x28280144 | 4 | 8in16 | ZYX1 | B5G6R5_UNORM | R5G6B5_UNORM_PACK16 | N | - |  |
| R6G5B5 | 0x28280145 | 5 | 8in16 | ZYX1 | R8G8B8A8_UNORM | R8G8B8A8_UNORM | C | - | unused by the game |
| L6V5U5 | 0x2A200B45 | 5 | 8in16 | XYZ1 | UNKNOWN | UNDEFINED | X | - | mixed sign; unused |
| X1R5G5B5 | 0x28280143 | 3 | 8in16 | ZYX1 | B5G5R5A1_UNORM | A1R5G5B5_UNORM_PACK16 | S | RGB1 |  |
| A1R5G5B5 | 0x18280143 | 3 | 8in16 | ZYXW | B5G5R5A1_UNORM | A1R5G5B5_UNORM_PACK16 | N | - |  |
| A4R4G4B4 | 0x1828014F | 15 | 8in16 | ZYXW | B4G4R4A4_UNORM | A4R4G4B4_UNORM_PACK16 | N | - | Vk needs 1.3 or EXT_4444_formats, else expand to RGBA8 at load |
| X4R4G4B4 | 0x2828014F | 15 | 8in16 | ZYX1 | B4G4R4A4_UNORM | A4R4G4B4_UNORM_PACK16 | S | RGB1 |  |
| Q4W4V4U4 | 0x1A20AB4F | 15 | 8in16 | XYZW | UNKNOWN | UNDEFINED | X | - | unused |
| A8L8 | 0x0800014A | 10 | 8in16 | XXXY | R8G8_UNORM | R8G8_UNORM | S | RRRG | L is the low byte of the 16-bit word |
| G8R8 | 0x2D20014A | 10 | 8in16 | XY11 | R8G8_UNORM | R8G8_UNORM | S | RG11 |  |
| V8U8 | 0x2D20AB4A | 10 | 8in16 | XY11 | R8G8_SNORM | R8G8_SNORM | S | RG11 |  |
| D16 | 0x1A220158 | 24 | 8in16 | XYZW | R16_UNORM | R16_UNORM | D | - | D16_UNORM when it is a depth target |
| L16 | 0x28000158 | 24 | 8in16 | XXX1 | R16_UNORM | R16_UNORM | S | RRR1 |  |
| R16F | 0x2DA2AB5E | 30 | 8in16 | X111 | R16_FLOAT | R16_SFLOAT | N | - |  |
| R16F_EXPAND | 0x2DA2AB5B | 27 | 8in16 | X111 | R16_FLOAT | R16_SFLOAT | C | - | fixed-point expand format; unused |
| UYVY | 0x1A20014C | 12 | 8in16 | XYZW | R8G8B8A8_UNORM | R8G8B8A8_UNORM | C | - | YUV to RGBA in the converter; unused |
| G8R8_G8B8 | 0x1828014C | 12 | 8in16 | ZYXW | R8G8B8A8_UNORM | R8G8B8A8_UNORM | C | - | unused |
| R8G8_B8G8 | 0x1828014B | 11 | 8in16 | ZYXW | R8G8B8A8_UNORM | R8G8B8A8_UNORM | C | - | unused |
| YUY2 | 0x1A20014B | 11 | 8in16 | XYZW | R8G8B8A8_UNORM | R8G8B8A8_UNORM | C | - | unused |
| A8R8G8B8 | 0x18280186 | 6 | 8in32 | ZYXW | B8G8R8A8_UNORM | B8G8R8A8_UNORM | N | - | 32-bit word swap gives B,G,R,A bytes |
| X8R8G8B8 | 0x28280186 | 6 | 8in32 | ZYX1 | B8G8R8X8_UNORM | B8G8R8A8_UNORM | S | RGB1 | D3D12 has the X8 format; Vk sets alpha to ONE in the view |
| A8B8G8R8 | 0x1A200186 | 6 | 8in32 | XYZW | R8G8B8A8_UNORM | R8G8B8A8_UNORM | N | - |  |
| X8B8G8R8 | 0x2A200186 | 6 | 8in32 | XYZ1 | R8G8B8A8_UNORM | R8G8B8A8_UNORM | S | RGB1 |  |
| X8L8V8U8 | 0x2A200B86 | 6 | 8in32 | XYZ1 | UNKNOWN | UNDEFINED | X | - | mixed sign; unused |
| Q8W8V8U8 | 0x1A20AB86 | 6 | 8in32 | XYZW | R8G8B8A8_SNORM | R8G8B8A8_SNORM | N | - |  |
| A2R10G10B10 | 0x182801B6 | 54 | 8in32 | ZYXW | R10G10B10A2_UNORM | A2R10G10B10_UNORM_PACK32 | S | BGRA | D3D12: swap R/B in the SRV component mapping; Vk format is native |
| X2R10G10B10 | 0x282801B6 | 54 | 8in32 | ZYX1 | R10G10B10A2_UNORM | A2R10G10B10_UNORM_PACK32 | S | BGR1 |  |
| A2B10G10R10 | 0x1A2001B6 | 54 | 8in32 | XYZW | R10G10B10A2_UNORM | A2B10G10R10_UNORM_PACK32 | N | - |  |
| A2W10V10U10 | 0x1A202BB6 | 54 | 8in32 | XYZW | UNKNOWN | UNDEFINED | X | - | unused |
| A16L16 | 0x08000199 | 25 | 8in32 | XXXY | R16G16_UNORM | R16G16_UNORM | S | RRRG |  |
| G16R16 | 0x2D200199 | 25 | 8in32 | XY11 | R16G16_UNORM | R16G16_UNORM | S | RG11 | CSM shadow textures |
| V16U16 | 0x2D20AB99 | 25 | 8in32 | XY11 | R16G16_SNORM | R16G16_SNORM | S | RG11 |  |
| R10G11B11 | 0x282801B7 | 55 | 8in32 | ZYX1 | UNKNOWN | UNDEFINED | X | - | unused |
| R11G11B10 | 0x282801B8 | 56 | 8in32 | ZYX1 | UNKNOWN | UNDEFINED | X | - | unused |
| W10V11U11 | 0x2A20ABB7 | 55 | 8in32 | XYZ1 | UNKNOWN | UNDEFINED | X | - | unused |
| W11V11U10 | 0x2A20ABB8 | 56 | 8in32 | XYZ1 | UNKNOWN | UNDEFINED | X | - | unused |
| G16R16F | 0x2D22AB9F | 31 | 8in32 | XY11 | R16G16_FLOAT | R16G16_SFLOAT | S | RG11 |  |
| G16R16F_EXPAND | 0x2D22AB9C | 28 | 8in32 | XY11 | R16G16_FLOAT | R16G16_SFLOAT | C | RG11 | unused |
| L32 | 0x280001A1 | 33 | 8in32 | XXX1 | UNKNOWN | UNDEFINED | X | - | unused |
| R32F | 0x2DA2ABA4 | 36 | 8in32 | X111 | R32_FLOAT | R32_SFLOAT | N | - |  |
| A16B16G16R16 | 0x1A20015A | 26 | 8in16 | XYZW | R16G16B16A16_UNORM | R16G16B16A16_UNORM | N | - |  |
| Q16W16V16U16 | 0x1A20AB5A | 26 | 8in16 | XYZW | R16G16B16A16_SNORM | R16G16B16A16_SNORM | N | - |  |
| A16B16G16R16F | 0x1A22AB60 | 32 | 8in16 | XYZW | R16G16B16A16_FLOAT | R16G16B16A16_SFLOAT | N | - |  |
| A16B16G16R16F_EXPAND | 0x1A22AB5D | 29 | 8in16 | XYZW | R16G16B16A16_FLOAT | R16G16B16A16_SFLOAT | C | - | unused |
| A32L32 | 0x080001A2 | 34 | 8in32 | XXXY | UNKNOWN | UNDEFINED | X | - | unused |
| G32R32 | 0x2D2001A2 | 34 | 8in32 | XY11 | UNKNOWN | UNDEFINED | X | - | unused |
| V32U32 | 0x2D20ABA2 | 34 | 8in32 | XY11 | UNKNOWN | UNDEFINED | X | - | unused |
| G32R32F | 0x2D22ABA5 | 37 | 8in32 | XY11 | R32G32_FLOAT | R32G32_SFLOAT | S | RG11 |  |
| A32B32G32R32 | 0x1A2001A3 | 35 | 8in32 | XYZW | UNKNOWN | UNDEFINED | X | - | unused |
| Q32W32V32U32 | 0x1A20ABA3 | 35 | 8in32 | XYZW | UNKNOWN | UNDEFINED | X | - | unused |
| A32B32G32R32F | 0x1A22ABA6 | 38 | 8in32 | XYZW | R32G32B32A32_FLOAT | R32G32B32A32_SFLOAT | N | - |  |
| A2B10G10R10F_EDRAM | 0x1A2201BF | 63 | 8in32 | XYZW | R16G16B16A16_FLOAT | R16G16B16A16_SFLOAT | R | - | EDRAM-only 7e3 float target; unused by the game |
| G16R16_EDRAM | 0x2D20AB8D | 13 | 8in32 | XY11 | R16G16_UNORM | R16G16_UNORM | R | - | CSM blur and atlas targets; the resolve to G16R16 becomes a plain copy |
| A16B16G16R16_EDRAM | 0x1A20AB55 | 21 | 8in16 | XYZW | R16G16B16A16_FLOAT | R16G16B16A16_SFLOAT | R | - | EDRAM fixed point -32..32: float keeps the range |
| DXT3A | 0x1A20017A | 58 | 8in16 | XYZW | R8_UNORM | R8_UNORM | C | - | no host format: converter expands the 4-bit alpha to R8 |
| DXT3A_1111 | 0x1A20017D | 61 | 8in16 | XYZW | R8G8B8A8_UNORM | R8G8B8A8_UNORM | C | - | converter expands to RGBA8 |
| DXT5A | 0x1A20017B | 59 | 8in16 | XYZW | BC4_UNORM | BC4_UNORM_BLOCK | N | - |  |
| CTX1 | 0x1A20017C | 60 | 8in16 | XYZW | R8G8_UNORM | R8G8_UNORM | C | - | converter decodes to RG8 |
| D24S8 | 0x2D200196 | 22 | 8in32 | XY11 | D24_UNORM_S8_UINT | D24_UNORM_S8_UINT | D | - | Vk fallback D32_SFLOAT_S8_UINT; sampled through the depth aspect |
| D24X8 | 0x2DA00196 | 22 | 8in32 | X111 | D24_UNORM_S8_UINT | D24_UNORM_S8_UINT | D | - |  |
| D24FS8 | 0x1A220197 | 23 | 8in32 | XYZW | D32_FLOAT_S8X24_UINT | D32_SFLOAT_S8_UINT | D | - |  |
| D32 | 0x1A2201A1 | 33 | 8in32 | XYZW | D32_FLOAT | D32_SFLOAT | D | - | unused |

sRGB: the Xbox encodes it as `GPUSIGN_GAMMA` in the sign bits (`MAKESRGBFMT`) or as
`SamplerState::srgbTexture`. On PC an sRGB read is a second view of the same resource with the
`_SRGB` format (BC1/2/3, RGBA8, BGRA8 only); `RasterizerState::srgbWriteEnable` selects an `_SRGB`
render target view. The game's shaders do their own gamma, so both are expected to stay off **[open:
confirm in the census of sampler states]**.

### 2.3 Vertex formats

`VertexFormat` bit layout **[code]** (`d3d9types.h:785-822`): bits 0-5 `GPUVERTEXFORMAT`, 6-7
endian, 8 signed, 9 integer (else normalized), 10-21 swizzle.

Converter rule: **swap each element by its swap unit, change nothing else.** Stride, offsets and
bit layouts stay. Consequences, all checked against the bit fields:

- `D3DCOLOR` (8_8_8_8, swizzle ZYXW): after the 32-bit swap the bytes are B, G, R, A, which is
  exactly `B8G8R8A8_UNORM`, the PC meaning of D3DCOLOR.
- `UBYTE4` / `UBYTE4N` (swizzle XYZW): x is the low byte of the word, which after the swap is byte
  0: `R8G8B8A8_UINT` / `_UNORM`. This answers the byte-order question in `survey_assets.md` section 4:
  swapping as a 32-bit word is the correct convention.
- `FLOAT16_2/4`, `SHORT*`, `USHORT*`: 16-bit swaps, native formats.
- `DEC3N`, `UDEC3`, `HEND3N`, `DHEN3N` and the other 10/11-bit packed words: 32-bit swap; x is the
  least significant field. 2_10_10_10: x bits 0-9, y 10-19, z 20-29, w 30-31. 10_11_11 (HEND3):
  x bits 0-10, y 11-21, z 22-31. 11_11_10 (DHEN3): x bits 0-9, y 10-20, z 21-31.

Why no re-encoding to a 'PC friendly' format **[decision]**: (a) it changes stride, so main-memory
objects that carry sizes and offsets (`VertexDescriptor`, `tRMeshData`, asset tables) would need a
relayout that the RW4w32 conversion otherwise avoids; (b) `sk8/code/render/skinning/
vectorskinning_sk8vertexformats.h` reads and writes these encodings on the CPU every frame, and
`meshDebug.cpp` / `renderhelper.cpp` decode them; (c) DXGI has no signed 10-bit or any 11-bit
vertex format, so half the cases need shader work anyway. The Burnout port decodes DEC3N on the CPU
into a new buffer when a vertex buffer becomes resident (`PackedNormal.h`); with shader model 6 we
can decode on the GPU and keep the buffer bits.

**Universal fetch** (bring-up path, always available): every element is bound with the raw unsigned
integer format of its width, the vertex shader receives `uint4` per input, and a generated wrapper
decodes it using the element's `VertexFormat` code passed in `RePcSystemConstants::fetchCode[i]`
(5.5). One compiled vertex shader then serves every vertex descriptor it is paired with, which is
the PC counterpart of Xbox `D3DVertexShader::Bind` patching the fetch instructions.
**Typed fast path** (optional, later): for descriptors whose elements all have a typed host format,
a second permutation with float inputs skips the decode.

Formats the game's own code names (lionrec, meshDebug, renderhelper): FLOAT1-4, FLOAT16_2,
FLOAT16_4, HEND3N, DEC3N, UDEC3, UDEC3N, SHORT2, SHORT2N, SHORT4, SHORT4N, USHORT2N, USHORT4N,
UBYTE4, UBYTE4N, D3DCOLOR.

| VERTEXFORMAT_ | value | GPU fmt | bytes | swap unit | sign | num | swizzle (xyzw) | raw IA format (universal fetch) | typed DXGI (fast path) | typed Vk |
|---|---|---|---|---|---|---|---|---|---|---|
| FLOAT1 | 0x2C83A4 | 32_FLOAT | 4 | 4 | s | int | X001 | R32_UINT | R32_FLOAT | R32_SFLOAT |
| FLOAT2 | 0x2C23A5 | 32_32_FLOAT | 8 | 4 | s | int | XY01 | R32G32_UINT | R32G32_FLOAT | R32G32_SFLOAT |
| FLOAT3 | 0x2A23B9 | 32_32_32_FLOAT | 12 | 4 | s | int | XYZ1 | R32G32B32_UINT | R32G32B32_FLOAT | R32G32B32_SFLOAT |
| FLOAT4 | 0x1A23A6 | 32_32_32_32_FLOAT | 16 | 4 | s | int | XYZW | R32G32B32A32_UINT | R32G32B32A32_FLOAT | R32G32B32A32_SFLOAT |
| INT1 | 0x2C83A1 | 32 | 4 | 4 | s | int | X001 | R32_UINT | R32_SINT | R32_SINT |
| INT2 | 0x2C23A2 | 32_32 | 8 | 4 | s | int | XY01 | R32G32_UINT | R32G32_SINT | R32G32_SINT |
| INT4 | 0x1A23A3 | 32_32_32_32 | 16 | 4 | s | int | XYZW | R32G32B32A32_UINT | R32G32B32A32_SINT | R32G32B32A32_SINT |
| UINT1 | 0x2C82A1 | 32 | 4 | 4 | u | int | X001 | R32_UINT | R32_UINT | R32_UINT |
| UINT2 | 0x2C22A2 | 32_32 | 8 | 4 | u | int | XY01 | R32G32_UINT | R32G32_UINT | R32G32_UINT |
| UINT4 | 0x1A22A3 | 32_32_32_32 | 16 | 4 | u | int | XYZW | R32G32B32A32_UINT | R32G32B32A32_UINT | R32G32B32A32_UINT |
| INT1N | 0x2C81A1 | 32 | 4 | 4 | s | norm | X001 | R32_UINT | - | - |
| INT2N | 0x2C21A2 | 32_32 | 8 | 4 | s | norm | XY01 | R32G32_UINT | - | - |
| INT4N | 0x1A21A3 | 32_32_32_32 | 16 | 4 | s | norm | XYZW | R32G32B32A32_UINT | - | - |
| UINT1N | 0x2C80A1 | 32 | 4 | 4 | u | norm | X001 | R32_UINT | - | - |
| UINT2N | 0x2C20A2 | 32_32 | 8 | 4 | u | norm | XY01 | R32G32_UINT | - | - |
| UINT4N | 0x1A20A3 | 32_32_32_32 | 16 | 4 | u | norm | XYZW | R32G32B32A32_UINT | - | - |
| D3DCOLOR | 0x182886 | 8_8_8_8 | 4 | 4 | u | norm | ZYXW | R8G8B8A8_UINT | B8G8R8A8_UNORM | B8G8R8A8_UNORM |
| UBYTE4 | 0x1A2286 | 8_8_8_8 | 4 | 4 | u | int | XYZW | R8G8B8A8_UINT | R8G8B8A8_UINT | R8G8B8A8_UINT |
| BYTE4 | 0x1A2386 | 8_8_8_8 | 4 | 4 | s | int | XYZW | R8G8B8A8_UINT | R8G8B8A8_SINT | R8G8B8A8_SINT |
| UBYTE4N | 0x1A2086 | 8_8_8_8 | 4 | 4 | u | norm | XYZW | R8G8B8A8_UINT | R8G8B8A8_UNORM | R8G8B8A8_UNORM |
| BYTE4N | 0x1A2186 | 8_8_8_8 | 4 | 4 | s | norm | XYZW | R8G8B8A8_UINT | R8G8B8A8_SNORM | R8G8B8A8_SNORM |
| SHORT2 | 0x2C2359 | 16_16 | 4 | 2 | s | int | XY01 | R16G16_UINT | R16G16_SINT | R16G16_SINT |
| SHORT4 | 0x1A235A | 16_16_16_16 | 8 | 2 | s | int | XYZW | R16G16B16A16_UINT | R16G16B16A16_SINT | R16G16B16A16_SINT |
| USHORT2 | 0x2C2259 | 16_16 | 4 | 2 | u | int | XY01 | R16G16_UINT | R16G16_UINT | R16G16_UINT |
| USHORT4 | 0x1A225A | 16_16_16_16 | 8 | 2 | u | int | XYZW | R16G16B16A16_UINT | R16G16B16A16_UINT | R16G16B16A16_UINT |
| SHORT2N | 0x2C2159 | 16_16 | 4 | 2 | s | norm | XY01 | R16G16_UINT | R16G16_SNORM | R16G16_SNORM |
| SHORT4N | 0x1A215A | 16_16_16_16 | 8 | 2 | s | norm | XYZW | R16G16B16A16_UINT | R16G16B16A16_SNORM | R16G16B16A16_SNORM |
| USHORT2N | 0x2C2059 | 16_16 | 4 | 2 | u | norm | XY01 | R16G16_UINT | R16G16_UNORM | R16G16_UNORM |
| USHORT4N | 0x1A205A | 16_16_16_16 | 8 | 2 | u | norm | XYZW | R16G16B16A16_UINT | R16G16B16A16_UNORM | R16G16B16A16_UNORM |
| UDEC3 | 0x2A2287 | 2_10_10_10 | 4 | 4 | u | int | XYZ1 | R32_UINT | R10G10B10A2_UINT | A2B10G10R10_UINT_PACK32 |
| DEC3 | 0x2A2387 | 2_10_10_10 | 4 | 4 | s | int | XYZ1 | R32_UINT | - | - |
| UDEC3N | 0x2A2087 | 2_10_10_10 | 4 | 4 | u | norm | XYZ1 | R32_UINT | R10G10B10A2_UNORM | A2B10G10R10_UNORM_PACK32 |
| DEC3N | 0x2A2187 | 2_10_10_10 | 4 | 4 | s | norm | XYZ1 | R32_UINT | - | - |
| UDEC4 | 0x1A2287 | 2_10_10_10 | 4 | 4 | u | int | XYZW | R32_UINT | R10G10B10A2_UINT | A2B10G10R10_UINT_PACK32 |
| DEC4 | 0x1A2387 | 2_10_10_10 | 4 | 4 | s | int | XYZW | R32_UINT | - | - |
| UDEC4N | 0x1A2087 | 2_10_10_10 | 4 | 4 | u | norm | XYZW | R32_UINT | R10G10B10A2_UNORM | A2B10G10R10_UNORM_PACK32 |
| DEC4N | 0x1A2187 | 2_10_10_10 | 4 | 4 | s | norm | XYZW | R32_UINT | - | - |
| UHEND3 | 0x2A2290 | 10_11_11 | 4 | 4 | u | int | XYZ1 | R32_UINT | - | - |
| HEND3 | 0x2A2390 | 10_11_11 | 4 | 4 | s | int | XYZ1 | R32_UINT | - | - |
| UHEND3N | 0x2A2090 | 10_11_11 | 4 | 4 | u | norm | XYZ1 | R32_UINT | - | - |
| HEND3N | 0x2A2190 | 10_11_11 | 4 | 4 | s | norm | XYZ1 | R32_UINT | - | - |
| UDHEN3 | 0x2A2291 | 11_11_10 | 4 | 4 | u | int | XYZ1 | R32_UINT | - | - |
| DHEN3 | 0x2A2391 | 11_11_10 | 4 | 4 | s | int | XYZ1 | R32_UINT | - | - |
| UDHEN3N | 0x2A2091 | 11_11_10 | 4 | 4 | u | norm | XYZ1 | R32_UINT | - | - |
| DHEN3N | 0x2A2191 | 11_11_10 | 4 | 4 | s | norm | XYZ1 | R32_UINT | - | - |
| FLOAT16_2 | 0x2C235F | 16_16_FLOAT | 4 | 2 | s | int | XY01 | R16G16_UINT | R16G16_FLOAT | R16G16_SFLOAT |
| FLOAT16_4 | 0x1A2360 | 16_16_16_16_FLOAT | 8 | 2 | s | int | XYZW | R16G16B16A16_UINT | R16G16B16A16_FLOAT | R16G16B16A16_SFLOAT |
| COLOR | 0x014C86 | 8_8_8_8 | 4 | 4 | u | norm | WZYX | R8G8B8A8_UINT | - | - |

Semantics of the decode (what Xenos delivers to the shader, reproduced by the wrapper): normalized
unsigned n-bit = v / (2^n - 1); normalized signed = max(v / (2^(n-1) - 1), -1); integer formats are
converted to float values; missing components follow the swizzle (0 or 1).
`VERTEXFORMAT_COLOR` (swizzle WZYX, not used by the game) decodes through the same generic path.

### 2.4 State values

All state objects store Xbox D3D9 enum values **[code]** (`statesinternal.h`, `stateparams.h`).
Tables are in `re_pc_format_tables.h`.

| Xbox value | D3D12 | Vulkan |
|---|---|---|
| Blend factor `D3DBLEND`: 0 ZERO, 1 ONE, 4 SRCCOLOR, 5 INVSRCCOLOR, 6 SRCALPHA, 7 INVSRCALPHA, 8 DESTCOLOR, 9 INVDESTCOLOR, 10 DESTALPHA, 11 INVDESTALPHA, 12 BLENDFACTOR, 13 INVBLENDFACTOR, 14 CONSTANTALPHA, 15 INVCONSTANTALPHA, 16 SRCALPHASAT | `D3D12_BLEND` 1, 2, 3, 4, 5, 6, 9, 10, 7, 8, 14, 15, 20, 21, 11 | `VkBlendFactor` 0, 1, 2, 3, 6, 7, 4, 5, 8, 9, 10, 11, 12, 13, 14 |
| Blend op: 0 ADD, 1 SUBTRACT, 2 MIN, 3 MAX, 4 REVSUBTRACT | `D3D12_BLEND_OP` 1, 2, 4, 5, 3 | `VkBlendOp` 0, 1, 3, 4, 2 |
| Compare `D3DCMPFUNC` 0..7 NEVER, LESS, EQUAL, LESSEQUAL, GREATER, NOTEQUAL, GREATEREQUAL, ALWAYS (depth, stencil, alpha test) | value + 1 | value |
| Stencil op 0..7 KEEP, ZERO, REPLACE, INCRSAT, DECRSAT, INVERT, INCR, DECR | value + 1 | value |
| Cull word (`RasterizerState::cullmode`): bits 0-1 0 none / 1 front / 2 back, bit 2 = front face clockwise | `CullMode` NONE / FRONT / BACK, `FrontCounterClockwise = !bit2` | `cullMode` 0 / FRONT_BIT / BACK_BIT, `frontFace` = bit2 ? CLOCKWISE : COUNTER_CLOCKWISE |
| Fill `D3DFILLMODE`: 0 solid, 0x25 wireframe, 1 point | SOLID, WIREFRAME, WIREFRAME (no point fill) | FILL, LINE, POINT |
| Address `D3DTADDRESS`: 0 WRAP, 1 MIRROR, 2 CLAMP, 3 MIRRORONCE, 6 BORDER, 4 / 5 / 7 half-border variants | WRAP, MIRROR, CLAMP, MIRROR_ONCE, BORDER; 4 and 7 as BORDER / MIRROR_ONCE, 5 as MIRROR_ONCE | REPEAT, MIRRORED_REPEAT, CLAMP_TO_EDGE, MIRROR_CLAMP_TO_EDGE (needs `samplerMirrorClampToEdge`, else CLAMP_TO_EDGE), CLAMP_TO_BORDER |
| Filter `D3DTEXF`: 0 point, 1 linear, 4 anisotropic; mip 2 = none | `D3D12_FILTER` built from min / mag / mip; aniso = `ANISOTROPIC` with `maxAnisotropy`; mip none = `MaxLOD 0` | `VkFilter` / `VkSamplerMipmapMode`; `anisotropyEnable`; mip none = `maxLod 0.25` |
| Border colour: 0 black (0,0,0,0), 1 white | `BorderColor` | `FLOAT_TRANSPARENT_BLACK` / `FLOAT_OPAQUE_WHITE` |
| Colour write mask: 1 R, 2 G, 4 B, 8 A | same bits | same bits |
| Depth bias (`depthbias`, `slopescaledepthbias` are float bits) | `DepthBias = bias * 2^24` (D24) , `SlopeScaledDepthBias` | `depthBiasConstantFactor` the same units, `depthBiasSlopeFactor` |
| Alpha test (`alphatestenable`, `alphafunc`, `alpharef`) | none: pixel-shader wrapper (5.2) | same |
| Alpha to mask | `AlphaToCoverageEnable` | `alphaToCoverageEnable` |
| Two-sided stencil (`ccw_*`, `twosidedstencilmode`) | `FrontFace` / `BackFace` in the depth-stencil desc, chosen by the front-face bit; one reference and mask pair (assert the ccw ones are equal) | `front` / `back` `VkStencilOpState` (separate ref and masks allowed) |
| Hi-Z, Hi-stencil, high precision blend, GPR allocation, predication | ignored | ignored |
| `primitiveResetEnable` / `Index` | strip cut value 0xFFFF / 0xFFFFFFFF only (assert the index matches the index width) | `primitiveRestartEnable` |
| `multisampleantialias`, `multisamplemask` | sample mask | sample mask |
| `scissortestenable` | 0 = scissor set to the full target | same |

### 2.5 Y direction, depth range, winding

Depth range is 0..1 on Xbox, D3D12 and Vulkan. D3D12 matches D3D9 for y. On Vulkan the RHI uses a
negative-height viewport (as rexglue's Vulkan back end does), so clip space and winding match
D3D and no shader or cull change is needed.

Pixel centres: Xbox D3D9 with `halfpixeloffset == 0` has pixel centres at integer coordinates;
D3D12 and Vulkan have them at .5. The game compensates by hand in post-FX (`GetHalfPixelOffset()`
is added to UVs, `PostProcessor.cpp:158,1068,1279,1668,1719,1831`). To keep those sums right the
PC target reproduces the D3D9 rasterisation rule: the vertex shader wrapper adds
`(+1/width, -1/height) * w` in NDC to the clip position when `halfpixeloffset == 0` (constant
`ndcOffset`, updated when the viewport or the state changes): D3D9 pixel i samples the primitive at
screen coordinate i, D3D12 at i + 0.5, so the geometry moves half a pixel right and down. (Until
2026-11-20 it moved left / up: every post-FX pass shifted one target pixel up-left; docs/postfx_verification.md 6.)

### 2.6 Primitive types

| `PrimitiveType` | Host |
|---|---|
| 1 POINTS, 2 LINES, 3 LINESTRIP, 4 TRIANGLES, 6 TRIANGLESTRIPS | native topologies |
| 5 TRIANGLEFAN | index remap to a triangle list: non-indexed fans use a shared static fan index buffer (0, i, i+1); indexed fans build the remapped indices in the frame index ring |
| 13 QUADS (fonts `font.cpp:553-592`, `SimpleDraw::Draw_QuadList`, 3 named uses) | triangle list, 6 indices per quad (0 1 2, 0 2 3). Non-indexed: a shared static quad index buffer (16-bit up to 16383 quads, a 32-bit one beyond). Indexed: remap in the frame index ring. |
| 8 RECTS | not named by game code. If a census finds it in arenas or DirectDraw: CPU expansion of each 3-vertex rectangle to 2 triangles with the fourth corner = v0 + v2 - v1 per attribute, valid for the screen-space use it has. Until then: assert. |
| 16-18 patches | unsupported |

---

## 3. The RW4w32 renderengine ABI

Header: `port\renderengine_pc\include\rw4w32_abi.h`. Format names: **RW4w32** (magic
`\x89RW4w32\0\r\n\x1a\n`, the tag real PC RenderWare 4 uses) and later **RW4w64**.

### 3.1 Rules

1. Every object keeps its Xbox size and alignment under RW4w32, and a pointer sits where the Xbox
   object had its pointer or arena id. Main memory of an arena is converted field by field in
   place; ids, dictionary entries and sizes of main-memory objects do not change.
2. Pointer fields are `RwPtr<T>` (`RW4_PTR(T)` in C). In the file a pointer field holds exactly
   what the Xbox field held unfixed: an arena object id, an offset, or 0 for run-time fields. The
   fixup callbacks keep their Xbox shape (`ReplaceIdWithObject` on the same fields).
   `RW4_ABI_POINTER_BITS=64` widens them; the header asserts both sets of sizes.
3. No Xbox SDK bitfield structs. Verified **[code]** that the Xbox compiler allocates bitfields from
   the least significant bit (`texture.py` decodes `DataFormat = d1 & 0x3F`, `BaseAddress = d1 >> 12`,
   matching the declaration order in `d3d9gpu.h:2516-2589`), so "swap the dword, then shift and
   mask" is the whole rule. The remark in `survey_assets.md` section 3 that the bitfield order
   differs between compilers does not apply: both are MSVC, both LSB-first.
4. Only the GPU-data base resource is rebuilt (texture payload sizes change, vertex and index
   blocks keep their sizes). The converter rewrites the dictionary `ptr` / `size` of those entries,
   the arena's resource descriptor for that class, and the matching `.xst` / `.toc` descriptor
   (`ProcessArena` asserts they agree).
5. Relation to real PC RW4 (Spore, `survey_spore_reference.md`): same container (header, 0x18
   dictionary entries, ids resolved through `IdToObject`, raw data in separate base-resource
   objects). The object types differ because Spore uses the older `rw::graphics` classes (Raster
   0x20003, 0x1C-byte vertex/index buffers); Skate's arenas contain `renderengine` types
   (0x200E8...), which never shipped on PC. We keep the renderengine type ids and sizes. A `.rw4`
   has 4 base-resource descriptors like Spore (Arena 0x98; xbox2 has 5, Arena 0xAC), and "the
   GPU-data resource" is PC class 1, dictionary type id 0x10030 (Xbox: PHYSICAL, class 2,
   0x10031); see `docs/DECISIONS.md` 2026-11-18 and `RW4_PC_GPU_DATA_*` in the ABI header.
6. Relation to the Burnout port: it also keeps the 40-byte vertex buffer header, 36-byte index
   buffer header, 52-byte surface header and the 0x14-byte ProgramBuffer header with a
   console-identical constant table, and converts textures offline to tight little-endian mips.
   The differences here are the DDS header in front of the pixels (user requirement) and GPU-side
   vertex decode.

### 3.2 The 22 registered types

`renderengine::RegisterArenaReadCallbacks()` (`rwgdevicecommon.cpp:50-72`) registers 21 types and
`MeshHelper::RegisterArenaReadCallbacks` the 22nd. "In data" = expected in shipped arenas per the
surveys; the converter's type census must confirm it.

| # | Type (id) | In data | Xbox layout (offset: field) | RW4w32 layout and what the converter writes |
|---|---|---|---|---|
| 1 | Texture (0x200E8) | yes | 52 bytes. 0x00 Common, 0x04 ReferenceCount, 0x08 Fence, 0x0C ReadFence, 0x10 Identifier, 0x14 BaseFlush, 0x18 MipFlush, 0x1C-0x33 `GPUTEXTURE_FETCH_CONSTANT` (d0: sign/clamp/pitch/tiled; d1: DataFormat:6, Endian:2, ..., BaseAddress:20 = pixel object id; d2: size; d3: swizzle/filters; d4: mip range; d5: Dimension:2, PackedMips:1, MipAddress:20) | `Rw4Texture`, **28 bytes, the Burnout Paradise PC renderengine::Texture**: 0x00 **data = object id of the raw texture data** (run: address), 0x04 texture (0; run: RHI texture), 0x08 reserved (0; run: PC target flag word, `re_pc_texture.h`), 0x0C u16 pool (1 = MANAGED), 0x0E/0x0F usage bytes (0), 0x10 format = **PC D3DFORMAT** (FOURCC for DXTn; `g_rw4TextureFormats` maps D3DFORMAT / Xbox PixelFormat / DXGI), 0x14 u16 width, 0x16 u16 height, 0x18 u8 depth, 0x19 u8 mipLevels, 0x1A u8 type (`RW4_TEXTYPE_*`: 0 2D, 1 cube, 2 volume), 0x1B u8 flags (0 in files). Data: no header; per cube face all mips largest first, volume levels hold their slices, tight rows; size = `Rw4TextureDataSize`. GetDesc / format queries translate back to the Xbox PixelFormat. See 3.3. |
| 2 | VertexBuffer (0x200EA) | yes | 40 bytes. 0x00-0x17 D3DResource, 0x18 fetch d0 (Type:2, BaseAddress:30 = vertex data object id), 0x1C fetch d1 (Endian:2, Size:24), 0x20 m_bufferSize, 0x24 m_type | `Rw4VertexBuffer`, **16 bytes (Burnout PC)**: 0x00 **data = object id** (run: address), 0x04 buffer (0; run: RHI buffer), 0x08 bufferSize, 0x0C reserved (0; run: PC target flag word). The dropped Xbox fields are constant in all 37,676 shipped buffers (converter checks). Data: same offsets and stride, each element in its PC D3DDECLTYPE encoding; HEND3N re-encoded in place as DEC3N. |
| 3 | IndexBuffer (0x200EB) | yes | 36 bytes. 0x00 Common (INDEX32 0x80000000, endian bits 0x60000000), 0x04-0x17, 0x18 Address = id, 0x1C Size, 0x20 m_numIndices | `Rw4IndexBuffer`, **16 bytes (Burnout PC)**: 0x00 numIndices, 0x04 **data = object id**, 0x08 buffer (0; run: RHI buffer), 0x0C flags (`RW4_INDEXBUFFER_FLAG_INDEX32` = bit 0; run: also the PC target flag bits). Data: little-endian 16- or 32-bit. The remap table of a mesh is an IndexBuffer too. |
| 4 | VertexDescriptor (0x200E9) | yes | 16 + 16n + n bytes. 0x00 D3DVertexDeclaration*, 0x04 m_typesFlags, 0x08 u16 m_numElements, 0x0A s16 m_refCount, 0x0C u16 m_instanceStreams, 0x0E pad, 0x10 Element[n] {u16 stream, u16 offset, u32 format, u8 method, usage, usageIndex, type, u32 elementClass}, then n stride bytes | `Rw4VertexDescriptor`, **16 + 16n bytes (Burnout PC)**: 0x00 unknown0 = 1, 0x04 declaration (0; run: input-layout record), 0x08 typesFlags, 0x0C u8 numElements, 0x0D u8 numStreams, 0x0E u16 addressHash (run: the PC target keeps the reference count here); `Rw4VertexElement[n]` {u8 stream, u8 vertexSize (the stream stride), u16 offset, u8 type = **PC D3DDECLTYPE**, 3 pad, u8 method, usage, usageIndex, indexedUsage (Xbox Element::type), u32 elementClass}; no stride bytes. Xbox VertexFormat <-> D3DDECLTYPE via `g_rw4DeclTypes` (HEND3N -> DEC3N). Run-time descriptors built from Xbox VERTEXFORMAT_* codes map through it in `VertexDescriptor::Initialize`; `GetParameters` maps back. Vertex program binding turns each element type into the Xbox fetch code the shader decode (`re_decode`) takes (DEC3N = 2_10_10_10 path). |
| 5 | MeshHelper (0x20081) | yes | 8 + 4k: m_numIndexBuffers, m_numVertexBuffers, void* m_buffers[k] (ids) | Identical; swap all dwords. |
| 6 | DrawIndexedParameters (0x200E5) | yes | 16: primType, baseVertexIndex, startIndex, indexCount | Identical; swap. primType keeps D3DPRIMITIVETYPE values (2.6). |
| 7 | DrawParameters (0x200E6) | yes | 12: primType, startVertex, vertexCount | Identical; swap. |
| 8 | DrawInstancedParameters (0x200F9) | unlikely | 20: startVertex, instanceVertexCount, startInstance, instanceCount, primitiveType | Identical; swap. |
| 9 | DrawIndexedInstancedParameters (0x200FA) | unlikely | 24: startIndex, instanceIndexCount, instanceCount, startInstance, baseVertexIndex, primitiveType | Identical; swap. |
| 10 | ClearColorParameters (0x200E3) | unlikely | 16, 16-aligned: float r, g, b, a | Identical; swap 4 floats. |
| 11 | ClearDepthStencilParameters (0x200E4) | unlikely | 12: flags, depthValue, stencilValue | Identical; swap. |
| 12 | ProgramBuffer (0x200EC) | no (shaders are `.vsh.o` / `.psh.o` assets) | 20-byte header: 0x00 m_type, 0x04 u16 m_numParameters, 0x08 m_cachedPartSize, 0x0C m_physicalPartSize, 0x10 m_physicalPart (id); then cached part (D3D shader object), then constant table {char* name (offset from the table), u8 index, u8 dataType, u8 numConstants, pad}[n] + names | Same header. Cached part = `Rw4ProgramCachedPC`, physical part = `RWSH` container, constant table identical in shape. The converter fails loudly on this type: an arena shader would have to be recompiled, and none ship. |
| 13 | ProgramVariableHandle (0x200F8) | no | 4 bytes: index, dataType, programType, numConstants | Identical; no swap (bytes). |
| 14 | ProgramVariableBuffer (0x200EE) | no | 20: dataType, numConstants, programType, bufferOffset, buffer (id) | Identical; swap; the value block is float4s. |
| 15 | ProgramVariableState (0x200EF) | no | 16: programBuffer (id), programVariableBuffer (id), programType, u16 index, u16 numConstants | Identical; swap. |
| 16 | VertexProgramState (0x200F7) | no (created at run time, 5 sites) | 40 + cached part: 0x00 physicalPart, 0x04 physicalPartSize, 0x08 cachedPartSize, 0x0C u8 instanceStrides[16], 0x1C originalVertexDescriptor (id), 0x20 originalVertexProgram (id), 0x24 refCount | Same header; cached part = `Rw4VertexBindingPC`; physical part unused. Converter: fail loudly. |
| 17 | SamplerState (0x200F1) | possible | 32: float mipmaplodbias, float anisotropybias, 20 packed bytes (addressU/V/W, clamppolicy, mipfilter, h/v gradient bias, bordercolor, forcebcwtomax, trilinearthreshold, min/minZ/mag/magZ filter, separatezfilterenable, maxanisotropy, max/min mip level, srgbtexture, pad), refCount | Identical. Swap the two floats and refCount; **not** the 20 bytes. |
| 18 | BlendState (0x200F4) | possible | 76: D3DBLENDSTATE blend[4] (one packed dword each), colorWriteEnable x4, alphaToMaskOffsets, blendFactor, alphaToMaskEnable, highPrecisionBlendEnable x4, alphafunc, alphatestenable, alpharef, refCount | Identical; swap 19 dwords. The packed blend word reads the same after the swap (`RW4_BLEND_*` macros). |
| 19 | DepthStencilState (0x200F5) | possible | 96: 23 dwords (zfunc ... histencilwriteenable) + refCount | Identical; swap. |
| 20 | RasterizerState (0x200F6) | possible | 52: 12 dwords (fillmode ... primitiveResetIndex) + refCount | Identical; swap. |
| 21 | RenderTargetState (0x200F3) | no | 24: D3DSurface* depth, D3DSurface* rt[4] (ids), refCount | Identical; swap. Converter: fail loudly (pixel buffers are never in arenas). |
| 22 | StateBuffer (0x200ED) | no | `rw::datacontainer::Buffer` + m_bufferSize + m_refCount, token stream with embedded ids | Not converted: fail loudly. Only rwaudiocore references the class. |

`PixelBuffer` (id 0x200E7) has arena callbacks declared but is not registered; it is run-time only.
Its PC layout (`Rw4PixelBuffer`, still 52 bytes) is in the header for completeness.

### 3.3 Texture: raw pixel data and GPU creation

(Revised 2026-11-18: authentic PC files. The earlier DDS-image payload is gone.)

**What the converter writes.** For each Texture object: decode the Xbox header (dimension, size,
mip range, format, endian, tiled, packed mips), untile and unpack (same rules as Xenia and
`SkateToolkit\skate_toolkit\formats\texture.py`), byte-swap by the endian field, transcode the few
`C` formats of 2.2, and

- replace the 52-byte Xbox `D3DBaseTexture` by the 28-byte PC `renderengine::Texture`
  (`Rw4Texture`, layout of Burnout Paradise PC): `data` = the pixel object's id (the id the Xbox
  header had), `pool` = 1 (MANAGED), `format` = PC `D3DFORMAT` (`g_rw4TextureFormats`: DXT1/DXT5
  as FOURCC, L8 = 50, A8R8G8B8 = 21, ...), width, height, depth (volume, else 1), mipLevels,
  type (0 2D, 1 cube, 2 volume), flags 0;
- replace the pixel object (GPU-data class 1, type 0x10030, alignment 16) by the raw data, no
  header: per cube face all mips largest first (D3D9 managed-texture / PS3 RW4 / D3D12
  subresource order), each level rows of blocks tightly packed, a volume level all its depth
  slices. Its size is `Rw4TextureDataSize(texture)`, exactly.

What was in the Xbox header and is not in the PC object: the tiled bit (PC has no tiling; the
API treats PIXELFORMAT_X and PIXELFORMAT_LIN_X alike), the default sampler bits of fetch dword 3
(one value, 0x00000D10, in 58,035 of 58,037 shipped textures; samplers come from SamplerState),
D3DResource run-time words. `Texture::GetFormat()` maps `format` back to the first matching Xbox
`PixelFormat` row.

**Fixup on PC** (`Texture::Fixup`, same signature):

1. `data = IdToObject(data.raw)`; assert the object's size equals `Rw4TextureDataSize`.
2. Set `RW4_RES_GPU_PENDING` and push the texture on the device's upload queue (lock-free MPSC;
   fixup runs on the loader thread).
3. The render thread drains the queue at `FrameBegin` within a per-frame byte budget, and
   unconditionally for a texture that is bound while still pending: create the RHI texture
   (`g_rw4TextureFormats[format].dxgi` -> RHI format, type, size, mips), copy each subresource
   from `data` at its running offset through the upload ring (`CopyBufferToTexture`, row pitch
   aligned to 256 as the RHI requires), create the default view with the swizzle of the Xbox
   format's row in `g_rePcPixelFormats`, store the RHI texture in `texture` (the view in a side
   table or `reserved`), clear the pending state.
4. `Texture::Destruct` / arena unload: `Device::UnSetResource`, then deferred destruction of the
   RHI objects (they die when the current submission completes).

Run-time textures (`Texture::Initialize` with parameters: fonts, video planes, colour cube, world
shadow, post-FX targets): `GetResourceDescriptor` asks the GPU-data class for
`Rw4TextureDataSize` bytes unless `FLAG_DONTALLOCATE` / renderable, in the same raw layout. So
every texture with CPU-side pixels has the same shape, `Lock` always returns `data + level
offset` with `stride` = tight row pitch, and `Unlock` re-queues that level. Renderable textures
have no CPU copy (`data = 0`); `Lock(LOCK_READ)` on them is a read-back.

Memory note for the 32-bit build **[open]**: the pixel data stays in RAM next to the GPU copy. That
doubles texture memory inside a 2-4 GB address space. Stage 1 keeps it (simple, `Lock` works on
everything). The planned follow-up is to let the asset manager decommit the GPU-data resource of an
arena after upload when no object in it is lockable, and re-read it on device loss.

### 3.4 Vertex and index buffers

(Revised 2026-11-18: PC layouts of Burnout Paradise PC.)

Converter: pair every vertex buffer with its descriptor through pegasus `tRMeshData` and
`tRBlendShapeData` (stream s = MeshHelper vertex buffer s; a buffer seen with two layouts or none
is an error); swap each element by its unit; re-encode HEND3N as DEC3N; then write

- VertexDescriptor: PC `renderengine::VertexDescriptor` (`Rw4VertexDescriptor`): u32 1,
  declaration pointer 0, typesFlags (Xbox m_typesFlags), u8 numElements, u8 numStreams, u16
  hash 0; per element u8 stream, u8 vertexSize (the stream's stride), u16 offset, u8 PC
  `D3DDECLTYPE` (`g_rw4DeclTypes`), method, usage, usageIndex, indexedUsage (Xbox
  Element::type), u32 elementClass. Instance streams must be 0 (they are in all shipped data);
- VertexBuffer: `Rw4VertexBuffer` {data id, buffer 0, bufferSize, 0}; the converter refuses a
  buffer that is not static / 8in32 (all shipped ones are);
- IndexBuffer: `Rw4IndexBuffer` {numIndices, data id, buffer 0, flags (bit 0 = 32-bit)};
  16-bit indices swapped.

PC fixup: `data = IdToObject(data.raw)`, queue. The render thread suballocates static buffers
from pooled RHI buffers (a geometry pool with submission-gated reuse of freed ranges, as both
Spore's shared pooled buffers and Burnout's `GeometryBufferPool` do) and records the RHI buffer
in `buffer` and the offset in `reserved` (vertex buffers) or a side table. Dynamic buffers are
covered in 6.4. Vertex input layouts come from the PC `D3DDECLTYPE` codes directly (all shipped
types have DXGI / Vulkan equivalents except DEC3N, which needs the shader-side decode of 2.3).

---

## 4. Frame and render-target model

### 4.1 PixelBuffer = render target

| Xbox | PC |
|---|---|
| `PixelBuffer::Initialize(params{type, flags, width, height, format, multiSampleType})` creates an EDRAM surface header | Fills `Rw4PixelBuffer`; the RHI texture is created on first use as a render target or depth target of that size, format (2.2) and sample count. |
| `FLAG_DONTALLOCATE` + `Xbox2SetBaseEDRAM(base)`: the game places surfaces in the 10 MB EDRAM by hand (`PostProcessor.cpp:346,361,389,390`: bases 0, 1024, 1536) | No placement. `edramBase` is kept as an **alias key**: two pixel buffers with equal (base, type, format class, width, height, samples) share one RHI texture. That preserves deliberate reuse (the same depth surface used by two targets) and nothing else. **[open]** whether any pass relies on aliasing between *different* sizes or formats, for example reading depth left by a previous target at the same base; `PostProcessor.cpp` must be read for that before stage 5. |
| `Xbox2SetBaseHierarchicalZ` | stored, ignored |
| `SetUseSystemMemory(true)` (32x16 bloom targets) | ignored |
| The 1x / 2x / 4x triple of pixel buffers per `postfx::Target` (`rwgpfxrendertarget.cpp:123-150`) | Kept: three `PixelBuffer` objects, each a full-size render target with its own sample count. Only the selected one is ever created on the GPU (lazy creation). |
| `colorExpBias` | ignored (7e3 / fixed-point EDRAM formats are float on PC) |

### 4.2 Resolve

`PixelBuffer::Xbox2ResolveTo(tex, ...)` and the shim's `D3DDevice::Resolve(flags, srcRect, tex,
dstPoint, ...)` share one implementation, `pc::ResolveTo`:

| Source | Operation |
|---|---|
| colour, 1 sample | copy region render target -> texture |
| colour, 2 or 4 samples, `ALLFRAGMENTS` | MSAA resolve (`ResolveSubresource` / `vkCmdResolveImage`); integer or non-resolvable formats fall back to a resolve shader |
| depth, 1 sample | copy region depth -> depth texture (same typeless format) |
| depth, multisampled, `FRAGMENT0` | full-screen pass writing `SV_Depth` from sample 0 |
| then `D3DRESOLVE_CLEARRENDERTARGET` / `CLEARDEPTHSTENCIL` | clear the source afterwards; copy first, clear second (the Burnout port found the order matters) |

Destination textures of resolves are created with render-target or depth-stencil usage
(`Texture::FLAG_RENDERABLE`, or discovered on the first resolve into them, which recreates the RHI
texture once). Formats: `G16R16_EDRAM` -> `G16R16` is a same-format copy on PC.

A later optimisation, not needed for correctness: when a texture is only ever the resolve
destination of one single-sample pixel buffer of the same size, render straight into the texture
and make the resolve a no-op.

### 4.3 Tiling and MSAA

`BeginTiling` / `EndTiling` / `SetPredication` do nothing except the clear `BeginTiling` implies.
`PostFX::SetRects` (`PostProcessor.cpp:285`) is the one place that encodes the 1280x720 tile plan
(4x = three 1280x256 tiles, 2x = two 640x720 tiles). The PC version fills all three tables with
`mNumRects = 1`, rectangle = (0, 0, W, H), viewport = W x H, where W x H is the render size. With
that, `RenderTarget::Begin`, `End` and `Resolve` run unchanged: the per-tile loop executes once and
resolves the full rectangle to (0, 0).

MSAA selection: the game's own switch stays (`kbMSAAMode`, default 4x, `PostProcessor.cpp:850-864`,
calling `RenderTarget::SetMSAAMode(1 / 2 / 4)`). A PC setting `re_msaa` (0 = game default, 1, 2,
4, 8) overrides the sample count inside `PixelBuffer` creation, clamped by
`GetSupportedSampleCount(format, n)`. Colour and depth of one target always get the same count.

### 4.4 Depth as a texture; the stencil alias

- Shadow map `m_pShadowMap_Z` (512x512, `SetUseDepthStencilAsTexture(true)`,
  `shadowmap_csm.cpp:75-84`) and the main depth target are D24S8 pixel buffers resolved into D24S8
  textures. On PC the texture is a depth-format resource with a shader view of the depth aspect
  (`R24_UNORM_X8_TYPELESS` / Vulkan depth aspect); shaders read depth from `.r`.
- `Target::CreateDepth` with `GetUseStencil()` creates an A8R8G8B8 texture and points it at the
  depth texture's memory (`m_pStencilTexture->Xbox2SetAddress(m_pTexture->Xbox2GetAddress())`,
  `rwgpfxrendertarget.cpp:190`). On Xbox that reinterprets the 24:8 bits as four colour bytes.
  The PC target marks the texture `RW4_RES_ALIAS` and gives it two views of the depth resource:
  depth aspect and stencil aspect. The post-FX shaders that consume it are among the 26
  microcode-only ones, so they are re-authored anyway (5.7) and read real depth / stencil there.
  The Burnout port met the same console idiom: its DOF shader rebuilt depth from three 8-bit
  channels with a dot product, replaced on PC by one read of `.r`.
  **Implemented (2026-11-19) the other way:** the mechanical post-FX translations keep the byte
  arithmetic, and re_pc binds an RGBA8 copy in the Xbox byte layout in the alias's place
  (`EnsureDepthBytes`, `DEPTHBYTES_PS` / `DEPTHBYTES_MS_PS` in final_pass.hlsl: x = depth bits 8..15,
  y = bits 0..7, z = stencil, w = bits 16..23), remade after every depth resolve into the owner; with
  MSAA from sample 0 of the multisampled source (D3D12's depth resolve drops the stencil plane).
  Before, the alias was the stencil view: the visual FX pass read garbage depth (far everywhere: the
  whole scene in the far colour matrix, nearly greyscale, and DOF-blurred).
- CSM colour path: 512x512 and 2048x512 `G16R16_EDRAM` targets resolved to `G16R16` textures:
  `R16G16_UNORM` on both sides. Xbox EDRAM 16_16 is fixed point with range -32..32, so it has
  about 11 bits in 0..1; UNORM16 on PC is more precise, and values outside 0..1 clamp on write
  instead of on resolve. If the variance terms ever need the wider range, `re_shadow_float`
  switches both to `R16G16_FLOAT`.

### 4.5 Present and gamma

Xbox: `Device::ShowPixelBuffer(GetBackBuffer())` resolves the back buffer to the front-buffer
texture and swaps; the display applies the gamma ramp set by `SetGammaRamp`.

PC: the back buffer is an off-screen colour target at render size. `ShowPixelBuffer` runs the
**final pass** to the swap-chain image: scale (bilinear; aspect-preserving letterbox when the
window aspect differs), then `out.rgb = LUT[in.rgb]` through the 256-entry ramp texture written by
the gamma shim (`xbox2graphicsman.cpp` builds four piecewise-linear ramps per display type; they
keep working as data). Then submit and present. `Xbox2SetPresentationInterval` /
`Parameters::SetNumVSyncToWait` map to the swap interval. The frame index and fences advance from
the RHI submission counter.

### 4.6 Resolution and aspect (hooks, not stage 1)

Three sizes, all reachable from `Device::Parameters`:

| Size | Where it comes from | Used by |
|---|---|---|
| Render size | `Parameters::backBufferWidth/Height` (stage 1: 1280x720) | back buffer, depth buffer, every `postfx::RenderTarget` sized from it |
| Window size | platform layer | final pass only |
| UI reference size | 1280x720 constant in Apt / HUD code | untouched in stage 1 |

Later: (a) arbitrary render size = feed the window size into `Parameters` and into the two
PostProcessor sites of 1.5; the bloom / DOF chains are already expressed as fractions of the main
size; `GetHalfPixelOffset()` derives from the target size. (b) aspect other than 16:9 or 4:3 = the
projection in `viewman.cpp` plus the FE layout, outside the renderer. (c) MSAA = 4.3.
`Device::Reset(parameters)` recreates the swap chain and the default buffers; game-owned targets
are recreated by the game as on Xbox video-mode changes **[open: check that PostFX can re-run its
init]**.

### 4.7 Smaller Xenos features

| Feature | PC |
|---|---|
| Hi-Z / Hi-stencil | none; state fields ignored |
| `SetShaderGPRAllocation` | none |
| Fences, `BlockUntilIdle`, `InvalidateGpuCache` on unlock | submission counters; unlock = mark dirty |
| Front buffer objects, `LockFrontBuffer` | read-back of the last final-pass input |
| PIX events (`PIXBeginNamedEvent` in `rwgdevice.cpp`, `rwgpfxrendertarget.cpp`, `shadowmap_csm.cpp`) | RHI debug markers |
| `D3DCALLBACK_IDLE` GPU profiling | immediate callback now, timestamp queries later |

---

## 5. Shaders

### 5.1 Inventory **[measured]**

`S\sk8\code\render\shaders\Source\xbox2`: 100 `.psh`, 59 `.vsh`, 2 `.hlsl` (`demo_shadow.hlsl`,
`textures.hlsl`: demo leftovers with `sampler_state` blocks), 7 `.h`. D3D9-style HLSL: global
uniforms, untyped `sampler` (273 declarations, plus 2 `samplerCUBE`, 1 `sampler3D`), `tex2D` 187
uses, `tex2Dlod` 12, `texCUBE` 2, `tex3D` 7, semantics POSITION / NORMAL / COLOR / TEXCOORD0-8 /
TANGENT / BINORMAL / BLENDINDICES / BLENDWEIGHT, permutation macros `SHADOWMAP`, `SHADOWMAPNEW`,
`SHADERDEBUG`.

dxc rejects this dialect as is: checked with `dxc.exe` 1.9: `tex2D` gives
"Unsupported intrinsic", `: COLOR` on a pixel shader return gives "invalid semantic 'COLOR' for ps
6.0", `register(cN)` on a global is ignored. So the sources go through a rewrite step. The rewritten
form was also compiled in this session to both DXIL and SPIR-V (constant cbuffer with
`packoffset`, texture + sampler pairs, the fetch-decode wrapper, the alpha-test wrapper).

### 5.2 Xenos-only and D3D9-only constructs, with the rewrite

Corrections to `survey_render.md`: there is **no `VPOS`, `VFACE` or `INDEX` semantic** in the
sources (the hits were comments such as `// NO VPOS` and variables named `vPos`), no `[isolate]`,
no `vfetch`, no memexport.

| Construct | Where | Rewrite |
|---|---|---|
| `asm { tfetch2D dst, uv, sampler, OffsetX = a, OffsetY = b }` (4 taps at +-0.5 texel) | `common_defines.h:205-210` `GetLightMap`, `common_lighting.h:17-54` (2 blocks) | Macro `RE_TFETCH2D_OFS(dst, uv, s, ox, oy)`: `s_t.Sample(s_s, uv + float2(ox, oy) / textureSize)` with the size from `GetDimensions`. The offsets are fractions of a texel, so the integer `Offset` argument of `Sample` cannot be used. |
| `asm { tfetch2D dst, uv, sampler }` | `common_lighting.h:83-105` | plain `Sample` |
| `asm { tfetch2D dst, uv, sampler, FetchValidOnly = true }` | `character_defines.h:184-203` | plain `Sample` (the option only suppresses fetches in killed pixels) |
| `asm { getCompTexLOD2D LOD.x, uv, sampler, AnisoFilter = max16to1 }` followed by `tex2Dlod(..., LOD - mipmap_control.x)` | `characternormalmap.psh`, `charactersimple.psh`, `characterspecref.psh`, `ghost_characternormalmap.psh`, `ghost_charactersimple.psh` | `LOD = s_t.CalculateLevelOfDetailUnclamped(s_s, uv)`. The whole idiom is a mip bias, so the cleaner equivalent is `s_t.SampleBias(s_s, uv, -mipmap_control.x)`; keep the literal form first and compare. |
| `float4x4 matVP : register(c0)` etc. | 16 files; `common_defines.h` c0-c20, `skining_impl.h` c19 (183 bone registers) and c220, simpledraw / font / minimap VS | `packoffset(cN)` inside the constant cbuffer (5.3) |
| Global uniforms without a register | all files | `packoffset` from the original CTAB (5.3) |
| `sampler x;` + `tex2D(x, uv)` / `tex2Dlod` / `texCUBE` / `tex3D` | all pixel shaders | `Texture2D x_t : register(tN); SamplerState x_s : register(sN);` and macros `tex2D(s, uv) s##_t.Sample(s##_s, uv)` and so on. This needs the first argument to be the sampler's name; a sampler passed as a function parameter needs the struct form `struct re_sampler2D { Texture2D t; SamplerState s; }`. The tool reports which files need it. |
| `sampler x = sampler_state { ... }` | the two demo `.hlsl` files | not compiled (no effect references them); otherwise drop the state block |
| `half`, `half3`, `half4x4` | everywhere | `#define half float` family (dxc treats `half` as float without `-enable-16bit-types`, so this is only for clarity) |
| VS output `: POSITION`; PS return `: COLOR` | all | `SV_Position`, `SV_Target`. A PS input struct that still lists the position gets it as `SV_Position`; the tool checks it is not read. |
| `bool` / `int` uniforms (5 and 35 files; most `int` are locals) | few | bits of `boolBits[]` / rows of `intRegs[]` in the system block, via `#define name ((re_bools[k >> 5] >> (k & 31)) & 1)` |
| `#if defined(rwgDEVICE_XBOX2)`, `_XBOX` | `demo_shadow.hlsl` | not compiled |
| Vertex inputs fetched in Xbox packed formats | every VS | generated wrapper `main` that decodes raw inputs and calls the original `main` (5.5) |
| D3D9 half-pixel rule, `viewportEnable = 0` | implicit | VS wrapper tail: `pos.xy = pos.xy * re_ndcScale.xy + re_ndcOffset.xy * pos.w` |
| Alpha test (render state on Xbox) | implicit | PS wrapper tail `re_alpha_coverage(color.a)` -> `SV_Coverage`: with a 1-sample target (`re_alphaTest.z` = 0) the console's test (`re_alpha_test`: compare with `re_alphaTest`, `discard`); with MSAA (z = sample count) the same compare at every sample, the alpha moved to the sample's position along `ddx_fine` / `ddy_fine`, as the coverage mask (cut-out edges smoothed like triangle edges, insides unchanged; docs/video_settings.md "MSAA"). Every material PS has it |
| Vertex-texture samplers (`D3DVERTEXTEXTURESAMPLER0` offset) | VS with samplers, if any | the VS has its own 4-entry texture table |
| D3D9 / Xbox intrinsic math: the Xbox compiler emits `sqrt`, `rsq` and `log` on the absolute value of the operand (retail `hair.psh.o`: `sqrt r0.x = abs(r0.x)`, `log r13.x = abs(r1.w)`), `pow` as `exp(y * log\|x\|)`, and `normalize(0)` is 0 (rsq(0) = inf, Xenos 0 * inf = 0); dxc gives NaN for all of these | every material shader (compiled from source) | `-D RE_XBOX_MATH` (build_shaders.py, not the post-FX programs): `re_prelude.hlsl` redefines `sqrt` / `rsqrt` / `log` / `log2` / `log10` / `pow` with `abs`, and `normalize(v)` as `v * (d > 0 ? rsqrt(d) : 0)`. Found on the hair (2026-11-29): `ward_anisotropic1` divides by `sqrt(dot(N, L) * dot(N, E))`, negative wherever light and eye are on different sides of a hair card; those pixels were NaN and drew black, so pedestrians' blonde / brown hair showed as black patches with only parts lit |

### 5.3 Constant binding

Engine behaviour to preserve **[code]**: `ProgramBuffer` exposes the CTAB; `cRECEffectResolver`
looks names up (`GetVariableHandleByName`, 53 uses, the only lookup game code uses) and stores the
register index; dispatch writes `float4`s at register indices through
`BeginShaderStates` / `Write` / `EndShaderStates`. Registers are per stage, 256 float registers each;
values set once (`matVP` at c0...) are relied on by every later shader, which is why the shared
ones are pinned.

PC scheme: **the float cbuffer is the register file.**

```hlsl
cbuffer RE_C : register(b0)            // one per stage; VS and PS each see their own at b0
{
    float4x4 matVP      : packoffset(c0);
    float4x4 matV       : packoffset(c4);
    float4   vViewPos   : packoffset(c16);
    float4   boneArray[183] : packoffset(c19);
    float4x4 matWorld   : packoffset(c220);
    float4   irradiance[9]  : packoffset(c31);   // example of a CTAB-assigned register
    ...
};
cbuffer RE_System : register(b1) { /* RePcSystemConstants */ };
```

`packoffset(cN)` is byte offset 16 x N, an array element or matrix row/column takes one register,
which is the D3D9 register rule. The device keeps `float c[2][256][4]` shadows with dirty ranges
and, per draw, copies `16 * floatRegCount` bytes per stage into the frame constant ring and binds
them by offset (root CBV / dynamic uniform buffer offset). Redundant uploads are skipped by
comparing against the last uploaded range, as the Burnout port's `ShaderConstantCache.h` does.

**Where the register numbers come from: the shipped Xbox shaders.** `render.big` holds the
compiled `.vsh.o` / `.psh.o` of every shader (318 files) and each contains the original CTAB. The
build tool reads that CTAB and emits the same register for every uniform, the same register
count, and the same matrix class (`row_major` when the CTAB says matrix rows, `column_major` for
matrix columns). The `RWSH` constant table lists exactly the CTAB's entries. Result: name lookups
succeed and fail for the same names as on Xbox, and every cross-shader assumption about registers
holds without analysing it. The Burnout port follows the same discipline and found matrix packing
to be the detail that breaks first. Fallback when no Xbox object exists for a source (new or
modified shader): pinned registers from the source, the rest first-fit above the highest pinned
one, default packing as in the source.

**[open]** confirm on a sample that the `.o` files in `render.big` were built from these sources
(318 = 159 x 2: which two variants), and read the matrix class out of one CTAB.

Samplers: CTAB sampler entries give the register; texture `tN` and sampler `sN` use the same N.
`Device::SetResource(texture, n)` and `SetState(samplerState, n)` fill slot n of the stage's
tables. Host sampler objects are cached by the 32-byte `Rw4SamplerState` content.

Binding plan (also in `re_pc_shader_blob.h`):

| HLSL register | Content | D3D12 root signature | Vulkan |
|---|---|---|---|
| b0, vertex | 256 float registers | root CBV, vertex visibility | set 0 binding 0, dynamic UBO |
| b0, pixel | 256 float registers | root CBV, pixel visibility | set 0 binding 1, dynamic UBO |
| b1 | `RePcSystemConstants` (ndc scale/offset, alpha test, fetch codes, bool bits, int registers) | root CBV, all | set 0 binding 2, dynamic UBO |
| t0-t25 / s0-s25, pixel | textures / samplers | two descriptor tables | set 1: bindings 0-25 sampled images, 32-57 samplers |
| t0-t3 / s0-s3, vertex | textures / samplers | two descriptor tables | set 2 |

One root signature / pipeline layout for every material and post-FX pipeline.

### 5.4 The CTAB-equivalent: `RWSH` container

`re_pc_shader_blob.h`. Header, constant table `{nameOffset, registerSet, registerIndex,
registerCount, samplerKind}` (the 8-byte shape of `ProgramConstantHandle`), VS input table
`{usage, usageIndex, componentCount}`, names, DXIL blob, SPIR-V blob, register usage masks, source
hash, hash of the Xbox object that supplied the register map.

`ProgramBuffer` on PC keeps the 20-byte header and the accessor arithmetic
(`Xbox2GetConstantTable() = (this + 1) + m_cachedPartSize`):
`GetResourceDescriptor` sizes main memory as `20 + sizeof(Rw4ProgramCachedPC) + table + names`
and the GPU-data part as the container size; `Initialize` copies the container, builds the
`ProgramConstantHandle` table from it and leaves RHI shader creation to first use on the render
thread. `PfxHelper::CreateProgram(type, array, size, allocator)` and `ShaderMan::MakeRecProgramBuffer`
call it exactly as before.

The reflection data is produced at build time from two sources that must agree: the CTAB (names,
registers) and dxc's reflection of the compiled result (which registers and samplers survive,
`floatRegCount`, `samplerMask`). A constant the CTAB lists but dxc removed stays in the table
(harmless upload); a constant dxc uses that the CTAB lacks is a build error.

### 5.5 Vertex inputs

Xbox: `VertexProgramState::Initialize(vd, vs)` copies the vertex shader and
`D3DVertexShader::Bind` patches its vfetch instructions from the declaration (usage + usage index
-> stream, offset, format). PC equivalent, no shader patching:

1. The build tool takes the VS input struct, in declaration order: input i = (usage, usageIndex)
   from the D3D9 semantic (POSITION 0, BLENDWEIGHT 1, BLENDINDICES 2, NORMAL 3, TEXCOORD 5,
   TANGENT 6, BINORMAL 7, COLOR 10), written to the container; it replaces the entry point by

   ```hlsl
   struct RE_VS_RAW { uint4 a0 : RE_ATTR0; uint4 a1 : RE_ATTR1; ... };
   VS_OUT main(RE_VS_RAW raw)
   {
       VS_IN_x i;
       i.Pos     = re_decode(raw.a0, re_fetch[0]).xyz;
       i.vNormal = re_decode(raw.a1, re_fetch[1]).xyz;
       ...
       VS_OUT o = main_orig(i);
       o.Pos.xy = o.Pos.xy * re_ndcScale.xy + re_ndcOffset.xy * o.Pos.w;
       return o;
   }
   ```

   `re_decode(v, code)` switches on the GPU vertex format in `code & 0x3F` (15 cases: `asfloat`
   for the 32-bit floats, `f16tof32` for the half floats, sign extension and scaling for 8 / 16 /
   10 / 11-bit fields), then applies sign, normalisation and the swizzle bits of `code`. It is the
   Xenos fetch written once in HLSL.
2. `VertexProgramState::Initialize` (PC) fills `Rw4VertexBindingPC`: for input i find the
   descriptor element with the same (usage, usageIndex) -> stream, offset, raw IA format from
   `g_rePcVertexFormats`, `fetchCode[i] = element.format`. An input the descriptor lacks gets
   code 0 (decodes to 0, 0, 0, 1) and a zero-stride dummy stream. The binding gets a dense
   `layoutId` for pipeline keys.
3. `Device::SetState(const VertexProgramState*)` selects the VS and the layout and copies
   `fetchCode` into the system block.

Element types `ELEMENTTYPE_XYZRHW` (pre-transformed, used by 3 files) rely on
`viewportEnable` / pixel-space positions: handled by `re_ndcScale`.

### 5.6 Build pipeline

```
tools/shaderc/re_shaderc.py   (new; drives dxc, modelled on sk83_na_m/tools/gen_native_spirv.py)
  for each .vsh / .psh x permutation macro set:
    1. dxc -P                        preprocess (resolves the 7 .h includes and #ifdefs)
    2. parse top-level declarations  uniforms, samplers, entry signature, input struct
    3. read <name>.vsh.o/.psh.o      original CTAB -> register map (xenos container reader)
    4. emit rewritten HLSL           prelude macros + cbuffers with packoffset + wrappers
    5. dxc -T vs_6_0|ps_6_0 -E main                        -> DXIL
       dxc -T ... -spirv -fvk-b-shift/-fvk-t-shift/-fvk-s-shift/-fvk-bind-register   -> SPIR-V
    6. reflect both, cross-check against the CTAB, write <name>.vsh.o / .psh.o (RWSH)
  --check: recompute hashes, verify every container's bindings against the plan (no dxc needed)
```

The SPIR-V capable dxc is the GitHub release at `dxc.exe` (the Windows SDK
build has no SPIR-V back end); that is the same arrangement sk83_na_m uses. DXIL needs no signing
with current dxc releases. Output goes into `render.big` under the existing names
(`shaders/<name>.vsh.o`), so `EffectMan::UseEffect`, `ShaderMan::LoadShaderIntoAssman` and the XML
effect loader need no change. Shader model 6.0 is enough; nothing here needs newer features.

### 5.7 The 26 post-FX programs that exist only as microcode

`S\sk8\code\render\rpostfx\shaders\xbox360\`: `quad_vs`, `quad_shiftuv_vs`, `quad_transform_vs`,
`quad_ps`, `basictex_ps`, `showalpha_tex_ps`, `tap4_ps`, `tap4_minusthreshold_ps`,
`tap4_minusthreshold_alphalum_ps`, `tap9_ps`, `tap9_combined3_ps`, `tap9dof_ps`,
`tap9dofmotionblur_ps`, `tap9motionblur_ps`, `tap16_ps`, `dofdownsample_ps`,
`motionblurdownsample_ps`, `motionblurdofdownsample_ps`, `variance_hblur_ps` / `_0` / `_3`,
`variance_vblur_ps` / `_0` / `_3`, `uberpostfx_ps`, `visualfx_ps`. Each is a
`const unsigned long name[]` with the XGMicrocode container (first dword `0x102A11xx`), an embedded
CTAB and the microcode.

What exists for translating them:

| Tool | Location | Output | Usable offline on these arrays? |
|---|---|---|---|
| Xenos disassembler | rexglue SDK: `src/graphics/pipeline/shader/shader.cpp` (`Shader::AnalyzeUcode`), `translator_disasm.cpp`, `src/graphics/format/ucode.cpp`; output looks like `sk83_na_m/shader_dump/*.bin.txt` | Xenos assembly text | **Yes.** `Shader(type, hash, dwords, count)` + `AnalyzeUcode(buffer)` need no GPU, no register file. A 100-line command-line wrapper feeds it the dwords after the container header. |
| Microcode -> DXBC | SDK `DxbcShaderTranslator` (`dxbc_translator*.cpp`), driven as a pure utility by `sk83_na_m/src/skate3_shader_translation.cpp` | D3D11 DXBC bytecode | Runs offline, **but the result is not usable here**: it is bytecode, not HLSL; it expects the emulator's system-constant buffer, its own float-constant packing and texture binding scheme, and vertex shaders fetch vertices from an emulated guest-memory buffer instead of an input layout. |
| Microcode -> SPIR-V | SDK `SpirvShaderTranslator` | SPIR-V with the same emulator conventions | same verdict |
| Microcode -> HLSL source | **does not exist** in sk83_na_m or the SDK | | The "translation path" in sk83_na_m is the DXBC one above. |
| Burnout's `xenos.py` | named in `b5-decomp` comments; lives in its parent workflow repo, not in the clone | disassembly used for hand re-authoring | not available |

Options:

- **A. Disassemble and hand-author HLSL** (what the Burnout port did for its embedded post-FX,
  sky dome, corona and immediate-mode programs). The CTAB gives every constant name, register and
  size; the disassembly gives the math. Most of the 26 are a few lines (quad VS: 60 dwords; N-tap
  blurs; downsample). `uberPostFX_PS` and `visualFX_PS` are the two long ones.
- **B. Write a mechanical microcode -> HLSL emitter** on top of the SDK's instruction parser
  (`ParsedAluInstruction` and friends in `shader.h`): one HLSL statement per ALU / fetch
  instruction over `float4 r0..rN`, constants as `c[n]`, exports as outputs. About 600-800 lines.
  Output is ugly but exact, and it gives a reference to diff hand-written versions against.
- **C. Decompile the DXBC from the translator** with a third-party DXBC decompiler. Drags the
  emulator conventions along; not worth it.

**Decision: A for all 26, with the disassembler wrapper built first; B only if the two long
shaders resist.** Hand-written HLSL is readable, lets depth / stencil reads use real PC views
(4.4), and resolution-dependent constants can be fixed properly. Each re-authored program is
compiled through the same pipeline with its **original CTAB as the register map**, so
`PostFxParamList::AddParam(pb, "name", ...)` in `PostProcessor.cpp` binds unchanged. Verification
per shader: tap count = number of `tfetch` instructions; constant register counts match the CTAB;
then image comparison against an Xbox capture (Xenia) of the same scene.

Notes from the Burnout re-authoring that apply: a pixel program ending in
`retain_prev export0.___w` leaves alpha undefined on Xbox, write 0; the console DOF rebuilt 24-bit
depth from colour channels.

The re-authored sources live in `sk8/code/render/rpostfx/shaders/pc/*.hlsl`; the build writes
`shaders/pc/*.h` with `RWSH` byte arrays under the same symbol names (`quad_VS`...), selected by the
include path, so `PostProcessor.cpp:430-511` and `shadowmap_csm.cpp` compile unchanged.

---

## 6. Back end

### 6.1 Layering

```
game code, receffects, rpostfx, Apt, fonts ...        (unchanged)
renderengine:: Device, Texture, VertexBuffer, ...     packages/renderengine_base/.../include/pc + source/core/target/pc
        state shadow -> pipeline key -> draw            port/renderengine_pc/src/re_pc_*.cpp (device core, tables, caches)
rhi:: Device / Cmd                                    port/renderengine_pc/rhi/rhi.h
rhi_d3d12.cpp        rhi_vulkan.cpp                   port/renderengine_pc/rhi/d3d12, /vulkan
window + swap chain                                   platform lane (Win32 now; SDL / Android surface later)
```

The PC target is implemented inside `renderengine::Device` and the resource classes. The
`D3DDevice` shim of 1.6 is thirteen forwarding methods into that implementation, there only
because game code calls those thirteen directly. This is one level above where the Burnout port
works (it had no renderengine source and shims roughly 80 `D3DDevice_*` / `XG*` entry points in an
11.6k-line file); its decode tables and its D3D9 lessons were used as a cross-check for section 2.

D3D12 is the first back end on Windows (32-bit processes are supported by D3D12; watch address
space), Vulkan second on Windows, then the only one on Linux and Android.

### 6.2 What to lift from rexglue-skate3 (BSD-3, keep the notices)

| Source | Lines | Use |
|---|---|---|
| `include/rex/graphics/native_rhi.h` | 597 | Fork as `rhi.h`. Keep: opaque handles, explicit resource states, `Cmd` latching, deferred destruction against the submission counter, thread contract, 256-byte row pitch / offset alignment, `GetSupportedSampleCount`. |
| `src/graphics/d3d12/native_rhi_d3d12.cpp`, `include/rex/graphics/d3d12/native_rhi_d3d12.h` | 1832 | Base of `rhi_d3d12.cpp`: resource creation, upload / read-back heaps, barrier batching, pipeline creation, descriptor handling, on-disk shader cache layout. |
| `src/graphics/vulkan/native_rhi_vulkan.cpp` | 2798 | Base of `rhi_vulkan.cpp`: render-pass scoping, layout transitions from the D3D12-style states, descriptor sets, negative-height viewport, per-draw constant ring. |
| `src/ui/d3d12/`: `d3d12_provider.cpp`, `d3d12_presenter.cpp` (swap-chain part), `d3d12_upload_buffer_pool.cpp`, `d3d12_descriptor_heap_pool.cpp`, `d3d12_cpu_descriptor_pool.cpp`, `d3d12_submission_tracker.cpp`, `d3d12_util.cpp`; `src/graphics/d3d12/deferred_command_list.cpp` | | Device / queue / swap-chain creation, pools, fence tracking. The nrhi back ends sit on the emulator's command processor; these are the parts to carve out from under it. |
| `src/ui/vulkan/`: `vulkan_instance.cpp`, `vulkan_device.cpp`, `vulkan_provider.cpp`, `vulkan_mem_alloc.cpp` (VMA), `vulkan_submission_tracker.cpp`, `vulkan_upload_buffer_pool.cpp`, `vulkan_presenter.cpp` (swap chain), `single_layout_descriptor_set_pool.cpp`, `linked_type_descriptor_set_allocator.cpp`, `vulkan_util.cpp` | | same for Vulkan |
| `sk83_na_m/tools/gen_native_spirv.py` | | Pattern for the dxc driver and the `--check` binding validation. |
| `sk83_na_m/src/native/shaders/resolve.hlsl` and the MSAA / aspect handling around it | | Pattern for custom resolves and the scaled final pass. |
| SDK `shader.cpp`, `translator.cpp`, `translator_disasm.cpp`, `format/ucode.cpp` | | Offline disassembler tool only (5.7). Not linked into the game. |
| AMD lesson recorded for sk83 (unbound root arguments hang the driver) | | Bind defaults for every root parameter and every table slot (white texture, default sampler, zero constants). |

Not lifted: the sk83 scene renderer itself (`src/native/*`: hand-written scene, shadow, post
shaders, guest-memory readers, inter-frames, present pacing). It replaces a game's renderer from
outside; here the game's own renderer runs.

### 6.3 What is new

The nrhi covers "exactly the set the scene renderer uses". The renderengine needs more:

| Area | nrhi today | Needed |
|---|---|---|
| Formats | 20 | the DXGI set of 2.2 / 2.3 (about 45), typeless depth + depth/stencil views, sRGB views |
| Blend | 4 factors, add / min | all 15 factors, 5 ops, separate alpha, per-target write masks, blend factor constant, alpha-to-coverage, 4 render targets |
| Depth / stencil | always / less / less-equal, no stencil | 8 functions, full two-sided stencil, stencil reference as dynamic state, depth bias |
| Topology | triangle list / strip | + point list, line list, line strip, strip restart |
| Vertex input | one stream, typed formats | up to 16 streams, per-instance streams, uint formats, 32-bit indices |
| Samplers | 4 static per layout | dynamic sampler tables (26 pixel + 4 vertex) with a sampler cache |
| Shaders | HLSL compiled at run time on D3D12, SPIR-V prebuilt | prebuilt DXIL and SPIR-V from the `RWSH` container on both; no compiler at run time |
| Resolve | via shader in the scene renderer | `Cmd::ResolveTexture`, `Cmd::CopyTextureRegion` with rectangles, depth resolve pass |
| Swap chain / present | owned by the emulator's presenter | owned by the RHI: `CreateSwapChain(window)`, `AcquireBackBuffer`, `Present(interval)`, resize |
| Queries | profiling regions | timestamp queries for the GPU profiler (later) |

And above the RHI, all new: the device core (state shadow, constant shadows, dirty tracking),
the **pipeline cache**, format / state translation, upload queues and frame rings, primitive
emulation, `ResolveTo`, final pass.

**Pipeline-state caching.** Key = { VS shaderId, PS shaderId, `layoutId` of the vertex binding,
topology class, content hash of blend / depth-stencil / rasterizer state, colour formats x4 +
count, depth format, sample count }, 64-bit hashed, looked up in a flat hash map on the render
thread. Miss = create the pipeline synchronously (bring-up) and append the key to
`pipelines.cache`; at boot a worker pre-creates every recorded key, which removes hitches from the
second run on (D3D12 additionally uses its pipeline library, Vulkan a `VkPipelineCache` file).
Dynamic, not in the key: viewport, scissor, stencil reference, blend factor, depth bias where the
API allows. The state objects are few and immutable after `Initialize`, so their content hash is
computed once per object and cached by address.

### 6.4 Threading

Xbox model **[code]**: `XBox2ExecutionMan` starts a render thread that takes D3D ownership
(`AcquireThreadOwnership`) and runs `AppMan::RenderLoop`; `Device::` draw calls come from it.
Resource `Initialize` / `Lock` / `Unlock` also happen on the main thread, the loader thread and
jobs (skinning, lion particles); arena fixup runs on the loader thread.

PC contract:

| Call | Thread | Mechanism |
|---|---|---|
| `Device::` state, draw, clear, resolve, present, and the shim methods | owner thread only (asserted; the owner is whoever last called `AcquireThreadOwnership`) | records directly into the RHI command list; no extra command buffer of our own |
| `*::Initialize`, arena `Fixup`, `Destruct` | any | CPU-side object setup only; GPU creation and upload go through MPSC queues drained by the owner thread at `FrameBegin` and on first bind; destruction is deferred |
| `Texture::Lock` / `Unlock`, `VertexBuffer::Lock` / `Unlock`, `IndexBuffer::Lock` / `Unlock` | any | operate on the CPU copy; `Unlock` sets `RW4_RES_CPU_DIRTY` (atomic) |
| Dirty static buffer / texture at draw | owner | re-upload before the draw |
| Dynamic buffers rewritten every frame (skinned vertices, particles, fonts) | owner at draw | the dirty contents are copied into the frame vertex / index ring and bound from the ring directly (upload-heap buffers are bindable as vertex buffers on D3D12; host-visible buffers on Vulkan), so there is no GPU-side copy and no stall on a buffer in use |
| `DirectDraw` batches, `BeginIndexedVertices` | owner | write straight into the ring |

One frame in flight plus the one being recorded (`MaxFramesToBuffer = 2` already exists in the
API). A separate RHI submission thread is not planned: the game already has the render thread.

### 6.5 Staged bring-up

Each stage has a visible pass criterion. The asset converter and the shader pipeline advance in
step.

| Stage | Renderer work | Needs from other lanes | Done when |
|---|---|---|---|
| 0. Compile | `include/pc/renderengine/*.h` with every class of section 1 backed by the ABI structs; null RHI; compat header; shim | PC build of rwcore / rwarena | the whole tree links against the PC target |
| 1. Clear screen | RHI device + swap chain (D3D12), `Device::Start`, back / depth buffers, `Clear`, `ShowPixelBuffer` with a plain copy, fences, thread-ownership asserts | window, boot to `GfxMan->Init()` | the window shows the game's clear colour at a steady frame rate |
| 2. Fonts and 2D | run-time `Texture2D` + `Lock`, `VertexDescriptor`, `VertexProgramState`, `ProgramBuffer` with `RWSH`, constant upload, `DirectDraw`, quads, `BeginIndexedVertices`, blend / raster / depth / sampler states, scissor; shader pipeline for `font`, `simpledraw_*`, `pretransformed_*`, `minimap`, `vp6` | effect loading (receffects), Apt data conversion | debug text, then the Apt front end and a VP6 movie |
| 3. World geometry, unlit | arena fixup for Texture / VB / IB / descriptor / MeshHelper, upload queues, geometry pool, universal fetch, indexed draws; a debug override pixel shader (albedo only) | arena converter (RW4w32), streaming | the city renders with diffuse textures and correct depth |
| 4. Materials | all 159 shaders through the pipeline with CTAB register maps, the `asm` rewrites, cube and 3D textures, alpha test, skinned characters (dynamic VB path), particles (lionrec) | vault / material data | lit world and characters match Xbox captures without shadows and post |
| 5. Shadows | pixel buffers as targets, `ResolveTo` (colour and depth), depth-as-texture views, G16R16 targets, variance blur programs (first re-authored post-FX shaders), world shadow textures | | CSM and world shadows match |
| 6. Post-FX | remaining re-authored programs, MSAA targets + resolves, PC `SetRects`, colour cube 3D LUT, gamma LUT in the final pass, screenshots / read-back | | full frame matches an Xbox capture |
| 7. Second back end and options | Vulkan back end to parity; pipeline cache warm-up; `re_msaa`, render size, aspect; GPU profiler; address-space work for 32-bit | | both back ends pass the same captures |

Validation tools to build early: a frame capture comparison against Xenia screenshots of fixed
camera positions, RenderDoc markers from the PIX event calls, and a `--check` mode of the converter
that round-trips every arena (swap twice = identity for the in-place types).

---

## 7. Open questions

1. **Shipped shader objects vs sources**: are the 318 `.vsh.o` / `.psh.o` in `render.big` built
   from the 159 sources in the tree (and which two variants)? The CTAB-as-register-map decision
   depends on it. Also read the matrix class (rows or columns) from a real CTAB.
2. **Type census** of all ~19k arenas: which of the 22 renderengine types, which `PixelFormat`
   and `VertexFormat` values, which primitive types (any RECTS / QUADS / fans in static meshes?)
   actually occur.
3. **EDRAM aliasing**: does any pass depend on two differently described pixel buffers sharing
   EDRAM contents (4.1)?
4. **Samplers passed as function arguments** in the shader sources: decides between the macro
   form and the struct form of the sampler shim.
5. **32-bit address space**: keep the DDS in RAM after upload or decommit (3.3); budget for D3D12
   in a 32-bit process.
6. **Post-FX re-authoring effort** for `uberPostFX_PS` and `visualFX_PS`: decide after the
   disassembler wrapper prints them whether option B is needed.
7. **sRGB**: confirm no sampler or raster state in data enables it.
8. **Device reset / resolution change**: can `PostFX` re-run its target creation at run time?
9. **GPU-data base resource class index and alignment** in `.rw4` (4 classes like Spore or 5
   like xbox2): owned by the arena lane; the render ABI only needs the DDS object 16-aligned.
10. **Vulkan format support on Android** for BC formats: desktop-only compression means a
    transcode step for Android later (not designed here).
