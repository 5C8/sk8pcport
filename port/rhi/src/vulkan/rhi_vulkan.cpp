// Vulkan back end of sk8rhi.
//
// Based on rexglue-skate3 src/graphics/vulkan/native_rhi_vulkan.cpp (BSD
// 3-Clause, Copyright (c) 2026 Tom Clay; portions derived from the Xenia
// project, Copyright (c) 2022 Ben Vanik and Xenia project contributors; see
// THIRD_PARTY/rexglue-skate3-LICENSE.txt). Kept from it: the translation
// scheme
//  - explicit resource states -> (stage mask, access mask, image layout),
//    the current layout tracked per texture (first use transitions from
//    UNDEFINED, which discards, as a D3D12 initial state allows);
//  - render targets -> classic render passes + framebuffer caches, begun
//    lazily at the first draw and ended on target changes, copies and
//    barrier flushes, with external dependencies ordering back-to-back
//    passes on the same target;
//  - the binding model -> descriptor sets placed by BindingParamDesc::vk_set /
//    vk_binding, constant blocks as dynamic-offset uniform buffers;
//  - D3D top-left raster space -> negative-height viewport, so geometry,
//    pixel mapping and winding match D3D12 with unchanged shaders.
// nrhi sat on the emulator's Vulkan command processor (device, queue,
// deferred command buffer, presenter). This back end owns instance, device,
// queue, command buffers, submission timeline (a timeline semaphore) and the
// swap chain; memory comes from VMA, function pointers from volk.

#include <rhi/rhi.h>
#include <rhi/rhi_util.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "rhi_vulkan_config.h"
#include "../common/rhi_internal.h"

#ifdef _WIN32
#include <windows.h>
#elif defined(__linux__)
#include <pthread.h>
#endif

#ifndef SK8RHI_SDL3
#define SK8RHI_SDL3 0
#endif
#if SK8RHI_SDL3
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_vulkan.h>
#endif

