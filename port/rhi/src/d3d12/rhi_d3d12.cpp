// D3D12 back end of sk8rhi.
//
// Based on rexglue-skate3 (BSD 3-Clause, Copyright (c) 2026 Tom Clay; portions
// derived from the Xenia project, Copyright (c) 2022 Ben Vanik and Xenia
// project contributors; see THIRD_PARTY/rexglue-skate3-LICENSE.txt):
//   src/graphics/d3d12/native_rhi_d3d12.cpp  resource creation, staging /
//       shader-visible descriptor heaps and the view-tuple binding cache,
//       deferred retirement with the release thread, placed-footprint copies,
//       binding defaults (the AMD unbound-root-argument lesson)
//   src/ui/d3d12/d3d12_provider.cpp          factory / adapter choice / debug
//       layer / DRED / info-queue setup
//   src/ui/d3d12/d3d12_presenter.cpp         flip-model swap chain, tearing
//   src/ui/d3d12/d3d12_submission_tracker.cpp  fence-based submission timeline
// nrhi recorded into the emulator's deferred command list and borrowed its
// queue, fences and presenter; this back end owns all of them and records
// straight into an ID3D12GraphicsCommandList.

#include <rhi/rhi.h>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <dxgi1_6.h>

#include "../common/rhi_internal.h"
#include <rhi/rhi_util.h>

namespace rhi {
namespace {

// Allocator on the process heap. The pipeline cache keeps megabytes (the library file, the pipeline list: ~20 MB
// after sessions at several MSAA settings) for the whole session; through operator new they lived in the game's
// XAllocator main heap, sized for the console, and its spawns then ran out of memory (StompAllocatorLite::MallocAligned
// writing to NULL ~50 s into free skate once the list had grown past ~20 MB).
template <typename T>
struct ProcessHeapAllocator {
  using value_type = T;
  ProcessHeapAllocator() = default;
  template <typename U>
  ProcessHeapAllocator(const ProcessHeapAllocator<U>&) {}
  T* allocate(size_t n) {
    void* p = HeapAlloc(GetProcessHeap(), 0, n * sizeof(T));
    if (p == nullptr) throw std::bad_alloc();
    return static_cast<T*>(p);
  }
  void deallocate(T* p, size_t) { HeapFree(GetProcessHeap(), 0, p); }
  template <typename U>
  bool operator==(const ProcessHeapAllocator<U>&) const { return true; }
  template <typename U>
  bool operator!=(const ProcessHeapAllocator<U>&) const { return false; }
};
using HeapBytes = std::vector<uint8_t, ProcessHeapAllocator<uint8_t>>;
using HeapRecords = std::vector<HeapBytes, ProcessHeapAllocator<HeapBytes>>;

template <typename T>
void SafeRelease(T*& p) {
  if (p != nullptr) {
    p->Release();
    p = nullptr;
  }
}

const D3D12_HEAP_PROPERTIES kHeapDefault = {D3D12_HEAP_TYPE_DEFAULT};
const D3D12_HEAP_PROPERTIES kHeapUpload = {D3D12_HEAP_TYPE_UPLOAD};
const D3D12_HEAP_PROPERTIES kHeapReadback = {D3D12_HEAP_TYPE_READBACK};

// Read state of kDefault buffers once they hold data.
const D3D12_RESOURCE_STATES kBufferReadState =
    D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_INDEX_BUFFER |
    D3D12_RESOURCE_STATE_COPY_SOURCE;

DXGI_FORMAT ToDxgi(Format format) {
  // Format values are DXGI_FORMAT values.
  return IsKnownFormat(format) ? DXGI_FORMAT(uint32_t(format)) : DXGI_FORMAT_UNKNOWN;
}

// The format the resource is created with: typeless for depth (so it can be
// read as a texture, design 4.4) and for format-cast textures.
DXGI_FORMAT ResourceFormat(Format format, uint32_t usage) {
  switch (format) {
    case Format::kD32_FLOAT:
      return DXGI_FORMAT_R32_TYPELESS;
    case Format::kD24_UNORM_S8_UINT:
      return DXGI_FORMAT_R24G8_TYPELESS;
    case Format::kD16_UNORM:
      return DXGI_FORMAT_R16_TYPELESS;
    case Format::kD32_FLOAT_S8X24_UINT:
      return DXGI_FORMAT_R32G8X24_TYPELESS;
    default:
      break;
  }
  if (usage & kTextureUsageFormatCast) {
    switch (format) {
      case Format::kR8G8B8A8_UNORM:
      case Format::kR8G8B8A8_UNORM_SRGB:
        return DXGI_FORMAT_R8G8B8A8_TYPELESS;
      case Format::kB8G8R8A8_UNORM:
      case Format::kB8G8R8A8_UNORM_SRGB:
        return DXGI_FORMAT_B8G8R8A8_TYPELESS;
      case Format::kB8G8R8X8_UNORM:
      case Format::kB8G8R8X8_UNORM_SRGB:
        return DXGI_FORMAT_B8G8R8X8_TYPELESS;
      case Format::kBC1_UNORM:
      case Format::kBC1_UNORM_SRGB:
        return DXGI_FORMAT_BC1_TYPELESS;
      case Format::kBC2_UNORM:
      case Format::kBC2_UNORM_SRGB:
        return DXGI_FORMAT_BC2_TYPELESS;
      case Format::kBC3_UNORM:
      case Format::kBC3_UNORM_SRGB:
        return DXGI_FORMAT_BC3_TYPELESS;
      default:
        break;
    }
  }
  return ToDxgi(format);
}

// The shader-readable view format of a depth texture's depth / stencil plane.
DXGI_FORMAT DepthReadFormat(Format format, bool stencil) {
  switch (format) {
    case Format::kD32_FLOAT:
      return DXGI_FORMAT_R32_FLOAT;
    case Format::kD24_UNORM_S8_UINT:
      return stencil ? DXGI_FORMAT_X24_TYPELESS_G8_UINT : DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    case Format::kD16_UNORM:
      return DXGI_FORMAT_R16_UNORM;
    case Format::kD32_FLOAT_S8X24_UINT:
      return stencil ? DXGI_FORMAT_X32_TYPELESS_G8X24_UINT
                     : DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
    default:
      return DXGI_FORMAT_UNKNOWN;
  }
}

// Placed-footprint format of plane 0 for buffer copies.
DXGI_FORMAT CopyFormat(Format format) {
  switch (format) {
    case Format::kD32_FLOAT:
    case Format::kD24_UNORM_S8_UINT:
    case Format::kD32_FLOAT_S8X24_UINT:
      return DXGI_FORMAT_R32_TYPELESS;
    case Format::kD16_UNORM:
      return DXGI_FORMAT_R16_TYPELESS;
    default:
      return ToDxgi(format);
  }
}

D3D12_RESOURCE_STATES ToStates(ResourceState state) {
  switch (state) {
    case ResourceState::kRenderTarget:
      return D3D12_RESOURCE_STATE_RENDER_TARGET;
    case ResourceState::kDepthWrite:
      return D3D12_RESOURCE_STATE_DEPTH_WRITE;
    case ResourceState::kDepthRead:
      return D3D12_RESOURCE_STATE_DEPTH_READ | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE |
             D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    case ResourceState::kShaderResource:
      return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE |
             D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    case ResourceState::kCopySource:
      return D3D12_RESOURCE_STATE_COPY_SOURCE;
    case ResourceState::kCopyDest:
      return D3D12_RESOURCE_STATE_COPY_DEST;
    case ResourceState::kResolveSource:
      return D3D12_RESOURCE_STATE_RESOLVE_SOURCE;
    case ResourceState::kResolveDest:
      return D3D12_RESOURCE_STATE_RESOLVE_DEST;
    case ResourceState::kPresent:
      return D3D12_RESOURCE_STATE_PRESENT;
    case ResourceState::kCommon:
    default:
      return D3D12_RESOURCE_STATE_COMMON;
  }
}

UINT8 ToShaderComponentMapping(Swizzle swizzle) {
  switch (swizzle) {
    case Swizzle::kX:
      return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_0;
    case Swizzle::kY:
      return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_1;
    case Swizzle::kZ:
      return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_2;
    case Swizzle::kW:
      return D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_3;
    case Swizzle::kZero:
      return D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_0;
    case Swizzle::kOne:
    default:
      return D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1;
  }
}

D3D12_BLEND ToBlend(BlendFactor factor, bool alpha_factor_supported) {
  switch (factor) {
    case BlendFactor::kZero:
      return D3D12_BLEND_ZERO;
    case BlendFactor::kOne:
      return D3D12_BLEND_ONE;
    case BlendFactor::kSrcColor:
      return D3D12_BLEND_SRC_COLOR;
    case BlendFactor::kInvSrcColor:
      return D3D12_BLEND_INV_SRC_COLOR;
    case BlendFactor::kSrcAlpha:
      return D3D12_BLEND_SRC_ALPHA;
    case BlendFactor::kInvSrcAlpha:
      return D3D12_BLEND_INV_SRC_ALPHA;
    case BlendFactor::kDestColor:
      return D3D12_BLEND_DEST_COLOR;
    case BlendFactor::kInvDestColor:
      return D3D12_BLEND_INV_DEST_COLOR;
    case BlendFactor::kDestAlpha:
      return D3D12_BLEND_DEST_ALPHA;
    case BlendFactor::kInvDestAlpha:
      return D3D12_BLEND_INV_DEST_ALPHA;
    case BlendFactor::kBlendFactor:
      return D3D12_BLEND_BLEND_FACTOR;
    case BlendFactor::kInvBlendFactor:
      return D3D12_BLEND_INV_BLEND_FACTOR;
    // Without ALPHA_FACTOR support the colour factor stands in (the owner
    // then replicates the factor's alpha into rgb, re_pc_format_tables.h).
    case BlendFactor::kConstantAlpha:
      return alpha_factor_supported ? D3D12_BLEND_ALPHA_FACTOR : D3D12_BLEND_BLEND_FACTOR;
    case BlendFactor::kInvConstantAlpha:
      return alpha_factor_supported ? D3D12_BLEND_INV_ALPHA_FACTOR
                                    : D3D12_BLEND_INV_BLEND_FACTOR;
    case BlendFactor::kSrcAlphaSat:
      return D3D12_BLEND_SRC_ALPHA_SAT;
  }
  return D3D12_BLEND_ONE;
}

D3D12_BLEND_OP ToBlendOp(BlendOp op) {
  switch (op) {
    case BlendOp::kSubtract:
      return D3D12_BLEND_OP_SUBTRACT;
    case BlendOp::kMin:
      return D3D12_BLEND_OP_MIN;
    case BlendOp::kMax:
      return D3D12_BLEND_OP_MAX;
    case BlendOp::kRevSubtract:
      return D3D12_BLEND_OP_REV_SUBTRACT;
    case BlendOp::kAdd:
    default:
      return D3D12_BLEND_OP_ADD;
  }
}

// D3DCMPFUNC / D3DSTENCILOP + 1 (design 2.4).
D3D12_COMPARISON_FUNC ToCompare(CompareFunc func) {
  return D3D12_COMPARISON_FUNC(uint32_t(func) + 1);
}
D3D12_STENCIL_OP ToStencilOp(StencilOp op) { return D3D12_STENCIL_OP(uint32_t(op) + 1); }

D3D12_TEXTURE_ADDRESS_MODE ToAddress(AddressMode mode) {
  switch (mode) {
    case AddressMode::kWrap:
      return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    case AddressMode::kMirror:
      return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
    case AddressMode::kMirrorOnce:
      return D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE;
    case AddressMode::kBorder:
      return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    case AddressMode::kClamp:
    default:
      return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
  }
}

D3D_PRIMITIVE_TOPOLOGY ToTopology(PrimitiveTopology topology) {
  switch (topology) {
    case PrimitiveTopology::kPointList:
      return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
    case PrimitiveTopology::kLineList:
      return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
    case PrimitiveTopology::kLineStrip:
      return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
    case PrimitiveTopology::kTriangleStrip:
      return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
    case PrimitiveTopology::kTriangleList:
    default:
      return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
  }
}

class DeviceD3D12;

// A block of the small default-buffer sub-allocator (DeviceD3D12::CreateBuffer): one committed
// resource shared by every buffer placed in it, so one tracked state.
struct BufferBlockD3D12 {
  ID3D12Resource* resource = nullptr;
  D3D12_GPU_VIRTUAL_ADDRESS gpu_va = 0;
  D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;  // owner thread
};

class BufferD3D12 : public Buffer {
 public:
  uint64_t size() const override { return size_; }
  // Tracked state of kDefault buffers (owner thread): the block's for a sub-allocated buffer.
  D3D12_RESOURCE_STATES& State() { return block != nullptr ? block->state : state; }

  ID3D12Resource* resource = nullptr;  // the block's resource for a sub-allocated buffer
  D3D12_GPU_VIRTUAL_ADDRESS gpu_va = 0;
  void* mapping = nullptr;
  uint64_t size_ = 0;
  HeapKind heap = HeapKind::kDefault;
  D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
  // Sub-allocated: the block, the buffer's offset in it (added to every offset into `resource`) and
  // its size class.
  BufferBlockD3D12* block = nullptr;
  uint64_t base = 0;
  uint32_t size_class = 0;
};

class TextureD3D12 : public Texture {
 public:
  const TextureDesc& desc() const override { return desc_; }
  ResourceState state() const override { return state_; }

  struct TargetView {
    uint32_t mip;
    uint32_t slice;
    uint32_t slot;
    bool read_only;  // DSV usable while the texture is in kDepthRead
  };

  ID3D12Resource* resource = nullptr;
  TextureDesc desc_;
  DXGI_FORMAT dxgi_format = DXGI_FORMAT_UNKNOWN;  // fully typed
  ResourceState state_ = ResourceState::kCommon;
  // RTV / DSV slots, created on first use by the owner thread.
  std::vector<TargetView> target_views;
  bool is_back_buffer = false;
};

class TextureViewD3D12 : public TextureView {
 public:
  // Slot in the non-shader-visible staging heap; copied from there into
  // shader-visible table runs.
  uint32_t staging_slot = ~0u;
};

class SamplerD3D12 : public Sampler {
 public:
  uint32_t staging_slot = ~0u;
};

class BindingLayoutD3D12 : public BindingLayout {
 public:
  ID3D12RootSignature* root_signature = nullptr;
  uint64_t blob_hash = 0;  // of the serialized root signature (pipeline cache names)
  std::vector<uint8_t> blob;  // the serialized root signature (pipeline list)
  uint32_t param_count = 0;
  BindingParamKind kinds[kMaxBindingParams] = {};
  uint32_t counts[kMaxBindingParams] = {};
};

class ShaderD3D12 : public Shader {
 public:
  std::vector<uint8_t> code;
  uint64_t hash = 0;  // of the code (pipeline cache names)
};

class PipelineD3D12 : public Pipeline {
 public:
  ID3D12PipelineState* pso = nullptr;
};

// ---------------------------------------------------------------------------
// ListRec: every ID3D12GraphicsCommandList call of the back end goes through here. Direct (stream ==
// nullptr): the call is made at once, as before. Deferred (RHI_DEFERRED_LIST, on by default with the
// submission thread): the call is appended to a compact stream that the submission thread replays into
// the list before it closes and executes it, so the driver's recording cost leaves the owner thread. All
// state tracking (resource states, descriptor tables, target views, the binding cache) stays on the owner
// thread at record time; the stream only holds the final D3D12 arguments. Lifetimes hold because every
// object or descriptor slot a stream names is retired against the submission being recorded, and that
// submission's fence completes only after the replay and the execution.
// ---------------------------------------------------------------------------

struct ListStream {
  uint8_t* data = nullptr;
  size_t size = 0;
  size_t capacity = 0;
  ~ListStream() { std::free(data); }
  uint8_t* Reserve(size_t n) {
    if (size + n > capacity) {
      size_t c = capacity != 0 ? capacity * 2 : 256 * 1024;
      while (c < size + n) c *= 2;
      data = static_cast<uint8_t*>(std::realloc(data, c));
      capacity = c;
    }
    uint8_t* p = data + size;
    size += n;
    return p;
  }
};

class ListRec {
 public:
  enum Op : uint32_t {
    kSetDescriptorHeaps,
    kSetRootSignature,
    kSetRootCbv,
    kSetPipelineState,
    kSetRootTable,
    kSetRenderTargets,
    kClearRtv,
    kClearDsv,
    kViewport,
    kScissor,
    kStencilRef,
    kBlendFactor,
    kVertexBuffer,
    kIndexBuffer,
    kTopology,
    kDraw,
    kDrawIndexed,
    kCopyTexture,
    kCopyBuffer,
    kResolve,
    kResolveRegion,
    kBarriers,
    kBeginEvent,
    kEndEvent,
    kMarker,
    kEndQuery,
    kResolveQuery,
  };

  ID3D12GraphicsCommandList* list = nullptr;
  ID3D12GraphicsCommandList1* list1 = nullptr;  // optional (depth resolve)
  ListStream* stream = nullptr;                 // deferred when set
  bool has_list1 = false;                       // list1 support of the lists (deferred mode decides on it)

  bool deferred() const { return stream != nullptr; }

