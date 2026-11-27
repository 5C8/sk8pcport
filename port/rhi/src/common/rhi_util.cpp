// Uploads, register files, pipeline cache (rhi_util.h).

#include <rhi/rhi_util.h>

#include <cstdio>

namespace rhi {

bool UploadTextureSubresource(Cmd* cmd, Texture* texture, uint32_t mip,
                              uint32_t array_slice, const void* src,
                              uint32_t src_row_pitch, uint32_t width, uint32_t height,
                              uint32_t depth) {
  const Format format = texture->format();
  const uint32_t row_bytes = FormatRowBytes(format, width);
  const uint32_t rows = FormatRowCount(format, height);
  if (row_bytes == 0 || rows == 0 || src_row_pitch < row_bytes) return false;
  const uint32_t pitch = AlignUp(row_bytes, kRowPitchAlignment);
  const uint32_t total = pitch * rows * depth;
  TransientAlloc alloc = cmd->AllocTransient(total, kTextureDataAlignment);
  if (alloc.cpu == nullptr) return false;
  const uint8_t* s = static_cast<const uint8_t*>(src);
  uint8_t* d = static_cast<uint8_t*>(alloc.cpu);
  for (uint32_t z = 0; z < depth; ++z) {
    for (uint32_t y = 0; y < rows; ++y) {
      std::memcpy(d, s, row_bytes);
      s += src_row_pitch;
      d += pitch;
    }
  }
  const FormatInfo info = GetFormatInfo(format);
  cmd->CopyBufferToTexture(texture, mip, array_slice, alloc.buffer, alloc.offset, pitch,
                           AlignUp(width, info.block_width),
                           AlignUp(height, info.block_height), depth);
  return true;
}

bool UploadBufferData(Cmd* cmd, Buffer* dst, uint64_t dst_offset, const void* src,
                      uint32_t size) {
  TransientAlloc alloc = cmd->AllocTransient(size, 16);
  if (alloc.cpu == nullptr) return false;
  std::memcpy(alloc.cpu, src, size);
  cmd->CopyBuffer(dst, dst_offset, alloc.buffer, alloc.offset, size);
  return true;
}

// ---- RegisterFile ----------------------------------------------------------

bool RegisterFile::Bind(Cmd* cmd, uint32_t param, uint32_t reg_count) {
  if (reg_count == 0) reg_count = 1;
  if (reg_count > kRegisterCount) reg_count = kRegisterCount;
  const uint32_t epoch = cmd->transient_epoch();
  // Stale registers at or above reg_count are invisible to this shader; they
  // stay dirty for a later, larger bind.
  const bool dirty_in_range = dirty_lo_ < dirty_hi_ && dirty_lo_ < reg_count;
  if (last_.buffer != nullptr && last_epoch_ == epoch && reg_count <= last_reg_count_ &&
      !dirty_in_range) {
    cmd->SetConstantBuffer(param, last_.buffer, last_.offset);
    return false;
  }
  // Never shrink within an epoch: a later shader with more registers would
  // force another upload of the same values.
  if (last_epoch_ == epoch && reg_count < last_reg_count_) reg_count = last_reg_count_;
  TransientAlloc alloc = cmd->AllocTransient(reg_count * 16, kBufferOffsetAlignment);
  if (alloc.cpu == nullptr) return false;
  std::memcpy(alloc.cpu, regs_, size_t(reg_count) * 16);
  cmd->SetConstantBuffer(param, alloc.buffer, alloc.offset);
  last_ = alloc;
  last_reg_count_ = reg_count;
  last_epoch_ = epoch;
  // Dirty registers above reg_count stay dirty for a later, larger bind.
  if (dirty_hi_ <= reg_count) {
    dirty_lo_ = kRegisterCount;
    dirty_hi_ = 0;
  } else if (dirty_lo_ < reg_count) {
    dirty_lo_ = reg_count;
  }
  ++upload_count_;
  return true;
}

// ---- pipeline cache --------------------------------------------------------

uint64_t HashBytes(const void* data, size_t size, uint64_t seed) {
  // FNV-1a with a final avalanche (the keys are small fixed structs).
  const uint8_t* p = static_cast<const uint8_t*>(data);
  uint64_t hash = seed;
  for (size_t i = 0; i < size; ++i) {
    hash ^= p[i];
    hash *= 1099511628211ull;
  }
  hash ^= hash >> 33;
  hash *= 0xff51afd7ed558ccdull;
  hash ^= hash >> 33;
  return hash;
}

namespace {

// The state structs contain bools and enums with padding between them, so
// they are hashed field by field into a packed buffer.
struct Packer {
  uint8_t bytes[512];
  size_t size = 0;
  void U32(uint32_t value) {
    std::memcpy(bytes + size, &value, 4);
    size += 4;
  }
  void F32(float value) {
    std::memcpy(bytes + size, &value, 4);
    size += 4;
  }
  uint64_t Hash() const { return HashBytes(bytes, size); }
};

}  // namespace

void FillPipelineKeyFromDesc(const GraphicsPipelineDesc& desc, PipelineKey* key) {
  Packer blend;
  blend.U32(desc.blend.alpha_to_coverage);
  blend.U32(desc.sample_mask);
  for (uint32_t i = 0; i < kMaxRenderTargets; ++i) {
    const BlendTargetDesc& t = desc.blend.targets[i];
    blend.U32(t.enable);
    // A disabled target hashes the same whatever its factors say.
    blend.U32(t.enable ? uint32_t(t.src) : 0);
    blend.U32(t.enable ? uint32_t(t.dst) : 0);
    blend.U32(t.enable ? uint32_t(t.op) : 0);
    blend.U32(t.enable ? uint32_t(t.src_alpha) : 0);
    blend.U32(t.enable ? uint32_t(t.dst_alpha) : 0);
    blend.U32(t.enable ? uint32_t(t.op_alpha) : 0);
    blend.U32(t.write_mask);
  }
  key->blend_hash = blend.Hash();

  Packer ds;
  const DepthStencilStateDesc& d = desc.depth_stencil;
  ds.U32(d.depth_test);
  ds.U32(d.depth_write);
  ds.U32(uint32_t(d.depth_func));
  ds.U32(d.stencil_enable);
  ds.U32(d.stencil_read_mask);
  ds.U32(d.stencil_write_mask);
  for (const StencilFaceDesc* face : {&d.front, &d.back}) {
    ds.U32(uint32_t(face->fail));
    ds.U32(uint32_t(face->depth_fail));
    ds.U32(uint32_t(face->pass));
    ds.U32(uint32_t(face->func));
  }
  key->depth_stencil_hash = ds.Hash();

  Packer raster;
  raster.U32(uint32_t(desc.raster.fill));
  raster.U32(uint32_t(desc.raster.cull));
  raster.U32(desc.raster.front_ccw);
  raster.U32(desc.raster.depth_clip);
  raster.U32(uint32_t(desc.raster.depth_bias));
  raster.F32(desc.raster.slope_scaled_depth_bias);
  raster.F32(desc.raster.depth_bias_clamp);
  key->raster_hash = raster.Hash();

  key->topology_class = uint32_t(desc.topology);
  key->strip_cut = uint32_t(desc.strip_cut);
  key->rt_count = desc.rt_count;
  for (uint32_t i = 0; i < kMaxRenderTargets; ++i) {
    key->rt_formats[i] = i < desc.rt_count ? uint32_t(desc.rt_formats[i]) : 0;
  }
  key->depth_format = uint32_t(desc.depth_format);
  key->sample_count = desc.sample_count;
}

PipelineCache::PipelineCache(Device* device) : device_(device) { slots_.resize(256); }

PipelineCache::~PipelineCache() {
  for (Slot& slot : slots_) {
    if (slot.used && slot.pipeline != nullptr) device_->DestroyDeferred(slot.pipeline);
  }
}

Pipeline* PipelineCache::Find(uint64_t key_hash) const {
  const size_t mask = slots_.size() - 1;
  for (size_t i = size_t(key_hash) & mask;; i = (i + 1) & mask) {
    const Slot& slot = slots_[i];
    if (!slot.used) return nullptr;
    if (slot.hash == key_hash) return slot.pipeline;
  }
}

void PipelineCache::Insert(uint64_t hash, Pipeline* pipeline) {
  const size_t mask = slots_.size() - 1;
  for (size_t i = size_t(hash) & mask;; i = (i + 1) & mask) {
    Slot& slot = slots_[i];
    if (!slot.used) {
      slot.used = true;
      slot.hash = hash;
      slot.pipeline = pipeline;
      ++count_;
      return;
    }
  }
}

void PipelineCache::Grow() {
  std::vector<Slot> old;
  old.swap(slots_);
  slots_.resize(old.size() * 2);
  count_ = 0;
  for (const Slot& slot : old) {
    if (slot.used) Insert(slot.hash, slot.pipeline);
  }
}

Pipeline* PipelineCache::GetOrCreate(const PipelineKey& key,
                                     const GraphicsPipelineDesc& desc) {
  const uint64_t hash = key.Hash();
  const size_t mask = slots_.size() - 1;
  for (size_t i = size_t(hash) & mask;; i = (i + 1) & mask) {
    const Slot& slot = slots_[i];
    if (!slot.used) break;
    if (slot.hash == hash) return slot.pipeline;
  }
  ++miss_count_;
  Pipeline* pipeline = device_->CreateGraphicsPipeline(desc);
  if ((count_ + 1) * 2 > slots_.size()) Grow();
  Insert(hash, pipeline);
  if (pipeline != nullptr && !key_log_path_.empty()) {
    if (std::FILE* f = std::fopen(key_log_path_.c_str(), "ab")) {
      std::fwrite(&key, sizeof(key), 1, f);
      std::fclose(f);
    }
  }
  return pipeline;
}

void PipelineCache::SetKeyLog(const char* path) { key_log_path_ = path != nullptr ? path : ""; }

bool PipelineCache::LoadKeyLog(const char* path, std::vector<PipelineKey>* keys) {
  std::FILE* f = std::fopen(path, "rb");
  if (f == nullptr) return false;
  PipelineKey key;
  while (std::fread(&key, sizeof(key), 1, f) == 1) {
    keys->push_back(key);
  }
  std::fclose(f);
  return true;
}

}  // namespace rhi
