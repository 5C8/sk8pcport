#pragma once

// sk8rhi: the rendering hardware interface of the Skate 1 PC port
// (docs/design_render_pc.md section 6). The renderengine PC target
// (renderengine::Device and the resource classes) draws through this; one
// implementation per graphics API (src/d3d12, src/vulkan).
//
// Forked from rexglue-skate3 include/rex/graphics/native_rhi.h
//   Copyright (c) 2026, Tom Clay. Portions derived from the Xenia project,
//   Copyright (c) 2022, Ben Vanik and Xenia project contributors.
//   BSD 3-Clause, see THIRD_PARTY/rexglue-skate3-LICENSE.txt.
// Kept from it: opaque handles, D3D12-style resource states, latched command
// state, deferred destruction against the submission counter, the thread
// contract, the 256-byte row pitch / offset alignment, GetSupportedSampleCount.
// New here: the device owns its queue, swap chain and frame loop (nrhi sat on
// an emulator command processor), the full format / blend / depth-stencil /
// topology / vertex-input set, dynamic sampler tables, prebuilt shaders only,
// resolve and region copies, tracked resource states, transient frame ring.
//
// The semantics mirror the D3D12 model: explicit resource states, a binding
// model of root constant buffers + texture tables + sampler tables. The D3D12
// back end is a thin passthrough; the Vulkan back end owns all translation
// (render-pass scoping, descriptor sets, layout transitions, the y flip).
//
// Threading contract (design 6.4):
//  - Device::CreateBuffer / CreateTexture / Map / Unmap / InvalidateForRead /
//    DestroyDeferred are thread-safe (loader threads and jobs create and fill
//    resources).
//  - Everything else on Device, every SwapChain method and every Cmd method is
//    owner-thread-only. The owner is the thread that last called
//    Device::AcquireThreadOwnership (asserted in debug builds).
//  - One Cmd per device. It is valid between BeginFrame and EndFrame. The
//    game's render thread records directly into it; there is no second
//    command buffer.
//
// Alignment contract: buffer-bind offsets (SetConstantBuffer) must be
// kBufferOffsetAlignment-aligned, copy row pitches kRowPitchAlignment-aligned
// and copy source offsets kTextureDataAlignment-aligned. Upload memory is
// write-combined: never read it back; read-back memory must be read through
// InvalidateForRead.

#include <cstddef>
#include <cstdint>

#include "rhi_format.h"