  void SetDescriptorHeaps(ID3D12DescriptorHeap* a, ID3D12DescriptorHeap* b) {
    if (!stream) {
      ID3D12DescriptorHeap* heaps[] = {a, b};
      list->SetDescriptorHeaps(2, heaps);
      return;
    }
    struct P { ID3D12DescriptorHeap* a; ID3D12DescriptorHeap* b; } p{a, b};
    Put(kSetDescriptorHeaps, p);
  }
  void SetGraphicsRootSignature(ID3D12RootSignature* rs) {
    if (!stream) return list->SetGraphicsRootSignature(rs);
    Put(kSetRootSignature, rs);
  }
  void SetGraphicsRootConstantBufferView(UINT i, D3D12_GPU_VIRTUAL_ADDRESS va) {
    if (!stream) return list->SetGraphicsRootConstantBufferView(i, va);
    struct P { UINT i; D3D12_GPU_VIRTUAL_ADDRESS va; } p{i, va};
    Put(kSetRootCbv, p);
  }
  void SetPipelineState(ID3D12PipelineState* pso) {
    if (!stream) return list->SetPipelineState(pso);
    Put(kSetPipelineState, pso);
  }
  void SetGraphicsRootDescriptorTable(UINT i, D3D12_GPU_DESCRIPTOR_HANDLE h) {
    if (!stream) return list->SetGraphicsRootDescriptorTable(i, h);
    struct P { UINT i; D3D12_GPU_DESCRIPTOR_HANDLE h; } p{i, h};
    Put(kSetRootTable, p);
  }
  void OMSetRenderTargets(UINT count, const D3D12_CPU_DESCRIPTOR_HANDLE* rtvs,
                          const D3D12_CPU_DESCRIPTOR_HANDLE* dsv) {
    if (!stream) return list->OMSetRenderTargets(count, count != 0 ? rtvs : nullptr, FALSE, dsv);
    struct P {
      UINT count;
      UINT has_dsv;
      D3D12_CPU_DESCRIPTOR_HANDLE dsv;
      D3D12_CPU_DESCRIPTOR_HANDLE rtvs[D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT];
    } p;
    p.count = count;
    p.has_dsv = dsv != nullptr ? 1 : 0;
    p.dsv = dsv != nullptr ? *dsv : D3D12_CPU_DESCRIPTOR_HANDLE{};
    for (UINT i = 0; i < count; ++i) p.rtvs[i] = rtvs[i];
    Put(kSetRenderTargets, p);
  }
  void ClearRenderTargetView(D3D12_CPU_DESCRIPTOR_HANDLE rtv, const float color[4], const D3D12_RECT* rect) {
    if (!stream) return list->ClearRenderTargetView(rtv, color, rect != nullptr ? 1 : 0, rect);
    struct P { D3D12_CPU_DESCRIPTOR_HANDLE rtv; float color[4]; UINT has_rect; D3D12_RECT rect; } p;
    p.rtv = rtv;
    std::memcpy(p.color, color, sizeof(p.color));
    p.has_rect = rect != nullptr ? 1 : 0;
    p.rect = rect != nullptr ? *rect : D3D12_RECT{};
    Put(kClearRtv, p);
  }
  void ClearDepthStencilView(D3D12_CPU_DESCRIPTOR_HANDLE dsv, D3D12_CLEAR_FLAGS flags, float depth,
                             UINT8 stencil, const D3D12_RECT* rect) {
    if (!stream) return list->ClearDepthStencilView(dsv, flags, depth, stencil, rect != nullptr ? 1 : 0, rect);
    struct P { D3D12_CPU_DESCRIPTOR_HANDLE dsv; D3D12_CLEAR_FLAGS flags; float depth; UINT stencil; UINT has_rect; D3D12_RECT rect; } p;
    p.dsv = dsv;
    p.flags = flags;
    p.depth = depth;
    p.stencil = stencil;
    p.has_rect = rect != nullptr ? 1 : 0;
    p.rect = rect != nullptr ? *rect : D3D12_RECT{};
    Put(kClearDsv, p);
  }
  void RSSetViewport(const D3D12_VIEWPORT& vp) {
    if (!stream) return list->RSSetViewports(1, &vp);
    Put(kViewport, vp);
  }
  void RSSetScissorRect(const D3D12_RECT& r) {
    if (!stream) return list->RSSetScissorRects(1, &r);
    Put(kScissor, r);
  }
  void OMSetStencilRef(UINT ref) {
    if (!stream) return list->OMSetStencilRef(ref);
    Put(kStencilRef, ref);
  }
  void OMSetBlendFactor(const float rgba[4]) {
    if (!stream) return list->OMSetBlendFactor(rgba);
    struct P { float v[4]; } p;
    std::memcpy(p.v, rgba, sizeof(p.v));
    Put(kBlendFactor, p);
  }
  void IASetVertexBuffer(UINT slot, const D3D12_VERTEX_BUFFER_VIEW& view) {
    if (!stream) return list->IASetVertexBuffers(slot, 1, &view);
    struct P { UINT slot; D3D12_VERTEX_BUFFER_VIEW view; } p{slot, view};
    Put(kVertexBuffer, p);
  }
  void IASetIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& view) {
    if (!stream) return list->IASetIndexBuffer(&view);
    Put(kIndexBuffer, view);
  }
  void IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY t) {
    if (!stream) return list->IASetPrimitiveTopology(t);
    Put(kTopology, t);
  }
  void DrawInstanced(UINT vertex_count, UINT instance_count, UINT start_vertex, UINT start_instance) {
    if (!stream) return list->DrawInstanced(vertex_count, instance_count, start_vertex, start_instance);
    struct P { UINT a, b, c, d; } p{vertex_count, instance_count, start_vertex, start_instance};
    Put(kDraw, p);
  }
  void DrawIndexedInstanced(UINT index_count, UINT instance_count, UINT start_index, INT base_vertex,
                            UINT start_instance) {
    if (!stream) {
      return list->DrawIndexedInstanced(index_count, instance_count, start_index, base_vertex, start_instance);
    }
    struct P { UINT a, b, c; INT d; UINT e; } p{index_count, instance_count, start_index, base_vertex, start_instance};
    Put(kDrawIndexed, p);
  }
  void CopyTextureRegion(const D3D12_TEXTURE_COPY_LOCATION& dst, UINT x, UINT y, UINT z,
                         const D3D12_TEXTURE_COPY_LOCATION& src, const D3D12_BOX* box) {
    if (!stream) return list->CopyTextureRegion(&dst, x, y, z, &src, box);
    struct P { D3D12_TEXTURE_COPY_LOCATION dst; UINT x, y, z, has_box; D3D12_TEXTURE_COPY_LOCATION src; D3D12_BOX box; } p;
    p.dst = dst;
    p.x = x;
    p.y = y;
    p.z = z;
    p.has_box = box != nullptr ? 1 : 0;
    p.src = src;
    p.box = box != nullptr ? *box : D3D12_BOX{};
    Put(kCopyTexture, p);
  }
  void CopyBufferRegion(ID3D12Resource* d, UINT64 doff, ID3D12Resource* s, UINT64 soff, UINT64 size) {
    if (!stream) return list->CopyBufferRegion(d, doff, s, soff, size);
    struct P { ID3D12Resource* d; ID3D12Resource* s; UINT64 doff, soff, size; } p{d, s, doff, soff, size};
    Put(kCopyBuffer, p);
  }
  void ResolveSubresource(ID3D12Resource* d, ID3D12Resource* s, DXGI_FORMAT format) {
    if (!stream) return list->ResolveSubresource(d, 0, s, 0, format);
    struct P { ID3D12Resource* d; ID3D12Resource* s; DXGI_FORMAT f; } p{d, s, format};
    Put(kResolve, p);
  }
  void ResolveSubresourceRegion(ID3D12Resource* d, ID3D12Resource* s, DXGI_FORMAT format,
                                D3D12_RESOLVE_MODE mode) {
    if (!stream) return list1->ResolveSubresourceRegion(d, 0, 0, 0, s, 0, nullptr, format, mode);
    struct P { ID3D12Resource* d; ID3D12Resource* s; DXGI_FORMAT f; D3D12_RESOLVE_MODE m; } p{d, s, format, mode};
    Put(kResolveRegion, p);
  }
  void ResourceBarrier(UINT count, const D3D12_RESOURCE_BARRIER* barriers) {
    if (!stream) return list->ResourceBarrier(count, barriers);
    const size_t bytes = size_t(count) * sizeof(D3D12_RESOURCE_BARRIER);
    uint8_t* p = stream->Reserve(8 + Align4(bytes));
    const uint32_t op = kBarriers;
    std::memcpy(p, &op, 4);
    std::memcpy(p + 4, &count, 4);
    std::memcpy(p + 8, barriers, bytes);
  }
  void BeginEvent(UINT metadata, const void* data, UINT size) { Blob(kBeginEvent, metadata, data, size); }
  void SetMarker(UINT metadata, const void* data, UINT size) { Blob(kMarker, metadata, data, size); }
  void EndEvent() {
    if (!stream) return list->EndEvent();
    const uint32_t op = kEndEvent;
    std::memcpy(stream->Reserve(4), &op, 4);
  }
  void EndQuery(ID3D12QueryHeap* heap, D3D12_QUERY_TYPE type, UINT index) {
    if (!stream) return list->EndQuery(heap, type, index);
    struct P { ID3D12QueryHeap* h; D3D12_QUERY_TYPE t; UINT i; } p{heap, type, index};
    Put(kEndQuery, p);
  }
  void ResolveQueryData(ID3D12QueryHeap* heap, D3D12_QUERY_TYPE type, UINT start, UINT count,
                        ID3D12Resource* dst, UINT64 offset) {
    if (!stream) return list->ResolveQueryData(heap, type, start, count, dst, offset);
    struct P { ID3D12QueryHeap* h; D3D12_QUERY_TYPE t; UINT start, count; ID3D12Resource* dst; UINT64 offset; } p{
        heap, type, start, count, dst, offset};
    Put(kResolveQuery, p);
  }

  // Replays a stream into a list (the submission thread).
  static void Replay(const ListStream& s, ID3D12GraphicsCommandList* list, ID3D12GraphicsCommandList1* list1);

 private:
  static size_t Align4(size_t n) { return (n + 3) & ~size_t(3); }
  template <typename T>
  void Put(uint32_t op, const T& payload) {
    uint8_t* p = stream->Reserve(4 + Align4(sizeof(T)));
    std::memcpy(p, &op, 4);
    std::memcpy(p + 4, &payload, sizeof(T));
  }
  void Blob(uint32_t op, UINT metadata, const void* data, UINT size) {
    if (!stream) {
      if (op == kBeginEvent) list->BeginEvent(metadata, data, size);
      else list->SetMarker(metadata, data, size);
      return;
    }
    uint8_t* p = stream->Reserve(12 + Align4(size));
    std::memcpy(p, &op, 4);
    std::memcpy(p + 4, &metadata, 4);
    std::memcpy(p + 8, &size, 4);
    std::memcpy(p + 12, data, size);
  }
};

void ListRec::Replay(const ListStream& s, ID3D12GraphicsCommandList* list, ID3D12GraphicsCommandList1* list1) {
  const uint8_t* p = s.data;
  const uint8_t* const end = s.data + s.size;
  auto get = [&p](auto& out) {
    std::memcpy(&out, p, sizeof(out));
    p += Align4(sizeof(out));
  };
  while (p < end) {
    uint32_t op;
    std::memcpy(&op, p, 4);
    p += 4;
    switch (op) {
      case kSetDescriptorHeaps: {
        struct P { ID3D12DescriptorHeap* a; ID3D12DescriptorHeap* b; } v;
        get(v);
        ID3D12DescriptorHeap* heaps[] = {v.a, v.b};
        list->SetDescriptorHeaps(2, heaps);
        break;
      }
      case kSetRootSignature: { ID3D12RootSignature* v; get(v); list->SetGraphicsRootSignature(v); break; }
      case kSetRootCbv: {
        struct P { UINT i; D3D12_GPU_VIRTUAL_ADDRESS va; } v;
        get(v);
        list->SetGraphicsRootConstantBufferView(v.i, v.va);
        break;
      }
      case kSetPipelineState: { ID3D12PipelineState* v; get(v); list->SetPipelineState(v); break; }
      case kSetRootTable: {
        struct P { UINT i; D3D12_GPU_DESCRIPTOR_HANDLE h; } v;
        get(v);
        list->SetGraphicsRootDescriptorTable(v.i, v.h);
        break;
      }
      case kSetRenderTargets: {
        struct P {
          UINT count;
          UINT has_dsv;
          D3D12_CPU_DESCRIPTOR_HANDLE dsv;
          D3D12_CPU_DESCRIPTOR_HANDLE rtvs[D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT];
        } v;
        get(v);
        list->OMSetRenderTargets(v.count, v.count != 0 ? v.rtvs : nullptr, FALSE, v.has_dsv ? &v.dsv : nullptr);
        break;
      }
      case kClearRtv: {
        struct P { D3D12_CPU_DESCRIPTOR_HANDLE rtv; float color[4]; UINT has_rect; D3D12_RECT rect; } v;
        get(v);
        list->ClearRenderTargetView(v.rtv, v.color, v.has_rect, v.has_rect ? &v.rect : nullptr);
        break;
      }
      case kClearDsv: {
        struct P { D3D12_CPU_DESCRIPTOR_HANDLE dsv; D3D12_CLEAR_FLAGS flags; float depth; UINT stencil; UINT has_rect; D3D12_RECT rect; } v;
        get(v);
        list->ClearDepthStencilView(v.dsv, v.flags, v.depth, UINT8(v.stencil), v.has_rect, v.has_rect ? &v.rect : nullptr);
        break;
      }
      case kViewport: { D3D12_VIEWPORT v; get(v); list->RSSetViewports(1, &v); break; }
      case kScissor: { D3D12_RECT v; get(v); list->RSSetScissorRects(1, &v); break; }
      case kStencilRef: { UINT v; get(v); list->OMSetStencilRef(v); break; }
      case kBlendFactor: { struct P { float v[4]; } v; get(v); list->OMSetBlendFactor(v.v); break; }
      case kVertexBuffer: {
        struct P { UINT slot; D3D12_VERTEX_BUFFER_VIEW view; } v;
        get(v);
        list->IASetVertexBuffers(v.slot, 1, &v.view);
        break;
      }
      case kIndexBuffer: { D3D12_INDEX_BUFFER_VIEW v; get(v); list->IASetIndexBuffer(&v); break; }
      case kTopology: { D3D_PRIMITIVE_TOPOLOGY v; get(v); list->IASetPrimitiveTopology(v); break; }
      case kDraw: { struct P { UINT a, b, c, d; } v; get(v); list->DrawInstanced(v.a, v.b, v.c, v.d); break; }
      case kDrawIndexed: {
        struct P { UINT a, b, c; INT d; UINT e; } v;
        get(v);
        list->DrawIndexedInstanced(v.a, v.b, v.c, v.d, v.e);
        break;
      }
      case kCopyTexture: {
        struct P { D3D12_TEXTURE_COPY_LOCATION dst; UINT x, y, z, has_box; D3D12_TEXTURE_COPY_LOCATION src; D3D12_BOX box; } v;
        get(v);
        list->CopyTextureRegion(&v.dst, v.x, v.y, v.z, &v.src, v.has_box ? &v.box : nullptr);
        break;
      }
      case kCopyBuffer: {
        struct P { ID3D12Resource* d; ID3D12Resource* s; UINT64 doff, soff, size; } v;
        get(v);
        list->CopyBufferRegion(v.d, v.doff, v.s, v.soff, v.size);
        break;
      }
      case kResolve: {
        struct P { ID3D12Resource* d; ID3D12Resource* s; DXGI_FORMAT f; } v;
        get(v);
        list->ResolveSubresource(v.d, 0, v.s, 0, v.f);
        break;
      }
      case kResolveRegion: {
        struct P { ID3D12Resource* d; ID3D12Resource* s; DXGI_FORMAT f; D3D12_RESOLVE_MODE m; } v;
        get(v);
        if (list1 != nullptr) list1->ResolveSubresourceRegion(v.d, 0, 0, 0, v.s, 0, nullptr, v.f, v.m);
        break;
      }
      case kBarriers: {
        UINT count;
        std::memcpy(&count, p, 4);
        p += 4;
        const size_t bytes = size_t(count) * sizeof(D3D12_RESOURCE_BARRIER);
        if ((reinterpret_cast<uintptr_t>(p) % alignof(D3D12_RESOURCE_BARRIER)) == 0) {
          list->ResourceBarrier(count, reinterpret_cast<const D3D12_RESOURCE_BARRIER*>(p));
        } else {
          std::vector<D3D12_RESOURCE_BARRIER> copy(count);
          std::memcpy(copy.data(), p, bytes);
          list->ResourceBarrier(count, copy.data());
        }
        p += Align4(bytes);
        break;
      }
      case kBeginEvent:
      case kMarker: {
        UINT metadata, size;
        std::memcpy(&metadata, p, 4);
        std::memcpy(&size, p + 4, 4);
        p += 8;
        if (op == kBeginEvent) list->BeginEvent(metadata, p, size);
        else list->SetMarker(metadata, p, size);
        p += Align4(size);
        break;
      }
      case kEndEvent: list->EndEvent(); break;
      case kEndQuery: {
        struct P { ID3D12QueryHeap* h; D3D12_QUERY_TYPE t; UINT i; } v;
        get(v);
        list->EndQuery(v.h, v.t, v.i);
        break;
      }
      case kResolveQuery: {
        struct P { ID3D12QueryHeap* h; D3D12_QUERY_TYPE t; UINT start, count; ID3D12Resource* dst; UINT64 offset; } v;
        get(v);
        list->ResolveQueryData(v.h, v.t, v.start, v.count, v.dst, v.offset);
        break;
      }
      default:
        assert(false && "unknown deferred list op");
        return;
    }
  }
}

// ---------------------------------------------------------------------------

class CmdD3D12 : public Cmd {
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

  // A fresh command list carries no state.
  void ResetState();
  void BufferBarrier(BufferD3D12* buffer, D3D12_RESOURCE_STATES after);
  void MarkTablesDirty(bool samplers_only);
  void ForgetLayout(const BindingLayout* layout) {
    if (layout_ == layout) layout_ = nullptr;
  }

  DeviceD3D12* device = nullptr;
  ListRec list;  // the frame's command list, direct or deferred (ListRec)

 private:
  void PushBarrier(ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
                   D3D12_RESOURCE_STATES after);
  void CommitTables();
  void EnsureBufferReadable(Buffer* buffer);

  struct Table {
    void* entries[kMaxTableSize] = {};
    bool dirty = false;
    UINT64 bound_handle = 0;
  };

  std::vector<D3D12_RESOURCE_BARRIER> pending_barriers_;
  BindingLayoutD3D12* layout_ = nullptr;
  ID3D12PipelineState* pso_ = nullptr;
  Table tables_[kMaxBindingParams];
  D3D12_GPU_VIRTUAL_ADDRESS cbv_[kMaxBindingParams] = {};
  bool any_table_dirty_ = false;
  D3D_PRIMITIVE_TOPOLOGY topology_ = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
  // The vertex / index buffer views last set in this list: the same view again is not re-recorded.
  D3D12_VERTEX_BUFFER_VIEW vb_views_[kMaxVertexStreams] = {};
  bool vb_set_[kMaxVertexStreams] = {};
  D3D12_INDEX_BUFFER_VIEW ib_view_ = {};
  bool ib_set_ = false;
};

class SwapChainD3D12;

class DeviceD3D12 : public Device {
 public:
  explicit DeviceD3D12(const DeviceDesc& desc) : desc_(desc) {
    log_.fn = desc.log;
    log_.user = desc.log_user;
  }

  bool Initialize();
  ~DeviceD3D12() override;

  Backend backend() const override { return Backend::kD3D12; }
  const char* adapter_name() const override { return adapter_name_.c_str(); }

  Buffer* CreateBuffer(const BufferDesc& desc) override;
  Texture* CreateTexture(const TextureDesc& desc) override;
  void* Map(Buffer* buffer) override;
  void Unmap(Buffer* buffer) override;
  void InvalidateForRead(Buffer*, uint64_t, uint64_t) override {}

  void DestroyDeferred(Buffer* buffer) override;
  void DestroyDeferred(Texture* texture) override;
  void DestroyDeferred(TextureView* view) override;
  void DestroyDeferred(Pipeline* pipeline) override;
  void DestroyDeferred(Shader* shader) override;
  void DestroyDeferred(BindingLayout* layout) override;

