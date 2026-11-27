#pragma once

// Primitive emulation (design 2.6): the Xbox primitive types no PC API has.
//   QUADS (13)       -> triangle list, 6 indices per quad (0 1 2, 0 2 3)
//   TRIANGLEFAN (5)  -> triangle list (0, i, i+1)
//   RECTS (8)        -> each 3-vertex rectangle becomes 4 vertices, the
//                       fourth corner = v0 + v2 - v1 per float attribute,
//                       drawn with the quad index pattern
// Non-indexed quads and fans use shared static index buffers; indexed ones
// remap their indices into the frame ring.

#include <cstdint>

#include "rhi.h"

namespace rhi {

inline uint32_t QuadListIndexCount(uint32_t quad_count) { return quad_count * 6; }
inline uint32_t FanIndexCount(uint32_t vertex_count) {
  return vertex_count < 3 ? 0 : (vertex_count - 2) * 3;
}

void BuildQuadIndices16(uint16_t* dst, uint32_t quad_count, uint32_t first_vertex = 0);
void BuildQuadIndices32(uint32_t* dst, uint32_t quad_count, uint32_t first_vertex = 0);
void BuildFanIndices16(uint16_t* dst, uint32_t vertex_count, uint32_t first_vertex = 0);
void BuildFanIndices32(uint32_t* dst, uint32_t vertex_count, uint32_t first_vertex = 0);

// Indexed quads / fans: `src` holds the original indices (4 per quad, or the
// fan's vertex_count), `dst` receives the triangle-list indices.
void RemapQuadIndices16(const uint16_t* src, uint32_t quad_count, uint16_t* dst);
void RemapQuadIndices32(const uint32_t* src, uint32_t quad_count, uint32_t* dst);
void RemapFanIndices16(const uint16_t* src, uint32_t index_count, uint16_t* dst);
void RemapFanIndices32(const uint32_t* src, uint32_t index_count, uint32_t* dst);

// A run of 32-bit float components inside a vertex.
struct RectFloatAttr {
  uint32_t byte_offset = 0;
  uint32_t component_count = 0;
};

// Expands rect_count rectangles (3 vertices each, `stride` bytes per vertex)
// into 4 vertices each: v0, v1, v2 copied, v3 = v0 with every listed float
// attribute replaced by v0 + v2 - v1. dst holds rect_count * 4 vertices; draw
// it as quads.
void ExpandRectList(const void* src, uint32_t rect_count, uint32_t stride,
                    const RectFloatAttr* attrs, uint32_t attr_count, void* dst);

// Shared static index buffers and the draws that use them. Owner thread.
class PrimitiveHelper {
 public:
  // 16-bit quad indices cover this many quads (4 * 16383 < 65536 vertices).
  static constexpr uint32_t kMaxQuads16 = 16383;

  explicit PrimitiveHelper(Device* device) : device_(device) {}
  ~PrimitiveHelper();

  // Non-indexed quad list: vertex_count / 4 quads starting at start_vertex of
  // the bound vertex streams. Sets the index buffer and the topology.
  void DrawQuads(Cmd* cmd, uint32_t vertex_count, uint32_t start_vertex);
  // Non-indexed triangle fan of vertex_count vertices.
  void DrawFan(Cmd* cmd, uint32_t vertex_count, uint32_t start_vertex);
  // Indexed quad list / fan: remaps into the frame ring (indices are
  // IndexFormat-sized values at `indices`).
  void DrawIndexedQuads(Cmd* cmd, const void* indices, IndexFormat format,
                        uint32_t index_count, int32_t base_vertex);
  void DrawIndexedFan(Cmd* cmd, const void* indices, IndexFormat format,
                      uint32_t index_count, int32_t base_vertex);

 private:
  Buffer* QuadBuffer(uint32_t quad_count, IndexFormat* format);
  Buffer* FanBuffer(uint32_t vertex_count, IndexFormat* format);

  Device* device_;
  Buffer* quad16_ = nullptr;
  Buffer* quad32_ = nullptr;
  uint32_t quad32_count_ = 0;
  Buffer* fan16_ = nullptr;
  Buffer* fan32_ = nullptr;
  uint32_t fan32_count_ = 0;
};

}  // namespace rhi