namespace rhi {
namespace {

// ---- translation tables ----------------------------------------------------

VkFormat ToVkFormat(Format format) {
  switch (format) {
    case Format::kR32G32B32A32_FLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case Format::kR32G32B32A32_UINT: return VK_FORMAT_R32G32B32A32_UINT;
    case Format::kR32G32B32A32_SINT: return VK_FORMAT_R32G32B32A32_SINT;
    case Format::kR32G32B32_FLOAT: return VK_FORMAT_R32G32B32_SFLOAT;
    case Format::kR32G32B32_UINT: return VK_FORMAT_R32G32B32_UINT;
    case Format::kR32G32B32_SINT: return VK_FORMAT_R32G32B32_SINT;
    case Format::kR16G16B16A16_FLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case Format::kR16G16B16A16_UNORM: return VK_FORMAT_R16G16B16A16_UNORM;
    case Format::kR16G16B16A16_UINT: return VK_FORMAT_R16G16B16A16_UINT;
    case Format::kR16G16B16A16_SNORM: return VK_FORMAT_R16G16B16A16_SNORM;
    case Format::kR16G16B16A16_SINT: return VK_FORMAT_R16G16B16A16_SINT;
    case Format::kR32G32_FLOAT: return VK_FORMAT_R32G32_SFLOAT;
    case Format::kR32G32_UINT: return VK_FORMAT_R32G32_UINT;
    case Format::kR32G32_SINT: return VK_FORMAT_R32G32_SINT;
    case Format::kD32_FLOAT_S8X24_UINT: return VK_FORMAT_D32_SFLOAT_S8_UINT;
    case Format::kR10G10B10A2_UNORM: return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
    case Format::kR10G10B10A2_UINT: return VK_FORMAT_A2B10G10R10_UINT_PACK32;
    case Format::kR11G11B10_FLOAT: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
    case Format::kR8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
    case Format::kR8G8B8A8_UNORM_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
    case Format::kR8G8B8A8_UINT: return VK_FORMAT_R8G8B8A8_UINT;
    case Format::kR8G8B8A8_SNORM: return VK_FORMAT_R8G8B8A8_SNORM;
    case Format::kR8G8B8A8_SINT: return VK_FORMAT_R8G8B8A8_SINT;
    case Format::kR16G16_FLOAT: return VK_FORMAT_R16G16_SFLOAT;
    case Format::kR16G16_UNORM: return VK_FORMAT_R16G16_UNORM;
    case Format::kR16G16_UINT: return VK_FORMAT_R16G16_UINT;
    case Format::kR16G16_SNORM: return VK_FORMAT_R16G16_SNORM;
    case Format::kR16G16_SINT: return VK_FORMAT_R16G16_SINT;
    case Format::kD32_FLOAT: return VK_FORMAT_D32_SFLOAT;
    case Format::kR32_FLOAT: return VK_FORMAT_R32_SFLOAT;
    case Format::kR32_UINT: return VK_FORMAT_R32_UINT;
    case Format::kR32_SINT: return VK_FORMAT_R32_SINT;
    case Format::kD24_UNORM_S8_UINT: return VK_FORMAT_D24_UNORM_S8_UINT;
    case Format::kR8G8_UNORM: return VK_FORMAT_R8G8_UNORM;
    case Format::kR8G8_UINT: return VK_FORMAT_R8G8_UINT;
    case Format::kR8G8_SNORM: return VK_FORMAT_R8G8_SNORM;
    case Format::kR8G8_SINT: return VK_FORMAT_R8G8_SINT;
    case Format::kR16_FLOAT: return VK_FORMAT_R16_SFLOAT;
    case Format::kD16_UNORM: return VK_FORMAT_D16_UNORM;
    case Format::kR16_UNORM: return VK_FORMAT_R16_UNORM;
    case Format::kR16_UINT: return VK_FORMAT_R16_UINT;
    case Format::kR16_SNORM: return VK_FORMAT_R16_SNORM;
    case Format::kR16_SINT: return VK_FORMAT_R16_SINT;
    case Format::kR8_UNORM: return VK_FORMAT_R8_UNORM;
    case Format::kR8_UINT: return VK_FORMAT_R8_UINT;
    case Format::kR8_SNORM: return VK_FORMAT_R8_SNORM;
    case Format::kR8_SINT: return VK_FORMAT_R8_SINT;
    case Format::kBC1_UNORM: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case Format::kBC1_UNORM_SRGB: return VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
    case Format::kBC2_UNORM: return VK_FORMAT_BC2_UNORM_BLOCK;
    case Format::kBC2_UNORM_SRGB: return VK_FORMAT_BC2_SRGB_BLOCK;
    case Format::kBC3_UNORM: return VK_FORMAT_BC3_UNORM_BLOCK;
    case Format::kBC3_UNORM_SRGB: return VK_FORMAT_BC3_SRGB_BLOCK;
    case Format::kBC4_UNORM: return VK_FORMAT_BC4_UNORM_BLOCK;
    case Format::kBC4_SNORM: return VK_FORMAT_BC4_SNORM_BLOCK;
    case Format::kBC5_UNORM: return VK_FORMAT_BC5_UNORM_BLOCK;
    case Format::kBC5_SNORM: return VK_FORMAT_BC5_SNORM_BLOCK;
    // DXGI packed 16-bit formats list channels from the least significant
    // bit; Vulkan PACK16 formats from the most significant.
    case Format::kB5G6R5_UNORM: return VK_FORMAT_R5G6B5_UNORM_PACK16;
    case Format::kB5G5R5A1_UNORM: return VK_FORMAT_A1R5G5B5_UNORM_PACK16;
    case Format::kB4G4R4A4_UNORM: return VK_FORMAT_A4R4G4B4_UNORM_PACK16;
    case Format::kB8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;
    case Format::kB8G8R8X8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;  // alpha forced in views
    case Format::kB8G8R8A8_UNORM_SRGB: return VK_FORMAT_B8G8R8A8_SRGB;
    case Format::kB8G8R8X8_UNORM_SRGB: return VK_FORMAT_B8G8R8A8_SRGB;
    default: return VK_FORMAT_UNDEFINED;
  }
}

VkImageAspectFlags FullAspect(Format format) {
  const FormatInfo info = GetFormatInfo(format);
  if (!info.depth) return VK_IMAGE_ASPECT_COLOR_BIT;
  return VK_IMAGE_ASPECT_DEPTH_BIT | (info.stencil ? VK_IMAGE_ASPECT_STENCIL_BIT : 0);
}

struct StateInfo {
  VkPipelineStageFlags stage_mask;
  VkAccessFlags access_mask;
  VkImageLayout layout;
};

constexpr VkPipelineStageFlags kShaderStages =
    VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
constexpr VkPipelineStageFlags kDepthStages =
    VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;

StateInfo ToStateInfo(ResourceState state) {
  switch (state) {
    case ResourceState::kRenderTarget:
      return {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
              VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
              VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    case ResourceState::kDepthWrite:
      return {kDepthStages,
              VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                  VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
              VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    case ResourceState::kDepthRead:
      return {kDepthStages | kShaderStages,
              VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_SHADER_READ_BIT,
              VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
    case ResourceState::kShaderResource:
      return {kShaderStages, VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    case ResourceState::kCopySource:
    case ResourceState::kResolveSource:
      return {VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT,
              VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
    case ResourceState::kCopyDest:
    case ResourceState::kResolveDest:
      return {VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};
    case ResourceState::kPresent:
      return {VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    case ResourceState::kCommon:
    default:
      return {VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
              VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL};
  }
}

VkComponentSwizzle ToVkSwizzle(Swizzle swizzle) {
  switch (swizzle) {
    case Swizzle::kX: return VK_COMPONENT_SWIZZLE_R;
    case Swizzle::kY: return VK_COMPONENT_SWIZZLE_G;
    case Swizzle::kZ: return VK_COMPONENT_SWIZZLE_B;
    case Swizzle::kW: return VK_COMPONENT_SWIZZLE_A;
    case Swizzle::kZero: return VK_COMPONENT_SWIZZLE_ZERO;
    case Swizzle::kOne:
    default: return VK_COMPONENT_SWIZZLE_ONE;
  }
}

VkBlendFactor ToVkBlend(BlendFactor factor) {
  switch (factor) {
    case BlendFactor::kZero: return VK_BLEND_FACTOR_ZERO;
    case BlendFactor::kOne: return VK_BLEND_FACTOR_ONE;
    case BlendFactor::kSrcColor: return VK_BLEND_FACTOR_SRC_COLOR;
    case BlendFactor::kInvSrcColor: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case BlendFactor::kSrcAlpha: return VK_BLEND_FACTOR_SRC_ALPHA;
    case BlendFactor::kInvSrcAlpha: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case BlendFactor::kDestColor: return VK_BLEND_FACTOR_DST_COLOR;
    case BlendFactor::kInvDestColor: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case BlendFactor::kDestAlpha: return VK_BLEND_FACTOR_DST_ALPHA;
    case BlendFactor::kInvDestAlpha: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case BlendFactor::kBlendFactor: return VK_BLEND_FACTOR_CONSTANT_COLOR;
    case BlendFactor::kInvBlendFactor: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    case BlendFactor::kConstantAlpha: return VK_BLEND_FACTOR_CONSTANT_ALPHA;
    case BlendFactor::kInvConstantAlpha: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
    case BlendFactor::kSrcAlphaSat: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
  }
  return VK_BLEND_FACTOR_ONE;
}

VkBlendOp ToVkBlendOp(BlendOp op) {
  switch (op) {
    case BlendOp::kSubtract: return VK_BLEND_OP_SUBTRACT;
    case BlendOp::kMin: return VK_BLEND_OP_MIN;
    case BlendOp::kMax: return VK_BLEND_OP_MAX;
    case BlendOp::kRevSubtract: return VK_BLEND_OP_REVERSE_SUBTRACT;
    case BlendOp::kAdd:
    default: return VK_BLEND_OP_ADD;
  }
}

// D3DCMPFUNC / D3DSTENCILOP are the Vulkan values (design 2.4).
VkCompareOp ToVkCompare(CompareFunc func) { return VkCompareOp(uint32_t(func)); }
VkStencilOp ToVkStencilOp(StencilOp op) { return VkStencilOp(uint32_t(op)); }

VkSamplerAddressMode ToVkAddress(AddressMode mode, bool mirror_clamp) {
  switch (mode) {
    case AddressMode::kWrap: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    case AddressMode::kMirror: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case AddressMode::kMirrorOnce:
      return mirror_clamp ? VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE
                          : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case AddressMode::kBorder: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    case AddressMode::kClamp:
    default: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  }
}

VkPrimitiveTopology ToVkTopology(PrimitiveTopology topology) {
  switch (topology) {
    case PrimitiveTopology::kPointList: return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    case PrimitiveTopology::kLineList: return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    case PrimitiveTopology::kLineStrip: return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
    case PrimitiveTopology::kTriangleStrip: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    case PrimitiveTopology::kTriangleList:
    default: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  }
}

// Descriptor-set key hash over the key's 32-bit halves, four independent
// multiply lanes (no long dependency chain; cheap in the 32-bit build). It
// only picks the cache slot: the full key is compared on every hit.
inline uint32_t HashKey(const uint64_t* key, uint32_t count) {
  const uint32_t* w = reinterpret_cast<const uint32_t*>(key);
  const uint32_t n = count * 2;
  uint32_t h0 = 0x9747B28Cu ^ count, h1 = 0x85EBCA6Bu, h2 = 0xC2B2AE35u, h3 = 0x27D4EB2Fu;
  uint32_t i = 0;
  for (; i + 4 <= n; i += 4) {
    h0 = (h0 ^ w[i + 0]) * 0x9E3779B1u;
    h1 = (h1 ^ w[i + 1]) * 0x85EBCA77u;
    h2 = (h2 ^ w[i + 2]) * 0xC2B2AE3Du;
    h3 = (h3 ^ w[i + 3]) * 0x27D4EB2Fu;
  }
  for (; i < n; ++i) h0 = (h0 ^ w[i]) * 0x9E3779B1u;
  uint32_t h = h0 ^ ((h1 << 7) | (h1 >> 25)) ^ ((h2 << 13) | (h2 >> 19)) ^ ((h3 << 21) | (h3 >> 11));
  h ^= h >> 16;
  h *= 0x85EBCA6Bu;
  h ^= h >> 13;
  h *= 0xC2B2AE35u;
  h ^= h >> 16;
  return h;
}

uint64_t Mix(uint64_t h, uint64_t v) {
  h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
  return h;
}

class DeviceVulkan;

// ---- objects ---------------------------------------------------------------

class BufferVulkan : public Buffer {
 public:
  uint64_t size() const override { return size_; }
  VkBuffer buffer = VK_NULL_HANDLE;
  VmaAllocation allocation = nullptr;
  void* mapping = nullptr;
  uint64_t size_ = 0;
  HeapKind heap = HeapKind::kDefault;
};

class TextureVulkan : public Texture {
 public:
  const TextureDesc& desc() const override { return desc_; }
  ResourceState state() const override { return state_; }

  VkImageSubresourceRange WholeRange() const {
    VkImageSubresourceRange range{};
    range.aspectMask = aspect;
    range.levelCount = VK_REMAINING_MIP_LEVELS;
    range.layerCount = VK_REMAINING_ARRAY_LAYERS;
    return range;
  }

  struct AttachmentView {
    uint32_t mip;
    uint32_t slice;
    VkImageView view;
  };

  VkImage image = VK_NULL_HANDLE;
  VmaAllocation allocation = nullptr;
  VkFormat vk_format = VK_FORMAT_UNDEFINED;
  VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
  TextureDesc desc_;
  ResourceState state_ = ResourceState::kCommon;
  VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;  // actual, owner thread
  std::vector<AttachmentView> attachment_views;
  bool is_back_buffer = false;
};

class TextureViewVulkan : public TextureView {
 public:
  VkImageView view = VK_NULL_HANDLE;
  TextureVulkan* texture = nullptr;
  // Unique for the device's lifetime (never reused, unlike the pointer): the
  // descriptor set cache keys on it, so a set written with a destroyed view
  // is never matched again.
  uint64_t serial = 0;
};

class SamplerVulkan : public Sampler {
 public:
  VkSampler sampler = VK_NULL_HANDLE;
};

class BindingLayoutVulkan : public BindingLayout {
 public:
  static constexpr uint32_t kMaxSets = 4;
  VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
  VkDescriptorSetLayout set_layouts[kMaxSets] = {};
  uint32_t set_count = 0;
  uint32_t param_count = 0;
  BindingParamDesc params[kMaxBindingParams];
  // Per set: dynamic uniform buffers in binding order (the order of the
  // dynamic offsets at bind time).
  std::vector<uint32_t> dynamic_params[kMaxSets];
  // Pool sizes of one set.
  uint32_t ubo_count[kMaxSets] = {};
  uint32_t image_count[kMaxSets] = {};
  uint32_t sampler_count[kMaxSets] = {};
  // Sets holding a texture table (their descriptors carry image layouts).
  uint32_t texture_set_mask = 0;
};

class ShaderVulkan : public Shader {
 public:
  VkShaderModule module = VK_NULL_HANDLE;
  std::string entry = "main";
};

class PipelineVulkan : public Pipeline {
 public:
  VkPipeline pipeline = VK_NULL_HANDLE;
};

// ---- command recording -------------------------------------------------------
//
// Every command-buffer call of the back end goes through CmdRec. Direct mode
// calls Vulkan at once. Deferred mode (the submission thread, default on,
// RHI_VK_SUBMIT_THREAD=0 turns it off) appends the call's final arguments to a
// compact stream; the submission thread replays the stream into the frame's
// command buffer, ends it and submits it (then presents), so the driver's
// recording and submission work leaves the render thread (docs/vulkan_status.md;
// the D3D12 back end's deferred command lists do the same). All state tracking
// (layouts, barriers, descriptor sets, retirement) stays at record time: every
// object a stream names is retired against the submission being recorded, whose
// timeline value is signalled only after the replay and the execution.

class CmdStream {
 public:
  ~CmdStream() { std::free(data_); }
  void Clear() { size_ = 0; }
  size_t size() const { return size_; }
  const uint8_t* data() const { return data_; }
  // Header {op, payload bytes} then the payload, 8-aligned. malloc'd: not the
  // game's operator new.
  void* Push(uint32_t op, size_t bytes) {
    const size_t total = 8 + ((bytes + 7) & ~size_t(7));
    if (size_ + total > cap_) {
      size_t cap = std::max<size_t>(cap_ * 2, 64 * 1024);
      while (cap < size_ + total) cap *= 2;
      void* grown = std::realloc(data_, cap);
      if (grown == nullptr) std::abort();
      data_ = static_cast<uint8_t*>(grown);
      cap_ = cap;
    }
    uint32_t* header = reinterpret_cast<uint32_t*>(data_ + size_);
    header[0] = op;
    header[1] = uint32_t(total - 8);
    size_ += total;
    return header + 2;
  }

 private:
  uint8_t* data_ = nullptr;
  size_t size_ = 0;
  size_t cap_ = 0;
};

enum RecOp : uint32_t {
  kOpBeginPass = 1, kOpEndPass, kOpBindPipeline, kOpViewport, kOpScissor, kOpStencilRef,
  kOpBlendConstants, kOpTopology, kOpBindSets, kOpBindVertexBuffer, kOpBindIndexBuffer, kOpDraw,
  kOpDrawIndexed, kOpBarrier, kOpClearAttachments, kOpCopyBufferToImage, kOpCopyImageToBuffer,
  kOpCopyBuffer, kOpCopyImage, kOpResolveImage, kOpClearColorImage, kOpResetQueries,
  kOpTimestamp, kOpBeginLabel, kOpEndLabel, kOpInsertLabel,
};

struct RecBeginPass { VkRenderPass pass; VkFramebuffer fb; VkRect2D area; };
struct RecBindSets {
  VkPipelineLayout layout;
  VkDescriptorSet set;
  uint32_t first;
  uint32_t offset_count;
  uint32_t offsets[kMaxBindingParams];
};
struct RecVertexBuffer { VkBuffer buffer; VkDeviceSize offset; uint32_t stream; };
struct RecIndexBuffer { VkBuffer buffer; VkDeviceSize offset; VkIndexType type; };
struct RecDraw { uint32_t a, b, c, d; };
struct RecDrawIndexed { uint32_t count, instances, first; int32_t base; uint32_t first_instance; };
struct RecBarrier {
  VkPipelineStageFlags src, dst;
  uint32_t has_memory;
  uint32_t image_count;
  VkMemoryBarrier memory;
  // image_count VkImageMemoryBarrier follow
};
struct RecClear { VkClearAttachment clear; VkClearRect rect; };
struct RecBufferImage { VkBuffer buffer; VkImage image; VkBufferImageCopy region; };
struct RecCopyBuffer { VkBuffer src, dst; VkBufferCopy region; };
struct RecCopyImage { VkImage src, dst; VkImageCopy region; };
struct RecResolve { VkImage src, dst; VkImageResolve region; };
struct RecClearColor { VkImage image; VkClearColorValue color; VkImageSubresourceRange range; };
struct RecQueries { VkQueryPool pool; uint32_t first, count; };
struct RecLabel { char name[128]; };

class CmdRec {
 public:
  VkCommandBuffer cb = VK_NULL_HANDLE;  // direct mode
  CmdStream* stream = nullptr;          // deferred mode (cb unused)

  template <class T>
  T* Push(uint32_t op, size_t extra = 0) {
    return static_cast<T*>(stream->Push(op, sizeof(T) + extra));
  }

  void BeginRenderPass(VkRenderPass pass, VkFramebuffer fb, VkExtent2D extent) {
    if (stream == nullptr) {
      VkRenderPassBeginInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
      info.renderPass = pass;
      info.framebuffer = fb;
      info.renderArea.extent = extent;
      vkCmdBeginRenderPass(cb, &info, VK_SUBPASS_CONTENTS_INLINE);
      return;
    }
    auto* r = Push<RecBeginPass>(kOpBeginPass);
    r->pass = pass;
    r->fb = fb;
    r->area = VkRect2D{{0, 0}, extent};
  }
  void EndRenderPass() {
    if (stream == nullptr) {
      vkCmdEndRenderPass(cb);
      return;
    }
    stream->Push(kOpEndPass, 0);
  }
  void BindPipeline(VkPipeline pipeline) {
    if (stream == nullptr) {
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
      return;
    }
    *Push<VkPipeline>(kOpBindPipeline) = pipeline;
  }
  void SetViewport(const VkViewport& vp) {
    if (stream == nullptr) {
      vkCmdSetViewport(cb, 0, 1, &vp);
      return;
    }
    *Push<VkViewport>(kOpViewport) = vp;
  }
  void SetScissor(const VkRect2D& rect) {
    if (stream == nullptr) {
      vkCmdSetScissor(cb, 0, 1, &rect);
      return;
    }
    *Push<VkRect2D>(kOpScissor) = rect;
  }
  void SetStencilReference(uint32_t ref) {
    if (stream == nullptr) {
      vkCmdSetStencilReference(cb, VK_STENCIL_FACE_FRONT_AND_BACK, ref);
      return;
    }
    *Push<uint32_t>(kOpStencilRef) = ref;
  }
  void SetBlendConstants(const float rgba[4]) {
    if (stream == nullptr) {
      vkCmdSetBlendConstants(cb, rgba);
      return;
    }
    std::memcpy(Push<float[4]>(kOpBlendConstants), rgba, 16);
  }
  static void Topology(VkCommandBuffer cb, VkPrimitiveTopology topology) {
    if (vkCmdSetPrimitiveTopology != nullptr) {
      vkCmdSetPrimitiveTopology(cb, topology);
    } else {
      vkCmdSetPrimitiveTopologyEXT(cb, topology);
    }
  }
  void SetPrimitiveTopology(VkPrimitiveTopology topology) {
    if (stream == nullptr) {
      Topology(cb, topology);
      return;
    }
    *Push<VkPrimitiveTopology>(kOpTopology) = topology;
  }
  void BindDescriptorSet(VkPipelineLayout layout, uint32_t first, VkDescriptorSet set,
                         uint32_t offset_count, const uint32_t* offsets) {
    if (stream == nullptr) {
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, first, 1, &set,
                              offset_count, offsets);
      return;
    }
    auto* r = Push<RecBindSets>(kOpBindSets);
    r->layout = layout;
    r->set = set;
    r->first = first;
    r->offset_count = offset_count;
    std::memcpy(r->offsets, offsets, offset_count * sizeof(uint32_t));
  }
  void BindVertexBuffer(uint32_t index, VkBuffer buffer, VkDeviceSize offset) {
    if (stream == nullptr) {
      vkCmdBindVertexBuffers(cb, index, 1, &buffer, &offset);
      return;
    }
    auto* r = Push<RecVertexBuffer>(kOpBindVertexBuffer);
    r->buffer = buffer;
    r->offset = offset;
    r->stream = index;
  }
  void BindIndexBuffer(VkBuffer buffer, VkDeviceSize offset, VkIndexType type) {
    if (stream == nullptr) {
      vkCmdBindIndexBuffer(cb, buffer, offset, type);
      return;
    }
    auto* r = Push<RecIndexBuffer>(kOpBindIndexBuffer);
    r->buffer = buffer;
    r->offset = offset;
    r->type = type;
  }
  void Draw(uint32_t vertices, uint32_t instances, uint32_t first, uint32_t first_instance) {
    if (stream == nullptr) {
      vkCmdDraw(cb, vertices, instances, first, first_instance);
      return;
    }
    *Push<RecDraw>(kOpDraw) = RecDraw{vertices, instances, first, first_instance};
  }
  void DrawIndexed(uint32_t count, uint32_t instances, uint32_t first, int32_t base,
                   uint32_t first_instance) {
    if (stream == nullptr) {
      vkCmdDrawIndexed(cb, count, instances, first, base, first_instance);
      return;
    }
    *Push<RecDrawIndexed>(kOpDrawIndexed) = RecDrawIndexed{count, instances, first, base, first_instance};
  }
  void PipelineBarrier(VkPipelineStageFlags src, VkPipelineStageFlags dst, const VkMemoryBarrier* memory,
                       uint32_t image_count, const VkImageMemoryBarrier* images) {
    if (stream == nullptr) {
      vkCmdPipelineBarrier(cb, src, dst, 0, memory != nullptr ? 1 : 0, memory, 0, nullptr, image_count,
                           images);
      return;
    }
    auto* r = Push<RecBarrier>(kOpBarrier, image_count * sizeof(VkImageMemoryBarrier));
    r->src = src;
    r->dst = dst;
    r->has_memory = memory != nullptr ? 1 : 0;
    r->image_count = image_count;
    if (memory != nullptr) r->memory = *memory;
    if (image_count != 0) std::memcpy(r + 1, images, image_count * sizeof(VkImageMemoryBarrier));
  }
  void ClearAttachment(const VkClearAttachment& clear, const VkClearRect& rect) {
    if (stream == nullptr) {
      vkCmdClearAttachments(cb, 1, &clear, 1, &rect);
      return;
    }
    *Push<RecClear>(kOpClearAttachments) = RecClear{clear, rect};
  }
  void CopyBufferToImage(VkBuffer buffer, VkImage image, const VkBufferImageCopy& region) {
    if (stream == nullptr) {
      vkCmdCopyBufferToImage(cb, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
      return;
    }
    *Push<RecBufferImage>(kOpCopyBufferToImage) = RecBufferImage{buffer, image, region};
  }
  void CopyImageToBuffer(VkImage image, VkBuffer buffer, const VkBufferImageCopy& region) {
    if (stream == nullptr) {
      vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1, &region);
      return;
    }
    *Push<RecBufferImage>(kOpCopyImageToBuffer) = RecBufferImage{buffer, image, region};
  }
  void CopyBuffer(VkBuffer src, VkBuffer dst, const VkBufferCopy& region) {
    if (stream == nullptr) {
      vkCmdCopyBuffer(cb, src, dst, 1, &region);
      return;
    }
    *Push<RecCopyBuffer>(kOpCopyBuffer) = RecCopyBuffer{src, dst, region};
  }
  void CopyImage(VkImage src, VkImage dst, const VkImageCopy& region) {
    if (stream == nullptr) {
      vkCmdCopyImage(cb, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst,
                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
      return;
    }
    *Push<RecCopyImage>(kOpCopyImage) = RecCopyImage{src, dst, region};
  }
  void ResolveImage(VkImage src, VkImage dst, const VkImageResolve& region) {
    if (stream == nullptr) {
      vkCmdResolveImage(cb, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
      return;
    }
    *Push<RecResolve>(kOpResolveImage) = RecResolve{src, dst, region};
  }
  void ClearColorImage(VkImage image, const VkClearColorValue& color,
                       const VkImageSubresourceRange& range) {
    if (stream == nullptr) {
      vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &color, 1, &range);
      return;
    }
    *Push<RecClearColor>(kOpClearColorImage) = RecClearColor{image, color, range};
  }
  void ResetQueryPool(VkQueryPool pool, uint32_t first, uint32_t count) {
    if (stream == nullptr) {
      vkCmdResetQueryPool(cb, pool, first, count);
      return;
    }
    *Push<RecQueries>(kOpResetQueries) = RecQueries{pool, first, count};
  }
  void WriteTimestamp(VkQueryPool pool, uint32_t query) {
    if (stream == nullptr) {
      vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, pool, query);
      return;
    }
    *Push<RecQueries>(kOpTimestamp) = RecQueries{pool, query, 1};
  }
  void Label(uint32_t op, const char* name) {
    if (stream == nullptr) {
      VkDebugUtilsLabelEXT label{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
      label.pLabelName = name;
      if (op == kOpBeginLabel) vkCmdBeginDebugUtilsLabelEXT(cb, &label);
      if (op == kOpEndLabel) vkCmdEndDebugUtilsLabelEXT(cb);
      if (op == kOpInsertLabel) vkCmdInsertDebugUtilsLabelEXT(cb, &label);
      return;
    }
    auto* r = Push<RecLabel>(op);
    std::snprintf(r->name, sizeof(r->name), "%s", name != nullptr ? name : "");
  }
};

// Replays a recorded stream into a command buffer (submission thread).
void ReplayStream(const CmdStream& stream, VkCommandBuffer cb) {
  const uint8_t* at = stream.data();
  const uint8_t* end = at + stream.size();
  while (at < end) {
    const uint32_t* header = reinterpret_cast<const uint32_t*>(at);
    const void* p = header + 2;
    switch (header[0]) {
      case kOpBeginPass: {
        auto* r = static_cast<const RecBeginPass*>(p);
        VkRenderPassBeginInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        info.renderPass = r->pass;
        info.framebuffer = r->fb;
        info.renderArea = r->area;
        vkCmdBeginRenderPass(cb, &info, VK_SUBPASS_CONTENTS_INLINE);
        break;
      }
      case kOpEndPass: vkCmdEndRenderPass(cb); break;
      case kOpBindPipeline:
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, *static_cast<const VkPipeline*>(p));
        break;
      case kOpViewport: vkCmdSetViewport(cb, 0, 1, static_cast<const VkViewport*>(p)); break;
      case kOpScissor: vkCmdSetScissor(cb, 0, 1, static_cast<const VkRect2D*>(p)); break;
      case kOpStencilRef:
        vkCmdSetStencilReference(cb, VK_STENCIL_FACE_FRONT_AND_BACK, *static_cast<const uint32_t*>(p));
        break;
      case kOpBlendConstants: vkCmdSetBlendConstants(cb, static_cast<const float*>(p)); break;
      case kOpTopology: CmdRec::Topology(cb, *static_cast<const VkPrimitiveTopology*>(p)); break;
      case kOpBindSets: {
        auto* r = static_cast<const RecBindSets*>(p);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, r->layout, r->first, 1, &r->set,
                                r->offset_count, r->offsets);
        break;
      }
      case kOpBindVertexBuffer: {
        auto* r = static_cast<const RecVertexBuffer*>(p);
        vkCmdBindVertexBuffers(cb, r->stream, 1, &r->buffer, &r->offset);
        break;
      }
      case kOpBindIndexBuffer: {
        auto* r = static_cast<const RecIndexBuffer*>(p);
        vkCmdBindIndexBuffer(cb, r->buffer, r->offset, r->type);
        break;
      }
      case kOpDraw: {
        auto* r = static_cast<const RecDraw*>(p);
        vkCmdDraw(cb, r->a, r->b, r->c, r->d);
        break;
      }
      case kOpDrawIndexed: {
        auto* r = static_cast<const RecDrawIndexed*>(p);
        vkCmdDrawIndexed(cb, r->count, r->instances, r->first, r->base, r->first_instance);
        break;
      }
      case kOpBarrier: {
        auto* r = static_cast<const RecBarrier*>(p);
        vkCmdPipelineBarrier(cb, r->src, r->dst, 0, r->has_memory, r->has_memory ? &r->memory : nullptr,
                             0, nullptr, r->image_count,
                             reinterpret_cast<const VkImageMemoryBarrier*>(r + 1));
        break;
      }
      case kOpClearAttachments: {
        auto* r = static_cast<const RecClear*>(p);
        vkCmdClearAttachments(cb, 1, &r->clear, 1, &r->rect);
        break;
      }
      case kOpCopyBufferToImage: {
        auto* r = static_cast<const RecBufferImage*>(p);
        vkCmdCopyBufferToImage(cb, r->buffer, r->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r->region);
        break;
      }
      case kOpCopyImageToBuffer: {
        auto* r = static_cast<const RecBufferImage*>(p);
        vkCmdCopyImageToBuffer(cb, r->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->buffer, 1, &r->region);
        break;
      }
      case kOpCopyBuffer: {
        auto* r = static_cast<const RecCopyBuffer*>(p);
        vkCmdCopyBuffer(cb, r->src, r->dst, 1, &r->region);
        break;
      }
      case kOpCopyImage: {
        auto* r = static_cast<const RecCopyImage*>(p);
        vkCmdCopyImage(cb, r->src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->dst,
                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r->region);
        break;
      }
      case kOpResolveImage: {
        auto* r = static_cast<const RecResolve*>(p);
        vkCmdResolveImage(cb, r->src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->dst,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r->region);
        break;
      }
      case kOpClearColorImage: {
        auto* r = static_cast<const RecClearColor*>(p);
        vkCmdClearColorImage(cb, r->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &r->color, 1, &r->range);
        break;
      }
      case kOpResetQueries: {
        auto* r = static_cast<const RecQueries*>(p);
        vkCmdResetQueryPool(cb, r->pool, r->first, r->count);
        break;
      }
      case kOpTimestamp: {
        auto* r = static_cast<const RecQueries*>(p);
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, r->pool, r->first);
        break;
      }
      case kOpBeginLabel:
      case kOpInsertLabel: {
        VkDebugUtilsLabelEXT label{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT};
        label.pLabelName = static_cast<const RecLabel*>(p)->name;
        if (header[0] == kOpBeginLabel) {
          vkCmdBeginDebugUtilsLabelEXT(cb, &label);
        } else {
          vkCmdInsertDebugUtilsLabelEXT(cb, &label);
        }
        break;
      }
      case kOpEndLabel: vkCmdEndDebugUtilsLabelEXT(cb); break;
      default: break;
    }
    at += 8 + header[1];
  }
}

// Latched bindings of one binding parameter (CmdVulkan).
struct ParamState {
  BufferVulkan* buffer = nullptr;
  uint64_t offset = 0;
  void* entries[kMaxTableSize] = {};
};

// One submission's command buffer and descriptor pool.
struct FrameContext {
  VkCommandPool pool = VK_NULL_HANDLE;
  VkCommandBuffer cb = VK_NULL_HANDLE;
  CmdStream stream;  // deferred mode: replayed into cb by the submission thread
  std::vector<VkDescriptorPool> descriptor_pools;
  uint32_t current_descriptor_pool = 0;
  uint64_t submission = 0;
};

// ---------------------------------------------------------------------------

class CmdVulkan : public Cmd {
 public:
  void SetBindingLayout(BindingLayout* layout) override;
  void SetPipeline(Pipeline* pipeline) override;
  void SetConstantBuffer(uint32_t param, Buffer* buffer, uint64_t offset) override;
  void SetTexture(uint32_t param, uint32_t slot, TextureView* view) override;
  void SetSampler(uint32_t param, uint32_t slot, Sampler* sampler) override;
  using Cmd::SetRenderTargets;
  void SetRenderTargets(uint32_t color_count, const RenderTarget* colors,
                        const RenderTarget* depth) override;
  void ClearRenderTarget(const RenderTarget& target, const float color4[4],
                         const Rect* rect) override;
  void ClearDepthStencil(const RenderTarget& target, uint32_t clear_flags, float depth,
                         uint8_t stencil, const Rect* rect) override;
  void SetViewport(const Viewport& viewport) override;
  void SetScissor(const Rect& rect) override;
  void SetStencilRef(uint32_t ref) override;
  void SetBlendFactor(const float rgba[4]) override;
  void SetVertexBuffer(uint32_t stream, Buffer* buffer, uint64_t offset, uint32_t size_bytes,
                       uint32_t stride) override;
  void SetIndexBuffer(Buffer* buffer, uint64_t offset, uint32_t size_bytes,
                      IndexFormat format) override;
  void SetPrimitiveTopology(PrimitiveTopology topology) override;
  void Draw(uint32_t vertex_count, uint32_t start_vertex, uint32_t instance_count,
            uint32_t start_instance) override;
  void DrawIndexed(uint32_t index_count, uint32_t start_index, int32_t base_vertex,
                   uint32_t instance_count, uint32_t start_instance) override;
  void CopyBufferToTexture(Texture* dst, uint32_t mip, uint32_t array_slice, Buffer* src,
                           uint64_t src_offset, uint32_t row_pitch, uint32_t width,
                           uint32_t height, uint32_t depth) override;
  void CopyTextureToBuffer(Buffer* dst, uint64_t dst_offset, uint32_t row_pitch, Texture* src,
                           uint32_t mip, uint32_t array_slice, uint32_t width,
                           uint32_t height) override;
  void CopyBuffer(Buffer* dst, uint64_t dst_offset, Buffer* src, uint64_t src_offset,
                  uint64_t size) override;
  void CopyTextureRegion(Texture* dst, uint32_t dst_mip, uint32_t dst_slice, uint32_t dst_x,
                         uint32_t dst_y, Texture* src, uint32_t src_mip, uint32_t src_slice,
                         const Rect* src_rect) override;
  void ResolveTexture(Texture* dst, Texture* src, ResolveMode mode) override;
  void Transition(Texture* texture, ResourceState after) override;
  void FlushBarriers() override;
  TransientAlloc AllocTransient(uint32_t size, uint32_t alignment) override;
  uint32_t transient_epoch() const override;
  void BeginEvent(const char* name) override;
  void EndEvent() override;
  void SetMarker(const char* name) override;
  bool WriteTimestamp(uint32_t index) override;

  void Begin(FrameContext* frame);
  void EndRenderPass();
  void ForgetLayout(const BindingLayout* layout) {
    if (layout_ == layout) layout_ = nullptr;
  }
  // A texture is going away: drop latched references to it.
  void ForgetTexture(const TextureVulkan* texture);
  void ForgetView(const TextureViewVulkan* view);

  DeviceVulkan* device = nullptr;
  FrameContext* frame = nullptr;
  CmdRec rec;

 private:
  struct Attachment {
    TextureVulkan* texture = nullptr;
    uint32_t mip = 0;
    uint32_t slice = 0;
  };
  struct PassTargets {
    Attachment colors[kMaxRenderTargets];
    uint32_t color_count = 0;
    Attachment depth;
    bool operator==(const PassTargets& o) const {
      if (color_count != o.color_count) return false;
      for (uint32_t i = 0; i < color_count; ++i) {
        if (colors[i].texture != o.colors[i].texture || colors[i].mip != o.colors[i].mip ||
            colors[i].slice != o.colors[i].slice) {
          return false;
        }
      }
      return depth.texture == o.depth.texture && depth.mip == o.depth.mip &&
             depth.slice == o.depth.slice;
    }
  };

  void PushImageBarrier(TextureVulkan* t, VkImageLayout old_layout, const StateInfo& src,
                        const StateInfo& dst);
  // Makes the actual layout match the state's (first use after creation).
  void EnsureLayout(TextureVulkan* t, ResourceState state);
  bool OpenPass(const PassTargets& targets);
  bool OpenPassFor(const Attachment& a, bool depth, uint32_t* color_index);
  VkClearRect ClearRectFor(const Rect* rect) const;
  bool PrepareDraw();
  void MemoryBarrier(VkPipelineStageFlags src_stage, VkAccessFlags src_access,
                     VkPipelineStageFlags dst_stage, VkAccessFlags dst_access);
  void ApplyDynamicState();

  std::vector<VkImageMemoryBarrier> image_barriers_;
  VkPipelineStageFlags barrier_src_stages_ = 0;
  VkPipelineStageFlags barrier_dst_stages_ = 0;
  VkAccessFlags memory_src_access_ = 0;
  VkAccessFlags memory_dst_access_ = 0;

  BindingLayoutVulkan* layout_ = nullptr;
  PipelineVulkan* pipeline_ = nullptr;
  VkPipeline bound_pipeline_ = VK_NULL_HANDLE;
  ParamState params_[kMaxBindingParams];
  // Words of a descriptor set's content key: the set layout, then per
  // parameter the buffer (constant buffers), view serial + image layout per
  // texture entry, sampler per sampler entry.
  static constexpr uint32_t kMaxSetKey = 1 + kMaxBindingParams * (kMaxTableSize + 1);
  struct SetState {
    VkDescriptorSet set = VK_NULL_HANDLE;  // the set written with keys[cur]
    // Double-buffered: the new key is built in the other half and compared.
    uint32_t cur = 0;
    uint32_t key_count[2] = {0, 0};
    uint64_t keys[2][kMaxSetKey];
    // What the command buffer has bound at this set number.
    VkDescriptorSet bound = VK_NULL_HANDLE;
    uint32_t bound_offsets[kMaxBindingParams];
    uint32_t bound_offset_count = 0;
  };
  SetState sets_[BindingLayoutVulkan::kMaxSets];
  // Sets whose content may have changed since their key was built.
  uint32_t dirty_sets_ = ~0u;
  void ResetSets() {
    for (SetState& st : sets_) {
      st.set = VK_NULL_HANDLE;
      st.key_count[0] = st.key_count[1] = 0;
      st.bound = VK_NULL_HANDLE;
      st.bound_offset_count = 0;
    }
    dirty_sets_ = ~0u;
  }
  void MarkParamDirty(uint32_t param) {
    dirty_sets_ |= layout_ != nullptr && param < layout_->param_count
                       ? 1u << layout_->params[param].vk_set
                       : ~0u;
  }
  // Redundant vertex / index buffer binds are filtered (they persist in the
  // command buffer across passes and pipelines).
  VkBuffer bound_vb_[kMaxVertexStreams] = {};
  VkDeviceSize bound_vb_offset_[kMaxVertexStreams] = {};
  VkBuffer bound_ib_ = VK_NULL_HANDLE;
  VkDeviceSize bound_ib_offset_ = 0;
  VkIndexType bound_ib_type_ = VK_INDEX_TYPE_UINT16;

  PassTargets bound_targets_;
  PassTargets open_targets_;
  bool pass_open_ = false;
  VkExtent2D target_extent_ = {0, 0};
  uint32_t target_samples_ = 1;

  Viewport viewport_;
  bool viewport_set_ = false;
  Rect scissor_;
  bool scissor_set_ = false;
  uint32_t stencil_ref_ = 0;
  float blend_factor_[4] = {0, 0, 0, 0};
  bool dynamic_dirty_ = true;
  // Dynamic state last recorded into the command buffer (recorded_valid_ is
  // cleared with each new command buffer).
  bool recorded_valid_ = false;
  VkViewport recorded_vp_ = {};
  VkRect2D recorded_sc_ = {};
  uint32_t recorded_stencil_ = 0;
  float recorded_blend_[4] = {};
  VkPrimitiveTopology topology_ = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  bool topology_dirty_ = true;
};

class SwapChainVulkan;

class DeviceVulkan : public Device {
 public:
  explicit DeviceVulkan(const DeviceDesc& desc) : desc_(desc) {
    log_.fn = desc.log;
    log_.user = desc.log_user;
  }
  bool Initialize();
  ~DeviceVulkan() override;

  Backend backend() const override { return Backend::kVulkan; }
  const char* adapter_name() const override { return adapter_name_.c_str(); }

  Buffer* CreateBuffer(const BufferDesc& desc) override;
  Texture* CreateTexture(const TextureDesc& desc) override;
  void* Map(Buffer* buffer) override { return static_cast<BufferVulkan*>(buffer)->mapping; }
  void Unmap(Buffer*) override {}
  void InvalidateForRead(Buffer* buffer, uint64_t offset, uint64_t size) override {
    vmaInvalidateAllocation(allocator_, static_cast<BufferVulkan*>(buffer)->allocation,
                            offset, size);
  }

  void DestroyDeferred(Buffer* buffer) override;
  void DestroyDeferred(Texture* texture) override;
  void DestroyDeferred(TextureView* view) override;
  void DestroyDeferred(Pipeline* pipeline) override;
  void DestroyDeferred(Shader* shader) override;
  void DestroyDeferred(BindingLayout* layout) override;

  void AcquireThreadOwnership() override;

  TextureView* CreateTextureView(Texture* texture, const TextureViewDesc& desc) override;
  Sampler* CreateSampler(const SamplerDesc& desc) override;
  BindingLayout* CreateBindingLayout(const BindingLayoutDesc& desc) override;
  Shader* CreateShader(const ShaderDesc& desc) override;
  Pipeline* CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) override;
  uint32_t GetSupportedSampleCount(Format format, uint32_t desired) override;

  SwapChain* CreateSwapChain(const SwapChainDesc& desc) override;
  void DestroySwapChain(SwapChain* swap_chain) override;

  Cmd* BeginFrame() override;
  uint64_t Submit() override;
  uint64_t EndFrame() override;

  uint64_t CurrentSubmission() const override {
    return submission_current_.load(std::memory_order_acquire);
  }
  uint64_t CompletedSubmission() const override {
    uint64_t value = 0;
    if (timeline_ != VK_NULL_HANDLE) vkGetSemaphoreCounterValue(device_, timeline_, &value);
    return value;
  }
  void WaitForSubmission(uint64_t submission) override;
  void WaitIdle() override;
  void WaitTimeline(uint64_t submission);

  void SetDebugName(Texture* texture, const char* name) override {
    if (texture != nullptr) {
      SetObjectName(VK_OBJECT_TYPE_IMAGE, uint64_t(static_cast<TextureVulkan*>(texture)->image),
                    name);
    }
  }
  void SetDebugName(Buffer* buffer, const char* name) override {
    if (buffer != nullptr) {
      SetObjectName(VK_OBJECT_TYPE_BUFFER, uint64_t(static_cast<BufferVulkan*>(buffer)->buffer),
                    name);
    }
  }
  uint32_t ValidationErrorCount() override { return validation_errors_.load(); }

  void* NativeTextureHandle(Texture* texture) const override {
    // VkImage is a 64-bit handle even in 32-bit processes; return its address.
    return texture != nullptr ? &static_cast<TextureVulkan*>(texture)->image : nullptr;
  }
  void* NativeQueueHandle() const override { return queue_; }
  uint64_t FrameTimestampSerial() const override { return ts_serial_; }
  uint32_t ReadFrameTimestamps(uint64_t* ticks, uint64_t* serial, double* ticks_per_second) override;
  bool WriteTimestamp(uint32_t index);

  // --- internals ---
  void CheckOwner() const {
#ifndef NDEBUG
    if (owner_thread_.load(std::memory_order_acquire) != std::this_thread::get_id()) {
      log_.Log(LogLevel::kError, "owner-thread-only RHI call from another thread");
      assert(!"sk8rhi: owner-thread-only call from another thread");
    }
#endif
  }
  VkDevice vk() const { return device_; }
  const Logger& log() const { return log_; }
  TransientRing& ring() { return ring_; }
  bool in_frame() const { return in_frame_; }
  bool debug_utils() const { return debug_utils_; }
  bool null_descriptor() const { return null_descriptor_; }
  bool depth_resolve_min_max() const { return depth_resolve_min_max_; }
  VkImageView null_image_view() const { return null_view_; }
  VkSampler default_sampler() const { return static_cast<SamplerVulkan*>(default_sampler_)->sampler; }
  const Sampler* default_sampler_object() const { return default_sampler_; }
  VkBuffer zero_buffer() const { return static_cast<BufferVulkan*>(zero_buffer_)->buffer; }

  bool deferred() const { return deferred_; }
  void DrainSubmissions();

  void Retire(std::function<void()> fn) {
    std::lock_guard<std::mutex> lock(mutex_);
    retired_.push_back(Retired{std::move(fn), CurrentSubmission()});
  }

  VkImageView GetAttachmentView(TextureVulkan* texture, uint32_t mip, uint32_t slice);
  VkRenderPass GetRenderPass(uint32_t color_count, const VkFormat* color_formats,
                             VkFormat depth_format, bool depth_read_only, uint32_t samples);
  VkFramebuffer GetFramebuffer(VkRenderPass pass, uint32_t count, const VkImageView* views,
                               uint32_t width, uint32_t height);
  VkRenderPass GetDepthResolvePass(VkFormat format, uint32_t samples, VkResolveModeFlagBits mode);
  // A descriptor set of `layout`'s set number `set` written with the
  // latched `params`, from the content cache (key = CmdVulkan's set key).
  VkDescriptorSet GetDescriptorSet(const BindingLayoutVulkan* layout, uint32_t set,
                                   const void* params, const uint64_t* key, uint32_t key_count);
  void SweepDescriptorSets(bool all);
  void ForgetDescriptorLayout(const BindingLayoutVulkan* layout);
  uint64_t NextViewSerial() { return ++view_serial_; }
  // Retires every cached framebuffer that uses one of these views.
  void RetireFramebuffers(const std::vector<VkImageView>& views);
  VkFormat DepthFormat(Format format) const {
    if (format == Format::kD24_UNORM_S8_UINT && !d24s8_supported_) {
      return VK_FORMAT_D32_SFLOAT_S8_UINT;  // design 2.2: the AMD fallback
    }
    return ToVkFormat(format);
  }
  VkFormat ResolveFormat(Format format) const {
    return GetFormatInfo(format).depth ? DepthFormat(format) : ToVkFormat(format);
  }

  // Swap-chain synchronisation with the next / last submission.
  void AddWaitSemaphore(VkSemaphore semaphore, VkPipelineStageFlags stages) {
    wait_semaphores_.push_back(semaphore);
    wait_stages_.push_back(stages);
  }
  void AddSignalSemaphore(VkSemaphore semaphore) { signal_semaphores_.push_back(semaphore); }
  VkSemaphore GetBinarySemaphore();
  void RecycleBinarySemaphore(VkSemaphore semaphore, uint64_t after_submission) {
    pending_semaphores_.push_back({semaphore, after_submission});
  }

  VkInstance instance() const { return instance_; }
  VkPhysicalDevice physical() const { return physical_; }
  VkQueue queue() const { return queue_; }
  uint32_t queue_family() const { return queue_family_; }

 private:
  struct Retired {
    std::function<void()> fn;
    uint64_t submission;
  };
  struct RenderPassEntry {
    uint64_t key;
    VkRenderPass pass;
  };
  struct FramebufferEntry {
    uint64_t key;
    VkFramebuffer framebuffer;
    std::vector<VkImageView> views;
  };

  static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
      VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT types,
      const VkDebugUtilsMessengerCallbackDataEXT* data, void* user);
  void SetObjectName(VkObjectType type, uint64_t handle, const char* name) {
    if (!debug_utils_ || name == nullptr || handle == 0) return;
    VkDebugUtilsObjectNameInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
    info.objectType = type;
    info.objectHandle = handle;
    info.pObjectName = name;
    vkSetDebugUtilsObjectNameEXT(device_, &info);
  }
  bool CreateInstance();
  bool PickDevice();
  bool CreateDefaults();
  uint64_t SubmitInternal(bool reopen);
  bool OpenFrame();
  void Maintenance();
  void DrainRetired(uint64_t completed);

  DeviceDesc desc_;
  Logger log_;
  std::string adapter_name_;

  VkInstance instance_ = VK_NULL_HANDLE;
  VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
  VkPhysicalDevice physical_ = VK_NULL_HANDLE;
  VkDevice device_ = VK_NULL_HANDLE;
  VkQueue queue_ = VK_NULL_HANDLE;
  uint32_t queue_family_ = 0;
  VmaAllocator allocator_ = nullptr;
  VkSemaphore timeline_ = VK_NULL_HANDLE;
  uint32_t api_version_ = VK_API_VERSION_1_2;
  bool debug_utils_ = false;
  bool null_descriptor_ = false;
  bool extended_dynamic_state_core_ = false;
  bool mirror_clamp_ = false;
  bool depth_resolve_min_max_ = false;
  bool d24s8_supported_ = true;
  float max_anisotropy_ = 1.0f;
  std::atomic<uint32_t> validation_errors_{0};

  std::atomic<uint64_t> submission_current_{1};
  std::atomic<std::thread::id> owner_thread_{};
  bool in_frame_ = false;
  std::deque<uint64_t> frames_in_flight_;

  // Persistent pipeline cache (DeviceDesc::pipeline_cache_path): a VkPipelineCache started from the file
  // when its header names this device, written back by a worker a few seconds after the last pipeline
  // was created and at destruction.
  void OpenPipelineCache();
  void SavePipelineCache();
  void MaybeSavePipelineCache();
  VkPipelineCache pipeline_cache_ = VK_NULL_HANDLE;
  std::atomic<uint32_t> pipeline_cache_added_{0};
  std::atomic<uint64_t> pipeline_cache_last_add_{0};  // ms (steady clock)
  std::atomic<bool> pipeline_cache_saving_{false};
  std::thread pipeline_cache_thread_;
  std::vector<FrameContext*> free_frames_;
  std::vector<FrameContext*> pending_frames_;
  FrameContext* current_frame_ = nullptr;
  CmdVulkan cmd_;
  TransientRing ring_;

  std::mutex mutex_;  // retired_, VMA-adjacent bookkeeping
  std::vector<Retired> retired_;
  std::vector<RenderPassEntry> render_passes_;
  std::vector<FramebufferEntry> framebuffers_;
  std::unordered_map<std::string, SamplerVulkan*> samplers_;
  Sampler* default_sampler_ = nullptr;
  Buffer* zero_buffer_ = nullptr;
  VkImage null_image_ = VK_NULL_HANDLE;
  VmaAllocation null_image_allocation_ = nullptr;
  VkImageView null_view_ = VK_NULL_HANDLE;
  bool null_image_needs_init_ = false;

  std::vector<VkSemaphore> wait_semaphores_;
  std::vector<VkPipelineStageFlags> wait_stages_;
  std::vector<VkSemaphore> signal_semaphores_;
  std::vector<VkSemaphore> free_semaphores_;
  std::vector<std::pair<VkSemaphore, uint64_t>> pending_semaphores_;
  std::vector<SwapChainVulkan*> swap_chains_;

  // Descriptor set cache (GetDescriptorSet): sets written once per content,
  // kept across frames, freed (back to their pool) when unused for a while.
  // One block (malloc'd, not the game's operator new) per set: the header and
  // its key, so a lookup touches one place.
  struct CachedSet {
    uint32_t hash;
    VkDescriptorSet set;
    VkDescriptorPool pool;
    VkDescriptorSetLayout layout;
    uint64_t last_submission;
    uint64_t last_frame;
    uint32_t key_count;
    uint64_t key[1];  // key_count words
  };
  bool AllocatePersistentSet(VkDescriptorSetLayout layout, VkDescriptorSet* set,
                             VkDescriptorPool* pool);
  void FreeCachedSet(CachedSet* entry, bool deferred);
  void EraseCachedSet(std::unordered_map<uint32_t, CachedSet*>::iterator it);
  std::unordered_map<uint32_t, CachedSet*> set_cache_;
  // Direct-mapped memo in front of the map (hash bits -> entry).
  static constexpr uint32_t kSetMemoSize = 4096;
  CachedSet* set_memo_[kSetMemoSize] = {};
  std::vector<VkDescriptorPool> set_pools_;
  uint32_t set_pool_cursor_ = 0;
  bool set_cache_enabled_ = true;
  uint64_t frame_serial_ = 0;
  uint64_t set_cache_writes_ = 0;
  uint64_t set_cache_hits_ = 0;
  std::atomic<uint64_t> view_serial_{0};

  // Submission thread (deferred mode): replays each frame context's stream,
  // submits, presents, in order.
  struct SubmitJob {
    static constexpr uint32_t kMaxSemaphores = 8;
    FrameContext* frame = nullptr;  // stream to replay and submit, or nullptr
    uint64_t timeline_value = 0;
    uint32_t wait_count = 0;
    uint32_t signal_count = 0;
    VkSemaphore waits[kMaxSemaphores] = {};
    VkPipelineStageFlags wait_stages[kMaxSemaphores] = {};
    VkSemaphore signals[kMaxSemaphores] = {};
    SwapChainVulkan* present = nullptr;  // present after the submit (if any)
    VkSwapchainKHR present_swap_chain = VK_NULL_HANDLE;
    uint32_t present_image = 0;
    VkSemaphore present_wait = VK_NULL_HANDLE;
  };
  void SubmitDirect(VkCommandBuffer cb, const VkSemaphore* waits, const VkPipelineStageFlags* wait_stages,
                    uint32_t wait_count, const VkSemaphore* signals, uint32_t signal_count,
                    uint64_t value);
  void PushSubmitJob(const SubmitJob& job);
  void SubmitThreadMain();
  bool deferred_ = false;
  std::thread submit_thread_;
  std::mutex submit_mutex_;
  std::condition_variable submit_cv_;
  std::condition_variable submit_done_cv_;
  std::deque<SubmitJob> submit_queue_;
  uint64_t submit_pushed_ = 0;
  uint64_t submit_done_ = 0;
  bool submit_exit_ = false;

  // Profiling timestamps (Cmd::WriteTimestamp): kTsFrames slots of
  // kMaxFrameTimestamps queries; a slot is reset at its frame's first
  // timestamp and read when the frame's submission completed.
  static constexpr uint32_t kTsFrames = 8;
  struct TsFrame {
    uint32_t slot;
    uint32_t count;
    uint64_t submission;
    uint64_t serial;
  };
  VkQueryPool ts_pool_ = VK_NULL_HANDLE;
  bool ts_failed_ = false;
  bool ts_slot_reset_ = false;
  uint32_t ts_slot_ = 0;
  uint32_t ts_count_ = 0;
  uint64_t ts_serial_ = 0;
  uint64_t ts_mask_ = ~0ull;
  double ts_frequency_ = 0;
  std::deque<TsFrame> ts_pending_;

  friend class CmdVulkan;
  friend class SwapChainVulkan;
};

class SwapChainVulkan : public SwapChain {
 public:
  uint32_t width() const override { return width_; }
  uint32_t height() const override { return height_; }
  Format format() const override { return format_; }
  bool Resize(uint32_t width, uint32_t height) override;
  Texture* AcquireBackBuffer() override;
  bool Present(uint32_t sync_interval) override;

  bool Create(uint32_t width, uint32_t height, VkPresentModeKHR mode);
  bool Recreate(VkPresentModeKHR present_mode, const char* why);
  void ReleaseImages();
  VkPresentModeKHR ModeFor(uint32_t sync_interval) const;

  DeviceVulkan* device = nullptr;
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  VkSwapchainKHR swap_chain = VK_NULL_HANDLE;
  std::vector<TextureVulkan*> images;
  std::vector<VkSemaphore> render_done;  // per image
  uint32_t width_ = 0;
  uint32_t height_ = 0;
  Format format_ = Format::kUnknown;
  uint32_t buffer_count = 2;
  VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
  bool immediate_supported = false;
  bool mailbox_supported = false;
  uint32_t acquired = ~0u;
  bool out_of_date = false;
  uint32_t recreations = 0;
  // Deferred mode: the submission thread's vkQueuePresentKHR result when it was
  // not VK_SUCCESS (read and cleared at the next Present).
  std::atomic<int> present_result{0};
};

// ===========================================================================
// Device
// ===========================================================================

VKAPI_ATTR VkBool32 VKAPI_CALL DeviceVulkan::DebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* data, void* user) {
  auto* self = static_cast<DeviceVulkan*>(user);
  const bool error = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) != 0;
  if (error) ++self->validation_errors_;
  self->log_.Log(error ? LogLevel::kError : LogLevel::kWarning, "Vulkan validation: %s",
                 data->pMessage != nullptr ? data->pMessage : "?");
  return VK_FALSE;
}

bool DeviceVulkan::CreateInstance() {
  if (volkInitialize() != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "no Vulkan loader (vulkan-1) found");
    return false;
  }
  uint32_t loader_version = VK_API_VERSION_1_0;
  if (vkEnumerateInstanceVersion != nullptr) vkEnumerateInstanceVersion(&loader_version);
  if (loader_version < VK_API_VERSION_1_2) {
    log_.Log(LogLevel::kError, "the Vulkan loader is older than 1.2");
    return false;
  }
  api_version_ = std::min<uint32_t>(loader_version, VK_API_VERSION_1_3);