  void AcquireThreadOwnership() override {
    owner_thread_.store(GetCurrentThreadId(), std::memory_order_release);
  }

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
    return fence_ != nullptr ? fence_->GetCompletedValue() : 0;
  }
  void WaitForSubmission(uint64_t submission) override;
  void WaitForFence(uint64_t submission);  // WaitForSubmission without the kGpuWait event
  // Present is queue work after the frame's signal: give it a submission
  // of its own so waits and retirement cover the back buffer it reads.
  void SignalAfterPresent() {
    const uint64_t value = submission_current_.load(std::memory_order_relaxed);
    queue_->Signal(fence_, value);
    submission_current_.store(value + 1, std::memory_order_release);
  }
  void WaitIdle() override;

  void SetDebugName(Texture* texture, const char* name) override;
  void SetDebugName(Buffer* buffer, const char* name) override;
  uint32_t ValidationErrorCount() override {
    PollInfoQueue();
    return validation_errors_;
  }

  void* NativeTextureHandle(Texture* texture) const override {
    return texture != nullptr ? static_cast<TextureD3D12*>(texture)->resource : nullptr;
  }
  void* NativeQueueHandle() const override { return queue_; }
  uint64_t FrameTimestampSerial() const override { return ts_serial_; }
  uint32_t ReadFrameTimestamps(uint64_t* ticks, uint64_t* serial,
                               double* ticks_per_second) override;
  bool WriteTimestamp(uint32_t index);

  // --- internals shared with CmdD3D12 / SwapChainD3D12 ---

  void CheckOwner() const {
#ifndef NDEBUG
    if (owner_thread_.load(std::memory_order_acquire) != GetCurrentThreadId()) {
      log_.Log(LogLevel::kError, "owner-thread-only RHI call from thread %lu",
               GetCurrentThreadId());
      assert(!"sk8rhi: owner-thread-only call from another thread");
    }
#else
    // RHI_CHECK_OWNER=1: the same check in release builds (logged, the first 20).
    static const bool check = std::getenv("RHI_CHECK_OWNER") != nullptr;
    if (check && owner_thread_.load(std::memory_order_acquire) != GetCurrentThreadId()) {
      static std::atomic<int> reported{0};
      if (reported.fetch_add(1) < 20)
        log_.Log(LogLevel::kError, "owner-thread-only RHI call from thread %lu (owner %lu)",
                 GetCurrentThreadId(), static_cast<unsigned long>(owner_thread_.load()));
    }
#endif
  }
  void CheckOwnerPublic() const { CheckOwner(); }

  D3D12_CPU_DESCRIPTOR_HANDLE Handle(ID3D12DescriptorHeap* heap, uint32_t slot,
                                     uint32_t increment) const {
    D3D12_CPU_DESCRIPTOR_HANDLE handle = heap->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += SIZE_T(slot) * increment;
    return handle;
  }
  D3D12_CPU_DESCRIPTOR_HANDLE StagingHandle(uint32_t slot) const {
    return Handle(staging_heap_, slot, view_size_);
  }
  D3D12_CPU_DESCRIPTOR_HANDLE SamplerStagingHandle(uint32_t slot) const {
    return Handle(sampler_staging_heap_, slot, sampler_size_);
  }
  D3D12_CPU_DESCRIPTOR_HANDLE RtvHandle(uint32_t slot) const {
    return Handle(rtv_heap_, slot, rtv_size_);
  }
  D3D12_CPU_DESCRIPTOR_HANDLE DsvHandle(uint32_t slot) const {
    return Handle(dsv_heap_, slot, dsv_size_);
  }

  // RTV / DSV of one mip / slice of a texture, created on first use.
  bool GetTargetView(TextureD3D12* texture, uint32_t mip, uint32_t slice,
                     D3D12_CPU_DESCRIPTOR_HANDLE* out, bool read_only = false);

  // Shader-visible run holding the table's entries (nullptr entries get the
  // null texture / default sampler). Cached by the entry tuple.
  bool GetTableBinding(void* const* entries, uint32_t count, bool samplers, UINT64* gpu_out);

  ID3D12Device* d3d() const { return device_; }
  ID3D12CommandQueue* queue() const { return queue_; }
  IDXGIFactory2* factory() const { return factory_; }
  ID3D12DescriptorHeap* srv_heap() const { return srv_heap_; }
  ID3D12DescriptorHeap* sampler_heap() const { return sampler_heap_; }
  D3D12_GPU_VIRTUAL_ADDRESS default_buffer_va() const { return default_buffer_va_; }
  bool tearing_supported() const { return tearing_supported_; }
  const Logger& log() const { return log_; }
  TransientRing& ring() { return ring_; }
  bool in_frame() const { return in_frame_; }

  // Retires any COM object against the current submission. Thread-safe.
  void Retire(IUnknown* object) {
    if (object == nullptr) return;
    std::lock_guard<std::mutex> lock(mutex_);
    retired_.push_back(RetiredObject{object, CurrentSubmission()});
  }
  void RetireTargetViews(TextureD3D12* texture);

 private:
  static constexpr uint32_t kStagingViews = 16384;
  // Every view tuple a frame binds holds slots until it is evicted; busy views (the Death Race streets) bind more
  // than 65536 in one frame. Tier 1 hardware takes 1,000,000.
  static constexpr uint32_t kShaderVisibleViews = 262144;
  static constexpr uint32_t kStagingSamplers = 2048;
  static constexpr uint32_t kShaderVisibleSamplers = 2048;  // the D3D12 limit
  // Non-shader-visible heaps are cheap; sized for window drags, where every
  // frame recreates the output-sized targets while the previous frames' slots
  // are still retired awaiting GPU completion.
  static constexpr uint32_t kRtvSlots = 1024;
  static constexpr uint32_t kDsvSlots = 256;
  static constexpr uint64_t kDefaultBufferSize = 65536;

  struct RetiredObject {
    IUnknown* object;
    uint64_t submission;
  };
  struct BindingKey {
    void* entries[kMaxTableSize];
    uint32_t count;
    uint32_t samplers;
    bool operator==(const BindingKey& other) const {
      return count == other.count && samplers == other.samplers &&
             BytesEqual(entries, other.entries, count * sizeof(void*));
    }
  };
  struct BindingKeyHash {
    size_t operator()(const BindingKey& k) const {
      uint64_t h = 0x9E3779B97F4A7C15ull ^ k.count ^ (uint64_t(k.samplers) << 8);
      for (uint32_t i = 0; i < k.count; ++i) {
        h ^= reinterpret_cast<uintptr_t>(k.entries[i]);
        h *= 0xff51afd7ed558ccdull;
        h ^= h >> 32;
      }
      return size_t(h);
    }
  };
  struct Binding {
    uint32_t first_slot;
    uint32_t count;
    uint64_t last_used;
  };
  struct Allocator {
    ID3D12CommandAllocator* allocator;
    uint64_t submission;
  };

  bool CreateHeaps();
  void InitBindingDefaults();
  bool OpenList();
  uint64_t SubmitInternal(bool reopen);
  void Maintenance();
  void FlushDissolvedViews();
  size_t DrainRetired(uint64_t completed);
  void ReleaseThreadMain();
  void PollInfoQueue();
 public:
  // Logs the removal reason once, with DRED's breadcrumbs and page fault when DRED is on.
  void ReportDeviceRemoved();
 private:
  bool removal_reported_ = false;
  static void __stdcall OnDebugMessage(D3D12_MESSAGE_CATEGORY, D3D12_MESSAGE_SEVERITY severity,
                                       D3D12_MESSAGE_ID id, LPCSTR description, void* context) {
    auto* self = static_cast<DeviceD3D12*>(context);
    const bool error = severity == D3D12_MESSAGE_SEVERITY_ERROR ||
                       severity == D3D12_MESSAGE_SEVERITY_CORRUPTION;
    if (!error && severity != D3D12_MESSAGE_SEVERITY_WARNING) return;
    if (error) ++self->validation_errors_;
    self->log_.Log(error ? LogLevel::kError : LogLevel::kWarning, "D3D12 validation #%d: %s",
                   int(id), description);
  }
  // Frees table runs no command list in flight uses. Returns whether
  // anything was freed.
  bool EvictBindings(bool samplers);

  DeviceDesc desc_;
  Logger log_;
  std::string adapter_name_;

  IDXGIFactory2* factory_ = nullptr;
  IDXGIAdapter1* adapter_ = nullptr;
  ID3D12Device* device_ = nullptr;
  ID3D12InfoQueue* info_queue_ = nullptr;
  ID3D12CommandQueue* queue_ = nullptr;
  ID3D12Fence* fence_ = nullptr;
  HANDLE fence_event_ = nullptr;
  ID3D12GraphicsCommandList* list_ = nullptr;
  ID3D12GraphicsCommandList1* list1_ = nullptr;
  ID3D12CommandAllocator* current_allocator_ = nullptr;
  std::vector<Allocator> allocators_;
  bool tearing_supported_ = false;
  bool alpha_factor_supported_ = false;
  std::atomic<uint32_t> validation_errors_{0};
  bool message_callback_ = false;

  // The submission being recorded; the fence is signalled with it at Submit.
  std::atomic<uint64_t> submission_current_{1};
  std::atomic<DWORD> owner_thread_{0};
  bool in_frame_ = false;
 public:
  // Texture uploads recorded in the frame being recorded (EndFrame's frames-in-flight rule).
  uint32_t uploads_this_frame_ = 0;
 private:
  std::deque<uint64_t> frames_in_flight_;
  uint64_t last_list_submission_ = 0;

 public:
  // The submission thread (SubmitThreadMain). The NVIDIA driver hangs (DXGI_ERROR_DEVICE_HUNG) at
  // 3440x1440 / 4K with MSAA when ExecuteCommandLists is called while the previous list still runs on
  // the GPU (docs/video_settings.md), so a list is executed only once the previous one finished. That wait
  // used to block the owner thread in SubmitInternal; now this thread waits, executes the list, signals
  // its fence value and presents (a Present must follow its frame's list), and the owner thread goes on
  // recording the next frame (EndFrame's frames-in-flight limit bounds how far). RHI_SUBMIT_THREAD=0: the
  // owner thread waits and submits itself, as before.
  bool submit_thread_on() const { return submit_thread_on_; }
  void EnqueuePresent(SwapChainD3D12* swap_chain, UINT sync_interval, UINT flags);

 private:
  struct ListPair {
    ID3D12GraphicsCommandList* list;
    ID3D12GraphicsCommandList1* list1;
  };
  struct SubmitItem {
    ListPair list;                  // nullptr list: a Present
    SwapChainD3D12* swap_chain;
    UINT sync_interval;
    UINT present_flags;
    uint64_t wait_for;              // fence value that must complete before the list is executed
    uint64_t signal;                // fence value signalled after it
    ID3D12CommandAllocator* allocator;  // deferred list: reset with it, then the stream is replayed
    ListStream* stream;                 // deferred list: the recorded calls (nullptr: list already closed)
  };
  void SubmitThreadMain();
  void Enqueue(const SubmitItem& item);
  bool submit_thread_on_ = false;
  std::thread submit_thread_;
  std::mutex submit_mutex_;
  std::condition_variable submit_cv_;
  std::deque<SubmitItem> submit_queue_;
  bool submit_exit_ = false;
  HANDLE submit_event_ = nullptr;
  std::vector<ListPair> lists_free_;  // closed lists the GPU queue has (submit_mutex_)
  std::vector<ListPair> lists_all_;   // owner thread
  bool deferred_list_ = false;              // ListRec streams replayed by the submission thread
  std::vector<ListStream*> streams_free_;   // submit_mutex_
  std::vector<ListStream*> streams_all_;    // owner thread

  // Profiling timestamps: kTsFrames slots of kMaxFrameTimestamps queries, resolved at EndFrame into
  // a persistently mapped read-back buffer, handed out when the frame's submission completed.
  static constexpr uint32_t kTsFrames = 8;
  struct TsFrame {
    uint32_t slot;
    uint32_t count;
    uint64_t submission;
    uint64_t serial;
  };
  ID3D12QueryHeap* ts_heap_ = nullptr;
  ID3D12Resource* ts_readback_ = nullptr;
  const uint64_t* ts_mapped_ = nullptr;
  bool ts_failed_ = false;
  uint32_t ts_slot_ = 0;
  uint32_t ts_count_ = 0;
  uint64_t ts_serial_ = 0;
  double ts_frequency_ = 0;
  std::deque<TsFrame> ts_pending_;

  CmdD3D12 cmd_;
  TransientRing ring_;

  ID3D12DescriptorHeap* staging_heap_ = nullptr;
  ID3D12DescriptorHeap* srv_heap_ = nullptr;
  ID3D12DescriptorHeap* sampler_staging_heap_ = nullptr;
  ID3D12DescriptorHeap* sampler_heap_ = nullptr;
  UINT64 srv_heap_gpu_start_ = 0;      // GetGPUDescriptorHandleForHeapStart of the shader-visible heaps
  UINT64 sampler_heap_gpu_start_ = 0;
  ID3D12DescriptorHeap* rtv_heap_ = nullptr;
  ID3D12DescriptorHeap* dsv_heap_ = nullptr;
  uint32_t view_size_ = 0;
  uint32_t sampler_size_ = 0;
  uint32_t rtv_size_ = 0;
  uint32_t dsv_size_ = 0;

  // mutex_ guards the slot allocators and retired_ (creation and deferred
  // destruction are thread-safe); bindings_ is owner-thread-only.
  // release_mutex_ guards release_queue_ / release_exit_ and nests inside
  // mutex_ (the release thread never takes mutex_).
  std::mutex mutex_;
  std::thread release_thread_;
  std::mutex release_mutex_;
  std::condition_variable release_cv_;
  std::vector<RetiredObject> release_queue_;
  bool release_exit_ = false;
  std::vector<RetiredObject> retired_;

  ID3D12Resource* default_buffer_ = nullptr;
  D3D12_GPU_VIRTUAL_ADDRESS default_buffer_va_ = 0;
  uint32_t null_srv_staging_slot_ = ~0u;
  SamplerD3D12* default_sampler_ = nullptr;

  SlotAllocator staging_slots_;
  SlotAllocator srv_slots_;
  SlotAllocator sampler_slots_;
  SlotAllocator rtv_slots_;
  SlotAllocator dsv_slots_;
  std::unordered_map<BindingKey, Binding, BindingKeyHash> bindings_;
  // Direct-mapped memo in front of bindings_ (GetTableBinding runs for every changed table of every
  // draw): a 32-bit hash of the entries picks a slot that points at the map's element (stable until it
  // is erased; every erase clears the memo). Owner thread.
  struct BindingMemo {
    uint32_t hash;
    uint32_t count_samplers;
    const BindingKey* key;
    Binding* binding;
  };
  static constexpr uint32_t kBindingMemoSize = 2048;
  BindingMemo binding_memo_[kBindingMemoSize] = {};
  void ClearBindingMemo() { std::memset(binding_memo_, 0, sizeof(binding_memo_)); }
  // Views destroyed since the last FlushDissolvedViews. The objects stay
  // allocated until the flush so stale binding-cache keys can never collide
  // with a newly created view at the same address.
  std::vector<TextureViewD3D12*> dissolved_views_;
  std::mutex dissolved_mutex_;
  std::unordered_map<std::string, SamplerD3D12*> samplers_;
  uint32_t sampler_staging_next_ = 0;
  std::vector<SwapChainD3D12*> swap_chains_;

  // Small kDefault buffers (vertex / index data, at most kSubAllocMaxSize) are carved out of shared
  // blocks: a committed resource each cost ~0.2 ms of the render thread's time (the game creates its
  // mesh buffers on first draw, hundreds in a frame when a district streams in: 30-90 ms hitches).
  // Power-of-two size classes from kSubAllocMinSize; a freed slot is reused once the GPU finished the
  // submission that freed it. Blocks are kept (peak use).
  static constexpr uint32_t kSubAllocMinShift = 9;   // 512 bytes (a texture copy source offset alignment)
  static constexpr uint32_t kSubAllocMaxShift = 20;  // 1 MB
  static constexpr uint32_t kSubAllocClasses = kSubAllocMaxShift - kSubAllocMinShift + 1;
  struct SubAllocSlot {
    BufferBlockD3D12* block;
    uint64_t offset;
  };
  struct SubAllocPending {
    SubAllocSlot slot;
    uint32_t size_class;
    uint64_t submission;
  };
  bool SubAllocate(uint64_t size, BufferD3D12* buffer);
  void SubAllocDrain(uint64_t completed);
  std::mutex suballoc_mutex_;
  std::vector<SubAllocSlot> suballoc_free_[kSubAllocClasses];
  std::vector<SubAllocPending> suballoc_pending_;
  std::vector<BufferBlockD3D12*> suballoc_blocks_;
  bool suballoc_enabled_ = true;

  // Persistent pipeline cache (DeviceDesc::pipeline_cache_path): an ID3D12PipelineLibrary made from the
  // file (its bytes must outlive the library), written back by a worker a few seconds after the last
  // pipeline was added and at destruction.
  void OpenPipelineLibrary();
  void SavePipelineLibrary();
  void MaybeSavePipelineLibrary();
  ID3D12PipelineLibrary* library_ = nullptr;
  HeapBytes library_blob_;
  std::wstring library_path_;
  std::mutex library_mutex_;
  std::atomic<uint32_t> library_stored_{0};  // pipelines added since the file was read / written
  std::atomic<uint32_t> library_hits_{0};
  std::atomic<ULONGLONG> library_last_store_{0};
  std::atomic<bool> library_saving_{false};
  std::thread library_thread_;

  // The pipeline list (<cache file>.list): every pipeline's description with its shaders and root
  // signature, so the pipelines a previous session used are made by a worker while the game loads
  // (PrecreateThreadMain) and a first use takes one ready-made (~0 ms) instead of the 1-4 ms of a
  // library load or a driver compile on the render thread. library_mutex_ guards the records.
  void AddPipelineRecord(const wchar_t* name, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& pd,
                         const ShaderD3D12* vs, const ShaderD3D12* ps, const BindingLayoutD3D12* layout);
  void LoadPipelineList();
  void SavePipelineList();
  void PrecreateThreadMain();
  struct Precreated {
    ID3D12PipelineState* pso;
    ID3D12RootSignature* root_signature;
  };
  std::wstring list_path_;
  HeapRecords list_records_;
  std::unordered_set<std::wstring> list_names_;
  bool list_dirty_ = false;
  std::mutex precreated_mutex_;
  std::unordered_map<std::wstring, Precreated> precreated_;
  std::vector<ID3D12RootSignature*> precreate_root_signatures_;
  std::atomic<bool> precreate_exit_{false};
  std::thread precreate_thread_;
  std::atomic<uint32_t> precreated_used_{0};
};

class SwapChainD3D12 : public SwapChain {
 public:
  uint32_t width() const override { return width_; }
  uint32_t height() const override { return height_; }
  Format format() const override { return format_; }
  bool Resize(uint32_t width, uint32_t height) override;
  Texture* AcquireBackBuffer() override;
  bool Present(uint32_t sync_interval) override;

  bool CreateBuffers();
  void ReleaseBuffers();

  DeviceD3D12* device = nullptr;
  IDXGISwapChain3* swap_chain = nullptr;
  std::vector<TextureD3D12*> buffers;
  uint32_t width_ = 0;
  uint32_t height_ = 0;
  Format format_ = Format::kUnknown;
  uint32_t buffer_count = 2;
  UINT flags = 0;
  // The buffer the next frame renders into. With the submission thread the Present of the previous
  // frame may still be queued, so DXGI's GetCurrentBackBufferIndex would lag: flip-model swap chains
  // hand the buffers out in order, so the index advances by one per Present (resynchronised from DXGI
  // after creation and Resize, when nothing is queued).
  uint32_t next_index = 0;
};

// ===========================================================================
// Device
// ===========================================================================

bool DeviceD3D12::Initialize() {
  // Debug layer (rexglue d3d12_provider.cpp).
  bool debug = desc_.debug;
  if (debug) {
    ID3D12Debug* debug_interface = nullptr;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug_interface)))) {
      debug_interface->EnableDebugLayer();
      if (desc_.gpu_validation) {
        ID3D12Debug1* debug1 = nullptr;
        if (SUCCEEDED(debug_interface->QueryInterface(IID_PPV_ARGS(&debug1)))) {
          debug1->SetEnableGPUBasedValidation(TRUE);
          debug1->Release();
        }
      }
      debug_interface->Release();
    } else {
      log_.Log(LogLevel::kWarning,
               "the Direct3D 12 debug layer is not installed (Graphics Tools feature)");
      debug = false;
    }
  }
  // DRED: device-removed diagnostics, on request (DeviceDesc::dred: its
  // records grow without bound). The settings interface comes from D3D12Core,
  // so it works without the SDK layers.
  if (desc_.dred) {
    ID3D12DeviceRemovedExtendedDataSettings* dred = nullptr;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dred)))) {
      dred->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
      dred->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
      ID3D12DeviceRemovedExtendedDataSettings1* dred1 = nullptr;
      if (SUCCEEDED(dred->QueryInterface(IID_PPV_ARGS(&dred1)))) {
        dred1->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
        dred1->Release();
      }
      dred->Release();
    }
  }
  if (FAILED(CreateDXGIFactory2(debug ? DXGI_CREATE_FACTORY_DEBUG : 0,
                                IID_PPV_ARGS(&factory_)))) {
    log_.Log(LogLevel::kError, "CreateDXGIFactory2 failed");
    return false;
  }
  // Adapter: by GPU preference so hybrid-graphics systems pick the discrete
  // GPU; plain enumeration order without IDXGIFactory6.
  IDXGIFactory6* factory6 = nullptr;
  if (SUCCEEDED(factory_->QueryInterface(IID_PPV_ARGS(&factory6)))) {
    for (UINT i = 0; factory6->EnumAdapterByGpuPreference(
                         i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter_)) ==
                     S_OK;
         ++i) {
      DXGI_ADAPTER_DESC1 adapter_desc;
      if (SUCCEEDED(adapter_->GetDesc1(&adapter_desc)) &&
          !(adapter_desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
          SUCCEEDED(D3D12CreateDevice(adapter_, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device),
                                      nullptr))) {
        break;
      }
      SafeRelease(adapter_);
    }
    factory6->Release();
  }
  for (UINT i = 0; adapter_ == nullptr && factory_->EnumAdapters1(i, &adapter_) == S_OK; ++i) {
    if (SUCCEEDED(D3D12CreateDevice(adapter_, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device),
                                    nullptr))) {
      break;
    }
    SafeRelease(adapter_);
  }
  if (adapter_ == nullptr ||
      FAILED(D3D12CreateDevice(adapter_, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_)))) {
    log_.Log(LogLevel::kError, "no Direct3D 12 adapter (feature level 11_0) found");
    return false;
  }
  {
    DXGI_ADAPTER_DESC1 adapter_desc{};
    adapter_->GetDesc1(&adapter_desc);
    char name[256] = {};
    WideCharToMultiByte(CP_UTF8, 0, adapter_desc.Description, -1, name, sizeof(name) - 1,
                        nullptr, nullptr);
    adapter_name_ = name;
  }
  if (debug && SUCCEEDED(device_->QueryInterface(IID_PPV_ARGS(&info_queue_)))) {
    // Clears with a colour other than the optimized clear value are legal
    // and routine (the game clears to arbitrary colours).
    D3D12_MESSAGE_ID denied[] = {
        D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE,
        D3D12_MESSAGE_ID_CLEARDEPTHSTENCILVIEW_MISMATCHINGCLEARVALUE,
    };
    D3D12_MESSAGE_SEVERITY denied_severities[] = {D3D12_MESSAGE_SEVERITY_INFO,
                                                  D3D12_MESSAGE_SEVERITY_MESSAGE};
    D3D12_INFO_QUEUE_FILTER filter{};
    filter.DenyList.NumIDs = UINT(std::size(denied));
    filter.DenyList.pIDList = denied;
    filter.DenyList.NumSeverities = UINT(std::size(denied_severities));
    filter.DenyList.pSeverityList = denied_severities;
    info_queue_->PushStorageFilter(&filter);
    // Errors are counted and reported (ValidationErrorCount), never raised
    // as exceptions (0x87D) that would kill a process without a debugger.
    info_queue_->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, FALSE);
    info_queue_->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, FALSE);
    info_queue_->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, FALSE);
    // Print each message as it happens, so the log shows it next to the
    // call that caused it (Windows 11 SDK layers).
    ID3D12InfoQueue1* info_queue1 = nullptr;
    if (SUCCEEDED(info_queue_->QueryInterface(IID_PPV_ARGS(&info_queue1)))) {
      DWORD cookie = 0;
      if (SUCCEEDED(info_queue1->RegisterMessageCallback(
              &DeviceD3D12::OnDebugMessage, D3D12_MESSAGE_CALLBACK_FLAG_NONE, this,
              &cookie))) {
        message_callback_ = true;
      }
      info_queue1->Release();
    }
  }
  {
    BOOL tearing = FALSE;
    IDXGIFactory5* factory5 = nullptr;
    if (SUCCEEDED(factory_->QueryInterface(IID_PPV_ARGS(&factory5)))) {
      if (SUCCEEDED(factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing,
                                                  sizeof(tearing)))) {
        tearing_supported_ = tearing != FALSE;
      }
      factory5->Release();
    }
    D3D12_FEATURE_DATA_D3D12_OPTIONS13 options13{};
    if (SUCCEEDED(device_->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS13, &options13,
                                               sizeof(options13)))) {
      alpha_factor_supported_ = options13.AlphaBlendFactorSupported != FALSE;
    }
  }

  D3D12_COMMAND_QUEUE_DESC queue_desc{};
  queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
  if (FAILED(device_->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&queue_))) ||
      FAILED(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)))) {
    log_.Log(LogLevel::kError, "command queue / fence creation failed");
    return false;
  }
  fence_event_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
  ID3D12CommandAllocator* allocator = nullptr;
  if (FAILED(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                             IID_PPV_ARGS(&allocator))) ||
      FAILED(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr,
                                        IID_PPV_ARGS(&list_)))) {
    log_.Log(LogLevel::kError, "command list creation failed");
    SafeRelease(allocator);
    return false;
  }
  list_->Close();
  allocators_.push_back(Allocator{allocator, 0});
  list_->QueryInterface(IID_PPV_ARGS(&list1_));
  lists_all_.push_back(ListPair{list_, list1_});
  lists_free_.push_back(ListPair{list_, list1_});
  submit_event_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
  if (const char* e = std::getenv("RHI_SUBMIT_THREAD")) {
    submit_thread_on_ = std::atoi(e) != 0;
  } else {
    submit_thread_on_ = true;
  }

  if (!CreateHeaps()) return false;
  cmd_.device = this;
  cmd_.list.list = list_;
  cmd_.list.list1 = list1_;
  cmd_.list.has_list1 = list1_ != nullptr;
  // RHI_DEFERRED_LIST=0: record straight into the command list on the owner thread (as before).
  deferred_list_ = submit_thread_on_;
  if (const char* e = std::getenv("RHI_DEFERRED_LIST")) deferred_list_ = deferred_list_ && std::atoi(e) != 0;
  ring_.Initialize(this, desc_.transient_page_size, 0);
  // RHI_BUFFER_SUBALLOC=0: every buffer a committed resource of its own (A/B checks).
  if (const char* e = std::getenv("RHI_BUFFER_SUBALLOC")) suballoc_enabled_ = std::atoi(e) != 0;
  release_thread_ = std::thread([this] { ReleaseThreadMain(); });
  if (submit_thread_on_) submit_thread_ = std::thread([this] { SubmitThreadMain(); });
  OpenPipelineLibrary();
  AcquireThreadOwnership();
  InitBindingDefaults();
  log_.Log(LogLevel::kInfo, "D3D12 device on \"%s\"%s%s", adapter_name_.c_str(),
           debug ? ", debug layer on" : "", sizeof(void*) == 4 ? ", 32-bit process" : "");
  return true;
}