namespace rhi {

inline constexpr uint32_t kRowPitchAlignment = 256;
inline constexpr uint32_t kBufferOffsetAlignment = 256;
inline constexpr uint32_t kTextureDataAlignment = 512;

inline constexpr uint32_t kMaxRenderTargets = 4;
inline constexpr uint32_t kMaxVertexStreams = 16;
inline constexpr uint32_t kMaxInputElements = 16;
inline constexpr uint32_t kMaxBindingParams = 12;
// Entries of one texture or sampler table (26 pixel samplers on the 360).
inline constexpr uint32_t kMaxTableSize = 32;

enum class Backend : uint32_t {
  kD3D12,
  kVulkan,
};

// D3D12-style resource states; the Vulkan back end maps each to a
// (stage mask, access mask, image layout) triple. The current state of every
// texture is tracked by the RHI (owner thread): Cmd::Transition names only
// the new state.
enum class ResourceState : uint32_t {
  kCommon = 0,
  kRenderTarget,
  kDepthWrite,
  kDepthRead,       // depth test without write, also readable as a texture
  kShaderResource,  // sampled by vertex or pixel shaders
  kCopySource,
  kCopyDest,
  kResolveSource,
  kResolveDest,
  kPresent,         // swap-chain images between Present and the next use
};

enum class HeapKind : uint32_t {
  kDefault = 0,
  kUpload,
  kReadback,
};

enum class TextureKind : uint32_t {
  k2D = 0,
  kCube,
  k3D,
};

// Usage flags beyond "sampled + upload destination" (always granted).
enum TextureUsage : uint32_t {
  kTextureUsageNone = 0,
  kTextureUsageRenderTarget = 1u << 0,
  kTextureUsageDepthStencil = 1u << 1,
  kTextureUsageCopySource = 1u << 2,  // read-back or region-copy source
  // Views may use another format of the same family (the _SRGB twin of the
  // texture's format). Depth formats are always castable to their read views.
  kTextureUsageFormatCast = 1u << 3,
};

enum class ViewDimension : uint32_t {
  k2D = 0,
  k2DMS,
  kCube,
  k3D,
};

// Which plane a view of a depth / stencil texture reads.
enum class ViewAspect : uint32_t {
  kDefault = 0,  // colour, or depth for depth formats
  kStencil,
};

// Per-channel view swizzle (the Xenos swizzle of design 2.2).
enum class Swizzle : uint8_t {
  kX = 0,
  kY,
  kZ,
  kW,
  kZero,
  kOne,
};

// The state enums below have the numeric values of the Xbox D3D9 enums the
// renderengine state objects store (design 2.4), so the PC target can pass
// them through after a range check.

// D3DCMPFUNC
enum class CompareFunc : uint32_t {
  kNever = 0,
  kLess,
  kEqual,
  kLessEqual,
  kGreater,
  kNotEqual,
  kGreaterEqual,
  kAlways,
};

// D3DSTENCILOP
enum class StencilOp : uint32_t {
  kKeep = 0,
  kZero,
  kReplace,
  kIncrSat,
  kDecrSat,
  kInvert,
  kIncr,
  kDecr,
};

enum class CullMode : uint32_t {
  kNone = 0,
  kFront,
  kBack,
};

enum class FillMode : uint32_t {
  kSolid = 0,
  kWireframe,
  kPoint,  // Vulkan only; D3D12 draws wireframe
};

// D3DBLEND (2 and 3 are holes in the Xbox enum)
enum class BlendFactor : uint32_t {
  kZero = 0,
  kOne = 1,
  kSrcColor = 4,
  kInvSrcColor = 5,
  kSrcAlpha = 6,
  kInvSrcAlpha = 7,
  kDestColor = 8,
  kInvDestColor = 9,
  kDestAlpha = 10,
  kInvDestAlpha = 11,
  kBlendFactor = 12,
  kInvBlendFactor = 13,
  kConstantAlpha = 14,
  kInvConstantAlpha = 15,
  kSrcAlphaSat = 16,
};

// D3DBLENDOP
enum class BlendOp : uint32_t {
  kAdd = 0,
  kSubtract,
  kMin,
  kMax,
  kRevSubtract,
};

enum class PrimitiveTopology : uint32_t {
  kPointList = 0,
  kLineList,
  kLineStrip,
  kTriangleList,
  kTriangleStrip,
};

// What a pipeline is created for; the exact topology is dynamic within it.
enum class TopologyClass : uint32_t {
  kPoint = 0,
  kLine,
  kTriangle,
};

inline TopologyClass TopologyClassOf(PrimitiveTopology topology) {
  switch (topology) {
    case PrimitiveTopology::kPointList:
      return TopologyClass::kPoint;
    case PrimitiveTopology::kLineList:
    case PrimitiveTopology::kLineStrip:
      return TopologyClass::kLine;
    default:
      return TopologyClass::kTriangle;
  }
}

enum class IndexFormat : uint32_t {
  kUint16 = 0,
  kUint32,
};

// Strip restart index of a pipeline (design 2.4: only the all-ones values).
enum class StripCut : uint32_t {
  kNone = 0,
  k0xFFFF,
  k0xFFFFFFFF,
};

enum class Filter : uint32_t {
  kPoint = 0,
  kLinear,
};

enum class MipFilter : uint32_t {
  kNone = 0,  // mip 0 only
  kPoint,
  kLinear,
};

enum class AddressMode : uint32_t {
  kWrap = 0,
  kMirror,
  kClamp,
  kMirrorOnce,
  kBorder,
};

enum class BorderColor : uint32_t {
  kTransparentBlack = 0,
  kOpaqueBlack,
  kOpaqueWhite,
};

enum class ShaderStage : uint32_t {
  kVertex = 0,
  kPixel,
};

// Shader visibility of a binding parameter.
enum class Visibility : uint32_t {
  kAll = 0,
  kVertex,
  kPixel,
};

enum class ResolveMode : uint32_t {
  kAverage = 0,  // colour
  kMin,          // depth
  kMax,          // depth
  kSampleZero,   // depth; D3D12 has no such mode and uses kMin
};

enum ClearFlags : uint32_t {
  kClearDepth = 1u << 0,
  kClearStencil = 1u << 1,
};

enum class LogLevel : uint32_t {
  kInfo = 0,
  kWarning,
  kError,
};

// ---------------------------------------------------------------------------
// Opaque handles. Created and destroyed only through Device; destruction is
// always deferred against the submission timeline.
// ---------------------------------------------------------------------------

class Buffer {
 public:
  virtual uint64_t size() const = 0;

