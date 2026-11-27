/* re_pc_core.h : the renderengine PC device core (docs/design_render_pc.md 6.1).
 *
 *   game code, receffects, rpostfx, Apt ...              (unchanged)
 *   renderengine:: Device, Texture, VertexBuffer, ...     renderengine_base include/pc + source/core/target/pc
 *   re_pc:: (this header)                                 port/renderengine_pc/src: state shadow, register files,
 *                                                         pipeline cache, uploads, frame rings, resolve, present
 *   rhi::                                                 port/rhi (D3D12, Vulkan)
 *
 * The renderengine classes are the RW4w32 structs of rw4w32_abi.h (their layout is static_asserted
 * there), so this interface takes those structs and never names a renderengine class: it compiles
 * as C++14 inside the game build, while the implementation is C++17 and the only code that includes
 * rhi.h. Values stay Xbox-encoded (PixelFormat, VertexFormat, D3DPRIMITIVETYPE, D3DCLEAR_*,
 * D3DRESOLVE_*); the core translates them (re_pc_format_tables.h).
 *
 * Threads (design 6.4): functions marked [any] may be called from any thread (loader, jobs); all
 * others belong to the owner thread, the last caller of AcquireThreadOwnership.
 */
#ifndef RE_PC_CORE_H
#define RE_PC_CORE_H

#include <stdint.h>

#include "rw4w32_abi.h"

namespace rhi {
class Window;
}

