// re_pc_core.cpp : the renderengine PC device core (docs/design_render_pc.md 6.1 / 6.3 / 6.4).
//
// C++17; the only renderengine code that includes rhi.h. Interface: include/re_pc_core.h. Works on the
// RW4w32 structs (rw4w32_abi.h) the renderengine classes are made of; translates the Xbox-encoded values
// with re_pc_format_tables.h and records into the sk8rhi command list of the current frame.
//
// Bring-up scope (what is real, what logs a stub): see the comment of each section. Every path that is
// not written yet goes through SK8_STUB_MSG so a run lists what it hit.

#include "re_pc_core.h"

#include "re_pc_format_tables.h"
#include "re_pc_shader_blob.h"
#include "re_pc_texture.h"
#include "rhi/rhi.h"
#include "rhi/rhi_prim.h"
#include "rhi/rhi_util.h"
#include "rhi/rhi_window.h"
#include "sk8pc/stub.h"
#include "sk8pc/log.h"  // Logf: invalid shader containers
#include "sk8pc/paths.h" // GetCacheDir: the pipeline cache
#include "sk8pc/crash.h" // HardExit: no renderer could be started

#include "depthbytes_ms_ps_dxil.h"
#include "depthbytes_ms_ps_spv.h"
#include "depthbytes_ps_dxil.h"
#include "depthbytes_ps_spv.h"
#include "final_ps_dxil.h"
#include "final_ps_spv.h"
#include "final_vs_dxil.h"
#include "final_vs_spv.h"

#include <algorithm>
#include <cmath>
#include <atomic>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#define RE_PC_SEP "\\"
#else
// Linux / POSIX (docs/linux_port.md): the few Win32 calls of this file on the host clocks and file system.
#include <errno.h>
#include <immintrin.h>
#include <sys/stat.h>
#include <time.h>
#define RE_PC_SEP "/"
namespace {
typedef unsigned long long ULONGLONG;
ULONGLONG GetTickCount64()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<ULONGLONG>(ts.tv_sec) * 1000ull + static_cast<ULONGLONG>(ts.tv_nsec) / 1000000ull;
}
bool CreateDirectoryA(const char *dir, void *)
{
    return mkdir(dir, 0755) == 0;
}
} // namespace
#endif

namespace re_pc {

void PerfFrameStart(rhi::Cmd *cmd, rhi::Device *device);  // re_pc_perf.cpp

namespace {

// ---- constants of the binding plan (re_pc_shader_blob.h, design 5.3) ---------------------------

enum Param : uint32_t
{
    kParamVsRegs = 0,
    kParamPsRegs,
    kParamSystem,
    kParamPsTextures,
    kParamPsSamplers,
    kParamVsTextures,
    kParamVsSamplers,
    kParamCount
};

constexpr uint32_t kPsSlots = RE_PC_MAX_PS_SAMPLERS;  // 26
constexpr uint32_t kVsSlots = RE_PC_MAX_VS_SAMPLERS;  // 4
constexpr uint32_t kVsSamplerBase = 16;               // D3DVERTEXTEXTURESAMPLER0
constexpr uint32_t kDummyStream = 15;                 // stream feeding VS inputs the descriptor lacks
constexpr uint32_t kMaxStreams = 16;

// Xbox D3DPRIMITIVETYPE values
enum : uint32_t
{
    kPrimPoints = 1,
    kPrimLines = 2,
    kPrimLineStrip = 3,
    kPrimTriangles = 4,
    kPrimTriangleFan = 5,
    kPrimTriangleStrip = 6,
    kPrimRects = 8,
    kPrimQuads = 13
};

constexpr uint32_t kClearTargetMask = 0xF;
constexpr uint32_t kClearZ = 0x10;
constexpr uint32_t kClearStencil = 0x20;
constexpr uint32_t kResolveDepth = 0x4;
constexpr uint32_t kResolveClearTarget = 0x100;
constexpr uint32_t kResolveClearDepth = 0x200;

template <typename T>
T *Ptr(uint32_t raw)
{
    return reinterpret_cast<T *>(static_cast<uintptr_t>(raw));
}
template <typename T>
uint32_t Raw(T *p)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

void Log(const char *fmt, ...)
{
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
#if defined(_WIN32)
    OutputDebugStringA(buf);
#endif
    fputs(buf, stderr);
}

// ---- format helpers ------------------------------------------------------------------------------

const RePcPixelFormatInfo *FindPixel(uint32_t format)
{
    const RePcPixelFormatInfo *info = RePcFindPixelFormat(format);
    if (info == nullptr)
        info = RePcFindPixelFormat(format ^ RE_XPF_TILED_MASK);
    return info;
}

rhi::Swizzle SwizzleOf(char c)
{
    switch (c)
    {
    case 'R': return rhi::Swizzle::kX;
    case 'G': return rhi::Swizzle::kY;
    case 'B': return rhi::Swizzle::kZ;
    case 'A': return rhi::Swizzle::kW;
    case '0': return rhi::Swizzle::kZero;
    case '1': return rhi::Swizzle::kOne;
    default: return rhi::Swizzle::kX;
    }
}

rhi::PrimitiveTopology TopologyOf(uint32_t prim)
{
    switch (prim)
    {
    case kPrimPoints: return rhi::PrimitiveTopology::kPointList;
    case kPrimLines: return rhi::PrimitiveTopology::kLineList;
    case kPrimLineStrip: return rhi::PrimitiveTopology::kLineStrip;
    case kPrimTriangleStrip: return rhi::PrimitiveTopology::kTriangleStrip;
    default: return rhi::PrimitiveTopology::kTriangleList;  // lists, fans / quads / rects after remap
    }
}

rhi::AddressMode AddressOf(uint8_t a)
{
    switch (a)
    {
    case 0: return rhi::AddressMode::kWrap;
    case 1: return rhi::AddressMode::kMirror;
    case 2: return rhi::AddressMode::kClamp;
    case 4: case 6: return rhi::AddressMode::kBorder;
    default: return rhi::AddressMode::kMirrorOnce;  // 3, 5, 7 (half-border variants approximated, design 2.4)
    }
}

float FloatBits(uint32_t bits)
{
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}


// ---- texture object (28-byte PC layout, re_pc_texture.h) --------------------------------------------

rhi::Texture *TexOf(const Rw4Texture *t)
{
    return Ptr<rhi::Texture>(t->texture.raw);
}
void SetTex(Rw4Texture *t, rhi::Texture *tex)
{
    t->texture.raw = Raw(tex);
}
rhi::TextureView *ViewOf(const Rw4Texture *t)
{
    return reinterpret_cast<rhi::TextureView *>(static_cast<uintptr_t>(t->reserved));
}
void SetView(Rw4Texture *t, rhi::TextureView *view)
{
    t->reserved = Raw(view);
}
uint32_t DxgiOf(const Rw4Texture *t)
{
    return RePcTextureDxgi(t);
}

// ---- side state ---------------------------------------------------------------------------------

struct DeferredDestroy
{
    rhi::Texture *texture = nullptr;
    rhi::TextureView *view = nullptr;
    rhi::TextureView *view2 = nullptr;
    rhi::Buffer *buffer = nullptr;
    rhi::Shader *shader = nullptr;
};

// Per-texture extras that do not fit the 52-byte header.
struct TextureExtra
{
    rhi::TextureView *stencilView = nullptr;  // alias as stencil (design 4.4)
    Rw4Texture *aliasOwner = nullptr;
    bool stencilAlias = false;
    bool renderTargetCapable = false;
    bool hasAliases = false;  // other textures alias it (TextureAlias): never a resolve swap destination
    // A colour alias of a depth texture (the Xbox A8R8G8B8 view of D24S8): an RGBA8 copy in the Xbox byte
    // layout, remade from the owner after each resolve into it (ConvertDepthBytes).
    rhi::Texture *bytesTex = nullptr;
    rhi::TextureView *bytesView = nullptr;
    uint32_t bytesGeneration = ~0u;
    // A depth texture: resolves into it so far; its depth and stencil views for the conversion.
    uint32_t generation = 0;
    rhi::TextureView *depthView = nullptr;
    rhi::TextureView *stencilSourceView = nullptr;
    // A renderable colour texture the CPU reads (Lock(LOCK_READ), e.g. the 32x16 tone map luminance
    // targets, read 2 frames after they are rendered): after the first read every resolve into it also
    // copies mip 0 into this read-back buffer, so a later read only waits for that (long finished)
    // submission instead of submitting and draining the GPU. Two slots, used in turn, so a finished copy
    // is still there while the next one runs (TextureReadBack).
    rhi::Buffer *readback = nullptr;
    uint64_t readbackSubmission[2] = {};  // submission holding each slot's copy; 0 = none
    uint32_t readbackFrame[2] = {};       // frame (g.frameCount) that recorded it
    uint32_t readbackNext = 0;            // slot of the next copy
    uint32_t readbackSlot = 0;            // bytes per slot (placement aligned)
    uint32_t readbackPitch = 0;
    uint32_t readbackW = 0, readbackH = 0;
    const void *readbackDst = nullptr;    // the CPU copy the last read filled
    uint64_t readbackDstSubmission = 0;   // the copy it holds
};

// Ring copy of a buffer whose contents change after its first upload (design 6.4).
struct RingCopy
{
    rhi::TransientAlloc alloc;
    uint32_t epoch = ~0u;
};

// Shared GPU texture of pixel buffers with the same EDRAM alias key (design 4.1).
struct AliasEntry
{
    rhi::Texture *texture = nullptr;
    uint32_t users = 0;
};

struct Core
{
    rhi::Device *device = nullptr;
    rhi::SwapChain *swapChain = nullptr;
    rhi::Window *window = nullptr;
    bool ownWindow = false;
    rhi::Cmd *cmd = nullptr;
    rhi::BindingLayout *layout = nullptr;
    rhi::PipelineCache *pipelines = nullptr;
    rhi::PrimitiveHelper *prim = nullptr;
    rhi::Buffer *dummyVertices = nullptr;
    StartParams params{};

    // register files (design 5.3)
    alignas(16) float shadow[2][256][4];
    uint32_t dirtyLo[2] = {256, 256};
    uint32_t dirtyHi[2] = {0, 0};
    rhi::RegisterFile regs[2];
    RePcSystemConstants sys{};
    // The last upload of `sys` (frame ring) and its contents: most draws leave the block unchanged, so they
    // bind that copy again instead of uploading another (valid while the transient epoch stays the same).
    RePcSystemConstants sysUploaded{};
    rhi::TransientAlloc sysAlloc{};
    uint32_t sysEpoch = ~0u;

    // bound state
    Rw4Texture *textures[kPsSlots] = {};
    const Rw4SamplerState *samplers[kPsSlots] = {};
    // RHI samplers by the content of the state (the RHI's own lookup formats a key string: too slow per
    // draw), and the last answer per slot.
    std::unordered_map<uint64_t, rhi::Sampler *> samplerCache;
    const Rw4SamplerState *samplerMemoState[kPsSlots] = {};
    uint64_t samplerMemoHash[kPsSlots] = {};
    // The memo's state bytes (everything but the reference count): an unchanged state is recognised by a
    // 28-byte compare instead of re-hashing it on every draw.
    uint8_t samplerMemoBytes[kPsSlots][offsetof(Rw4SamplerState, refCount)] = {};
    rhi::Sampler *samplerMemo[kPsSlots] = {};
    Rw4VertexBuffer *vertexBuffers[kMaxStreams] = {};
    uint32_t vertexOffsets[kMaxStreams] = {};
    Rw4IndexBuffer *indexBuffer = nullptr;
    Rw4ProgramCachedPC *vs = nullptr;
    const Rw4VertexBindingPC *binding = nullptr;
    uint8_t streamStrides[kMaxStreams] = {};
    uint32_t instanceStreams = 0;
    uint64_t bindingHash = 0;
    // The binding bindingHash was computed from (SetVertexProgram runs per mesh; the binding's content is fixed
    // once BindVertexInputs filled it, which resets this).
    std::atomic<const Rw4VertexBindingPC *> bindingHashOf{nullptr};
    // Per-draw pipeline lookup memo: the last draw's key and pipeline (consecutive draws mostly share them), and
    // the last vertex layout id with its inputs.
    rhi::PipelineKey lastKey{};
    rhi::Pipeline *lastPipeline = nullptr;
    uint8_t lastStrides[kMaxStreams] = {};
    uint64_t lastLayoutSeed = 0;
    uint32_t lastLayoutId = 0;
    Rw4ProgramCachedPC *ps = nullptr;
    Rw4BlendState blend{};
    Rw4DepthStencilState depthStencil{};
    Rw4RasterizerState raster{};
    uint64_t blendHash = 0, depthHash = 0, rasterHash = 0;
    uint32_t stencilRef = 0;
    Rw4PixelBuffer *colorTargets[4] = {};
    Rw4PixelBuffer *depthTarget = nullptr;
    rhi::Viewport viewport{};
    bool viewportSet = false;
    rhi::Rect scissor{};
    bool scissorSet = false;

    // command-list freshness: after Begin/Submit nothing is latched
    bool fresh = true;
    bool targetsDirty = true;
    rhi::Pipeline *boundPipeline = nullptr;
    uint32_t boundTargetW = 0, boundTargetH = 0;

    // immediate mode
    rhi::TransientAlloc immVertices{};
    rhi::TransientAlloc immIndices{};
    uint32_t immPrim = 0, immCount = 0, immIndexCount = 0, immStride = 0;
    int32_t immBaseVertex = 0;
    bool immIndex32 = false;
    std::vector<uint8_t> immStaging;  // CPU copy for the emulated types that must read their input
    bool immStaged = false;

    // final pass (design 4.5)
    rhi::BindingLayout *finalLayout = nullptr;
    rhi::Shader *finalVs = nullptr;
    rhi::Shader *finalPs = nullptr;
    rhi::Pipeline *finalPipeline = nullptr;
    rhi::Format finalFormat = rhi::Format::kUnknown;
    rhi::Texture *rampTexture = nullptr;
    rhi::TextureView *rampView = nullptr;
    bool rampDirty = false;
    uint32_t swapWidth = 0, swapHeight = 0;
    rhi::Texture *finalSource = nullptr;
    rhi::TextureView *finalSourceView = nullptr;
    // depth-as-bytes conversion (design 4.4; DEPTHBYTES_PS of final_pass.hlsl)
    rhi::Shader *depthBytesPs = nullptr;
    rhi::Pipeline *depthBytesPipeline = nullptr;
    rhi::Shader *depthBytesMsPs = nullptr;
    rhi::Pipeline *depthBytesMsPipeline = nullptr;

    // uploads at frame start (design 3.3: per-frame byte budget; a texture bound while pending is
    // uploaded whatever the budget)
    uint32_t uploadBudget = 48u << 20;

    // frames
    uint32_t syncInterval = 1;
    uint32_t frameCount = 0;
    // RE_PC_STATS=<frames>: per-interval draw statistics on stderr (debug aid for game bring-up).
    struct Stats
    {
        uint32_t draws = 0, ok = 0, noVs = 0, noPs = 0, noTargets = 0, noPipeline = 0, toPresented = 0;
    } stats;
    void *statsLastTarget = nullptr;
    uint16_t gamma[768] = {};
    bool gammaSet = false;