bool DeviceD3D12::CreateHeaps() {
  D3D12_DESCRIPTOR_HEAP_DESC heap_desc{};
  heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
  heap_desc.NumDescriptors = kStagingViews;
  bool ok = SUCCEEDED(device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&staging_heap_)));
  heap_desc.NumDescriptors = kShaderVisibleViews;
  heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  ok = ok && SUCCEEDED(device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&srv_heap_)));
  heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
  heap_desc.NumDescriptors = kShaderVisibleSamplers;
  ok = ok && SUCCEEDED(device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&sampler_heap_)));
  heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
  heap_desc.NumDescriptors = kStagingSamplers;
  ok = ok && SUCCEEDED(device_->CreateDescriptorHeap(&heap_desc,
                                                     IID_PPV_ARGS(&sampler_staging_heap_)));
  heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  heap_desc.NumDescriptors = kRtvSlots;
  ok = ok && SUCCEEDED(device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&rtv_heap_)));
  heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
  heap_desc.NumDescriptors = kDsvSlots;
  ok = ok && SUCCEEDED(device_->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&dsv_heap_)));
  if (!ok) {
    log_.Log(LogLevel::kError, "descriptor heap creation failed");
    return false;
  }
  srv_heap_gpu_start_ = srv_heap_->GetGPUDescriptorHandleForHeapStart().ptr;
  sampler_heap_gpu_start_ = sampler_heap_->GetGPUDescriptorHandleForHeapStart().ptr;
  view_size_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  sampler_size_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
  rtv_size_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  dsv_size_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
  staging_slots_.capacity = kStagingViews;
  srv_slots_.capacity = kShaderVisibleViews;
  sampler_slots_.capacity = kShaderVisibleSamplers;
  rtv_slots_.capacity = kRtvSlots;
  dsv_slots_.capacity = kDsvSlots;
  return true;
}

// Safe defaults for root parameters a pass leaves unbound. Setting a root
// signature resets every root argument to undefined; NVIDIA in practice keeps
// reading the previous binding, AMD reads address 0 and the device hangs
// (rexglue: DRED page fault at GPU VA 0x1000, RX 7600 XT). Every root CBV
// defaults to a zero buffer, every table slot to a null texture / the default
// sampler.
void DeviceD3D12::InitBindingDefaults() {
  staging_slots_.Alloc(1, &null_srv_staging_slot_);
  D3D12_SHADER_RESOURCE_VIEW_DESC null_desc{};
  null_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  null_desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  null_desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  null_desc.Texture2D.MipLevels = 1;
  device_->CreateShaderResourceView(nullptr, &null_desc, StagingHandle(null_srv_staging_slot_));
  default_sampler_ = static_cast<SamplerD3D12*>(CreateSampler(SamplerDesc{}));

  // 64 KB = the largest constant buffer a shader can address; zero-filled,
  // read-only for its lifetime.
  D3D12_RESOURCE_DESC rd{};
  rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  rd.Width = kDefaultBufferSize;
  rd.Height = 1;
  rd.DepthOrArraySize = 1;
  rd.MipLevels = 1;
  rd.SampleDesc.Count = 1;
  rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  if (SUCCEEDED(device_->CreateCommittedResource(&kHeapUpload, D3D12_HEAP_FLAG_NONE, &rd,
                                                 D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                 IID_PPV_ARGS(&default_buffer_)))) {
    void* mapping = nullptr;
    const D3D12_RANGE no_read{};
    if (SUCCEEDED(default_buffer_->Map(0, &no_read, &mapping))) {
      std::memset(mapping, 0, kDefaultBufferSize);
      default_buffer_->Unmap(0, nullptr);
    }
    default_buffer_va_ = default_buffer_->GetGPUVirtualAddress();
  } else {
    log_.Log(LogLevel::kError, "default binding buffer creation failed");
  }
}

DeviceD3D12::~DeviceD3D12() {
  if (device_ != nullptr && queue_ != nullptr && fence_ != nullptr) {
    if (in_frame_) EndFrame();
    WaitIdle();
    while (!swap_chains_.empty()) DestroySwapChain(swap_chains_.back());
    ring_.Shutdown();
    FlushDissolvedViews();
    {
      std::lock_guard<std::mutex> lock(mutex_);
      DrainRetired(~0ull);
    }
  }
  {
    std::lock_guard<std::mutex> lock(release_mutex_);
    release_exit_ = true;
  }
  release_cv_.notify_one();
  if (release_thread_.joinable()) release_thread_.join();
  {
    std::lock_guard<std::mutex> lock(submit_mutex_);
    submit_exit_ = true;
  }
  submit_cv_.notify_one();
  if (submit_thread_.joinable()) submit_thread_.join();
  precreate_exit_.store(true);
  if (precreate_thread_.joinable()) precreate_thread_.join();
  for (auto& entry : precreated_) SafeRelease(entry.second.pso);
  precreated_.clear();
  for (ID3D12RootSignature*& rs : precreate_root_signatures_) SafeRelease(rs);
  if (library_thread_.joinable()) library_thread_.join();
  if (library_ != nullptr && (library_stored_.load() != 0 || list_dirty_)) SavePipelineLibrary();
  SafeRelease(library_);
  for (auto& entry : samplers_) delete entry.second;
  PollInfoQueue();
  for (Allocator& a : allocators_) a.allocator->Release();
  SafeRelease(current_allocator_);
  SafeRelease(default_buffer_);
  for (BufferBlockD3D12* block : suballoc_blocks_) {
    SafeRelease(block->resource);
    delete block;
  }
  suballoc_blocks_.clear();
  if (ts_readback_ != nullptr && ts_mapped_ != nullptr) ts_readback_->Unmap(0, nullptr);
  SafeRelease(ts_readback_);
  SafeRelease(ts_heap_);
  for (ListPair& pair : lists_all_) {
    SafeRelease(pair.list1);
    SafeRelease(pair.list);
  }
  for (ListStream* stream : streams_all_) delete stream;
  streams_all_.clear();
  streams_free_.clear();
  list_ = nullptr;
  list1_ = nullptr;
  if (submit_event_ != nullptr) CloseHandle(submit_event_);
  SafeRelease(staging_heap_);
  SafeRelease(srv_heap_);
  SafeRelease(sampler_staging_heap_);
  SafeRelease(sampler_heap_);
  SafeRelease(rtv_heap_);
  SafeRelease(dsv_heap_);
  SafeRelease(fence_);
  if (fence_event_ != nullptr) CloseHandle(fence_event_);
  SafeRelease(queue_);
  SafeRelease(info_queue_);
  SafeRelease(device_);
  SafeRelease(adapter_);
  SafeRelease(factory_);
}

void DeviceD3D12::PollInfoQueue() {
  if (info_queue_ == nullptr || message_callback_) return;
  const UINT64 count = info_queue_->GetNumStoredMessages();
  if (count == 0) return;
  std::vector<uint8_t> storage;
  for (UINT64 i = 0; i < count; ++i) {
    SIZE_T length = 0;
    info_queue_->GetMessage(i, nullptr, &length);
    if (length == 0) continue;
    storage.resize(length);
    D3D12_MESSAGE* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
    if (FAILED(info_queue_->GetMessage(i, message, &length))) continue;
    const bool error = message->Severity == D3D12_MESSAGE_SEVERITY_ERROR ||
                       message->Severity == D3D12_MESSAGE_SEVERITY_CORRUPTION;
    if (error) ++validation_errors_;
    log_.Log(error ? LogLevel::kError : LogLevel::kWarning, "D3D12 validation #%d: %s",
             int(message->ID), message->pDescription);
  }
  info_queue_->ClearStoredMessages();
}

bool DeviceD3D12::SubAllocate(uint64_t size, BufferD3D12* buffer) {
  uint32_t cls = 0;
  while ((uint64_t(1) << (kSubAllocMinShift + cls)) < size) ++cls;
  const uint64_t class_size = uint64_t(1) << (kSubAllocMinShift + cls);
  std::lock_guard<std::mutex> lock(suballoc_mutex_);
  std::vector<SubAllocSlot>& free = suballoc_free_[cls];
  if (free.empty()) {
    // A new block: at least 4 MB, at least 8 slots.
    const uint64_t block_size = std::max<uint64_t>(4ull << 20, class_size * 8);
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = block_size;
    rd.Height = 1;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* resource = nullptr;
    if (FAILED(device_->CreateCommittedResource(&kHeapDefault, D3D12_HEAP_FLAG_NONE, &rd,
                                                D3D12_RESOURCE_STATE_COMMON, nullptr,
                                                IID_PPV_ARGS(&resource)))) {
      return false;
    }
    auto* block = new BufferBlockD3D12();
    block->resource = resource;
    block->gpu_va = resource->GetGPUVirtualAddress();
    suballoc_blocks_.push_back(block);
    const uint64_t count = block_size / class_size;
    free.reserve(free.size() + size_t(count));
    for (uint64_t i = count; i-- > 0;) free.push_back(SubAllocSlot{block, i * class_size});
  }
  const SubAllocSlot slot = free.back();
  free.pop_back();
  buffer->resource = slot.block->resource;
  buffer->gpu_va = slot.block->gpu_va + slot.offset;
  buffer->block = slot.block;
  buffer->base = slot.offset;
  buffer->size_class = cls;
  return true;
}

void DeviceD3D12::SubAllocDrain(uint64_t completed) {
  std::lock_guard<std::mutex> lock(suballoc_mutex_);
  size_t kept = 0;
  for (size_t i = 0; i < suballoc_pending_.size(); ++i) {
    const SubAllocPending& p = suballoc_pending_[i];
    if (p.submission <= completed) {
      suballoc_free_[p.size_class].push_back(p.slot);
    } else {
      suballoc_pending_[kept++] = p;
    }
  }
  suballoc_pending_.resize(kept);
}

Buffer* DeviceD3D12::CreateBuffer(const BufferDesc& desc) {
  ScopedEvent event_timer(Event::kBuffer);
  if (desc.heap == HeapKind::kDefault && suballoc_enabled_ && desc.size <= (1ull << kSubAllocMaxShift)) {
    auto* buffer = new BufferD3D12();
    if (SubAllocate(std::max<uint64_t>(desc.size, 1), buffer)) {
      buffer->size_ = desc.size;
      buffer->heap = desc.heap;
      return buffer;
    }
    delete buffer;  // no block: a committed resource of its own below
  }
  D3D12_RESOURCE_DESC rd{};
  rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  rd.Width = std::max<uint64_t>(desc.size, 1);
  rd.Height = 1;
  rd.DepthOrArraySize = 1;
  rd.MipLevels = 1;
  rd.SampleDesc.Count = 1;
  rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  const D3D12_HEAP_PROPERTIES* heap = &kHeapDefault;
  D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
  if (desc.heap == HeapKind::kUpload) {
    heap = &kHeapUpload;
    state = D3D12_RESOURCE_STATE_GENERIC_READ;
  } else if (desc.heap == HeapKind::kReadback) {
    heap = &kHeapReadback;
    state = D3D12_RESOURCE_STATE_COPY_DEST;
  }
  ID3D12Resource* resource = nullptr;
  if (FAILED(device_->CreateCommittedResource(heap, D3D12_HEAP_FLAG_NONE, &rd, state, nullptr,
                                              IID_PPV_ARGS(&resource)))) {
    log_.Log(LogLevel::kError, "buffer creation failed (%llu bytes)",
             static_cast<unsigned long long>(desc.size));
    return nullptr;
  }
  auto* buffer = new BufferD3D12();
  buffer->resource = resource;
  buffer->gpu_va = resource->GetGPUVirtualAddress();
  buffer->size_ = desc.size;
  buffer->heap = desc.heap;
  buffer->state = state;
  return buffer;
}

Texture* DeviceD3D12::CreateTexture(const TextureDesc& desc) {
  ScopedEvent event_timer(Event::kTexture);
  const FormatInfo info = GetFormatInfo(desc.format);
  if (info.name == nullptr) {
    log_.Log(LogLevel::kError, "texture creation with an unknown format %u",
             uint32_t(desc.format));
    return nullptr;
  }
  D3D12_RESOURCE_DESC rd{};
  rd.Dimension = desc.kind == TextureKind::k3D ? D3D12_RESOURCE_DIMENSION_TEXTURE3D
                                               : D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  rd.Width = desc.width;
  rd.Height = desc.height;
  rd.DepthOrArraySize =
      UINT16(desc.kind == TextureKind::kCube ? 6 : desc.kind == TextureKind::k3D ? desc.depth : 1);
  rd.MipLevels = UINT16(desc.mip_levels);
  rd.Format = ResourceFormat(desc.format, desc.usage);
  rd.SampleDesc.Count = desc.sample_count;
  rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  D3D12_CLEAR_VALUE clear{};
  const D3D12_CLEAR_VALUE* clear_ptr = nullptr;
  if (desc.usage & kTextureUsageRenderTarget) {
    rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    clear.Format = ToDxgi(desc.format);
    std::memcpy(clear.Color, desc.clear_color, sizeof(clear.Color));
    clear_ptr = &clear;
  }
  if (desc.usage & kTextureUsageDepthStencil) {
    // Typeless resource, D-format DSV, R-format SRV (design 4.4).
    rd.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    clear.Format = ToDxgi(desc.format);
    clear.DepthStencil.Depth = desc.clear_depth;
    clear.DepthStencil.Stencil = desc.clear_stencil;
    clear_ptr = &clear;
  }
  // Committed resources are created zeroed: a render target used before its
  // first clear has garbage compression metadata otherwise, and the first
  // draw into it hung the GPU on AMD (rexglue native_rhi_d3d12.cpp).
  ID3D12Resource* resource = nullptr;
  if (FAILED(device_->CreateCommittedResource(&kHeapDefault, D3D12_HEAP_FLAG_NONE, &rd,
                                              ToStates(desc.initial_state), clear_ptr,
                                              IID_PPV_ARGS(&resource)))) {
    log_.Log(LogLevel::kError, "texture creation failed (%ux%u %s x%u)", desc.width,
             desc.height, info.name, desc.sample_count);
    return nullptr;
  }
  auto* texture = new TextureD3D12();
  texture->resource = resource;
  texture->desc_ = desc;
  texture->dxgi_format = ToDxgi(desc.format);
  texture->state_ = desc.initial_state;
  return texture;
}

void* DeviceD3D12::Map(Buffer* buffer) {
  auto* b = static_cast<BufferD3D12*>(buffer);
  if (b->mapping == nullptr) {
    const D3D12_RANGE no_read{};
    // Read-back buffers are read through mapped memory; upload buffers are
    // write-only (an empty read range).
    b->resource->Map(0, b->heap == HeapKind::kReadback ? nullptr : &no_read, &b->mapping);
  }
  return b->mapping;
}

void DeviceD3D12::Unmap(Buffer* buffer) {
  auto* b = static_cast<BufferD3D12*>(buffer);
  if (b->mapping != nullptr) {
    b->resource->Unmap(0, nullptr);
    b->mapping = nullptr;
  }
}

void DeviceD3D12::DestroyDeferred(Buffer* buffer) {
  if (buffer == nullptr) return;
  auto* b = static_cast<BufferD3D12*>(buffer);
  if (b->block != nullptr) {
    // The slot is free once the GPU finished what was submitted so far (and the list being recorded).
    std::lock_guard<std::mutex> lock(suballoc_mutex_);
    suballoc_pending_.push_back(
        SubAllocPending{SubAllocSlot{b->block, b->base}, b->size_class, CurrentSubmission()});
  } else {
    Retire(b->resource);
  }
  delete b;
}

void DeviceD3D12::RetireTargetViews(TextureD3D12* texture) {
  std::lock_guard<std::mutex> lock(mutex_);
  const uint64_t submission = CurrentSubmission();
  const bool depth = GetFormatInfo(texture->desc_.format).depth;
  for (const TextureD3D12::TargetView& view : texture->target_views) {
    (depth ? dsv_slots_ : rtv_slots_).Retire(view.slot, 1, submission);
  }
  texture->target_views.clear();
}

void DeviceD3D12::DestroyDeferred(Texture* texture) {
  if (texture == nullptr) return;
  auto* t = static_cast<TextureD3D12*>(texture);
  if (t->is_back_buffer) return;  // owned by its swap chain
  RetireTargetViews(t);
  Retire(t->resource);
  delete t;
}

void DeviceD3D12::DestroyDeferred(TextureView* view) {
  if (view == nullptr) return;
  // Batched: the view object stays allocated (so its address cannot be
  // reused while stale binding-cache keys still hold it) and
  // FlushDissolvedViews sweeps the binding cache once per frame.
  std::lock_guard<std::mutex> lock(dissolved_mutex_);
  dissolved_views_.push_back(static_cast<TextureViewD3D12*>(view));
}

void DeviceD3D12::FlushDissolvedViews() {
  std::vector<TextureViewD3D12*> views;
  {
    std::lock_guard<std::mutex> lock(dissolved_mutex_);
    views.swap(dissolved_views_);
  }
  if (views.empty()) return;
  ScopedEvent event_timer(Event::kViewSweep);
  std::unordered_set<const void*> dissolved(views.begin(), views.end());
  std::lock_guard<std::mutex> lock(mutex_);
  const uint64_t submission = CurrentSubmission();
  for (auto it = bindings_.begin(); it != bindings_.end();) {
    bool hit = false;
    if (!it->first.samplers) {
      for (uint32_t i = 0; i < it->first.count && !hit; ++i) {
        hit = dissolved.count(it->first.entries[i]) != 0;
      }
    }
    if (hit) {
      srv_slots_.Retire(it->second.first_slot, it->second.count, submission);
      it = bindings_.erase(it);
      ClearBindingMemo();
    } else {
      ++it;
    }
  }
  for (TextureViewD3D12* v : views) {
    staging_slots_.Retire(v->staging_slot, 1, submission);
    delete v;
  }
  cmd_.MarkTablesDirty(false);
}

void DeviceD3D12::DestroyDeferred(Pipeline* pipeline) {
  if (pipeline == nullptr) return;
  auto* p = static_cast<PipelineD3D12*>(pipeline);
  Retire(p->pso);
  delete p;
}

void DeviceD3D12::DestroyDeferred(Shader* shader) {
  // Pipelines copied the bytecode at creation.
  delete static_cast<ShaderD3D12*>(shader);
}

void DeviceD3D12::DestroyDeferred(BindingLayout* layout) {
  if (layout == nullptr) return;
  auto* l = static_cast<BindingLayoutD3D12*>(layout);
  cmd_.ForgetLayout(l);
  Retire(l->root_signature);
  delete l;
}

TextureView* DeviceD3D12::CreateTextureView(Texture* texture, const TextureViewDesc& desc) {
  ScopedEvent event_timer(Event::kTextureView);
  CheckOwner();
  auto* t = static_cast<TextureD3D12*>(texture);
  uint32_t slot;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!staging_slots_.Alloc(1, &slot)) {
      log_.Log(LogLevel::kError, "staging view heap exhausted");
      return nullptr;
    }
  }
  const FormatInfo info = GetFormatInfo(t->desc_.format);
  const bool stencil = desc.aspect == ViewAspect::kStencil;
  D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
  if (info.depth) {
    srv.Format = DepthReadFormat(t->desc_.format, stencil);
  } else {
    srv.Format = desc.format != Format::kUnknown ? ToDxgi(desc.format) : t->dxgi_format;
  }
  srv.Shader4ComponentMapping = D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING(
      ToShaderComponentMapping(desc.swizzle[0]), ToShaderComponentMapping(desc.swizzle[1]),
      ToShaderComponentMapping(desc.swizzle[2]), ToShaderComponentMapping(desc.swizzle[3]));
  if (info.depth && stencil) {
    // The stencil formats (X24_TYPELESS_G8_UINT) deliver stencil in the green
    // channel; Vulkan's stencil aspect delivers it in red. Views present it
    // in red on both: swizzle X reads memory component 1.
    UINT8 mapping[4];
    for (int i = 0; i < 4; ++i) {
      mapping[i] = desc.swizzle[i] == Swizzle::kX
                       ? UINT8(D3D12_SHADER_COMPONENT_MAPPING_FROM_MEMORY_COMPONENT_1)
                       : desc.swizzle[i] == Swizzle::kOne
                             ? UINT8(D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_1)
                             : UINT8(D3D12_SHADER_COMPONENT_MAPPING_FORCE_VALUE_0);
    }
    srv.Shader4ComponentMapping =
        D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING(mapping[0], mapping[1], mapping[2], mapping[3]);
  }
  const uint32_t mips =
      desc.mip_levels == ~0u ? (t->desc_.mip_levels - desc.base_mip) : desc.mip_levels;
  // The stencil plane of a depth-stencil texture is plane 1.
  const UINT plane = (info.depth && stencil) ? 1 : 0;
  switch (desc.dimension) {
    case ViewDimension::k2DMS:
      srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
      break;
    case ViewDimension::kCube:
      srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
      srv.TextureCube.MostDetailedMip = desc.base_mip;
      srv.TextureCube.MipLevels = mips;
      break;
    case ViewDimension::k3D:
      srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
      srv.Texture3D.MostDetailedMip = desc.base_mip;
      srv.Texture3D.MipLevels = mips;
      break;
    case ViewDimension::k2D:
    default:
      srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
      srv.Texture2D.MostDetailedMip = desc.base_mip;
      srv.Texture2D.MipLevels = mips;
      srv.Texture2D.PlaneSlice = plane;
      break;
  }
  device_->CreateShaderResourceView(t->resource, &srv, StagingHandle(slot));
  auto* view = new TextureViewD3D12();
  view->staging_slot = slot;
  return view;
}