namespace re_pc {

enum Stage
{
    kStageVertex = 0,  /* = ProgramBuffer::TYPE_VERTEX */
    kStagePixel = 1
};

struct StartParams
{
    uint32_t renderWidth;    /* back buffer size = render size (design 4.6) */
    uint32_t renderHeight;
    uint32_t backBufferFormat;   /* renderengine::PixelFormat */
    uint32_t depthStencilFormat; /* renderengine::PixelFormat, 0 = none */
    uint32_t syncInterval;   /* 0 = no vsync, 1..4 */
    rhi::Window *window;     /* the game window (platform layer); nullptr = the core makes its own */
    void (*windowSize)(uint32_t *width, uint32_t *height); /* window client size from any thread; nullptr =
                                                              window->GetClientSize (own window only) */
    bool vulkan;             /* back end; also SK8_RHI=vulkan|d3d12 in the environment */
    bool debug;              /* API validation; also SK8_RHI_DEBUG=1 */
    /* Video settings (docs/video_settings.md). */
    uint32_t msaaSamples;    /* sample count of the game's multisampled pixel buffers; 0 = theirs (2 / 4) */
    uint32_t anisotropy;     /* 0 = the game's filtering; 2..16 = anisotropic for linear-filtered mipmaps */
    uint32_t fpsCap;         /* frames per second; 0 = none */
};

/* ---- life cycle ------------------------------------------------------------------------- */

/* Creates the RHI device and swap chain and opens the first frame. The back buffer and depth
   buffer are ordinary pixel buffers the caller owns (created lazily like any other). */
bool Start(const StartParams &params);
void Stop();
bool IsStarted();
/* Window / render size changes (Device::Reset). */
bool Reset(const StartParams &params);

/* [any] The calling thread becomes the owner (D3DDevice::AcquireThreadOwnership). */
void AcquireThreadOwnership();
void ReleaseThreadOwnership();

/* ---- frames, fences --------------------------------------------------------------------- */

/* Final pass of `source` into the swap chain (scale, gamma ramp), present, open the next frame. */
void Present(Rw4PixelBuffer *source);
void SetSyncInterval(uint32_t syncInterval);
/* [any] Video settings changed while running (the game's options screens; docs/video_settings.md), applied by the
   owner thread at the next Present: msaaSamples as StartParams (a changed count recreates the textures of the
   multisampled pixel buffers: their contents are lost, the scene is drawn into them again every frame),
   anisotropy (the sampler caches are dropped), fpsCap, syncInterval. */
void SetLiveVideoSettings(uint32_t msaaSamples, uint32_t anisotropy, uint32_t fpsCap, uint32_t syncInterval);
/* 3 x 256 16-bit ramp (D3DGAMMARAMP layout: red[256], green[256], blue[256]). */
void SetGammaRamp(const uint16_t *ramp768);

uint32_t InsertFence();             /* = the RHI submission being recorded */
bool IsFencePending(uint32_t fence);
void BlockOnFence(uint32_t fence);  /* submits first when the fence is the open submission */
void BlockUntilIdle();
void Flush();                       /* submit what was recorded, keep recording */
uint32_t GetFrameCount();           /* presents so far */

/* ---- resources -------------------------------------------------------------------------- */

/* [any] A texture got CPU-side pixels (arena fixup, Initialize, Unlock): (re)upload before its
   next use. dds may be null for renderable textures (no CPU copy). */
void TextureDirty(Rw4Texture *texture);
/* [any] The texture dies: unbound now, RHI objects destroyed when the GPU is done. */
void TextureDestroyed(Rw4Texture *texture);
/* [any] The texture's size is about to change in place (a live render size change): its RHI objects go (made
   again on next use), an alias keeps its owner. PixelBufferDestroyed does the same for a pixel buffer. */
void TextureResized(Rw4Texture *texture);
/* The texture shares `owner`'s GPU resource (RW4_RES_ALIAS, design 4.4); viewed as stencil when
   the owner is a depth texture and `stencilView` is set. */
void TextureAlias(Rw4Texture *texture, Rw4Texture *owner, bool stencilView);
/* Reads mip `level`, face `index` of a renderable texture back into dst (Lock(LOCK_READ) on a
   texture without CPU copy). False when it has no GPU data. Blocks on the GPU. */
bool TextureReadBack(Rw4Texture *texture, uint32_t level, uint32_t index, void *dst, uint32_t dstPitch);

/* [any] Buffer contents changed (Unlock) / buffer dies. The flag word of the struct carries
   RW4_RES_CPU_DIRTY; these only matter for buffers the device already uploaded. */
void VertexBufferDestroyed(Rw4VertexBuffer *buffer);
void IndexBufferDestroyed(Rw4IndexBuffer *buffer);
void PixelBufferDestroyed(Rw4PixelBuffer *pixelBuffer);
/* [any] A shader dies (ProgramBuffer / VertexProgramState): its RHI shader is retired. */
void ProgramDestroyed(Rw4ProgramCachedPC *program);

/* [any] Fills a cached part from the RWSH container at `container` (which must stay alive: it is the
   program's physical part): reflection pointer, float register count, sampler mask, a dense shader
   id. The RHI shader is created on first use. False when it is not a valid RWSH container of
   `stage`. */
bool ProgramInit(uint32_t stage, Rw4ProgramCachedPC *cached, const void *container, uint32_t size);

/* [any] Vertex input binding of design 5.5: matches the VS inputs of the RWSH container `vs`
   against the descriptor elements (usage, usage index) and fills binding (layoutId included).
   Inputs the descriptor lacks get fetch code 0 and the dummy stream. */
void BindVertexInputs(const void *vsContainer, const Rw4VertexDescriptor *vd, Rw4VertexBindingPC *binding);

/* ---- state ------------------------------------------------------------------------------ */

void SetTexture(uint32_t slot, Rw4Texture *texture);            /* pixel samplers 0..25; null unbinds */
void SetSampler(uint32_t slot, const Rw4SamplerState *sampler); /* null = default (point, wrap) */
void SetVertexBuffer(uint32_t stream, Rw4VertexBuffer *buffer, uint32_t offset);
void SetIndexBuffer(Rw4IndexBuffer *buffer);
/* The vertex program state's shader, input binding, per-stream strides and instance stream mask
   (null vs = none). */
void SetVertexProgram(Rw4ProgramCachedPC *vs, const Rw4VertexBindingPC *binding, const uint8_t *streamStrides,
                      uint32_t instanceStreams);
void SetPixelProgram(Rw4ProgramCachedPC *ps);   /* null = no pixel shader (depth only) */
void SetBlendState(const Rw4BlendState *state);                 /* null = default (disabled) */
void SetDepthStencilState(const Rw4DepthStencilState *state);   /* null = default */
void SetStencilRef(uint32_t ref);
void SetRasterizerState(const Rw4RasterizerState *state);       /* null = default */
/* colors[4] + depth; null entries unbind. */
void SetRenderTargets(Rw4PixelBuffer *const *colors, Rw4PixelBuffer *depth);
Rw4PixelBuffer *GetRenderTarget(uint32_t index);
Rw4PixelBuffer *GetDepthTarget();
void SetViewport(float x, float y, float width, float height, float minZ, float maxZ);
void SetScissor(int32_t left, int32_t top, int32_t right, int32_t bottom);

/* Register file (design 5.3): a pointer into the stage's float register shadow, at register
   `first`; End marks [first, first + count) dirty. */
float *BeginFloatConstants(uint32_t stage, uint32_t first, uint32_t count);
void EndFloatConstants(uint32_t stage, uint32_t first, uint32_t count);
void SetFloatConstants(uint32_t stage, uint32_t first, const float *values, uint32_t count);
void SetBoolConstants(uint32_t stage, uint32_t first, const uint32_t *values, uint32_t count);
void SetIntConstants(uint32_t stage, uint32_t first, const int32_t *values4, uint32_t count);

/* Forget every binding that names `object` (Device::UnSetResource). */
void UnbindObject(const void *object);

/* ---- draws, clears, copies -------------------------------------------------------------- */

/* primType: D3DPRIMITIVETYPE value (QUADS, fans and rects are emulated, design 2.6). */
void Draw(uint32_t primType, uint32_t startVertex, uint32_t vertexCount);
/* The next Draw is the post-FX full-screen quad (PfxHelper::RenderQuad: a 4-vertex strip over the whole viewport).
   With a state that writes every pixel of the target, the resolve swap needs no copy back (re_pc_core.cpp). */
void HintFullTargetQuad();
void DrawIndexed(uint32_t primType, int32_t baseVertex, uint32_t startIndex, uint32_t indexCount);
void DrawInstanced(uint32_t primType, uint32_t startVertex, uint32_t vertexCount, uint32_t startInstance,
                   uint32_t instanceCount);
void DrawIndexedInstanced(uint32_t primType, int32_t baseVertex, uint32_t startIndex, uint32_t indexCount,
                          uint32_t startInstance, uint32_t instanceCount);

/* Immediate mode: memory in the frame vertex / index rings, drawn by the matching End with the
   current state (vertex stream 0 = the returned memory). */
void *BeginVertices(uint32_t primType, uint32_t vertexCount, uint32_t stride);
void EndVertices();
bool BeginIndexedVertices(uint32_t primType, int32_t baseVertex, uint32_t vertexCount, uint32_t indexCount,
                          bool index32, uint32_t stride, void **indexData, void **vertexData);
void EndIndexedVertices();

struct Rect
{
    int32_t x1, y1, x2, y2;
};

/* flags: D3DCLEAR_TARGETn (0x1..0x8), D3DCLEAR_ZBUFFER 0x10, D3DCLEAR_STENCIL 0x20; rect null =
   whole targets. Clears the bound targets. */
void Clear(uint32_t flags, const float *color4, float z, uint32_t stencil, const Rect *rect);

/* Resolve / copy (design 4.2). source null = the bound colour target 0, or the bound depth target
   when `depth`. srcRect null = whole surface. flags: D3DRESOLVE_* (FRAGMENT0, CLEARRENDERTARGET,
   CLEARDEPTHSTENCIL). */
bool Resolve(Rw4PixelBuffer *source, bool depth, const Rect *srcRect, Rw4Texture *dest, uint32_t destX, uint32_t destY,
             uint32_t destLevel, uint32_t destSlice, uint32_t flags, const float *clearColor4, float clearZ,
             uint32_t clearStencil);

/* GPU debug markers (PIX events). */
void BeginEvent(const char *name);
void EndEvent();

/* RE_PC_PASS_TIMING (re_pc_perf.cpp, docs/perf_profile.md): the render thread's next section is `name`
   (a string literal: kept by pointer) for the CPU and GPU frame timing. A no-op when the timing is off. */
void PerfMark(const char *name);
/* RE_PC_PASS_TIMING_FINE=1: a section of re_pc's own GPU work (`name` a literal), then back to the caller's. */
void PerfFineBegin(const char *name);
void PerfFineEnd();

/* RE_PC_HITCH (re_pc_perf.cpp, docs/perf_profile.md): the main (simulation) thread's update took `ns`
   (AppMan::MainLoop); a file open / stat took `ns` (the platform file system guard's timing hook). */
unsigned long long HitchClock();  // ns while the hitch log is on, else 0
void HitchMainUpdate(uint64_t ns);
void HitchFileOpen(unsigned long long ns, const void *path, bool wide);

} // namespace re_pc

#endif /* RE_PC_CORE_H */