 protected:
  virtual ~Buffer() = default;
};

struct TextureDesc;

class Texture {
 public:
  virtual const TextureDesc& desc() const = 0;
  uint32_t width() const;
  uint32_t height() const;
  Format format() const;
  // Tracked state (owner thread).
  virtual ResourceState state() const = 0;

 protected:
  virtual ~Texture() = default;
};

class TextureView {
 protected:
  virtual ~TextureView() = default;
};

class Sampler {
 protected:
  virtual ~Sampler() = default;
};

class BindingLayout {
 protected:
  virtual ~BindingLayout() = default;
};

class Shader {
 protected:
  virtual ~Shader() = default;
};

class Pipeline {
 protected:
  virtual ~Pipeline() = default;
};

// ---------------------------------------------------------------------------
// Descriptors.
// ---------------------------------------------------------------------------

struct BufferDesc {
  uint64_t size = 0;
  HeapKind heap = HeapKind::kDefault;
};

struct TextureDesc {
  TextureKind kind = TextureKind::k2D;
  uint32_t width = 1;
  uint32_t height = 1;
  uint32_t depth = 1;       // k3D only
  uint32_t mip_levels = 1;
  uint32_t sample_count = 1;
  Format format = Format::kUnknown;
  uint32_t usage = kTextureUsageNone;  // TextureUsage bits
  ResourceState initial_state = ResourceState::kCopyDest;
  // Optimized clear value for render / depth targets (D3D12 fast clears).
  float clear_color[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float clear_depth = 1.0f;
  uint8_t clear_stencil = 0;
};

inline uint32_t Texture::width() const { return desc().width; }
inline uint32_t Texture::height() const { return desc().height; }
inline Format Texture::format() const { return desc().format; }

struct TextureViewDesc {
  ViewDimension dimension = ViewDimension::k2D;
  // kUnknown = the texture's own format (depth formats get their read
  // format). Another format needs kTextureUsageFormatCast.
  Format format = Format::kUnknown;
  ViewAspect aspect = ViewAspect::kDefault;
  uint32_t base_mip = 0;
  uint32_t mip_levels = ~0u;  // ~0u = all remaining
  Swizzle swizzle[4] = {Swizzle::kX, Swizzle::kY, Swizzle::kZ, Swizzle::kW};
};

struct SamplerDesc {
  Filter min_filter = Filter::kLinear;
  Filter mag_filter = Filter::kLinear;
  MipFilter mip_filter = MipFilter::kLinear;
  uint32_t max_anisotropy = 1;  // > 1 = anisotropic filtering
  AddressMode address_u = AddressMode::kClamp;
  AddressMode address_v = AddressMode::kClamp;
  AddressMode address_w = AddressMode::kClamp;
  BorderColor border = BorderColor::kTransparentBlack;
  float mip_lod_bias = 0.0f;
  float min_lod = 0.0f;
  float max_lod = 1000.0f;
};

enum class BindingParamKind : uint32_t {
  // Constant buffer bound by (buffer, offset): a D3D12 root CBV, a Vulkan
  // dynamic uniform buffer. The "register file" blocks of design 5.3.
  kConstantBuffer = 0,
  // Table of 1..kMaxTableSize sampled textures at consecutive t registers,
  // filled slot by slot with Cmd::SetTexture.
  kTextureTable,
  // Table of 1..kMaxTableSize samplers at consecutive s registers, filled
  // with Cmd::SetSampler.
  kSamplerTable,
};

struct BindingParamDesc {
  BindingParamKind kind = BindingParamKind::kTextureTable;
  uint32_t shader_register = 0;  // b / t / s register of the first entry
  uint32_t count = 1;            // table entries
  Visibility visibility = Visibility::kAll;
  // kConstantBuffer: the size the shader may read (Vulkan descriptor range).
  uint32_t size_bytes = 4096;
  // Vulkan placement: descriptor set and the binding of the first entry;
  // table entry i is binding vk_binding + i (one descriptor each, the form
  // dxc -fvk-bind-register produces). Parameters sharing a set form one set
  // layout.
  uint32_t vk_set = 0;
  uint32_t vk_binding = 0;
};

struct BindingLayoutDesc {
  BindingParamDesc params[kMaxBindingParams] = {};
  uint32_t param_count = 0;
};

// Prebuilt shader code. No compiler runs at run time (design 6.3): the D3D12
// back end takes the DXIL (or DXBC) container, the Vulkan back end the SPIR-V.
struct ShaderDesc {
  ShaderStage stage = ShaderStage::kVertex;
  const char* name = nullptr;  // debug identity
  const void* dxil = nullptr;
  size_t dxil_size = 0;
  const void* spirv = nullptr;
  size_t spirv_size = 0;
  const char* entry_point = "main";  // Vulkan
};

struct InputElementDesc {
  // D3D12 semantic binding.
  const char* semantic_name = nullptr;
  uint32_t semantic_index = 0;
  // Vulkan input location: the element's declaration order in the VS input
  // struct (dxc assigns locations in that order).
  uint32_t location = 0;
  Format format = Format::kUnknown;
  uint32_t stream = 0;
  uint32_t byte_offset = 0;
  bool per_instance = false;
};

struct BlendTargetDesc {
  bool enable = false;
  BlendFactor src = BlendFactor::kOne;
  BlendFactor dst = BlendFactor::kZero;
  BlendOp op = BlendOp::kAdd;
  BlendFactor src_alpha = BlendFactor::kOne;
  BlendFactor dst_alpha = BlendFactor::kZero;
  BlendOp op_alpha = BlendOp::kAdd;
  uint8_t write_mask = 0xF;  // RGBA bits 0..3
};

struct BlendStateDesc {
  BlendTargetDesc targets[kMaxRenderTargets];
  bool alpha_to_coverage = false;
};

struct StencilFaceDesc {
  StencilOp fail = StencilOp::kKeep;
  StencilOp depth_fail = StencilOp::kKeep;
  StencilOp pass = StencilOp::kKeep;
  CompareFunc func = CompareFunc::kAlways;
};

struct DepthStencilStateDesc {
  bool depth_test = false;
  bool depth_write = false;
  CompareFunc depth_func = CompareFunc::kLessEqual;
  bool stencil_enable = false;
  uint8_t stencil_read_mask = 0xFF;
  uint8_t stencil_write_mask = 0xFF;
  StencilFaceDesc front;
  StencilFaceDesc back;
};

struct RasterStateDesc {
  FillMode fill = FillMode::kSolid;
  CullMode cull = CullMode::kNone;
  bool front_ccw = false;
  bool depth_clip = true;
  int32_t depth_bias = 0;  // in units of the depth format's minimum step
  float slope_scaled_depth_bias = 0.0f;
  float depth_bias_clamp = 0.0f;
};

struct GraphicsPipelineDesc {
  BindingLayout* layout = nullptr;
  Shader* vs = nullptr;
  Shader* ps = nullptr;
  const InputElementDesc* input_elements = nullptr;  // nullptr = SV_VertexID
  uint32_t input_element_count = 0;
  // Stride per vertex stream the elements use (Vulkan binding descriptions;
  // D3D12 takes the stride at SetVertexBuffer).
  uint32_t stream_strides[kMaxVertexStreams] = {};
  BlendStateDesc blend;
  DepthStencilStateDesc depth_stencil;
  RasterStateDesc raster;
  TopologyClass topology = TopologyClass::kTriangle;
  StripCut strip_cut = StripCut::kNone;
  uint32_t rt_count = 0;
  Format rt_formats[kMaxRenderTargets] = {};
  Format depth_format = Format::kUnknown;  // kUnknown = no depth target
  uint32_t sample_count = 1;
  uint32_t sample_mask = ~0u;
  const char* name = nullptr;  // debug identity
};

struct Viewport {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
  float min_depth = 0.0f;
  float max_depth = 1.0f;
};

struct Rect {
  int32_t left = 0;
  int32_t top = 0;
  int32_t right = 0;
  int32_t bottom = 0;
};

// One attachment: a mip of a slice (cube face / 3D slice is not supported
// for 3D textures) of a texture.
struct RenderTarget {
  Texture* texture = nullptr;
  uint32_t mip = 0;
  uint32_t slice = 0;
};

// Memory from the frame ring (Cmd::AllocTransient): valid for binding until
// the next Submit / EndFrame. cpu is write-only.
struct TransientAlloc {
  Buffer* buffer = nullptr;
  uint64_t offset = 0;
  void* cpu = nullptr;
  uint32_t size = 0;
};

// ---------------------------------------------------------------------------
// Command recording: the device's command list for the frame being recorded.
// State latches like a D3D12 command list. SetBindingLayout resets every
// binding of the layout to the defaults (zero constants, null textures,
// default sampler); after Device::Submit all latched state is gone and must
// be set again.
// ---------------------------------------------------------------------------

// Timestamps one frame may write (Cmd::WriteTimestamp).
constexpr uint32_t kMaxFrameTimestamps = 256;

class Cmd {
 public:
  virtual void SetBindingLayout(BindingLayout* layout) = 0;
  virtual void SetPipeline(Pipeline* pipeline) = 0;