    // any-thread queues
    std::mutex mutex;
    std::vector<Rw4Texture *> dirtyTextures;
    // Texture pre-creation (PreCreateThread): a sampled texture's RHI texture is created by a worker as soon
    // as the texture is dirtied; EnsureTexture takes it. Under `mutex`.
    struct PreTexture
    {
        rhi::TextureDesc desc;
        rhi::Texture *texture = nullptr;  // nullptr while queued
    };
    std::unordered_map<const void *, PreTexture> preTextures;
    std::vector<Rw4Texture *> preQueue;
    std::condition_variable preCv;
    std::thread preThread;
    bool preExit = false;
    bool preEnabled = true;
    std::vector<DeferredDestroy> destroy;
    std::unordered_map<const void *, TextureExtra> textureExtra;
    std::unordered_map<const void *, RingCopy> ringCopies;
    std::unordered_map<uint64_t, AliasEntry> aliases;
    std::unordered_map<const void *, uint64_t> pixelBufferAlias;
    // Pixel buffers the game made multisampled (sampleCount > 1) that have a GPU texture: the MSAA setting's
    // live change recreates them (SetLiveVideoSettings).
    std::unordered_map<const void *, Rw4PixelBuffer *> msPixelBuffers;
    // Sample-0 depth / stencil views of the multisampled depth buffers EnsureDepthBytes reads, kept while
    // the texture lives (made per conversion, they were destroyed every frame, and each destroyed view
    // makes the D3D12 device sweep its whole descriptor-table cache). ForgetMsViews drops them.
    struct MsViews
    {
        rhi::TextureView *depth = nullptr;
        rhi::TextureView *stencil = nullptr;
    };
    std::unordered_map<const rhi::Texture *, MsViews> msViews;
    // Resolve by swap (ResolveSwap below, docs/perf_profile.md round 5): a single-sample pixel buffer group (an
    // EDRAM alias group or one buffer) whose texture went to the resolve destination and that holds the
    // destination's old texture since; its contents (what the copy would have left in it) are the destination's.
    struct SwapGroup
    {
        Rw4PixelBuffer *pb = nullptr;       // a member (all members share the texture)
        Rw4Texture *dest = nullptr;         // stale: the contents are dest's texture destTex
        rhi::Texture *destTex = nullptr;
        bool stale = false;
        bool quadSinceSwap = false;  // a full-screen quad replaced the contents since the last swap (verify)
    };
    std::unordered_map<uint64_t, SwapGroup> swapGroups;
    uint32_t staleGroups = 0;
    // Shader views travel with their textures: a texture a pixel buffer holds keeps the view it had as a resolve
    // destination (no view made or destroyed per swap: every destroyed view sweeps the descriptor caches).
    struct IdleView
    {
        rhi::TextureView *view = nullptr;
        rhi::TextureViewDesc desc;
    };
    std::unordered_map<const rhi::Texture *, IdleView> idleViews;
    // Lazy depth resolve: depth textures whose multisample resolve was skipped, and the source it would have read
    // (valid until that source is bound or cleared again: depthSerial).
    struct LazyDepth
    {
        rhi::Texture *source = nullptr;
        uint32_t serial = 0;
    };
    std::unordered_map<const void *, LazyDepth> lazyDepth;
    uint32_t depthSerial = 0;
    bool lazyDepthOff = false;  // a skipped resolve was needed after its source changed: resolve always from then on
    // Deferred multisample clears (FlushDeferredClear): the clear a resolve asks for after copying a multisampled
    // buffer is recorded when the buffer is next used, and dropped when that use is a full clear of its own.
    struct DeferredClear
    {
        bool colour = false, depth = false;
        float c[4] = {};
        float z = 1.0f;
        uint8_t s = 0;
    };
    std::unordered_map<const Rw4PixelBuffer *, DeferredClear> deferredClears;
    // Pixel shaders' no-alpha-test variants (NoAlphaTestShaderOf); a program's `pad` holds its index + 1 (0: not
    // looked at yet, ~0u: none). Appended under mutex (ProgramDestroyed reads it from any thread).
    std::deque<rhi::Shader *> noAlphaTestShaders;
    bool fullQuadHint = false;    // HintFullTargetQuad: the next draw is the post-FX full-screen quad
    bool fullQuadActive = false;  // ... and the draw being prepared is it (Draw)
    struct SwapStats
    {
        uint32_t swaps = 0, skips = 0, overwrites = 0, restores = 0, exchanges = 0, detaches = 0, lazyDepth = 0, lazyDepthDone = 0;
        uint32_t clearsDeferred = 0, clearsDropped = 0;
    } swapStats;
    // SetLiveVideoSettings, taken over at the next Present (under mutex).
    bool liveVideoPending = false;
    uint32_t liveMsaa = 0, liveAnisotropy = 0, liveFpsCap = 0, liveSync = 1;
    std::unordered_map<uint64_t, uint32_t> layoutIds;
    std::atomic<uint32_t> nextShaderId{1};
};

Core g;

// Lazy depth resolve (defined with Resolve): the flag of a depth texture whose multisample resolve was skipped.
constexpr uint8_t kTexFlagDepthUnresolved = 0x80u;
void MaterializeDepth(Rw4Texture *t);

// Deferred multisample clears (defined with Resolve).
void FlushDeferredClear(Rw4PixelBuffer *pb);
inline void FlushDeferredClears(Rw4PixelBuffer *pb)
{
    if (!g.deferredClears.empty() && pb != nullptr)
        FlushDeferredClear(pb);
}

// Resolve swap (defined with the pixel buffers).
void SettleDependents(Rw4Texture *t, bool whole);
void DetachDependentsLocked(Rw4Texture *t);

// ---- shaders -------------------------------------------------------------------------------------

const RePcShaderHeader *Container(const Rw4ProgramCachedPC *cached)
{
    return cached != nullptr ? Ptr<const RePcShaderHeader>(cached->reflection.raw) : nullptr;
}

rhi::Shader *ShaderOf(Rw4ProgramCachedPC *cached)
{
    if (cached == nullptr || cached->reflection.raw == 0)
        return nullptr;
    if (cached->rhiShader.raw != 0)
        return Ptr<rhi::Shader>(cached->rhiShader.raw);

    const RePcShaderHeader *h = Container(cached);
    const char *base = reinterpret_cast<const char *>(h);
    // The container must be whole before its code reaches the back end: a garbage header (memory reused
    // under a stale program state) once made CreateShader allocate gigabytes. Reported once per program,
    // the draws with it skipped.
    const bool sizesOk = h->totalSize >= sizeof(RePcShaderHeader) && h->totalSize <= (16u << 20) &&
                         uint64_t(h->dxilOffset) + h->dxilSize <= h->totalSize &&
                         uint64_t(h->spirvOffset) + h->spirvSize <= h->totalSize &&
                         uint64_t(h->constantsOffset) + uint64_t(h->numConstants) * sizeof(RePcShaderConstant) <= h->totalSize &&
                         uint64_t(h->stringsOffset) + h->stringsSize <= h->totalSize;
    if (h->magic != RE_PC_SHADER_MAGIC || h->version != RE_PC_SHADER_VERSION ||
        (h->stage != RE_PC_STAGE_VERTEX && h->stage != RE_PC_STAGE_PIXEL) || !sizesOk)
    {
        const unsigned char *u = reinterpret_cast<const unsigned char *>(h);
        sk8pc::Logf("[re_pc] ShaderOf: program %p has no valid RWSH container at %p (bytes %02X%02X%02X%02X %02X%02X%02X%02X, "
                    "version %u stage %u total %u dxil %u+%u spirv %u+%u): its draws are skipped\n",
                    (void *)cached, (const void *)h, u[0], u[1], u[2], u[3], u[4], u[5], u[6], u[7], h->version, h->stage,
                    h->totalSize, h->dxilOffset, h->dxilSize, h->spirvOffset, h->spirvSize);
        cached->reflection.raw = 0;
        return nullptr;
    }
    rhi::ShaderDesc desc;
    desc.stage = h->stage == RE_PC_STAGE_VERTEX ? rhi::ShaderStage::kVertex : rhi::ShaderStage::kPixel;
    desc.name = h->stage == RE_PC_STAGE_VERTEX ? "renderengine VS" : "renderengine PS";
    if ((h->flags & RE_PC_SHADER_HAS_DXIL) != 0 && h->dxilSize != 0)
    {
        desc.dxil = base + h->dxilOffset;
        desc.dxil_size = h->dxilSize;
    }
    if ((h->flags & RE_PC_SHADER_HAS_SPIRV) != 0 && h->spirvSize != 0)
    {
        desc.spirv = base + h->spirvOffset;
        desc.spirv_size = h->spirvSize;
    }
    rhi::Shader *shader = g.device->CreateShader(desc);
    if (shader == nullptr)
    {
        SK8_STUB_MSG("re_pc: RWSH container without code for this back end (shader skipped)");
        cached->reflection.raw = 0;  // do not try again
        return nullptr;
    }
    cached->rhiShader.raw = Raw(shader);
    return shader;
}

// The pixel shader's variant without the alpha test (RE_PC_SHADER_NO_ALPHA_TEST_VARIANT), for draws with the alpha
// test off. Every material pixel shader writes SV_Coverage and may discard (the per-sample alpha test,
// docs/video_settings.md "MSAA"), so the GPU could only test depth after running it, also for the ~85 % of scene draws
// without the alpha test: the variant computes the same colour without either, so depth is tested first (early Z).
// With the test off the coverage written was all samples and nothing was discarded: the same pixels result.
// RE_PC_NO_ALPHA_TEST_VARIANT=0: always the full shader.
rhi::Shader *NoAlphaTestShaderOf(Rw4ProgramCachedPC *cached)
{
    static const bool enabled = [] {
        const char *e = std::getenv("RE_PC_NO_ALPHA_TEST_VARIANT");
        return e == nullptr || std::atoi(e) != 0;
    }();
    const RePcShaderHeader *h = Container(cached);
    if (!enabled || h == nullptr || (h->flags & RE_PC_SHADER_NO_ALPHA_TEST_VARIANT) == 0)
        return nullptr;
    if (cached->pad == ~0u)
        return nullptr;
    if (cached->pad != 0)
        return g.noAlphaTestShaders[cached->pad - 1];
    rhi::Shader *shader = nullptr;
    const char *base = reinterpret_cast<const char *>(h);
    if (uint64_t(h->reserved1) + sizeof(RePcShaderVariant) <= h->totalSize)
    {
        const RePcShaderVariant *v = reinterpret_cast<const RePcShaderVariant *>(base + h->reserved1);
        if (v->magic == RE_PC_SHADER_VARIANT_MAGIC && uint64_t(v->dxilOffset) + v->dxilSize <= h->totalSize &&
            uint64_t(v->spirvOffset) + v->spirvSize <= h->totalSize)
        {
            rhi::ShaderDesc desc;
            desc.stage = rhi::ShaderStage::kPixel;
            desc.name = "renderengine PS (no alpha test)";
            if (v->dxilSize != 0)
            {
                desc.dxil = base + v->dxilOffset;
                desc.dxil_size = v->dxilSize;
            }
            if (v->spirvSize != 0)
            {
                desc.spirv = base + v->spirvOffset;
                desc.spirv_size = v->spirvSize;
            }
            shader = g.device->CreateShader(desc);
        }
    }
    if (shader == nullptr)
    {
        cached->pad = ~0u;
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(g.mutex);
    g.noAlphaTestShaders.push_back(shader);
    cached->pad = static_cast<uint32_t>(g.noAlphaTestShaders.size());
    return shader;
}

// ---- textures ------------------------------------------------------------------------------------

rhi::TextureViewDesc DefaultViewDesc(const Rw4Texture *t)
{
    rhi::TextureViewDesc vd;
    vd.dimension = t->type == RW4_TEXTYPE_CUBE ? rhi::ViewDimension::kCube
                   : t->type == RW4_TEXTYPE_VOLUME ? rhi::ViewDimension::k3D
                                               : rhi::ViewDimension::k2D;
    const RePcPixelFormatInfo *info = FindPixel(RePcTextureXboxFormat(t));
    if (info != nullptr && info->handling == RE_PF_SWIZZLE)
    {
        for (int i = 0; i < 4; ++i)
            vd.swizzle[i] = SwizzleOf(info->swizzle[i]);
    }
    return vd;
}

rhi::TextureKind KindOf(const Rw4Texture *t)
{
    return t->type == RW4_TEXTYPE_CUBE ? rhi::TextureKind::kCube
           : t->type == RW4_TEXTYPE_VOLUME ? rhi::TextureKind::k3D
                                       : rhi::TextureKind::k2D;
}

bool IsDepthFormat(uint32_t dxgi)
{
    return dxgi == 45 || dxgi == 20 || dxgi == 40 || dxgi == 55;
}

// Creates a render-target / depth capable texture for a renderable texture (resolve destination).
rhi::Texture *CreateRenderableTexture(Rw4Texture *t)
{
    rhi::TextureDesc d;
    d.kind = KindOf(t);
    d.width = t->width;
    d.height = t->height;
    d.depth = RePcTextureDepth(t);
    d.mip_levels = t->mipLevels != 0 ? t->mipLevels : 1;
    d.format = rhi::FormatFromDxgi(DxgiOf(t));
    d.usage = (IsDepthFormat(DxgiOf(t)) ? rhi::kTextureUsageDepthStencil : rhi::kTextureUsageRenderTarget) |
              rhi::kTextureUsageCopySource;
    d.initial_state = rhi::ResourceState::kShaderResource;
    if (d.format == rhi::Format::kUnknown)
        return nullptr;
    return g.device->CreateTexture(d);
}

// The texture data object (rw4w32_abi.h): raw levels, D3D12 subresource order (per face / slice all mips,
// largest first), tightly packed, no header. Everything about it is in the Rw4Texture object.
uint32_t SliceCount(const Rw4Texture *t)
{
    return t->type == RW4_TEXTYPE_CUBE ? 6u : 1u;
}

void UploadTextureContents(Rw4Texture *t, rhi::Texture *tex)
{
    const uint8_t *data = Ptr<const uint8_t>(t->data.raw);
    if (data == nullptr)
        return;
    const rhi::Format format = tex->format();
    const uint32_t depth = RePcTextureDepth(t);
    const uint32_t mips = std::max<uint32_t>(1, t->mipLevels);
    const uint8_t *end = data + RePcTextureSize(DxgiOf(t), RePcTextureFaces(t), t->width, t->height, RePcTextureDepth(t), mips);
    g.cmd->Transition(tex, rhi::ResourceState::kCopyDest);
    for (uint32_t slice = 0; slice < SliceCount(t); ++slice)
    {
        for (uint32_t mip = 0; mip < mips; ++mip)
        {
            const uint32_t w = std::max(1u, static_cast<uint32_t>(t->width) >> mip);
            const uint32_t h = std::max(1u, static_cast<uint32_t>(t->height) >> mip);
            const uint32_t d = std::max(1u, depth >> mip);
            const uint32_t bytes = RePcTextureLevelSize(DxgiOf(t), t->width, t->height, depth, mip, nullptr, nullptr);
            if (bytes == 0 || data + bytes > end)
            {
                Log("[re_pc] texture %p: data object shorter than its levels (format %u %ux%u, %u mips)\n",
                    static_cast<void *>(t), DxgiOf(t), t->width, t->height, mips);
                g.cmd->Transition(tex, rhi::ResourceState::kShaderResource);
                return;
            }
            // RE_PC_DUMP_VOLUMES=<dir>: each upload of a volume texture's first level as <dir>\vol_<frame>_<w>x<h>x<d>_f<fmt>.bin.
            if (mip == 0 && t->type == RW4_TEXTYPE_VOLUME && std::getenv("RE_PC_DUMP_VOLUMES") != nullptr)
                std::fprintf(stderr, "re_pc: volume upload %p %ux%ux%u (depth field %u) fmt %u frame %u\n", static_cast<void *>(t), w, h, d,
                             t->depth, DxgiOf(t), g.frameCount);
            if (d > 1 && mip == 0)
                if (const char *dir = std::getenv("RE_PC_DUMP_VOLUMES"))
                {
                    char path[1024];
                    std::snprintf(path, sizeof(path), "%s/vol_%06u_%ux%ux%u_f%u.bin", dir, g.frameCount, w, h, d, DxgiOf(t));
                    if (FILE *f = std::fopen(path, "wb"))
                    {
                        std::fwrite(data, 1, bytes, f);
                        std::fclose(f);
                    }
                }
            rhi::UploadTextureSubresource(g.cmd, tex, mip, slice, data, rhi::FormatRowBytes(format, w), w, h, d);
            data += bytes;
        }
    }
    g.cmd->Transition(tex, rhi::ResourceState::kShaderResource);
}

rhi::TextureDesc SampledDesc(const Rw4Texture *t)
{
    rhi::TextureDesc d;
    d.kind = KindOf(t);
    d.width = std::max<uint32_t>(1, t->width);
    d.height = std::max<uint32_t>(1, t->height);
    d.depth = RePcTextureDepth(t);
    d.mip_levels = std::max<uint32_t>(1, t->mipLevels);
    d.format = rhi::FormatFromDxgi(DxgiOf(t));
    d.usage = rhi::kTextureUsageCopySource;
    d.initial_state = rhi::ResourceState::kCopyDest;
    return d;
}

bool SameDesc(const rhi::TextureDesc &a, const rhi::TextureDesc &b)
{
    return a.kind == b.kind && a.width == b.width && a.height == b.height && a.depth == b.depth &&
           a.mip_levels == b.mip_levels && a.sample_count == b.sample_count && a.format == b.format &&
           a.usage == b.usage && a.initial_state == b.initial_state;
}

// ---- texture pre-creation (frame-time hitches, docs/perf_profile.md) ---------------------------------
// A texture's RHI resource (a committed resource) costs the creating thread ~0.2-0.4 ms. A streamed district or
// a front end screen dirties dozens of textures at once and DrainQueues created them all on the render thread
// at the start of the next frame (6-20 ms frames). The worker below creates the RHI texture of a newly dirtied
// sampled texture as soon as it is dirtied (Device::CreateTexture is thread-safe); EnsureTexture takes it when
// its description still matches the texture, else creates one as before. Contents are uploaded on the render
// thread at the same point as before, so nothing changes in what a frame shows. RE_PC_TEXTURE_PRECREATE=0: off.

// Under g.mutex: queue the creation of `t`'s texture if it has none yet and is a plain sampled texture.
void QueuePreCreateLocked(Rw4Texture *t)
{
    if (!g.preEnabled || !g.preThread.joinable() || t->texture.raw != 0 || t->data.raw == 0 ||
        (t->flags & (RW4_TEXFLAG_RENDERTARGET | RE_PC_TEXFLAG_ALIAS)) != 0)
        return;
    const rhi::TextureDesc desc = SampledDesc(t);
    if (desc.format == rhi::Format::kUnknown)
        return;
    auto res = g.preTextures.emplace(t, Core::PreTexture{});
    if (!res.second)
        return;  // queued or made already
    res.first->second.desc = desc;
    g.preQueue.push_back(t);
    g.preCv.notify_one();
}

// Under g.mutex: forget `t`'s pre-created texture (destroyed / resized / taken over); the worker drops a creation
// that finishes for a texture no longer listed.
void ForgetPreCreatedLocked(const void *t)
{
    auto it = g.preTextures.find(t);
    if (it == g.preTextures.end())
        return;
    if (it->second.texture != nullptr)
    {
        DeferredDestroy d;
        d.texture = it->second.texture;
        g.destroy.push_back(d);
    }
    g.preTextures.erase(it);
}

void PreCreateThread()
{
    std::unique_lock<std::mutex> lock(g.mutex);
    for (;;)
    {
        g.preCv.wait(lock, [] { return g.preExit || !g.preQueue.empty(); });
        if (g.preExit)
            return;
        Rw4Texture *t = g.preQueue.front();
        g.preQueue.erase(g.preQueue.begin());
        auto it = g.preTextures.find(t);
        if (it == g.preTextures.end() || it->second.texture != nullptr)
            continue;
        const rhi::TextureDesc desc = it->second.desc;
        lock.unlock();
        rhi::Texture *tex = g.device->CreateTexture(desc);
        lock.lock();
        it = g.preTextures.find(t);
        if (it != g.preTextures.end() && it->second.texture == nullptr && SameDesc(it->second.desc, desc))
        {
            it->second.texture = tex;
        }
        else if (tex != nullptr)
        {
            DeferredDestroy d;
            d.texture = tex;
            g.destroy.push_back(d);
        }
    }
}

rhi::Texture *CreateSampledTexture(Rw4Texture *t)
{
    const rhi::TextureDesc d = SampledDesc(t);
    if (d.format == rhi::Format::kUnknown)
    {
        Log("[re_pc] texture %p: DXGI format %u has no RHI format\n", static_cast<void *>(t), DxgiOf(t));
        return nullptr;
    }
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        auto it = g.preTextures.find(t);
        if (it != g.preTextures.end())
        {
            // Made and matching: taken over. Made for an older description: dropped. Still being made: the
            // worker drops it when it finds the entry gone.
            rhi::Texture *pre = it->second.texture;
            const bool same = SameDesc(it->second.desc, d);
            g.preTextures.erase(it);
            if (pre != nullptr && same)
                return pre;
            if (pre != nullptr)
            {
                DeferredDestroy dd;
                dd.texture = pre;
                g.destroy.push_back(dd);
            }
        }
    }
    return g.device->CreateTexture(d);
}

// The RGBA8 copy of a depth texture in the Xbox byte layout for its colour alias `alias` (design 4.4): made
// on first use, converted again whenever the owner had a resolve since (ConvertDepthBytesAfterResolve).
// Owner thread, outside a draw's state setup (it draws).
rhi::Pipeline *DepthBytesPipeline(bool multisampled)
{
    rhi::Shader *&shader = multisampled ? g.depthBytesMsPs : g.depthBytesPs;
    rhi::Pipeline *&pipeline = multisampled ? g.depthBytesMsPipeline : g.depthBytesPipeline;
    if (pipeline != nullptr)
        return pipeline;
    if (shader == nullptr)
    {
        rhi::ShaderDesc ps;
        ps.stage = rhi::ShaderStage::kPixel;
        ps.name = multisampled ? "depth bytes MS PS" : "depth bytes PS";
        ps.dxil = multisampled ? depthbytes_ms_ps_dxil : depthbytes_ps_dxil;
        ps.dxil_size = multisampled ? depthbytes_ms_ps_dxil_size : depthbytes_ps_dxil_size;
        ps.spirv = multisampled ? depthbytes_ms_ps_spv : depthbytes_ps_spv;
        ps.spirv_size = multisampled ? depthbytes_ms_ps_spv_size : depthbytes_ps_spv_size;
        shader = g.device->CreateShader(ps);
        if (shader == nullptr)
            return nullptr;
    }
    rhi::GraphicsPipelineDesc pd;
    pd.layout = g.finalLayout;
    pd.vs = g.finalVs;
    pd.ps = shader;
    pd.rt_count = 1;
    pd.rt_formats[0] = rhi::Format::kR8G8B8A8_UNORM;
    pd.name = multisampled ? "depth bytes MS" : "depth bytes";
    pipeline = g.device->CreateGraphicsPipeline(pd);
    return pipeline;
}

void EnsureDepthBytes(Rw4Texture *alias, Rw4Texture *owner, bool convert, rhi::Texture *msSource)
{
    rhi::Texture *ownerTex = Ptr<rhi::Texture>(owner->texture.raw);
    if (ownerTex == nullptr || g.cmd == nullptr)
        return;
    TextureExtra &e = g.textureExtra[alias];
    if (e.bytesTex == nullptr)
    {
        rhi::TextureDesc d;
        d.width = ownerTex->desc().width;
        d.height = ownerTex->desc().height;
        d.format = rhi::Format::kR8G8B8A8_UNORM;
        d.usage = rhi::kTextureUsageRenderTarget;
        d.initial_state = rhi::ResourceState::kRenderTarget;
        e.bytesTex = g.device->CreateTexture(d);
        if (e.bytesTex == nullptr)
            return;
        e.bytesView = g.device->CreateTextureView(e.bytesTex, rhi::TextureViewDesc());
        e.bytesGeneration = ~0u;
    }
    TextureExtra &o = g.textureExtra[owner];
    TextureExtra &a = g.textureExtra[alias];  // (the insertion above may have moved `e`)
    if (!convert || a.bytesGeneration == o.generation)
        return;
    if (o.depthView == nullptr)
    {
        rhi::TextureViewDesc vd;
        o.depthView = g.device->CreateTextureView(ownerTex, vd);
        vd.aspect = rhi::ViewAspect::kStencil;
        o.stencilSourceView = g.device->CreateTextureView(ownerTex, vd);
    }
    // A multisampled source: read sample 0 of it (the resolved owner has no stencil after D3D12's
    // depth resolve). Its views live for this conversion only.
    rhi::TextureView *depthView = o.depthView, *stencilView = o.stencilSourceView;
    if (msSource != nullptr)
    {
        Core::MsViews &mv = g.msViews[msSource];
        if (mv.depth == nullptr || mv.stencil == nullptr)
        {
            rhi::TextureViewDesc vd;
            vd.dimension = rhi::ViewDimension::k2DMS;
            if (mv.depth == nullptr)
                mv.depth = g.device->CreateTextureView(msSource, vd);
            vd.aspect = rhi::ViewAspect::kStencil;
            if (mv.stencil == nullptr)
                mv.stencil = g.device->CreateTextureView(msSource, vd);
        }
        depthView = mv.depth;
        stencilView = mv.stencil;
    }
    rhi::Pipeline *pipeline = DepthBytesPipeline(msSource != nullptr);
    if (pipeline == nullptr || depthView == nullptr || stencilView == nullptr)
        return;

    const uint32_t w = a.bytesTex->desc().width, h = a.bytesTex->desc().height;
    PerfFineBegin(msSource != nullptr ? "re: depth bytes (MS source)" : "re: depth bytes");
    g.cmd->Transition(msSource != nullptr ? msSource : ownerTex, rhi::ResourceState::kShaderResource);
    g.cmd->Transition(a.bytesTex, rhi::ResourceState::kRenderTarget);
    rhi::RenderTarget rt;
    rt.texture = a.bytesTex;
    g.cmd->SetRenderTargets(1, &rt, nullptr);
    g.cmd->SetBindingLayout(g.finalLayout);
    g.cmd->SetPipeline(pipeline);
    rhi::Viewport vp;
    vp.width = static_cast<float>(w);
    vp.height = static_cast<float>(h);
    g.cmd->SetViewport(vp);
    g.cmd->SetScissor(rhi::Rect{0, 0, static_cast<int32_t>(w), static_cast<int32_t>(h)});
    g.cmd->SetPrimitiveTopology(rhi::PrimitiveTopology::kTriangleList);
    const float params[4] = {0, 0, 0, 0};
    g.cmd->SetConstants(0, params, sizeof(params));
    g.cmd->SetTexture(1, 0, depthView);
    g.cmd->SetTexture(2, 0, stencilView);
    rhi::SamplerDesc sd;
    g.cmd->SetSampler(3, 0, g.device->CreateSampler(sd));
    g.cmd->Draw(3, 0);
    g.cmd->Transition(a.bytesTex, rhi::ResourceState::kShaderResource);
    a.bytesGeneration = o.generation;
    // The game's layout, targets and state must be bound again.
    g.fresh = true;
    g.targetsDirty = true;
    g.boundPipeline = nullptr;
}

// After a resolve into `dest`: the colour (byte) aliases of it are converted again.
// RE_PC_TRACE_FRAME + RE_PC_SCREENSHOT: raw dumps of the traced frame's resolve destinations (and depth byte
// copies) as <dir>/tex_<frame>_<n>_<tag>_<w>x<h>_f<format>.bin (rows tightly packed). Debug aid.
void AfterSubmit();

void DumpTraceTexture(rhi::Texture *tex, const char *tag)
{
    static const long traceFrame = std::getenv("RE_PC_TRACE_FRAME") != nullptr ? std::atol(std::getenv("RE_PC_TRACE_FRAME")) : -1;
    static const char *dir = std::getenv("RE_PC_SCREENSHOT");
    if (tex == nullptr || dir == nullptr || traceFrame < 0 || static_cast<long>(g.frameCount) != traceFrame || g.cmd == nullptr ||
        tex->desc().sample_count > 1 || rhi::GetFormatInfo(tex->format()).depth)
        return;
    static uint32_t n = 0;
    const uint32_t w = tex->desc().width, h = tex->desc().height;
    const uint32_t rowBytes = rhi::FormatRowBytes(tex->format(), w);
    const uint32_t rows = rhi::FormatRowCount(tex->format(), h);
    const uint32_t pitch = rhi::AlignUp(rowBytes, rhi::kRowPitchAlignment);
    rhi::BufferDesc bd;
    bd.size = static_cast<uint64_t>(pitch) * rows;
    bd.heap = rhi::HeapKind::kReadback;
    rhi::Buffer *rb = g.device->CreateBuffer(bd);
    if (rb == nullptr)
        return;
    const rhi::ResourceState before = tex->state();
    g.cmd->Transition(tex, rhi::ResourceState::kCopySource);
    g.cmd->CopyTextureToBuffer(rb, 0, pitch, tex, 0, 0, w, h);
    g.cmd->Transition(tex, before);
    const uint64_t submission = g.device->Submit();
    AfterSubmit();
    g.device->WaitForSubmission(submission);
    g.device->InvalidateForRead(rb, 0, bd.size);
    if (const uint8_t *src = static_cast<const uint8_t *>(g.device->Map(rb)))
    {
        char path[1024];
        std::snprintf(path, sizeof(path), "%s/tex_%06u_%03u_%s_%ux%u_f%d.bin", dir, g.frameCount, n++, tag, w, h, static_cast<int>(tex->format()));
        if (FILE *f = std::fopen(path, "wb"))
        {
            for (uint32_t r = 0; r < rows; ++r)
                std::fwrite(src + static_cast<size_t>(r) * pitch, 1, rowBytes, f);
            std::fclose(f);
        }
        g.device->Unmap(rb);
    }
    g.device->DestroyDeferred(rb);
}

void ConvertDepthBytesAfterResolve(Rw4Texture *dest, rhi::Texture *msSource)
{
    ++g.textureExtra[dest].generation;
    std::vector<Rw4Texture *> aliases;
    for (auto &kv : g.textureExtra)
        if (kv.second.aliasOwner == dest && kv.second.stencilAlias)
            aliases.push_back(const_cast<Rw4Texture *>(static_cast<const Rw4Texture *>(kv.first)));
    for (Rw4Texture *a : aliases)
        EnsureDepthBytes(a, dest, true, msSource);
    static const long traceFrame = std::getenv("RE_PC_TRACE_FRAME") != nullptr ? std::atol(std::getenv("RE_PC_TRACE_FRAME")) : -1;
    if (traceFrame >= 0 && static_cast<long>(g.frameCount) == traceFrame)
    {
        std::fprintf(stderr, "re_pc trace: depth resolve into %p (%ux%u, ms %d): %zu byte aliases", static_cast<void *>(dest), dest->width,
                     dest->height, msSource != nullptr ? 1 : 0, aliases.size());
        for (Rw4Texture *a : aliases)
        {
            std::fprintf(stderr, " %p->%p", static_cast<void *>(a), static_cast<void *>(g.textureExtra[a].bytesTex));
            DumpTraceTexture(g.textureExtra[a].bytesTex, "depthbytes");
        }
        std::fprintf(stderr, "\n");
    }
}

// Owner thread: makes / refreshes the RHI objects of a texture. True when it has a view.
bool EnsureTexture(Rw4Texture *t)
{
    if (t == nullptr || g.cmd == nullptr)
        return false;

    if ((t->flags & RE_PC_TEXFLAG_ALIAS) != 0)
    {
        auto it = g.textureExtra.find(t);
        if (it == g.textureExtra.end() || it->second.aliasOwner == nullptr)
            return false;
        Rw4Texture *owner = it->second.aliasOwner;
        const bool bytesAlias = it->second.stencilAlias;
        // A byte alias is converted from the multisampled source itself: it does not need the owner's skipped
        // depth resolve (LazyDepthResolve), every other use does.
        const bool ownerReady = bytesAlias && (owner->flags & (RE_PC_TEXFLAG_PENDING | RE_PC_TEXFLAG_DIRTY)) == 0 &&
                                owner->texture.raw != 0 && ViewOf(owner) != nullptr;
        if (!ownerReady && !EnsureTexture(owner))
            return false;
        rhi::Texture *ownerTex = Ptr<rhi::Texture>(owner->texture.raw);
        if (bytesAlias)
        {
            // The Xbox reads these as colour bytes of the depth surface: bind the converted copy.
            if (g.textureExtra[t].bytesTex == nullptr)
                EnsureDepthBytes(t, owner, false, nullptr);  // made here, filled by the next resolve (no draw inside a draw)
            const TextureExtra &e = g.textureExtra[t];  // (looked up again: the call may rehash the map)
            if (e.bytesTex == nullptr || e.bytesView == nullptr)
                return false;
            t->texture.raw = Raw(e.bytesTex);
            SetView(t, e.bytesView);
            return true;
        }
        if (t->texture.raw != owner->texture.raw || ViewOf(t) == nullptr)
        {
            rhi::TextureViewDesc vd = DefaultViewDesc(owner);
            vd.aspect = it->second.stencilAlias ? rhi::ViewAspect::kStencil : rhi::ViewAspect::kDefault;
            t->texture.raw = owner->texture.raw;
            SetView(t, g.device->CreateTextureView(ownerTex, vd));
        }
        return ViewOf(t) != nullptr;
    }

    const bool pending = (t->flags & (RE_PC_TEXFLAG_PENDING | RE_PC_TEXFLAG_DIRTY | kTexFlagDepthUnresolved)) != 0;
    if (t->texture.raw != 0 && !pending)
        return ViewOf(t) != nullptr;
    if ((t->flags & kTexFlagDepthUnresolved) != 0)
    {
        MaterializeDepth(t);
        if (t->texture.raw != 0 && (t->flags & (RE_PC_TEXFLAG_PENDING | RE_PC_TEXFLAG_DIRTY)) == 0)
            return ViewOf(t) != nullptr;
    }

    rhi::Texture *tex = Ptr<rhi::Texture>(t->texture.raw);
    const bool renderable = (t->flags & RW4_TEXFLAG_RENDERTARGET) != 0;
    if (tex == nullptr)
    {
        if (renderable || t->data.raw == 0)
        {
            tex = CreateRenderableTexture(t);
            if (tex != nullptr && t->data.raw != 0 && (t->flags & RE_PC_TEXFLAG_DIRTY) != 0)
                UploadTextureContents(t, tex);
        }
        else
        {
            tex = CreateSampledTexture(t);
            if (tex != nullptr)
                UploadTextureContents(t, tex);
        }
        if (tex == nullptr)
        {
            t->flags = static_cast<uint8_t>(t->flags & ~(RE_PC_TEXFLAG_PENDING | RE_PC_TEXFLAG_DIRTY));
            return false;
        }
        t->texture.raw = Raw(tex);
        SetView(t, g.device->CreateTextureView(tex, DefaultViewDesc(t)));
    }
    else if ((t->flags & RE_PC_TEXFLAG_DIRTY) != 0 && t->data.raw != 0)
    {
        SettleDependents(t, false);
        tex = Ptr<rhi::Texture>(t->texture.raw);
        UploadTextureContents(t, tex);
    }
    t->flags = static_cast<uint8_t>(t->flags & ~(RE_PC_TEXFLAG_PENDING | RE_PC_TEXFLAG_DIRTY));
    return ViewOf(t) != nullptr;
}

// Before a texture is destroyed: the multisampled-depth views EnsureDepthBytes kept of it go with it.
void ForgetMsViews(const rhi::Texture *tex)
{
    if (tex == nullptr)
        return;
    auto it = g.msViews.find(tex);
    if (it == g.msViews.end())
        return;
    g.device->DestroyDeferred(it->second.depth);
    g.device->DestroyDeferred(it->second.stencil);
    g.msViews.erase(it);
}

// A renderable texture made from arena data (no RT usage) must be remade before it can be a resolve target.
rhi::Texture *EnsureResolveDestination(Rw4Texture *t)
{
    auto &extra = g.textureExtra[t];
    if (t->texture.raw != 0 && extra.renderTargetCapable)
        return Ptr<rhi::Texture>(t->texture.raw);

    if (t->texture.raw != 0)
    {
        DeferredDestroy d;
        d.texture = Ptr<rhi::Texture>(t->texture.raw);
        d.view = ViewOf(t);
        g.device->DestroyDeferred(d.view);
        ForgetMsViews(d.texture);
        g.device->DestroyDeferred(d.texture);
        t->texture.raw = 0;
        SetView(t, nullptr);
    }
    rhi::Texture *tex = CreateRenderableTexture(t);
    if (tex == nullptr)
        return nullptr;
    t->texture.raw = Raw(tex);
    rhi::TextureViewDesc vd = DefaultViewDesc(t);
    SetView(t, g.device->CreateTextureView(tex, vd));
    t->flags = static_cast<uint8_t>((t->flags | RW4_TEXFLAG_RENDERTARGET) & ~(RE_PC_TEXFLAG_PENDING | RE_PC_TEXFLAG_DIRTY));
    extra.renderTargetCapable = true;
    return tex;
}

void DrainQueues()
{
    std::vector<Rw4Texture *> dirty;
    std::vector<DeferredDestroy> destroy;
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        dirty.swap(g.dirtyTextures);
        destroy.swap(g.destroy);
    }
    for (const DeferredDestroy &d : destroy)
    {
        g.device->DestroyDeferred(d.view);
        g.device->DestroyDeferred(d.view2);
        ForgetMsViews(d.texture);
        g.device->DestroyDeferred(d.texture);
        g.device->DestroyDeferred(d.buffer);
        g.device->DestroyDeferred(d.shader);
    }
    // Uploads at frame start within the per-frame budget; the rest waits for the next frame (or its
    // first bind).
    // A texture whose RHI texture the pre-creation worker is still making waits too (it is not made here
    // a second time); a bind before then creates it as before.
    uint64_t spent = 0;
    size_t done = 0;
    std::vector<Rw4Texture *> waiting;
    for (; done < dirty.size() && spent < g.uploadBudget; ++done)
    {
        Rw4Texture *t = dirty[done];
        if (t->texture.raw == 0)
        {
            std::lock_guard<std::mutex> lock(g.mutex);
            auto it = g.preTextures.find(t);
            if (it != g.preTextures.end() && it->second.texture == nullptr)
            {
                waiting.push_back(t);
                continue;
            }
        }
        spent += RePcTextureSize(DxgiOf(t), RePcTextureFaces(t), t->width, t->height, RePcTextureDepth(t),
                                 std::max<uint32_t>(1, t->mipLevels));
        EnsureTexture(t);
    }
    if (done < dirty.size() || !waiting.empty())
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        g.dirtyTextures.insert(g.dirtyTextures.begin(), dirty.begin() + done, dirty.end());
        // (only those still listed: TextureDestroyed on another thread since forgot the others)
        for (Rw4Texture *t : waiting)
            if (g.preTextures.count(t) != 0)
                g.dirtyTextures.insert(g.dirtyTextures.begin(), t);
    }
}