  uint32_t ext_count = 0;
  vkEnumerateInstanceExtensionProperties(nullptr, &ext_count, nullptr);
  std::vector<VkExtensionProperties> exts(ext_count);
  vkEnumerateInstanceExtensionProperties(nullptr, &ext_count, exts.data());
  auto has_ext = [&](const char* name) {
    for (const auto& e : exts) {
      if (std::strcmp(e.extensionName, name) == 0) return true;
    }
    return false;
  };
  std::vector<const char*> enabled;
  if (has_ext(VK_KHR_SURFACE_EXTENSION_NAME)) enabled.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
#ifdef _WIN32
  if (has_ext(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)) {
    enabled.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
  }
#else
  // Whatever window system the surface will come from (SDL3, the owner's
  // create_vk_surface callback): every surface extension the loader has.
  // VK_EXT_headless_surface: SDL's "offscreen" video driver (test runs without a display).
  for (const char* name : {"VK_KHR_xlib_surface", "VK_KHR_xcb_surface", "VK_KHR_wayland_surface",
                           "VK_KHR_android_surface", "VK_EXT_headless_surface"}) {
    if (has_ext(name)) enabled.push_back(name);
  }
#endif
  for (uint32_t i = 0; i < desc_.vk_instance_extension_count; ++i) {
    const char* name = desc_.vk_instance_extensions[i];
    if (name == nullptr) continue;
    bool already = false;
    for (const char* e : enabled) already = already || std::strcmp(e, name) == 0;
    if (already) continue;
    if (has_ext(name)) {
      enabled.push_back(name);
    } else {
      log_.Log(LogLevel::kWarning, "instance extension %s is not available", name);
    }
  }
  debug_utils_ = has_ext(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  if (debug_utils_) enabled.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

  std::vector<const char*> layers;
  if (desc_.debug) {
    uint32_t layer_count = 0;
    vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
    std::vector<VkLayerProperties> props(layer_count);
    vkEnumerateInstanceLayerProperties(&layer_count, props.data());
    for (const auto& p : props) {
      if (std::strcmp(p.layerName, "VK_LAYER_KHRONOS_validation") == 0) {
        layers.push_back("VK_LAYER_KHRONOS_validation");
      }
    }
    if (layers.empty()) {
      log_.Log(LogLevel::kWarning,
               "VK_LAYER_KHRONOS_validation is not installed; running without validation");
    }
  }

  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "Skate";
  app.pEngineName = "sk8rhi";
  app.apiVersion = api_version_;
  VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  info.pApplicationInfo = &app;
  info.enabledExtensionCount = uint32_t(enabled.size());
  info.ppEnabledExtensionNames = enabled.data();
  info.enabledLayerCount = uint32_t(layers.size());
  info.ppEnabledLayerNames = layers.data();
  if (vkCreateInstance(&info, nullptr, &instance_) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "vkCreateInstance failed");
    return false;
  }
  volkLoadInstance(instance_);
  if (debug_utils_ && !layers.empty()) {
    VkDebugUtilsMessengerCreateInfoEXT messenger{
        VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    messenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    messenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    messenger.pfnUserCallback = &DeviceVulkan::DebugCallback;
    messenger.pUserData = this;
    vkCreateDebugUtilsMessengerEXT(instance_, &messenger, nullptr, &messenger_);
  }
  return true;
}

bool DeviceVulkan::PickDevice() {
  uint32_t count = 0;
  vkEnumeratePhysicalDevices(instance_, &count, nullptr);
  std::vector<VkPhysicalDevice> devices(count);
  vkEnumeratePhysicalDevices(instance_, &count, devices.data());
  int best_score = -1;
  for (VkPhysicalDevice pd : devices) {
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(pd, &props);
    if (props.apiVersion < VK_API_VERSION_1_2) continue;
    uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &qcount, nullptr);
    std::vector<VkQueueFamilyProperties> families(qcount);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &qcount, families.data());
    int family = -1;
    for (uint32_t i = 0; i < qcount; ++i) {
      if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
#ifdef _WIN32
        if (!vkGetPhysicalDeviceWin32PresentationSupportKHR ||
            vkGetPhysicalDeviceWin32PresentationSupportKHR(pd, i)) {
          family = int(i);
          break;
        }
#else
        family = int(i);
        break;
#endif
      }
    }
    if (family < 0) continue;
    const int score = props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU     ? 3
                      : props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2
                                                                                   : 1;
    if (score > best_score) {
      best_score = score;
      physical_ = pd;
      queue_family_ = uint32_t(family);
      adapter_name_ = props.deviceName;
      api_version_ = std::min(api_version_, props.apiVersion);
    }
  }
  if (physical_ == VK_NULL_HANDLE) {
    log_.Log(LogLevel::kError, "no Vulkan 1.2 device with a graphics + present queue");
    return false;
  }

  uint32_t ext_count = 0;
  vkEnumerateDeviceExtensionProperties(physical_, nullptr, &ext_count, nullptr);
  std::vector<VkExtensionProperties> exts(ext_count);
  vkEnumerateDeviceExtensionProperties(physical_, nullptr, &ext_count, exts.data());
  auto has_ext = [&](const char* name) {
    for (const auto& e : exts) {
      if (std::strcmp(e.extensionName, name) == 0) return true;
    }
    return false;
  };
  std::vector<const char*> enabled = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  const bool robustness2 = has_ext(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
  if (robustness2) enabled.push_back(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
  extended_dynamic_state_core_ = api_version_ >= VK_API_VERSION_1_3;
  if (!extended_dynamic_state_core_) {
    if (!has_ext(VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME)) {
      log_.Log(LogLevel::kError, "needs Vulkan 1.3 or VK_EXT_extended_dynamic_state");
      return false;
    }
    enabled.push_back(VK_EXT_EXTENDED_DYNAMIC_STATE_EXTENSION_NAME);
  }

  // Features.
  VkPhysicalDeviceRobustness2FeaturesEXT robust{
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
  VkPhysicalDeviceExtendedDynamicStateFeaturesEXT eds{
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT};
  VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
  VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
  f2.pNext = &f12;
  void** tail = &f12.pNext;
  if (extended_dynamic_state_core_) {
    *tail = &f13;
    tail = &f13.pNext;
  } else {
    *tail = &eds;
    tail = &eds.pNext;
  }
  if (robustness2) {
    *tail = &robust;
    tail = &robust.pNext;
  }
  vkGetPhysicalDeviceFeatures2(physical_, &f2);
  if (!f12.timelineSemaphore) {
    log_.Log(LogLevel::kError, "timeline semaphores are not supported");
    return false;
  }
  VkPhysicalDeviceFeatures enable{};
  enable.samplerAnisotropy = f2.features.samplerAnisotropy;
  enable.independentBlend = f2.features.independentBlend;
  enable.fillModeNonSolid = f2.features.fillModeNonSolid;
  enable.depthClamp = f2.features.depthClamp;
  enable.depthBiasClamp = f2.features.depthBiasClamp;
  enable.textureCompressionBC = f2.features.textureCompressionBC;
  enable.alphaToOne = VK_FALSE;
  VkPhysicalDeviceVulkan12Features e12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
  e12.timelineSemaphore = VK_TRUE;
  e12.samplerMirrorClampToEdge = f12.samplerMirrorClampToEdge;
  mirror_clamp_ = f12.samplerMirrorClampToEdge != VK_FALSE;
  VkPhysicalDeviceVulkan13Features e13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  VkPhysicalDeviceExtendedDynamicStateFeaturesEXT eeds{
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT};
  VkPhysicalDeviceRobustness2FeaturesEXT erobust{
      VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
  void* chain = &e12;
  void** etail = &e12.pNext;
  if (extended_dynamic_state_core_) {
    *etail = &e13;
    etail = &e13.pNext;
  } else {
    eeds.extendedDynamicState = VK_TRUE;
    *etail = &eeds;
    etail = &eeds.pNext;
  }
  if (robustness2 && robust.nullDescriptor) {
    erobust.nullDescriptor = VK_TRUE;
    null_descriptor_ = true;
    *etail = &erobust;
    etail = &erobust.pNext;
  }
  max_anisotropy_ = 1.0f;
  if (enable.samplerAnisotropy) {
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical_, &props);
    max_anisotropy_ = props.limits.maxSamplerAnisotropy;
  }
  {
    VkPhysicalDeviceDepthStencilResolveProperties resolve{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_STENCIL_RESOLVE_PROPERTIES};
    VkPhysicalDeviceProperties2 props2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    props2.pNext = &resolve;
    vkGetPhysicalDeviceProperties2(physical_, &props2);
    depth_resolve_min_max_ = (resolve.supportedDepthResolveModes & VK_RESOLVE_MODE_MIN_BIT) &&
                             (resolve.supportedDepthResolveModes & VK_RESOLVE_MODE_MAX_BIT);
  }
  {
    VkFormatProperties fp;
    vkGetPhysicalDeviceFormatProperties(physical_, VK_FORMAT_D24_UNORM_S8_UINT, &fp);
    d24s8_supported_ =
        (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0;
  }

  const float priority = 1.0f;
  VkDeviceQueueCreateInfo qinfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qinfo.queueFamilyIndex = queue_family_;
  qinfo.queueCount = 1;
  qinfo.pQueuePriorities = &priority;
  VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  info.pNext = chain;
  info.queueCreateInfoCount = 1;
  info.pQueueCreateInfos = &qinfo;
  info.enabledExtensionCount = uint32_t(enabled.size());
  info.ppEnabledExtensionNames = enabled.data();
  info.pEnabledFeatures = &enable;
  if (vkCreateDevice(physical_, &info, nullptr, &device_) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "vkCreateDevice failed");
    return false;
  }
  volkLoadDevice(device_);
  vkGetDeviceQueue(device_, queue_family_, 0, &queue_);
  return true;
}

bool DeviceVulkan::Initialize() {
  if (!CreateInstance() || !PickDevice()) return false;

  VmaAllocatorCreateInfo ainfo{};
  ainfo.physicalDevice = physical_;
  ainfo.device = device_;
  ainfo.instance = instance_;
  ainfo.vulkanApiVersion = api_version_;
  VmaVulkanFunctions functions{};
  vmaImportVulkanFunctionsFromVolk(&ainfo, &functions);
  ainfo.pVulkanFunctions = &functions;
  if (vmaCreateAllocator(&ainfo, &allocator_) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "vmaCreateAllocator failed");
    return false;
  }

  VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
  type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
  type.initialValue = 0;
  VkSemaphoreCreateInfo sinfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  sinfo.pNext = &type;
  if (vkCreateSemaphore(device_, &sinfo, nullptr, &timeline_) != VK_SUCCESS) return false;

  cmd_.device = this;
  // Every page keeps 64 KB free at its end: a dynamic uniform buffer
  // descriptor has a fixed range from its dynamic offset.
  ring_.Initialize(this, desc_.transient_page_size, 65536);
  owner_thread_.store(std::this_thread::get_id());
  if (!CreateDefaults()) return false;
  OpenPipelineCache();
  // RHI_VK_SET_CACHE=0: descriptor sets written per change, no content cache (A/B checks).
  if (const char* e = std::getenv("RHI_VK_SET_CACHE")) set_cache_enabled_ = std::atoi(e) != 0;
  // RHI_VK_SUBMIT_THREAD=0: record, submit and present on the owner thread.
  deferred_ = true;
  if (const char* e = std::getenv("RHI_VK_SUBMIT_THREAD")) deferred_ = std::atoi(e) != 0;
  if (deferred_) submit_thread_ = std::thread([this] { SubmitThreadMain(); });
  log_.Log(LogLevel::kInfo, "Vulkan %u.%u device on \"%s\"%s%s", VK_API_VERSION_MAJOR(api_version_),
           VK_API_VERSION_MINOR(api_version_), adapter_name_.c_str(),
           messenger_ != VK_NULL_HANDLE ? ", validation on" : "",
           sizeof(void*) == 4 ? ", 32-bit process" : "");
  return true;
}

bool DeviceVulkan::CreateDefaults() {
  default_sampler_ = CreateSampler(SamplerDesc{});
  BufferDesc zero;
  zero.size = 65536;
  zero.heap = HeapKind::kUpload;
  zero_buffer_ = CreateBuffer(zero);
  if (default_sampler_ == nullptr || zero_buffer_ == nullptr) return false;
  std::memset(Map(zero_buffer_), 0, 65536);
  if (!null_descriptor_) {
    // A 1x1 zero texture stands in for null descriptors (2D views only).
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = VK_FORMAT_R8G8B8A8_UNORM;
    info.extent = {1, 1, 1};
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VmaAllocationCreateInfo ainfo{};
    ainfo.usage = VMA_MEMORY_USAGE_AUTO;
    if (vmaCreateImage(allocator_, &info, &ainfo, &null_image_, &null_image_allocation_,
                       nullptr) != VK_SUCCESS) {
      return false;
    }
    VkImageViewCreateInfo vinfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vinfo.image = null_image_;
    vinfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vinfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    vinfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCreateImageView(device_, &vinfo, nullptr, &null_view_);
    null_image_needs_init_ = true;
  }
  return true;
}

DeviceVulkan::~DeviceVulkan() {
  if (device_ != VK_NULL_HANDLE) {
    if (in_frame_) EndFrame();
    WaitIdle();
    if (submit_thread_.joinable()) {
      {
        std::lock_guard<std::mutex> lock(submit_mutex_);
        submit_exit_ = true;
      }
      submit_cv_.notify_all();
      submit_thread_.join();
    }
    vkDeviceWaitIdle(device_);
    while (!swap_chains_.empty()) DestroySwapChain(swap_chains_.back());
    ring_.Shutdown();
    DestroyDeferred(zero_buffer_);
    DrainRetired(~0ull);
    if (pipeline_cache_thread_.joinable()) pipeline_cache_thread_.join();
    if (pipeline_cache_ != VK_NULL_HANDLE) {
      if (pipeline_cache_added_.load() != 0) SavePipelineCache();
      vkDestroyPipelineCache(device_, pipeline_cache_, nullptr);
    }
    for (auto& entry : samplers_) {
      vkDestroySampler(device_, entry.second->sampler, nullptr);
      delete entry.second;
    }
    for (auto& entry : set_cache_) std::free(entry.second);
    set_cache_.clear();
    for (VkDescriptorPool pool : set_pools_) vkDestroyDescriptorPool(device_, pool, nullptr);
    set_pools_.clear();
    for (auto& entry : framebuffers_) vkDestroyFramebuffer(device_, entry.framebuffer, nullptr);
    for (auto& entry : render_passes_) vkDestroyRenderPass(device_, entry.pass, nullptr);
    std::vector<FrameContext*> frames = free_frames_;
    frames.insert(frames.end(), pending_frames_.begin(), pending_frames_.end());
    for (FrameContext* f : frames) {
      for (VkDescriptorPool pool : f->descriptor_pools) vkDestroyDescriptorPool(device_, pool, nullptr);
      vkDestroyCommandPool(device_, f->pool, nullptr);
      delete f;
    }
    for (VkSemaphore s : free_semaphores_) vkDestroySemaphore(device_, s, nullptr);
    for (auto& p : pending_semaphores_) vkDestroySemaphore(device_, p.first, nullptr);
    if (null_view_ != VK_NULL_HANDLE) vkDestroyImageView(device_, null_view_, nullptr);
    if (null_image_ != VK_NULL_HANDLE) {
      vmaDestroyImage(allocator_, null_image_, null_image_allocation_);
    }
    if (timeline_ != VK_NULL_HANDLE) vkDestroySemaphore(device_, timeline_, nullptr);
    if (ts_pool_ != VK_NULL_HANDLE) vkDestroyQueryPool(device_, ts_pool_, nullptr);
    if (allocator_ != nullptr) vmaDestroyAllocator(allocator_);
    vkDestroyDevice(device_, nullptr);
  }
  if (messenger_ != VK_NULL_HANDLE) vkDestroyDebugUtilsMessengerEXT(instance_, messenger_, nullptr);
  if (instance_ != VK_NULL_HANDLE) vkDestroyInstance(instance_, nullptr);
}

void DeviceVulkan::AcquireThreadOwnership() {
  owner_thread_.store(std::this_thread::get_id(), std::memory_order_release);
}

Buffer* DeviceVulkan::CreateBuffer(const BufferDesc& desc) {
  ScopedEvent event_timer(Event::kBuffer);
  VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  info.size = std::max<uint64_t>(desc.size, 4);
  info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT |
               VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
               VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
  VmaAllocationCreateInfo ainfo{};
  ainfo.usage = VMA_MEMORY_USAGE_AUTO;
  if (desc.heap == HeapKind::kUpload) {
    ainfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                  VMA_ALLOCATION_CREATE_MAPPED_BIT;
  } else if (desc.heap == HeapKind::kReadback) {
    ainfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
  } else {
    ainfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
  }
  auto* buffer = new BufferVulkan();
  VmaAllocationInfo allocated{};
  if (vmaCreateBuffer(allocator_, &info, &ainfo, &buffer->buffer, &buffer->allocation,
                      &allocated) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "buffer creation failed (%llu bytes)",
             static_cast<unsigned long long>(desc.size));
    delete buffer;
    return nullptr;
  }
  buffer->mapping = allocated.pMappedData;
  buffer->size_ = desc.size;
  buffer->heap = desc.heap;
  return buffer;
}

