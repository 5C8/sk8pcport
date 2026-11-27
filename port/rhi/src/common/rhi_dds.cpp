// DDS file images (rhi_dds.h, design 3.3).

#include <rhi/rhi_dds.h>

#include <algorithm>
#include <cstring>

#include <rhi/rhi_util.h>

namespace rhi {

namespace {

constexpr uint32_t kDdsMagic = 0x20534444;  // "DDS "
constexpr uint32_t kDdpfAlphaPixels = 0x1;
constexpr uint32_t kDdpfFourCC = 0x4;
constexpr uint32_t kDdpfRgb = 0x40;
constexpr uint32_t kDdpfLuminance = 0x20000;
constexpr uint32_t kDdsCaps2Cubemap = 0x200;
constexpr uint32_t kDdsCaps2Volume = 0x200000;
constexpr uint32_t kDx10MiscCube = 0x4;
constexpr uint32_t kDx10DimTexture3D = 4;

constexpr uint32_t FourCC(char a, char b, char c, char d) {
  return uint32_t(uint8_t(a)) | (uint32_t(uint8_t(b)) << 8) | (uint32_t(uint8_t(c)) << 16) |
         (uint32_t(uint8_t(d)) << 24);
}

struct DdsPixelFormat {
  uint32_t size;
  uint32_t flags;
  uint32_t four_cc;
  uint32_t rgb_bit_count;
  uint32_t r_mask;
  uint32_t g_mask;
  uint32_t b_mask;
  uint32_t a_mask;
};

struct DdsHeader {
  uint32_t size;  // 124
  uint32_t flags;
  uint32_t height;
  uint32_t width;
  uint32_t pitch_or_linear_size;
  uint32_t depth;
  uint32_t mip_map_count;
  uint32_t reserved1[11];
  DdsPixelFormat pf;
  uint32_t caps;
  uint32_t caps2;
  uint32_t caps3;
  uint32_t caps4;
  uint32_t reserved2;
};
static_assert(sizeof(DdsHeader) == 124, "DDS_HEADER is 124 bytes");

struct DdsHeaderDx10 {
  uint32_t dxgi_format;
  uint32_t resource_dimension;
  uint32_t misc_flag;
  uint32_t array_size;
  uint32_t misc_flags2;
};
static_assert(sizeof(DdsHeaderDx10) == 20, "DDS_HEADER_DXT10 is 20 bytes");

Format LegacyFormat(const DdsPixelFormat& pf) {
  if (pf.flags & kDdpfFourCC) {
    switch (pf.four_cc) {
      case FourCC('D', 'X', 'T', '1'):
        return Format::kBC1_UNORM;
      case FourCC('D', 'X', 'T', '2'):
      case FourCC('D', 'X', 'T', '3'):
        return Format::kBC2_UNORM;
      case FourCC('D', 'X', 'T', '4'):
      case FourCC('D', 'X', 'T', '5'):
        return Format::kBC3_UNORM;
      case FourCC('A', 'T', 'I', '1'):
      case FourCC('B', 'C', '4', 'U'):
        return Format::kBC4_UNORM;
      case FourCC('A', 'T', 'I', '2'):
      case FourCC('B', 'C', '5', 'U'):
        return Format::kBC5_UNORM;
      case 113:  // D3DFMT_A16B16G16R16F
        return Format::kR16G16B16A16_FLOAT;
      case 36:  // D3DFMT_A16B16G16R16
        return Format::kR16G16B16A16_UNORM;
      default:
        return Format::kUnknown;
    }
  }
  if (pf.flags & kDdpfRgb) {
    if (pf.rgb_bit_count == 32) {
      if (pf.r_mask == 0x000000FF && pf.g_mask == 0x0000FF00 && pf.b_mask == 0x00FF0000) {
        return Format::kR8G8B8A8_UNORM;
      }
      if (pf.r_mask == 0x00FF0000 && pf.g_mask == 0x0000FF00 && pf.b_mask == 0x000000FF) {
        return (pf.flags & kDdpfAlphaPixels) ? Format::kB8G8R8A8_UNORM
                                             : Format::kB8G8R8X8_UNORM;
      }
    } else if (pf.rgb_bit_count == 16) {
      if (pf.r_mask == 0xF800 && pf.g_mask == 0x07E0 && pf.b_mask == 0x001F) {
        return Format::kB5G6R5_UNORM;
      }
      if (pf.r_mask == 0x7C00 && pf.g_mask == 0x03E0 && pf.b_mask == 0x001F) {
        return Format::kB5G5R5A1_UNORM;
      }
      if (pf.r_mask == 0x0F00 && pf.g_mask == 0x00F0 && pf.b_mask == 0x000F) {
        return Format::kB4G4R4A4_UNORM;
      }
    }
    return Format::kUnknown;
  }
  if (pf.flags & kDdpfLuminance) {
    if (pf.rgb_bit_count == 8) return Format::kR8_UNORM;
    if (pf.rgb_bit_count == 16) {
      return (pf.flags & kDdpfAlphaPixels) ? Format::kR8G8_UNORM : Format::kR16_UNORM;
    }
  }
  if ((pf.flags & 0x2) && pf.rgb_bit_count == 8) return Format::kR8_UNORM;  // DDPF_ALPHA
  return Format::kUnknown;
}

void SetError(const char** error, const char* text) {
  if (error != nullptr) *error = text;
}

}  // namespace

size_t DdsMipSize(Format format, uint32_t width, uint32_t height, uint32_t depth) {
  return size_t(FormatRowBytes(format, width)) * FormatRowCount(format, height) * depth;
}

bool ParseDds(const void* data, size_t size, DdsInfo* info, const char** error) {
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  uint32_t magic;
  if (size < 4 + sizeof(DdsHeader) || (std::memcpy(&magic, bytes, 4), magic != kDdsMagic)) {
    SetError(error, "not a DDS image");
    return false;
  }
  DdsHeader header;
  std::memcpy(&header, bytes + 4, sizeof(header));
  if (header.size != sizeof(DdsHeader) || header.pf.size != sizeof(DdsPixelFormat)) {
    SetError(error, "bad DDS header size");
    return false;
  }
  size_t offset = 4 + sizeof(DdsHeader);
  TextureDesc desc;
  desc.width = std::max(header.width, 1u);
  desc.height = std::max(header.height, 1u);
  desc.mip_levels = std::max(header.mip_map_count, 1u);
  uint32_t faces = 1;
  if ((header.pf.flags & kDdpfFourCC) && header.pf.four_cc == FourCC('D', 'X', '1', '0')) {
    if (size < offset + sizeof(DdsHeaderDx10)) {
      SetError(error, "truncated DX10 header");
      return false;
    }
    DdsHeaderDx10 dx10;
    std::memcpy(&dx10, bytes + offset, sizeof(dx10));
    offset += sizeof(dx10);
    desc.format = FormatFromDxgi(dx10.dxgi_format);
    if (dx10.resource_dimension == kDx10DimTexture3D) {
      desc.kind = TextureKind::k3D;
      desc.depth = std::max(header.depth, 1u);
    } else if (dx10.misc_flag & kDx10MiscCube) {
      desc.kind = TextureKind::kCube;
      faces = 6;
    }
    if (dx10.array_size > 1) {
      SetError(error, "DDS texture arrays are not supported");
      return false;
    }
  } else {
    desc.format = LegacyFormat(header.pf);
    if (header.caps2 & kDdsCaps2Volume) {
      desc.kind = TextureKind::k3D;
      desc.depth = std::max(header.depth, 1u);
    } else if (header.caps2 & kDdsCaps2Cubemap) {
      desc.kind = TextureKind::kCube;
      faces = 6;
    }
  }
  if (desc.format == Format::kUnknown) {
    SetError(error, "unsupported DDS pixel format");
    return false;
  }
  if (GetFormatInfo(desc.format).depth) {
    SetError(error, "depth formats cannot be loaded from DDS");
    return false;
  }
  size_t needed = 0;
  for (uint32_t mip = 0; mip < desc.mip_levels; ++mip) {
    needed += DdsMipSize(desc.format, std::max(desc.width >> mip, 1u),
                         std::max(desc.height >> mip, 1u), std::max(desc.depth >> mip, 1u));
  }
  needed *= faces;
  if (size < offset + needed) {
    SetError(error, "truncated DDS data");
    return false;
  }
  info->desc = desc;
  info->data_offset = offset;
  return true;
}

Texture* CreateTextureFromDds(Device* device, Cmd* cmd, const void* data, size_t size,
                              const char** error) {
  DdsInfo info;
  if (!ParseDds(data, size, &info, error)) return nullptr;
  info.desc.initial_state = ResourceState::kCopyDest;
  Texture* texture = device->CreateTexture(info.desc);
  if (texture == nullptr) {
    SetError(error, "texture creation failed");
    return nullptr;
  }
  const uint8_t* src = static_cast<const uint8_t*>(data) + info.data_offset;
  const uint32_t faces = info.desc.kind == TextureKind::kCube ? 6 : 1;
  for (uint32_t face = 0; face < faces; ++face) {
    for (uint32_t mip = 0; mip < info.desc.mip_levels; ++mip) {
      const uint32_t w = std::max(info.desc.width >> mip, 1u);
      const uint32_t h = std::max(info.desc.height >> mip, 1u);
      const uint32_t d = std::max(info.desc.depth >> mip, 1u);
      if (!UploadTextureSubresource(cmd, texture, mip, face, src,
                                    FormatRowBytes(info.desc.format, w), w, h, d)) {
        SetError(error, "texture upload failed");
        device->DestroyDeferred(texture);
        return nullptr;
      }
      src += DdsMipSize(info.desc.format, w, h, d);
    }
  }
  cmd->Transition(texture, ResourceState::kShaderResource);
  return texture;
}

}  // namespace rhi