// ---- pixel buffers -------------------------------------------------------------------------------

uint64_t AliasKey(const Rw4PixelBuffer *pb)
{
    return (static_cast<uint64_t>(pb->edramBase) << 40) ^ (static_cast<uint64_t>(pb->type & 1) << 39) ^
           (static_cast<uint64_t>(pb->dxgiFormat) << 31) ^ (static_cast<uint64_t>(pb->width) << 16) ^
           (static_cast<uint64_t>(pb->height) << 2) ^ pb->sampleCount;
}

rhi::Texture *PixelBufferTexture(Rw4PixelBuffer *pb)
{
    if (pb == nullptr)
        return nullptr;
    if (pb->gpuTexture.raw != 0)
        return Ptr<rhi::Texture>(pb->gpuTexture.raw);

    const bool depth = pb->type == 1;
    rhi::TextureDesc d;
    d.width = pb->width;
    d.height = pb->height;
    d.format = rhi::FormatFromDxgi(pb->dxgiFormat);
    if (d.format == rhi::Format::kUnknown)
        return nullptr;
    // The MSAA video setting replaces the count of the game's multisampled buffers (its 2x / 4x modes);
    // colour and depth of a target get the same count (the device's support for the format clamps it).
    uint32_t samples = pb->sampleCount != 0 ? pb->sampleCount : 1;
    if (samples > 1 && g.params.msaaSamples != 0)
        samples = g.params.msaaSamples;
    d.sample_count = g.device->GetSupportedSampleCount(d.format, samples);
    if (pb->sampleCount > 1)
    {
        if (d.sample_count != samples)
            Log("[re_pc] msaa: %ux is not supported for format %d by this device, %u samples used (%ux%u %s)\n", samples,
                int(d.format), d.sample_count, d.width, d.height, depth ? "depth" : "colour");
        else
            Log("[re_pc] msaa: %u samples, %ux%u %s (format %d)\n", d.sample_count, d.width, d.height, depth ? "depth" : "colour",
                int(d.format));
        std::lock_guard<std::mutex> lock(g.mutex);
        g.msPixelBuffers[pb] = pb;
    }
    d.usage = (depth ? rhi::kTextureUsageDepthStencil : rhi::kTextureUsageRenderTarget) | rhi::kTextureUsageCopySource;
    d.initial_state = depth ? rhi::ResourceState::kDepthWrite : rhi::ResourceState::kRenderTarget;
    d.clear_depth = 1.0f;

    // FLAG_DONTALLOCATE surfaces placed with Xbox2SetBaseEDRAM share by alias key (design 4.1).
    const bool aliasable = (pb->flags & 1u) != 0;
    rhi::Texture *tex = nullptr;
    if (aliasable)
    {
        const uint64_t key = AliasKey(pb);
        AliasEntry &e = g.aliases[key];
        if (e.texture == nullptr)
            e.texture = g.device->CreateTexture(d);
        tex = e.texture;
        if (tex != nullptr)
        {
            ++e.users;
            g.pixelBufferAlias[pb] = key;
        }
    }
    else
    {
        tex = g.device->CreateTexture(d);
    }
    pb->gpuTexture.raw = Raw(tex);
    return tex;
}

// ---- resolve by swap -------------------------------------------------------------------------------
// The Xbox renders into EDRAM and resolves (copies) the result into a texture. The PC's pixel buffers are
// textures of their own, so every resolve was a GPU copy: per frame two at the render size (visual FX, uber)
// and a dozen smaller ones (bloom, depth of field), ~0.4 ms of GPU time at 3440x1440. A whole-surface resolve of
// a single-sample buffer into a texture of the same size and format exchanges the two textures instead: the
// destination gets the rendered texture, the buffer (its EDRAM alias group: all members share the texture) the
// destination's old one, and the group is "stale": its contents by the copy rule are the destination's texture.
// Before a stale group's own contents are needed (a draw that may not cover the whole target, a partial clear,
// a resolve from it into something else, the Present) they are copied back (restore: the old cost); the
// post-FX full-screen quad (HintFullTargetQuad, with a state that writes every pixel) or a full clear replaces
// them without a copy. Before the destination is written again or gives its texture away while a group
// depends on it, the group takes its contents back: by exchanging the textures when the write covers the whole
// destination, else by the copy. So every texture and pixel buffer holds what the copies gave it.
// RE_PC_RESOLVE_SWAP=0: copies as before; 2: verify (a stale texture is cleared to magenta before a full-screen
// quad replaces it: a pixel the quad leaves shows).

int SwapMode()
{
    static const int mode = [] {
        const char *e = std::getenv("RE_PC_RESOLVE_SWAP");
        return e != nullptr ? std::atoi(e) : 1;
    }();
    return mode;
}

uint64_t GroupKey(const Rw4PixelBuffer *pb)
{
    auto it = g.pixelBufferAlias.find(pb);
    return it != g.pixelBufferAlias.end() ? it->second : (static_cast<uint64_t>(reinterpret_cast<uintptr_t>(pb)) | (1ull << 63));
}

Core::SwapGroup *StaleGroupOf(const Rw4PixelBuffer *pb)
{
    if (g.staleGroups == 0 || pb == nullptr)
        return nullptr;
    auto it = g.swapGroups.find(GroupKey(pb));
    return it != g.swapGroups.end() && it->second.stale ? &it->second : nullptr;
}

void MarkFresh(Core::SwapGroup &sg)
{
    if (sg.stale)
    {
        sg.stale = false;
        --g.staleGroups;
    }
}

// The texture of `pb`'s group (every member of an EDRAM alias group).
void SetGroupTexture(Rw4PixelBuffer *pb, rhi::Texture *tex)
{
    auto it = g.pixelBufferAlias.find(pb);
    if (it == g.pixelBufferAlias.end())
    {
        pb->gpuTexture.raw = Raw(tex);
        return;
    }
    const uint64_t key = it->second;
    g.aliases[key].texture = tex;
    for (auto &kv : g.pixelBufferAlias)
        if (kv.second == key)
            static_cast<Rw4PixelBuffer *>(const_cast<void *>(kv.first))->gpuTexture.raw = Raw(tex);
}

bool SameViewDesc(const rhi::TextureViewDesc &a, const rhi::TextureViewDesc &b)
{
    return a.dimension == b.dimension && a.format == b.format && a.aspect == b.aspect && a.base_mip == b.base_mip &&
           a.mip_levels == b.mip_levels && a.swizzle[0] == b.swizzle[0] && a.swizzle[1] == b.swizzle[1] &&
           a.swizzle[2] == b.swizzle[2] && a.swizzle[3] == b.swizzle[3];
}

// Texture `tex` (with the shader view it carries) becomes `t`'s; t's old texture keeps its view in idleViews.
void GiveTexture(Rw4Texture *t, rhi::Texture *tex)
{
    rhi::Texture *old = Ptr<rhi::Texture>(t->texture.raw);
    const rhi::TextureViewDesc vd = DefaultViewDesc(t);
    rhi::TextureView *view = nullptr;
    auto it = g.idleViews.find(tex);
    if (it != g.idleViews.end())
    {
        if (SameViewDesc(it->second.desc, vd))
            view = it->second.view;
        else
            g.device->DestroyDeferred(it->second.view);
        g.idleViews.erase(it);
    }
    if (view == nullptr)
        view = g.device->CreateTextureView(tex, vd);
    if (old != nullptr && ViewOf(t) != nullptr)
    {
        Core::IdleView &iv = g.idleViews[old];
        if (iv.view != nullptr && iv.view != ViewOf(t))
            g.device->DestroyDeferred(iv.view);
        iv.view = ViewOf(t);
        iv.desc = vd;
    }
    t->texture.raw = Raw(tex);
    SetView(t, view);
}

// The group gets its own contents back: a copy from the destination's texture.
void RestoreGroup(Core::SwapGroup &sg)
{
    rhi::Texture *own = PixelBufferTexture(sg.pb);
    if (Ptr<rhi::Texture>(sg.dest->texture.raw) != sg.destTex)
    {
        static bool logged = false;
        if (!logged)
            Log("[re_pc] resolve swap: a stale buffer's contents were lost (destination changed): please report\n");
        logged = true;
    }
    else if (own != nullptr && own != sg.destTex)
    {
        g.cmd->Transition(sg.destTex, rhi::ResourceState::kCopySource);
        g.cmd->Transition(own, rhi::ResourceState::kCopyDest);
        g.cmd->CopyTextureRegion(own, 0, 0, 0, 0, sg.destTex, 0, 0, nullptr);
        g.cmd->Transition(sg.destTex, rhi::ResourceState::kShaderResource);
    }
    MarkFresh(sg);
    ++g.swapStats.restores;
    g.targetsDirty = true;
}

// The group's contents are about to be replaced whole (full-screen quad, full clear): no copy back.
void GroupOverwritten(Core::SwapGroup &sg, bool quad)
{
    if (quad && SwapMode() == 2)
    {
        if (rhi::Texture *own = PixelBufferTexture(sg.pb))
        {
            const float magenta[4] = {1.0f, 0.0f, 1.0f, 1.0f};
            rhi::RenderTarget rt;
            rt.texture = own;
            g.cmd->Transition(own, rhi::ResourceState::kRenderTarget);
            g.cmd->ClearRenderTarget(rt, magenta);
        }
    }
    MarkFresh(sg);
    sg.quadSinceSwap = quad;
    ++g.swapStats.overwrites;
}

void AfterSubmit();

// RE_PC_RESOLVE_SWAP=2: the texture a full-screen quad replaced (after the magenta clear) is read back now and
// then; a magenta texel is one the quad did not write (logged with the first position).
void VerifyQuadCoverage(rhi::Texture *tex)
{
    static uint32_t lastFrame = 0;
    if (tex->format() != rhi::Format::kB8G8R8A8_UNORM && tex->format() != rhi::Format::kR8G8B8A8_UNORM)
        return;
    if (g.frameCount - lastFrame < 97)
        return;
    lastFrame = g.frameCount;
    const uint32_t w = tex->width(), h = tex->height();
    const uint32_t pitch = rhi::AlignUp(w * 4, rhi::kRowPitchAlignment);
    rhi::BufferDesc bd;
    bd.size = static_cast<uint64_t>(pitch) * h;
    bd.heap = rhi::HeapKind::kReadback;
    rhi::Buffer *rb = g.device->CreateBuffer(bd);
    if (rb == nullptr)
        return;
    const rhi::ResourceState before = tex->state();
    g.cmd->Transition(tex, rhi::ResourceState::kCopySource);
    g.cmd->CopyTextureToBuffer(rb, 0, pitch, tex, 0, 0, w, h);
    g.cmd->Transition(tex, before);
    const uint64_t submission = g.device->Submit();
    AfterSubmit();
    g.device->WaitForSubmission(submission);
    g.device->InvalidateForRead(rb, 0, bd.size);
    static uint32_t checks = 0, bad = 0;
    ++checks;
    if (const uint8_t *p = static_cast<const uint8_t *>(g.device->Map(rb)))
    {
        uint32_t count = 0, fx = 0, fy = 0;
        for (uint32_t y = 0; y < h; ++y)
        {
            const uint8_t *row = p + static_cast<size_t>(y) * pitch;
            for (uint32_t x = 0; x < w; ++x)
                if (row[4 * x] == 255 && row[4 * x + 1] == 0 && row[4 * x + 2] == 255 && row[4 * x + 3] == 255)
                {
                    if (count++ == 0)
                    {
                        fx = x;
                        fy = y;
                    }
                }
        }
        if (count != 0)
            ++bad;
        if (count != 0 || checks % 50 == 1)
            Log("[re_pc] resolve swap verify: %ux%u: %u magenta texels (first %u,%u); %u of %u checks with any\n", w, h, count, fx, fy, bad,
                checks);
        g.device->Unmap(rb);
    }
    g.device->DestroyDeferred(rb);
    g.fresh = true;
    g.targetsDirty = true;
}

// Before `t` is written (`whole`: every texel of its only level) or gives its texture away: a group whose contents
// are t's texture takes them back (exchange: the group gets that texture, t the group's, about to be written
// whole), else they are copied back.
void SettleDependents(Rw4Texture *t, bool whole)
{
    if (g.staleGroups == 0 || t == nullptr)
        return;
    for (auto &kv : g.swapGroups)
    {
        Core::SwapGroup &sg = kv.second;
        if (!sg.stale || sg.dest != t)
            continue;
        rhi::Texture *tex = Ptr<rhi::Texture>(t->texture.raw);
        if (whole && tex == sg.destTex)
        {
            rhi::Texture *own = PixelBufferTexture(sg.pb);
            SetGroupTexture(sg.pb, tex);
            GiveTexture(t, own);
            MarkFresh(sg);
            ++g.swapStats.exchanges;
            g.targetsDirty = true;
        }
        else
        {
            RestoreGroup(sg);
        }
    }
}

// TextureDestroyed / TextureResized (under g.mutex, maybe not the render thread: no commands): a group whose
// contents are t's texture takes that texture, t gets the group's (which the caller then destroys).
void DetachDependentsLocked(Rw4Texture *t)
{
    if (g.staleGroups == 0 || t == nullptr)
        return;
    for (auto &kv : g.swapGroups)
    {
        Core::SwapGroup &sg = kv.second;
        if (!sg.stale || sg.dest != t)
            continue;
        rhi::Texture *tex = Ptr<rhi::Texture>(t->texture.raw);
        rhi::Texture *own = Ptr<rhi::Texture>(sg.pb->gpuTexture.raw);
        if (tex == sg.destTex && own != nullptr)
        {
            SetGroupTexture(sg.pb, tex);
            // t's view goes with its texture; t takes the group texture's idle view (if any) to be destroyed with it.
            rhi::TextureView *tview = ViewOf(t);
            rhi::TextureView *oview = nullptr;
            auto it = g.idleViews.find(own);
            if (it != g.idleViews.end())
            {
                oview = it->second.view;
                g.idleViews.erase(it);
            }
            if (tview != nullptr)
            {
                Core::IdleView &iv = g.idleViews[tex];
                iv.view = tview;
                iv.desc = DefaultViewDesc(t);
            }
            t->texture.raw = Raw(own);
            SetView(t, oview);
        }
        MarkFresh(sg);
        ++g.swapStats.detaches;
    }
}

// The single-sample colour resolve `source` -> `dest` can be a swap.
bool SwapEligible(Rw4PixelBuffer *source, rhi::Texture *src, Rw4Texture *dest, rhi::Texture *dst, const Rect *srcRect,
                  uint32_t destX, uint32_t destY, uint32_t destLevel, uint32_t destSlice)
{
    if (SwapMode() == 0 || src == dst)
        return false;
    const rhi::TextureDesc &s = src->desc(), &d = dst->desc();
    if (s.sample_count != 1 || d.sample_count != 1 || s.format != d.format || s.width != d.width || s.height != d.height ||
        s.kind != rhi::TextureKind::k2D || d.kind != rhi::TextureKind::k2D || s.mip_levels != 1 || d.mip_levels != 1 ||
        s.usage != d.usage || rhi::GetFormatInfo(s.format).depth)
        return false;
    if (destX != 0 || destY != 0 || destLevel != 0 || destSlice != 0)
        return false;
    if (srcRect != nullptr && (srcRect->x1 != 0 || srcRect->y1 != 0 || uint32_t(srcRect->x2) != s.width || uint32_t(srcRect->y2) != s.height))
        return false;
    // Small targets (the 32x16 luminance read back by the CPU, the 1/16 bloom) cost nothing to copy.
    if (uint64_t(s.width) * s.height < 65536u)
        return false;
    if ((dest->flags & RE_PC_TEXFLAG_ALIAS) != 0)
        return false;
    auto it = g.textureExtra.find(dest);
    if (it != g.textureExtra.end() && (it->second.readback != nullptr || it->second.bytesTex != nullptr || it->second.hasAliases))
        return false;
    (void)source;
    return true;
}

// HintFullTargetQuad's draw writes every pixel of colour target 0 (and nothing else matters for its contents).
bool FullQuadCovers()
{
    if (!g.fullQuadActive || g.colorTargets[1] != nullptr || g.colorTargets[2] != nullptr || g.colorTargets[3] != nullptr)
        return false;
    rhi::Texture *t = PixelBufferTexture(g.colorTargets[0]);
    if (t == nullptr || t->desc().sample_count != 1)
        return false;
    const float w = static_cast<float>(t->width()), h = static_cast<float>(t->height());
    if (g.viewportSet && (g.viewport.x != 0.0f || g.viewport.y != 0.0f || g.viewport.width != w || g.viewport.height != h))
        return false;
    if (g.raster.scissorTestEnable != 0 && g.scissorSet &&
        (g.scissor.left > 0 || g.scissor.top > 0 || float(g.scissor.right) < w || float(g.scissor.bottom) < h))
        return false;
    if (g.raster.viewportEnable == 0 || g.raster.fillMode != 0 || RE_XCULL_MODE(g.raster.cullMode) != 0 || (g.raster.multiSampleMask & 1u) == 0)
        return false;
    const uint32_t b = g.blend.blend[0];
    const bool replace = RW4_BLEND_SRC(b) == 1 && RW4_BLEND_DEST(b) == 0 && RW4_BLEND_OP(b) == 0 && RW4_BLEND_SRC_ALPHA(b) == 1 &&
                         RW4_BLEND_DEST_ALPHA(b) == 0 && RW4_BLEND_OP_ALPHA(b) == 0;
    if (!replace || (g.blend.colorWriteEnable[0] & 0xF) != 0xF || g.blend.alphaToMaskEnable != 0 ||
        (g.blend.alphaTestEnable != 0 && (g.blend.alphaFunc & 7) != 7))
        return false;
    if ((g.depthStencil.zEnable != 0 && (g.depthStencil.zFunc & 7) != 7) || g.depthStencil.stencilEnable != 0)
        return false;
    return true;
}

// ---- buffers -------------------------------------------------------------------------------------

struct BufferBinding
{
    rhi::Buffer *buffer = nullptr;
    uint64_t offset = 0;
    uint32_t size = 0;
};

// Static data: one kDefault buffer uploaded once. Data rewritten after that (Unlock): copied into the
// frame ring whenever it is dirty and bound from there (design 6.4).
BufferBinding EnsureBuffer(void *object, uint32_t &flags, RwPtr<void> &gpuBuffer, const void *data, uint32_t size)
{
    BufferBinding b;
    if (data == nullptr || size == 0)
        return b;
    size = (size + 3) & ~3u;

    if ((flags & RE_PC_BUF_DYNAMIC) != 0 && (flags & RE_PC_BUF_DIRTY) == 0 && gpuBuffer.raw == 0)
    {
        RingCopy &rc = g.ringCopies[object];
        if (rc.epoch == g.cmd->transient_epoch() && rc.alloc.buffer != nullptr)
        {
            b.buffer = rc.alloc.buffer;
            b.offset = rc.alloc.offset;
            b.size = size;
            return b;
        }
        flags |= RE_PC_BUF_DIRTY;
    }

    if (gpuBuffer.raw == 0 && (flags & RE_PC_BUF_DYNAMIC) == 0)
    {
        rhi::BufferDesc d;
        d.size = size;
        rhi::Buffer *buffer = g.device->CreateBuffer(d);
        if (buffer == nullptr)
            return b;
        rhi::UploadBufferData(g.cmd, buffer, 0, data, size);
        gpuBuffer.raw = Raw(buffer);
        flags &= ~(RE_PC_BUF_PENDING | RE_PC_BUF_DIRTY);
    }
    else if ((flags & RE_PC_BUF_DIRTY) != 0 || gpuBuffer.raw == 0)
    {
        // Dynamic: the static copy (if any) is retired and the ring takes over.
        if (gpuBuffer.raw != 0)
        {
            g.device->DestroyDeferred(Ptr<rhi::Buffer>(gpuBuffer.raw));
            gpuBuffer.raw = 0;
        }
        flags |= RE_PC_BUF_DYNAMIC;
        RingCopy &rc = g.ringCopies[object];
        rc.alloc = g.cmd->AllocTransient(size, 256);
        if (rc.alloc.cpu == nullptr)
            return b;
        std::memcpy(rc.alloc.cpu, data, size);
        rc.epoch = g.cmd->transient_epoch();
        flags &= ~(RE_PC_BUF_PENDING | RE_PC_BUF_DIRTY);
        b.buffer = rc.alloc.buffer;
        b.offset = rc.alloc.offset;
        b.size = size;
        return b;
    }

    b.buffer = Ptr<rhi::Buffer>(gpuBuffer.raw);
    b.offset = 0;
    b.size = size;
    return b;
}

bool Index32(const Rw4IndexBuffer *ib)
{
    return (ib->flags & RW4_INDEXBUFFER_FLAG_INDEX32) != 0;
}

BufferBinding EnsureVertexBuffer(Rw4VertexBuffer *vb)
{
    return EnsureBuffer(vb, vb->reserved, vb->buffer, Ptr<const void>(vb->data.raw), vb->bufferSize);
}

BufferBinding EnsureIndexBuffer(Rw4IndexBuffer *ib)
{
    const uint32_t bytes = ib->numIndices * (Index32(ib) ? 4u : 2u);
    return EnsureBuffer(ib, ib->flags, ib->buffer, Ptr<const void>(ib->data.raw), bytes);
}

// ---- state translation -----------------------------------------------------------------------------

void DefaultStates()
{
    std::memset(&g.blend, 0, sizeof(g.blend));
    for (int i = 0; i < 4; ++i)
    {
        g.blend.blend[i] = 1u | (0u << 8) | (1u << 16) | (0u << 24);  // ONE, ADD, ZERO for colour and alpha
        g.blend.colorWriteEnable[i] = 0xF;
    }
    g.blend.alphaFunc = 7;
    std::memset(&g.depthStencil, 0, sizeof(g.depthStencil));
    g.depthStencil.zFunc = 3;
    g.depthStencil.stencilFunc = 7;
    g.depthStencil.ccwStencilFunc = 7;
    g.depthStencil.stencilMask = g.depthStencil.stencilWriteMask = 0xFF;
    g.depthStencil.zEnable = 1;
    g.depthStencil.zWriteEnable = 1;
    std::memset(&g.raster, 0, sizeof(g.raster));
    g.raster.cullMode = 0;
    g.raster.multiSampleMask = 0xFFFFFFFF;
    g.raster.viewportEnable = 1;
    g.blendHash = rhi::HashBytes(&g.blend, offsetof(Rw4BlendState, refCount));
    g.depthHash = rhi::HashBytes(&g.depthStencil, offsetof(Rw4DepthStencilState, refCount));
    g.rasterHash = rhi::HashBytes(&g.raster, offsetof(Rw4RasterizerState, refCount));
}