  // kConstantBuffer param. offset must be kBufferOffsetAlignment-aligned.
  virtual void SetConstantBuffer(uint32_t param, Buffer* buffer,
                                 uint64_t offset) = 0;
  // Copies `size` bytes into the frame ring and binds them: the per-draw
  // upload of one register block.
  TransientAlloc SetConstants(uint32_t param, const void* data, uint32_t size);

  // Table slots. They latch; the table is committed at the next draw.
  // nullptr restores the default (null texture / default sampler).
  virtual void SetTexture(uint32_t param, uint32_t slot, TextureView* view) = 0;
  virtual void SetSampler(uint32_t param, uint32_t slot, Sampler* sampler) = 0;

  // Up to kMaxRenderTargets colour targets and one depth target; either may
  // be absent. All attachments must have the same size and sample count.
  virtual void SetRenderTargets(uint32_t color_count, const RenderTarget* colors,
                                const RenderTarget* depth) = 0;
  void SetRenderTargets(Texture* color, Texture* depth);
  // rect == nullptr clears the whole surface. The texture must be in
  // kRenderTarget / kDepthWrite.
  virtual void ClearRenderTarget(const RenderTarget& target, const float color4[4],
                                 const Rect* rect = nullptr) = 0;
  virtual void ClearDepthStencil(const RenderTarget& target, uint32_t clear_flags,
                                 float depth, uint8_t stencil,
                                 const Rect* rect = nullptr) = 0;

