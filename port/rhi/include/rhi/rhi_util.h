#pragma once

// Back-end-independent helpers above rhi.h: texture upload through the frame
// ring, the "register file" constant blocks (design 5.3), the pipeline-state
// cache (design 6.3). All owner-thread-only.

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <emmintrin.h>

#include "rhi.h"

namespace rhi {

// Byte equality (memcmp(...) == 0) in 16-byte SSE2 steps, inlined: the per-draw state compares were
// ~7 % of the render thread as calls into the CRT's memcmp.
inline bool BytesEqual(const void* a, const void* b, size_t n) {
  const uint8_t* pa = static_cast<const uint8_t*>(a);
  const uint8_t* pb = static_cast<const uint8_t*>(b);
  size_t i = 0;
  for (; i + 16 <= n; i += 16) {
    const __m128i x = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pa + i));
    const __m128i y = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pb + i));
    if (_mm_movemask_epi8(_mm_cmpeq_epi8(x, y)) != 0xFFFF) return false;
  }
  for (; i + 4 <= n; i += 4) {
    uint32_t x, y;
    std::memcpy(&x, pa + i, 4);
    std::memcpy(&y, pb + i, 4);
    if (x != y) return false;
  }
  for (; i < n; ++i)
    if (pa[i] != pb[i]) return false;
  return true;
}

// Copies one subresource of tightly or loosely packed texel data
// (src_row_pitch bytes per row of blocks) into the frame ring with the
// required pitch alignment and records the copy. The texture must be in
// kCopyDest. width / height are those of the mip.
bool UploadTextureSubresource(Cmd* cmd, Texture* texture, uint32_t mip,
                              uint32_t array_slice, const void* src,
                              uint32_t src_row_pitch, uint32_t width,
                              uint32_t height, uint32_t depth = 1);

// Copies `size` bytes into the frame ring and from there into a kDefault
// buffer (static vertex / index data).
bool UploadBufferData(Cmd* cmd, Buffer* dst, uint64_t dst_offset, const void* src,
                      uint32_t size);

// ---------------------------------------------------------------------------
// RegisterFile: the float register block of one shader stage. "The float
// cbuffer is the register file": register N is the float4 at byte 16 * N.
// The shadow keeps values across draws and shaders (values set once are
// relied on by later shaders); Bind uploads the first reg_count registers to
// the frame ring only when something in that range changed since the last
// upload, otherwise it binds the previous upload again.
// ---------------------------------------------------------------------------

class RegisterFile {
 public:
  static constexpr uint32_t kRegisterCount = 256;

  RegisterFile() { std::memset(regs_, 0, sizeof(regs_)); }

  // Writes `count` float4 registers starting at `first`. Unchanged values do
  // not dirty the block: only the span from the first to the last register
  // that changed (bitwise) is copied and marked dirty.
  void Set(uint32_t first, const float* values, uint32_t count) {
    if (first >= kRegisterCount) return;
    if (count > kRegisterCount - first) count = kRegisterCount - first;
    if (count == 0) return;
    const __m128i* src = reinterpret_cast<const __m128i*>(values);
    __m128i* dst = reinterpret_cast<__m128i*>(regs_[first]);
    uint32_t lo = count, hi = 0;
    for (uint32_t i = 0; i < count; ++i) {
      const __m128i v = _mm_loadu_si128(src + i);
      if (_mm_movemask_epi8(_mm_cmpeq_epi8(v, _mm_loadu_si128(dst + i))) != 0xFFFF) {
        _mm_storeu_si128(dst + i, v);
        if (lo == count) lo = i;
        hi = i + 1;
      }
    }
    if (hi == 0) return;
    if (first + lo < dirty_lo_) dirty_lo_ = first + lo;
    if (first + hi > dirty_hi_) dirty_hi_ = first + hi;
  }
  const float* Get(uint32_t reg) const { return regs_[reg]; }

  // Uploads if needed and binds registers [0, reg_count) to `param`.
  // Returns true when new data was uploaded.
  bool Bind(Cmd* cmd, uint32_t param, uint32_t reg_count);

  // Forget the last upload (not needed across Submit: the transient epoch
  // covers it).
  void Invalidate() { last_.buffer = nullptr; }

  uint32_t upload_count() const { return upload_count_; }

 private:
  float regs_[kRegisterCount][4];
  uint32_t dirty_lo_ = kRegisterCount;
  uint32_t dirty_hi_ = 0;
  TransientAlloc last_;
  uint32_t last_reg_count_ = 0;
  uint32_t last_epoch_ = ~0u;
  uint32_t upload_count_ = 0;
};

// ---------------------------------------------------------------------------
// Pipeline-state cache. Key = { VS shader id, PS shader id, layout id of the
// vertex binding, topology class, content hashes of the blend / depth-stencil
// / rasterizer states, colour formats x4 + count, depth format, sample
// count }, hashed to 64 bits and looked up in a flat hash map. A miss creates
// the pipeline synchronously and appends the key to the key log
// (pipelines.cache), from which the owner can pre-create pipelines at boot.
// ---------------------------------------------------------------------------

uint64_t HashBytes(const void* data, size_t size, uint64_t seed = 0xCBF29CE484222325ull);

struct PipelineKey {
  uint64_t vs_id = 0;
  uint64_t ps_id = 0;
  uint32_t layout_id = 0;
  uint32_t topology_class = 0;
  uint64_t blend_hash = 0;
  uint64_t depth_stencil_hash = 0;
  uint64_t raster_hash = 0;
  uint32_t rt_formats[kMaxRenderTargets] = {};
  uint32_t rt_count = 0;
  uint32_t depth_format = 0;
  uint32_t sample_count = 1;
  uint32_t strip_cut = 0;

  uint64_t Hash() const { return HashBytes(this, sizeof(*this)); }
};
static_assert(sizeof(PipelineKey) == 80, "PipelineKey must have no padding (it is hashed and logged raw)");

// Fills the state part of a key from a pipeline description (the shader and
// layout ids are the caller's).
void FillPipelineKeyFromDesc(const GraphicsPipelineDesc& desc, PipelineKey* key);

class PipelineCache {
 public:
  explicit PipelineCache(Device* device);
  ~PipelineCache();  // destroys every cached pipeline (deferred)

  // nullptr on a miss.
  Pipeline* Find(uint64_t key_hash) const;
  // Find, or create from `desc` and remember. nullptr when creation failed
  // (the failure is cached too, so it is logged once).
  Pipeline* GetOrCreate(const PipelineKey& key, const GraphicsPipelineDesc& desc);

  // Key log: every key that missed is appended to `path`. Load returns the
  // keys of earlier runs for warm-up.
  void SetKeyLog(const char* path);
  static bool LoadKeyLog(const char* path, std::vector<PipelineKey>* keys);

  uint32_t size() const { return count_; }
  uint32_t miss_count() const { return miss_count_; }

 private:
  struct Slot {
    uint64_t hash = 0;
    Pipeline* pipeline = nullptr;
    bool used = false;
  };
  void Insert(uint64_t hash, Pipeline* pipeline);
  void Grow();

  Device* device_;
  std::vector<Slot> slots_;
  uint32_t count_ = 0;
  uint32_t miss_count_ = 0;
  std::string key_log_path_;
};

}  // namespace rhi