Sampler* DeviceD3D12::CreateSampler(const SamplerDesc& desc) {
  CheckOwner();
  // Content key: the fields, not the struct bytes (padding).
  char key[128];
  const int key_length = std::snprintf(
      key, sizeof(key), "%u %u %u %u %u %u %u %u %a %a %a", uint32_t(desc.min_filter),
      uint32_t(desc.mag_filter), uint32_t(desc.mip_filter), desc.max_anisotropy,
      uint32_t(desc.address_u), uint32_t(desc.address_v), uint32_t(desc.address_w),
      uint32_t(desc.border), desc.mip_lod_bias, desc.min_lod, desc.max_lod);
  std::string key_string(key, size_t(key_length));
  auto it = samplers_.find(key_string);
  if (it != samplers_.end()) return it->second;
  if (sampler_staging_next_ >= kStagingSamplers) {
    log_.Log(LogLevel::kError, "more than %u distinct samplers", kStagingSamplers);
    return default_sampler_;
  }
  D3D12_SAMPLER_DESC sd{};
  if (desc.max_anisotropy > 1) {
    sd.Filter = D3D12_FILTER_ANISOTROPIC;
  } else {
    sd.Filter = D3D12_ENCODE_BASIC_FILTER(
        desc.min_filter == Filter::kLinear ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT,
        desc.mag_filter == Filter::kLinear ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT,
        desc.mip_filter == MipFilter::kLinear ? D3D12_FILTER_TYPE_LINEAR
                                              : D3D12_FILTER_TYPE_POINT,
        D3D12_FILTER_REDUCTION_TYPE_STANDARD);
  }
  sd.AddressU = ToAddress(desc.address_u);
  sd.AddressV = ToAddress(desc.address_v);
  sd.AddressW = ToAddress(desc.address_w);
  sd.MipLODBias = desc.mip_lod_bias;
  sd.MaxAnisotropy = std::min<uint32_t>(std::max<uint32_t>(desc.max_anisotropy, 1), 16);
  sd.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
  const float border = desc.border == BorderColor::kOpaqueWhite ? 1.0f : 0.0f;
  sd.BorderColor[0] = sd.BorderColor[1] = sd.BorderColor[2] = border;
  sd.BorderColor[3] = desc.border == BorderColor::kTransparentBlack ? 0.0f : 1.0f;
  sd.MinLOD = desc.min_lod;
  // "Mip filter none" = the top level only (design 2.4).
  sd.MaxLOD = desc.mip_filter == MipFilter::kNone ? 0.0f : desc.max_lod;
  auto* sampler = new SamplerD3D12();
  sampler->staging_slot = sampler_staging_next_++;
  device_->CreateSampler(&sd, SamplerStagingHandle(sampler->staging_slot));
  samplers_.emplace(std::move(key_string), sampler);
  return sampler;
}

BindingLayout* DeviceD3D12::CreateBindingLayout(const BindingLayoutDesc& desc) {
  CheckOwner();
  D3D12_ROOT_PARAMETER params[kMaxBindingParams] = {};
  D3D12_DESCRIPTOR_RANGE ranges[kMaxBindingParams] = {};
  for (uint32_t i = 0; i < desc.param_count; ++i) {
    const BindingParamDesc& p = desc.params[i];
    params[i].ShaderVisibility = p.visibility == Visibility::kVertex
                                     ? D3D12_SHADER_VISIBILITY_VERTEX
                                 : p.visibility == Visibility::kPixel
                                     ? D3D12_SHADER_VISIBILITY_PIXEL
                                     : D3D12_SHADER_VISIBILITY_ALL;
    switch (p.kind) {
      case BindingParamKind::kConstantBuffer:
        params[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        params[i].Descriptor.ShaderRegister = p.shader_register;
        break;
      case BindingParamKind::kTextureTable:
      case BindingParamKind::kSamplerTable:
        if (p.count == 0 || p.count > kMaxTableSize) {
          log_.Log(LogLevel::kError, "binding table %u has %u entries (1..%u allowed)", i,
                   p.count, kMaxTableSize);
          return nullptr;
        }
        ranges[i].RangeType = p.kind == BindingParamKind::kTextureTable
                                  ? D3D12_DESCRIPTOR_RANGE_TYPE_SRV
                                  : D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
        ranges[i].NumDescriptors = p.count;
        ranges[i].BaseShaderRegister = p.shader_register;
        params[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[i].DescriptorTable.NumDescriptorRanges = 1;
        params[i].DescriptorTable.pDescriptorRanges = &ranges[i];
        break;
    }
  }
  D3D12_ROOT_SIGNATURE_DESC rs{};
  rs.NumParameters = desc.param_count;
  rs.pParameters = params;
  rs.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
  ID3DBlob* blob = nullptr;
  ID3DBlob* errors = nullptr;
  ID3D12RootSignature* root_signature = nullptr;
  if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors)) ||
      FAILED(device_->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                          IID_PPV_ARGS(&root_signature)))) {
    log_.Log(LogLevel::kError, "root signature creation failed: %s",
             errors != nullptr ? static_cast<const char*>(errors->GetBufferPointer()) : "");
    SafeRelease(blob);
    SafeRelease(errors);
    return nullptr;
  }
  const uint64_t blob_hash = HashBytes(blob->GetBufferPointer(), blob->GetBufferSize());
  const uint8_t* blob_bytes = static_cast<const uint8_t*>(blob->GetBufferPointer());
  std::vector<uint8_t> blob_copy(blob_bytes, blob_bytes + blob->GetBufferSize());
  SafeRelease(blob);
  SafeRelease(errors);
  auto* layout = new BindingLayoutD3D12();
  layout->root_signature = root_signature;
  layout->blob_hash = blob_hash;
  layout->blob.swap(blob_copy);
  layout->param_count = desc.param_count;
  for (uint32_t i = 0; i < desc.param_count; ++i) {
    layout->kinds[i] = desc.params[i].kind;
    layout->counts[i] = desc.params[i].count;
  }
  return layout;
}

Shader* DeviceD3D12::CreateShader(const ShaderDesc& desc) {
  ScopedEvent event_timer(Event::kShader);
  if (desc.dxil == nullptr || desc.dxil_size < 4) {
    log_.Log(LogLevel::kError, "shader %s has no DXIL / DXBC code",
             desc.name != nullptr ? desc.name : "?");
    return nullptr;
  }
  auto* shader = new ShaderD3D12();
  const uint8_t* code = static_cast<const uint8_t*>(desc.dxil);
  shader->code.assign(code, code + desc.dxil_size);
  shader->hash = HashBytes(code, desc.dxil_size);
  return shader;
}

Pipeline* DeviceD3D12::CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) {
  ScopedEvent event_timer(Event::kPipeline);
  auto* layout = static_cast<BindingLayoutD3D12*>(desc.layout);
  auto* vs = static_cast<ShaderD3D12*>(desc.vs);
  auto* ps = static_cast<ShaderD3D12*>(desc.ps);
  if (layout == nullptr || vs == nullptr || ps == nullptr) return nullptr;
  D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};
  pd.pRootSignature = layout->root_signature;
  pd.VS = {vs->code.data(), vs->code.size()};
  pd.PS = {ps->code.data(), ps->code.size()};

  pd.BlendState.AlphaToCoverageEnable = desc.blend.alpha_to_coverage;
  pd.BlendState.IndependentBlendEnable = desc.rt_count > 1;
  for (uint32_t i = 0; i < kMaxRenderTargets; ++i) {
    const BlendTargetDesc& t = desc.blend.targets[i];
    D3D12_RENDER_TARGET_BLEND_DESC& rt = pd.BlendState.RenderTarget[i];
    rt.BlendEnable = t.enable;
    rt.SrcBlend = ToBlend(t.src, alpha_factor_supported_);
    rt.DestBlend = ToBlend(t.dst, alpha_factor_supported_);
    rt.BlendOp = ToBlendOp(t.op);
    rt.SrcBlendAlpha = ToBlend(t.src_alpha, alpha_factor_supported_);
    rt.DestBlendAlpha = ToBlend(t.dst_alpha, alpha_factor_supported_);
    rt.BlendOpAlpha = ToBlendOp(t.op_alpha);
    rt.RenderTargetWriteMask = t.write_mask;
  }
  pd.SampleMask = desc.sample_mask;

  pd.RasterizerState.FillMode =
      desc.raster.fill == FillMode::kSolid ? D3D12_FILL_MODE_SOLID : D3D12_FILL_MODE_WIREFRAME;
  pd.RasterizerState.CullMode = desc.raster.cull == CullMode::kFront  ? D3D12_CULL_MODE_FRONT
                                : desc.raster.cull == CullMode::kBack ? D3D12_CULL_MODE_BACK
                                                                      : D3D12_CULL_MODE_NONE;
  pd.RasterizerState.FrontCounterClockwise = desc.raster.front_ccw;
  pd.RasterizerState.DepthBias = desc.raster.depth_bias;
  pd.RasterizerState.DepthBiasClamp = desc.raster.depth_bias_clamp;
  pd.RasterizerState.SlopeScaledDepthBias = desc.raster.slope_scaled_depth_bias;
  pd.RasterizerState.DepthClipEnable = desc.raster.depth_clip;
  pd.RasterizerState.MultisampleEnable = desc.sample_count > 1;

  const DepthStencilStateDesc& ds = desc.depth_stencil;
  pd.DepthStencilState.DepthEnable = ds.depth_test || ds.depth_write;
  pd.DepthStencilState.DepthWriteMask =
      ds.depth_write ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
  // Depth write without test = always pass.
  pd.DepthStencilState.DepthFunc =
      ds.depth_test ? ToCompare(ds.depth_func) : D3D12_COMPARISON_FUNC_ALWAYS;
  pd.DepthStencilState.StencilEnable = ds.stencil_enable;
  pd.DepthStencilState.StencilReadMask = ds.stencil_read_mask;
  pd.DepthStencilState.StencilWriteMask = ds.stencil_write_mask;
  pd.DepthStencilState.FrontFace = {ToStencilOp(ds.front.fail), ToStencilOp(ds.front.depth_fail),
                                    ToStencilOp(ds.front.pass), ToCompare(ds.front.func)};
  pd.DepthStencilState.BackFace = {ToStencilOp(ds.back.fail), ToStencilOp(ds.back.depth_fail),
                                   ToStencilOp(ds.back.pass), ToCompare(ds.back.func)};

  D3D12_INPUT_ELEMENT_DESC elements[kMaxInputElements] = {};
  if (desc.input_elements != nullptr && desc.input_element_count != 0) {
    if (desc.input_element_count > kMaxInputElements) return nullptr;
    for (uint32_t i = 0; i < desc.input_element_count; ++i) {
      const InputElementDesc& e = desc.input_elements[i];
      elements[i].SemanticName = e.semantic_name;
      elements[i].SemanticIndex = e.semantic_index;
      elements[i].Format = ToDxgi(e.format);
      elements[i].InputSlot = e.stream;
      elements[i].AlignedByteOffset = e.byte_offset;
      elements[i].InputSlotClass = e.per_instance ? D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA
                                                  : D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
      elements[i].InstanceDataStepRate = e.per_instance ? 1 : 0;
    }
    pd.InputLayout.pInputElementDescs = elements;
    pd.InputLayout.NumElements = desc.input_element_count;
  }
  pd.IBStripCutValue = desc.strip_cut == StripCut::k0xFFFF
                           ? D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_0xFFFF
                       : desc.strip_cut == StripCut::k0xFFFFFFFF
                           ? D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_0xFFFFFFFF
                           : D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_DISABLED;
  pd.PrimitiveTopologyType = desc.topology == TopologyClass::kPoint
                                 ? D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT
                             : desc.topology == TopologyClass::kLine
                                 ? D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE
                                 : D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
  pd.NumRenderTargets = desc.rt_count;
  for (uint32_t i = 0; i < desc.rt_count && i < kMaxRenderTargets; ++i) {
    pd.RTVFormats[i] = ToDxgi(desc.rt_formats[i]);
  }
  pd.DSVFormat = ToDxgi(desc.depth_format);
  pd.SampleDesc.Count = desc.sample_count;
  ID3D12PipelineState* pso = nullptr;
  // The pipeline library first (a stored pipeline loads in well under a millisecond instead of a
  // driver compile of 2-4 ms with its shader cache warm). Named by a hash of everything in the
  // description; the runtime checks the description of a loaded pipeline, so a name collision only
  // misses the library.
  wchar_t library_name[40] = {};
  bool from_precreated = false;
  // RHI_PIPELINE_LOG=1: each pipeline's source (library / driver) and time on stderr.
  static const bool pipeline_log = std::getenv("RHI_PIPELINE_LOG") != nullptr;
  LARGE_INTEGER log_start{};
  if (pipeline_log) QueryPerformanceCounter(&log_start);
  if (library_ != nullptr) {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC key = pd;
    key.pRootSignature = nullptr;
    key.VS = {};
    key.PS = {};
    key.InputLayout = {};
    uint64_t h = HashBytes(&key, sizeof(key));
    h = HashBytes(&vs->hash, sizeof(vs->hash), h);
    h = HashBytes(&ps->hash, sizeof(ps->hash), h);
    h = HashBytes(&layout->blob_hash, sizeof(layout->blob_hash), h);
    for (UINT i = 0; i < pd.InputLayout.NumElements; ++i) {
      D3D12_INPUT_ELEMENT_DESC e = elements[i];
      h = HashBytes(e.SemanticName, std::strlen(e.SemanticName), h);
      e.SemanticName = nullptr;
      h = HashBytes(&e, sizeof(e), h);
    }
    const uint64_t h2 = HashBytes(&h, sizeof(h), 0x84222325CBF29CE4ull ^ pd.InputLayout.NumElements);
    swprintf(library_name, 40, L"%016llx%016llx", static_cast<unsigned long long>(h),
             static_cast<unsigned long long>(h2));
    {
      // Made at start-up from the pipeline list (same description: same name). Taken only when it
      // uses this layout's root signature object (the runtime gives identical blobs one object).
      std::lock_guard<std::mutex> lock(precreated_mutex_);
      auto it = precreated_.find(library_name);
      if (it != precreated_.end() && it->second.root_signature == layout->root_signature) {
        pso = it->second.pso;
        precreated_.erase(it);
        from_precreated = true;
        precreated_used_.fetch_add(1, std::memory_order_relaxed);
      }
    }
    if (pso == nullptr) {
      std::lock_guard<std::mutex> lock(library_mutex_);
      if (FAILED(library_->LoadGraphicsPipeline(library_name, &pd, IID_PPV_ARGS(&pso)))) pso = nullptr;
    }
  }
  HRESULT hr = S_OK;
  const bool library_hit = pso != nullptr;
  if (library_ != nullptr && SUCCEEDED(hr)) AddPipelineRecord(library_name, pd, vs, ps, layout);
  if (pso != nullptr) {
    library_hits_.fetch_add(1, std::memory_order_relaxed);
  } else {
    hr = device_->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
    if (SUCCEEDED(hr) && library_ != nullptr) {
      std::lock_guard<std::mutex> lock(library_mutex_);
      if (SUCCEEDED(library_->StorePipeline(library_name, pso))) {
        library_stored_.fetch_add(1);
        library_last_store_.store(GetTickCount64());
      }
    }
  }
  if (pipeline_log) {
    LARGE_INTEGER now, frequency;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&frequency);
    std::fprintf(stderr, "rhi pipeline %s %.3f ms %s\n", from_precreated ? "precreated" : library_hit ? "library" : "driver",
                 double(now.QuadPart - log_start.QuadPart) * 1000.0 / double(frequency.QuadPart),
                 desc.name != nullptr ? desc.name : "?");
  }
  if (FAILED(hr)) {
    log_.Log(LogLevel::kError, "graphics pipeline creation failed (%s, 0x%08lX)",
             desc.name != nullptr ? desc.name : "?", static_cast<unsigned long>(hr));
    PollInfoQueue();
    return nullptr;
  }
  if (desc.name != nullptr) {
    wchar_t wide[128] = {};
    MultiByteToWideChar(CP_UTF8, 0, desc.name, -1, wide, 127);
    pso->SetName(wide);
  }
  auto* pipeline = new PipelineD3D12();
  pipeline->pso = pso;
  return pipeline;
}

uint32_t DeviceD3D12::GetSupportedSampleCount(Format format, uint32_t desired) {
  const DXGI_FORMAT dxgi = ToDxgi(format);
  uint32_t count = 1;
  while (count * 2 <= desired) count *= 2;
  while (count > 1) {
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS levels{};
    levels.Format = dxgi;
    levels.SampleCount = count;
    if (SUCCEEDED(device_->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &levels,
                                               sizeof(levels))) &&
        levels.NumQualityLevels > 0) {
      break;
    }
    count >>= 1;
  }
  return std::max(count, 1u);
}

bool DeviceD3D12::GetTargetView(TextureD3D12* texture, uint32_t mip, uint32_t slice,
                                D3D12_CPU_DESCRIPTOR_HANDLE* out, bool read_only) {
  const FormatInfo format_info = GetFormatInfo(texture->desc_.format);
  const bool depth = format_info.depth;
  if (!depth) read_only = false;
  for (const TextureD3D12::TargetView& view : texture->target_views) {
    if (view.mip == mip && view.slice == slice && view.read_only == read_only) {
      *out = depth ? DsvHandle(view.slot) : RtvHandle(view.slot);
      return true;
    }
  }
  const TextureDesc& td = texture->desc_;
  if (!(td.usage & (depth ? kTextureUsageDepthStencil : kTextureUsageRenderTarget))) {
    log_.Log(LogLevel::kError, "texture bound as a target was not created for it");
    return false;
  }
  uint32_t slot;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!(depth ? dsv_slots_ : rtv_slots_).Alloc(1, &slot)) {
      log_.Log(LogLevel::kError, "%s heap exhausted", depth ? "DSV" : "RTV");
      return false;
    }
  }
  const bool ms = td.sample_count > 1;
  if (depth) {
    D3D12_DEPTH_STENCIL_VIEW_DESC dsv{};
    dsv.Format = texture->dxgi_format;
    if (read_only) {
      dsv.Flags = D3D12_DSV_FLAG_READ_ONLY_DEPTH;
      if (format_info.stencil) dsv.Flags |= D3D12_DSV_FLAG_READ_ONLY_STENCIL;
    }
    if (td.kind == TextureKind::kCube) {
      dsv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
      dsv.Texture2DArray.MipSlice = mip;
      dsv.Texture2DArray.FirstArraySlice = slice;
      dsv.Texture2DArray.ArraySize = 1;
    } else if (ms) {
      dsv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
    } else {
      dsv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
      dsv.Texture2D.MipSlice = mip;
    }
    device_->CreateDepthStencilView(texture->resource, &dsv, DsvHandle(slot));
    *out = DsvHandle(slot);
  } else {
    D3D12_RENDER_TARGET_VIEW_DESC rtv{};
    rtv.Format = texture->dxgi_format;
    if (td.kind == TextureKind::k3D) {
      rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE3D;
      rtv.Texture3D.MipSlice = mip;
      rtv.Texture3D.FirstWSlice = slice;
      rtv.Texture3D.WSize = 1;
    } else if (td.kind == TextureKind::kCube) {
      rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
      rtv.Texture2DArray.MipSlice = mip;
      rtv.Texture2DArray.FirstArraySlice = slice;
      rtv.Texture2DArray.ArraySize = 1;
    } else if (ms) {
      rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
    } else {
      rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
      rtv.Texture2D.MipSlice = mip;
    }
    device_->CreateRenderTargetView(texture->resource, &rtv, RtvHandle(slot));
    *out = RtvHandle(slot);
  }
  texture->target_views.push_back(TextureD3D12::TargetView{mip, slice, slot, read_only});
  return true;
}

bool DeviceD3D12::EvictBindings(bool samplers) {
  ScopedEvent event_timer(Event::kBindingEvict);
  // Runs last used by a completed submission are free at once; runs used by
  // submissions in flight when theirs completes. Runs of the submission
  // being recorded stay.
  std::lock_guard<std::mutex> lock(mutex_);
  const uint64_t current = CurrentSubmission();
  SlotAllocator& slots = samplers ? sampler_slots_ : srv_slots_;
  bool any = false;
  for (auto it = bindings_.begin(); it != bindings_.end();) {
    if ((it->first.samplers != 0) == samplers && it->second.last_used < current) {
      slots.Retire(it->second.first_slot, it->second.count, it->second.last_used);
      it = bindings_.erase(it);
      ClearBindingMemo();
      any = true;
    } else {
      ++it;
    }
  }
  slots.Drain(CompletedSubmission());
  return any;
}