Texture* DeviceVulkan::CreateTexture(const TextureDesc& desc) {
  ScopedEvent event_timer(Event::kTexture);
  const FormatInfo info = GetFormatInfo(desc.format);
  const VkFormat format = info.depth ? DepthFormat(desc.format) : ToVkFormat(desc.format);
  if (format == VK_FORMAT_UNDEFINED) {
    log_.Log(LogLevel::kError, "texture format %u has no Vulkan equivalent", uint32_t(desc.format));
    return nullptr;
  }
  VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ci.imageType = desc.kind == TextureKind::k3D ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
  ci.format = format;
  ci.extent = {desc.width, desc.height, desc.kind == TextureKind::k3D ? desc.depth : 1};
  ci.mipLevels = desc.mip_levels;
  ci.arrayLayers = desc.kind == TextureKind::kCube ? 6 : 1;
  ci.samples = VkSampleCountFlagBits(desc.sample_count);
  ci.tiling = VK_IMAGE_TILING_OPTIMAL;
  ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
             VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  if (desc.usage & kTextureUsageRenderTarget) ci.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  if (desc.usage & kTextureUsageDepthStencil) {
    ci.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
  }
  if (desc.kind == TextureKind::kCube) ci.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
  if (desc.kind == TextureKind::k3D && (desc.usage & kTextureUsageRenderTarget)) {
    ci.flags |= VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT;
  }
  if (desc.usage & kTextureUsageFormatCast) ci.flags |= VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
  ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VmaAllocationCreateInfo ainfo{};
  ainfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
  if (desc.usage & (kTextureUsageRenderTarget | kTextureUsageDepthStencil)) {
    ainfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
  }
  auto* texture = new TextureVulkan();
  if (vmaCreateImage(allocator_, &ci, &ainfo, &texture->image, &texture->allocation, nullptr) !=
      VK_SUCCESS) {
    log_.Log(LogLevel::kError, "texture creation failed (%ux%u %s x%u)", desc.width, desc.height,
             info.name, desc.sample_count);
    delete texture;
    return nullptr;
  }
  texture->vk_format = format;
  texture->aspect = FullAspect(desc.format);
  texture->desc_ = desc;
  // The logical state is the initial state; the actual layout is UNDEFINED
  // until the first use, where the back end transitions it (contents of a
  // new image are undefined in either API).
  texture->state_ = desc.initial_state;
  texture->layout = VK_IMAGE_LAYOUT_UNDEFINED;
  return texture;
}

void DeviceVulkan::DestroyDeferred(Buffer* buffer) {
  if (buffer == nullptr) return;
  auto* b = static_cast<BufferVulkan*>(buffer);
  VkBuffer handle = b->buffer;
  VmaAllocation allocation = b->allocation;
  VmaAllocator allocator = allocator_;
  delete b;
  Retire([allocator, handle, allocation] { vmaDestroyBuffer(allocator, handle, allocation); });
}

void DeviceVulkan::DestroyDeferred(Texture* texture) {
  if (texture == nullptr) return;
  auto* t = static_cast<TextureVulkan*>(texture);
  if (t->is_back_buffer) return;
  cmd_.ForgetTexture(t);
  std::vector<VkImageView> views;
  for (const auto& v : t->attachment_views) views.push_back(v.view);
  RetireFramebuffers(views);
  VkImage image = t->image;
  VmaAllocation allocation = t->allocation;
  VmaAllocator allocator = allocator_;
  VkDevice device = device_;
  delete t;
  Retire([allocator, device, image, allocation, views] {
    for (VkImageView v : views) vkDestroyImageView(device, v, nullptr);
    vmaDestroyImage(allocator, image, allocation);
  });
}

void DeviceVulkan::DestroyDeferred(TextureView* view) {
  if (view == nullptr) return;
  auto* v = static_cast<TextureViewVulkan*>(view);
  cmd_.ForgetView(v);
  VkImageView handle = v->view;
  VkDevice device = device_;
  delete v;
  Retire([device, handle] { vkDestroyImageView(device, handle, nullptr); });
}

void DeviceVulkan::DestroyDeferred(Pipeline* pipeline) {
  if (pipeline == nullptr) return;
  auto* p = static_cast<PipelineVulkan*>(pipeline);
  VkPipeline handle = p->pipeline;
  VkDevice device = device_;
  delete p;
  Retire([device, handle] { vkDestroyPipeline(device, handle, nullptr); });
}

void DeviceVulkan::DestroyDeferred(Shader* shader) {
  if (shader == nullptr) return;
  auto* s = static_cast<ShaderVulkan*>(shader);
  // Pipelines keep nothing of the module: it can go at once.
  vkDestroyShaderModule(device_, s->module, nullptr);
  delete s;
}

void DeviceVulkan::DestroyDeferred(BindingLayout* layout) {
  if (layout == nullptr) return;
  auto* l = static_cast<BindingLayoutVulkan*>(layout);
  cmd_.ForgetLayout(l);
  ForgetDescriptorLayout(l);
  VkPipelineLayout pl = l->pipeline_layout;
  std::vector<VkDescriptorSetLayout> sets(l->set_layouts, l->set_layouts + l->set_count);
  VkDevice device = device_;
  delete l;
  Retire([device, pl, sets] {
    vkDestroyPipelineLayout(device, pl, nullptr);
    for (VkDescriptorSetLayout s : sets) vkDestroyDescriptorSetLayout(device, s, nullptr);
  });
}

TextureView* DeviceVulkan::CreateTextureView(Texture* texture, const TextureViewDesc& desc) {
  CheckOwner();
  ScopedEvent event_timer(Event::kTextureView);
  auto* t = static_cast<TextureVulkan*>(texture);
  const FormatInfo info = GetFormatInfo(t->desc_.format);
  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = t->image;
  switch (desc.dimension) {
    case ViewDimension::kCube: vi.viewType = VK_IMAGE_VIEW_TYPE_CUBE; break;
    case ViewDimension::k3D: vi.viewType = VK_IMAGE_VIEW_TYPE_3D; break;
    default: vi.viewType = VK_IMAGE_VIEW_TYPE_2D; break;
  }
  vi.format = (!info.depth && desc.format != Format::kUnknown) ? ToVkFormat(desc.format)
                                                               : t->vk_format;
  vi.components = {ToVkSwizzle(desc.swizzle[0]), ToVkSwizzle(desc.swizzle[1]),
                   ToVkSwizzle(desc.swizzle[2]), ToVkSwizzle(desc.swizzle[3])};
  if (t->desc_.format == Format::kB8G8R8X8_UNORM ||
      t->desc_.format == Format::kB8G8R8X8_UNORM_SRGB) {
    // No X8 format in Vulkan: alpha reads as one (design 2.2).
    for (VkComponentSwizzle* c : {&vi.components.r, &vi.components.g, &vi.components.b,
                                  &vi.components.a}) {
      if (*c == VK_COMPONENT_SWIZZLE_A) *c = VK_COMPONENT_SWIZZLE_ONE;
    }
  }
  vi.subresourceRange.aspectMask =
      !info.depth ? VK_IMAGE_ASPECT_COLOR_BIT
      : desc.aspect == ViewAspect::kStencil ? VK_IMAGE_ASPECT_STENCIL_BIT
                                            : VK_IMAGE_ASPECT_DEPTH_BIT;
  vi.subresourceRange.baseMipLevel = desc.base_mip;
  vi.subresourceRange.levelCount =
      desc.mip_levels == ~0u ? t->desc_.mip_levels - desc.base_mip : desc.mip_levels;
  vi.subresourceRange.layerCount = desc.dimension == ViewDimension::kCube ? 6 : 1;
  auto* view = new TextureViewVulkan();
  view->texture = t;
  view->serial = NextViewSerial();
  if (vkCreateImageView(device_, &vi, nullptr, &view->view) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "image view creation failed");
    delete view;
    return nullptr;
  }
  return view;
}

Sampler* DeviceVulkan::CreateSampler(const SamplerDesc& desc) {
  char key[128];
  const int n = std::snprintf(key, sizeof(key), "%u %u %u %u %u %u %u %u %a %a %a",
                              uint32_t(desc.min_filter), uint32_t(desc.mag_filter),
                              uint32_t(desc.mip_filter), desc.max_anisotropy,
                              uint32_t(desc.address_u), uint32_t(desc.address_v),
                              uint32_t(desc.address_w), uint32_t(desc.border), desc.mip_lod_bias,
                              desc.min_lod, desc.max_lod);
  std::string k(key, size_t(n));
  auto it = samplers_.find(k);
  if (it != samplers_.end()) return it->second;
  VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  si.magFilter = desc.mag_filter == Filter::kLinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
  si.minFilter = desc.min_filter == Filter::kLinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
  si.mipmapMode = desc.mip_filter == MipFilter::kLinear ? VK_SAMPLER_MIPMAP_MODE_LINEAR
                                                        : VK_SAMPLER_MIPMAP_MODE_NEAREST;
  si.addressModeU = ToVkAddress(desc.address_u, mirror_clamp_);
  si.addressModeV = ToVkAddress(desc.address_v, mirror_clamp_);
  si.addressModeW = ToVkAddress(desc.address_w, mirror_clamp_);
  si.mipLodBias = desc.mip_lod_bias;
  si.anisotropyEnable = desc.max_anisotropy > 1 && max_anisotropy_ > 1.0f;
  si.maxAnisotropy = std::min(float(desc.max_anisotropy), max_anisotropy_);
  si.minLod = desc.min_lod;
  // "Mip filter none" = the top level only (design 2.4: maxLod 0.25).
  si.maxLod = desc.mip_filter == MipFilter::kNone ? 0.25f : desc.max_lod;
  si.borderColor = desc.border == BorderColor::kOpaqueWhite   ? VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE
                   : desc.border == BorderColor::kOpaqueBlack ? VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK
                                                              : VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
  auto* sampler = new SamplerVulkan();
  if (vkCreateSampler(device_, &si, nullptr, &sampler->sampler) != VK_SUCCESS) {
    delete sampler;
    return default_sampler_;
  }
  samplers_.emplace(std::move(k), sampler);
  return sampler;
}

BindingLayout* DeviceVulkan::CreateBindingLayout(const BindingLayoutDesc& desc) {
  CheckOwner();
  auto* layout = new BindingLayoutVulkan();
  layout->param_count = desc.param_count;
  std::vector<VkDescriptorSetLayoutBinding> bindings[BindingLayoutVulkan::kMaxSets];
  for (uint32_t i = 0; i < desc.param_count; ++i) {
    const BindingParamDesc& p = desc.params[i];
    layout->params[i] = p;
    if (p.vk_set >= BindingLayoutVulkan::kMaxSets) {
      log_.Log(LogLevel::kError, "binding parameter %u: vk_set %u out of range", i, p.vk_set);
      delete layout;
      return nullptr;
    }
    layout->set_count = std::max(layout->set_count, p.vk_set + 1);
    VkDescriptorSetLayoutBinding b{};
    b.binding = p.vk_binding;
    b.stageFlags = p.visibility == Visibility::kVertex  ? VK_SHADER_STAGE_VERTEX_BIT
                   : p.visibility == Visibility::kPixel ? VK_SHADER_STAGE_FRAGMENT_BIT
                                                        : VK_SHADER_STAGE_ALL_GRAPHICS;
    switch (p.kind) {
      case BindingParamKind::kConstantBuffer:
        b.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        b.descriptorCount = 1;
        layout->ubo_count[p.vk_set] += 1;
        break;
      case BindingParamKind::kTextureTable:
      case BindingParamKind::kSamplerTable:
        // One binding per entry (design 5.3: t<n> -> binding base + n), the
        // form dxc's -fvk-bind-register gives each register; an arrayed
        // binding would not match those shaders.
        b.descriptorType = p.kind == BindingParamKind::kTextureTable
                               ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
                               : VK_DESCRIPTOR_TYPE_SAMPLER;
        b.descriptorCount = 1;
        for (uint32_t e = 0; e < p.count; ++e) {
          b.binding = p.vk_binding + e;
          bindings[p.vk_set].push_back(b);
        }
        (p.kind == BindingParamKind::kTextureTable ? layout->image_count
                                                   : layout->sampler_count)[p.vk_set] += p.count;
        if (p.kind == BindingParamKind::kTextureTable) layout->texture_set_mask |= 1u << p.vk_set;
        continue;
    }
    bindings[p.vk_set].push_back(b);
  }
  for (uint32_t s = 0; s < layout->set_count; ++s) {
    // Dynamic offsets go in binding order within a set.
    std::vector<std::pair<uint32_t, uint32_t>> ubos;
    for (uint32_t i = 0; i < desc.param_count; ++i) {
      if (desc.params[i].vk_set == s && desc.params[i].kind == BindingParamKind::kConstantBuffer) {
        ubos.emplace_back(desc.params[i].vk_binding, i);
      }
    }
    std::sort(ubos.begin(), ubos.end());
    for (auto& u : ubos) layout->dynamic_params[s].push_back(u.second);
    VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    info.bindingCount = uint32_t(bindings[s].size());
    info.pBindings = bindings[s].data();
    if (vkCreateDescriptorSetLayout(device_, &info, nullptr, &layout->set_layouts[s]) !=
        VK_SUCCESS) {
      log_.Log(LogLevel::kError, "descriptor set layout creation failed");
      delete layout;
      return nullptr;
    }
  }
  VkPipelineLayoutCreateInfo pinfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pinfo.setLayoutCount = layout->set_count;
  pinfo.pSetLayouts = layout->set_layouts;
  if (vkCreatePipelineLayout(device_, &pinfo, nullptr, &layout->pipeline_layout) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "pipeline layout creation failed");
    delete layout;
    return nullptr;
  }
  return layout;
}