void FillBlend(rhi::BlendStateDesc &out)
{
    for (int i = 0; i < 4; ++i)
    {
        const uint32_t w = g.blend.blend[i];
        rhi::BlendTargetDesc &t = out.targets[i];
        t.src = rhi::BlendFactor(RW4_BLEND_SRC(w));
        t.dst = rhi::BlendFactor(RW4_BLEND_DEST(w));
        t.op = rhi::BlendOp(std::min(RW4_BLEND_OP(w), 4u));
        t.src_alpha = rhi::BlendFactor(RW4_BLEND_SRC_ALPHA(w));
        t.dst_alpha = rhi::BlendFactor(RW4_BLEND_DEST_ALPHA(w));
        t.op_alpha = rhi::BlendOp(std::min(RW4_BLEND_OP_ALPHA(w), 4u));
        t.enable = !(RW4_BLEND_SRC(w) == 1 && RW4_BLEND_DEST(w) == 0 && RW4_BLEND_OP(w) == 0 &&
                     RW4_BLEND_SRC_ALPHA(w) == 1 && RW4_BLEND_DEST_ALPHA(w) == 0 && RW4_BLEND_OP_ALPHA(w) == 0);
        t.write_mask = static_cast<uint8_t>(g.blend.colorWriteEnable[i] & 0xF);
    }
    out.alpha_to_coverage = g.blend.alphaToMaskEnable != 0;
}

void FillDepthStencil(rhi::DepthStencilStateDesc &out)
{
    const Rw4DepthStencilState &s = g.depthStencil;
    out.depth_test = s.zEnable != 0;
    out.depth_write = s.zWriteEnable != 0;
    out.depth_func = rhi::CompareFunc(s.zFunc & 7);
    out.stencil_enable = s.stencilEnable != 0;
    out.stencil_read_mask = static_cast<uint8_t>(s.stencilMask);
    out.stencil_write_mask = static_cast<uint8_t>(s.stencilWriteMask);
    rhi::StencilFaceDesc cw{rhi::StencilOp(s.stencilFail & 7), rhi::StencilOp(s.stencilZFail & 7),
                            rhi::StencilOp(s.stencilPass & 7), rhi::CompareFunc(s.stencilFunc & 7)};
    rhi::StencilFaceDesc ccw = cw;
    if (s.twoSidedStencilMode != 0)
        ccw = {rhi::StencilOp(s.ccwStencilFail & 7), rhi::StencilOp(s.ccwStencilZFail & 7),
               rhi::StencilOp(s.ccwStencilPass & 7), rhi::CompareFunc(s.ccwStencilFunc & 7)};
    // D3D9 two-sided stencil: the plain ops are for clockwise triangles, ccw_* for counter-clockwise.
    const bool frontIsCw = RE_XCULL_FRONT_CW(g.raster.cullMode) != 0;
    out.front = frontIsCw ? cw : ccw;
    out.back = frontIsCw ? ccw : cw;
}

void FillRaster(rhi::RasterStateDesc &out)
{
    const Rw4RasterizerState &s = g.raster;
    out.fill = s.fillMode == RE_XFILL_WIREFRAME ? rhi::FillMode::kWireframe
               : s.fillMode == RE_XFILL_POINT   ? rhi::FillMode::kPoint
                                                : rhi::FillMode::kSolid;
    const uint32_t cull = RE_XCULL_MODE(s.cullMode);
    out.cull = cull == 1 ? rhi::CullMode::kFront : cull == 2 ? rhi::CullMode::kBack : rhi::CullMode::kNone;
    out.front_ccw = RE_XCULL_FRONT_CW(s.cullMode) == 0;
    out.depth_bias = static_cast<int32_t>(FloatBits(s.depthBias) * 16777216.0f);  // D24 units (design 2.4)
    out.slope_scaled_depth_bias = FloatBits(s.slopeScaleDepthBias);
}

rhi::SamplerDesc SamplerOf(const Rw4SamplerState *s)
{
    rhi::SamplerDesc d;
    if (s == nullptr)
    {
        d.address_u = d.address_v = d.address_w = rhi::AddressMode::kWrap;
        return d;
    }
    const bool aniso = s->minFilter == 4 || s->magFilter == 4;
    d.min_filter = s->minFilter == 0 ? rhi::Filter::kPoint : rhi::Filter::kLinear;
    d.mag_filter = s->magFilter == 0 ? rhi::Filter::kPoint : rhi::Filter::kLinear;
    d.mip_filter = s->mipFilter == 2 ? rhi::MipFilter::kNone : s->mipFilter == 0 ? rhi::MipFilter::kPoint : rhi::MipFilter::kLinear;
    d.max_anisotropy = aniso ? std::max<uint32_t>(1, std::min<uint32_t>(16, s->maxAnisotropy)) : 1;
    // The anisotropy video setting: every linear-filtered, linear-mipmapped sampler (textures seen at an
    // angle: the ground, ramps, rails); point / unmipmapped samplers (post effects, lookups) keep theirs.
    if (g.params.anisotropy > 1 && d.min_filter == rhi::Filter::kLinear && d.mip_filter == rhi::MipFilter::kLinear)
        d.max_anisotropy = std::max(d.max_anisotropy, std::min<uint32_t>(16, g.params.anisotropy));
    d.address_u = AddressOf(s->addressU);
    d.address_v = AddressOf(s->addressV);
    d.address_w = AddressOf(s->addressW);
    d.border = s->borderColor != 0 ? rhi::BorderColor::kOpaqueWhite : rhi::BorderColor::kTransparentBlack;
    d.mip_lod_bias = s->mipmapLodBias;
    // Xbox maxmiplevel is the most detailed level allowed (default 0), minmiplevel the least (default 13).
    d.min_lod = static_cast<float>(s->maxMipLevel);
    d.max_lod = d.mip_filter == rhi::MipFilter::kNone ? 0.0f : static_cast<float>(std::max(s->minMipLevel, s->maxMipLevel));
    return d;
}

// ---- frame / command list --------------------------------------------------------------------------

void OpenFrame()
{
    g.cmd = g.device->BeginFrame();
    PerfFrameStart(g.cmd, g.device);
    g.fresh = true;
    g.targetsDirty = true;
    g.boundPipeline = nullptr;
    for (auto &r : g.regs)
        r.Invalidate();
    DrainQueues();
}

void AfterSubmit()
{
    g.fresh = true;
    g.targetsDirty = true;
    g.boundPipeline = nullptr;
    for (auto &r : g.regs)
        r.Invalidate();
}

// Binds the render targets (and default viewport / scissor) when needed. False when nothing to render to.
bool EnsureTargets()
{
    if (!g.targetsDirty && !g.fresh)
        return true;
    if (!g.deferredClears.empty())
    {
        for (uint32_t i = 0; i < 4; ++i)
            FlushDeferredClears(g.colorTargets[i]);
        FlushDeferredClears(g.depthTarget);
    }
    // Resolve swap: a stale target gets its contents back unless this draw replaces them whole.
    if (g.staleGroups != 0)
        for (uint32_t i = 0; i < 4; ++i)
            if (Core::SwapGroup *sg = StaleGroupOf(g.colorTargets[i]))
            {
                if (i == 0 && FullQuadCovers())
                    GroupOverwritten(*sg, true);
                else
                    RestoreGroup(*sg);
            }

    rhi::RenderTarget colors[4];
    uint32_t count = 0;
    uint32_t w = 0, h = 0;
    for (uint32_t i = 0; i < 4; ++i)
    {
        rhi::Texture *t = PixelBufferTexture(g.colorTargets[i]);
        if (t == nullptr)
            break;
        g.cmd->Transition(t, rhi::ResourceState::kRenderTarget);
        colors[count++].texture = t;
        w = t->width();
        h = t->height();
    }
    rhi::RenderTarget depth;
    rhi::Texture *dt = PixelBufferTexture(g.depthTarget);
    if (dt != nullptr)
    {
        ++g.depthSerial;  // may be drawn into: a lazily skipped depth resolve's source changes
        g.cmd->Transition(dt, rhi::ResourceState::kDepthWrite);
        depth.texture = dt;
        if (w == 0)
        {
            w = dt->width();
            h = dt->height();
        }
    }
    if (count == 0 && dt == nullptr)
        return false;
    g.cmd->SetRenderTargets(count, colors, dt != nullptr ? &depth : nullptr);
    g.boundTargetW = w;
    g.boundTargetH = h;

    rhi::Viewport vp = g.viewport;
    if (!g.viewportSet)
    {
        vp = rhi::Viewport{};
        vp.width = static_cast<float>(w);
        vp.height = static_cast<float>(h);
    }
    g.cmd->SetViewport(vp);
    rhi::Rect sc{0, 0, static_cast<int32_t>(w), static_cast<int32_t>(h)};
    if (g.scissorSet && g.raster.scissorTestEnable != 0)
        sc = g.scissor;
    g.cmd->SetScissor(sc);
    g.targetsDirty = false;
    return true;
}

rhi::Format TargetFormat(Rw4PixelBuffer *pb)
{
    rhi::Texture *t = PixelBufferTexture(pb);
    return t != nullptr ? t->format() : rhi::Format::kUnknown;
}

uint32_t LayoutIdOf(uint64_t hash)
{
    auto it = g.layoutIds.find(hash);
    if (it != g.layoutIds.end())
        return it->second;
    const uint32_t id = static_cast<uint32_t>(g.layoutIds.size()) + 1;
    g.layoutIds[hash] = id;
    return id;
}

// The RHI sampler of a slot's state: memo per slot (same state object and content), else the content
// cache, else the RHI (which creates it once).
rhi::Sampler *SamplerFor(uint32_t slot)
{
    const Rw4SamplerState *st = g.samplers[slot];
    constexpr size_t kStateBytes = offsetof(Rw4SamplerState, refCount);
    if (g.samplerMemo[slot] != nullptr && g.samplerMemoState[slot] == st &&
        (st == nullptr || rhi::BytesEqual(st, g.samplerMemoBytes[slot], kStateBytes)))
        return g.samplerMemo[slot];
    // Everything but the reference count at the end.
    const uint64_t hash = st != nullptr ? rhi::HashBytes(st, kStateBytes, 0x5A3D1E) : 0;
    if (g.samplerMemo[slot] != nullptr && g.samplerMemoState[slot] == st && g.samplerMemoHash[slot] == hash)
    {
        std::memcpy(g.samplerMemoBytes[slot], st, kStateBytes);
        return g.samplerMemo[slot];
    }
    rhi::Sampler *&cached = g.samplerCache[hash];
    if (cached == nullptr)
        cached = g.device->CreateSampler(SamplerOf(st));
    g.samplerMemoState[slot] = st;
    g.samplerMemoHash[slot] = hash;
    g.samplerMemo[slot] = cached;
    if (st != nullptr)
        std::memcpy(g.samplerMemoBytes[slot], st, kStateBytes);
    return cached;
}

// Everything a draw needs bound. streamOverride: immediate-mode memory for stream 0.
bool PrepareDraw(uint32_t primType, const rhi::TransientAlloc *stream0, uint32_t stride0, bool indexed32ForCut)
{
    if (g.cmd == nullptr)
        return false;
    ++g.stats.draws;
    rhi::Shader *vs = ShaderOf(g.vs);
    if (vs == nullptr)
    {
        ++g.stats.noVs;
        SK8_STUB_MSG("re_pc: draw without a usable vertex shader (skipped)");
        return false;
    }
    rhi::Shader *ps = ShaderOf(g.ps);
    if (ps == nullptr)
        ++g.stats.noPs;
    if (!EnsureTargets())
    {
        ++g.stats.noTargets;
        SK8_STUB_MSG("re_pc: draw without render targets (skipped)");
        return false;
    }
    if (g.colorTargets[0] == g.statsLastTarget)
        ++g.stats.toPresented;
    {
        // RE_PC_TRACE_FRAME=<n>: every draw of frame n on stderr (state and the first vertex constants).
        static const long traceFrame = std::getenv("RE_PC_TRACE_FRAME") != nullptr ? std::atol(std::getenv("RE_PC_TRACE_FRAME")) : -1;
        // RE_PC_TRACE_PS_CONST=<name>: the same trace for draws of any frame whose pixel program has a constant or
        // sampler of that name (the first 64 such draws; e.g. "transparent" for the pedestrians' hair).
        static const char *traceConst = std::getenv("RE_PC_TRACE_PS_CONST");
        static uint32_t traceConstDraws = 0;
        bool traceThis = traceFrame >= 0 && static_cast<long>(g.frameCount) == traceFrame;
        if (!traceThis && traceConst != nullptr && traceConstDraws < 64)
            if (const RePcShaderHeader *ph = Container(g.ps))
            {
                const RePcShaderConstant *pc = reinterpret_cast<const RePcShaderConstant *>(reinterpret_cast<const char *>(ph) + ph->constantsOffset);
                const char *strings = reinterpret_cast<const char *>(ph) + ph->stringsOffset;
                // Several names separated by '+': all of them.
                traceThis = true;
                for (const char *n = traceConst; traceThis && *n != 0;)
                {
                    const char *end = std::strchr(n, '+');
                    const size_t len = end != nullptr ? size_t(end - n) : std::strlen(n);
                    bool found = false;
                    for (uint32_t k = 0; k < ph->numConstants && !found; ++k)
                        found = std::strncmp(strings + pc[k].nameOffset, n, len) == 0 && strings[pc[k].nameOffset + len] == 0;
                    traceThis = found;
                    n += len + (end != nullptr ? 1 : 0);
                }
                if (traceThis)
                    std::fprintf(stderr, "re_pc trace const %s: frame %u draw %u\n", traceConst, g.frameCount, traceConstDraws++);
            }
        if (traceThis)
        {
            rhi::Texture *rt = g.colorTargets[0] != nullptr ? PixelBufferTexture(g.colorTargets[0]) : nullptr;
            std::fprintf(stderr,
                         "re_pc trace: vs %u ps %u prim %u rt %p %ux%u vp %.0f,%.0f %.0fx%.0f z%.1f-%.1f%s scissor %s %d,%d-%d,%d "
                         "vpEnable %u z %u/%u func %u blend %08X write %X cull %X\n",
                         g.vs->shaderId, g.ps != nullptr ? g.ps->shaderId : 0, primType, static_cast<void *>(g.colorTargets[0]),
                         rt != nullptr ? rt->desc().width : 0, rt != nullptr ? rt->desc().height : 0, g.viewport.x, g.viewport.y,
                         g.viewport.width, g.viewport.height, g.viewport.min_depth, g.viewport.max_depth, g.viewportSet ? "" : " (unset)",
                         g.raster.scissorTestEnable ? "on" : "off", g.scissor.left, g.scissor.top, g.scissor.right, g.scissor.bottom,
                         g.raster.viewportEnable, g.depthStencil.zEnable, g.depthStencil.zWriteEnable, g.depthStencil.zFunc,
                         g.blend.blend[0], g.blend.colorWriteEnable[0], g.raster.cullMode);
            for (int r = 0; r < 8; ++r)
                std::fprintf(stderr, "    c%d %g %g %g %g\n", r, g.shadow[0][r][0], g.shadow[0][r][1], g.shadow[0][r][2], g.shadow[0][r][3]);
            std::fprintf(stderr, "    rt format %d (pixel buffer format %08X) samples %u (game %u); alpha test %u func %u ref %u; alpha to mask %u\n",
                         rt != nullptr ? static_cast<int>(rt->format()) : -1,
                         g.colorTargets[0] != nullptr ? static_cast<unsigned>(g.colorTargets[0]->pixelFormat) : 0u,
                         rt != nullptr ? rt->desc().sample_count : 0u, g.colorTargets[0] != nullptr ? unsigned(g.colorTargets[0]->sampleCount) : 0u,
                         g.blend.alphaTestEnable, g.blend.alphaFunc, g.blend.alphaRef, g.blend.alphaToMaskEnable);
            // Textures the pixel program samples (RHI objects: aliases share one) and the colour target's.
            {
                const RePcShaderHeader *tph = Container(g.ps);
                const uint32_t mask = tph != nullptr ? tph->samplerMask : 0;
                std::fprintf(stderr, "    rt tex %p; ps textures:", static_cast<void *>(rt));
                for (uint32_t slot = 0; slot < 16; ++slot)
                    if ((mask & (1u << slot)) != 0)
                        std::fprintf(stderr, " s%u=%p(%ux%u %08X)", slot,
                                     g.textures[slot] != nullptr ? reinterpret_cast<void *>(static_cast<uintptr_t>(g.textures[slot]->texture.raw)) : nullptr,
                                     g.textures[slot] != nullptr ? g.textures[slot]->width : 0, g.textures[slot] != nullptr ? g.textures[slot]->height : 0,
                                     g.textures[slot] != nullptr ? RePcTextureXboxFormat(g.textures[slot]) : 0u);
                std::fprintf(stderr, "\n    ps samplers (min mag mip filter, lod bias, mip levels, address uvw):");
                for (uint32_t slot = 0; slot < 16; ++slot)
                    if ((mask & (1u << slot)) != 0 && g.samplers[slot] != nullptr)
                    {
                        const Rw4SamplerState *s = g.samplers[slot];
                        std::fprintf(stderr, " s%u=%u%u%u/%g/%u-%u/%u%u%u", slot, s->minFilter, s->magFilter, s->mipFilter, s->mipmapLodBias,
                                     s->maxMipLevel, s->minMipLevel, s->addressU, s->addressV, s->addressW);
                    }
                std::fprintf(stderr, "\n");
            }
            // The pixel program's constant names identify it (the containers carry no program name).
            if (const RePcShaderHeader *ph = Container(g.ps))
            {
                const RePcShaderConstant *pc = reinterpret_cast<const RePcShaderConstant *>(reinterpret_cast<const char *>(ph) + ph->constantsOffset);
                const char *strings = reinterpret_cast<const char *>(ph) + ph->stringsOffset;
                std::fprintf(stderr, "    ps constants:");
                for (uint32_t k = 0; k < ph->numConstants && k < 12; ++k)
                    std::fprintf(stderr, " %s", strings + pc[k].nameOffset);
                std::fprintf(stderr, "\n");
                // RE_PC_TRACE_PS_VALUES=1: each float constant's registers.
                static const bool values = std::getenv("RE_PC_TRACE_PS_VALUES") != nullptr;
                if (values)
                    for (uint32_t k = 0; k < ph->numConstants; ++k)
                        if (pc[k].registerSet == RE_PC_REG_FLOAT)
                            for (uint32_t r = pc[k].registerIndex; r < uint32_t(pc[k].registerIndex) + pc[k].registerCount && r < 256; ++r)
                                std::fprintf(stderr, "      %s c%u %g %g %g %g\n", strings + pc[k].nameOffset, r, g.shadow[1][r][0],
                                             g.shadow[1][r][1], g.shadow[1][r][2], g.shadow[1][r][3]);
            }
            // RE_PC_TRACE_VS_VALUES=1: the vertex program's float constants by name (matrices and arrays: first register).
            static const bool vsValues = std::getenv("RE_PC_TRACE_VS_VALUES") != nullptr;
            if (const RePcShaderHeader *vh = vsValues ? Container(g.vs) : nullptr)
            {
                const RePcShaderConstant *vc = reinterpret_cast<const RePcShaderConstant *>(reinterpret_cast<const char *>(vh) + vh->constantsOffset);
                const char *strings = reinterpret_cast<const char *>(vh) + vh->stringsOffset;
                for (uint32_t k = 0; k < vh->numConstants; ++k)
                    if (vc[k].registerSet == RE_PC_REG_FLOAT && vc[k].registerIndex < 256)
                    {
                        const uint32_t r = vc[k].registerIndex;
                        std::fprintf(stderr, "      vs %s c%u (%u) %g %g %g %g\n", strings + vc[k].nameOffset, r, unsigned(vc[k].registerCount),
                                     g.shadow[0][r][0], g.shadow[0][r][1], g.shadow[0][r][2], g.shadow[0][r][3]);
                    }
            }
        }
    }

    if (g.fresh)
    {
        g.cmd->SetBindingLayout(g.layout);
        g.cmd->SetStencilRef(g.stencilRef);
        g.fresh = false;
    }

    // Pipeline (design 6.3).
    uint8_t strides[kMaxStreams];
    std::memcpy(strides, g.streamStrides, sizeof(strides));
    if (stream0 != nullptr)
        strides[0] = static_cast<uint8_t>(stride0);
    strides[kDummyStream] = 0;

    rhi::PipelineKey key;
    key.vs_id = g.vs->shaderId;
    key.ps_id = g.ps != nullptr ? g.ps->shaderId : 0;
    const uint64_t layoutSeed = g.bindingHash ^ g.instanceStreams;
    if (g.lastLayoutId == 0 || layoutSeed != g.lastLayoutSeed || !rhi::BytesEqual(strides, g.lastStrides, sizeof(strides)))
    {
        g.lastLayoutId = LayoutIdOf(rhi::HashBytes(strides, sizeof(strides), layoutSeed));
        g.lastLayoutSeed = layoutSeed;
        std::memcpy(g.lastStrides, strides, sizeof(strides));
    }
    key.layout_id = g.lastLayoutId;
    key.topology_class = static_cast<uint32_t>(rhi::TopologyClassOf(TopologyOf(primType)));
    key.blend_hash = g.blendHash;
    key.depth_stencil_hash = g.depthHash;
    key.raster_hash = g.rasterHash;
    uint32_t rtCount = 0;
    for (uint32_t i = 0; i < 4 && g.colorTargets[i] != nullptr; ++i)
        key.rt_formats[rtCount++] = static_cast<uint32_t>(TargetFormat(g.colorTargets[i]));
    key.rt_count = rtCount;
    key.depth_format = static_cast<uint32_t>(TargetFormat(g.depthTarget));
    rhi::Texture *sampleSource = rtCount != 0 ? PixelBufferTexture(g.colorTargets[0]) : PixelBufferTexture(g.depthTarget);
    key.sample_count = sampleSource != nullptr ? sampleSource->desc().sample_count : 1;
    const bool strip = primType == kPrimTriangleStrip || primType == kPrimLineStrip;
    key.strip_cut = (strip && g.raster.primitiveResetEnable != 0) ? (indexed32ForCut ? 2u : 1u) : 0u;

    // Same key as the last draw (the usual case): its pipeline, without hashing the key and the cache lookup.
    const bool sameKey = g.lastPipeline != nullptr && rhi::BytesEqual(&key, &g.lastKey, sizeof(key));
    rhi::Pipeline *pipeline = sameKey ? g.lastPipeline : g.pipelines->Find(key.Hash());
    if (pipeline == nullptr)
    {
        rhi::InputElementDesc inputs[RW4_MAX_VS_INPUTS];
        rhi::GraphicsPipelineDesc d;
        d.layout = g.layout;
        d.vs = vs;
        d.ps = ps;
        // The alpha test state is in the key (blend hash): a pipeline with the test off can take the variant.
        if (g.blend.alphaTestEnable == 0 || (g.blend.alphaFunc & 7) == 7)
            if (rhi::Shader *noat = NoAlphaTestShaderOf(g.ps))
                d.ps = noat;
        uint32_t n = g.binding != nullptr ? std::min<uint32_t>(g.binding->numInputs, RW4_MAX_VS_INPUTS) : 0;
        for (uint32_t i = 0; i < n; ++i)
        {
            inputs[i].semantic_name = "RE_ATTR";
            inputs[i].semantic_index = i;
            inputs[i].location = i;
            inputs[i].format = rhi::Format(g.binding->dxgiFormat[i]);
            inputs[i].stream = g.binding->stream[i];
            inputs[i].byte_offset = g.binding->offset[i];
            inputs[i].per_instance = (g.instanceStreams & (1u << g.binding->stream[i])) != 0;
        }
        d.input_elements = n != 0 ? inputs : nullptr;
        d.input_element_count = n;
        for (uint32_t s = 0; s < kMaxStreams; ++s)
            d.stream_strides[s] = strides[s];
        FillBlend(d.blend);
        FillDepthStencil(d.depth_stencil);
        FillRaster(d.raster);
        d.topology = rhi::TopologyClass(key.topology_class);
        d.strip_cut = rhi::StripCut(key.strip_cut);
        d.rt_count = rtCount;
        for (uint32_t i = 0; i < rtCount; ++i)
            d.rt_formats[i] = rhi::Format(key.rt_formats[i]);
        d.depth_format = rhi::Format(key.depth_format);
        d.sample_count = key.sample_count;
        d.sample_mask = g.raster.multiSampleMask;
        d.name = "renderengine";
        pipeline = g.pipelines->GetOrCreate(key, d);
    }
    if (!sameKey && pipeline != nullptr)
    {
        g.lastKey = key;
        g.lastPipeline = pipeline;
    }
    if (pipeline == nullptr)
    {
        ++g.stats.noPipeline;
        return false;
    }
    ++g.stats.ok;
    if (pipeline != g.boundPipeline)
    {
        g.cmd->SetPipeline(pipeline);
        g.boundPipeline = pipeline;
    }
    g.cmd->SetPrimitiveTopology(TopologyOf(primType));

    // Textures and samplers: pixel slots 0..25, vertex slots = Xbox samplers 16..19; only the ones the
    // programs use.
    const RePcShaderHeader *psh = Container(g.ps);
    const RePcShaderHeader *vshSamplers = Container(g.vs);
    const uint32_t psMask = psh != nullptr ? psh->samplerMask : 0;
    const uint32_t vsMask = vshSamplers != nullptr ? (vshSamplers->samplerMask & ((1u << kVsSlots) - 1)) << kVsSamplerBase : 0;
    for (uint32_t used = psMask | vsMask; used != 0; used &= used - 1)
    {
        uint32_t slot = 0;
        while ((used & (1u << slot)) == 0)
            ++slot;
        if (slot >= kPsSlots)
            break;
        Rw4Texture *t = g.textures[slot];
        rhi::TextureView *view = nullptr;
        if (t != nullptr && EnsureTexture(t))
        {
            rhi::Texture *tex = Ptr<rhi::Texture>(t->texture.raw);
            const bool depth = IsDepthFormat(DxgiOf(t));
            if (tex->state() != rhi::ResourceState::kShaderResource && !(depth && tex->state() == rhi::ResourceState::kDepthRead))
                g.cmd->Transition(tex, rhi::ResourceState::kShaderResource);
            view = ViewOf(t);
        }
        rhi::Sampler *sampler = SamplerFor(slot);
        if ((psMask & (1u << slot)) != 0)
        {
            g.cmd->SetTexture(kParamPsTextures, slot, view);
            g.cmd->SetSampler(kParamPsSamplers, slot, sampler);
        }
        if ((vsMask & (1u << slot)) != 0)
        {
            g.cmd->SetTexture(kParamVsTextures, slot - kVsSamplerBase, view);
            g.cmd->SetSampler(kParamVsSamplers, slot - kVsSamplerBase, sampler);
        }
    }

    // Vertex streams.
    uint32_t usedStreams = 0;
    if (g.binding != nullptr)
        for (uint32_t i = 0; i < g.binding->numInputs && i < RW4_MAX_VS_INPUTS; ++i)
            usedStreams |= 1u << g.binding->stream[i];
    for (uint32_t s = 0; s < kMaxStreams; ++s)
    {
        if ((usedStreams & (1u << s)) == 0)
            continue;
        if (s == kDummyStream)
        {
            g.cmd->SetVertexBuffer(s, g.dummyVertices, 0, 16, 0);
            continue;
        }
        if (s == 0 && stream0 != nullptr)
        {
            if (stream0->buffer != nullptr)
                g.cmd->SetVertexBuffer(0, stream0->buffer, stream0->offset, stream0->size, stride0);
            continue;
        }
        if (g.vertexBuffers[s] == nullptr)
        {
            g.cmd->SetVertexBuffer(s, g.dummyVertices, 0, 16, 0);
            continue;
        }
        BufferBinding b = EnsureVertexBuffer(g.vertexBuffers[s]);
        if (b.buffer == nullptr)
            return false;
        const uint32_t off = std::min(g.vertexOffsets[s], b.size);
        g.cmd->SetVertexBuffer(s, b.buffer, b.offset + off, b.size - off, strides[s]);
    }

    // Register files and system constants.
    for (uint32_t stage = 0; stage < 2; ++stage)
    {
        if (g.dirtyHi[stage] > g.dirtyLo[stage])
        {
            g.regs[stage].Set(g.dirtyLo[stage], g.shadow[stage][g.dirtyLo[stage]], g.dirtyHi[stage] - g.dirtyLo[stage]);
            g.dirtyLo[stage] = 256;
            g.dirtyHi[stage] = 0;
        }
    }
    const RePcShaderHeader *vsh = Container(g.vs);
    g.regs[0].Bind(g.cmd, kParamVsRegs, vsh != nullptr ? std::max(1u, vsh->floatRegCount) : 1);
    g.regs[1].Bind(g.cmd, kParamPsRegs, psh != nullptr ? std::max(1u, psh->floatRegCount) : 1);

    const float w = g.viewportSet ? g.viewport.width : static_cast<float>(g.boundTargetW);
    const float h = g.viewportSet ? g.viewport.height : static_cast<float>(g.boundTargetH);
    float sx = 1.0f, sy = 1.0f, ox = 0.0f, oy = 0.0f;
    if (g.raster.viewportEnable == 0 && w > 0 && h > 0)
    {
        // Positions in pixels (design 5.5, ELEMENTTYPE_XYZRHW / Xbox2SetViewportEnable(false)).
        sx = 2.0f / w;
        sy = -2.0f / h;
        ox = -1.0f;
        oy = 1.0f;
    }
    if (g.raster.halfPixelOffset == 0 && w > 0 && h > 0)
    {
        // D3D9 pixel centres (design 2.5): D3D9 pixel i samples the primitive at screen coordinate i, D3D12 / Vulkan
        // at i + 0.5, so the geometry moves half a pixel right and down (+1/w, -1/h in NDC). (It moved left / up
        // before: every post-FX pass shifted its output one target pixel up-left, the DOF buffer three half-size
        // pixels, which doubled the background over the skater; docs/postfx_verification.md 6.)
        ox += 1.0f / w;
        oy -= 1.0f / h;
    }
    g.sys.ndcScale[0] = sx;
    g.sys.ndcScale[1] = sy;
    g.sys.ndcOffset[0] = ox;
    g.sys.ndcOffset[1] = oy;
    g.sys.alphaTest[0] = static_cast<float>(g.blend.alphaRef & 0xFF) / 255.0f;
    g.sys.alphaTest[1] = static_cast<float>(g.blend.alphaTestEnable != 0 ? (g.blend.alphaFunc & 7) : 7);
    // MSAA on: the material shaders run the alpha test per sample (re_alpha_coverage), so cut-out edges are
    // smoothed like triangle edges (docs/video_settings.md "MSAA"); 0 = the console's whole-pixel test.
    g.sys.alphaTest[2] = key.sample_count > 1 ? static_cast<float>(key.sample_count) : 0.0f;
    for (uint32_t i = 0; i < RE_PC_MAX_VS_INPUTS; ++i)
        g.sys.fetchCode[i] = (g.binding != nullptr && i < g.binding->numInputs) ? g.binding->fetchCode[i] : 0;
    if (g.sysAlloc.buffer != nullptr && g.sysEpoch == g.cmd->transient_epoch() &&
        rhi::BytesEqual(&g.sys, &g.sysUploaded, sizeof(g.sys)))
    {
        g.cmd->SetConstantBuffer(kParamSystem, g.sysAlloc.buffer, g.sysAlloc.offset);
    }
    else
    {
        g.sysAlloc = g.cmd->SetConstants(kParamSystem, &g.sys, sizeof(g.sys));
        g.sysUploaded = g.sys;
        g.sysEpoch = g.cmd->transient_epoch();
    }
    return true;
}