bool DeviceD3D12::GetTableBinding(void* const* entries, uint32_t count, bool samplers,
                                  UINT64* gpu_out) {
  uint32_t memo_hash = count * 0x9E3779B1u ^ (samplers ? 0x5BD1E995u : 0u);
  for (uint32_t i = 0; i < count; ++i) {
    memo_hash = (memo_hash ^ uint32_t(reinterpret_cast<uintptr_t>(entries[i]))) * 0x01000193u;
    memo_hash ^= memo_hash >> 15;
  }
  const uint32_t count_samplers = count | (samplers ? 0x10000u : 0u);
  BindingMemo& memo = binding_memo_[memo_hash & (kBindingMemoSize - 1)];
  if (memo.binding != nullptr && memo.hash == memo_hash && memo.count_samplers == count_samplers &&
      BytesEqual(memo.key->entries, entries, count * sizeof(void*))) {
    memo.binding->last_used = CurrentSubmission();
    const uint32_t increment = samplers ? sampler_size_ : view_size_;
    *gpu_out = (samplers ? sampler_heap_gpu_start_ : srv_heap_gpu_start_) + UINT64(memo.binding->first_slot) * increment;
    return true;
  }
  BindingKey key;
  std::memcpy(key.entries, entries, count * sizeof(void*));
  key.count = count;
  key.samplers = samplers ? 1 : 0;
  ID3D12DescriptorHeap* heap = samplers ? sampler_heap_ : srv_heap_;
  const uint32_t increment = samplers ? sampler_size_ : view_size_;
  auto it = bindings_.find(key);
  if (it == bindings_.end()) {
    SlotAllocator& slots = samplers ? sampler_slots_ : srv_slots_;
    uint32_t first_slot;
    bool allocated;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      allocated = slots.Alloc(count, &first_slot);
    }
    if (!allocated) {
      EvictBindings(samplers);
      std::lock_guard<std::mutex> lock(mutex_);
      allocated = slots.Alloc(count, &first_slot);
    }
    if (!allocated) {
      log_.Log(LogLevel::kError, "shader-visible %s heap exhausted",
               samplers ? "sampler" : "view");
      return false;
    }
    for (uint32_t i = 0; i < count; ++i) {
      if (samplers) {
        const SamplerD3D12* sampler =
            entries[i] != nullptr ? static_cast<SamplerD3D12*>(entries[i]) : default_sampler_;
        device_->CopyDescriptorsSimple(1, Handle(heap, first_slot + i, increment),
                                       SamplerStagingHandle(sampler->staging_slot),
                                       D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
      } else {
        const uint32_t source = entries[i] != nullptr
                                    ? static_cast<TextureViewD3D12*>(entries[i])->staging_slot
                                    : null_srv_staging_slot_;
        device_->CopyDescriptorsSimple(1, Handle(heap, first_slot + i, increment),
                                       StagingHandle(source),
                                       D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
      }
    }
    it = bindings_.emplace(key, Binding{first_slot, count, 0}).first;
  }
  it->second.last_used = CurrentSubmission();
  memo = BindingMemo{memo_hash, count_samplers, &it->first, &it->second};
  *gpu_out = (samplers ? sampler_heap_gpu_start_ : srv_heap_gpu_start_) + UINT64(it->second.first_slot) * increment;
  return true;
}

// Hands GPU-completed retirements to the release thread: committed resource
// Release calls are kernel-priced, so the owner thread only moves pointers.
// Callers hold mutex_.
size_t DeviceD3D12::DrainRetired(uint64_t completed) {
  size_t moved = 0;
  {
    std::lock_guard<std::mutex> release_lock(release_mutex_);
    size_t kept = 0;
    for (size_t i = 0; i < retired_.size(); ++i) {
      if (retired_[i].submission <= completed) {
        release_queue_.push_back(retired_[i]);
        ++moved;
      } else {
        retired_[kept++] = retired_[i];
      }
    }
    retired_.resize(kept);
  }
  if (moved != 0) release_cv_.notify_one();
  staging_slots_.Drain(completed);
  srv_slots_.Drain(completed);
  sampler_slots_.Drain(completed);
  rtv_slots_.Drain(completed);
  dsv_slots_.Drain(completed);
  return moved;
}

void DeviceD3D12::ReleaseThreadMain() {
  std::vector<RetiredObject> batch;
  for (;;) {
    {
      std::unique_lock<std::mutex> lock(release_mutex_);
      release_cv_.wait(lock, [&] { return release_exit_ || !release_queue_.empty(); });
      if (release_queue_.empty() && release_exit_) return;
      batch.swap(release_queue_);
    }
    for (const RetiredObject& r : batch) r.object->Release();
    batch.clear();
  }
}

void DeviceD3D12::Maintenance() {
  FlushDissolvedViews();
  const uint64_t completed = CompletedSubmission();
  {
    std::lock_guard<std::mutex> lock(mutex_);
    DrainRetired(completed);
  }
  ring_.Reclaim(completed);
  SubAllocDrain(completed);
  MaybeSavePipelineLibrary();
}

void DeviceD3D12::OpenPipelineLibrary() {
  // RHI_PIPELINE_CACHE=0: no pipeline library (A/B checks).
  if (const char* e = std::getenv("RHI_PIPELINE_CACHE")) {
    if (std::atoi(e) == 0) return;
  }
  if (desc_.pipeline_cache_path == nullptr || desc_.pipeline_cache_path[0] == 0) return;
  ID3D12Device1* device1 = nullptr;
  if (FAILED(device_->QueryInterface(IID_PPV_ARGS(&device1)))) return;
  wchar_t wide[MAX_PATH] = {};
  MultiByteToWideChar(CP_UTF8, 0, desc_.pipeline_cache_path, -1, wide, MAX_PATH - 1);
  library_path_ = wide;
  // The file, unless it grew past 256 MB (pipelines of old builds accumulate: start again).
  HANDLE file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file != INVALID_HANDLE_VALUE) {
    LARGE_INTEGER size{};
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart < (256ll << 20)) {
      library_blob_.resize(size_t(size.QuadPart));
      DWORD read = 0;
      if (!ReadFile(file, library_blob_.data(), DWORD(size.QuadPart), &read, nullptr) ||
          read != DWORD(size.QuadPart)) {
        library_blob_.clear();
      }
    }
    CloseHandle(file);
  }
  HRESULT hr = E_FAIL;
  if (!library_blob_.empty()) {
    hr = device1->CreatePipelineLibrary(library_blob_.data(), library_blob_.size(),
                                        IID_PPV_ARGS(&library_));
    if (FAILED(hr)) {
      // Another driver or adapter (D3D12_ERROR_DRIVER_VERSION_MISMATCH / ADAPTER_NOT_FOUND) or a
      // damaged file: an empty library, written over the file later.
      log_.Log(LogLevel::kInfo, "pipeline cache %s not usable (0x%08lX): starting a new one",
               desc_.pipeline_cache_path, static_cast<unsigned long>(hr));
      library_blob_.clear();
      library_ = nullptr;
    }
  }
  if (library_ == nullptr) {
    hr = device1->CreatePipelineLibrary(nullptr, 0, IID_PPV_ARGS(&library_));
    if (FAILED(hr)) {
      log_.Log(LogLevel::kWarning, "pipeline library unavailable (0x%08lX)", static_cast<unsigned long>(hr));
      library_ = nullptr;
    }
  } else {
    log_.Log(LogLevel::kInfo, "pipeline cache %s: %u KB", desc_.pipeline_cache_path,
             static_cast<unsigned>(library_blob_.size() >> 10));
  }
  device1->Release();
  if (library_ == nullptr) return;
  list_path_ = library_path_ + L".list";
  LoadPipelineList();
  // RHI_PIPELINE_PRECREATE=0: no start-up creation from the list (A/B checks).
  const char* pre = std::getenv("RHI_PIPELINE_PRECREATE");
  if (!list_records_.empty() && (pre == nullptr || std::atoi(pre) != 0)) {
    precreate_thread_ = std::thread([this] { PrecreateThreadMain(); });
  }
}

// Record layout: name (32 UTF-16 hex digits), the description with its pointers cleared, the input
// elements (each without its semantic name pointer, then the name), the root signature blob, the
// VS and PS code; sizes as uint32.
namespace {
constexpr char kListMagic[8] = {'S', 'K', '8', 'P', 'L', 'S', 'T', '1'};
void PutU32(HeapBytes& out, uint32_t v) {
  const uint8_t* b = reinterpret_cast<const uint8_t*>(&v);
  out.insert(out.end(), b, b + 4);
}
void PutBytes(HeapBytes& out, const void* data, size_t size) {
  PutU32(out, uint32_t(size));
  const uint8_t* b = static_cast<const uint8_t*>(data);
  out.insert(out.end(), b, b + size);
}
struct Reader {
  const uint8_t* p;
  const uint8_t* end;
  bool ok = true;
  uint32_t U32() {
    uint32_t v = 0;
    if (end - p < 4) { ok = false; return 0; }
    std::memcpy(&v, p, 4);
    p += 4;
    return v;
  }
  const uint8_t* Bytes(uint32_t* size) {
    *size = U32();
    if (!ok || uint32_t(end - p) < *size) { ok = false; return nullptr; }
    const uint8_t* b = p;
    p += *size;
    return b;
  }
};
}  // namespace

void DeviceD3D12::AddPipelineRecord(const wchar_t* name, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& pd,
                                    const ShaderD3D12* vs, const ShaderD3D12* ps,
                                    const BindingLayoutD3D12* layout) {
  std::lock_guard<std::mutex> lock(library_mutex_);
  if (list_records_.size() >= 8192 || !list_names_.insert(name).second) return;
  HeapBytes r;
  PutBytes(r, name, 32 * sizeof(wchar_t));
  D3D12_GRAPHICS_PIPELINE_STATE_DESC key = pd;
  key.pRootSignature = nullptr;
  key.VS = {};
  key.PS = {};
  key.InputLayout = {};
  PutBytes(r, &key, sizeof(key));
  PutU32(r, pd.InputLayout.NumElements);
  for (UINT i = 0; i < pd.InputLayout.NumElements; ++i) {
    D3D12_INPUT_ELEMENT_DESC e = pd.InputLayout.pInputElementDescs[i];
    const char* semantic = e.SemanticName;
    e.SemanticName = nullptr;
    PutBytes(r, &e, sizeof(e));
    PutBytes(r, semantic, std::strlen(semantic) + 1);
  }
  PutBytes(r, layout->blob.data(), layout->blob.size());
  PutBytes(r, vs->code.data(), vs->code.size());
  PutBytes(r, ps->code.data(), ps->code.size());
  list_records_.push_back(std::move(r));
  list_dirty_ = true;
  library_last_store_.store(GetTickCount64());
}

void DeviceD3D12::LoadPipelineList() {
  HANDLE file = CreateFileW(list_path_.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return;
  HeapBytes data;
  LARGE_INTEGER size{};
  if (GetFileSizeEx(file, &size) && size.QuadPart > 16 && size.QuadPart < (128ll << 20)) {
    data.resize(size_t(size.QuadPart));
    DWORD read = 0;
    if (!ReadFile(file, data.data(), DWORD(data.size()), &read, nullptr) || read != data.size()) data.clear();
  }
  CloseHandle(file);
  if (data.size() < 16 || std::memcmp(data.data(), kListMagic, 8) != 0) return;
  Reader rd{data.data() + 8, data.data() + data.size()};
  if (rd.U32() != sizeof(D3D12_GRAPHICS_PIPELINE_STATE_DESC)) return;  // another build
  const uint32_t count = rd.U32();
  std::lock_guard<std::mutex> lock(library_mutex_);
  for (uint32_t i = 0; i < count && rd.ok; ++i) {
    uint32_t record_size = 0;
    const uint8_t* record = rd.Bytes(&record_size);
    if (!rd.ok) break;
    Reader rr{record, record + record_size};
    uint32_t name_size = 0;
    const uint8_t* name = rr.Bytes(&name_size);
    if (!rr.ok || name_size != 32 * sizeof(wchar_t)) continue;
    std::wstring wname(reinterpret_cast<const wchar_t*>(name), 32);
    if (!list_names_.insert(wname).second) continue;
    list_records_.emplace_back(record, record + record_size);
  }
}

void DeviceD3D12::SavePipelineList() {
  // Streamed to the file record by record: no buffer of the whole list (megabytes) from operator new, which in
  // the game is the console's XAllocator (see SavePipelineLibrary).
  const std::wstring temp = list_path_ + L".tmp";
  bool ok = false;
  {
    std::lock_guard<std::mutex> lock(library_mutex_);
    if (!list_dirty_) return;
    list_dirty_ = false;
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    auto put = [&](const void* data, size_t size) {
      DWORD written = 0;
      return WriteFile(file, data, DWORD(size), &written, nullptr) && written == DWORD(size);
    };
    const uint32_t desc_size = sizeof(D3D12_GRAPHICS_PIPELINE_STATE_DESC);
    const uint32_t count = uint32_t(list_records_.size());
    ok = put(kListMagic, 8) && put(&desc_size, 4) && put(&count, 4);
    for (const HeapBytes& r : list_records_) {
      if (!ok) break;
      const uint32_t n = uint32_t(r.size());
      ok = put(&n, 4) && put(r.data(), r.size());
    }
    CloseHandle(file);
  }
  if (!ok || !MoveFileExW(temp.c_str(), list_path_.c_str(), MOVEFILE_REPLACE_EXISTING)) DeleteFileW(temp.c_str());
}

void DeviceD3D12::PrecreateThreadMain() {
  HeapRecords records;
  {
    std::lock_guard<std::mutex> lock(library_mutex_);
    records = list_records_;
  }
  std::unordered_map<uint64_t, ID3D12RootSignature*> root_signatures;
  for (const HeapBytes& record : records) {
    if (precreate_exit_.load()) break;
    Reader rr{record.data(), record.data() + record.size()};
    uint32_t size = 0;
    const uint8_t* name = rr.Bytes(&size);
    if (!rr.ok || size != 32 * sizeof(wchar_t)) continue;
    const std::wstring wname(reinterpret_cast<const wchar_t*>(name), 32);
    const uint8_t* key = rr.Bytes(&size);
    if (!rr.ok || size != sizeof(D3D12_GRAPHICS_PIPELINE_STATE_DESC)) continue;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd;
    std::memcpy(&pd, key, sizeof(pd));
    const uint32_t element_count = rr.U32();
    if (!rr.ok || element_count > kMaxInputElements) continue;
    D3D12_INPUT_ELEMENT_DESC elements[kMaxInputElements] = {};
    for (uint32_t i = 0; i < element_count && rr.ok; ++i) {
      const uint8_t* e = rr.Bytes(&size);
      if (!rr.ok || size != sizeof(D3D12_INPUT_ELEMENT_DESC)) { rr.ok = false; break; }
      std::memcpy(&elements[i], e, sizeof(elements[i]));
      const uint8_t* semantic = rr.Bytes(&size);
      if (!rr.ok || size == 0 || semantic[size - 1] != 0) { rr.ok = false; break; }
      elements[i].SemanticName = reinterpret_cast<const char*>(semantic);  // points into `record`
    }
    uint32_t rs_size = 0, vs_size = 0, ps_size = 0;
    const uint8_t* rs = rr.Bytes(&rs_size);
    const uint8_t* vs = rr.Bytes(&vs_size);
    const uint8_t* ps = rr.Bytes(&ps_size);
    if (!rr.ok) continue;
    const uint64_t rs_hash = HashBytes(rs, rs_size);
    ID3D12RootSignature*& root_signature = root_signatures[rs_hash];
    if (root_signature == nullptr &&
        FAILED(device_->CreateRootSignature(0, rs, rs_size, IID_PPV_ARGS(&root_signature)))) {
      root_signature = nullptr;
      continue;
    }
    pd.pRootSignature = root_signature;
    pd.VS = {vs, vs_size};
    pd.PS = {ps, ps_size};
    pd.InputLayout = {element_count != 0 ? elements : nullptr, element_count};
    ID3D12PipelineState* pso = nullptr;
    {
      std::lock_guard<std::mutex> lock(library_mutex_);
      if (FAILED(library_->LoadGraphicsPipeline(wname.c_str(), &pd, IID_PPV_ARGS(&pso)))) pso = nullptr;
    }
    if (pso == nullptr) {
      if (FAILED(device_->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso)))) continue;
      std::lock_guard<std::mutex> lock(library_mutex_);
      if (SUCCEEDED(library_->StorePipeline(wname.c_str(), pso))) {
        library_stored_.fetch_add(1);
        library_last_store_.store(GetTickCount64());
      }
    }
    std::lock_guard<std::mutex> lock(precreated_mutex_);
    if (!precreated_.emplace(wname, Precreated{pso, root_signature}).second) pso->Release();
  }
  std::lock_guard<std::mutex> lock(precreated_mutex_);
  for (auto& entry : root_signatures) {
    if (entry.second != nullptr) precreate_root_signatures_.push_back(entry.second);
  }
}

void DeviceD3D12::SavePipelineLibrary() {
  SavePipelineList();
  // The serialized library (megabytes, growing with every pipeline: each MSAA sample count is a set of its own)
  // comes from the process heap, not operator new: in the game that is the console's XAllocator, whose heap a
  // large block can exhaust (a write to NULL in StompAllocatorLite::MallocAligned, seen at 3440x1440 8x MSAA).
  struct HeapBlock {
    void* p = nullptr;
    ~HeapBlock() {
      if (p != nullptr) HeapFree(GetProcessHeap(), 0, p);
    }
  } data;
  SIZE_T size = 0;
  {
    std::lock_guard<std::mutex> lock(library_mutex_);
    library_stored_.store(0);
    size = library_->GetSerializedSize();
    if (size == 0) return;
    data.p = HeapAlloc(GetProcessHeap(), 0, size);
    if (data.p == nullptr) {
      log_.Log(LogLevel::kWarning, "pipeline library: %zu bytes not available, not saved", size_t(size));
      return;
    }
    if (FAILED(library_->Serialize(data.p, size))) return;
  }
  // Written beside, then moved over the file: a run killed mid-write leaves the old file.
  const std::wstring temp = library_path_ + L".tmp";
  HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return;
  DWORD written = 0;
  const bool ok = WriteFile(file, data.p, DWORD(size), &written, nullptr) && written == DWORD(size);
  CloseHandle(file);
  if (!ok || !MoveFileExW(temp.c_str(), library_path_.c_str(), MOVEFILE_REPLACE_EXISTING)) {
    DeleteFileW(temp.c_str());
  }
}

// Owner thread, once a frame: a worker writes the library 5 s after the last pipeline was added.
void DeviceD3D12::MaybeSavePipelineLibrary() {
  if (library_ == nullptr || library_saving_.load() || GetTickCount64() - library_last_store_.load() < 5000) {
    return;
  }
  {
    std::lock_guard<std::mutex> lock(library_mutex_);
    if (library_stored_.load(std::memory_order_relaxed) == 0 && !list_dirty_) return;
  }
  if (library_thread_.joinable()) library_thread_.join();
  library_saving_.store(true);
  library_thread_ = std::thread([this] {
    SavePipelineLibrary();
    library_saving_.store(false);
  });
}

void DeviceD3D12::ReportDeviceRemoved() {
  if (removal_reported_) return;
  removal_reported_ = true;
  log_.Log(LogLevel::kError, "device removed: reason 0x%08lX (SK8_RHI_DRED=1 adds breadcrumbs)",
           static_cast<unsigned long>(device_->GetDeviceRemovedReason()));
  ID3D12DeviceRemovedExtendedData* dred = nullptr;
  if (FAILED(device_->QueryInterface(IID_PPV_ARGS(&dred)))) return;
  D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT crumbs{};
  if (SUCCEEDED(dred->GetAutoBreadcrumbsOutput(&crumbs))) {
    for (const D3D12_AUTO_BREADCRUMB_NODE* node = crumbs.pHeadAutoBreadcrumbNode; node != nullptr;
         node = node->pNext) {
      const UINT done = node->pLastBreadcrumbValue != nullptr ? *node->pLastBreadcrumbValue : 0;
      if (done >= node->BreadcrumbCount) continue;  // finished list
      log_.Log(LogLevel::kError, "DRED: list %p: %u of %u operations done; next ones:",
               static_cast<const void*>(node->pCommandList), done, node->BreadcrumbCount);
      for (UINT i = done; i < node->BreadcrumbCount && i < done + 8; ++i) {
        log_.Log(LogLevel::kError, "DRED:   op %u: %d", i, static_cast<int>(node->pCommandHistory[i]));
      }
      for (UINT i = done >= 20 ? done - 20 : 0; i < done; ++i) {
        log_.Log(LogLevel::kError, "DRED:   (done) op %u: %d", i, static_cast<int>(node->pCommandHistory[i]));
      }
    }
  }
  // DRED 1.2: the event / marker names recorded before the first unfinished operation.
  ID3D12DeviceRemovedExtendedData1* dred1 = nullptr;
  if (SUCCEEDED(device_->QueryInterface(IID_PPV_ARGS(&dred1)))) {
    D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 crumbs1{};
    if (SUCCEEDED(dred1->GetAutoBreadcrumbsOutput1(&crumbs1))) {
      for (const D3D12_AUTO_BREADCRUMB_NODE1* node = crumbs1.pHeadAutoBreadcrumbNode; node != nullptr;
           node = node->pNext) {
        const UINT done = node->pLastBreadcrumbValue != nullptr ? *node->pLastBreadcrumbValue : 0;
        if (done >= node->BreadcrumbCount) continue;
        log_.Log(LogLevel::kError, "DRED: list %p (%u of %u done): %u contexts",
                 static_cast<const void*>(node->pCommandList), done, node->BreadcrumbCount, node->BreadcrumbContextsCount);
        int shown = 0;
        for (UINT c = node->BreadcrumbContextsCount; c-- > 0 && shown < 6;) {
          const D3D12_DRED_BREADCRUMB_CONTEXT& ctx = node->pBreadcrumbContexts[c];
          if (ctx.BreadcrumbIndex > done + 2 || ctx.BreadcrumbIndex + 12 < done) continue;
          char text[96] = {};
          WideCharToMultiByte(CP_UTF8, 0, ctx.pContextString, -1, text, 95, nullptr, nullptr);
          log_.Log(LogLevel::kError, "DRED: list %p context at op %u: %s",
                   static_cast<const void*>(node->pCommandList), ctx.BreadcrumbIndex, text);
          ++shown;
        }
      }
    }
    dred1->Release();
  }
  D3D12_DRED_PAGE_FAULT_OUTPUT fault{};
  if (SUCCEEDED(dred->GetPageFaultAllocationOutput(&fault)) && fault.PageFaultVA != 0) {
    log_.Log(LogLevel::kError, "DRED: page fault at GPU VA 0x%llX",
             static_cast<unsigned long long>(fault.PageFaultVA));
  }
  dred->Release();
}

