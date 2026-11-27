#pragma once

// Texture, view and vertex formats of sk8rhi.
//
// The enumerator values are the DXGI_FORMAT values, so the `dxgi` /
// `dxgiRaw` / `dxgiTyped` columns of port/renderengine_pc/include/
// re_pc_format_tables.h convert with a cast (rhi::FormatFromDxgi). The Vulkan
// back end maps them with its own table. The set is every host format that
// header names (design 2.2 / 2.3) plus the _SRGB twins and the swap-chain
// formats.

#include <cstdint>

namespace rhi {

enum class Format : uint32_t {
  kUnknown = 0,
  kR32G32B32A32_FLOAT = 2,
  kR32G32B32A32_UINT = 3,
  kR32G32B32A32_SINT = 4,
  kR32G32B32_FLOAT = 6,   // vertex only
  kR32G32B32_UINT = 7,    // vertex only
  kR32G32B32_SINT = 8,    // vertex only
  kR16G16B16A16_FLOAT = 10,
  kR16G16B16A16_UNORM = 11,
  kR16G16B16A16_UINT = 12,
  kR16G16B16A16_SNORM = 13,
  kR16G16B16A16_SINT = 14,
  kR32G32_FLOAT = 16,
  kR32G32_UINT = 17,
  kR32G32_SINT = 18,
  kD32_FLOAT_S8X24_UINT = 20,
  kR10G10B10A2_UNORM = 24,
  kR10G10B10A2_UINT = 25,
  kR11G11B10_FLOAT = 26,
  kR8G8B8A8_UNORM = 28,
  kR8G8B8A8_UNORM_SRGB = 29,
  kR8G8B8A8_UINT = 30,
  kR8G8B8A8_SNORM = 31,
  kR8G8B8A8_SINT = 32,
  kR16G16_FLOAT = 34,
  kR16G16_UNORM = 35,
  kR16G16_UINT = 36,
  kR16G16_SNORM = 37,
  kR16G16_SINT = 38,
  kD32_FLOAT = 40,
  kR32_FLOAT = 41,
  kR32_UINT = 42,
  kR32_SINT = 43,
  kD24_UNORM_S8_UINT = 45,
  kR8G8_UNORM = 49,
  kR8G8_UINT = 50,
  kR8G8_SNORM = 51,
  kR8G8_SINT = 52,
  kR16_FLOAT = 54,
  kD16_UNORM = 55,
  kR16_UNORM = 56,
  kR16_UINT = 57,
  kR16_SNORM = 58,
  kR16_SINT = 59,
  kR8_UNORM = 61,
  kR8_UINT = 62,
  kR8_SNORM = 63,
  kR8_SINT = 64,
  kBC1_UNORM = 71,
  kBC1_UNORM_SRGB = 72,
  kBC2_UNORM = 74,
  kBC2_UNORM_SRGB = 75,
  kBC3_UNORM = 77,
  kBC3_UNORM_SRGB = 78,
  kBC4_UNORM = 80,
  kBC4_SNORM = 81,
  kBC5_UNORM = 83,
  kBC5_SNORM = 84,
  kB5G6R5_UNORM = 85,
  kB5G5R5A1_UNORM = 86,
  kB8G8R8A8_UNORM = 87,
  kB8G8R8X8_UNORM = 88,
  kB8G8R8A8_UNORM_SRGB = 91,
  kB8G8R8X8_UNORM_SRGB = 93,
  kB4G4R4A4_UNORM = 115,
};

struct FormatInfo {
  uint8_t block_width;      // 4 for BC formats, else 1
  uint8_t block_height;
  uint8_t bytes_per_block;  // bytes per texel for uncompressed formats
  bool compressed;
  bool depth;
  bool stencil;
  const char* name;         // nullptr for values that are not rhi formats
};

// name == nullptr when `format` is not one of the enumerators above.
FormatInfo GetFormatInfo(Format format);

inline bool IsKnownFormat(Format format) { return GetFormatInfo(format).name != nullptr; }

// DXGI_FORMAT number -> Format; kUnknown when the RHI has no such format.
inline Format FormatFromDxgi(uint32_t dxgi_format) {
  Format format = Format(dxgi_format);
  return IsKnownFormat(format) ? format : Format::kUnknown;
}

// The _SRGB twin of a format, or kUnknown when it has none.
Format SrgbFormatOf(Format format);

// Bytes of one row of `width` texels, and the number of rows of `height`.
uint32_t FormatRowBytes(Format format, uint32_t width);
uint32_t FormatRowCount(Format format, uint32_t height);

inline uint32_t AlignUp(uint32_t value, uint32_t alignment) {
  return (value + alignment - 1) & ~(alignment - 1);
}
inline uint64_t AlignUp64(uint64_t value, uint64_t alignment) {
  return (value + alignment - 1) & ~(alignment - 1);
}

}  // namespace rhi