// The float attributes of stream 0 (the ones RECTS' fourth corner is computed for, design 2.6).
uint32_t RectAttributes(rhi::RectFloatAttr *attrs)
{
    uint32_t n = 0;
    for (uint32_t i = 0; g.binding != nullptr && i < g.binding->numInputs && i < RW4_MAX_VS_INPUTS; ++i)
    {
        if (g.binding->stream[i] != 0)
            continue;
        uint32_t comps = 0;
        switch (g.binding->fetchCode[i])
        {
        case 0x2C83A4u: comps = 1; break;  // FLOAT1
        case 0x2C23A5u: comps = 2; break;  // FLOAT2
        case 0x2A23B9u: comps = 3; break;  // FLOAT3
        case 0x1A23A6u: comps = 4; break;  // FLOAT4
        default: break;
        }
        if (comps != 0)
        {
            attrs[n].byte_offset = g.binding->offset[i];
            attrs[n].component_count = comps;
            ++n;
        }
    }
    return n;
}

// RECTS from CPU vertices: each 3-vertex rectangle becomes 4 vertices in the frame ring, drawn as quads.
void DrawRects(const uint8_t *vertices, uint32_t vertexCount, uint32_t stride)
{
    const uint32_t rects = vertexCount / 3;
    if (rects == 0 || stride == 0)
        return;
    rhi::TransientAlloc ring = g.cmd->AllocTransient(rects * 4 * stride, 16);
    if (ring.cpu == nullptr)
        return;
    rhi::RectFloatAttr attrs[RW4_MAX_VS_INPUTS];
    const uint32_t n = RectAttributes(attrs);
    std::vector<uint8_t> expanded(size_t(rects) * 4 * stride);
    rhi::ExpandRectList(vertices, rects, stride, attrs, n, expanded.data());
    std::memcpy(ring.cpu, expanded.data(), expanded.size());
    g.cmd->SetVertexBuffer(0, ring.buffer, ring.offset, ring.size, stride);
    g.prim->DrawQuads(g.cmd, rects * 4, 0);
}

void IssueDraw(uint32_t primType, uint32_t startVertex, uint32_t vertexCount, uint32_t instances, uint32_t startInstance)
{
    switch (primType)
    {
    case kPrimQuads:
        g.prim->DrawQuads(g.cmd, vertexCount, startVertex);
        break;
    case kPrimTriangleFan:
        g.prim->DrawFan(g.cmd, vertexCount, startVertex);
        break;
    case kPrimRects:
    {
        // Non-indexed RECTS from the bound vertex buffer: its CPU copy is the source.
        Rw4VertexBuffer *vb = g.vertexBuffers[0];
        const uint8_t *cpu = vb != nullptr ? Ptr<const uint8_t>(vb->data.raw) : nullptr;
        if (cpu != nullptr && g.streamStrides[0] != 0)
            DrawRects(cpu + g.vertexOffsets[0] + size_t(startVertex) * g.streamStrides[0], vertexCount, g.streamStrides[0]);
        break;
    }
    default:
        g.cmd->Draw(vertexCount, startVertex, instances, startInstance);
        break;
    }
}

// ---- final pass (design 4.5): render-size back buffer -> window-size swap chain, letterboxed, gamma ramp

void WindowSize(uint32_t *w, uint32_t *h)
{
    *w = g.params.renderWidth;
    *h = g.params.renderHeight;
    if (g.params.windowSize != nullptr)
        g.params.windowSize(w, h);
    else if (g.window != nullptr)
        g.window->GetClientSize(w, h);
}

void CreateFinalPass()
{
    rhi::BindingLayoutDesc ld;
    ld.param_count = 4;
    ld.params[0] = {rhi::BindingParamKind::kConstantBuffer, 0, 1, rhi::Visibility::kPixel, 256, 0, 0};
    ld.params[1] = {rhi::BindingParamKind::kTextureTable, 0, 1, rhi::Visibility::kPixel, 0, 1, 0};
    ld.params[2] = {rhi::BindingParamKind::kTextureTable, 1, 1, rhi::Visibility::kPixel, 0, 1, 1};
    ld.params[3] = {rhi::BindingParamKind::kSamplerTable, 0, 1, rhi::Visibility::kPixel, 0, 1, 32};
    g.finalLayout = g.device->CreateBindingLayout(ld);

    rhi::ShaderDesc vs;
    vs.stage = rhi::ShaderStage::kVertex;
    vs.name = "final pass VS";
    vs.dxil = final_vs_dxil;
    vs.dxil_size = final_vs_dxil_size;
    vs.spirv = final_vs_spv;
    vs.spirv_size = final_vs_spv_size;
    g.finalVs = g.device->CreateShader(vs);
    rhi::ShaderDesc ps = vs;
    ps.stage = rhi::ShaderStage::kPixel;
    ps.name = "final pass PS";
    ps.dxil = final_ps_dxil;
    ps.dxil_size = final_ps_dxil_size;
    ps.spirv = final_ps_spv;
    ps.spirv_size = final_ps_spv_size;
    g.finalPs = g.device->CreateShader(ps);

    rhi::TextureDesc td;
    td.width = 256;
    td.height = 1;
    td.format = rhi::Format::kR16G16B16A16_UNORM;
    td.initial_state = rhi::ResourceState::kCopyDest;
    g.rampTexture = g.device->CreateTexture(td);
    g.rampView = g.rampTexture != nullptr ? g.device->CreateTextureView(g.rampTexture, rhi::TextureViewDesc()) : nullptr;
    // Identity ramp until the game sets one.
    for (int i = 0; i < 256; ++i)
        g.gamma[i] = g.gamma[256 + i] = g.gamma[512 + i] = static_cast<uint16_t>(i * 257);
    g.rampDirty = true;
}

rhi::Pipeline *FinalPipeline(rhi::Format format)
{
    if (g.finalPipeline != nullptr && g.finalFormat == format)
        return g.finalPipeline;
    if (g.finalPipeline != nullptr)
        g.device->DestroyDeferred(g.finalPipeline);
    rhi::GraphicsPipelineDesc d;
    d.layout = g.finalLayout;
    d.vs = g.finalVs;
    d.ps = g.finalPs;
    d.rt_count = 1;
    d.rt_formats[0] = format;
    d.name = "final pass";
    g.finalPipeline = g.device->CreateGraphicsPipeline(d);
    g.finalFormat = format;
    return g.finalPipeline;
}

// The Xbox 360's display gamma (docs/postfx_verification.md 4): D3D's SetGammaRamp does not load the game's ramp
// into the display LUT as it is; it adjusts it for the display type the dashboard reports (VdGetCurrentDisplayGamma):
// for an HDTV (BT.709) the frame buffer is taken as sRGB-encoded and re-encoded with the BT.709 transfer function,
// LUT = OETF709(EOTFsRGB(ramp)). That is the signal the console sent to the TV (and what an emulator shows); without
// it the PC is ~15 levels brighter in the darks (Library spawn ground 64 against the console's 49). The PC monitor
// shows the signal as the console's HDTV did. RE_PC_DISPLAY_GAMMA=none: the game's ramp only.
uint16_t DisplayGammaEntry(uint16_t ramp)
{
    static const bool none = [] {
        const char *e = std::getenv("RE_PC_DISPLAY_GAMMA");
        return e != nullptr && std::strcmp(e, "none") == 0;
    }();
    if (none)
        return ramp;
    const double v = ramp / 65535.0;
    const double linear = v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    const double out = linear < 0.018 ? 4.5 * linear : 1.099 * std::pow(linear, 0.45) - 0.099;
    return static_cast<uint16_t>(std::lround(std::min(std::max(out, 0.0), 1.0) * 65535.0));
}

void FinalPass(rhi::Texture *src, rhi::Texture *back)
{
    if (g.rampDirty && g.rampTexture != nullptr)
    {
        uint16_t texels[256 * 4];
        for (int i = 0; i < 256; ++i)
        {
            texels[4 * i + 0] = DisplayGammaEntry(g.gamma[i]);
            texels[4 * i + 1] = DisplayGammaEntry(g.gamma[256 + i]);
            texels[4 * i + 2] = DisplayGammaEntry(g.gamma[512 + i]);
            texels[4 * i + 3] = 0xFFFF;
        }
        g.cmd->Transition(g.rampTexture, rhi::ResourceState::kCopyDest);
        rhi::UploadTextureSubresource(g.cmd, g.rampTexture, 0, 0, texels, sizeof(texels), 256, 1);
        g.rampDirty = false;
    }
    if (g.rampTexture != nullptr)
        g.cmd->Transition(g.rampTexture, rhi::ResourceState::kShaderResource);

    rhi::Pipeline *pipeline = FinalPipeline(back->format());
    if (pipeline == nullptr || g.finalVs == nullptr || g.finalPs == nullptr)
        return;

    g.cmd->Transition(src, rhi::ResourceState::kShaderResource);
    g.cmd->Transition(back, rhi::ResourceState::kRenderTarget);
    rhi::RenderTarget rt;
    rt.texture = back;
    g.cmd->SetRenderTargets(1, &rt, nullptr);
    const float black[4] = {0, 0, 0, 1};
    g.cmd->ClearRenderTarget(rt, black);

    // Aspect-correct scale of the render size into the window (letterbox / pillarbox).
    const float bw = static_cast<float>(back->width()), bh = static_cast<float>(back->height());
    const float sw = static_cast<float>(src->width()), sh = static_cast<float>(src->height());
    const float scale = std::min(bw / sw, bh / sh);
    rhi::Viewport vp;
    vp.width = std::floor(sw * scale + 0.5f);
    vp.height = std::floor(sh * scale + 0.5f);
    vp.x = std::floor((bw - vp.width) * 0.5f);
    vp.y = std::floor((bh - vp.height) * 0.5f);
    g.cmd->SetBindingLayout(g.finalLayout);
    g.cmd->SetPipeline(pipeline);
    g.cmd->SetViewport(vp);
    g.cmd->SetScissor(rhi::Rect{0, 0, static_cast<int32_t>(bw), static_cast<int32_t>(bh)});
    g.cmd->SetPrimitiveTopology(rhi::PrimitiveTopology::kTriangleList);
    const float params[4] = {1.0f, 0, 0, 0};  // the display LUT is always on, as on the console (identity ramp until the game sets one)
    g.cmd->SetConstants(0, params, sizeof(params));
    if (g.finalSource != src || g.finalSourceView == nullptr)
    {
        g.device->DestroyDeferred(g.finalSourceView);
        g.finalSourceView = g.device->CreateTextureView(src, rhi::TextureViewDesc());
        g.finalSource = src;
    }
    g.cmd->SetTexture(1, 0, g.finalSourceView);
    g.cmd->SetTexture(2, 0, g.rampView);
    rhi::SamplerDesc sd;
    sd.min_filter = sd.mag_filter = rhi::Filter::kLinear;
    sd.mip_filter = rhi::MipFilter::kNone;
    g.cmd->SetSampler(3, 0, g.device->CreateSampler(sd));
    g.cmd->Draw(3, 0);
    // The game's layout and state must be bound again.
    g.fresh = true;
    g.targetsDirty = true;
    g.boundPipeline = nullptr;
}

/// RHI messages (device removed, Present failures, DRED breadcrumbs, validation) go to the game log as well as
/// stderr: a normal run has no console, and a GPU hang must show in the log the user sends.
void RhiLogToGameLog(rhi::LogLevel level, const char *message, void *)
{
    static const char *const kPrefix[] = {"rhi: ", "rhi warning: ", "rhi ERROR: "};
    const char *prefix = kPrefix[static_cast<uint32_t>(level) < 3 ? static_cast<uint32_t>(level) : 2];
    static const char *const kLogPrefix[] = {"", "warning: ", "ERROR: "};
    std::fprintf(stderr, "%s%s\n", prefix, message);
    sk8pc::Logf("[rhi] %s%s\n", kLogPrefix[static_cast<uint32_t>(level) < 3 ? static_cast<uint32_t>(level) : 2], message);
}

} // namespace

// ==== life cycle ===================================================================================

bool Start(const StartParams &params)
{
    if (g.device != nullptr)
        return true;

    g.params = params;
    rhi::DeviceDesc dd;
#if defined(_WIN32)
    dd.backend = params.vulkan ? rhi::Backend::kVulkan : rhi::Backend::kD3D12;
#else
    dd.backend = rhi::Backend::kVulkan;   // the only back end off Windows (docs/linux_port.md)
#endif
    dd.debug = params.debug;
    // Three frames: with the D3D12 submission thread the render thread may record up to two frames ahead of
    // the GPU, so a GPU frame slower than usual is absorbed instead of stopping it at the submit
    // (docs/perf_profile.md round 4). The game itself reads the tone-map luminance target of two frames
    // before (PostProcessor's ring of three), which waits when the GPU is that far behind. The render thread
    // is the limit, so the queue is normally short and this adds no latency then.
    dd.max_frames_in_flight = 3;
    dd.log = &RhiLogToGameLog;
    if (const char *e = std::getenv("SK8_RHI_FRAMES_IN_FLIGHT"))
        dd.max_frames_in_flight = static_cast<uint32_t>(std::max(1, std::atoi(e)));
    if (const char *e = std::getenv("SK8_RHI"))
    {
        if (std::strcmp(e, "vulkan") == 0)
            dd.backend = rhi::Backend::kVulkan;
        else if (std::strcmp(e, "d3d12") == 0)
            dd.backend = rhi::Backend::kD3D12;
    }
    if (const char *e = std::getenv("SK8_RHI_DEBUG"))
        dd.debug = e[0] == '1';
    // SK8_RHI_GBV=1: the debug layer with GPU-based validation (slow; resource state / descriptor checks on the GPU).
    if (const char *e = std::getenv("SK8_RHI_GBV"))
        if (e[0] == '1')
            dd.debug = dd.gpu_validation = true;
    // SK8_RHI_DRED=1: D3D12 device-removed diagnostics (leaks memory over time; for chasing GPU hangs).
    if (const char *e = std::getenv("SK8_RHI_DRED"))
        dd.dred = e[0] == '1';
    auto backendName = [](rhi::Backend b) { return b == rhi::Backend::kVulkan ? "vulkan" : "d3d12"; };
    // The persistent pipeline cache in the cache directory (bin\cache by default), one file per back end.
    static char pipelineCache[600];
    auto setPipelineCache = [&dd, &backendName]() {
        pipelineCache[0] = 0;
        dd.pipeline_cache_path = nullptr;
        if (const char *dir = sk8pc::GetCacheDir())
            if (dir[0] != 0)
            {
                CreateDirectoryA(dir, nullptr);
                std::snprintf(pipelineCache, sizeof(pipelineCache), "%s" RE_PC_SEP "pipelines_%s.bin", dir,
                              backendName(dd.backend));
                dd.pipeline_cache_path = pipelineCache;
            }
    };
    // TEST ONLY: SK8_TEST_RHI_FAIL=d3d12|vulkan makes that back end's device creation count as failed (the
    // fallback below without a machine that lacks the driver).
    const char *testFail = std::getenv("SK8_TEST_RHI_FAIL");
    auto createDevice = [&dd, &backendName, testFail]() -> rhi::Device * {
        if (testFail != nullptr && std::strcmp(testFail, backendName(dd.backend)) == 0)
        {
            Log("[re_pc] TEST: SK8_TEST_RHI_FAIL=%s: %s device creation skipped\n", testFail, backendName(dd.backend));
            return nullptr;
        }
        return rhi::CreateDevice(dd);
    };
    const rhi::Backend requested = dd.backend;   // the setting, or SK8_RHI
    setPipelineCache();
    g.device = createDevice();
#if defined(_WIN32)
    // The requested renderer is not in this build, or does not start on this machine (no driver, no usable
    // adapter): the other one, instead of running on without a device (the first draw crashed in SplashMan).
    if (g.device == nullptr)
    {
        const rhi::Backend failed = dd.backend;
        dd.backend = failed == rhi::Backend::kVulkan ? rhi::Backend::kD3D12 : rhi::Backend::kVulkan;
        Log("[re_pc] the %s renderer did not start (not in this build, or no usable device): trying %s\n",
            backendName(failed), backendName(dd.backend));
        setPipelineCache();
        g.device = createDevice();
    }
#endif
    if (g.device == nullptr)
    {
        // No renderer at all: the game cannot run. Say so and end here, instead of a crash at the first draw.
        Log("[re_pc] no renderer could be started (last tried: %s): stopping. Check the graphics driver.\n",
            backendName(dd.backend));
        std::fprintf(stderr, "Skate: no renderer could be started (Direct3D 12 / Vulkan); see the log.\n");
        sk8pc::HardExit(1);
        return false;
    }
    if (dd.backend != requested)
        Log("[re_pc] renderer: %s (asked for %s, which did not start)\n", backendName(dd.backend),
            backendName(requested));
    g.device->AcquireThreadOwnership();

    g.window = params.window;
    if (g.window == nullptr)
    {
        // No game window (the platform layer makes it; this is the stand-alone path).
        rhi::WindowDesc wd;
        wd.title = "Skate";
        wd.width = params.renderWidth;
        wd.height = params.renderHeight;
        g.window = rhi::CreatePlatformWindow(wd);
        g.ownWindow = g.window != nullptr;
    }
    if (g.window != nullptr)
    {
        rhi::SwapChainDesc sd;
        sd.window = g.window->native();
        WindowSize(&g.swapWidth, &g.swapHeight);
        sd.width = std::max(1u, g.swapWidth);   // window size: the final pass scales the render size into it
        sd.height = std::max(1u, g.swapHeight);
        sd.format = rhi::Format::kB8G8R8A8_UNORM;
        g.swapChain = g.device->CreateSwapChain(sd);
    }
    if (g.swapChain == nullptr)
        Log("[re_pc] no swap chain: rendering off screen\n");

    // One binding layout for every pipeline (design 5.3).
    rhi::BindingLayoutDesc ld;
    ld.param_count = kParamCount;
    ld.params[kParamVsRegs] = {rhi::BindingParamKind::kConstantBuffer, 0, 1, rhi::Visibility::kVertex, 4096, 0, 0};
    ld.params[kParamPsRegs] = {rhi::BindingParamKind::kConstantBuffer, 0, 1, rhi::Visibility::kPixel, 4096, 0, 1};
    ld.params[kParamSystem] = {rhi::BindingParamKind::kConstantBuffer, 1, 1, rhi::Visibility::kAll,
                               static_cast<uint32_t>(sizeof(RePcSystemConstants)), 0, 2};
    ld.params[kParamPsTextures] = {rhi::BindingParamKind::kTextureTable, 0, kPsSlots, rhi::Visibility::kPixel, 0, 1, 0};
    ld.params[kParamPsSamplers] = {rhi::BindingParamKind::kSamplerTable, 0, kPsSlots, rhi::Visibility::kPixel, 0, 1, 32};
    ld.params[kParamVsTextures] = {rhi::BindingParamKind::kTextureTable, 0, kVsSlots, rhi::Visibility::kVertex, 0, 2, 0};
    ld.params[kParamVsSamplers] = {rhi::BindingParamKind::kSamplerTable, 0, kVsSlots, rhi::Visibility::kVertex, 0, 2, 32};
    g.layout = g.device->CreateBindingLayout(ld);
    g.pipelines = new rhi::PipelineCache(g.device);
    g.lastPipeline = nullptr;
    g.prim = new rhi::PrimitiveHelper(g.device);
    CreateFinalPass();

    rhi::BufferDesc bd;
    bd.size = 256;
    g.dummyVertices = g.device->CreateBuffer(bd);

    std::memset(g.shadow, 0, sizeof(g.shadow));
    std::memset(&g.sys, 0, sizeof(g.sys));
    g.sys.ndcScale[0] = g.sys.ndcScale[1] = 1.0f;
    g.sys.alphaTest[1] = 7.0f;
    DefaultStates();
    g.syncInterval = params.syncInterval;

    if (const char *e = std::getenv("RE_PC_TEXTURE_PRECREATE"))
        g.preEnabled = std::atoi(e) != 0;
    g.preExit = false;
    if (g.preEnabled)
        g.preThread = std::thread(PreCreateThread);

    OpenFrame();
    if (g.dummyVertices != nullptr)
    {
        static const uint32_t zeros[64] = {};
        rhi::UploadBufferData(g.cmd, g.dummyVertices, 0, zeros, sizeof(zeros));
    }
    Log("[re_pc] device started: %s, render %ux%u, msaa %u, anisotropy %u, fps cap %u, sync %u\n", g.device->adapter_name(), params.renderWidth,
        params.renderHeight, params.msaaSamples, params.anisotropy, params.fpsCap, params.syncInterval);
    return true;
}