bool DeviceD3D12::OpenList() {
  const uint64_t completed = CompletedSubmission();
  ID3D12CommandAllocator* allocator = nullptr;
  for (size_t i = 0; i < allocators_.size(); ++i) {
    if (allocators_[i].submission <= completed) {
      allocator = allocators_[i].allocator;
      allocators_[i] = allocators_.back();
      allocators_.pop_back();
      break;
    }
  }
  if (allocator == nullptr) {
    if (FAILED(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                               IID_PPV_ARGS(&allocator)))) {
      log_.Log(LogLevel::kError, "command allocator creation failed");
      return false;
    }
  }
  // Deferred: the submission thread resets the allocator and the list before it replays the stream.
  if (!deferred_list_) allocator->Reset();
  // A list the queue has taken (the submission thread returns them after ExecuteCommandLists).
  ListPair pair{nullptr, nullptr};
  {
    std::lock_guard<std::mutex> lock(submit_mutex_);
    if (!lists_free_.empty()) {
      pair = lists_free_.back();
      lists_free_.pop_back();
    }
  }
  if (pair.list == nullptr) {
    if (FAILED(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr,
                                          IID_PPV_ARGS(&pair.list)))) {
      log_.Log(LogLevel::kError, "command list creation failed");
      return false;
    }
    pair.list->QueryInterface(IID_PPV_ARGS(&pair.list1));
    lists_all_.push_back(pair);
    if (deferred_list_) pair.list->Close();  // created open; the submission thread resets it
  } else if (!deferred_list_) {
    pair.list->Reset(allocator, nullptr);
  }
  list_ = pair.list;
  list1_ = pair.list1;
  cmd_.list.list = list_;
  cmd_.list.list1 = list1_;
  cmd_.list.has_list1 = list1_ != nullptr;
  cmd_.list.stream = nullptr;
  if (deferred_list_) {
    ListStream* stream = nullptr;
    {
      std::lock_guard<std::mutex> lock(submit_mutex_);
      if (!streams_free_.empty()) {
        stream = streams_free_.back();
        streams_free_.pop_back();
      }
    }
    if (stream == nullptr) {
      stream = new ListStream;
      streams_all_.push_back(stream);
    }
    stream->size = 0;
    cmd_.list.stream = stream;
  }
  current_allocator_ = allocator;
  cmd_.ResetState();
  return true;
}

void DeviceD3D12::Enqueue(const SubmitItem& item) {
  {
    std::lock_guard<std::mutex> lock(submit_mutex_);
    submit_queue_.push_back(item);
  }
  submit_cv_.notify_one();
}

void DeviceD3D12::EnqueuePresent(SwapChainD3D12* swap_chain, UINT sync_interval, UINT flags) {
  CheckOwner();
  // The Present gets a fence value of its own (as SignalAfterPresent): waits and retirement cover the
  // back buffer it reads.
  const uint64_t value = submission_current_.load(std::memory_order_relaxed);
  submission_current_.store(value + 1, std::memory_order_release);
  Enqueue(SubmitItem{ListPair{nullptr, nullptr}, swap_chain, sync_interval, flags, 0, value, nullptr, nullptr});
}

void DeviceD3D12::SubmitThreadMain() {
  for (;;) {
    SubmitItem item;
    {
      std::unique_lock<std::mutex> lock(submit_mutex_);
      submit_cv_.wait(lock, [&] { return submit_exit_ || !submit_queue_.empty(); });
      if (submit_queue_.empty()) return;
      item = submit_queue_.front();
      submit_queue_.pop_front();
    }
    if (item.list.list != nullptr) {
      if (item.stream != nullptr) {
        // Deferred list: record it now, while the previous list may still run on the GPU.
        item.allocator->Reset();
        item.list.list->Reset(item.allocator, nullptr);
        ListRec::Replay(*item.stream, item.list.list, item.list.list1);
        if (FAILED(item.list.list->Close())) {
          log_.Log(LogLevel::kError, "command list Close failed (submission %llu)",
                   static_cast<unsigned long long>(item.signal));
        }
        std::lock_guard<std::mutex> lock(submit_mutex_);
        streams_free_.push_back(item.stream);
      }
      // Not an Event::kSubmitWait: the owner thread does not wait here (the hitch log counts its waits).
      if (item.wait_for != 0 && fence_->GetCompletedValue() < item.wait_for) {
        if (SUCCEEDED(fence_->SetEventOnCompletion(item.wait_for, submit_event_))) {
          WaitForSingleObject(submit_event_, INFINITE);
        }
      }
      ID3D12CommandList* lists[] = {item.list.list};
      queue_->ExecuteCommandLists(1, lists);
      queue_->Signal(fence_, item.signal);
      std::lock_guard<std::mutex> lock(submit_mutex_);
      lists_free_.push_back(item.list);
    } else {
      SwapChainD3D12* sc = item.swap_chain;
      const uint64_t present_start = EventsEnabled() ? EventClockNs() : 0;
      const HRESULT hr = sc->swap_chain->Present(item.sync_interval, item.present_flags);
      if (present_start != 0) RecordEvent(Event::kPresent, EventClockNs() - present_start);
      queue_->Signal(fence_, item.signal);
      if (FAILED(hr)) {
        log_.Log(LogLevel::kError, "Present failed (0x%08lX)", static_cast<unsigned long>(hr));
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) ReportDeviceRemoved();
      }
    }
  }
}

Cmd* DeviceD3D12::BeginFrame() {
  CheckOwner();
  if (in_frame_) return &cmd_;
  Maintenance();
  if (!OpenList()) return nullptr;
  in_frame_ = true;
  return &cmd_;
}

uint64_t DeviceD3D12::SubmitInternal(bool reopen) {
  CheckOwner();
  if (!in_frame_) return CurrentSubmission() - 1;
  cmd_.FlushBarriers();
  const uint64_t submission = CurrentSubmission();
  if (!deferred_list_ && FAILED(list_->Close())) {
    log_.Log(LogLevel::kError, "command list Close failed (submission %llu)",
             static_cast<unsigned long long>(submission));
  }
  // A command list is only submitted once the previous one finished on the GPU. Queued back to back
  // (two frames in flight), the NVIDIA driver hung (DXGI_ERROR_DEVICE_HUNG) at 3440x1440 / 4K with 4x
  // MSAA within a minute, at the start of the next frame (DRED: shadow-map depth clears / copy); with this
  // wait never, and recording still overlaps the GPU (~300 fps against ~190 with one frame in flight).
  // Not the cause: CPU writes during recording (they still overlap), barriers (a full flush at the list's
  // start did not help), the copy method, tearing, back buffer count. docs/video_settings.md.
  // RHI_WAIT_BEFORE_SUBMIT=0 turns it off, =1 also waits for the Present queued after the list.
  static const int wait_before_submit = std::getenv("RHI_WAIT_BEFORE_SUBMIT") != nullptr ? std::atoi(std::getenv("RHI_WAIT_BEFORE_SUBMIT")) : 2;
  if (submit_thread_on_) {
    // The submission thread waits (SubmitThreadMain); the list is executed in order with the Presents.
    const uint64_t wait_for = wait_before_submit == 1   ? submission - 1
                              : wait_before_submit == 2 ? last_list_submission_
                                                        : 0;
    Enqueue(SubmitItem{ListPair{list_, list1_}, nullptr, 0, 0, wait_for, submission,
                       deferred_list_ ? current_allocator_ : nullptr, cmd_.list.stream});
    cmd_.list.stream = nullptr;
  } else {
    {
      ScopedEvent event_timer(Event::kSubmitWait);
      if (wait_before_submit == 1) WaitForSubmission(submission - 1);
      if (wait_before_submit == 2 && last_list_submission_ != 0) WaitForSubmission(last_list_submission_);
    }
    ID3D12CommandList* lists[] = {list_};
    queue_->ExecuteCommandLists(1, lists);
    queue_->Signal(fence_, submission);
    std::lock_guard<std::mutex> lock(submit_mutex_);
    lists_free_.push_back(ListPair{list_, list1_});
  }
  last_list_submission_ = submission;
  list_ = nullptr;
  list1_ = nullptr;
  allocators_.push_back(Allocator{current_allocator_, submission});
  current_allocator_ = nullptr;
  ring_.OnSubmit(submission);
  submission_current_.store(submission + 1, std::memory_order_release);
  PollInfoQueue();
  if (FAILED(device_->GetDeviceRemovedReason())) {
    log_.Log(LogLevel::kError, "device removed (0x%08lX)",
             static_cast<unsigned long>(device_->GetDeviceRemovedReason()));
    ReportDeviceRemoved();
    ++validation_errors_;
  }
  if (reopen) {
    OpenList();
  } else {
    in_frame_ = false;
    cmd_.ResetState();  // nothing latched outlives the frame
  }
  return submission;
}

uint64_t DeviceD3D12::Submit() { return SubmitInternal(true); }

bool DeviceD3D12::WriteTimestamp(uint32_t index) {
  if (index >= kMaxFrameTimestamps || !in_frame_ || ts_failed_) return false;
  if (ts_heap_ == nullptr) {
    D3D12_QUERY_HEAP_DESC qd{};
    qd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
    qd.Count = kTsFrames * kMaxFrameTimestamps;
    D3D12_HEAP_PROPERTIES hp{};
    hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = UINT64(qd.Count) * sizeof(uint64_t);
    rd.Height = 1;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    UINT64 frequency = 0;
    void* mapped = nullptr;
    if (FAILED(device_->CreateQueryHeap(&qd, IID_PPV_ARGS(&ts_heap_))) ||
        FAILED(device_->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd,
                                                D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                IID_PPV_ARGS(&ts_readback_))) ||
        FAILED(ts_readback_->Map(0, nullptr, &mapped)) ||
        FAILED(queue_->GetTimestampFrequency(&frequency)) || frequency == 0) {
      log_.Log(LogLevel::kWarning, "timestamp queries unavailable");
      ts_failed_ = true;
      return false;
    }
    ts_mapped_ = static_cast<const uint64_t*>(mapped);
    ts_frequency_ = double(frequency);
  }
  cmd_.list.EndQuery(ts_heap_, D3D12_QUERY_TYPE_TIMESTAMP, ts_slot_ * kMaxFrameTimestamps + index);
  if (index + 1 > ts_count_) ts_count_ = index + 1;
  return true;
}

uint32_t DeviceD3D12::ReadFrameTimestamps(uint64_t* ticks, uint64_t* serial,
                                          double* ticks_per_second) {
  if (ts_pending_.empty() || ts_pending_.front().submission > CompletedSubmission()) return 0;
  const TsFrame f = ts_pending_.front();
  ts_pending_.pop_front();
  std::memcpy(ticks, ts_mapped_ + size_t(f.slot) * kMaxFrameTimestamps, f.count * sizeof(uint64_t));
  *serial = f.serial;
  *ticks_per_second = ts_frequency_;
  return f.count;
}

uint64_t DeviceD3D12::EndFrame() {
  const uint32_t ts_count = in_frame_ ? ts_count_ : 0;
  if (ts_count != 0) {
    cmd_.list.ResolveQueryData(ts_heap_, D3D12_QUERY_TYPE_TIMESTAMP, ts_slot_ * kMaxFrameTimestamps,
                            ts_count, ts_readback_,
                            UINT64(ts_slot_) * kMaxFrameTimestamps * sizeof(uint64_t));
  }
  ts_count_ = 0;
  const uint64_t submission = SubmitInternal(false);
  ++ts_serial_;
  if (ts_count != 0) {
    // A slot comes round again after kTsFrames frames; one nobody read by then is dropped.
    while (ts_pending_.size() >= kTsFrames - 1) ts_pending_.pop_front();
    ts_pending_.push_back(TsFrame{ts_slot_, ts_count, submission, ts_serial_});
    ts_slot_ = (ts_slot_ + 1) % kTsFrames;
  }
  // RHI_VRAM_LOG=<frames>: the adapter's local / non-local memory use on stderr (leak hunting).
  {
    static const int every = std::getenv("RHI_VRAM_LOG") != nullptr ? std::atoi(std::getenv("RHI_VRAM_LOG")) : 0;
    static uint64_t frames = 0;
    if (every > 0 && (frames++ % uint64_t(every)) == 0) {
      IDXGIAdapter3* a3 = nullptr;
      if (SUCCEEDED(adapter_->QueryInterface(IID_PPV_ARGS(&a3)))) {
        DXGI_QUERY_VIDEO_MEMORY_INFO local{}, nonlocal{};
        a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local);
        a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &nonlocal);
        std::fprintf(stderr, "rhi vram: frame %llu local %llu MB of %llu, non-local %llu MB, retired %zu\n",
                     static_cast<unsigned long long>(frames), static_cast<unsigned long long>(local.CurrentUsage >> 20),
                     static_cast<unsigned long long>(local.Budget >> 20),
                     static_cast<unsigned long long>(nonlocal.CurrentUsage >> 20), retired_.size());
        a3->Release();
      }
    }
  }
  // MaxFramesToBuffer: block while too many frames are queued on the GPU.
  const uint64_t completed = CompletedSubmission();
  while (!frames_in_flight_.empty() && frames_in_flight_.front() <= completed) {
    frames_in_flight_.pop_front();
  }
  frames_in_flight_.push_back(submission);
  uint32_t limit = std::max<uint32_t>(desc_.max_frames_in_flight, 1);
  // Very short frames (loading screens, menus: 300+ fps) run one frame ahead at most. Two frames in
  // flight at those rates hung the NVIDIA driver at 3440x1440 / 3840x2160 with 4x MSAA (device removed,
  // DRED: stuck in a depth clear or copy at the start of a list; an access violation inside
  // ExecuteCommandLists for one user) and never with one; real game frames keep the overlap.
  // RHI_FIF_RULES=1 turns the two one-frame rules below back on (the older driver hang workaround, superseded
  // by the wait before each submission in SubmitInternal).
  static const bool rules = std::getenv("RHI_FIF_RULES") != nullptr && std::atoi(std::getenv("RHI_FIF_RULES")) != 0;
  {
    LARGE_INTEGER now, frequency;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&frequency);
    static int64_t last = 0;
    const int64_t interval = last != 0 ? now.QuadPart - last : INT64_MAX;
    last = now.QuadPart;
    if (interval < frequency.QuadPart / 300 && rules) limit = 1;
  }
  // A frame that uploaded textures (streaming, loading into the game) also waits for the previous one:
  // the 3440x1440 4x hang also hit the first game frames after a load at ~230 fps.
  if (uploads_this_frame_ != 0 && rules) limit = 1;
  // RHI_FIF_STATS=<frames>: how many frames each one-frame rule applied to, and the time spent waiting here.
  static const int fif_stats = std::getenv("RHI_FIF_STATS") != nullptr ? std::atoi(std::getenv("RHI_FIF_STATS")) : 0;
  static uint32_t stat_frames = 0, stat_short = 0, stat_upload = 0;
  static double stat_wait_ms = 0;
  LARGE_INTEGER wait_start;
  if (fif_stats > 0) {
    ++stat_frames;
    if (uploads_this_frame_ != 0) ++stat_upload;
    else if (limit == 1 && desc_.max_frames_in_flight > 1) ++stat_short;
    QueryPerformanceCounter(&wait_start);
  }
  uploads_this_frame_ = 0;
  ScopedEvent event_timer(Event::kFrameWait);
  while (frames_in_flight_.size() >= limit) {
    WaitForFence(frames_in_flight_.front());
    frames_in_flight_.pop_front();
  }
  if (fif_stats > 0) {
    LARGE_INTEGER now, frequency;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&frequency);
    stat_wait_ms += double(now.QuadPart - wait_start.QuadPart) * 1000.0 / double(frequency.QuadPart);
    if (stat_frames >= uint32_t(fif_stats)) {
      std::fprintf(stderr, "rhi fif: %u frames: %u one-frame for uploads, %u for short frames; wait %.3f ms/frame\n",
                   stat_frames, stat_upload, stat_short, stat_wait_ms / stat_frames);
      stat_frames = stat_short = stat_upload = 0;
      stat_wait_ms = 0;
    }
  }
  return submission;
}

void DeviceD3D12::WaitForSubmission(uint64_t submission) {
  if (fence_->GetCompletedValue() >= submission) return;
  ScopedEvent event_timer(Event::kGpuWait);
  WaitForFence(submission);
}

void DeviceD3D12::WaitForFence(uint64_t submission) {
  // Only what was submitted can complete.
  const uint64_t last = CurrentSubmission() - 1;
  if (submission > last) submission = last;
  if (fence_->GetCompletedValue() >= submission) return;
  if (SUCCEEDED(fence_->SetEventOnCompletion(submission, fence_event_))) {
    WaitForSingleObject(fence_event_, INFINITE);
  }
}

void DeviceD3D12::WaitIdle() { WaitForSubmission(CurrentSubmission() - 1); }

void DeviceD3D12::SetDebugName(Texture* texture, const char* name) {
  if (texture == nullptr || name == nullptr) return;
  wchar_t wide[128] = {};
  MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 127);
  static_cast<TextureD3D12*>(texture)->resource->SetName(wide);
}

void DeviceD3D12::SetDebugName(Buffer* buffer, const char* name) {
  if (buffer == nullptr || name == nullptr) return;
  wchar_t wide[128] = {};
  MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 127);
  if (static_cast<BufferD3D12*>(buffer)->block != nullptr) return;  // a shared block
  static_cast<BufferD3D12*>(buffer)->resource->SetName(wide);
}

// ===========================================================================
// Swap chain (rexglue d3d12_presenter.cpp: flip model, tearing for
// sync interval 0)
// ===========================================================================

SwapChain* DeviceD3D12::CreateSwapChain(const SwapChainDesc& desc) {
  CheckOwner();
  if (desc.window.kind != NativeWindow::Kind::kWin32 || desc.window.handle == nullptr) {
    log_.Log(LogLevel::kError, "the D3D12 swap chain needs a Win32 window");
    return nullptr;
  }
  auto* sc = new SwapChainD3D12();
  sc->device = this;
  sc->width_ = std::max(desc.width, 1u);
  sc->height_ = std::max(desc.height, 1u);
  sc->format_ = desc.format;
  sc->buffer_count = std::max(desc.buffer_count, 2u);
  sc->flags = tearing_supported_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
  DXGI_SWAP_CHAIN_DESC1 sd{};
  sd.Width = sc->width_;
  sd.Height = sc->height_;
  sd.Format = ToDxgi(desc.format);
  sd.SampleDesc.Count = 1;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.BufferCount = sc->buffer_count;
  sd.Scaling = DXGI_SCALING_STRETCH;
  sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
  sd.Flags = sc->flags;
  const HWND hwnd = static_cast<HWND>(desc.window.handle);
  IDXGISwapChain1* swap_chain1 = nullptr;
  if (FAILED(factory_->CreateSwapChainForHwnd(queue_, hwnd, &sd, nullptr, nullptr,
                                              &swap_chain1))) {
    log_.Log(LogLevel::kError, "swap chain creation failed (%ux%u)", sc->width_, sc->height_);
    delete sc;
    return nullptr;
  }
  // Alt+Enter is the application's business.
  factory_->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
  const HRESULT hr = swap_chain1->QueryInterface(IID_PPV_ARGS(&sc->swap_chain));
  swap_chain1->Release();
  if (FAILED(hr) || !sc->CreateBuffers()) {
    SafeRelease(sc->swap_chain);
    delete sc;
    return nullptr;
  }
  swap_chains_.push_back(sc);
  return sc;
}

void DeviceD3D12::DestroySwapChain(SwapChain* swap_chain) {
  if (swap_chain == nullptr) return;
  CheckOwner();
  auto* sc = static_cast<SwapChainD3D12*>(swap_chain);
  WaitIdle();
  sc->ReleaseBuffers();
  SafeRelease(sc->swap_chain);
  swap_chains_.erase(std::remove(swap_chains_.begin(), swap_chains_.end(), sc),
                     swap_chains_.end());
  delete sc;
}

bool SwapChainD3D12::CreateBuffers() {
  for (uint32_t i = 0; i < buffer_count; ++i) {
    ID3D12Resource* resource = nullptr;
    if (FAILED(swap_chain->GetBuffer(i, IID_PPV_ARGS(&resource)))) return false;
    auto* texture = new TextureD3D12();
    texture->resource = resource;
    texture->desc_.width = width_;
    texture->desc_.height = height_;
    texture->desc_.format = format_;
    texture->desc_.usage = kTextureUsageRenderTarget;
    texture->desc_.initial_state = ResourceState::kPresent;
    texture->dxgi_format = ToDxgi(format_);
    texture->state_ = ResourceState::kPresent;
    texture->is_back_buffer = true;
    buffers.push_back(texture);
  }
  next_index = swap_chain->GetCurrentBackBufferIndex();
  return true;
}

void SwapChainD3D12::ReleaseBuffers() {
  // The GPU is idle (callers waited), so the references go at once: DXGI
  // refuses ResizeBuffers while any is alive.
  for (TextureD3D12* texture : buffers) {
    device->RetireTargetViews(texture);
    texture->resource->Release();
    delete texture;
  }
  buffers.clear();
}

bool SwapChainD3D12::Resize(uint32_t width, uint32_t height) {
  device->CheckOwner();
  width = std::max(width, 1u);
  height = std::max(height, 1u);
  if (width == width_ && height == height_) return true;
  if (device->in_frame()) {
    device->log().Log(LogLevel::kError, "SwapChain::Resize inside a frame");
    return false;
  }
  device->WaitIdle();
  ReleaseBuffers();
  if (FAILED(swap_chain->ResizeBuffers(buffer_count, width, height, DXGI_FORMAT_UNKNOWN,
                                       flags))) {
    device->log().Log(LogLevel::kError, "ResizeBuffers(%u, %u) failed", width, height);
    return false;
  }
  width_ = width;
  height_ = height;
  return CreateBuffers();
}

Texture* SwapChainD3D12::AcquireBackBuffer() {
  device->CheckOwner();
  const UINT index = device->submit_thread_on() ? next_index : swap_chain->GetCurrentBackBufferIndex();
  return index < buffers.size() ? buffers[index] : nullptr;
}

bool SwapChainD3D12::Present(uint32_t sync_interval) {
  device->CheckOwner();
  const UINT present_flags =
      (sync_interval == 0 && (flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING))
          ? DXGI_PRESENT_ALLOW_TEARING
          : 0;
  if (device->submit_thread_on()) {
    next_index = (next_index + 1) % std::max<uint32_t>(buffer_count, 1);
    device->EnqueuePresent(this, std::min(sync_interval, 4u), present_flags);
    return true;  // failures are logged by the submission thread
  }
  const uint64_t present_start = EventsEnabled() ? EventClockNs() : 0;
  const HRESULT hr = swap_chain->Present(std::min(sync_interval, 4u), present_flags);
  if (present_start != 0) RecordEvent(Event::kPresent, EventClockNs() - present_start);
  device->SignalAfterPresent();
  if (FAILED(hr)) {
    device->log().Log(LogLevel::kError, "Present failed (0x%08lX)",
                      static_cast<unsigned long>(hr));
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) device->ReportDeviceRemoved();
    return false;
  }
  return true;
}

