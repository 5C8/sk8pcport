#pragma once

// DDS file images: the texture payload of RW4w32 arenas (design 3.3: 148-byte
// header with the DX10 extension, untiled little-endian mips). Also reads the
// legacy FourCC / RGB-mask headers.

#include <cstddef>
#include <cstdint>

#include "rhi.h"

namespace rhi {

struct DdsInfo {
  TextureDesc desc;        // kind, size, mips, format filled in
  size_t data_offset = 0;  // first byte of the texel data
  // Data order: for each face (cube: 6, else 1), for each mip, top to bottom.
};

// False when the image is not a DDS the RHI can create (reason logged by the
// caller; `error` receives a static string when not nullptr).
bool ParseDds(const void* data, size_t size, DdsInfo* info, const char** error = nullptr);

// Creates the texture and uploads every subresource through the frame ring.
// The texture is left in kShaderResource. Owner thread, inside a frame.
Texture* CreateTextureFromDds(Device* device, Cmd* cmd, const void* data, size_t size,
                              const char** error = nullptr);

// Size of one mip level's data for a format.
size_t DdsMipSize(Format format, uint32_t width, uint32_t height, uint32_t depth);

}  // namespace rhi