void Stop()
{
    if (g.device == nullptr)
        return;
    if (g.cmd != nullptr)
    {
        g.device->EndFrame();
        g.cmd = nullptr;
    }
    g.device->WaitIdle();
    if (g.preThread.joinable())
    {
        {
            std::lock_guard<std::mutex> lock(g.mutex);
            g.preExit = true;
        }
        g.preCv.notify_all();
        g.preThread.join();
    }
    {
        std::lock_guard<std::mutex> lock(g.mutex);
        for (auto &e : g.preTextures)
            if (e.second.texture != nullptr)
            {
                DeferredDestroy d;
                d.texture = e.second.texture;
                g.destroy.push_back(d);
            }
        g.preTextures.clear();
        g.preQueue.clear();
    }
    DrainQueues();
    delete g.prim;
    g.prim = nullptr;
    delete g.pipelines;
    g.lastPipeline = nullptr;
    g.pipelines = nullptr;
    g.device->DestroyDeferred(g.dummyVertices);
    g.device->DestroyDeferred(g.layout);
    g.device->DestroyDeferred(g.finalPipeline);
    g.device->DestroyDeferred(g.finalLayout);
    g.device->DestroyDeferred(g.finalVs);
    g.device->DestroyDeferred(g.finalPs);
    g.device->DestroyDeferred(g.rampView);
    g.device->DestroyDeferred(g.rampTexture);
    for (auto &kv : g.idleViews)
        g.device->DestroyDeferred(kv.second.view);
    g.idleViews.clear();
    for (rhi::Shader *v : g.noAlphaTestShaders)
        if (v != nullptr)
            g.device->DestroyDeferred(v);
    g.noAlphaTestShaders.clear();
    g.swapGroups.clear();
    g.staleGroups = 0;
    g.finalPipeline = nullptr;
    if (g.swapChain != nullptr)
        g.device->DestroySwapChain(g.swapChain);
    g.swapChain = nullptr;
    rhi::DestroyDevice(g.device);
    g.device = nullptr;
    if (g.ownWindow)
        delete g.window;
    g.window = nullptr;
    g.ownWindow = false;
}

bool IsStarted()
{
    return g.device != nullptr;
}

bool Reset(const StartParams &params)
{
    if (g.device == nullptr)
        return Start(params);
    g.params.renderWidth = params.renderWidth;
    g.params.renderHeight = params.renderHeight;
    g.params.msaaSamples = params.msaaSamples;
    g.params.anisotropy = params.anisotropy;
    g.params.fpsCap = params.fpsCap;
    g.syncInterval = params.syncInterval;
    return true;  // the swap chain follows the window (Present), the render size is the game's targets
}

void AcquireThreadOwnership()
{
    if (g.device != nullptr)
        g.device->AcquireThreadOwnership();
}

void ReleaseThreadOwnership()
{
}

// ==== frames, fences ===============================================================================

namespace {

// PNG of RGBA8 rows (stored deflate blocks: no compressor needed), streamed to the file: no buffer of the
// image's size (operator new is the game's allocator, which a 4K capture once ran out of).
void WritePng(const char *path, const uint8_t *rgba, uint32_t width, uint32_t height)
{
    static uint32_t crcTable[256];
    if (crcTable[1] == 0)
        for (uint32_t n = 0; n < 256; ++n)
        {
            uint32_t c = n;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            crcTable[n] = c;
        }
    FILE *f = std::fopen(path, "wb");
    if (f == nullptr)
        return;
    uint32_t crc = 0;
    auto put = [&](const void *data, size_t n) {
        const uint8_t *d = static_cast<const uint8_t *>(data);
        for (size_t i = 0; i < n; ++i)
            crc = crcTable[(crc ^ d[i]) & 0xFF] ^ (crc >> 8);
        std::fwrite(d, 1, n, f);
    };
    auto be32 = [&](uint32_t v) {
        const uint8_t d[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)};
        put(d, 4);
    };
    auto begin = [&](const char *type, uint32_t n) {
        be32(n);
        crc = 0xFFFFFFFFu;
        put(type, 4);
    };
    auto end = [&]() { be32(~crc); };

    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    std::fwrite(sig, 1, 8, f);
    const uint8_t ihdr[13] = {uint8_t(width >> 24), uint8_t(width >> 16), uint8_t(width >> 8), uint8_t(width),
                              uint8_t(height >> 24), uint8_t(height >> 16), uint8_t(height >> 8), uint8_t(height), 8, 6, 0, 0, 0};
    begin("IHDR", 13);
    put(ihdr, 13);
    end();

    // The filtered image: per row a 0 filter byte and the row; in stored blocks of at most 65535 bytes.
    const uint64_t rowBytes = uint64_t(width) * 4 + 1;
    const uint64_t rawSize = rowBytes * height;
    const uint64_t blocks = rawSize == 0 ? 1 : (rawSize + 65534) / 65535;
    const uint64_t idatSize = 2 + blocks * 5 + rawSize + 4;
    begin("IDAT", static_cast<uint32_t>(idatSize));
    const uint8_t zhdr[2] = {0x78, 0x01};
    put(zhdr, 2);
    uint32_t a = 1, b = 0;
    uint64_t done = 0;
    uint64_t blockLeft = 0;
    auto emit = [&](const uint8_t *data, uint64_t n) {
        while (n != 0)
        {
            if (blockLeft == 0)
            {
                const uint64_t size = std::min<uint64_t>(65535, rawSize - done);
                const uint8_t h[5] = {uint8_t(done + size >= rawSize ? 1 : 0), uint8_t(size), uint8_t(size >> 8),
                                      uint8_t(~size), uint8_t(~size >> 8)};
                put(h, 5);
                blockLeft = size;
            }
            const uint64_t take = std::min(n, blockLeft);
            for (uint64_t i = 0; i < take; ++i)
            {
                a = (a + data[i]) % 65521;
                b = (b + a) % 65521;
            }
            put(data, static_cast<size_t>(take));
            data += take;
            n -= take;
            blockLeft -= take;
            done += take;
        }
    };
    const uint8_t filter = 0;
    for (uint32_t y = 0; y < height; ++y)
    {
        emit(&filter, 1);
        emit(rgba + static_cast<size_t>(y) * width * 4, uint64_t(width) * 4);
    }
    be32((b << 16) | a);
    end();
    begin("IEND", 0);
    end();
    std::fclose(f);
}

// Debug capture of the presented pixel buffer (before the final pass): RE_PC_SCREENSHOT=<directory> writes
// frame_<n>.png every RE_PC_SCREENSHOT_EVERY frames (default 300). For headless (--offscreen) test runs.
void CaptureIfRequested(rhi::Texture *src)
{
    static const char *dir = std::getenv("RE_PC_SCREENSHOT");
    static const uint32_t every = std::getenv("RE_PC_SCREENSHOT_EVERY") != nullptr
                                      ? std::max(1u, static_cast<uint32_t>(std::atoi(std::getenv("RE_PC_SCREENSHOT_EVERY"))))
                                      : 300u;
    static bool reported = false;
    if (dir != nullptr && !reported)
    {
        reported = true;
        std::fprintf(stderr, "re_pc: screenshots to %s every %u frames (pixel buffer %s)\n", dir, every,
                     src != nullptr ? "bound" : "without a GPU texture");
    }
    if (dir == nullptr || src == nullptr || g.frameCount == 0 || g.frameCount % every != 0)
        return;
    const rhi::Format fmt = src->format();
    std::fprintf(stderr, "re_pc: capturing frame %u (format %d)\n", g.frameCount, static_cast<int>(fmt));
    const bool bgra = fmt == rhi::Format::kB8G8R8A8_UNORM || fmt == rhi::Format::kB8G8R8X8_UNORM ||
                      fmt == rhi::Format::kB8G8R8A8_UNORM_SRGB || fmt == rhi::Format::kB8G8R8X8_UNORM_SRGB;
    const bool rgba = fmt == rhi::Format::kR8G8B8A8_UNORM || fmt == rhi::Format::kR8G8B8A8_UNORM_SRGB;
    if (!bgra && !rgba)
    {
        std::fprintf(stderr, "re_pc: screenshot: pixel buffer format %d not captured\n", static_cast<int>(fmt));
        return;
    }
    const uint32_t w = src->desc().width, h = src->desc().height;
    const uint32_t pitch = rhi::AlignUp(w * 4, rhi::kRowPitchAlignment);
    rhi::BufferDesc bd;
    bd.size = static_cast<uint64_t>(pitch) * h;
    bd.heap = rhi::HeapKind::kReadback;
    rhi::Buffer *rb = g.device->CreateBuffer(bd);
    if (rb == nullptr)
        return;
    g.cmd->Transition(src, rhi::ResourceState::kCopySource);
    g.cmd->CopyTextureToBuffer(rb, 0, pitch, src, 0, 0, w, h);
    g.cmd->Transition(src, rhi::ResourceState::kShaderResource);
    const uint64_t submission = g.device->Submit();
    AfterSubmit();
    g.device->WaitForSubmission(submission);
    g.device->InvalidateForRead(rb, 0, bd.size);
    const uint8_t *mapped = static_cast<const uint8_t *>(g.device->Map(rb));
    if (mapped != nullptr)
    {
        // malloc, not new: operator new is the game's allocator (sized for the console's 720p).
        uint8_t *rgbaRows = static_cast<uint8_t *>(std::malloc(static_cast<size_t>(w) * h * 4));
        if (rgbaRows == nullptr)
        {
            g.device->Unmap(rb);
            g.device->DestroyDeferred(rb);
            return;
        }
        for (uint32_t y = 0; y < h; ++y)
            for (uint32_t x = 0; x < w; ++x)
            {
                const uint8_t *p = mapped + static_cast<size_t>(y) * pitch + x * 4;
                uint8_t *q = &rgbaRows[(static_cast<size_t>(y) * w + x) * 4];
                q[0] = bgra ? p[2] : p[0];
                q[1] = p[1];
                q[2] = bgra ? p[0] : p[2];
                q[3] = 255;
            }
        g.device->Unmap(rb);
        char path[1024];
        std::snprintf(path, sizeof(path), "%s" RE_PC_SEP "frame_%05u.png", dir, g.frameCount);
        WritePng(path, rgbaRows, w, h);
        std::free(rgbaRows);
        std::fprintf(stderr, "re_pc: screenshot %s\n", path);
    }
    else
    {
        std::fprintf(stderr, "re_pc: screenshot readback of frame %u failed\n", g.frameCount);
    }
    g.device->DestroyDeferred(rb);
}

} // namespace

void ProfileRenderThreadIfRequested();  // re_pc_profile.cpp
// re_pc_perf.cpp (RE_PC_PASS_TIMING)
rhi::Cmd *PerfCurrentCmd()
{
    return g.cmd;
}
void PerfInit();
void PerfMarkImpl(const char *name, rhi::Cmd *cmd);
void PerfBeforeEndFrame(rhi::Cmd *cmd);
void PerfAfterEndFrame(rhi::Device *device);
bool PerfEnabled();

// The fps cap video setting: sleeps until the frame's deadline (Sleep to ~1.5 ms before it, then spins:
// Sleep alone is late by up to a scheduler tick). A late frame starts the next deadline from now.
void LimitFrameRate()
{
    // Uncapped (fps_cap=0) stops at 1000 fps. RE_PC_UNCAPPED_FPS=<n> sets another ceiling; a value under 30
    // (0, "refresh") paces to the display's refresh rate, the older workaround for the 3440x1440 / 4K 4x MSAA
    // driver hang (now fixed in the RHI: one command list at a time on the GPU; docs/video_settings.md).
    static uint32_t ceiling = 0;
    static uint32_t ceilingAge = 0;
    if (ceiling == 0 || ++ceilingAge >= 600)
    {
        ceilingAge = 0;
        const char *env = std::getenv("RE_PC_UNCAPPED_FPS");
        uint32_t hz = env != nullptr ? static_cast<uint32_t>(std::atoi(env)) : 1000u;
        // RE_PC_UNCAPPED_FPS_AFTER=<seconds> (performance measurements): the override applies only that long
        // after the first frame, so loading (the hang-prone 300+ fps frames) stays paced to the display.
        static const ULONGLONG start = GetTickCount64();
        if (const char *after = std::getenv("RE_PC_UNCAPPED_FPS_AFTER"))
            if (GetTickCount64() - start < static_cast<ULONGLONG>(std::atoi(after)) * 1000ull)
                hz = 0;
#if defined(_WIN32)
        if (hz == 0)
        {
            DEVMODEW mode = {};
            mode.dmSize = sizeof(mode);
            if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency > 1)
                hz = mode.dmDisplayFrequency;
        }
#endif
        ceiling = hz >= 30 ? hz : 144u;
    }
    const uint32_t cap = g.params.fpsCap != 0 ? g.params.fpsCap : ceiling;
#if !defined(_WIN32)
    // Linux: absolute-deadline sleeps on CLOCK_MONOTONIC (no timer-resolution issue), the last ~0.25 ms spun.
    {
        static int64_t deadlineNs = 0;
        const int64_t periodNs = 1000000000LL / cap;
        timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        const int64_t nowNs = static_cast<int64_t>(ts.tv_sec) * 1000000000LL + ts.tv_nsec;
        if (deadlineNs == 0 || nowNs - deadlineNs > periodNs)
        {
            deadlineNs = nowNs;
            return;
        }
        deadlineNs += periodNs;
        const int64_t wake = deadlineNs - 250000;
        if (wake > nowNs)
        {
            timespec until{static_cast<time_t>(wake / 1000000000LL), static_cast<long>(wake % 1000000000LL)};
            while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, nullptr) == EINTR)
            {
            }
        }
        for (;;)
        {
            clock_gettime(CLOCK_MONOTONIC, &ts);
            if (static_cast<int64_t>(ts.tv_sec) * 1000000000LL + ts.tv_nsec >= deadlineNs)
                break;
            _mm_pause();
        }
        return;
    }
#else
    static LARGE_INTEGER frequency = {};
    static int64_t deadline = 0;
    if (frequency.QuadPart == 0)
        QueryPerformanceFrequency(&frequency);
    const int64_t period = frequency.QuadPart / cap;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    // More than a period late: no wait, the next frame's deadline counts from now. (Resetting to now and then
    // waiting a whole period, as before, added a period to every slow frame: at a 144 fps cap every frame
    // slower than 1/72 s waited 6.9 ms more, and uncapped measurements at a 1000 fps ceiling 1 ms per frame.)
    if (deadline == 0 || now.QuadPart - deadline > period)
    {
        deadline = now.QuadPart;
        return;
    }
    deadline += period;
    // A high-resolution waitable timer sleeps to ~0.5 ms of the deadline. Sleep() follows the system timer
    // resolution, which Windows 11 drops back to 15.6 ms for a window it considers invisible (occluded,
    // minimised, off screen) whatever timeBeginPeriod asked: a 144 fps cap then delivered ~105 fps.
    static HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */,
                                                 TIMER_ALL_ACCESS);
    const int64_t spin = timer != nullptr ? frequency.QuadPart / 2000 : frequency.QuadPart * 3 / 2000;
    for (;;)
    {
        QueryPerformanceCounter(&now);
        const int64_t left = deadline - now.QuadPart;
        if (left <= 0)
            break;
        if (left > spin)
        {
            const int64_t sleepTicks = left - spin;
            if (timer != nullptr)
            {
                LARGE_INTEGER due;
                due.QuadPart = -(sleepTicks * 10000000 / frequency.QuadPart);  // relative, 100 ns units
                if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                {
                    WaitForSingleObject(timer, INFINITE);
                    continue;
                }
            }
            Sleep(static_cast<DWORD>(sleepTicks * 1000 / frequency.QuadPart));
        }
        else
        {
            YieldProcessor();
        }
    }
#endif
}

bool MemLogDue();                    // re_pc_memlog.cpp
void MemLogProcess(uint32_t frame);  // re_pc_memlog.cpp

// RE_PC_MEMLOG=<seconds>: process memory (re_pc_memlog.cpp) and the renderer's cache sizes on stderr.
void MemLog()
{
    if (!MemLogDue())
        return;
    MemLogProcess(g.frameCount);
    std::lock_guard<std::mutex> lock(g.mutex);
    std::fprintf(stderr,
                 "re_pc mem: renderer: textureExtra %zu ringCopies %zu aliases %zu pbAlias %zu layoutIds %zu samplers %zu "
                 "pipelines %u destroy %zu dirty %zu immStaging %zu\n",
                 g.textureExtra.size(), g.ringCopies.size(), g.aliases.size(), g.pixelBufferAlias.size(), g.layoutIds.size(),
                 g.samplerCache.size(), g.pipelines != nullptr ? g.pipelines->size() : 0u, g.destroy.size(),
                 g.dirtyTextures.size(), g.immStaging.capacity());
}

void ApplyLiveVideoSettings();
namespace {
void ReleasePixelBufferTextureLocked(Rw4PixelBuffer *pixelBuffer);
}

void Present(Rw4PixelBuffer *source)
{
    ProfileRenderThreadIfRequested();
    PerfInit();
    if (g.device == nullptr || g.cmd == nullptr)
        return;
    if (PerfEnabled())
        PerfMarkImpl("present: final pass, capture, stats", g.cmd);

    FlushDeferredClears(source);
    if (Core::SwapGroup *sg = StaleGroupOf(source))
        RestoreGroup(*sg);
    if (g.frameCount % 10000 == 0 && (g.swapStats.swaps != 0 || g.swapStats.lazyDepth != 0 || g.swapStats.clearsDeferred != 0))
    {
        const Core::SwapStats &st = g.swapStats;
        Log("[re_pc] resolve swap (last 10000 frames): %u swaps, %u resolves already in place, %u buffers replaced whole, "
            "%u copied back, %u exchanged, %u detached; depth resolves skipped %u, done late %u; multisample clears deferred %u, "
            "dropped %u\n", st.swaps, st.skips, st.overwrites, st.restores, st.exchanges, st.detaches, st.lazyDepth, st.lazyDepthDone,
            st.clearsDeferred, st.clearsDropped);
        g.swapStats = Core::SwapStats();
    }
    rhi::Texture *src = PixelBufferTexture(source);
    CaptureIfRequested(src);
    {
        static const long traceFrame = std::getenv("RE_PC_TRACE_FRAME") != nullptr ? std::atol(std::getenv("RE_PC_TRACE_FRAME")) : -1;
        if (traceFrame >= 0 && static_cast<long>(g.frameCount) == traceFrame)
            std::fprintf(stderr, "re_pc trace: present pixel buffer %p tex %p\n", static_cast<void *>(source), static_cast<void *>(src));
    }
    {
        static const int statsEvery = std::getenv("RE_PC_STATS") != nullptr ? std::atoi(std::getenv("RE_PC_STATS")) : 0;
        g.statsLastTarget = source;
        if (statsEvery > 0 && g.frameCount % static_cast<uint32_t>(statsEvery) == 0)
        {
            const auto &st = g.stats;
            static uint64_t lastTicks = GetTickCount64();
            const uint64_t nowTicks = GetTickCount64();
            std::fprintf(stderr, "re_pc: %.1f fps; ", nowTicks > lastTicks ? statsEvery * 1000.0 / double(nowTicks - lastTicks) : 0.0);
            lastTicks = nowTicks;
            std::fprintf(stderr,
                         "re_pc: frame %u: %u draws (%u drawn, %u no VS, %u no PS, %u no targets, %u no pipeline, %u into the "
                         "presented buffer) over %d frames; present %ux%u\n",
                         g.frameCount, st.draws, st.ok, st.noVs, st.noPs, st.noTargets, st.noPipeline, st.toPresented, statsEvery,
                         src != nullptr ? src->desc().width : 0, src != nullptr ? src->desc().height : 0);
            g.stats = decltype(g.stats)();
        }
    }
    MemLog();
    rhi::Texture *back = g.swapChain != nullptr ? g.swapChain->AcquireBackBuffer() : nullptr;
    if (src != nullptr && back != nullptr)
    {
        if (src->desc().sample_count > 1)
            SK8_STUB_MSG("re_pc: present of a multisampled pixel buffer (the game resolves first; skipped)");
        else
            FinalPass(src, back);
        g.cmd->Transition(back, rhi::ResourceState::kPresent);
    }
    else if (back != nullptr)
    {
        g.cmd->Transition(back, rhi::ResourceState::kPresent);
    }

    PerfBeforeEndFrame(g.cmd);
    g.device->EndFrame();
    g.cmd = nullptr;
    PerfAfterEndFrame(g.device);
    if (PerfEnabled())
        PerfMarkImpl("present: swap chain Present", nullptr);
    if (back != nullptr)
        g.swapChain->Present(g.syncInterval);
    if (PerfEnabled())
        PerfMarkImpl("present: frame rate limit, window, live settings", nullptr);
    LimitFrameRate();
    if (g.ownWindow && g.window != nullptr)
        g.window->PumpEvents();
    if (g.swapChain != nullptr)
    {
        uint32_t w = 0, h = 0;
        WindowSize(&w, &h);
        if (w != 0 && h != 0 && (w != g.swapWidth || h != g.swapHeight))
        {
            g.swapWidth = w;
            g.swapHeight = h;
            g.swapChain->Resize(w, h);
        }
    }
    ++g.frameCount;
    ApplyLiveVideoSettings();
    OpenFrame();
}

// SetLiveVideoSettings, between frames (no command list open).
void ApplyLiveVideoSettings()
{
    std::lock_guard<std::mutex> lock(g.mutex);
    if (!g.liveVideoPending)
        return;
    g.liveVideoPending = false;
    g.syncInterval = g.liveSync;
    g.params.fpsCap = g.liveFpsCap;
    if (g.params.anisotropy != g.liveAnisotropy)
    {
        g.params.anisotropy = g.liveAnisotropy;
        // Samplers are looked up by the game's state; the RHI keeps the objects it made.
        g.samplerCache.clear();
        for (uint32_t i = 0; i < kPsSlots; ++i)
        {
            g.samplerMemoState[i] = nullptr;
            g.samplerMemoHash[i] = 0;
            g.samplerMemo[i] = nullptr;
        }
    }
    if (g.params.msaaSamples != g.liveMsaa)
    {
        g.params.msaaSamples = g.liveMsaa;
        for (auto &kv : g.msPixelBuffers)
            if (kv.second->gpuTexture.raw != 0)
                ReleasePixelBufferTextureLocked(kv.second);
        g.msPixelBuffers.clear();
    }
    Log("[re_pc] video settings: msaa %u, anisotropy %u, fps cap %u, sync %u\n", g.params.msaaSamples, g.params.anisotropy,
        g.params.fpsCap, g.syncInterval);
}

void SetSyncInterval(uint32_t syncInterval)
{
    g.syncInterval = std::min(syncInterval, 4u);
}

void SetGammaRamp(const uint16_t *ramp768)
{
    if (ramp768 == nullptr)
        return;
    std::memcpy(g.gamma, ramp768, sizeof(g.gamma));
    g.gammaSet = true;
    g.rampDirty = true;
}

uint32_t InsertFence()
{
    return g.device != nullptr ? static_cast<uint32_t>(g.device->CurrentSubmission()) : 0;
}

bool IsFencePending(uint32_t fence)
{
    return g.device != nullptr && g.device->CompletedSubmission() < fence;
}

void BlockOnFence(uint32_t fence)
{
    if (g.device == nullptr)
        return;
    if (fence >= g.device->CurrentSubmission())
        Flush();
    g.device->WaitForSubmission(fence);
}

void BlockUntilIdle()
{
    if (g.device == nullptr)
        return;
    Flush();
    g.device->WaitIdle();
}

void Flush()
{
    if (g.device == nullptr || g.cmd == nullptr)
        return;
    g.device->Submit();
    AfterSubmit();
}

uint32_t GetFrameCount()
{
    return g.frameCount;
}

// ==== resources ====================================================================================

void TextureDirty(Rw4Texture *texture)
{
    if (texture == nullptr)
        return;
    std::lock_guard<std::mutex> lock(g.mutex);
    if (std::find(g.dirtyTextures.begin(), g.dirtyTextures.end(), texture) == g.dirtyTextures.end())
        g.dirtyTextures.push_back(texture);
    QueuePreCreateLocked(texture);
}

void TextureDestroyed(Rw4Texture *texture)
{
    if (texture == nullptr)
        return;
    std::lock_guard<std::mutex> lock(g.mutex);
    DetachDependentsLocked(texture);
    g.lazyDepth.erase(texture);
    texture->flags = static_cast<uint8_t>(texture->flags & ~kTexFlagDepthUnresolved);
    g.dirtyTextures.erase(std::remove(g.dirtyTextures.begin(), g.dirtyTextures.end(), texture), g.dirtyTextures.end());
    ForgetPreCreatedLocked(texture);
    DeferredDestroy d;
    auto it = g.textureExtra.find(texture);
    const bool alias = (texture->flags & RE_PC_TEXFLAG_ALIAS) != 0;
    if (!alias)
        d.texture = Ptr<rhi::Texture>(texture->texture.raw);
    d.view = ViewOf(texture);
    if (it != g.textureExtra.end())
    {
        d.view2 = it->second.stencilView;
        d.buffer = it->second.readback;
        if (it->second.bytesTex != nullptr)
            d.texture = it->second.bytesTex;   // the alias's byte copy (its view is ViewOf)
        if (it->second.depthView != nullptr || it->second.stencilSourceView != nullptr)
        {
            DeferredDestroy v;
            v.view = it->second.depthView;
            v.view2 = it->second.stencilSourceView;
            g.destroy.push_back(v);
        }
        g.textureExtra.erase(it);
    }
    texture->texture.raw = 0;
    SetView(texture, nullptr);
    g.destroy.push_back(d);
}