Shader* DeviceVulkan::CreateShader(const ShaderDesc& desc) {
  ScopedEvent event_timer(Event::kShader);
  if (desc.spirv == nullptr || desc.spirv_size < 4 || (desc.spirv_size & 3) != 0) {
    log_.Log(LogLevel::kError, "shader %s has no SPIR-V code", desc.name != nullptr ? desc.name : "?");
    return nullptr;
  }
  VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  info.codeSize = desc.spirv_size;
  info.pCode = static_cast<const uint32_t*>(desc.spirv);
  auto* shader = new ShaderVulkan();
  if (desc.entry_point != nullptr) shader->entry = desc.entry_point;
  if (vkCreateShaderModule(device_, &info, nullptr, &shader->module) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "shader module creation failed (%s)", desc.name != nullptr ? desc.name : "?");
    delete shader;
    return nullptr;
  }
  return shader;
}

Pipeline* DeviceVulkan::CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) {
  ScopedEvent event_timer(Event::kPipeline);
  auto* layout = static_cast<BindingLayoutVulkan*>(desc.layout);
  auto* vs = static_cast<ShaderVulkan*>(desc.vs);
  auto* ps = static_cast<ShaderVulkan*>(desc.ps);
  if (layout == nullptr || vs == nullptr || ps == nullptr) return nullptr;

  VkPipelineShaderStageCreateInfo stages[2] = {};
  stages[0].sType = stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
  stages[0].module = vs->module;
  stages[0].pName = vs->entry.c_str();
  stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  stages[1].module = ps->module;
  stages[1].pName = ps->entry.c_str();

  VkVertexInputAttributeDescription attributes[kMaxInputElements];
  VkVertexInputBindingDescription bindings[kMaxVertexStreams];
  uint32_t binding_count = 0;
  bool stream_used[kMaxVertexStreams] = {};
  bool stream_instanced[kMaxVertexStreams] = {};
  const uint32_t element_count = desc.input_elements != nullptr ? desc.input_element_count : 0;
  if (element_count > kMaxInputElements) return nullptr;
  for (uint32_t i = 0; i < element_count; ++i) {
    const InputElementDesc& e = desc.input_elements[i];
    attributes[i].location = e.location;
    attributes[i].binding = e.stream;
    attributes[i].format = ToVkFormat(e.format);
    attributes[i].offset = e.byte_offset;
    if (e.stream < kMaxVertexStreams) {
      stream_used[e.stream] = true;
      stream_instanced[e.stream] = e.per_instance;
    }
  }
  for (uint32_t s = 0; s < kMaxVertexStreams; ++s) {
    if (!stream_used[s]) continue;
    bindings[binding_count].binding = s;
    bindings[binding_count].stride = desc.stream_strides[s];
    bindings[binding_count].inputRate =
        stream_instanced[s] ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
    ++binding_count;
  }
  VkPipelineVertexInputStateCreateInfo vertex_input{
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  vertex_input.vertexBindingDescriptionCount = binding_count;
  vertex_input.pVertexBindingDescriptions = bindings;
  vertex_input.vertexAttributeDescriptionCount = element_count;
  vertex_input.pVertexAttributeDescriptions = attributes;

  VkPipelineInputAssemblyStateCreateInfo ia{
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  // The exact topology is dynamic (extended dynamic state); this names the
  // class.
  ia.topology = desc.topology == TopologyClass::kPoint  ? VK_PRIMITIVE_TOPOLOGY_POINT_LIST
                : desc.topology == TopologyClass::kLine ? VK_PRIMITIVE_TOPOLOGY_LINE_STRIP
                                                        : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
  ia.primitiveRestartEnable = desc.strip_cut != StripCut::kNone;

  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1;
  vp.scissorCount = 1;

  VkPipelineRasterizationStateCreateInfo rs{
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.depthClampEnable = !desc.raster.depth_clip;
  rs.polygonMode = desc.raster.fill == FillMode::kWireframe ? VK_POLYGON_MODE_LINE
                   : desc.raster.fill == FillMode::kPoint   ? VK_POLYGON_MODE_POINT
                                                            : VK_POLYGON_MODE_FILL;
  rs.cullMode = desc.raster.cull == CullMode::kFront  ? VK_CULL_MODE_FRONT_BIT
                : desc.raster.cull == CullMode::kBack ? VK_CULL_MODE_BACK_BIT
                                                      : VK_CULL_MODE_NONE;
  // With the negative-height viewport, screen-space winding is D3D's.
  rs.frontFace = desc.raster.front_ccw ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
  rs.depthBiasEnable = desc.raster.depth_bias != 0 || desc.raster.slope_scaled_depth_bias != 0.0f;
  rs.depthBiasConstantFactor = float(desc.raster.depth_bias);
  rs.depthBiasClamp = desc.raster.depth_bias_clamp;
  rs.depthBiasSlopeFactor = desc.raster.slope_scaled_depth_bias;
  rs.lineWidth = 1.0f;

  VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  ms.rasterizationSamples = VkSampleCountFlagBits(desc.sample_count);
  const VkSampleMask sample_mask = desc.sample_mask;
  ms.pSampleMask = &sample_mask;
  ms.alphaToCoverageEnable = desc.blend.alpha_to_coverage;

  const DepthStencilStateDesc& d = desc.depth_stencil;
  VkPipelineDepthStencilStateCreateInfo ds{
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  ds.depthTestEnable = d.depth_test || d.depth_write;
  ds.depthWriteEnable = d.depth_write;
  ds.depthCompareOp = d.depth_test ? ToVkCompare(d.depth_func) : VK_COMPARE_OP_ALWAYS;
  ds.stencilTestEnable = d.stencil_enable;
  auto face = [&](const StencilFaceDesc& f) {
    VkStencilOpState s{};
    s.failOp = ToVkStencilOp(f.fail);
    s.passOp = ToVkStencilOp(f.pass);
    s.depthFailOp = ToVkStencilOp(f.depth_fail);
    s.compareOp = ToVkCompare(f.func);
    s.compareMask = d.stencil_read_mask;
    s.writeMask = d.stencil_write_mask;
    return s;
  };
  ds.front = face(d.front);
  ds.back = face(d.back);

  VkPipelineColorBlendAttachmentState attachments[kMaxRenderTargets] = {};
  for (uint32_t i = 0; i < desc.rt_count && i < kMaxRenderTargets; ++i) {
    // Without independent blend every target uses target 0's state.
    const BlendTargetDesc& t = desc.blend.targets[i];
    attachments[i].blendEnable = t.enable;
    attachments[i].srcColorBlendFactor = ToVkBlend(t.src);
    attachments[i].dstColorBlendFactor = ToVkBlend(t.dst);
    attachments[i].colorBlendOp = ToVkBlendOp(t.op);
    attachments[i].srcAlphaBlendFactor = ToVkBlend(t.src_alpha);
    attachments[i].dstAlphaBlendFactor = ToVkBlend(t.dst_alpha);
    attachments[i].alphaBlendOp = ToVkBlendOp(t.op_alpha);
    attachments[i].colorWriteMask = t.write_mask;
  }
  VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = desc.rt_count;
  cb.pAttachments = attachments;

  VkDynamicState dynamic_states[] = {
      VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_STENCIL_REFERENCE,
      VK_DYNAMIC_STATE_BLEND_CONSTANTS, VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY};
  VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dyn.dynamicStateCount = uint32_t(std::size(dynamic_states));
  dyn.pDynamicStates = dynamic_states;

  VkFormat color_formats[kMaxRenderTargets];
  for (uint32_t i = 0; i < desc.rt_count && i < kMaxRenderTargets; ++i) {
    color_formats[i] = ToVkFormat(desc.rt_formats[i]);
  }
  // Render-pass compatibility ignores load / store ops and layouts; one
  // pass per format set stands for all.
  VkRenderPass pass = GetRenderPass(desc.rt_count, color_formats,
                                    desc.depth_format != Format::kUnknown
                                        ? DepthFormat(desc.depth_format)
                                        : VK_FORMAT_UNDEFINED,
                                    false, desc.sample_count);
  if (pass == VK_NULL_HANDLE) return nullptr;

  VkGraphicsPipelineCreateInfo pi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  pi.stageCount = 2;
  pi.pStages = stages;
  pi.pVertexInputState = &vertex_input;
  pi.pInputAssemblyState = &ia;
  pi.pViewportState = &vp;
  pi.pRasterizationState = &rs;
  pi.pMultisampleState = &ms;
  pi.pDepthStencilState = &ds;
  pi.pColorBlendState = &cb;
  pi.pDynamicState = &dyn;
  pi.layout = layout->pipeline_layout;
  pi.renderPass = pass;
  auto* pipeline = new PipelineVulkan();
  if (vkCreateGraphicsPipelines(device_, pipeline_cache_, 1, &pi, nullptr, &pipeline->pipeline) !=
      VK_SUCCESS) {
    log_.Log(LogLevel::kError, "graphics pipeline creation failed (%s)",
             desc.name != nullptr ? desc.name : "?");
    delete pipeline;
    return nullptr;
  }
  if (pipeline_cache_ != VK_NULL_HANDLE) {
    pipeline_cache_added_.fetch_add(1);
    pipeline_cache_last_add_.store(uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count()));
  }
  return pipeline;
}

uint32_t DeviceVulkan::GetSupportedSampleCount(Format format, uint32_t desired) {
  const FormatInfo info = GetFormatInfo(format);
  VkImageFormatProperties props{};
  const VkFormat vk_format = info.depth ? DepthFormat(format) : ToVkFormat(format);
  if (vkGetPhysicalDeviceImageFormatProperties(
          physical_, vk_format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
          (info.depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
                      : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) |
              VK_IMAGE_USAGE_SAMPLED_BIT,
          0, &props) != VK_SUCCESS) {
    return 1;
  }
  uint32_t count = 1;
  while (count * 2 <= desired) count *= 2;
  while (count > 1 && !(props.sampleCounts & count)) count >>= 1;
  return count;
}

VkImageView DeviceVulkan::GetAttachmentView(TextureVulkan* t, uint32_t mip, uint32_t slice) {
  for (const auto& v : t->attachment_views) {
    if (v.mip == mip && v.slice == slice) return v.view;
  }
  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = t->image;
  vi.viewType = t->desc_.kind == TextureKind::k3D ? VK_IMAGE_VIEW_TYPE_2D_ARRAY
                                                  : VK_IMAGE_VIEW_TYPE_2D;
  vi.format = t->vk_format;
  vi.subresourceRange = {t->aspect, mip, 1, t->desc_.kind == TextureKind::k3D ? 0 : slice, 1};
  VkImageView view = VK_NULL_HANDLE;
  if (vkCreateImageView(device_, &vi, nullptr, &view) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "attachment view creation failed");
    return VK_NULL_HANDLE;
  }
  t->attachment_views.push_back({mip, slice, view});
  return view;
}

VkRenderPass DeviceVulkan::GetRenderPass(uint32_t color_count, const VkFormat* color_formats,
                                         VkFormat depth_format, bool depth_read_only,
                                         uint32_t samples) {
  uint64_t key = Mix(color_count, depth_format);
  for (uint32_t i = 0; i < color_count; ++i) key = Mix(key, color_formats[i]);
  key = Mix(key, samples * 2 + (depth_read_only ? 1 : 0));
  for (const auto& e : render_passes_) {
    if (e.key == key) return e.pass;
  }
  VkAttachmentDescription attachments[kMaxRenderTargets + 1] = {};
  VkAttachmentReference color_refs[kMaxRenderTargets] = {};
  VkAttachmentReference depth_ref = {};
  for (uint32_t i = 0; i < color_count; ++i) {
    VkAttachmentDescription& a = attachments[i];
    a.format = color_formats[i];
    a.samples = VkSampleCountFlagBits(samples);
    a.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    a.initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    a.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color_refs[i] = {i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  }
  uint32_t count = color_count;
  if (depth_format != VK_FORMAT_UNDEFINED) {
    const VkImageLayout layout = depth_read_only ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                                                 : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentDescription& a = attachments[count];
    a.format = depth_format;
    a.samples = VkSampleCountFlagBits(samples);
    a.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    a.stencilStoreOp = a.storeOp;
    a.initialLayout = layout;
    a.finalLayout = layout;
    depth_ref = {count, layout};
    ++count;
  }
  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = color_count;
  subpass.pColorAttachments = color_refs;
  if (depth_format != VK_FORMAT_UNDEFINED) subpass.pDepthStencilAttachment = &depth_ref;

  // External dependencies ordering attachment access between back-to-back
  // passes on the same target (rexglue: D3D12 needs no barrier for
  // consecutive passes in the same resource state).
  const VkPipelineStageFlags stages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | kDepthStages;
  const VkAccessFlags access =
      VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
      VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  VkSubpassDependency deps[2] = {};
  deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
  deps[0].dstSubpass = 0;
  deps[0].srcStageMask = stages;
  deps[0].dstStageMask = stages;
  deps[0].srcAccessMask = access;
  deps[0].dstAccessMask = access;
  deps[1].srcSubpass = 0;
  deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
  deps[1].srcStageMask = stages;
  deps[1].dstStageMask = stages;
  deps[1].srcAccessMask = access;
  deps[1].dstAccessMask = access;

  VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  info.attachmentCount = count;
  info.pAttachments = attachments;
  info.subpassCount = 1;
  info.pSubpasses = &subpass;
  info.dependencyCount = 2;
  info.pDependencies = deps;
  VkRenderPass pass = VK_NULL_HANDLE;
  if (vkCreateRenderPass(device_, &info, nullptr, &pass) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "render pass creation failed");
    return VK_NULL_HANDLE;
  }
  render_passes_.push_back({key, pass});
  return pass;
}

// A pass with no draws whose only work is the depth resolve at its end
// (VK_KHR_depth_stencil_resolve, core in 1.2).
VkRenderPass DeviceVulkan::GetDepthResolvePass(VkFormat format, uint32_t samples,
                                               VkResolveModeFlagBits mode) {
  const uint64_t key = Mix(Mix(0xDE57ull, format), Mix(samples, mode));
  for (const auto& e : render_passes_) {
    if (e.key == key) return e.pass;
  }
  VkAttachmentDescription2 a[2] = {};
  a[0].sType = a[1].sType = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2;
  a[0].format = a[1].format = format;
  a[0].samples = VkSampleCountFlagBits(samples);
  a[0].loadOp = a[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
  a[0].storeOp = a[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
  a[0].initialLayout = a[0].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  a[1].samples = VK_SAMPLE_COUNT_1_BIT;
  a[1].loadOp = a[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  a[1].storeOp = a[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
  a[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  a[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  VkAttachmentReference2 ref[2] = {};
  ref[0].sType = ref[1].sType = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2;
  ref[0].attachment = 0;
  ref[1].attachment = 1;
  ref[0].layout = ref[1].layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  const bool has_stencil = format == VK_FORMAT_D24_UNORM_S8_UINT ||
                           format == VK_FORMAT_D32_SFLOAT_S8_UINT;
  ref[0].aspectMask = ref[1].aspectMask =
      VK_IMAGE_ASPECT_DEPTH_BIT | (has_stencil ? VK_IMAGE_ASPECT_STENCIL_BIT : 0);
  VkSubpassDescriptionDepthStencilResolve resolve{
      VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_DEPTH_STENCIL_RESOLVE};
  resolve.depthResolveMode = mode;
  resolve.stencilResolveMode = has_stencil ? VK_RESOLVE_MODE_SAMPLE_ZERO_BIT : VK_RESOLVE_MODE_NONE;
  resolve.pDepthStencilResolveAttachment = &ref[1];
  VkSubpassDescription2 subpass{VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2};
  subpass.pNext = &resolve;
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.pDepthStencilAttachment = &ref[0];
  VkSubpassDependency2 deps[2] = {};
  for (int i = 0; i < 2; ++i) {
    deps[i].sType = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2;
    deps[i].srcStageMask = deps[i].dstStageMask = kDepthStages;
    deps[i].srcAccessMask = deps[i].dstAccessMask =
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  }
  deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
  deps[0].dstSubpass = 0;
  deps[1].srcSubpass = 0;
  deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
  VkRenderPassCreateInfo2 info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2};
  info.attachmentCount = 2;
  info.pAttachments = a;
  info.subpassCount = 1;
  info.pSubpasses = &subpass;
  info.dependencyCount = 2;
  info.pDependencies = deps;
  VkRenderPass pass = VK_NULL_HANDLE;
  if (vkCreateRenderPass2(device_, &info, nullptr, &pass) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "depth resolve pass creation failed");
    return VK_NULL_HANDLE;
  }
  render_passes_.push_back({key, pass});
  return pass;
}

VkFramebuffer DeviceVulkan::GetFramebuffer(VkRenderPass pass, uint32_t count,
                                           const VkImageView* views, uint32_t width,
                                           uint32_t height) {
  uint64_t key = Mix(uint64_t(pass), Mix(width, height));
  for (uint32_t i = 0; i < count; ++i) key = Mix(key, uint64_t(views[i]));
  for (const auto& e : framebuffers_) {
    if (e.key == key) return e.framebuffer;
  }
  VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
  info.renderPass = pass;
  info.attachmentCount = count;
  info.pAttachments = views;
  info.width = width;
  info.height = height;
  info.layers = 1;
  VkFramebuffer framebuffer = VK_NULL_HANDLE;
  if (vkCreateFramebuffer(device_, &info, nullptr, &framebuffer) != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "framebuffer creation failed");
    return VK_NULL_HANDLE;
  }
  framebuffers_.push_back({key, framebuffer, std::vector<VkImageView>(views, views + count)});
  return framebuffer;
}

void DeviceVulkan::RetireFramebuffers(const std::vector<VkImageView>& views) {
  if (views.empty()) return;
  for (size_t i = 0; i < framebuffers_.size();) {
    bool hit = false;
    for (VkImageView v : framebuffers_[i].views) {
      if (std::find(views.begin(), views.end(), v) != views.end()) hit = true;
    }
    if (hit) {
      VkFramebuffer fb = framebuffers_[i].framebuffer;
      VkDevice device = device_;
      Retire([device, fb] { vkDestroyFramebuffer(device, fb, nullptr); });
      framebuffers_[i] = framebuffers_.back();
      framebuffers_.pop_back();
    } else {
      ++i;
    }
  }
}

bool DeviceVulkan::AllocatePersistentSet(VkDescriptorSetLayout layout, VkDescriptorSet* set,
                                         VkDescriptorPool* pool) {
  VkDescriptorSetAllocateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  info.descriptorSetCount = 1;
  info.pSetLayouts = &layout;
  // The pool that last had room first, then the others (frees open holes),
  // then a new one.
  for (size_t tried = 0; tried < set_pools_.size(); ++tried) {
    const uint32_t index = uint32_t((set_pool_cursor_ + tried) % set_pools_.size());
    info.descriptorPool = set_pools_[index];
    const VkResult result = vkAllocateDescriptorSets(device_, &info, set);
    if (result == VK_SUCCESS) {
      set_pool_cursor_ = index;
      *pool = set_pools_[index];
      return true;
    }
    if (result != VK_ERROR_OUT_OF_POOL_MEMORY && result != VK_ERROR_FRAGMENTED_POOL) return false;
  }
  VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 4096},
                                  {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 16384},
                                  {VK_DESCRIPTOR_TYPE_SAMPLER, 16384}};
  VkDescriptorPoolCreateInfo pinfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  pinfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
  pinfo.maxSets = 1024;
  pinfo.poolSizeCount = 3;
  pinfo.pPoolSizes = sizes;
  VkDescriptorPool created = VK_NULL_HANDLE;
  if (vkCreateDescriptorPool(device_, &pinfo, nullptr, &created) != VK_SUCCESS) return false;
  set_pools_.push_back(created);
  set_pool_cursor_ = uint32_t(set_pools_.size() - 1);
  info.descriptorPool = created;
  if (vkAllocateDescriptorSets(device_, &info, set) != VK_SUCCESS) return false;
  *pool = created;
  return true;
}

void DeviceVulkan::FreeCachedSet(CachedSet* entry, bool deferred) {
  if (entry == nullptr) return;
  CachedSet*& memo = set_memo_[entry->hash & (kSetMemoSize - 1)];
  if (memo == entry) memo = nullptr;
  VkDevice device = device_;
  VkDescriptorPool pool = entry->pool;
  VkDescriptorSet set = entry->set;
  const uint64_t last = entry->last_submission;
  std::free(entry);
  if (set == VK_NULL_HANDLE) return;
  if (deferred && last > CompletedSubmission()) {
    Retire([device, pool, set] { vkFreeDescriptorSets(device, pool, 1, &set); });
  } else {
    vkFreeDescriptorSets(device, pool, 1, &set);
  }
}

void DeviceVulkan::EraseCachedSet(std::unordered_map<uint32_t, CachedSet*>::iterator it) {
  FreeCachedSet(it->second, true);
  set_cache_.erase(it);
}

VkDescriptorSet DeviceVulkan::GetDescriptorSet(const BindingLayoutVulkan* layout, uint32_t set,
                                               const void* param_states, const uint64_t* key,
                                               uint32_t key_count) {
  const uint32_t hash = HashKey(key, key_count);
  const uint64_t submission = CurrentSubmission();
  if (set_cache_enabled_) {
    CachedSet* e = set_memo_[hash & (kSetMemoSize - 1)];
    if (e == nullptr || e->hash != hash) {
      auto it = set_cache_.find(hash);
      e = it != set_cache_.end() ? it->second : nullptr;
    }
    if (e != nullptr) {
      if (e->key_count == key_count && BytesEqual(e->key, key, key_count * sizeof(uint64_t))) {
        e->last_submission = submission;
        e->last_frame = frame_serial_;
        set_memo_[hash & (kSetMemoSize - 1)] = e;
        ++set_cache_hits_;
        return e->set;
      }
      // A hash collision: the old set makes way.
      EraseCachedSet(set_cache_.find(hash));
    }
  }

  VkDescriptorSet ds = VK_NULL_HANDLE;
  VkDescriptorPool pool = VK_NULL_HANDLE;
  if (!AllocatePersistentSet(layout->set_layouts[set], &ds, &pool)) return VK_NULL_HANDLE;
  ++set_cache_writes_;

  // Write every binding of the set from the latched parameter state.
  const auto* params = static_cast<const ParamState*>(param_states);
  VkWriteDescriptorSet writes[kMaxBindingParams * kMaxTableSize];
  VkDescriptorBufferInfo buffer_infos[kMaxBindingParams];
  VkDescriptorImageInfo image_infos[kMaxBindingParams * kMaxTableSize];
  uint32_t write_count = 0, buffer_count = 0, image_count = 0;
  for (uint32_t i = 0; i < layout->param_count; ++i) {
    const BindingParamDesc& p = layout->params[i];
    if (p.vk_set != set) continue;
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = ds;
    w.dstBinding = p.vk_binding;
    w.descriptorCount = 1;
    if (p.kind == BindingParamKind::kConstantBuffer) {
      BufferVulkan* b = params[i].buffer;
      VkDescriptorBufferInfo& bi = buffer_infos[buffer_count++];
      bi.buffer = b != nullptr ? b->buffer : zero_buffer();
      const uint64_t size = b != nullptr ? b->size_ : 65536;
      bi.offset = 0;
      bi.range = std::min<uint64_t>(p.size_bytes, size);
      w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
      w.pBufferInfo = &bi;
      writes[write_count++] = w;
      continue;
    }
    w.descriptorType = p.kind == BindingParamKind::kTextureTable ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
                                                                 : VK_DESCRIPTOR_TYPE_SAMPLER;
    for (uint32_t e = 0; e < p.count; ++e) {
      VkDescriptorImageInfo& ii = image_infos[image_count++];
      ii = VkDescriptorImageInfo{};
      void* entry = params[i].entries[e];
      if (p.kind == BindingParamKind::kTextureTable) {
        auto* v = static_cast<TextureViewVulkan*>(entry);
        ii.imageView = v != nullptr ? v->view : null_image_view();
        ii.imageLayout = v != nullptr ? v->texture->layout : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
      } else {
        ii.sampler = entry != nullptr ? static_cast<SamplerVulkan*>(entry)->sampler : default_sampler();
      }
      w.dstBinding = p.vk_binding + e;
      w.pImageInfo = &ii;
      writes[write_count++] = w;
    }
  }
  vkUpdateDescriptorSets(device_, write_count, writes, 0, nullptr);

  if (!set_cache_enabled_) {
    // RHI_VK_SET_CACHE=0: a set per change, freed when this submission completed.
    VkDevice device = device_;
    Retire([device, pool, ds] { vkFreeDescriptorSets(device, pool, 1, &ds); });
    return ds;
  }
  auto* e = static_cast<CachedSet*>(
      std::malloc(sizeof(CachedSet) + (key_count > 0 ? key_count - 1 : 0) * sizeof(uint64_t)));
  if (e == nullptr) {
    vkFreeDescriptorSets(device_, pool, 1, &ds);
    return VK_NULL_HANDLE;
  }
  e->hash = hash;
  e->set = ds;
  e->pool = pool;
  e->layout = layout->set_layouts[set];
  e->last_submission = submission;
  e->last_frame = frame_serial_;
  e->key_count = key_count;
  std::memcpy(e->key, key, key_count * sizeof(uint64_t));
  set_cache_[hash] = e;
  set_memo_[hash & (kSetMemoSize - 1)] = e;
  return ds;
}

// Once a frame: sets unused for a while go back to their pools (sets of
// destroyed views are never matched again and leave this way).
void DeviceVulkan::SweepDescriptorSets(bool all) {
  static constexpr size_t kSoftLimit = 4096;
  static constexpr uint64_t kIdleFrames = 300;
  if (!all && set_cache_.size() < kSoftLimit && (frame_serial_ & 255) != 0) return;
  const uint64_t completed = CompletedSubmission();
  // Over the limit: anything idle for 8 frames goes, else 300 frames.
  const uint64_t idle = set_cache_.size() >= kSoftLimit ? 8 : kIdleFrames;
  for (auto it = set_cache_.begin(); it != set_cache_.end();) {
    const CachedSet* e = it->second;
    if (all || (e->last_submission <= completed && e->last_frame + idle < frame_serial_)) {
      FreeCachedSet(it->second, true);
      it = set_cache_.erase(it);
    } else {
      ++it;
    }
  }
}

void DeviceVulkan::ForgetDescriptorLayout(const BindingLayoutVulkan* layout) {
  for (auto it = set_cache_.begin(); it != set_cache_.end();) {
    bool used = false;
    for (uint32_t s = 0; s < layout->set_count; ++s) used = used || it->second->layout == layout->set_layouts[s];
    if (used) {
      FreeCachedSet(it->second, true);
      it = set_cache_.erase(it);
    } else {
      ++it;
    }
  }
}

VkSemaphore DeviceVulkan::GetBinarySemaphore() {
  const uint64_t completed = CompletedSubmission();
  for (size_t i = 0; i < pending_semaphores_.size();) {
    if (pending_semaphores_[i].second <= completed) {
      free_semaphores_.push_back(pending_semaphores_[i].first);
      pending_semaphores_[i] = pending_semaphores_.back();
      pending_semaphores_.pop_back();
    } else {
      ++i;
    }
  }
  if (!free_semaphores_.empty()) {
    VkSemaphore s = free_semaphores_.back();
    free_semaphores_.pop_back();
    return s;
  }
  VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  VkSemaphore s = VK_NULL_HANDLE;
  vkCreateSemaphore(device_, &info, nullptr, &s);
  return s;
}

void DeviceVulkan::DrainRetired(uint64_t completed) {
  std::vector<Retired> ready;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t kept = 0;
    for (size_t i = 0; i < retired_.size(); ++i) {
      if (retired_[i].submission <= completed) {
        ready.push_back(std::move(retired_[i]));
      } else {
        if (kept != i) retired_[kept] = std::move(retired_[i]);
        ++kept;
      }
    }
    retired_.resize(kept);
  }
  for (Retired& r : ready) r.fn();
}

void DeviceVulkan::OpenPipelineCache() {
  // RHI_PIPELINE_CACHE=0: no pipeline cache (A/B checks).
  if (const char* e = std::getenv("RHI_PIPELINE_CACHE")) {
    if (std::atoi(e) == 0) return;
  }
  if (desc_.pipeline_cache_path == nullptr || desc_.pipeline_cache_path[0] == 0) return;
  std::vector<uint8_t> data;
  if (FILE* f = std::fopen(desc_.pipeline_cache_path, "rb")) {
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size > 0 && size < (256l << 20)) {
      data.resize(size_t(size));
      if (std::fread(data.data(), 1, data.size(), f) != data.size()) data.clear();
    }
    std::fclose(f);
  }
  // The header (VkPipelineCacheHeaderVersionOne) must name this device and driver build; drivers check
  // it too, but not all of them reliably.
  if (!data.empty()) {
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical_, &props);
    uint32_t header[4] = {};
    bool match = data.size() >= 16 + VK_UUID_SIZE;
    if (match) {
      std::memcpy(header, data.data(), 16);
      match = header[0] >= 16 + VK_UUID_SIZE && header[1] == VK_PIPELINE_CACHE_HEADER_VERSION_ONE &&
              header[2] == props.vendorID && header[3] == props.deviceID &&
              std::memcmp(data.data() + 16, props.pipelineCacheUUID, VK_UUID_SIZE) == 0;
    }
    if (!match) {
      log_.Log(LogLevel::kInfo, "pipeline cache %s is another device's or driver's: starting a new one",
               desc_.pipeline_cache_path);
      data.clear();
    }
  }
  VkPipelineCacheCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
  info.initialDataSize = data.size();
  info.pInitialData = data.empty() ? nullptr : data.data();
  if (vkCreatePipelineCache(device_, &info, nullptr, &pipeline_cache_) != VK_SUCCESS) {
    info.initialDataSize = 0;
    info.pInitialData = nullptr;
    if (vkCreatePipelineCache(device_, &info, nullptr, &pipeline_cache_) != VK_SUCCESS) {
      pipeline_cache_ = VK_NULL_HANDLE;
      log_.Log(LogLevel::kWarning, "pipeline cache unavailable");
      return;
    }
  }
  if (!data.empty()) {
    log_.Log(LogLevel::kInfo, "pipeline cache %s: %u KB", desc_.pipeline_cache_path,
             static_cast<unsigned>(data.size() >> 10));
  }
}

