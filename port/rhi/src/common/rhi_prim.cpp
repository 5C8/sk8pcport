// Primitive emulation (rhi_prim.h, design 2.6).

#include <rhi/rhi_prim.h>

#include <cstring>

namespace rhi {

namespace {

template <typename T>
void BuildQuads(T* dst, uint32_t quad_count, uint32_t first_vertex) {
  for (uint32_t q = 0; q < quad_count; ++q) {
    const uint32_t v = first_vertex + q * 4;
    dst[0] = T(v);
    dst[1] = T(v + 1);
    dst[2] = T(v + 2);
    dst[3] = T(v);
    dst[4] = T(v + 2);
    dst[5] = T(v + 3);
    dst += 6;
  }
}

template <typename T>
void BuildFan(T* dst, uint32_t vertex_count, uint32_t first_vertex) {
  for (uint32_t i = 1; i + 1 < vertex_count; ++i) {
    dst[0] = T(first_vertex);
    dst[1] = T(first_vertex + i);
    dst[2] = T(first_vertex + i + 1);
    dst += 3;
  }
}

template <typename T>
void RemapQuads(const T* src, uint32_t quad_count, T* dst) {
  for (uint32_t q = 0; q < quad_count; ++q) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[0];
    dst[4] = src[2];
    dst[5] = src[3];
    src += 4;
    dst += 6;
  }
}

template <typename T>
void RemapFan(const T* src, uint32_t index_count, T* dst) {
  for (uint32_t i = 1; i + 1 < index_count; ++i) {
    dst[0] = src[0];
    dst[1] = src[i];
    dst[2] = src[i + 1];
    dst += 3;
  }
}

Buffer* MakeIndexBuffer(Device* device, uint32_t bytes, void** cpu) {
  // Static, but small and written once: an upload buffer is bindable as an
  // index buffer on both back ends and needs no copy pass.
  BufferDesc desc;
  desc.size = bytes;
  desc.heap = HeapKind::kUpload;
  Buffer* buffer = device->CreateBuffer(desc);
  *cpu = buffer != nullptr ? device->Map(buffer) : nullptr;
  return buffer;
}

}  // namespace

void BuildQuadIndices16(uint16_t* dst, uint32_t quad_count, uint32_t first_vertex) {
  BuildQuads(dst, quad_count, first_vertex);
}
void BuildQuadIndices32(uint32_t* dst, uint32_t quad_count, uint32_t first_vertex) {
  BuildQuads(dst, quad_count, first_vertex);
}
void BuildFanIndices16(uint16_t* dst, uint32_t vertex_count, uint32_t first_vertex) {
  BuildFan(dst, vertex_count, first_vertex);
}
void BuildFanIndices32(uint32_t* dst, uint32_t vertex_count, uint32_t first_vertex) {
  BuildFan(dst, vertex_count, first_vertex);
}
void RemapQuadIndices16(const uint16_t* src, uint32_t quad_count, uint16_t* dst) {
  RemapQuads(src, quad_count, dst);
}
void RemapQuadIndices32(const uint32_t* src, uint32_t quad_count, uint32_t* dst) {
  RemapQuads(src, quad_count, dst);
}
void RemapFanIndices16(const uint16_t* src, uint32_t index_count, uint16_t* dst) {
  RemapFan(src, index_count, dst);
}
void RemapFanIndices32(const uint32_t* src, uint32_t index_count, uint32_t* dst) {
  RemapFan(src, index_count, dst);
}

void ExpandRectList(const void* src, uint32_t rect_count, uint32_t stride,
                    const RectFloatAttr* attrs, uint32_t attr_count, void* dst) {
  const uint8_t* s = static_cast<const uint8_t*>(src);
  uint8_t* d = static_cast<uint8_t*>(dst);
  for (uint32_t r = 0; r < rect_count; ++r) {
    const uint8_t* v0 = s;
    const uint8_t* v1 = s + stride;
    const uint8_t* v2 = s + stride * 2;
    std::memcpy(d, s, size_t(stride) * 3);
    uint8_t* v3 = d + stride * 3;
    std::memcpy(v3, v0, stride);
    for (uint32_t a = 0; a < attr_count; ++a) {
      for (uint32_t c = 0; c < attrs[a].component_count; ++c) {
        const uint32_t offset = attrs[a].byte_offset + c * 4;
        float f0, f1, f2;
        std::memcpy(&f0, v0 + offset, 4);
        std::memcpy(&f1, v1 + offset, 4);
        std::memcpy(&f2, v2 + offset, 4);
        const float f3 = f0 + f2 - f1;
        std::memcpy(v3 + offset, &f3, 4);
      }
    }
    s += stride * 3;
    d += stride * 4;
  }
}

PrimitiveHelper::~PrimitiveHelper() {
  device_->DestroyDeferred(quad16_);
  device_->DestroyDeferred(quad32_);
  device_->DestroyDeferred(fan16_);
  device_->DestroyDeferred(fan32_);
}