void TextureResized(Rw4Texture *texture)
{
    if (texture == nullptr)
        return;
    std::lock_guard<std::mutex> lock(g.mutex);
    DetachDependentsLocked(texture);
    g.lazyDepth.erase(texture);
    texture->flags = static_cast<uint8_t>(texture->flags & ~kTexFlagDepthUnresolved);
    g.dirtyTextures.erase(std::remove(g.dirtyTextures.begin(), g.dirtyTextures.end(), texture), g.dirtyTextures.end());
    ForgetPreCreatedLocked(texture);
    DeferredDestroy d;
    const bool alias = (texture->flags & RE_PC_TEXFLAG_ALIAS) != 0;
    if (!alias)
        d.texture = Ptr<rhi::Texture>(texture->texture.raw);
    d.view = ViewOf(texture);
    auto it = g.textureExtra.find(texture);
    if (it != g.textureExtra.end())
    {
        TextureExtra &e = it->second;
        d.view2 = e.stencilView;
        e.stencilView = nullptr;
        if (e.bytesTex != nullptr)
        {
            d.texture = e.bytesTex;   // the alias's byte copy (its view is ViewOf)
            e.bytesTex = nullptr;
            e.bytesView = nullptr;
            e.bytesGeneration = ~0u;
        }
        if (e.depthView != nullptr || e.stencilSourceView != nullptr)
        {
            DeferredDestroy v;
            v.view = e.depthView;
            v.view2 = e.stencilSourceView;
            g.destroy.push_back(v);
            e.depthView = nullptr;
            e.stencilSourceView = nullptr;
        }
        e.renderTargetCapable = false;   // remade as a resolve destination at the new size
    }
    texture->texture.raw = 0;
    SetView(texture, nullptr);
    g.destroy.push_back(d);
}

void TextureAlias(Rw4Texture *texture, Rw4Texture *owner, bool stencilView)
{
    std::lock_guard<std::mutex> lock(g.mutex);
    TextureExtra &e = g.textureExtra[texture];
    e.aliasOwner = owner;
    e.stencilAlias = stencilView;
    if (owner != nullptr)
        g.textureExtra[owner].hasAliases = true;
    texture->flags = static_cast<uint8_t>(texture->flags | RE_PC_TEXFLAG_ALIAS);
}

namespace {

// Records a copy of mip 0 / face `index` of `tex` into the texture's read-back buffer (made or remade to
// the texture's current size) in the open command list. Owner thread.
void RecordReadbackCopy(TextureExtra &e, rhi::Texture *tex, uint32_t w, uint32_t h, uint32_t index)
{
    const uint32_t rowBytes = rhi::FormatRowBytes(tex->format(), w);
    const uint32_t rows = rhi::FormatRowCount(tex->format(), h);
    const uint32_t pitch = rhi::AlignUp(rowBytes, rhi::kRowPitchAlignment);
    if (e.readback == nullptr || e.readbackW != w || e.readbackH != h || e.readbackPitch != pitch)
    {
        if (e.readback != nullptr)
            g.device->DestroyDeferred(e.readback);
        e.readbackSlot = rhi::AlignUp(pitch * rows, 512u);  // D3D12 placed-footprint alignment
        rhi::BufferDesc bd;
        bd.size = static_cast<uint64_t>(e.readbackSlot) * 2;
        bd.heap = rhi::HeapKind::kReadback;
        e.readback = g.device->CreateBuffer(bd);
        e.readbackW = w;
        e.readbackH = h;
        e.readbackPitch = pitch;
        e.readbackSubmission[0] = e.readbackSubmission[1] = 0;
        e.readbackNext = 0;
        e.readbackDst = nullptr;
        e.readbackDstSubmission = 0;
        if (e.readback == nullptr)
            return;
    }
    const uint32_t slot = e.readbackNext;
    e.readbackNext ^= 1;
    g.cmd->Transition(tex, rhi::ResourceState::kCopySource);
    g.cmd->CopyTextureToBuffer(e.readback, static_cast<uint64_t>(slot) * e.readbackSlot, pitch, tex, 0, index, w, h);
    g.cmd->Transition(tex, rhi::ResourceState::kShaderResource);
    e.readbackSubmission[slot] = g.device->CurrentSubmission();
    e.readbackFrame[slot] = g.frameCount;
}

// After a colour resolve into `dest`: refreshes its read-back copy when the CPU reads it.
void ReadbackAfterResolve(Rw4Texture *dest, rhi::Texture *dst, uint32_t destSlice)
{
    auto it = g.textureExtra.find(dest);
    if (it == g.textureExtra.end() || it->second.readback == nullptr)
        return;
    RecordReadbackCopy(it->second, dst, std::max(1u, static_cast<uint32_t>(dest->width)),
                       std::max(1u, static_cast<uint32_t>(dest->height)), destSlice);
}

} // namespace

bool TextureReadBack(Rw4Texture *texture, uint32_t level, uint32_t index, void *dst, uint32_t dstPitch)
{
    if (g.device == nullptr || g.cmd == nullptr || texture == nullptr || texture->texture.raw == 0)
        return false;
    rhi::Texture *tex = Ptr<rhi::Texture>(texture->texture.raw);
    const uint32_t w = std::max(1u, static_cast<uint32_t>(texture->width) >> level);
    const uint32_t h = std::max(1u, static_cast<uint32_t>(texture->height) >> level);
    const uint32_t rowBytes = rhi::FormatRowBytes(tex->format(), w);
    const uint32_t rows = rhi::FormatRowCount(tex->format(), h);

    // Mip 0 of a texture read before: its copy from the last resolve (normally finished frames ago).
    // The first read (and other levels) copy now and wait.
    if (level == 0)
    {
        TextureExtra &e = g.textureExtra[texture];
        uint32_t newest = e.readbackNext ^ 1;
        if (e.readback == nullptr || e.readbackSubmission[newest] == 0 || e.readbackW != w || e.readbackH != h)
        {
            RecordReadbackCopy(e, tex, w, h, index);
            newest = e.readbackNext ^ 1;
        }
        if (e.readback == nullptr)
            return false;
        uint32_t slot = newest;
        // The newest copy was recorded by an earlier frame and the GPU has not run it yet: the console
        // would read the texture's memory as it still is (that resolve has not happened), and so does the
        // PC: the read gets the older slot's finished copy, or keeps what the CPU copy already holds. The
        // tone map reads its luminance target two frames after rendering it (PostProcessor's ring of
        // three); with the render thread up to two frames ahead of the GPU that copy can still be running,
        // and waiting for it stopped the frame (docs/perf_profile.md round 4). A copy this frame recorded,
        // or a first read, waits as before. RE_PC_READBACK_WAIT=1: always wait.
        static const bool alwaysWait = std::getenv("RE_PC_READBACK_WAIT") != nullptr && std::atoi(std::getenv("RE_PC_READBACK_WAIT")) != 0;
        const uint64_t completed = g.device->CompletedSubmission();
        if (!alwaysWait && e.readbackFrame[newest] != g.frameCount && e.readbackSubmission[newest] < g.device->CurrentSubmission() &&
            completed < e.readbackSubmission[newest])
        {
            const uint32_t older = newest ^ 1;
            const bool olderReady = e.readbackSubmission[older] != 0 && e.readbackSubmission[older] <= completed;
            if (olderReady && (e.readbackDst != dst || e.readbackDstSubmission < e.readbackSubmission[older]))
                slot = older;  // read the older finished copy below
            else if (e.readbackDst == dst)
                return true;   // the CPU copy already holds the newest finished copy
        }
        if (slot == newest)
        {
            if (e.readbackSubmission[slot] >= g.device->CurrentSubmission())
                Flush();
            g.device->WaitForSubmission(e.readbackSubmission[slot]);
        }
        const uint64_t base = static_cast<uint64_t>(slot) * e.readbackSlot;
        const uint64_t size = static_cast<uint64_t>(e.readbackPitch) * rows;
        g.device->InvalidateForRead(e.readback, base, size);
        const uint8_t *src = static_cast<const uint8_t *>(g.device->Map(e.readback));
        if (src == nullptr)
            return false;
        src += base;
        for (uint32_t r = 0; r < rows; ++r)
            std::memcpy(static_cast<uint8_t *>(dst) + r * dstPitch, src + r * e.readbackPitch, std::min(rowBytes, dstPitch));
        g.device->Unmap(e.readback);
        e.readbackDst = dst;
        e.readbackDstSubmission = e.readbackSubmission[slot];
        return true;
    }

    const uint32_t pitch = rhi::AlignUp(rowBytes, rhi::kRowPitchAlignment);
    rhi::BufferDesc bd;
    bd.size = static_cast<uint64_t>(pitch) * rows;
    bd.heap = rhi::HeapKind::kReadback;
    rhi::Buffer *rb = g.device->CreateBuffer(bd);
    if (rb == nullptr)
        return false;
    g.cmd->Transition(tex, rhi::ResourceState::kCopySource);
    g.cmd->CopyTextureToBuffer(rb, 0, pitch, tex, level, index, w, h);
    g.cmd->Transition(tex, rhi::ResourceState::kShaderResource);
    const uint64_t submission = g.device->Submit();
    AfterSubmit();
    g.device->WaitForSubmission(submission);
    g.device->InvalidateForRead(rb, 0, bd.size);
    const uint8_t *src = static_cast<const uint8_t *>(g.device->Map(rb));
    if (src != nullptr)
    {
        for (uint32_t r = 0; r < rows; ++r)
            std::memcpy(static_cast<uint8_t *>(dst) + r * dstPitch, src + r * pitch, std::min(rowBytes, dstPitch));
        g.device->Unmap(rb);
    }
    g.device->DestroyDeferred(rb);
    return src != nullptr;
}

namespace {

void BufferDestroyed(void *object, RwPtr<void> &gpuBuffer)
{
    std::lock_guard<std::mutex> lock(g.mutex);
    DeferredDestroy d;
    d.buffer = Ptr<rhi::Buffer>(gpuBuffer.raw);
    gpuBuffer.raw = 0;
    g.destroy.push_back(d);
    g.ringCopies.erase(object);
}

} // namespace

void VertexBufferDestroyed(Rw4VertexBuffer *buffer)
{
    if (buffer != nullptr)
        BufferDestroyed(buffer, buffer->buffer);
}

void IndexBufferDestroyed(Rw4IndexBuffer *buffer)
{
    if (buffer != nullptr)
        BufferDestroyed(buffer, buffer->buffer);
}

namespace {

// The pixel buffer's GPU texture goes (deferred); the next use makes a new one. Under g.mutex.
void ReleasePixelBufferTextureLocked(Rw4PixelBuffer *pixelBuffer)
{
    DeferredDestroy d;
    ++g.depthSerial;
    g.deferredClears.erase(pixelBuffer);
    // Resolve swap: the group goes with its last member; another member stands for it otherwise.
    {
        auto gi = g.swapGroups.find(GroupKey(pixelBuffer));
        if (gi != g.swapGroups.end())
        {
            Rw4PixelBuffer *other = nullptr;
            auto ai = g.pixelBufferAlias.find(pixelBuffer);
            if (ai != g.pixelBufferAlias.end())
                for (auto &kv : g.pixelBufferAlias)
                    if (kv.second == ai->second && kv.first != pixelBuffer)
                        other = static_cast<Rw4PixelBuffer *>(const_cast<void *>(kv.first));
            if (other != nullptr)
            {
                gi->second.pb = other;
            }
            else
            {
                MarkFresh(gi->second);
                g.swapGroups.erase(gi);
            }
        }
    }
    auto it = g.pixelBufferAlias.find(pixelBuffer);
    if (it != g.pixelBufferAlias.end())
    {
        AliasEntry &e = g.aliases[it->second];
        if (e.users > 0 && --e.users == 0)
        {
            d.texture = e.texture;
            g.aliases.erase(it->second);
        }
        g.pixelBufferAlias.erase(it);
    }
    else
    {
        d.texture = Ptr<rhi::Texture>(pixelBuffer->gpuTexture.raw);
    }
    if (d.texture != nullptr && d.texture == g.finalSource)
    {
        d.view = g.finalSourceView;
        g.finalSourceView = nullptr;
        g.finalSource = nullptr;
    }
    if (d.texture != nullptr)
    {
        auto iv = g.idleViews.find(d.texture);  // a former resolve destination's view (resolve swap)
        if (iv != g.idleViews.end())
        {
            d.view2 = iv->second.view;
            g.idleViews.erase(iv);
        }
    }
    pixelBuffer->gpuTexture.raw = 0;
    g.destroy.push_back(d);
}

} // namespace

void PixelBufferDestroyed(Rw4PixelBuffer *pixelBuffer)
{
    if (pixelBuffer == nullptr)
        return;
    std::lock_guard<std::mutex> lock(g.mutex);
    g.msPixelBuffers.erase(pixelBuffer);
    if (pixelBuffer->gpuTexture.raw != 0)
        ReleasePixelBufferTextureLocked(pixelBuffer);
}

void SetLiveVideoSettings(uint32_t msaaSamples, uint32_t anisotropy, uint32_t fpsCap, uint32_t syncInterval)
{
    std::lock_guard<std::mutex> lock(g.mutex);
    g.liveMsaa = msaaSamples;
    g.liveAnisotropy = anisotropy;
    g.liveFpsCap = fpsCap;
    g.liveSync = std::min(syncInterval, 4u);
    g.liveVideoPending = true;
}

void ProgramDestroyed(Rw4ProgramCachedPC *program)
{
    if (program == nullptr || program->rhiShader.raw == 0)
        return;
    std::lock_guard<std::mutex> lock(g.mutex);
    DeferredDestroy d;
    d.shader = Ptr<rhi::Shader>(program->rhiShader.raw);
    program->rhiShader.raw = 0;
    g.destroy.push_back(d);
    if (program->pad != 0 && program->pad != ~0u && program->pad <= g.noAlphaTestShaders.size())
    {
        rhi::Shader *&v = g.noAlphaTestShaders[program->pad - 1];
        if (v != nullptr)
        {
            DeferredDestroy dv;
            dv.shader = v;
            g.destroy.push_back(dv);
            v = nullptr;
        }
    }
    program->pad = 0;
}

bool ProgramInit(uint32_t stage, Rw4ProgramCachedPC *cached, const void *container, uint32_t size)
{
    std::memset(cached, 0, sizeof(*cached));
    const RePcShaderHeader *h = static_cast<const RePcShaderHeader *>(container);
    if (h == nullptr || size < sizeof(RePcShaderHeader) || h->magic != RE_PC_SHADER_MAGIC || h->stage != stage ||
        h->totalSize > size)
        return false;
    cached->reflection.raw = Raw(h);
    cached->floatRegCount = h->floatRegCount;
    cached->samplerMask = h->samplerMask;
    cached->shaderId = g.nextShaderId.fetch_add(1);
    return true;
}

void BindVertexInputs(const void *vsContainer, const Rw4VertexDescriptor *vd, Rw4VertexBindingPC *binding)
{
    std::memset(binding, 0, sizeof(*binding));
    const RePcShaderHeader *h = static_cast<const RePcShaderHeader *>(vsContainer);
    if (h == nullptr || h->magic != RE_PC_SHADER_MAGIC || vd == nullptr)
        return;
    const RePcShaderInput *inputs = reinterpret_cast<const RePcShaderInput *>(reinterpret_cast<const char *>(h) + h->inputsOffset);
    binding->numInputs = std::min<uint32_t>(h->numInputs, RW4_MAX_VS_INPUTS);
    for (uint32_t i = 0; i < binding->numInputs; ++i)
    {
        const Rw4VertexElement *found = nullptr;
        for (uint32_t e = 0; e < vd->numElements; ++e)
        {
            const Rw4VertexElement &el = vd->elements[e];
            if (el.usage == inputs[i].usage && el.usageIndex == inputs[i].usageIndex)
            {
                found = &el;
                break;
            }
        }
        uint32_t xboxFormat = 0;
        if (found != nullptr)
        {
            for (uint32_t k = 0; k < RW4_NUM_DECL_TYPES; ++k)
            {
                if (g_rw4DeclTypes[k].pc == found->type)
                {
                    xboxFormat = g_rw4DeclTypes[k].xbox;  // first row: DEC3N for re-encoded HEND3N
                    break;
                }
            }
        }
        const RePcVertexFormatInfo *vf = xboxFormat != 0 ? RePcFindVertexFormat(xboxFormat) : nullptr;
        if (found != nullptr && vf != nullptr)
        {
            binding->stream[i] = found->stream;
            binding->offset[i] = found->offset;
            binding->fetchCode[i] = xboxFormat;
            binding->dxgiFormat[i] = vf->dxgiRaw;
        }
        else
        {
            // Decodes to (0, 0, 0, 1) from the zero-stride dummy stream (design 5.5 step 2).
            binding->stream[i] = kDummyStream;
            binding->offset[i] = 0;
            binding->fetchCode[i] = 0;
            binding->dxgiFormat[i] = 3;  // R32G32B32A32_UINT
        }
    }
    binding->layoutId = static_cast<uint32_t>(rhi::HashBytes(binding, sizeof(*binding)));
    // A binding filled again (or one at a reused address) gets its hash recomputed at its next use.
    const Rw4VertexBindingPC *expected = binding;
    g.bindingHashOf.compare_exchange_strong(expected, nullptr);
}

// ==== state ========================================================================================

void SetTexture(uint32_t slot, Rw4Texture *texture)
{
    if (slot < kPsSlots)
        g.textures[slot] = texture;
}

void SetSampler(uint32_t slot, const Rw4SamplerState *sampler)
{
    if (slot < kPsSlots)
        g.samplers[slot] = sampler;
}

void SetVertexBuffer(uint32_t stream, Rw4VertexBuffer *buffer, uint32_t offset)
{
    if (stream < kMaxStreams)
    {
        g.vertexBuffers[stream] = buffer;
        g.vertexOffsets[stream] = offset;
    }
}

void SetIndexBuffer(Rw4IndexBuffer *buffer)
{
    g.indexBuffer = buffer;
}

void SetVertexProgram(Rw4ProgramCachedPC *vs, const Rw4VertexBindingPC *binding, const uint8_t *streamStrides,
                      uint32_t instanceStreams)
{
    g.vs = vs;
    g.binding = binding;
    if (streamStrides != nullptr)
        std::memcpy(g.streamStrides, streamStrides, sizeof(g.streamStrides));
    else
        std::memset(g.streamStrides, 0, sizeof(g.streamStrides));
    g.instanceStreams = instanceStreams;
    if (binding == nullptr)
    {
        g.bindingHash = 0;
        g.bindingHashOf.store(nullptr, std::memory_order_relaxed);
    }
    else if (binding != g.bindingHashOf.load(std::memory_order_relaxed))
    {
        g.bindingHash = rhi::HashBytes(binding, sizeof(*binding));
        g.bindingHashOf.store(binding, std::memory_order_relaxed);
    }
}

void SetPixelProgram(Rw4ProgramCachedPC *ps)
{
    g.ps = ps;
}

void SetBlendState(const Rw4BlendState *state)
{
    if (state == nullptr)
    {
        DefaultStates();
        return;
    }
    if (!rhi::BytesEqual(&g.blend, state, offsetof(Rw4BlendState, refCount)) || g.blendHash == 0)
    {
        g.blend = *state;
        g.blendHash = rhi::HashBytes(&g.blend, offsetof(Rw4BlendState, refCount));
    }
    if (g.cmd != nullptr && !g.fresh)
    {
        const uint32_t c = state->blendFactor;  // D3DCOLOR ARGB
        const float f[4] = {((c >> 16) & 0xFF) / 255.0f, ((c >> 8) & 0xFF) / 255.0f, (c & 0xFF) / 255.0f, ((c >> 24) & 0xFF) / 255.0f};
        g.cmd->SetBlendFactor(f);
    }
}

void SetDepthStencilState(const Rw4DepthStencilState *state)
{
    if (state != nullptr && rhi::BytesEqual(&g.depthStencil, state, offsetof(Rw4DepthStencilState, refCount)) && g.depthHash != 0)
        return;
    if (state != nullptr)
        g.depthStencil = *state;
    g.depthHash = rhi::HashBytes(&g.depthStencil, offsetof(Rw4DepthStencilState, refCount));
}

void SetStencilRef(uint32_t ref)
{
    g.stencilRef = ref;
    if (g.cmd != nullptr && !g.fresh)
        g.cmd->SetStencilRef(ref);
}

void SetRasterizerState(const Rw4RasterizerState *state)
{
    if (state != nullptr)
    {
        if (rhi::BytesEqual(&g.raster, state, offsetof(Rw4RasterizerState, refCount)) && g.rasterHash != 0)
            return;
        const bool scissorChange = state->scissorTestEnable != g.raster.scissorTestEnable;
        g.raster = *state;
        if (scissorChange)
            g.targetsDirty = true;
    }
    g.rasterHash = rhi::HashBytes(&g.raster, offsetof(Rw4RasterizerState, refCount));
}

void SetRenderTargets(Rw4PixelBuffer *const *colors, Rw4PixelBuffer *depth)
{
    for (uint32_t i = 0; i < 4; ++i)
        g.colorTargets[i] = colors != nullptr ? colors[i] : nullptr;
    g.depthTarget = depth;
    g.targetsDirty = true;
    g.viewportSet = false;
    g.scissorSet = false;
}

Rw4PixelBuffer *GetRenderTarget(uint32_t index)
{
    return index < 4 ? g.colorTargets[index] : nullptr;
}

Rw4PixelBuffer *GetDepthTarget()
{
    return g.depthTarget;
}

void SetViewport(float x, float y, float width, float height, float minZ, float maxZ)
{
    g.viewport.x = x;
    g.viewport.y = y;
    g.viewport.width = width;
    g.viewport.height = height;
    g.viewport.min_depth = minZ;
    g.viewport.max_depth = maxZ;
    g.viewportSet = true;
    if (g.cmd != nullptr && !g.targetsDirty && !g.fresh)
        g.cmd->SetViewport(g.viewport);
}

void SetScissor(int32_t left, int32_t top, int32_t right, int32_t bottom)
{
    g.scissor = rhi::Rect{left, top, right, bottom};
    g.scissorSet = true;
    if (g.cmd != nullptr && !g.targetsDirty && !g.fresh && g.raster.scissorTestEnable != 0)
        g.cmd->SetScissor(g.scissor);
}

float *BeginFloatConstants(uint32_t stage, uint32_t first, uint32_t count)
{
    stage &= 1;
    if (first >= 256)
        first = 255;
    return g.shadow[stage][first];
}

void EndFloatConstants(uint32_t stage, uint32_t first, uint32_t count)
{
    stage &= 1;
    const uint32_t end = std::min(first + count, 256u);
    g.dirtyLo[stage] = std::min(g.dirtyLo[stage], first);
    g.dirtyHi[stage] = std::max(g.dirtyHi[stage], end);
}

void SetFloatConstants(uint32_t stage, uint32_t first, const float *values, uint32_t count)
{
    stage &= 1;
    if (first >= 256)
        return;
    count = std::min(count, 256 - first);
    std::memcpy(g.shadow[stage][first], values, count * 16);
    EndFloatConstants(stage, first, count);
}

void SetBoolConstants(uint32_t /*stage*/, uint32_t first, const uint32_t *values, uint32_t count)
{
    // One bool register per entry (the Xbox constant layout of a bool ProgramVariableBuffer).
    for (uint32_t i = 0; i < count && first + i < RE_PC_MAX_BOOL_REGS; ++i)
    {
        const uint32_t k = first + i;
        if (values[i] != 0)
            g.sys.boolBits[k >> 5] |= 1u << (k & 31);
        else
            g.sys.boolBits[k >> 5] &= ~(1u << (k & 31));
    }
}

void SetIntConstants(uint32_t /*stage*/, uint32_t first, const int32_t *values4, uint32_t count)
{
    for (uint32_t i = 0; i < count && first + i < RE_PC_MAX_INT_REGS; ++i)
        std::memcpy(g.sys.intRegs[first + i], values4 + 4 * i, 16);
}

void UnbindObject(const void *object)
{
    if (object == nullptr)
        return;
    for (auto &t : g.textures)
        if (t == object)
            t = nullptr;
    for (auto &v : g.vertexBuffers)
        if (v == object)
            v = nullptr;
    if (g.indexBuffer == object)
        g.indexBuffer = nullptr;
    if (g.vs == object)
    {
        g.vs = nullptr;
        g.binding = nullptr;
    }
    if (g.ps == object)
        g.ps = nullptr;
    for (auto &c : g.colorTargets)
        if (c == object)
        {
            c = nullptr;
            g.targetsDirty = true;
        }
    if (g.depthTarget == object)
    {
        g.depthTarget = nullptr;
        g.targetsDirty = true;
    }
}

// ==== draws, clears, copies ========================================================================

void Draw(uint32_t primType, uint32_t startVertex, uint32_t vertexCount)
{
    // HintFullTargetQuad: this is the post-FX quad (a 4-vertex strip from vertex 0) when the hint came just before.
    g.fullQuadActive = g.fullQuadHint && primType == kPrimTriangleStrip && startVertex == 0 && vertexCount == 4;
    g.fullQuadHint = false;
    if (vertexCount != 0 && PrepareDraw(primType, nullptr, 0, false))
        IssueDraw(primType, startVertex, vertexCount, 1, 0);
    g.fullQuadActive = false;
}

void HintFullTargetQuad()
{
    g.fullQuadHint = true;
}

void DrawInstanced(uint32_t primType, uint32_t startVertex, uint32_t vertexCount, uint32_t startInstance,
                   uint32_t instanceCount)
{
    g.fullQuadHint = false;
    if (vertexCount == 0 || instanceCount == 0 || !PrepareDraw(primType, nullptr, 0, false))
        return;
    if (primType == kPrimQuads || primType == kPrimTriangleFan || primType == kPrimRects)
    {
        SK8_STUB_MSG("re_pc: instanced draw of an emulated primitive type");
        return;
    }
    g.cmd->Draw(vertexCount, startVertex, instanceCount, startInstance);
}