  virtual void SetViewport(const Viewport& viewport) = 0;
  virtual void SetScissor(const Rect& rect) = 0;
  virtual void SetStencilRef(uint32_t ref) = 0;
  virtual void SetBlendFactor(const float rgba[4]) = 0;

  virtual void SetVertexBuffer(uint32_t stream, Buffer* buffer, uint64_t offset,
                               uint32_t size_bytes, uint32_t stride) = 0;
  virtual void SetIndexBuffer(Buffer* buffer, uint64_t offset, uint32_t size_bytes,
                              IndexFormat format) = 0;
  virtual void SetPrimitiveTopology(PrimitiveTopology topology) = 0;

  virtual void Draw(uint32_t vertex_count, uint32_t start_vertex,
                    uint32_t instance_count = 1, uint32_t start_instance = 0) = 0;
  virtual void DrawIndexed(uint32_t index_count, uint32_t start_index,
                           int32_t base_vertex, uint32_t instance_count = 1,
                           uint32_t start_instance = 0) = 0;

  // Copies. row_pitch must be kRowPitchAlignment-aligned, src_offset
  // kTextureDataAlignment-aligned. width/height are the footprint in texels
  // (block-aligned for BC formats); depth is 1 except for k3D uploads.
  // array_slice selects the cube face. Textures must be in kCopyDest /
  // kCopySource.
  virtual void CopyBufferToTexture(Texture* dst, uint32_t mip, uint32_t array_slice,
                                   Buffer* src, uint64_t src_offset,
                                   uint32_t row_pitch, uint32_t width,
                                   uint32_t height, uint32_t depth) = 0;
  virtual void CopyTextureToBuffer(Buffer* dst, uint64_t dst_offset,
                                   uint32_t row_pitch, Texture* src, uint32_t mip,
                                   uint32_t array_slice, uint32_t width,
                                   uint32_t height) = 0;
  // Buffer to buffer (static vertex / index data from an upload buffer or
  // the frame ring into a kDefault buffer).
  virtual void CopyBuffer(Buffer* dst, uint64_t dst_offset, Buffer* src,
                          uint64_t src_offset, uint64_t size) = 0;
  // Same-format, same-sample-count region copy. src_rect == nullptr = the
  // whole mip. dst in kCopyDest, src in kCopySource.
  virtual void CopyTextureRegion(Texture* dst, uint32_t dst_mip, uint32_t dst_slice,
                                 uint32_t dst_x, uint32_t dst_y, Texture* src,
                                 uint32_t src_mip, uint32_t src_slice,
                                 const Rect* src_rect = nullptr) = 0;
  // Multisample resolve of mip 0. dst in kResolveDest, src in kResolveSource.
  // Colour: kAverage. Depth: kMin / kMax / kSampleZero.
  virtual void ResolveTexture(Texture* dst, Texture* src,
                              ResolveMode mode = ResolveMode::kAverage) = 0;