void DeviceVulkan::SavePipelineCache() {
  pipeline_cache_added_.store(0);
  size_t size = 0;
  if (vkGetPipelineCacheData(device_, pipeline_cache_, &size, nullptr) != VK_SUCCESS || size == 0) return;
  // malloc, not operator new: in the game that is the console's XAllocator, whose heap a block of megabytes
  // (growing with every pipeline, each MSAA sample count a set of its own) can exhaust.
  std::unique_ptr<uint8_t, void (*)(void*)> data(static_cast<uint8_t*>(std::malloc(size)), &std::free);
  if (data == nullptr) return;
  if (vkGetPipelineCacheData(device_, pipeline_cache_, &size, data.get()) != VK_SUCCESS) return;
  // Written beside, then moved over the file: a run killed mid-write leaves the old file.
  const std::string temp = std::string(desc_.pipeline_cache_path) + ".tmp";
  FILE* f = std::fopen(temp.c_str(), "wb");
  if (f == nullptr) return;
  const bool ok = std::fwrite(data.get(), 1, size, f) == size;
  std::fclose(f);
#ifdef _WIN32
  const bool moved = ok && MoveFileExA(temp.c_str(), desc_.pipeline_cache_path, MOVEFILE_REPLACE_EXISTING);
#else
  const bool moved = ok && std::rename(temp.c_str(), desc_.pipeline_cache_path) == 0;
#endif
  if (!moved) std::remove(temp.c_str());
}

// Owner thread, once a frame: a worker writes the cache 5 s after the last pipeline was created.
void DeviceVulkan::MaybeSavePipelineCache() {
  if (pipeline_cache_ == VK_NULL_HANDLE || pipeline_cache_added_.load(std::memory_order_relaxed) == 0 ||
      pipeline_cache_saving_.load()) {
    return;
  }
  const uint64_t now = uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count());
  if (now - pipeline_cache_last_add_.load() < 5000) return;
  if (pipeline_cache_thread_.joinable()) pipeline_cache_thread_.join();
  pipeline_cache_saving_.store(true);
  pipeline_cache_thread_ = std::thread([this] {
    SavePipelineCache();
    pipeline_cache_saving_.store(false);
  });
}

void DeviceVulkan::Maintenance() {
  const uint64_t completed = CompletedSubmission();
  DrainRetired(completed);
  ring_.Reclaim(completed);
  MaybeSavePipelineCache();
  for (size_t i = 0; i < pending_frames_.size();) {
    if (pending_frames_[i]->submission <= completed) {
      free_frames_.push_back(pending_frames_[i]);
      pending_frames_[i] = pending_frames_.back();
      pending_frames_.pop_back();
    } else {
      ++i;
    }
  }
}

bool DeviceVulkan::OpenFrame() {
  FrameContext* f = nullptr;
  if (!free_frames_.empty()) {
    f = free_frames_.back();
    free_frames_.pop_back();
    // Deferred: the submission thread resets the pool before its replay.
    if (!deferred_) vkResetCommandPool(device_, f->pool, 0);
    for (VkDescriptorPool pool : f->descriptor_pools) vkResetDescriptorPool(device_, pool, 0);
  } else {
    f = new FrameContext();
    VkCommandPoolCreateInfo pinfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pinfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    pinfo.queueFamilyIndex = queue_family_;
    if (vkCreateCommandPool(device_, &pinfo, nullptr, &f->pool) != VK_SUCCESS) {
      delete f;
      return false;
    }
    VkCommandBufferAllocateInfo ainfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ainfo.commandPool = f->pool;
    ainfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ainfo.commandBufferCount = 1;
    vkAllocateCommandBuffers(device_, &ainfo, &f->cb);
  }
  f->current_descriptor_pool = 0;
  current_frame_ = f;
  if (deferred_) {
    f->stream.Clear();
  } else {
    VkCommandBufferBeginInfo binfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    binfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(f->cb, &binfo);
  }
  cmd_.Begin(f);
  if (null_image_needs_init_) {
    // Zero the stand-in texture once and leave it in SHADER_READ_ONLY.
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = null_image_;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    cmd_.rec.PipelineBarrier(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             nullptr, 1, &b);
    const VkClearColorValue zero{};
    cmd_.rec.ClearColorImage(null_image_, zero, b.subresourceRange);
    b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    cmd_.rec.PipelineBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, kShaderStages, nullptr, 1, &b);
    null_image_needs_init_ = false;
  }
  return true;
}

Cmd* DeviceVulkan::BeginFrame() {
  CheckOwner();
  if (in_frame_) return &cmd_;
  Maintenance();
  ++frame_serial_;
  SweepDescriptorSets(false);
  // RHI_VK_STATS=<frames>: descriptor set cache statistics on stderr.
  static const int stats_every = std::getenv("RHI_VK_STATS") != nullptr ? std::atoi(std::getenv("RHI_VK_STATS")) : 0;
  if (stats_every > 0 && frame_serial_ % uint64_t(stats_every) == 0) {
    std::fprintf(stderr, "rhi vk: per frame %.1f set lookups, %.2f set writes; %zu cached sets, %zu pools\n",
                 double(set_cache_hits_ + set_cache_writes_) / stats_every, double(set_cache_writes_) / stats_every,
                 set_cache_.size(), set_pools_.size());
    set_cache_hits_ = set_cache_writes_ = 0;
  }
  if (!OpenFrame()) return nullptr;
  in_frame_ = true;
  return &cmd_;
}

uint64_t DeviceVulkan::SubmitInternal(bool reopen) {
  CheckOwner();
  if (!in_frame_) return CurrentSubmission() - 1;
  cmd_.EndRenderPass();
  cmd_.FlushBarriers();
  const uint64_t submission = CurrentSubmission();
  if (deferred_) {
    SubmitJob job;
    job.frame = current_frame_;
    job.timeline_value = submission;
    if (wait_semaphores_.size() > SubmitJob::kMaxSemaphores ||
        signal_semaphores_.size() > SubmitJob::kMaxSemaphores) {
      log_.Log(LogLevel::kError, "too many semaphores for one submission");
    }
    job.wait_count = uint32_t(std::min<size_t>(wait_semaphores_.size(), SubmitJob::kMaxSemaphores));
    for (uint32_t i = 0; i < job.wait_count; ++i) {
      job.waits[i] = wait_semaphores_[i];
      job.wait_stages[i] = wait_stages_[i];
    }
    job.signal_count = uint32_t(std::min<size_t>(signal_semaphores_.size(), SubmitJob::kMaxSemaphores));
    for (uint32_t i = 0; i < job.signal_count; ++i) job.signals[i] = signal_semaphores_[i];
    PushSubmitJob(job);
  } else {
    vkEndCommandBuffer(current_frame_->cb);
    SubmitDirect(current_frame_->cb, wait_semaphores_.data(), wait_stages_.data(),
                 uint32_t(wait_semaphores_.size()), signal_semaphores_.data(),
                 uint32_t(signal_semaphores_.size()), submission);
  }
  for (VkSemaphore s : wait_semaphores_) RecycleBinarySemaphore(s, submission);
  wait_semaphores_.clear();
  wait_stages_.clear();
  signal_semaphores_.clear();
  current_frame_->submission = submission;
  pending_frames_.push_back(current_frame_);
  current_frame_ = nullptr;
  ring_.OnSubmit(submission);
  submission_current_.store(submission + 1, std::memory_order_release);
  if (reopen) {
    OpenFrame();
  } else {
    in_frame_ = false;
    cmd_.Begin(nullptr);
  }
  return submission;
}

// One vkQueueSubmit with the timeline signal (render thread in direct mode,
// the submission thread in deferred mode).
void DeviceVulkan::SubmitDirect(VkCommandBuffer cb, const VkSemaphore* waits,
                                const VkPipelineStageFlags* wait_stages, uint32_t wait_count,
                                const VkSemaphore* signals, uint32_t signal_count, uint64_t value) {
  VkSemaphore signal[SubmitJob::kMaxSemaphores + 1];
  uint64_t signal_values[SubmitJob::kMaxSemaphores + 1] = {};
  uint64_t wait_values[SubmitJob::kMaxSemaphores] = {};
  signal_count = std::min<uint32_t>(signal_count, SubmitJob::kMaxSemaphores);
  wait_count = std::min<uint32_t>(wait_count, SubmitJob::kMaxSemaphores);
  for (uint32_t i = 0; i < signal_count; ++i) signal[i] = signals[i];
  signal[signal_count] = timeline_;
  signal_values[signal_count] = value;
  VkTimelineSemaphoreSubmitInfo timeline{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
  timeline.waitSemaphoreValueCount = wait_count;
  timeline.pWaitSemaphoreValues = wait_values;
  timeline.signalSemaphoreValueCount = signal_count + 1;
  timeline.pSignalSemaphoreValues = signal_values;
  VkSubmitInfo info{VK_STRUCTURE_TYPE_SUBMIT_INFO};
  info.pNext = &timeline;
  info.waitSemaphoreCount = wait_count;
  info.pWaitSemaphores = waits;
  info.pWaitDstStageMask = wait_stages;
  info.commandBufferCount = 1;
  info.pCommandBuffers = &cb;
  info.signalSemaphoreCount = signal_count + 1;
  info.pSignalSemaphores = signal;
  const VkResult result = vkQueueSubmit(queue_, 1, &info, VK_NULL_HANDLE);
  if (result != VK_SUCCESS) {
    log_.Log(LogLevel::kError, "vkQueueSubmit failed (%d)", int(result));
    ++validation_errors_;
  }
}

void DeviceVulkan::PushSubmitJob(const SubmitJob& job) {
  {
    std::lock_guard<std::mutex> lock(submit_mutex_);
    submit_queue_.push_back(job);
    ++submit_pushed_;
  }
  submit_cv_.notify_one();
}

// Waits until the submission thread has handed everything queued so far to
// the GPU queue and presented (before any other use of the queue or the swap
// chains: device wait idle, swap-chain recreation, destruction).
void DeviceVulkan::DrainSubmissions() {
  if (!deferred_) return;
  std::unique_lock<std::mutex> lock(submit_mutex_);
  submit_done_cv_.wait(lock, [this] { return submit_done_ == submit_pushed_; });
}

void DeviceVulkan::SubmitThreadMain() {
#ifdef _WIN32
  using SetDescriptionFn = HRESULT(WINAPI*)(HANDLE, PCWSTR);
  if (auto fn = reinterpret_cast<SetDescriptionFn>(
          reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription")))) {
    fn(GetCurrentThread(), L"rhi_vk_submit");
  }
#elif defined(__linux__)
  pthread_setname_np(pthread_self(), "rhi_vk_submit");
#endif
  for (;;) {
    SubmitJob job;
    {
      std::unique_lock<std::mutex> lock(submit_mutex_);
      submit_cv_.wait(lock, [this] { return submit_exit_ || !submit_queue_.empty(); });
      if (submit_queue_.empty()) return;  // exit requested, nothing left
      job = submit_queue_.front();
      submit_queue_.pop_front();
    }
    if (job.frame != nullptr) {
      FrameContext* f = job.frame;
      vkResetCommandPool(device_, f->pool, 0);
      VkCommandBufferBeginInfo binfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
      binfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
      vkBeginCommandBuffer(f->cb, &binfo);
      ReplayStream(f->stream, f->cb);
      vkEndCommandBuffer(f->cb);
      SubmitDirect(f->cb, job.waits, job.wait_stages, job.wait_count, job.signals, job.signal_count,
                   job.timeline_value);
    }
    if (job.present != nullptr) {
      VkPresentInfoKHR info{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
      info.waitSemaphoreCount = 1;
      info.pWaitSemaphores = &job.present_wait;
      info.swapchainCount = 1;
      info.pSwapchains = &job.present_swap_chain;
      info.pImageIndices = &job.present_image;
      VkResult result;
      {
        ScopedEvent event_timer(Event::kPresent);
        result = vkQueuePresentKHR(queue_, &info);
      }
      if (result != VK_SUCCESS) {
        // The owner sees the worst result at its next Present.
        int expected = VK_SUCCESS;
        job.present->present_result.compare_exchange_strong(expected, int(result));
      }
    }
    {
      std::lock_guard<std::mutex> lock(submit_mutex_);
      ++submit_done_;
    }
    submit_done_cv_.notify_all();
  }
}

uint64_t DeviceVulkan::Submit() { return SubmitInternal(true); }

bool DeviceVulkan::WriteTimestamp(uint32_t index) {
  if (index >= kMaxFrameTimestamps || !in_frame_ || ts_failed_) return false;
  if (ts_pool_ == VK_NULL_HANDLE) {
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical_, &props);
    uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical_, &qcount, nullptr);
    std::vector<VkQueueFamilyProperties> families(qcount);
    vkGetPhysicalDeviceQueueFamilyProperties(physical_, &qcount, families.data());
    const uint32_t bits = queue_family_ < qcount ? families[queue_family_].timestampValidBits : 0;
    VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    info.queryType = VK_QUERY_TYPE_TIMESTAMP;
    info.queryCount = kTsFrames * kMaxFrameTimestamps;
    if (bits == 0 || props.limits.timestampPeriod <= 0.0f ||
        vkCreateQueryPool(device_, &info, nullptr, &ts_pool_) != VK_SUCCESS) {
      log_.Log(LogLevel::kWarning, "timestamp queries unavailable");
      ts_pool_ = VK_NULL_HANDLE;
      ts_failed_ = true;
      return false;
    }
    ts_mask_ = bits >= 64 ? ~0ull : (1ull << bits) - 1;
    ts_frequency_ = 1e9 / double(props.limits.timestampPeriod);
  }
  if (!ts_slot_reset_) {
    // Resets are not allowed inside a render pass; the pass reopens lazily.
    cmd_.EndRenderPass();
    cmd_.rec.ResetQueryPool(ts_pool_, ts_slot_ * kMaxFrameTimestamps, kMaxFrameTimestamps);
    ts_slot_reset_ = true;
  }
  cmd_.rec.WriteTimestamp(ts_pool_, ts_slot_ * kMaxFrameTimestamps + index);
  if (index + 1 > ts_count_) ts_count_ = index + 1;
  return true;
}

uint32_t DeviceVulkan::ReadFrameTimestamps(uint64_t* ticks, uint64_t* serial,
                                           double* ticks_per_second) {
  if (ts_pending_.empty() || ts_pending_.front().submission > CompletedSubmission()) return 0;
  const TsFrame f = ts_pending_.front();
  ts_pending_.pop_front();
  // Unwritten queries stay unavailable (VK_NOT_READY, their values untouched):
  // undefined, as the interface allows.
  vkGetQueryPoolResults(device_, ts_pool_, f.slot * kMaxFrameTimestamps, f.count,
                        f.count * sizeof(uint64_t), ticks, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
  for (uint32_t i = 0; i < f.count; ++i) ticks[i] &= ts_mask_;
  *serial = f.serial;
  *ticks_per_second = ts_frequency_;
  return f.count;
}

uint64_t DeviceVulkan::EndFrame() {
  // The swap-chain image written this frame must be signalled by the last
  // submission before Present.
  for (SwapChainVulkan* sc : swap_chains_) {
    if (sc->acquired != ~0u) AddSignalSemaphore(sc->render_done[sc->acquired]);
  }
  const uint32_t ts_count = in_frame_ && ts_slot_reset_ ? ts_count_ : 0;
  ts_count_ = 0;
  ts_slot_reset_ = false;
  const uint64_t submission = SubmitInternal(false);
  ++ts_serial_;
  if (ts_count != 0) {
    // A slot comes round again after kTsFrames frames; one nobody read by then is dropped.
    while (ts_pending_.size() >= kTsFrames - 1) ts_pending_.pop_front();
    ts_pending_.push_back(TsFrame{ts_slot_, ts_count, submission, ts_serial_});
    ts_slot_ = (ts_slot_ + 1) % kTsFrames;
  }
  const uint64_t completed = CompletedSubmission();
  while (!frames_in_flight_.empty() && frames_in_flight_.front() <= completed) {
    frames_in_flight_.pop_front();
  }
  frames_in_flight_.push_back(submission);
  const uint32_t limit = std::max<uint32_t>(desc_.max_frames_in_flight, 1);
  if (frames_in_flight_.size() >= limit) {
    ScopedEvent event_timer(Event::kFrameWait);
    while (frames_in_flight_.size() >= limit) {
      WaitTimeline(frames_in_flight_.front());
      frames_in_flight_.pop_front();
    }
  }
  return submission;
}

void DeviceVulkan::WaitForSubmission(uint64_t submission) {
  if (submission <= CompletedSubmission()) return;
  ScopedEvent event_timer(Event::kGpuWait);
  WaitTimeline(submission);
}

void DeviceVulkan::WaitTimeline(uint64_t submission) {
  const uint64_t last = CurrentSubmission() - 1;
  if (submission > last) submission = last;
  if (submission == 0) return;
  VkSemaphoreWaitInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
  info.semaphoreCount = 1;
  info.pSemaphores = &timeline_;
  info.pValues = &submission;
  vkWaitSemaphores(device_, &info, UINT64_MAX);
}

void DeviceVulkan::WaitIdle() { WaitForSubmission(CurrentSubmission() - 1); }

// ===========================================================================
// Swap chain
// ===========================================================================

SwapChain* DeviceVulkan::CreateSwapChain(const SwapChainDesc& desc) {
  CheckOwner();
  auto* sc = new SwapChainVulkan();
  sc->device = this;
  if (desc.window.create_vk_surface != nullptr) {
    // The window owner makes the surface (an SDL3 window, any non-Win32 one).
    uint64_t surface = 0;
    if (desc.window.create_vk_surface(static_cast<void*>(instance_), desc.window, &surface)) {
      std::memcpy(&sc->surface, &surface, sizeof(sc->surface));
    } else {
      log_.Log(LogLevel::kError, "the window's create_vk_surface callback failed");
    }
  }
#if SK8RHI_SDL3
  else if (desc.window.kind == NativeWindow::Kind::kSdl3 && desc.window.handle != nullptr) {
    if (!SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(desc.window.handle), instance_, nullptr,
                                  &sc->surface)) {
      log_.Log(LogLevel::kError, "SDL_Vulkan_CreateSurface failed: %s", SDL_GetError());
      sc->surface = VK_NULL_HANDLE;
    }
  }
#endif
#ifdef _WIN32
  else if (desc.window.kind == NativeWindow::Kind::kWin32 && vkCreateWin32SurfaceKHR != nullptr) {
    VkWin32SurfaceCreateInfoKHR info{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
    info.hinstance = static_cast<HINSTANCE>(desc.window.display);
    info.hwnd = static_cast<HWND>(desc.window.handle);
    vkCreateWin32SurfaceKHR(instance_, &info, nullptr, &sc->surface);
  }
#endif
  if (sc->surface == VK_NULL_HANDLE) {
    log_.Log(LogLevel::kError, "no Vulkan surface for this window kind");
    delete sc;
    return nullptr;
  }
  VkBool32 supported = VK_FALSE;
  vkGetPhysicalDeviceSurfaceSupportKHR(physical_, queue_family_, sc->surface, &supported);
  uint32_t format_count = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, sc->surface, &format_count, nullptr);
  std::vector<VkSurfaceFormatKHR> formats(format_count);
  vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, sc->surface, &format_count, formats.data());
  // The requested format, else whichever of RGBA8 / BGRA8 the surface has.
  const Format candidates[] = {desc.format, Format::kR8G8B8A8_UNORM, Format::kB8G8R8A8_UNORM};
  for (Format f : candidates) {
    for (const auto& sf : formats) {
      if (sf.format == ToVkFormat(f) && sf.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
        sc->format_ = f;
        break;
      }
    }
    if (sc->format_ != Format::kUnknown) break;
  }
  if (!supported || sc->format_ == Format::kUnknown) {
    log_.Log(LogLevel::kError, "the surface cannot present the requested format");
    vkDestroySurfaceKHR(instance_, sc->surface, nullptr);
    delete sc;
    return nullptr;
  }
  uint32_t mode_count = 0;
  vkGetPhysicalDeviceSurfacePresentModesKHR(physical_, sc->surface, &mode_count, nullptr);
  std::vector<VkPresentModeKHR> modes(mode_count);
  vkGetPhysicalDeviceSurfacePresentModesKHR(physical_, sc->surface, &mode_count, modes.data());
  for (VkPresentModeKHR m : modes) {
    if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) sc->immediate_supported = true;
    if (m == VK_PRESENT_MODE_MAILBOX_KHR) sc->mailbox_supported = true;
  }
  sc->buffer_count = std::max(desc.buffer_count, 2u);
  if (!sc->Create(desc.width, desc.height, VK_PRESENT_MODE_FIFO_KHR)) {
    sc->ReleaseImages();
    vkDestroySurfaceKHR(instance_, sc->surface, nullptr);
    delete sc;
    return nullptr;
  }
  swap_chains_.push_back(sc);
  return sc;
}