namespace {

void DrawIndexedImpl(uint32_t primType, int32_t baseVertex, uint32_t startIndex, uint32_t indexCount, uint32_t startInstance,
                     uint32_t instanceCount)
{
    g.fullQuadHint = false;
    Rw4IndexBuffer *ib = g.indexBuffer;
    if (indexCount == 0 || ib == nullptr)
        return;
    const bool index32 = Index32(ib);
    if (!PrepareDraw(primType, nullptr, 0, index32))
        return;
    const rhi::IndexFormat format = index32 ? rhi::IndexFormat::kUint32 : rhi::IndexFormat::kUint16;
    const uint32_t indexSize = index32 ? 4u : 2u;

    if (primType == kPrimQuads || primType == kPrimTriangleFan)
    {
        const uint8_t *cpu = Ptr<const uint8_t>(ib->data.raw);
        if (cpu == nullptr)
            return;
        cpu += static_cast<size_t>(startIndex) * indexSize;
        if (primType == kPrimQuads)
            g.prim->DrawIndexedQuads(g.cmd, cpu, format, indexCount, baseVertex);
        else
            g.prim->DrawIndexedFan(g.cmd, cpu, format, indexCount, baseVertex);
        return;
    }
    if (primType == kPrimRects)
    {
        // Gather the indexed vertices into a list, then expand like non-indexed RECTS.
        Rw4VertexBuffer *vb = g.vertexBuffers[0];
        const uint8_t *cpu = vb != nullptr ? Ptr<const uint8_t>(vb->data.raw) : nullptr;
        const uint8_t *idx = Ptr<const uint8_t>(ib->data.raw);
        const uint32_t stride = g.streamStrides[0];
        if (cpu == nullptr || idx == nullptr || stride == 0)
            return;
        cpu += g.vertexOffsets[0];
        std::vector<uint8_t> gathered(size_t(indexCount) * stride);
        for (uint32_t k = 0; k < indexCount; ++k)
        {
            const uint32_t v = index32 ? reinterpret_cast<const uint32_t *>(idx)[startIndex + k]
                                       : reinterpret_cast<const uint16_t *>(idx)[startIndex + k];
            std::memcpy(&gathered[size_t(k) * stride], cpu + size_t(int32_t(v) + baseVertex) * stride, stride);
        }
        DrawRects(gathered.data(), indexCount, stride);
        return;
    }
    BufferBinding b = EnsureIndexBuffer(ib);
    if (b.buffer == nullptr)
        return;
    g.cmd->SetIndexBuffer(b.buffer, b.offset, b.size, format);
    g.cmd->DrawIndexed(indexCount, startIndex, baseVertex, instanceCount, startInstance);
}

} // namespace

void DrawIndexed(uint32_t primType, int32_t baseVertex, uint32_t startIndex, uint32_t indexCount)
{
    DrawIndexedImpl(primType, baseVertex, startIndex, indexCount, 0, 1);
}

void DrawIndexedInstanced(uint32_t primType, int32_t baseVertex, uint32_t startIndex, uint32_t indexCount,
                          uint32_t startInstance, uint32_t instanceCount)
{
    DrawIndexedImpl(primType, baseVertex, startIndex, indexCount, startInstance, instanceCount);
}

void *BeginVertices(uint32_t primType, uint32_t vertexCount, uint32_t stride)
{
    if (g.cmd == nullptr || vertexCount == 0 || stride == 0)
        return nullptr;
    g.immPrim = primType;
    g.immCount = vertexCount;
    g.immStride = stride;
    g.immIndexCount = 0;
    g.immStaged = primType == kPrimRects;  // RECTS read their vertices back: CPU staging
    if (g.immStaged)
    {
        g.immStaging.resize(size_t(vertexCount) * stride);
        g.immVertices = rhi::TransientAlloc{};
        return g.immStaging.data();
    }
    g.immVertices = g.cmd->AllocTransient(vertexCount * stride, 16);
    return g.immVertices.cpu;
}

void EndVertices()
{
    g.fullQuadHint = false;
    if (g.immStaged)
    {
        g.immStaged = false;
        rhi::TransientAlloc none{};
        if (PrepareDraw(g.immPrim, &none, g.immStride, false))
            DrawRects(g.immStaging.data(), g.immCount, g.immStride);
        return;
    }
    if (g.immVertices.cpu == nullptr)
        return;
    rhi::TransientAlloc alloc = g.immVertices;
    g.immVertices = rhi::TransientAlloc{};
    if (!PrepareDraw(g.immPrim, &alloc, g.immStride, false))
        return;
    IssueDraw(g.immPrim, 0, g.immCount, 1, 0);
}

bool BeginIndexedVertices(uint32_t primType, int32_t baseVertex, uint32_t vertexCount, uint32_t indexCount, bool index32,
                          uint32_t stride, void **indexData, void **vertexData)
{
    if (g.cmd == nullptr || vertexCount == 0 || indexCount == 0 || stride == 0)
        return false;
    g.immVertices = g.cmd->AllocTransient(vertexCount * stride, 16);
    if (g.immVertices.cpu == nullptr)
        return false;
    // QUADS and fans remap their indices on the CPU: the indices go to staging memory, not the ring.
    g.immStaged = primType == kPrimQuads || primType == kPrimTriangleFan;
    if (g.immStaged)
    {
        g.immStaging.resize(size_t(indexCount) * (index32 ? 4u : 2u));
        g.immIndices = rhi::TransientAlloc{};
        *indexData = g.immStaging.data();
    }
    else
    {
        g.immIndices = g.cmd->AllocTransient(indexCount * (index32 ? 4u : 2u), 16);
        if (g.immIndices.cpu == nullptr)
            return false;
        *indexData = g.immIndices.cpu;
    }
    g.immPrim = primType;
    g.immCount = vertexCount;
    g.immIndexCount = indexCount;
    g.immIndex32 = index32;
    g.immStride = stride;
    g.immBaseVertex = baseVertex;
    *vertexData = g.immVertices.cpu;
    return true;
}

void EndIndexedVertices()
{
    g.fullQuadHint = false;
    if (g.immVertices.cpu == nullptr)
        return;
    rhi::TransientAlloc vertices = g.immVertices;
    rhi::TransientAlloc indices = g.immIndices;
    const bool staged = g.immStaged;
    g.immVertices = rhi::TransientAlloc{};
    g.immIndices = rhi::TransientAlloc{};
    g.immStaged = false;
    if (!PrepareDraw(g.immPrim, &vertices, g.immStride, g.immIndex32))
        return;
    const rhi::IndexFormat format = g.immIndex32 ? rhi::IndexFormat::kUint32 : rhi::IndexFormat::kUint16;
    if (staged)
    {
        if (g.immPrim == kPrimQuads)
            g.prim->DrawIndexedQuads(g.cmd, g.immStaging.data(), format, g.immIndexCount, g.immBaseVertex);
        else
            g.prim->DrawIndexedFan(g.cmd, g.immStaging.data(), format, g.immIndexCount, g.immBaseVertex);
        return;
    }
    if (indices.cpu == nullptr)
        return;
    g.cmd->SetIndexBuffer(indices.buffer, indices.offset, indices.size, format);
    g.cmd->DrawIndexed(g.immIndexCount, 0, g.immBaseVertex);
}

void Clear(uint32_t flags, const float *color4, float z, uint32_t stencil, const Rect *rect)
{
    if (g.cmd == nullptr)
        return;
    {
        static const long traceFrame = std::getenv("RE_PC_TRACE_FRAME") != nullptr ? std::atol(std::getenv("RE_PC_TRACE_FRAME")) : -1;
        if (traceFrame >= 0 && static_cast<long>(g.frameCount) == traceFrame)
        {
            rhi::Texture *ct = PixelBufferTexture(g.colorTargets[0]), *dt = PixelBufferTexture(g.depthTarget);
            std::fprintf(stderr, "re_pc trace: clear flags %X colour %g %g %g %g z %g s %u rect %s rt %p (%ux%u s%u) depth %p (%ux%u s%u)\n",
                         flags, color4 ? color4[0] : -1.f, color4 ? color4[1] : -1.f, color4 ? color4[2] : -1.f, color4 ? color4[3] : -1.f, z,
                         stencil, rect ? "yes" : "no", static_cast<void *>(g.colorTargets[0]), ct ? ct->width() : 0, ct ? ct->height() : 0,
                         ct ? ct->desc().sample_count : 0, static_cast<void *>(g.depthTarget), dt ? dt->width() : 0, dt ? dt->height() : 0,
                         dt ? dt->desc().sample_count : 0);
        }
    }
    rhi::Rect r;
    const rhi::Rect *pr = nullptr;
    if (rect != nullptr)
    {
        r = rhi::Rect{rect->x1, rect->y1, rect->x2, rect->y2};
        pr = &r;
    }
    if ((flags & kClearTargetMask) != 0 && color4 != nullptr)
    {
        for (uint32_t i = 0; i < 4; ++i)
        {
            if ((flags & (1u << i)) == 0)
                continue;
            rhi::Texture *t = PixelBufferTexture(g.colorTargets[i]);
            if (t == nullptr)
                continue;
            if (!g.deferredClears.empty())
            {
                auto dc = g.deferredClears.find(g.colorTargets[i]);
                if (dc != g.deferredClears.end() && dc->second.colour)
                {
                    if (pr == nullptr)
                    {
                        dc->second.colour = false;  // superseded by this clear
                        ++g.swapStats.clearsDropped;
                        if (!dc->second.depth)
                            g.deferredClears.erase(dc);
                    }
                    else
                    {
                        FlushDeferredClear(g.colorTargets[i]);
                    }
                }
            }
            if (Core::SwapGroup *sg = StaleGroupOf(g.colorTargets[i]))
            {
                if (pr == nullptr || (pr->left <= 0 && pr->top <= 0 && uint32_t(pr->right) >= t->width() && uint32_t(pr->bottom) >= t->height()))
                    GroupOverwritten(*sg, false);
                else
                    RestoreGroup(*sg);
            }
            g.cmd->Transition(t, rhi::ResourceState::kRenderTarget);
            rhi::RenderTarget rt;
            rt.texture = t;
            g.cmd->ClearRenderTarget(rt, color4, pr);
        }
    }
    if ((flags & (kClearZ | kClearStencil)) != 0)
    {
        ++g.depthSerial;
        if (!g.deferredClears.empty() && g.depthTarget != nullptr)
        {
            auto dc = g.deferredClears.find(g.depthTarget);
            if (dc != g.deferredClears.end() && dc->second.depth)
            {
                if (pr == nullptr && (flags & (kClearZ | kClearStencil)) == (kClearZ | kClearStencil))
                {
                    dc->second.depth = false;  // superseded by this clear
                    ++g.swapStats.clearsDropped;
                    if (!dc->second.colour)
                        g.deferredClears.erase(dc);
                }
                else
                {
                    FlushDeferredClear(g.depthTarget);
                }
            }
        }
        rhi::Texture *t = PixelBufferTexture(g.depthTarget);
        if (t != nullptr)
        {
            g.cmd->Transition(t, rhi::ResourceState::kDepthWrite);
            rhi::RenderTarget rt;
            rt.texture = t;
            uint32_t cf = 0;
            if ((flags & kClearZ) != 0)
                cf |= rhi::kClearDepth;
            if ((flags & kClearStencil) != 0)
                cf |= rhi::kClearStencil;
            g.cmd->ClearDepthStencil(rt, cf, z, static_cast<uint8_t>(stencil), pr);
        }
    }
    g.targetsDirty = true;  // the clears may have moved the targets' states
}

namespace {

// Deferred multisample clears. After resolving the scene's multisampled colour the game clears the multisampled
// colour and depth (D3DRESOLVE_CLEARRENDERTARGET | CLEARDEPTHSTENCIL, free on the Xbox's EDRAM), and clears both
// again at the next frame's PostFX::Begin before drawing: at 8x two of the four clears of 3440x1440 buffers were
// dead work. The resolve's clear is now recorded when the buffer is next used (bound for drawing, resolved,
// presented, partly cleared) and dropped when that use is a full clear of the same planes.
// RE_PC_DEFER_CLEAR=0: clear at once.
bool DeferClears()
{
    static const bool enabled = [] {
        const char *e = std::getenv("RE_PC_DEFER_CLEAR");
        return e == nullptr || std::atoi(e) != 0;
    }();
    return enabled;
}

void FlushDeferredClear(Rw4PixelBuffer *pb)
{
    auto it = g.deferredClears.find(pb);
    if (it == g.deferredClears.end())
        return;
    const Core::DeferredClear dc = it->second;
    g.deferredClears.erase(it);
    rhi::Texture *t = PixelBufferTexture(pb);
    if (t == nullptr || g.cmd == nullptr)
        return;
    rhi::RenderTarget rt;
    rt.texture = t;
    if (dc.colour && !rhi::GetFormatInfo(t->format()).depth)
    {
        g.cmd->Transition(t, rhi::ResourceState::kRenderTarget);
        g.cmd->ClearRenderTarget(rt, dc.c);
    }
    if (dc.depth && rhi::GetFormatInfo(t->format()).depth)
    {
        ++g.depthSerial;  // a lazily skipped depth resolve's source changes
        g.cmd->Transition(t, rhi::ResourceState::kDepthWrite);
        g.cmd->ClearDepthStencil(rt, rhi::kClearDepth | rhi::kClearStencil, dc.z, dc.s);
    }
    g.targetsDirty = true;
}

// Lazy depth resolve. The scene's multisampled depth is resolved into the main target's depth texture, but the
// post-FX read it only through its A8R8G8B8 alias, whose byte copy (EnsureDepthBytes) is converted from the
// multisampled buffer itself (sample 0, with the stencil that D3D12's depth resolve loses): the resolve wrote a
// render-size depth texture nobody read (~0.15 ms at 3440x1440 8x). It is skipped when the texture has byte
// aliases and no other alias; anything else that reads it (a direct bind, a partial resolve into it) resolves it
// then from the same source, which stays valid until the source is bound, cleared or destroyed (depthSerial).
// After that the skipped contents are gone: logged, and resolves are done at once from then on.
// RE_PC_LAZY_DEPTH=0: always resolve.
bool LazyDepthResolve(Rw4Texture *dest, rhi::Texture *src)
{
    static const bool enabled = [] {
        const char *e = std::getenv("RE_PC_LAZY_DEPTH");
        return e == nullptr || std::atoi(e) != 0;
    }();
    if (!enabled || g.lazyDepthOff)
        return false;
    bool bytes = false;
    for (auto &kv : g.textureExtra)
        if (kv.second.aliasOwner == dest)
        {
            if (!kv.second.stencilAlias)
                return false;  // a plain depth view of it
            bytes = true;
        }
    auto it = g.textureExtra.find(dest);
    if (!bytes || (it != g.textureExtra.end() && it->second.readback != nullptr))
        return false;
    Core::LazyDepth &l = g.lazyDepth[dest];
    l.source = src;
    l.serial = g.depthSerial;
    dest->flags = static_cast<uint8_t>(dest->flags | kTexFlagDepthUnresolved);
    ++g.swapStats.lazyDepth;
    return true;
}

void MaterializeDepth(Rw4Texture *t)
{
    auto it = g.lazyDepth.find(t);
    rhi::Texture *dst = Ptr<rhi::Texture>(t->texture.raw);
    if (it != g.lazyDepth.end() && it->second.serial == g.depthSerial && dst != nullptr && g.cmd != nullptr)
    {
        g.cmd->Transition(it->second.source, rhi::ResourceState::kResolveSource);
        g.cmd->Transition(dst, rhi::ResourceState::kResolveDest);
        g.cmd->ResolveTexture(dst, it->second.source, rhi::ResolveMode::kSampleZero);
        g.cmd->Transition(dst, rhi::ResourceState::kShaderResource);
        g.targetsDirty = true;
        ++g.swapStats.lazyDepthDone;
    }
    else if (!g.lazyDepthOff)
    {
        Log("[re_pc] lazy depth resolve: a skipped resolve was read after its source changed (one frame read old depth); "
            "depth textures are resolved at once from now on\n");
        g.lazyDepthOff = true;
    }
    if (it != g.lazyDepth.end())
        g.lazyDepth.erase(it);
    t->flags = static_cast<uint8_t>(t->flags & ~kTexFlagDepthUnresolved);
}

} // namespace

bool Resolve(Rw4PixelBuffer *source, bool depth, const Rect *srcRect, Rw4Texture *dest, uint32_t destX, uint32_t destY,
             uint32_t destLevel, uint32_t destSlice, uint32_t flags, const float *clearColor4, float clearZ,
             uint32_t clearStencil)
{
    if (g.cmd == nullptr || dest == nullptr)
        return false;
    if ((flags & kResolveDepth) != 0)
        depth = true;
    if (source == nullptr)
        source = depth ? g.depthTarget : g.colorTargets[0];
    FlushDeferredClears(source);
    rhi::Texture *src = PixelBufferTexture(source);
    rhi::Texture *dst = EnsureResolveDestination(dest);
    if (src == nullptr || dst == nullptr)
        return false;
    if ((dest->flags & kTexFlagDepthUnresolved) != 0)
    {
        // Written again (a partial write keeps what the skipped resolve would have left: do that first).
        const bool whole = srcRect == nullptr || (srcRect->x1 == 0 && srcRect->y1 == 0 && uint32_t(srcRect->x2) >= dst->width() &&
                                                  uint32_t(srcRect->y2) >= dst->height());
        if (!whole || destX != 0 || destY != 0)
            MaterializeDepth(dest);
        dest->flags = static_cast<uint8_t>(dest->flags & ~kTexFlagDepthUnresolved);
        g.lazyDepth.erase(dest);
    }
    {
        static const long traceFrame = std::getenv("RE_PC_TRACE_FRAME") != nullptr ? std::atol(std::getenv("RE_PC_TRACE_FRAME")) : -1;
        if (traceFrame >= 0 && static_cast<long>(g.frameCount) == traceFrame)
            std::fprintf(stderr,
                         "re_pc trace: resolve %s pb %p (%ux%u fmt %d samples %u alias %u edram %u tex %p) -> %p (%ux%u fmt %d mips %u tex %p) "
                         "rect %d,%d-%d,%d at %u,%u level %u slice %u flags %X%s\n",
                         depth ? "depth" : "colour", static_cast<void *>(source), src->desc().width, src->desc().height, int(src->format()),
                         src->desc().sample_count, source->flags & 1u, static_cast<unsigned>(source->edramBase), static_cast<void *>(src),
                         static_cast<void *>(dest), dst->desc().width, dst->desc().height, int(dst->format()), dst->desc().mip_levels,
                         static_cast<void *>(dst), srcRect ? srcRect->x1 : -1, srcRect ? srcRect->y1 : -1, srcRect ? srcRect->x2 : -1,
                         srcRect ? srcRect->y2 : -1, destX, destY, destLevel, destSlice, flags,
                         src->format() != dst->format() ? " FORMAT MISMATCH (skipped)" : "");
    }

    if (src->desc().sample_count > 1)
        PerfFineBegin(depth ? "re: depth resolve (MS)" : "re: colour resolve (MS)");
    else if (uint64_t(src->desc().width) * src->desc().height >= 2000000u)
        PerfFineBegin(depth ? "re: depth resolve copy (full size)" : "re: colour resolve copy (full size)");
    else
        PerfFineBegin(depth ? "re: depth resolve copy (smaller)" : "re: colour resolve copy (smaller)");
    // Resolve swap (above): a stale source either already is in this destination or gets its contents back first.
    const bool swappable = !depth && SwapEligible(source, src, dest, dst, srcRect, destX, destY, destLevel, destSlice);
    bool done = false;
    if (Core::SwapGroup *sg = depth ? nullptr : StaleGroupOf(source))
    {
        if (swappable && sg->dest == dest && sg->destTex == dst)
        {
            done = true;  // nothing drew into the buffer since it went to this destination
            ++g.swapStats.skips;
        }
        else
        {
            RestoreGroup(*sg);
        }
    }
    if (done)
    {
    }
    else if (swappable)
    {
        // The destination's texture goes to the buffer group (settle whoever depends on it first), the rendered
        // texture to the destination.
        SettleDependents(dest, true);
        dst = Ptr<rhi::Texture>(dest->texture.raw);
        rhi::Texture *rendered = src;
        {
            Core::SwapGroup &prev = g.swapGroups[GroupKey(source)];
            if (SwapMode() == 2 && prev.quadSinceSwap)
                VerifyQuadCoverage(rendered);
            prev.quadSinceSwap = false;
        }
        SetGroupTexture(source, dst);
        GiveTexture(dest, rendered);
        Core::SwapGroup &sg = g.swapGroups[GroupKey(source)];
        sg.pb = source;
        sg.dest = dest;
        sg.destTex = rendered;
        if (!sg.stale)
        {
            sg.stale = true;
            ++g.staleGroups;
        }
        ++g.swapStats.swaps;
        src = dst;
        dst = rendered;
    }
    else if (src->format() != dst->format())
    {
        SK8_STUB_MSG("re_pc: resolve between different host formats (needs a conversion pass)");
    }
    else if (src->desc().sample_count > 1)
    {
        if (srcRect != nullptr && (srcRect->x1 != 0 || srcRect->y1 != 0 || destX != 0 || destY != 0))
            SK8_STUB_MSG("re_pc: partial multisample resolve (whole surface resolved)");
        SettleDependents(dest, dst->desc().mip_levels == 1 && dst->desc().kind == rhi::TextureKind::k2D);
        dst = Ptr<rhi::Texture>(dest->texture.raw);
        if (depth && LazyDepthResolve(dest, src))
        {
            // Skipped: only the byte aliases read this depth texture, converted from the source itself below.
        }
        else
        {
            g.cmd->Transition(src, rhi::ResourceState::kResolveSource);
            g.cmd->Transition(dst, rhi::ResourceState::kResolveDest);
            g.cmd->ResolveTexture(dst, src, depth ? rhi::ResolveMode::kSampleZero : rhi::ResolveMode::kAverage);
        }
    }
    else
    {
        rhi::Rect r;
        const rhi::Rect *pr = nullptr;
        if (srcRect != nullptr)
        {
            r = rhi::Rect{srcRect->x1, srcRect->y1, srcRect->x2, srcRect->y2};
            pr = &r;
        }
        const bool whole = destX == 0 && destY == 0 && destLevel == 0 && destSlice == 0 && dst->desc().mip_levels == 1 &&
                           dst->desc().kind == rhi::TextureKind::k2D && src->width() == dst->width() && src->height() == dst->height() &&
                           (pr == nullptr || (pr->left == 0 && pr->top == 0 && uint32_t(pr->right) == src->width() &&
                                              uint32_t(pr->bottom) == src->height()));
        SettleDependents(dest, whole);
        dst = Ptr<rhi::Texture>(dest->texture.raw);
        g.cmd->Transition(src, rhi::ResourceState::kCopySource);
        g.cmd->Transition(dst, rhi::ResourceState::kCopyDest);
        g.cmd->CopyTextureRegion(dst, destLevel, destSlice, destX, destY, src, 0, 0, pr);
    }
    g.cmd->Transition(dst, rhi::ResourceState::kShaderResource);
    if (depth)
        ConvertDepthBytesAfterResolve(dest, src->desc().sample_count > 1 ? src : nullptr);
    else
    {
        ReadbackAfterResolve(dest, dst, destSlice);
        DumpTraceTexture(dst, "resolve");
    }

    PerfFineBegin("re: resolve clears");
    // Copy first, clear second (design 4.2).
    rhi::RenderTarget rt;
    rt.texture = src;
    if ((flags & kResolveClearTarget) != 0 && !depth && clearColor4 != nullptr)
    {
        if (Core::SwapGroup *sg = StaleGroupOf(source))
            GroupOverwritten(*sg, false);  // cleared whole: its contents are the clear colour now
        src = PixelBufferTexture(source);
        rt.texture = src;
        if (DeferClears() && src->desc().sample_count > 1)
        {
            Core::DeferredClear &dc = g.deferredClears[source];
            dc.colour = true;
            std::memcpy(dc.c, clearColor4, sizeof(dc.c));
            ++g.swapStats.clearsDeferred;
        }
        else
        {
            g.cmd->Transition(src, rhi::ResourceState::kRenderTarget);
            g.cmd->ClearRenderTarget(rt, clearColor4);
        }
    }
    if ((flags & kResolveClearDepth) != 0)
    {
        Rw4PixelBuffer *dpb = depth ? source : g.depthTarget;
        rhi::Texture *dt = depth ? src : PixelBufferTexture(g.depthTarget);
        if (dt != nullptr && dpb != nullptr && DeferClears() && dt->desc().sample_count > 1)
        {
            Core::DeferredClear &dc = g.deferredClears[dpb];
            dc.depth = true;
            dc.z = clearZ;
            dc.s = static_cast<uint8_t>(clearStencil);
            ++g.swapStats.clearsDeferred;
        }
        else if (dt != nullptr)
        {
            ++g.depthSerial;  // a lazily skipped depth resolve's source changes
            rhi::RenderTarget drt;
            drt.texture = dt;
            g.cmd->Transition(dt, rhi::ResourceState::kDepthWrite);
            g.cmd->ClearDepthStencil(drt, rhi::kClearDepth | rhi::kClearStencil, clearZ, static_cast<uint8_t>(clearStencil));
        }
    }
    g.targetsDirty = true;
    PerfFineEnd();
    return true;
}

void BeginEvent(const char *name)
{
    if (g.cmd != nullptr)
        g.cmd->BeginEvent(name);
}

void EndEvent()
{
    if (g.cmd != nullptr)
        g.cmd->EndEvent();
}

} // namespace re_pc