  // Queues a transition of the whole texture from its tracked state. Queued
  // transitions are submitted before the next command that needs them;
  // FlushBarriers forces it (and, on Vulkan, ends any open render pass).
  virtual void Transition(Texture* texture, ResourceState after) = 0;
  virtual void FlushBarriers() = 0;

  // Frame ring: `size` bytes of write-only memory bindable as constant,
  // vertex or index data, or usable as a copy source, until the next Submit.
  // alignment is a power of two.
  virtual TransientAlloc AllocTransient(uint32_t size, uint32_t alignment) = 0;
  // Increments whenever earlier TransientAllocs became invalid.
  virtual uint32_t transient_epoch() const = 0;

  // GPU debug markers (PIX / RenderDoc).
  virtual void BeginEvent(const char* name) = 0;
  virtual void EndEvent() = 0;
  virtual void SetMarker(const char* name) = 0;

  // GPU timestamp `index` (< kMaxFrameTimestamps) of the frame being recorded
  // (profiling: Device::ReadFrameTimestamps). False when unsupported.
  virtual bool WriteTimestamp(uint32_t /*index*/) { return false; }

 protected:
  virtual ~Cmd() = default;
};

// ---------------------------------------------------------------------------
// Swap chain: owned by the RHI (design 6.3).
// ---------------------------------------------------------------------------

struct NativeWindow;

// Makes the Vulkan surface of a window: `vk_instance` is the VkInstance, the
// surface (a VkSurfaceKHR, a 64-bit handle in every process) goes to
// *vk_surface. Returns false on failure. Used by the Vulkan back end for any
// window kind when set (NativeWindow::create_vk_surface); the window owner
// supplies it for windows the RHI cannot handle itself, e.g. an SDL3 window:
//   SDL_Vulkan_CreateSurface(sdl_window, VkInstance(vk_instance), nullptr,
//                            reinterpret_cast<VkSurfaceKHR*>(vk_surface))
// The instance extensions such a surface needs are enabled when the loader
// has them (every surface extension the loader offers is enabled on
// non-Windows hosts) and can be added with DeviceDesc::vk_instance_extensions.
typedef bool (*CreateVkSurfaceFn)(void* vk_instance, const NativeWindow& window,
                                  uint64_t* vk_surface);

// A platform window, as the window layer (rhi_window.h) or any other owner
// hands it over.
struct NativeWindow {
  enum class Kind : uint32_t {
    kWin32 = 0,  // handle = HWND, display = HINSTANCE
    kXcb,        // reserved
    kWayland,    // reserved
    kAndroid,    // reserved: handle = ANativeWindow*
    // handle = SDL_Window* (created with SDL_WINDOW_VULKAN). Vulkan only. The
    // back end calls SDL_Vulkan_CreateSurface itself when sk8rhi was built
    // with SDL3 (CMake: an SDL3::SDL3-static or SDL3::SDL3 target exists at
    // the end of configure; SK8RHI_SDL3=1); otherwise set create_vk_surface.
    kSdl3,
  };
  Kind kind = Kind::kWin32;
  void* handle = nullptr;
  void* display = nullptr;
  // Vulkan: when set, the surface comes from this callback (any kind).
  CreateVkSurfaceFn create_vk_surface = nullptr;
  void* user = nullptr;  // for create_vk_surface
};

struct SwapChainDesc {
  NativeWindow window;
  uint32_t width = 0;
  uint32_t height = 0;
  Format format = Format::kR8G8B8A8_UNORM;
  uint32_t buffer_count = 2;
};

class SwapChain {
 public:
  virtual uint32_t width() const = 0;
  virtual uint32_t height() const = 0;
  virtual Format format() const = 0;
  // Waits for the GPU, then recreates the buffers. Back-buffer textures
  // obtained earlier are invalid afterwards.
  virtual bool Resize(uint32_t width, uint32_t height) = 0;
  // The image to render this frame, in kPresent. Call once per frame, after
  // BeginFrame; transition it back to kPresent before EndFrame. nullptr when
  // the surface is unavailable (minimized).
  virtual Texture* AcquireBackBuffer() = 0;
  // After EndFrame. sync_interval 0 = no vertical sync (tearing where the
  // system allows it), 1..4 = wait that many vertical blanks.
  virtual bool Present(uint32_t sync_interval) = 0;