Buffer* PrimitiveHelper::QuadBuffer(uint32_t quad_count, IndexFormat* format) {
  if (quad_count <= kMaxQuads16) {
    if (quad16_ == nullptr) {
      void* cpu = nullptr;
      quad16_ = MakeIndexBuffer(device_, kMaxQuads16 * 6 * 2, &cpu);
      if (cpu != nullptr) BuildQuadIndices16(static_cast<uint16_t*>(cpu), kMaxQuads16);
    }
    *format = IndexFormat::kUint16;
    return quad16_;
  }
  if (quad32_ == nullptr || quad32_count_ < quad_count) {
    device_->DestroyDeferred(quad32_);
    quad32_count_ = quad_count + quad_count / 2;
    void* cpu = nullptr;
    quad32_ = MakeIndexBuffer(device_, quad32_count_ * 6 * 4, &cpu);
    if (cpu != nullptr) BuildQuadIndices32(static_cast<uint32_t*>(cpu), quad32_count_);
  }
  *format = IndexFormat::kUint32;
  return quad32_;
}

Buffer* PrimitiveHelper::FanBuffer(uint32_t vertex_count, IndexFormat* format) {
  if (vertex_count <= 65535) {
    if (fan16_ == nullptr) {
      // One fan from vertex 0 serves every shorter fan (its prefix).
      void* cpu = nullptr;
      fan16_ = MakeIndexBuffer(device_, FanIndexCount(65535) * 2, &cpu);
      if (cpu != nullptr) BuildFanIndices16(static_cast<uint16_t*>(cpu), 65535);
    }
    *format = IndexFormat::kUint16;
    return fan16_;
  }
  if (fan32_ == nullptr || fan32_count_ < vertex_count) {
    device_->DestroyDeferred(fan32_);
    fan32_count_ = vertex_count + vertex_count / 2;
    void* cpu = nullptr;
    fan32_ = MakeIndexBuffer(device_, FanIndexCount(fan32_count_) * 4, &cpu);
    if (cpu != nullptr) BuildFanIndices32(static_cast<uint32_t*>(cpu), fan32_count_);
  }
  *format = IndexFormat::kUint32;
  return fan32_;
}

void PrimitiveHelper::DrawQuads(Cmd* cmd, uint32_t vertex_count, uint32_t start_vertex) {
  const uint32_t quad_count = vertex_count / 4;
  if (quad_count == 0) return;
  IndexFormat format;
  Buffer* buffer = QuadBuffer(quad_count, &format);
  if (buffer == nullptr) return;
  cmd->SetIndexBuffer(buffer, 0, uint32_t(buffer->size()), format);
  cmd->SetPrimitiveTopology(PrimitiveTopology::kTriangleList);
  cmd->DrawIndexed(quad_count * 6, 0, int32_t(start_vertex));
}

void PrimitiveHelper::DrawFan(Cmd* cmd, uint32_t vertex_count, uint32_t start_vertex) {
  if (vertex_count < 3) return;
  IndexFormat format;
  Buffer* buffer = FanBuffer(vertex_count, &format);
  if (buffer == nullptr) return;
  cmd->SetIndexBuffer(buffer, 0, uint32_t(buffer->size()), format);
  cmd->SetPrimitiveTopology(PrimitiveTopology::kTriangleList);
  cmd->DrawIndexed(FanIndexCount(vertex_count), 0, int32_t(start_vertex));
}

void PrimitiveHelper::DrawIndexedQuads(Cmd* cmd, const void* indices, IndexFormat format,
                                       uint32_t index_count, int32_t base_vertex) {
  const uint32_t quad_count = index_count / 4;
  if (quad_count == 0) return;
  const uint32_t index_size = format == IndexFormat::kUint16 ? 2 : 4;
  const uint32_t bytes = quad_count * 6 * index_size;
  TransientAlloc alloc = cmd->AllocTransient(bytes, 4);
  if (alloc.cpu == nullptr) return;
  if (format == IndexFormat::kUint16) {
    RemapQuadIndices16(static_cast<const uint16_t*>(indices), quad_count,
                       static_cast<uint16_t*>(alloc.cpu));
  } else {
    RemapQuadIndices32(static_cast<const uint32_t*>(indices), quad_count,
                       static_cast<uint32_t*>(alloc.cpu));
  }
  cmd->SetIndexBuffer(alloc.buffer, alloc.offset, bytes, format);
  cmd->SetPrimitiveTopology(PrimitiveTopology::kTriangleList);
  cmd->DrawIndexed(quad_count * 6, 0, base_vertex);
}

void PrimitiveHelper::DrawIndexedFan(Cmd* cmd, const void* indices, IndexFormat format,
                                     uint32_t index_count, int32_t base_vertex) {
  if (index_count < 3) return;
  const uint32_t index_size = format == IndexFormat::kUint16 ? 2 : 4;
  const uint32_t out_count = FanIndexCount(index_count);
  TransientAlloc alloc = cmd->AllocTransient(out_count * index_size, 4);
  if (alloc.cpu == nullptr) return;
  if (format == IndexFormat::kUint16) {
    RemapFanIndices16(static_cast<const uint16_t*>(indices), index_count,
                      static_cast<uint16_t*>(alloc.cpu));
  } else {
    RemapFanIndices32(static_cast<const uint32_t*>(indices), index_count,
                      static_cast<uint32_t*>(alloc.cpu));
  }
  cmd->SetIndexBuffer(alloc.buffer, alloc.offset, out_count * index_size, format);
  cmd->SetPrimitiveTopology(PrimitiveTopology::kTriangleList);
  cmd->DrawIndexed(out_count, 0, base_vertex);
}

}  // namespace rhi