void DeviceVulkan::DestroySwapChain(SwapChain* swap_chain) {
  if (swap_chain == nullptr) return;
  auto* sc = static_cast<SwapChainVulkan*>(swap_chain);
  DrainSubmissions();
  vkDeviceWaitIdle(device_);
  sc->ReleaseImages();
  if (sc->swap_chain != VK_NULL_HANDLE) vkDestroySwapchainKHR(device_, sc->swap_chain, nullptr);
  vkDestroySurfaceKHR(instance_, sc->surface, nullptr);
  swap_chains_.erase(std::remove(swap_chains_.begin(), swap_chains_.end(), sc), swap_chains_.end());
  delete sc;
}

VkPresentModeKHR SwapChainVulkan::ModeFor(uint32_t sync_interval) const {
  if (sync_interval != 0) return VK_PRESENT_MODE_FIFO_KHR;
  if (immediate_supported) return VK_PRESENT_MODE_IMMEDIATE_KHR;
  if (mailbox_supported) return VK_PRESENT_MODE_MAILBOX_KHR;
  return VK_PRESENT_MODE_FIFO_KHR;
}

void SwapChainVulkan::ReleaseImages() {
  VkDevice vk = device->vk();
  for (TextureVulkan* t : images) {
    std::vector<VkImageView> views;
    for (const auto& v : t->attachment_views) views.push_back(v.view);
    device->RetireFramebuffers(views);
    device->cmd_.ForgetTexture(t);
    for (VkImageView v : views) vkDestroyImageView(vk, v, nullptr);
    delete t;
  }
  images.clear();
  for (VkSemaphore s : render_done) vkDestroySemaphore(vk, s, nullptr);
  render_done.clear();
  acquired = ~0u;
}

bool SwapChainVulkan::Create(uint32_t width, uint32_t height, VkPresentModeKHR present_mode) {
  VkSurfaceCapabilitiesKHR caps;
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device->physical(), surface, &caps);
  VkExtent2D extent = {std::max(width, 1u), std::max(height, 1u)};
  if (caps.currentExtent.width != 0xFFFFFFFFu) extent = caps.currentExtent;
  if (extent.width == 0 || extent.height == 0) {
    out_of_date = true;  // minimized
    return true;
  }
  // Without vertical sync one more image than asked: with two, every acquire
  // waits for the presentation engine to give the other one back (the
  // uncapped frame rate stops at the present rate). RHI_VK_SWAP_IMAGES=<n>
  // overrides.
  uint32_t count = std::max(buffer_count + (present_mode != VK_PRESENT_MODE_FIFO_KHR ? 1u : 0u),
                            caps.minImageCount);
  if (const char* e = std::getenv("RHI_VK_SWAP_IMAGES")) {
    if (std::atoi(e) > 0) count = std::max(uint32_t(std::atoi(e)), caps.minImageCount);
  }
  if (caps.maxImageCount != 0) count = std::min(count, caps.maxImageCount);
  VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  info.surface = surface;
  info.minImageCount = count;
  info.imageFormat = ToVkFormat(format_);
  info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
  info.imageExtent = extent;
  info.imageArrayLayers = 1;
  info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                    VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  info.preTransform = caps.currentTransform;
  info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  info.presentMode = present_mode;
  info.clipped = VK_TRUE;
  VkSwapchainKHR old = swap_chain;
  info.oldSwapchain = old;
  VkSwapchainKHR created = VK_NULL_HANDLE;
  if (vkCreateSwapchainKHR(device->vk(), &info, nullptr, &created) != VK_SUCCESS) {
    device->log().Log(LogLevel::kError, "swap chain creation failed (%ux%u)", extent.width,
                      extent.height);
    return false;
  }
  if (old != VK_NULL_HANDLE) vkDestroySwapchainKHR(device->vk(), old, nullptr);
  swap_chain = created;
  mode = present_mode;
  width_ = extent.width;
  height_ = extent.height;
  uint32_t image_count = 0;
  vkGetSwapchainImagesKHR(device->vk(), swap_chain, &image_count, nullptr);
  std::vector<VkImage> handles(image_count);
  vkGetSwapchainImagesKHR(device->vk(), swap_chain, &image_count, handles.data());
  for (VkImage image : handles) {
    auto* t = new TextureVulkan();
    t->image = image;
    t->vk_format = ToVkFormat(format_);
    t->aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    t->desc_.width = width_;
    t->desc_.height = height_;
    t->desc_.format = format_;
    t->desc_.usage = kTextureUsageRenderTarget;
    t->desc_.initial_state = ResourceState::kPresent;
    t->state_ = ResourceState::kPresent;
    t->layout = VK_IMAGE_LAYOUT_UNDEFINED;
    t->is_back_buffer = true;
    images.push_back(t);
    VkSemaphoreCreateInfo sinfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkSemaphore s = VK_NULL_HANDLE;
    vkCreateSemaphore(device->vk(), &sinfo, nullptr, &s);
    render_done.push_back(s);
  }
  out_of_date = false;
  static uint32_t logged = 0;
  if (logged++ < 4) {
    const char* names[] = {"immediate", "mailbox", "fifo", "fifo relaxed"};
    device->log().Log(LogLevel::kInfo, "swap chain %ux%u, %u images, present mode %s", width_, height_,
                      image_count, uint32_t(present_mode) < 4 ? names[present_mode] : "other");
  }
  return true;
}

bool SwapChainVulkan::Resize(uint32_t width, uint32_t height) {
  device->CheckOwner();
  if (width == width_ && height == height_ && !out_of_date) return true;
  if (device->in_frame()) {
    device->log().Log(LogLevel::kError, "SwapChain::Resize inside a frame");
    return false;
  }
  device->DrainSubmissions();
  vkDeviceWaitIdle(device->vk());
  ReleaseImages();
  return Create(width, height, mode);
}

bool SwapChainVulkan::Recreate(VkPresentModeKHR present_mode, const char* why) {
  ++recreations;
  if (recreations <= 8 || (recreations & (recreations - 1)) == 0) {
    device->log().Log(LogLevel::kInfo, "swap chain recreated (%s), %u so far", why, recreations);
  }
  device->DrainSubmissions();
  if (!images.empty()) vkDeviceWaitIdle(device->vk());
  ReleaseImages();
  return Create(width_, height_, present_mode);
}

Texture* SwapChainVulkan::AcquireBackBuffer() {
  device->CheckOwner();
  if (acquired != ~0u) return images[acquired];
  // Out of date (the surface changed under it, or minimized): made again at
  // the surface's current size. The owner's Resize normally comes first; this
  // covers changes that keep the window size (restore from minimized, mode
  // switches) without a recreate per frame while minimized (Create returns at
  // once on a zero extent).
  if (out_of_date && !Recreate(mode, "out of date at acquire")) return nullptr;
  if (out_of_date) return nullptr;
  // The swap chain must not be used by the submission thread's present at the
  // same time; by now (end of the next frame's recording) it is long done.
  device->DrainSubmissions();
  for (int attempt = 0; attempt < 2; ++attempt) {
    VkSemaphore semaphore = device->GetBinarySemaphore();
    uint32_t index = 0;
    const VkResult result = vkAcquireNextImageKHR(device->vk(), swap_chain, UINT64_MAX, semaphore,
                                                  VK_NULL_HANDLE, &index);
    if (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR) {
      // The frame's work waits for the image only where it writes it.
      device->AddWaitSemaphore(semaphore, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                                              VK_PIPELINE_STAGE_TRANSFER_BIT);
      acquired = index;
      return images[index];
    }
    device->RecycleBinarySemaphore(semaphore, 0);
    out_of_date = true;
    if (result != VK_ERROR_OUT_OF_DATE_KHR || attempt != 0) break;
    if (!Recreate(mode, "out of date") || out_of_date) break;
  }
  return nullptr;
}

bool SwapChainVulkan::Present(uint32_t sync_interval) {
  device->CheckOwner();
  if (acquired == ~0u) return true;
  VkResult result = VK_SUCCESS;
  if (device->deferred()) {
    // Presented by the submission thread after the frame's submit; the result
    // of an earlier present (out of date, suboptimal) is handled here.
    DeviceVulkan::SubmitJob job;
    job.present = this;
    job.present_swap_chain = swap_chain;
    job.present_image = acquired;
    job.present_wait = render_done[acquired];
    device->PushSubmitJob(job);
    result = VkResult(present_result.exchange(0));
  } else {
    VkPresentInfoKHR info{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &render_done[acquired];
    info.swapchainCount = 1;
    info.pSwapchains = &swap_chain;
    info.pImageIndices = &acquired;
    ScopedEvent event_timer(Event::kPresent);
    result = vkQueuePresentKHR(device->queue(), &info);
  }
  acquired = ~0u;
  const char* why = nullptr;
  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    out_of_date = true;
    why = "out of date at present";
  } else if (result == VK_SUBOPTIMAL_KHR) {
    // Suboptimal still presents. Recreate only when the surface size really
    // differs: some presentation engines report it for every present (a
    // recreate per frame waits for the GPU each time).
    VkSurfaceCapabilitiesKHR caps;
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device->physical(), surface, &caps) == VK_SUCCESS &&
        caps.currentExtent.width != 0xFFFFFFFFu &&
        (caps.currentExtent.width != width_ || caps.currentExtent.height != height_)) {
      out_of_date = true;
      why = "suboptimal, surface size changed";
    }
  } else if (result != VK_SUCCESS) {
    device->log().Log(LogLevel::kError, "vkQueuePresentKHR failed (%d)", int(result));
    return false;
  }
  // The vertical-sync switch is a present mode: recreate when it changes
  // (applied before the next frame).
  const VkPresentModeKHR wanted = ModeFor(sync_interval);
  if (wanted != mode && why == nullptr) why = "present mode";
  if (why != nullptr && !Recreate(wanted, why)) return false;
  return true;
}

// ===========================================================================
// Cmd
// ===========================================================================

void CmdVulkan::Begin(FrameContext* f) {
  frame = f;
  rec.cb = f != nullptr ? f->cb : VK_NULL_HANDLE;
  rec.stream = f != nullptr && device->deferred() ? &f->stream : nullptr;
  image_barriers_.clear();
  barrier_src_stages_ = barrier_dst_stages_ = 0;
  memory_src_access_ = memory_dst_access_ = 0;
  layout_ = nullptr;
  pipeline_ = nullptr;
  bound_pipeline_ = VK_NULL_HANDLE;
  for (ParamState& p : params_) p = ParamState{};
  ResetSets();
  for (uint32_t i = 0; i < kMaxVertexStreams; ++i) {
    bound_vb_[i] = VK_NULL_HANDLE;
    bound_vb_offset_[i] = 0;
  }
  bound_ib_ = VK_NULL_HANDLE;
  bound_targets_ = PassTargets{};
  open_targets_ = PassTargets{};
  pass_open_ = false;
  viewport_set_ = scissor_set_ = false;
  dynamic_dirty_ = true;
  recorded_valid_ = false;
  topology_dirty_ = true;
}

void CmdVulkan::ForgetTexture(const TextureVulkan* texture) {
  auto drop = [&](PassTargets& targets) {
    for (uint32_t i = 0; i < targets.color_count; ++i) {
      if (targets.colors[i].texture == texture) targets.colors[i].texture = nullptr;
    }
    if (targets.depth.texture == texture) targets.depth.texture = nullptr;
  };
  if (pass_open_) {
    bool used = open_targets_.depth.texture == texture;
    for (uint32_t i = 0; i < open_targets_.color_count; ++i) {
      used = used || open_targets_.colors[i].texture == texture;
    }
    if (used) EndRenderPass();
  }
  drop(bound_targets_);
  drop(open_targets_);
  image_barriers_.erase(std::remove_if(image_barriers_.begin(), image_barriers_.end(),
                                       [&](const VkImageMemoryBarrier& b) {
                                         return b.image == texture->image;
                                       }),
                        image_barriers_.end());
}

void CmdVulkan::ForgetView(const TextureViewVulkan* view) {
  for (ParamState& p : params_) {
    for (void*& e : p.entries) {
      if (e == view) {
        e = nullptr;
        dirty_sets_ = ~0u;
      }
    }
  }
}

void CmdVulkan::EndRenderPass() {
  if (!pass_open_) return;
  rec.EndRenderPass();
  pass_open_ = false;
}

void CmdVulkan::PushImageBarrier(TextureVulkan* t, VkImageLayout old_layout, const StateInfo& src,
                                 const StateInfo& dst) {
  VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = t->image;
  b.subresourceRange = t->WholeRange();
  b.oldLayout = old_layout;
  b.newLayout = dst.layout;
  const bool undefined = old_layout == VK_IMAGE_LAYOUT_UNDEFINED;
  b.srcAccessMask = undefined ? 0 : src.access_mask;
  b.dstAccessMask = dst.access_mask;
  image_barriers_.push_back(b);
  barrier_src_stages_ |= undefined ? VkPipelineStageFlags(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT) : src.stage_mask;
  barrier_dst_stages_ |= dst.stage_mask;
  t->layout = dst.layout;
}

void CmdVulkan::EnsureLayout(TextureVulkan* t, ResourceState state) {
  const StateInfo dst = ToStateInfo(state);
  if (t->layout == dst.layout) return;
  PushImageBarrier(t, t->layout, ToStateInfo(t->state_), dst);
}

void CmdVulkan::Transition(Texture* texture, ResourceState after) {
  auto* t = static_cast<TextureVulkan*>(texture);
  if (t->state_ == after && t->layout == ToStateInfo(after).layout) return;
  const StateInfo src = ToStateInfo(t->state_);
  const StateInfo dst = ToStateInfo(after);
  // The texture may never have been used: its actual layout is UNDEFINED.
  PushImageBarrier(t, t->layout, src, dst);
  t->state_ = after;
  // Descriptor image layouts follow the state: texture tables are re-keyed.
  if (layout_ != nullptr) dirty_sets_ |= layout_->texture_set_mask;
}

void CmdVulkan::MemoryBarrier(VkPipelineStageFlags src_stage, VkAccessFlags src_access,
                              VkPipelineStageFlags dst_stage, VkAccessFlags dst_access) {
  barrier_src_stages_ |= src_stage;
  barrier_dst_stages_ |= dst_stage;
  memory_src_access_ |= src_access;
  memory_dst_access_ |= dst_access;
}

void CmdVulkan::FlushBarriers() {
  if (image_barriers_.empty() && memory_src_access_ == 0 && memory_dst_access_ == 0) return;
  EndRenderPass();
  VkMemoryBarrier memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
  memory.srcAccessMask = memory_src_access_;
  memory.dstAccessMask = memory_dst_access_;
  const bool has_memory = memory_src_access_ != 0 || memory_dst_access_ != 0;
  rec.PipelineBarrier(barrier_src_stages_ ? barrier_src_stages_ : VkPipelineStageFlags(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT),
                      barrier_dst_stages_ ? barrier_dst_stages_ : VkPipelineStageFlags(VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT),
                      has_memory ? &memory : nullptr, uint32_t(image_barriers_.size()),
                      image_barriers_.data());
  image_barriers_.clear();
  barrier_src_stages_ = barrier_dst_stages_ = 0;
  memory_src_access_ = memory_dst_access_ = 0;
}

void CmdVulkan::SetBindingLayout(BindingLayout* layout) {
  device->CheckOwner();
  auto* l = static_cast<BindingLayoutVulkan*>(layout);
  if (l == layout_) return;
  layout_ = l;
  for (ParamState& p : params_) p = ParamState{};
  ResetSets();
}

void CmdVulkan::SetPipeline(Pipeline* pipeline) {
  pipeline_ = static_cast<PipelineVulkan*>(pipeline);
}

void CmdVulkan::SetConstantBuffer(uint32_t param, Buffer* buffer, uint64_t offset) {
  if (param >= kMaxBindingParams) return;
  ParamState& p = params_[param];
  auto* b = static_cast<BufferVulkan*>(buffer);
  if (p.buffer == b && p.offset == offset) return;
  if (p.buffer != b) MarkParamDirty(param);  // the descriptor names the buffer
  p.buffer = b;
  p.offset = offset;
}

void CmdVulkan::SetTexture(uint32_t param, uint32_t slot, TextureView* view) {
  if (param >= kMaxBindingParams || slot >= kMaxTableSize) return;
  if (params_[param].entries[slot] == view) return;
  params_[param].entries[slot] = view;
  MarkParamDirty(param);
}

void CmdVulkan::SetSampler(uint32_t param, uint32_t slot, Sampler* sampler) {
  if (param >= kMaxBindingParams || slot >= kMaxTableSize) return;
  // The default sampler is what an empty slot gets: stored as empty, so
  // descriptor keys stop at the last other sampler.
  if (sampler == device->default_sampler_object()) sampler = nullptr;
  if (params_[param].entries[slot] == sampler) return;
  params_[param].entries[slot] = sampler;
  MarkParamDirty(param);
}

void CmdVulkan::SetRenderTargets(uint32_t color_count, const RenderTarget* colors,
                                 const RenderTarget* depth) {
  device->CheckOwner();
  PassTargets targets;
  for (uint32_t i = 0; i < color_count && i < kMaxRenderTargets; ++i) {
    if (colors[i].texture == nullptr) break;
    targets.colors[i] = {static_cast<TextureVulkan*>(colors[i].texture), colors[i].mip,
                         colors[i].slice};
    targets.color_count = i + 1;
  }
  if (depth != nullptr && depth->texture != nullptr) {
    targets.depth = {static_cast<TextureVulkan*>(depth->texture), depth->mip, depth->slice};
  }
  bound_targets_ = targets;
}