 protected:
  virtual ~SwapChain() = default;
};

// ---------------------------------------------------------------------------
// Device.
// ---------------------------------------------------------------------------

typedef void (*LogFn)(LogLevel level, const char* message, void* user);

struct DeviceDesc {
  Backend backend = Backend::kD3D12;
  // API validation (D3D12 debug layer / Vulkan validation layers when
  // installed). Validation errors are logged and counted
  // (Device::ValidationErrorCount).
  bool debug = false;
  bool gpu_validation = false;
  // D3D12 DRED (auto-breadcrumbs + page-fault history) for diagnosing device
  // removals. Off by default: the runtime's records grow without bound under
  // steady rendering (measured on a 2080 Ti: ~5.5 MB/min of 132-byte breadcrumb
  // blocks from ResourceBarrier, ~0.25 MB/min of 24-byte page-fault records),
  // which exhausts a 32-bit address space in hours.
  bool dred = false;
  LogFn log = nullptr;  // nullptr = stderr
  void* log_user = nullptr;
  // Frame-ring page size. A page is recycled when the submission that used
  // it completed.
  uint32_t transient_page_size = 4u << 20;
  // Frames the CPU may run ahead of the GPU (MaxFramesToBuffer).
  uint32_t max_frames_in_flight = 2;
  // File of the persistent pipeline cache (D3D12 pipeline library / VkPipelineCache data): read at
  // creation, written when pipelines were added (a few seconds after the last one, and at destruction).
  // nullptr / "" = none. A file from another driver, device or back end is ignored and replaced.
  const char* pipeline_cache_path = nullptr;
  // Vulkan: instance extensions to enable besides the back end's own (e.g. the
  // list SDL_Vulkan_GetInstanceExtensions returns). Names the loader does not
  // offer are skipped with a warning.
  const char* const* vk_instance_extensions = nullptr;
  uint32_t vk_instance_extension_count = 0;
};

class Device {
 public:
  virtual Backend backend() const = 0;
  virtual const char* adapter_name() const = 0;

  // --- thread-safe ---
  virtual Buffer* CreateBuffer(const BufferDesc& desc) = 0;
  virtual Texture* CreateTexture(const TextureDesc& desc) = 0;
  // Persistent mapping is allowed (and the norm). Upload memory is
  // write-combined: write-only, no reads.
  virtual void* Map(Buffer* buffer) = 0;
  virtual void Unmap(Buffer* buffer) = 0;
  // Make GPU writes visible before reading mapped read-back memory
  // (no-op on D3D12, cache invalidate on non-coherent Vulkan memory).
  virtual void InvalidateForRead(Buffer* buffer, uint64_t offset, uint64_t size) = 0;

  // Deferred destruction: the object dies when the submission being recorded
  // completes. Views and table entries referencing a destroyed object are
  // retired by the back end. nullptr is allowed.
  virtual void DestroyDeferred(Buffer* buffer) = 0;
  virtual void DestroyDeferred(Texture* texture) = 0;
  virtual void DestroyDeferred(TextureView* view) = 0;
  virtual void DestroyDeferred(Pipeline* pipeline) = 0;
  virtual void DestroyDeferred(Shader* shader) = 0;
  virtual void DestroyDeferred(BindingLayout* layout) = 0;

  // --- owner thread only ---
  // The calling thread becomes the owner (D3DDevice::AcquireThreadOwnership).
  virtual void AcquireThreadOwnership() = 0;

  virtual TextureView* CreateTextureView(Texture* texture,
                                         const TextureViewDesc& desc) = 0;
  // Samplers are cached by content and live as long as the device.
  virtual Sampler* CreateSampler(const SamplerDesc& desc) = 0;
  virtual BindingLayout* CreateBindingLayout(const BindingLayoutDesc& desc) = 0;
  virtual Shader* CreateShader(const ShaderDesc& desc) = 0;
  // nullptr on failure (details logged).
  virtual Pipeline* CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) = 0;

  // Largest supported sample count <= desired for a render-target format.
  virtual uint32_t GetSupportedSampleCount(Format format, uint32_t desired) = 0;

  virtual SwapChain* CreateSwapChain(const SwapChainDesc& desc) = 0;
  // Waits for the GPU.
  virtual void DestroySwapChain(SwapChain* swap_chain) = 0;