// ===========================================================================
// Cmd
// ===========================================================================

void CmdD3D12::ResetState() {
  pending_barriers_.clear();
  layout_ = nullptr;
  pso_ = nullptr;
  for (Table& table : tables_) table = Table{};
  std::memset(cbv_, 0, sizeof(cbv_));
  any_table_dirty_ = false;
  topology_ = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
  std::memset(vb_set_, 0, sizeof(vb_set_));
  ib_set_ = false;
}

void CmdD3D12::MarkTablesDirty(bool samplers_only) {
  if (layout_ == nullptr) return;
  for (uint32_t i = 0; i < layout_->param_count; ++i) {
    const BindingParamKind kind = layout_->kinds[i];
    if (kind == BindingParamKind::kSamplerTable ||
        (!samplers_only && kind == BindingParamKind::kTextureTable)) {
      tables_[i].dirty = true;
      tables_[i].bound_handle = 0;
      any_table_dirty_ = true;
    }
  }
}

void CmdD3D12::SetBindingLayout(BindingLayout* layout) {
  device->CheckOwner();
  auto* l = static_cast<BindingLayoutD3D12*>(layout);
  if (l == layout_) return;
  layout_ = l;
  list.SetDescriptorHeaps(device->srv_heap(), device->sampler_heap());
  list.SetGraphicsRootSignature(l->root_signature);
  // Root-signature semantics: every argument is undefined now. Give each a
  // safe default (DeviceD3D12::InitBindingDefaults); tables are committed
  // with null textures / the default sampler at the next draw.
  const D3D12_GPU_VIRTUAL_ADDRESS zero_va = device->default_buffer_va();
  any_table_dirty_ = false;
  for (uint32_t i = 0; i < l->param_count; ++i) {
    tables_[i] = Table{};
    cbv_[i] = 0;
    if (l->kinds[i] == BindingParamKind::kConstantBuffer) {
      if (zero_va != 0) {
        list.SetGraphicsRootConstantBufferView(i, zero_va);
        cbv_[i] = zero_va;
      }
    } else {
      tables_[i].dirty = true;
      any_table_dirty_ = true;
    }
  }
}

void CmdD3D12::SetPipeline(Pipeline* pipeline) {
  ID3D12PipelineState* pso = static_cast<PipelineD3D12*>(pipeline)->pso;
  if (pso == pso_) return;
  pso_ = pso;
  list.SetPipelineState(pso);
}

void CmdD3D12::EnsureBufferReadable(Buffer* buffer) {
  auto* b = static_cast<BufferD3D12*>(buffer);
  if (b->heap == HeapKind::kDefault && b->State() != kBufferReadState) {
    BufferBarrier(b, kBufferReadState);
  }
}

void CmdD3D12::SetConstantBuffer(uint32_t param, Buffer* buffer, uint64_t offset) {
  if (param >= kMaxBindingParams) return;
  EnsureBufferReadable(buffer);
  const D3D12_GPU_VIRTUAL_ADDRESS va = static_cast<BufferD3D12*>(buffer)->gpu_va + offset;
  if (cbv_[param] == va) return;
  cbv_[param] = va;
  list.SetGraphicsRootConstantBufferView(param, va);
}

void CmdD3D12::SetTexture(uint32_t param, uint32_t slot, TextureView* view) {
  if (param >= kMaxBindingParams || slot >= kMaxTableSize) return;
  Table& table = tables_[param];
  if (table.entries[slot] == view) return;
  table.entries[slot] = view;
  table.dirty = true;
  any_table_dirty_ = true;
}

void CmdD3D12::SetSampler(uint32_t param, uint32_t slot, Sampler* sampler) {
  if (param >= kMaxBindingParams || slot >= kMaxTableSize) return;
  Table& table = tables_[param];
  if (table.entries[slot] == sampler) return;
  table.entries[slot] = sampler;
  table.dirty = true;
  any_table_dirty_ = true;
}

void CmdD3D12::CommitTables() {
  any_table_dirty_ = false;
  if (layout_ == nullptr) return;
  for (uint32_t i = 0; i < layout_->param_count; ++i) {
    Table& table = tables_[i];
    if (!table.dirty) continue;
    table.dirty = false;
    UINT64 handle = 0;
    if (!device->GetTableBinding(table.entries, layout_->counts[i],
                                 layout_->kinds[i] == BindingParamKind::kSamplerTable,
                                 &handle)) {
      continue;
    }
    if (handle == table.bound_handle) continue;
    table.bound_handle = handle;
    D3D12_GPU_DESCRIPTOR_HANDLE gpu;
    gpu.ptr = handle;
    list.SetGraphicsRootDescriptorTable(i, gpu);
  }
}

void CmdD3D12::SetRenderTargets(uint32_t color_count, const RenderTarget* colors,
                                const RenderTarget* depth) {
  device->CheckOwner();
  FlushBarriers();
  D3D12_CPU_DESCRIPTOR_HANDLE rtvs[kMaxRenderTargets];
  D3D12_CPU_DESCRIPTOR_HANDLE dsv;
  UINT rtv_count = 0;
  for (uint32_t i = 0; i < color_count && i < kMaxRenderTargets; ++i) {
    if (colors[i].texture == nullptr ||
        !device->GetTargetView(static_cast<TextureD3D12*>(colors[i].texture), colors[i].mip,
                               colors[i].slice, &rtvs[rtv_count])) {
      break;
    }
    ++rtv_count;
  }
  // A depth target in kDepthRead is bound through a read-only view, so it
  // can be depth-tested against and sampled in the same pass.
  const bool has_depth =
      depth != nullptr && depth->texture != nullptr &&
      device->GetTargetView(static_cast<TextureD3D12*>(depth->texture), depth->mip,
                            depth->slice, &dsv,
                            depth->texture->state() == ResourceState::kDepthRead);
  list.OMSetRenderTargets(rtv_count, rtvs, has_depth ? &dsv : nullptr);
}

void CmdD3D12::ClearRenderTarget(const RenderTarget& target, const float color4[4],
                                 const Rect* rect) {
  FlushBarriers();
  D3D12_CPU_DESCRIPTOR_HANDLE rtv;
  if (!device->GetTargetView(static_cast<TextureD3D12*>(target.texture), target.mip,
                             target.slice, &rtv)) {
    return;
  }
  D3D12_RECT r;
  if (rect != nullptr) r = {rect->left, rect->top, rect->right, rect->bottom};
  list.ClearRenderTargetView(rtv, color4, rect != nullptr ? &r : nullptr);
}

void CmdD3D12::ClearDepthStencil(const RenderTarget& target, uint32_t clear_flags, float depth,
                                 uint8_t stencil, const Rect* rect) {
  FlushBarriers();
  auto* t = static_cast<TextureD3D12*>(target.texture);
  D3D12_CPU_DESCRIPTOR_HANDLE dsv;
  if (!device->GetTargetView(t, target.mip, target.slice, &dsv)) return;
  D3D12_CLEAR_FLAGS flags = D3D12_CLEAR_FLAGS(0);
  if (clear_flags & kClearDepth) flags |= D3D12_CLEAR_FLAG_DEPTH;
  if ((clear_flags & kClearStencil) && GetFormatInfo(t->desc_.format).stencil) {
    flags |= D3D12_CLEAR_FLAG_STENCIL;
  }
  if (flags == 0) return;
  D3D12_RECT r;
  if (rect != nullptr) r = {rect->left, rect->top, rect->right, rect->bottom};
  list.ClearDepthStencilView(dsv, flags, depth, stencil, rect != nullptr ? &r : nullptr);
}

void CmdD3D12::SetViewport(const Viewport& viewport) {
  D3D12_VIEWPORT vp = {viewport.x,      viewport.y,         viewport.width,
                       viewport.height, viewport.min_depth, viewport.max_depth};
  list.RSSetViewport(vp);
}

void CmdD3D12::SetScissor(const Rect& rect) {
  D3D12_RECT r = {rect.left, rect.top, rect.right, rect.bottom};
  list.RSSetScissorRect(r);
}

void CmdD3D12::SetStencilRef(uint32_t ref) { list.OMSetStencilRef(ref); }

void CmdD3D12::SetBlendFactor(const float rgba[4]) { list.OMSetBlendFactor(rgba); }

void CmdD3D12::SetVertexBuffer(uint32_t stream, Buffer* buffer, uint64_t offset,
                               uint32_t size_bytes, uint32_t stride) {
  if (stream >= kMaxVertexStreams) return;
  D3D12_VERTEX_BUFFER_VIEW view{};
  if (buffer != nullptr) {
    EnsureBufferReadable(buffer);
    view.BufferLocation = static_cast<BufferD3D12*>(buffer)->gpu_va + offset;
    view.SizeInBytes = size_bytes;
    view.StrideInBytes = stride;
  }
  if (vb_set_[stream] && vb_views_[stream].BufferLocation == view.BufferLocation &&
      vb_views_[stream].SizeInBytes == view.SizeInBytes && vb_views_[stream].StrideInBytes == view.StrideInBytes) {
    return;
  }
  vb_views_[stream] = view;
  vb_set_[stream] = true;
  list.IASetVertexBuffer(stream, view);
}

void CmdD3D12::SetIndexBuffer(Buffer* buffer, uint64_t offset, uint32_t size_bytes,
                              IndexFormat format) {
  EnsureBufferReadable(buffer);
  D3D12_INDEX_BUFFER_VIEW view;
  view.BufferLocation = static_cast<BufferD3D12*>(buffer)->gpu_va + offset;
  view.SizeInBytes = size_bytes;
  view.Format = format == IndexFormat::kUint32 ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
  if (ib_set_ && ib_view_.BufferLocation == view.BufferLocation && ib_view_.SizeInBytes == view.SizeInBytes &&
      ib_view_.Format == view.Format) {
    return;
  }
  ib_view_ = view;
  ib_set_ = true;
  list.IASetIndexBuffer(view);
}

void CmdD3D12::SetPrimitiveTopology(PrimitiveTopology topology) {
  const D3D_PRIMITIVE_TOPOLOGY d3d = ToTopology(topology);
  if (d3d == topology_) return;
  topology_ = d3d;
  list.IASetPrimitiveTopology(d3d);
}

void CmdD3D12::Draw(uint32_t vertex_count, uint32_t start_vertex, uint32_t instance_count,
                    uint32_t start_instance) {
  if (!pending_barriers_.empty()) FlushBarriers();
  if (any_table_dirty_) CommitTables();
  list.DrawInstanced(vertex_count, instance_count, start_vertex, start_instance);
}

void CmdD3D12::DrawIndexed(uint32_t index_count, uint32_t start_index, int32_t base_vertex,
                           uint32_t instance_count, uint32_t start_instance) {
  if (!pending_barriers_.empty()) FlushBarriers();
  if (any_table_dirty_) CommitTables();
  list.DrawIndexedInstanced(index_count, instance_count, start_index, base_vertex, start_instance);
}

void CmdD3D12::CopyBufferToTexture(Texture* dst, uint32_t mip, uint32_t array_slice,
                                   Buffer* src, uint64_t src_offset, uint32_t row_pitch,
                                   uint32_t width, uint32_t height, uint32_t depth) {
  ++device->uploads_this_frame_;
  FlushBarriers();
  auto* t = static_cast<TextureD3D12*>(dst);
  D3D12_TEXTURE_COPY_LOCATION dst_loc{};
  dst_loc.pResource = t->resource;
  dst_loc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  dst_loc.SubresourceIndex = mip + array_slice * t->desc_.mip_levels;
  D3D12_TEXTURE_COPY_LOCATION src_loc{};
  src_loc.pResource = static_cast<BufferD3D12*>(src)->resource;
  src_loc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  src_loc.PlacedFootprint.Offset = static_cast<BufferD3D12*>(src)->base + src_offset;
  src_loc.PlacedFootprint.Footprint.Format = CopyFormat(t->desc_.format);
  src_loc.PlacedFootprint.Footprint.Width = width;
  src_loc.PlacedFootprint.Footprint.Height = height;
  src_loc.PlacedFootprint.Footprint.Depth = depth;
  src_loc.PlacedFootprint.Footprint.RowPitch = row_pitch;
  list.CopyTextureRegion(dst_loc, 0, 0, 0, src_loc, nullptr);
}

void CmdD3D12::CopyTextureToBuffer(Buffer* dst, uint64_t dst_offset, uint32_t row_pitch,
                                   Texture* src, uint32_t mip, uint32_t array_slice,
                                   uint32_t width, uint32_t height) {
  FlushBarriers();
  auto* t = static_cast<TextureD3D12*>(src);
  D3D12_TEXTURE_COPY_LOCATION src_loc{};
  src_loc.pResource = t->resource;
  src_loc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  src_loc.SubresourceIndex = mip + array_slice * t->desc_.mip_levels;
  D3D12_TEXTURE_COPY_LOCATION dst_loc{};
  dst_loc.pResource = static_cast<BufferD3D12*>(dst)->resource;
  dst_loc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  dst_loc.PlacedFootprint.Offset = static_cast<BufferD3D12*>(dst)->base + dst_offset;
  dst_loc.PlacedFootprint.Footprint.Format = CopyFormat(t->desc_.format);
  dst_loc.PlacedFootprint.Footprint.Width = width;
  dst_loc.PlacedFootprint.Footprint.Height = height;
  dst_loc.PlacedFootprint.Footprint.Depth = 1;
  dst_loc.PlacedFootprint.Footprint.RowPitch = row_pitch;
  list.CopyTextureRegion(dst_loc, 0, 0, 0, src_loc, nullptr);
}

void CmdD3D12::CopyBuffer(Buffer* dst, uint64_t dst_offset, Buffer* src, uint64_t src_offset,
                          uint64_t size) {
  auto* d = static_cast<BufferD3D12*>(dst);
  auto* s = static_cast<BufferD3D12*>(src);
  if (d->heap == HeapKind::kDefault && d->State() != D3D12_RESOURCE_STATE_COPY_DEST) {
    BufferBarrier(d, D3D12_RESOURCE_STATE_COPY_DEST);
  }
  EnsureBufferReadable(s);
  FlushBarriers();
  list.CopyBufferRegion(d->resource, d->base + dst_offset, s->resource, s->base + src_offset, size);
}

void CmdD3D12::CopyTextureRegion(Texture* dst, uint32_t dst_mip, uint32_t dst_slice,
                                 uint32_t dst_x, uint32_t dst_y, Texture* src,
                                 uint32_t src_mip, uint32_t src_slice, const Rect* src_rect) {
  FlushBarriers();
  auto* d = static_cast<TextureD3D12*>(dst);
  auto* s = static_cast<TextureD3D12*>(src);
  static const bool copy_markers = std::getenv("RHI_COPY_MARKERS") != nullptr;
  if (copy_markers) {
    char text[160];
    std::snprintf(text, sizeof(text), "copy %p %ux%u f%d m%u s%u -> %p %ux%u f%d m%u s%u mip%u slice%u",
                  static_cast<void*>(s->resource), s->desc_.width, s->desc_.height, int(s->dxgi_format), s->desc_.mip_levels,
                  s->desc_.sample_count, static_cast<void*>(d->resource), d->desc_.width, d->desc_.height,
                  int(d->dxgi_format), d->desc_.mip_levels, d->desc_.sample_count, dst_mip, dst_slice);
    wchar_t wide[160];
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, 160);
    list.SetMarker(0, wide, UINT((wcslen(wide) + 1) * sizeof(wchar_t)));
    static std::unordered_set<std::string> seen;
    if (seen.size() < 64 && seen.insert(std::string(text + 18)).second) std::fprintf(stderr, "rhi %s\n", text);
  }
  D3D12_TEXTURE_COPY_LOCATION dst_loc{};
  dst_loc.pResource = d->resource;
  dst_loc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  dst_loc.SubresourceIndex = dst_mip + dst_slice * d->desc_.mip_levels;
  D3D12_TEXTURE_COPY_LOCATION src_loc{};
  src_loc.pResource = s->resource;
  src_loc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  src_loc.SubresourceIndex = src_mip + src_slice * s->desc_.mip_levels;
  // Depth-stencil and multisampled copies must cover the whole subresource.
  const bool whole_only = GetFormatInfo(s->desc_.format).depth || s->desc_.sample_count > 1;
  if (src_rect != nullptr && !whole_only) {
    D3D12_BOX box = {UINT(src_rect->left),  UINT(src_rect->top),    0,
                     UINT(src_rect->right), UINT(src_rect->bottom), 1};
    list.CopyTextureRegion(dst_loc, dst_x, dst_y, 0, src_loc, &box);
  } else {
    list.CopyTextureRegion(dst_loc, whole_only ? 0 : dst_x, whole_only ? 0 : dst_y, 0, src_loc, nullptr);
  }
  // A depth / stencil format has two planes and a subresource index names one: the stencil plane
  // (plane 1, after every mip and slice of plane 0) is copied too. Without it a resolve into a
  // depth texture lost the stencil (the shadow map's caster mask: no dynamic shadows).
  static const bool no_stencil_copy = std::getenv("RHI_NO_STENCIL_COPY") != nullptr;
  if (!no_stencil_copy && GetFormatInfo(s->desc_.format).stencil && GetFormatInfo(d->desc_.format).stencil) {
    auto subresources = [](const TextureDesc& t) {
      return t.mip_levels * (t.kind == TextureKind::kCube ? 6u : 1u);
    };
    dst_loc.SubresourceIndex += subresources(d->desc_);
    src_loc.SubresourceIndex += subresources(s->desc_);
    list.CopyTextureRegion(dst_loc, 0, 0, 0, src_loc, nullptr);
  }
}

void CmdD3D12::ResolveTexture(Texture* dst, Texture* src, ResolveMode mode) {
  FlushBarriers();
  auto* d = static_cast<TextureD3D12*>(dst);
  auto* s = static_cast<TextureD3D12*>(src);
  const bool depth = GetFormatInfo(s->desc_.format).depth;
  if (!depth && mode == ResolveMode::kAverage) {
    list.ResolveSubresource(d->resource, s->resource, s->dxgi_format);
    return;
  }
  if (!list.has_list1) {
    device->log().Log(LogLevel::kError, "min / max / depth resolve is not supported here");
    return;
  }
  // No sample-zero mode in D3D12: kMin stands in for it.
  const D3D12_RESOLVE_MODE d3d_mode =
      mode == ResolveMode::kMax ? D3D12_RESOLVE_MODE_MAX
      : mode == ResolveMode::kAverage ? D3D12_RESOLVE_MODE_AVERAGE
                                      : D3D12_RESOLVE_MODE_MIN;
  list.ResolveSubresourceRegion(d->resource, s->resource,
                                depth ? DepthReadFormat(s->desc_.format, false) : s->dxgi_format, d3d_mode);
}

void CmdD3D12::PushBarrier(ID3D12Resource* resource, D3D12_RESOURCE_STATES before,
                           D3D12_RESOURCE_STATES after) {
  if (before == after) return;
  // A second transition of a resource before the flush folds into the first.
  for (size_t i = 0; i < pending_barriers_.size(); ++i) {
    D3D12_RESOURCE_BARRIER& b = pending_barriers_[i];
    if (b.Transition.pResource == resource) {
      b.Transition.StateAfter = after;
      if (b.Transition.StateBefore == after) {
        pending_barriers_.erase(pending_barriers_.begin() + ptrdiff_t(i));
      }
      return;
    }
  }
  D3D12_RESOURCE_BARRIER b{};
  b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  b.Transition.pResource = resource;
  b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  b.Transition.StateBefore = before;
  b.Transition.StateAfter = after;
  pending_barriers_.push_back(b);
}

void CmdD3D12::Transition(Texture* texture, ResourceState after) {
  auto* t = static_cast<TextureD3D12*>(texture);
  if (t->state_ == after) return;
  PushBarrier(t->resource, ToStates(t->state_), ToStates(after));
  t->state_ = after;
}

void CmdD3D12::BufferBarrier(BufferD3D12* buffer, D3D12_RESOURCE_STATES after) {
  PushBarrier(buffer->resource, buffer->State(), after);
  buffer->State() = after;
}

void CmdD3D12::FlushBarriers() {
  device->CheckOwnerPublic();
  if (pending_barriers_.empty()) return;
  list.ResourceBarrier(UINT(pending_barriers_.size()), pending_barriers_.data());
  pending_barriers_.clear();
}

TransientAlloc CmdD3D12::AllocTransient(uint32_t size, uint32_t alignment) {
  return device->ring().Alloc(size, alignment);
}

uint32_t CmdD3D12::transient_epoch() const { return device->ring().epoch(); }

// PIX event encoding 1 = ANSI string (PIX_EVENT_ANSI_VERSION); PIX and
// RenderDoc both read it.
void CmdD3D12::BeginEvent(const char* name) {
  list.BeginEvent(1, name, UINT(std::strlen(name) + 1));
}
void CmdD3D12::EndEvent() { list.EndEvent(); }
void CmdD3D12::SetMarker(const char* name) {
  list.SetMarker(1, name, UINT(std::strlen(name) + 1));
}
bool CmdD3D12::WriteTimestamp(uint32_t index) { return device->WriteTimestamp(index); }

}  // namespace

Device* CreateDeviceD3D12(const DeviceDesc& desc) {
  auto* device = new DeviceD3D12(desc);
  if (!device->Initialize()) {
    delete device;
    return nullptr;
  }
  return device;
}

void DestroyDeviceD3D12(Device* device) { delete static_cast<DeviceD3D12*>(device); }

}  // namespace rhi