bool CmdVulkan::OpenPass(const PassTargets& targets) {
  const bool depth_read_only =
      targets.depth.texture != nullptr && targets.depth.texture->state_ == ResourceState::kDepthRead;
  if (pass_open_ && open_targets_ == targets) return true;
  EndRenderPass();
  // Attachments in the right layout (first use after creation).
  for (uint32_t i = 0; i < targets.color_count; ++i) {
    EnsureLayout(targets.colors[i].texture, ResourceState::kRenderTarget);
  }
  if (targets.depth.texture != nullptr) {
    EnsureLayout(targets.depth.texture,
                 depth_read_only ? ResourceState::kDepthRead : ResourceState::kDepthWrite);
  }
  FlushBarriers();
  VkFormat formats[kMaxRenderTargets];
  VkImageView views[kMaxRenderTargets + 1];
  uint32_t view_count = 0;
  uint32_t width = 0, height = 0, samples = 1;
  auto add = [&](const Attachment& a) {
    const TextureDesc& d = a.texture->desc_;
    width = std::max(d.width >> a.mip, 1u);
    height = std::max(d.height >> a.mip, 1u);
    samples = d.sample_count;
    views[view_count++] = device->GetAttachmentView(a.texture, a.mip, a.slice);
  };
  for (uint32_t i = 0; i < targets.color_count; ++i) {
    formats[i] = targets.colors[i].texture->vk_format;
    add(targets.colors[i]);
  }
  VkFormat depth_format = VK_FORMAT_UNDEFINED;
  if (targets.depth.texture != nullptr) {
    depth_format = targets.depth.texture->vk_format;
    add(targets.depth);
  }
  if (view_count == 0) return false;
  VkRenderPass pass =
      device->GetRenderPass(targets.color_count, formats, depth_format, depth_read_only, samples);
  VkFramebuffer fb = device->GetFramebuffer(pass, view_count, views, width, height);
  if (pass == VK_NULL_HANDLE || fb == VK_NULL_HANDLE) return false;
  rec.BeginRenderPass(pass, fb, VkExtent2D{width, height});
  pass_open_ = true;
  open_targets_ = targets;
  target_extent_ = {width, height};
  target_samples_ = samples;
  bound_pipeline_ = VK_NULL_HANDLE;
  dynamic_dirty_ = true;
  topology_dirty_ = true;
  return true;
}

// The clear's rectangle inside the open pass (Vulkan requires it to lie in
// the render area).
VkClearRect CmdVulkan::ClearRectFor(const Rect* rect) const {
  VkClearRect r{};
  r.layerCount = 1;
  r.rect.extent = target_extent_;
  if (rect != nullptr) {
    const int32_t left = std::max(rect->left, 0);
    const int32_t top = std::max(rect->top, 0);
    const int32_t right = std::min(rect->right, int32_t(target_extent_.width));
    const int32_t bottom = std::min(rect->bottom, int32_t(target_extent_.height));
    r.rect.offset = {left, top};
    r.rect.extent = {uint32_t(std::max(right - left, 0)), uint32_t(std::max(bottom - top, 0))};
  }
  return r;
}

// A clear goes into the open pass when that pass has the target, else into the
// bound targets' pass when they have it (the next draw needs that pass anyway),
// else into a pass of its own. Returns the colour attachment index (depth: 0).
bool CmdVulkan::OpenPassFor(const Attachment& a, bool depth, uint32_t* color_index) {
  auto find = [&](const PassTargets& t, uint32_t* index) {
    if (depth) {
      return t.depth.texture == a.texture && t.depth.mip == a.mip && t.depth.slice == a.slice;
    }
    for (uint32_t i = 0; i < t.color_count; ++i) {
      if (t.colors[i].texture == a.texture && t.colors[i].mip == a.mip && t.colors[i].slice == a.slice) {
        *index = i;
        return true;
      }
    }
    return false;
  };
  *color_index = 0;
  // A depth target in kDepthRead is opened read-only: clear only through a
  // pass that writes it.
  const ResourceState depth_state = ResourceState::kDepthWrite;
  if (pass_open_ && find(open_targets_, color_index) &&
      (!depth || a.texture->state_ == depth_state)) {
    return true;
  }
  if (find(bound_targets_, color_index) && (!depth || a.texture->state_ == depth_state)) {
    return OpenPass(bound_targets_);
  }
  PassTargets targets;
  if (depth) {
    targets.depth = a;
  } else {
    targets.colors[0] = a;
    targets.color_count = 1;
  }
  *color_index = 0;
  return OpenPass(targets);
}

void CmdVulkan::ClearRenderTarget(const RenderTarget& target, const float color4[4],
                                  const Rect* rect) {
  const Attachment a{static_cast<TextureVulkan*>(target.texture), target.mip, target.slice};
  uint32_t index = 0;
  if (a.texture == nullptr || !OpenPassFor(a, false, &index)) return;
  VkClearAttachment clear{};
  clear.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  clear.colorAttachment = index;
  std::memcpy(clear.clearValue.color.float32, color4, 16);
  const VkClearRect r = ClearRectFor(rect);
  if (r.rect.extent.width == 0 || r.rect.extent.height == 0) return;
  rec.ClearAttachment(clear, r);
}

void CmdVulkan::ClearDepthStencil(const RenderTarget& target, uint32_t clear_flags, float depth,
                                  uint8_t stencil, const Rect* rect) {
  auto* t = static_cast<TextureVulkan*>(target.texture);
  if (t == nullptr) return;
  VkClearAttachment clear{};
  if (clear_flags & kClearDepth) clear.aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
  if ((clear_flags & kClearStencil) && (t->aspect & VK_IMAGE_ASPECT_STENCIL_BIT)) {
    clear.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
  }
  if (clear.aspectMask == 0) return;
  const Attachment a{t, target.mip, target.slice};
  uint32_t index = 0;
  if (!OpenPassFor(a, true, &index)) return;
  clear.clearValue.depthStencil = {depth, stencil};
  const VkClearRect r = ClearRectFor(rect);
  if (r.rect.extent.width == 0 || r.rect.extent.height == 0) return;
  rec.ClearAttachment(clear, r);
}

void CmdVulkan::SetViewport(const Viewport& viewport) {
  viewport_ = viewport;
  viewport_set_ = true;
  dynamic_dirty_ = true;
}

void CmdVulkan::SetScissor(const Rect& rect) {
  scissor_ = rect;
  scissor_set_ = true;
  dynamic_dirty_ = true;
}

void CmdVulkan::SetStencilRef(uint32_t ref) {
  stencil_ref_ = ref;
  dynamic_dirty_ = true;
}

void CmdVulkan::SetBlendFactor(const float rgba[4]) {
  std::memcpy(blend_factor_, rgba, sizeof(blend_factor_));
  dynamic_dirty_ = true;
}

void CmdVulkan::SetVertexBuffer(uint32_t stream, Buffer* buffer, uint64_t offset, uint32_t,
                                uint32_t) {
  if (stream >= kMaxVertexStreams || buffer == nullptr) return;
  VkBuffer handle = static_cast<BufferVulkan*>(buffer)->buffer;
  VkDeviceSize vk_offset = offset;
  if (bound_vb_[stream] == handle && bound_vb_offset_[stream] == vk_offset) return;
  bound_vb_[stream] = handle;
  bound_vb_offset_[stream] = vk_offset;
  rec.BindVertexBuffer(stream, handle, vk_offset);
}

void CmdVulkan::SetIndexBuffer(Buffer* buffer, uint64_t offset, uint32_t, IndexFormat format) {
  if (buffer == nullptr) return;
  const VkBuffer handle = static_cast<BufferVulkan*>(buffer)->buffer;
  const VkIndexType type = format == IndexFormat::kUint32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
  if (bound_ib_ == handle && bound_ib_offset_ == offset && bound_ib_type_ == type) return;
  bound_ib_ = handle;
  bound_ib_offset_ = offset;
  bound_ib_type_ = type;
  rec.BindIndexBuffer(handle, offset, type);
}

void CmdVulkan::SetPrimitiveTopology(PrimitiveTopology topology) {
  const VkPrimitiveTopology vk = ToVkTopology(topology);
  if (vk == topology_) return;
  topology_ = vk;
  topology_dirty_ = true;
}

void CmdVulkan::ApplyDynamicState() {
  if (dynamic_dirty_) {
    // Negative height: D3D's top-left origin and winding (rexglue).
    VkViewport vp;
    if (viewport_set_) {
      vp = {viewport_.x, viewport_.y + viewport_.height, viewport_.width, -viewport_.height,
            viewport_.min_depth, viewport_.max_depth};
    } else {
      vp = {0, float(target_extent_.height), float(target_extent_.width),
            -float(target_extent_.height), 0, 1};
    }
    // Only values that differ from what the command buffer has (dynamic
    // state persists across passes and pipeline binds within it).
    if (!recorded_valid_ || !BytesEqual(&vp, &recorded_vp_, sizeof(vp))) {
      rec.SetViewport(vp);
      recorded_vp_ = vp;
    }
    VkRect2D sc;
    if (scissor_set_) {
      sc.offset = {std::max(scissor_.left, 0), std::max(scissor_.top, 0)};
      sc.extent = {uint32_t(std::max(scissor_.right - sc.offset.x, 0)),
                   uint32_t(std::max(scissor_.bottom - sc.offset.y, 0))};
    } else {
      sc.offset = {0, 0};
      sc.extent = target_extent_;
    }
    if (!recorded_valid_ || !BytesEqual(&sc, &recorded_sc_, sizeof(sc))) {
      rec.SetScissor(sc);
      recorded_sc_ = sc;
    }
    if (!recorded_valid_ || stencil_ref_ != recorded_stencil_) {
      rec.SetStencilReference(stencil_ref_);
      recorded_stencil_ = stencil_ref_;
    }
    if (!recorded_valid_ || !BytesEqual(blend_factor_, recorded_blend_, sizeof(recorded_blend_))) {
      rec.SetBlendConstants(blend_factor_);
      std::memcpy(recorded_blend_, blend_factor_, sizeof(recorded_blend_));
    }
    recorded_valid_ = true;
    dynamic_dirty_ = false;
  }
  if (topology_dirty_) {
    rec.SetPrimitiveTopology(topology_);
    topology_dirty_ = false;
  }
}

bool CmdVulkan::PrepareDraw() {
  if (layout_ == nullptr || pipeline_ == nullptr) return false;

  // Descriptor sets: each set's content is keyed (layout, buffers, view
  // serials + image layouts, samplers) when something it holds changed; the
  // device's cache hands out a set already written with that content, so
  // materials seen in earlier frames cost no descriptor writes.
  for (uint32_t set = 0; set < layout_->set_count; ++set) {
    SetState& state = sets_[set];
    if ((dirty_sets_ & (1u << set)) || state.set == VK_NULL_HANDLE) {
      // Key: the set layout, then per parameter the buffer (constant buffer)
      // or the number of entries up to the last non-null one followed by
      // those entries (texture: view serial << 4 | image layout code;
      // sampler: the cached sampler object, which lives as long as the
      // device). Unused trailing slots cost nothing.
      const uint32_t next = state.cur ^ 1u;
      uint64_t* key = state.keys[next];
      uint32_t n = 0;
      key[n++] = uint64_t(layout_->set_layouts[set]);
      for (uint32_t i = 0; i < layout_->param_count; ++i) {
        const BindingParamDesc& p = layout_->params[i];
        if (p.vk_set != set) continue;
        if (p.kind == BindingParamKind::kConstantBuffer) {
          key[n++] = uint64_t(params_[i].buffer != nullptr ? params_[i].buffer->buffer
                                                           : device->zero_buffer());
          continue;
        }
        void* const* entries = params_[i].entries;
        uint32_t used = p.count;
        while (used > 0 && entries[used - 1] == nullptr) --used;
        key[n++] = used;
        if (p.kind == BindingParamKind::kTextureTable) {
          for (uint32_t e = 0; e < used; ++e) {
            auto* v = static_cast<const TextureViewVulkan*>(entries[e]);
            if (v != nullptr) {
              // A sampled texture must be in a readable layout before the
              // pass begins (first use after creation: only newly bound
              // entries, i.e. dirty sets, can be such).
              if (v->texture->layout == VK_IMAGE_LAYOUT_UNDEFINED) {
                EnsureLayout(v->texture, v->texture->state_);
              }
              const uint32_t layout = uint32_t(v->texture->layout);
              key[n++] = (v->serial << 4) | (layout < 15 ? layout : 15);
            } else {
              key[n++] = 0;
            }
          }
        } else {
          for (uint32_t e = 0; e < used; ++e) {
            key[n++] = uint64_t(reinterpret_cast<uintptr_t>(entries[e]));
          }
        }
      }
      if (state.set == VK_NULL_HANDLE || n != state.key_count[state.cur] ||
          !BytesEqual(key, state.keys[state.cur], n * sizeof(uint64_t))) {
        VkDescriptorSet ds = device->GetDescriptorSet(layout_, set, params_, key, n);
        if (ds == VK_NULL_HANDLE) {
          device->log().Log(LogLevel::kError, "descriptor set allocation failed");
          return false;
        }
        state.set = ds;
        state.key_count[next] = n;
        state.cur = next;
      }
    }
  }
  dirty_sets_ = 0;

  FlushBarriers();
  if (!OpenPass(bound_targets_)) return false;
  if (bound_pipeline_ != pipeline_->pipeline) {
    rec.BindPipeline(pipeline_->pipeline);
    bound_pipeline_ = pipeline_->pipeline;
  }
  ApplyDynamicState();

  for (uint32_t set = 0; set < layout_->set_count; ++set) {
    SetState& state = sets_[set];
    // Dynamic offsets change per draw (constants in the frame ring): the set is
    // rebound when they or the set changed.
    uint32_t offsets[kMaxBindingParams];
    uint32_t offset_count = 0;
    for (uint32_t param : layout_->dynamic_params[set]) {
      uint64_t offset = params_[param].buffer != nullptr ? params_[param].offset : 0;
      const BufferVulkan* b = params_[param].buffer;
      const uint64_t size = b != nullptr ? b->size_ : 65536;
      const uint64_t range = std::min<uint64_t>(layout_->params[param].size_bytes, size);
      if (offset + range > size) {
        device->log().Log(LogLevel::kError,
                          "constant buffer bind past the end (offset %llu + range %llu > %llu)",
                          static_cast<unsigned long long>(offset),
                          static_cast<unsigned long long>(range),
                          static_cast<unsigned long long>(size));
        offset = 0;
      }
      offsets[offset_count++] = uint32_t(offset);
    }
    if (state.bound != state.set || state.bound_offset_count != offset_count ||
        std::memcmp(offsets, state.bound_offsets, offset_count * sizeof(uint32_t)) != 0) {
      rec.BindDescriptorSet(layout_->pipeline_layout, set, state.set, offset_count, offsets);
      state.bound = state.set;
      state.bound_offset_count = offset_count;
      std::memcpy(state.bound_offsets, offsets, offset_count * sizeof(uint32_t));
    }
  }
  return true;
}

void CmdVulkan::Draw(uint32_t vertex_count, uint32_t start_vertex, uint32_t instance_count,
                     uint32_t start_instance) {
  if (!PrepareDraw()) return;
  rec.Draw(vertex_count, instance_count, start_vertex, start_instance);
}

void CmdVulkan::DrawIndexed(uint32_t index_count, uint32_t start_index, int32_t base_vertex,
                            uint32_t instance_count, uint32_t start_instance) {
  if (!PrepareDraw()) return;
  rec.DrawIndexed(index_count, instance_count, start_index, base_vertex, start_instance);
}

void CmdVulkan::CopyBufferToTexture(Texture* dst, uint32_t mip, uint32_t array_slice, Buffer* src,
                                    uint64_t src_offset, uint32_t row_pitch, uint32_t width,
                                    uint32_t height, uint32_t depth) {
  auto* t = static_cast<TextureVulkan*>(dst);
  EnsureLayout(t, ResourceState::kCopyDest);
  FlushBarriers();
  EndRenderPass();
  const FormatInfo info = GetFormatInfo(t->desc_.format);
  VkBufferImageCopy region{};
  region.bufferOffset = src_offset;
  region.bufferRowLength = row_pitch / info.bytes_per_block * info.block_width;
  region.bufferImageHeight = height;
  region.imageSubresource = {info.depth ? VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT)
                                        : VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT),
                             mip, t->desc_.kind == TextureKind::k3D ? 0 : array_slice, 1};
  // The footprint is block-aligned; the copy extent is the mip's.
  region.imageExtent = {std::min(width, std::max(t->desc_.width >> mip, 1u)),
                        std::min(height, std::max(t->desc_.height >> mip, 1u)), depth};
  rec.CopyBufferToImage(static_cast<BufferVulkan*>(src)->buffer, t->image, region);
}

void CmdVulkan::CopyTextureToBuffer(Buffer* dst, uint64_t dst_offset, uint32_t row_pitch,
                                    Texture* src, uint32_t mip, uint32_t array_slice,
                                    uint32_t width, uint32_t height) {
  auto* t = static_cast<TextureVulkan*>(src);
  EnsureLayout(t, ResourceState::kCopySource);
  FlushBarriers();
  EndRenderPass();
  const FormatInfo info = GetFormatInfo(t->desc_.format);
  VkBufferImageCopy region{};
  region.bufferOffset = dst_offset;
  region.bufferRowLength = row_pitch / info.bytes_per_block * info.block_width;
  region.bufferImageHeight = height;
  region.imageSubresource = {info.depth ? VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT)
                                        : VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT),
                             mip, array_slice, 1};
  region.imageExtent = {width, height, 1};
  rec.CopyImageToBuffer(t->image, static_cast<BufferVulkan*>(dst)->buffer, region);
  // Visible to the host after the submission's fence.
  MemoryBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_HOST_BIT, VK_ACCESS_HOST_READ_BIT);
}

void CmdVulkan::CopyBuffer(Buffer* dst, uint64_t dst_offset, Buffer* src, uint64_t src_offset,
                           uint64_t size) {
  FlushBarriers();
  EndRenderPass();
  VkBufferCopy region{src_offset, dst_offset, size};
  rec.CopyBuffer(static_cast<BufferVulkan*>(src)->buffer, static_cast<BufferVulkan*>(dst)->buffer,
                 region);
  // Static data copied into a buffer is read by the input assembler and
  // shaders after this.
  MemoryBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_VERTEX_INPUT_BIT | kShaderStages | VK_PIPELINE_STAGE_TRANSFER_BIT,
                VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT |
                    VK_ACCESS_UNIFORM_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT);
}

void CmdVulkan::CopyTextureRegion(Texture* dst, uint32_t dst_mip, uint32_t dst_slice,
                                  uint32_t dst_x, uint32_t dst_y, Texture* src, uint32_t src_mip,
                                  uint32_t src_slice, const Rect* src_rect) {
  auto* d = static_cast<TextureVulkan*>(dst);
  auto* s = static_cast<TextureVulkan*>(src);
  EnsureLayout(d, ResourceState::kCopyDest);
  EnsureLayout(s, ResourceState::kCopySource);
  FlushBarriers();
  EndRenderPass();
  VkImageCopy region{};
  region.srcSubresource = {s->aspect, src_mip, src_slice, 1};
  region.dstSubresource = {d->aspect, dst_mip, dst_slice, 1};
  if (src_rect != nullptr) {
    region.srcOffset = {src_rect->left, src_rect->top, 0};
    region.extent = {uint32_t(src_rect->right - src_rect->left),
                     uint32_t(src_rect->bottom - src_rect->top), 1};
  } else {
    region.extent = {std::max(s->desc_.width >> src_mip, 1u),
                     std::max(s->desc_.height >> src_mip, 1u), 1};
  }
  region.dstOffset = {int32_t(dst_x), int32_t(dst_y), 0};
  rec.CopyImage(s->image, d->image, region);
}

void CmdVulkan::ResolveTexture(Texture* dst, Texture* src, ResolveMode mode) {
  auto* d = static_cast<TextureVulkan*>(dst);
  auto* s = static_cast<TextureVulkan*>(src);
  const bool depth = GetFormatInfo(s->desc_.format).depth;
  if (!depth) {
    EnsureLayout(d, ResourceState::kResolveDest);
    EnsureLayout(s, ResourceState::kResolveSource);
    FlushBarriers();
    EndRenderPass();
    VkImageResolve region{};
    region.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.extent = {s->desc_.width, s->desc_.height, 1};
    rec.ResolveImage(s->image, d->image, region);
    return;
  }
  // Depth: a render pass whose subpass resolves the depth attachment. Both
  // images go through DEPTH_STENCIL_ATTACHMENT for the pass and come back
  // to the layouts of their tracked states (kResolveSource / kResolveDest).
  const VkResolveModeFlagBits vk_mode =
      !device->depth_resolve_min_max() ? VK_RESOLVE_MODE_SAMPLE_ZERO_BIT
      : mode == ResolveMode::kMin      ? VK_RESOLVE_MODE_MIN_BIT
      : mode == ResolveMode::kMax      ? VK_RESOLVE_MODE_MAX_BIT
                                       : VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
  const ResourceState src_state = s->state_;
  const ResourceState dst_state = d->state_;
  EndRenderPass();
  PushImageBarrier(s, s->layout, ToStateInfo(src_state), ToStateInfo(ResourceState::kDepthWrite));
  PushImageBarrier(d, d->layout, ToStateInfo(dst_state), ToStateInfo(ResourceState::kDepthWrite));
  FlushBarriers();
  VkRenderPass pass = device->GetDepthResolvePass(s->vk_format, s->desc_.sample_count, vk_mode);
  VkImageView views[2] = {device->GetAttachmentView(s, 0, 0), device->GetAttachmentView(d, 0, 0)};
  VkFramebuffer fb = device->GetFramebuffer(pass, 2, views, s->desc_.width, s->desc_.height);
  if (pass != VK_NULL_HANDLE && fb != VK_NULL_HANDLE) {
    rec.BeginRenderPass(pass, fb, VkExtent2D{s->desc_.width, s->desc_.height});
    rec.EndRenderPass();
  }
  const StateInfo depth_write = ToStateInfo(ResourceState::kDepthWrite);
  PushImageBarrier(s, s->layout, depth_write, ToStateInfo(src_state));
  PushImageBarrier(d, d->layout, depth_write, ToStateInfo(dst_state));
}

TransientAlloc CmdVulkan::AllocTransient(uint32_t size, uint32_t alignment) {
  return device->ring().Alloc(size, alignment);
}

uint32_t CmdVulkan::transient_epoch() const { return device->ring().epoch(); }

void CmdVulkan::BeginEvent(const char* name) {
  if (!device->debug_utils() || vkCmdBeginDebugUtilsLabelEXT == nullptr) return;
  rec.Label(kOpBeginLabel, name);
}

void CmdVulkan::EndEvent() {
  if (!device->debug_utils() || vkCmdEndDebugUtilsLabelEXT == nullptr) return;
  rec.Label(kOpEndLabel, nullptr);
}

bool CmdVulkan::WriteTimestamp(uint32_t index) { return device->WriteTimestamp(index); }

void CmdVulkan::SetMarker(const char* name) {
  if (!device->debug_utils() || vkCmdInsertDebugUtilsLabelEXT == nullptr) return;
  rec.Label(kOpInsertLabel, name);
}

}  // namespace

Device* CreateDeviceVulkan(const DeviceDesc& desc) {
  auto* device = new DeviceVulkan(desc);
  if (!device->Initialize()) {
    delete device;
    return nullptr;
  }
  return device;
}

void DestroyDeviceVulkan(Device* device) { delete static_cast<DeviceVulkan*>(device); }

}  // namespace rhi