  // Frame loop. BeginFrame releases what the GPU finished with and returns
  // the command recorder. Submit sends what was recorded so far and keeps
  // recording (all latched Cmd state is lost). EndFrame submits and ends the
  // frame; it blocks while more than max_frames_in_flight frames are queued.
  // Both return the index of the submission they made.
  virtual Cmd* BeginFrame() = 0;
  virtual uint64_t Submit() = 0;
  virtual uint64_t EndFrame() = 0;

  // The monotonic submission counters: the basis of all lifetime and
  // read-back gating (and of the renderengine fences).
  virtual uint64_t CurrentSubmission() const = 0;
  virtual uint64_t CompletedSubmission() const = 0;
  virtual void WaitForSubmission(uint64_t submission) = 0;
  // Waits for everything submitted so far.
  virtual void WaitIdle() = 0;

  virtual void SetDebugName(Texture* texture, const char* name) = 0;
  virtual void SetDebugName(Buffer* buffer, const char* name) = 0;

  // Validation errors reported by the API since device creation (always 0
  // without DeviceDesc::debug).
  virtual uint32_t ValidationErrorCount() = 0;

  // Back-end-native handles for interop: the texture's ID3D12Resource* /
  // VkImage, the device's ID3D12CommandQueue* / VkQueue.
  virtual void* NativeTextureHandle(Texture* /*texture*/) const { return nullptr; }
  virtual void* NativeQueueHandle() const { return nullptr; }

  // Profiling timestamps (Cmd::WriteTimestamp). Every EndFrame gets the next
  // serial (FrameTimestampSerial = the last one). ReadFrameTimestamps hands
  // out, oldest first, the timestamps of an ended frame that wrote any once
  // the GPU finished it: returns their count (highest index + 1; unwritten
  // indices are undefined) and the frame's serial; 0 when none is ready.
  virtual uint64_t FrameTimestampSerial() const { return 0; }
  virtual uint32_t ReadFrameTimestamps(uint64_t* /*ticks*/, uint64_t* /*serial*/,
                                       double* /*ticks_per_second*/) {
    return 0;
  }

 protected:
  virtual ~Device() = default;
};

// ---- costly-event counters (frame-time hitch diagnostics) -----------------
// The back ends count the expensive things they do (object creation, GPU
// waits, cache sweeps) by kind: how many and how long. Any thread. Off until
// SetEventsEnabled(true) (one predictable branch per site); the renderengine
// PC hitch logger (RE_PC_HITCH, docs/perf_profile.md) reads the totals at
// each frame start and reports a slow frame's share. kUser* kinds are for
// callers above the RHI (file opens, game work).
enum class Event : uint32_t {
  kPipeline,      // graphics pipeline (PSO) creation
  kShader,        // shader object creation
  kTexture,       // texture resource creation
  kBuffer,        // buffer resource creation
  kTextureView,   // shader view creation
  kViewSweep,     // destroyed views swept from the binding cache
  kBindingEvict,  // shader-visible heap full: binding cache eviction
  kSubmitWait,    // wait for the previous command list before a submit
  kFrameWait,     // frames-in-flight wait at EndFrame
  kTransientPage, // new transient (upload) ring page
  kPresent,       // swap chain Present call
  kGpuWait,       // owner-thread wait for a submission outside EndFrame (read-backs, fences, resize)
  kUser0, kUser1, kUser2, kUser3, kUser4, kUser5, kUser6, kUser7,
  kCount
};
struct EventTotals {
  uint64_t count[uint32_t(Event::kCount)];
  uint64_t ns[uint32_t(Event::kCount)];
};
extern bool g_events_enabled;
void SetEventsEnabled(bool enabled);
inline bool EventsEnabled() { return g_events_enabled; }
uint64_t EventClockNs();
void RecordEvent(Event event, uint64_t ns);
void ReadEvents(EventTotals* out);
// Times its scope as one `event` when the counters are on.
class ScopedEvent {
 public:
  explicit ScopedEvent(Event event)
      : event_(event), start_(g_events_enabled ? EventClockNs() : 0) {}
  ~ScopedEvent() {
    if (start_ != 0) RecordEvent(event_, EventClockNs() - start_);
  }
  ScopedEvent(const ScopedEvent&) = delete;
  ScopedEvent& operator=(const ScopedEvent&) = delete;

 private:
  Event event_;
  uint64_t start_;
};

// nullptr when the back end is not compiled in or no usable adapter exists.
Device* CreateDevice(const DeviceDesc& desc);
// Waits for the GPU and destroys everything still alive.
void DestroyDevice(Device* device);
// Whether a back end was compiled into this library.
bool IsBackendAvailable(Backend backend);

}  // namespace rhi
