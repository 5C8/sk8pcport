/* Skate1PC renderengine PC target: format and state translation tables.
 *
 * GENERATED from the enum values in include/xbox2/renderengine/pixelformat.h and device.h plus
 * the mapping decided in docs/design_render_pc.md section 2. Do not edit the two big tables by
 * hand; change the generator mapping and regenerate.
 *
 * Shared by the asset converter (C or C++) and the PC renderengine target. The DXGI and Vk
 * numbers are the real DXGI_FORMAT / VkFormat values; the PC target static_asserts a sample of
 * them against <dxgiformat.h> / <vulkan_core.h>, so neither header is needed here.
 */
#ifndef RE_PC_FORMAT_TABLES_H
#define RE_PC_FORMAT_TABLES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Fields of a renderengine::PixelFormat (an Xbox 360 D3DFORMAT). */
#define RE_XPF_TEXFMT(f)   ((uint32_t)(f) & 0x3Fu)          /* GPUTEXTUREFORMAT */
#define RE_XPF_ENDIAN(f)   (((uint32_t)(f) >> 6) & 3u)      /* 0 none, 1 8in16, 2 8in32, 3 16in32 */
#define RE_XPF_TILED(f)    (((uint32_t)(f) >> 8) & 1u)
#define RE_XPF_TILED_MASK  0x00000100u
#define RE_XPF_LINEAR(f)   ((uint32_t)(f) & ~RE_XPF_TILED_MASK)

/* Fields of a renderengine::VertexFormat (an Xbox 360 D3DDECLTYPE). The value itself is the
   decode key the PC vertex shaders receive in re_fetch[] (the endian bits are ignored there). */
#define RE_XVF_GPUFMT(f)    ((uint32_t)(f) & 0x3Fu)         /* GPUVERTEXFORMAT */
#define RE_XVF_ENDIAN(f)    (((uint32_t)(f) >> 6) & 3u)
#define RE_XVF_SIGNED(f)    (((uint32_t)(f) >> 8) & 1u)
#define RE_XVF_INTEGER(f)   (((uint32_t)(f) >> 9) & 1u)     /* 1: integer value, 0: normalized */
#define RE_XVF_SWIZZLE(f,i) (((uint32_t)(f) >> (10 + 3 * (i))) & 7u) /* 0..3 = XYZW, 4 = 0, 5 = 1 */

/* How the PC side treats a pixel format. */
enum RePcPixelHandling {
    RE_PF_NATIVE = 0,      /* same bits after the endian swap */
    RE_PF_SWIZZLE = 1,     /* native bits plus the view component mapping below */
    RE_PF_TRANSCODE = 2,   /* no host equivalent: the converter stores the DXGI format below */
    RE_PF_TARGET = 3,      /* render target only (EDRAM format) */
    RE_PF_DEPTH = 4,       /* depth/stencil */
    RE_PF_UNSUPPORTED = 5  /* not used by the game: converter and target fail loudly */
};

typedef struct RePcPixelFormatInfo {
    uint32_t xboxFormat;   /* renderengine::PixelFormat value */
    uint16_t dxgi;         /* DXGI_FORMAT */
    uint32_t vk;           /* VkFormat */
    uint8_t  handling;     /* RePcPixelHandling */
    char     swizzle[5];   /* view mapping for r,g,b,a: each one of R G B A 0 1 */
    const char *name;
} RePcPixelFormatInfo;

static const RePcPixelFormatInfo g_rePcPixelFormats[] = {
    { 0x1A200152u,  71,        133u, RE_PF_NATIVE,       "RGBA", "DXT1" }, /* BC1_UNORM / BC1_RGBA_UNORM_BLOCK */
    { 0x1A200052u,  71,        133u, RE_PF_NATIVE,       "RGBA", "LIN_DXT1" }, /* BC1_UNORM / BC1_RGBA_UNORM_BLOCK */
    { 0x1A200153u,  74,        135u, RE_PF_NATIVE,       "RGBA", "DXT2" }, /* BC2_UNORM / BC2_UNORM_BLOCK */
    { 0x1A200053u,  74,        135u, RE_PF_NATIVE,       "RGBA", "LIN_DXT2" }, /* BC2_UNORM / BC2_UNORM_BLOCK */
    { 0x1A200153u,  74,        135u, RE_PF_NATIVE,       "RGBA", "DXT3" }, /* BC2_UNORM / BC2_UNORM_BLOCK */
    { 0x1A200053u,  74,        135u, RE_PF_NATIVE,       "RGBA", "LIN_DXT3" }, /* BC2_UNORM / BC2_UNORM_BLOCK */
    { 0x1A200154u,  77,        137u, RE_PF_NATIVE,       "RGBA", "DXT4" }, /* BC3_UNORM / BC3_UNORM_BLOCK */
    { 0x1A200054u,  77,        137u, RE_PF_NATIVE,       "RGBA", "LIN_DXT4" }, /* BC3_UNORM / BC3_UNORM_BLOCK */
    { 0x1A200154u,  77,        137u, RE_PF_NATIVE,       "RGBA", "DXT5" }, /* BC3_UNORM / BC3_UNORM_BLOCK */
    { 0x1A200054u,  77,        137u, RE_PF_NATIVE,       "RGBA", "LIN_DXT5" }, /* BC3_UNORM / BC3_UNORM_BLOCK */
    { 0x1A200171u,  83,        141u, RE_PF_NATIVE,       "RGBA", "DXN" }, /* BC5_UNORM / BC5_UNORM_BLOCK */
    { 0x1A200071u,  83,        141u, RE_PF_NATIVE,       "RGBA", "LIN_DXN" }, /* BC5_UNORM / BC5_UNORM_BLOCK */
    { 0x04900102u,  61,          9u, RE_PF_SWIZZLE,      "000R", "A8" }, /* R8_UNORM / R8_UNORM */
    { 0x04900002u,  61,          9u, RE_PF_SWIZZLE,      "000R", "LIN_A8" }, /* R8_UNORM / R8_UNORM */
    { 0x28000102u,  61,          9u, RE_PF_SWIZZLE,      "RRR1", "L8" }, /* R8_UNORM / R8_UNORM */
    { 0x28000002u,  61,          9u, RE_PF_SWIZZLE,      "RRR1", "LIN_L8" }, /* R8_UNORM / R8_UNORM */
    { 0x28280144u,  85,          4u, RE_PF_NATIVE,       "RGBA", "R5G6B5" }, /* B5G6R5_UNORM / R5G6B5_UNORM_PACK16 */
    { 0x28280044u,  85,          4u, RE_PF_NATIVE,       "RGBA", "LIN_R5G6B5" }, /* B5G6R5_UNORM / R5G6B5_UNORM_PACK16 */
    { 0x28280145u,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "R6G5B5" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x28280045u,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LIN_R6G5B5" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x2A200B45u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "L6V5U5" }, /* UNKNOWN / UNDEFINED */
    { 0x2A200A45u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_L6V5U5" }, /* UNKNOWN / UNDEFINED */
    { 0x28280143u,  86,          8u, RE_PF_SWIZZLE,      "RGB1", "X1R5G5B5" }, /* B5G5R5A1_UNORM / A1R5G5B5_UNORM_PACK16 */
    { 0x28280043u,  86,          8u, RE_PF_SWIZZLE,      "RGB1", "LIN_X1R5G5B5" }, /* B5G5R5A1_UNORM / A1R5G5B5_UNORM_PACK16 */
    { 0x18280143u,  86,          8u, RE_PF_NATIVE,       "RGBA", "A1R5G5B5" }, /* B5G5R5A1_UNORM / A1R5G5B5_UNORM_PACK16 */
    { 0x18280043u,  86,          8u, RE_PF_NATIVE,       "RGBA", "LIN_A1R5G5B5" }, /* B5G5R5A1_UNORM / A1R5G5B5_UNORM_PACK16 */
    { 0x1828014Fu, 115, 1000340000u, RE_PF_NATIVE,       "RGBA", "A4R4G4B4" }, /* B4G4R4A4_UNORM / A4R4G4B4_UNORM_PACK16 */
    { 0x1828004Fu, 115, 1000340000u, RE_PF_NATIVE,       "RGBA", "LIN_A4R4G4B4" }, /* B4G4R4A4_UNORM / A4R4G4B4_UNORM_PACK16 */
    { 0x2828014Fu, 115, 1000340000u, RE_PF_SWIZZLE,      "RGB1", "X4R4G4B4" }, /* B4G4R4A4_UNORM / A4R4G4B4_UNORM_PACK16 */
    { 0x2828004Fu, 115, 1000340000u, RE_PF_SWIZZLE,      "RGB1", "LIN_X4R4G4B4" }, /* B4G4R4A4_UNORM / A4R4G4B4_UNORM_PACK16 */
    { 0x1A20AB4Fu,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "Q4W4V4U4" }, /* UNKNOWN / UNDEFINED */
    { 0x1A20AA4Fu,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_Q4W4V4U4" }, /* UNKNOWN / UNDEFINED */
    { 0x0800014Au,  49,         16u, RE_PF_SWIZZLE,      "RRRG", "A8L8" }, /* R8G8_UNORM / R8G8_UNORM */
    { 0x0800004Au,  49,         16u, RE_PF_SWIZZLE,      "RRRG", "LIN_A8L8" }, /* R8G8_UNORM / R8G8_UNORM */
    { 0x2D20014Au,  49,         16u, RE_PF_SWIZZLE,      "RG11", "G8R8" }, /* R8G8_UNORM / R8G8_UNORM */
    { 0x2D20004Au,  49,         16u, RE_PF_SWIZZLE,      "RG11", "LIN_G8R8" }, /* R8G8_UNORM / R8G8_UNORM */
    { 0x2D20AB4Au,  51,         17u, RE_PF_SWIZZLE,      "RG11", "V8U8" }, /* R8G8_SNORM / R8G8_SNORM */
    { 0x2D20AA4Au,  51,         17u, RE_PF_SWIZZLE,      "RG11", "LIN_V8U8" }, /* R8G8_SNORM / R8G8_SNORM */
    { 0x1A220158u,  56,         70u, RE_PF_DEPTH,        "RGBA", "D16" }, /* R16_UNORM / R16_UNORM */
    { 0x1A220058u,  56,         70u, RE_PF_DEPTH,        "RGBA", "LIN_D16" }, /* R16_UNORM / R16_UNORM */
    { 0x28000158u,  56,         70u, RE_PF_SWIZZLE,      "RRR1", "L16" }, /* R16_UNORM / R16_UNORM */
    { 0x28000058u,  56,         70u, RE_PF_SWIZZLE,      "RRR1", "LIN_L16" }, /* R16_UNORM / R16_UNORM */
    { 0x2DA2AB5Eu,  54,         76u, RE_PF_NATIVE,       "RGBA", "R16F" }, /* R16_FLOAT / R16_SFLOAT */
    { 0x2DA2AA5Eu,  54,         76u, RE_PF_NATIVE,       "RGBA", "LIN_R16F" }, /* R16_FLOAT / R16_SFLOAT */
    { 0x2DA2AB5Bu,  54,         76u, RE_PF_TRANSCODE,    "RGBA", "R16F_EXPAND" }, /* R16_FLOAT / R16_SFLOAT */
    { 0x2DA2AA5Bu,  54,         76u, RE_PF_TRANSCODE,    "RGBA", "LIN_R16F_EXPAND" }, /* R16_FLOAT / R16_SFLOAT */
    { 0x1A20014Cu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "UYVY" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20004Cu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LIN_UYVY" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20010Cu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LE_UYVY" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20000Cu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LE_LIN_UYVY" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1828014Cu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "G8R8_G8B8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1828004Cu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LIN_G8R8_G8B8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1828014Bu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "R8G8_B8G8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1828004Bu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LIN_R8G8_B8G8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20014Bu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "YUY2" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20004Bu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LIN_YUY2" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20010Bu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LE_YUY2" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20000Bu,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LE_LIN_YUY2" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x18280186u,  87,         44u, RE_PF_NATIVE,       "RGBA", "A8R8G8B8" }, /* B8G8R8A8_UNORM / B8G8R8A8_UNORM */
    { 0x18280086u,  87,         44u, RE_PF_NATIVE,       "RGBA", "LIN_A8R8G8B8" }, /* B8G8R8A8_UNORM / B8G8R8A8_UNORM */
    { 0x28280186u,  88,         44u, RE_PF_SWIZZLE,      "RGB1", "X8R8G8B8" }, /* B8G8R8X8_UNORM / B8G8R8A8_UNORM */
    { 0x28280086u,  88,         44u, RE_PF_SWIZZLE,      "RGB1", "LIN_X8R8G8B8" }, /* B8G8R8X8_UNORM / B8G8R8A8_UNORM */
    { 0x1A200186u,  28,         37u, RE_PF_NATIVE,       "RGBA", "A8B8G8R8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A200086u,  28,         37u, RE_PF_NATIVE,       "RGBA", "LIN_A8B8G8R8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x2A200186u,  28,         37u, RE_PF_SWIZZLE,      "RGB1", "X8B8G8R8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x2A200086u,  28,         37u, RE_PF_SWIZZLE,      "RGB1", "LIN_X8B8G8R8" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x2A200B86u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "X8L8V8U8" }, /* UNKNOWN / UNDEFINED */
    { 0x2A200A86u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_X8L8V8U8" }, /* UNKNOWN / UNDEFINED */
    { 0x1A20AB86u,  31,         38u, RE_PF_NATIVE,       "RGBA", "Q8W8V8U8" }, /* R8G8B8A8_SNORM / R8G8B8A8_SNORM */
    { 0x1A20AA86u,  31,         38u, RE_PF_NATIVE,       "RGBA", "LIN_Q8W8V8U8" }, /* R8G8B8A8_SNORM / R8G8B8A8_SNORM */
    { 0x182801B6u,  24,         58u, RE_PF_SWIZZLE,      "BGRA", "A2R10G10B10" }, /* R10G10B10A2_UNORM / A2R10G10B10_UNORM_PACK32 */
    { 0x182800B6u,  24,         58u, RE_PF_SWIZZLE,      "BGRA", "LIN_A2R10G10B10" }, /* R10G10B10A2_UNORM / A2R10G10B10_UNORM_PACK32 */
    { 0x282801B6u,  24,         58u, RE_PF_SWIZZLE,      "BGR1", "X2R10G10B10" }, /* R10G10B10A2_UNORM / A2R10G10B10_UNORM_PACK32 */
    { 0x282800B6u,  24,         58u, RE_PF_SWIZZLE,      "BGR1", "LIN_X2R10G10B10" }, /* R10G10B10A2_UNORM / A2R10G10B10_UNORM_PACK32 */
    { 0x1A2001B6u,  24,         64u, RE_PF_NATIVE,       "RGBA", "A2B10G10R10" }, /* R10G10B10A2_UNORM / A2B10G10R10_UNORM_PACK32 */
    { 0x1A2000B6u,  24,         64u, RE_PF_NATIVE,       "RGBA", "LIN_A2B10G10R10" }, /* R10G10B10A2_UNORM / A2B10G10R10_UNORM_PACK32 */
    { 0x1A202BB6u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "A2W10V10U10" }, /* UNKNOWN / UNDEFINED */
    { 0x1A202AB6u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_A2W10V10U10" }, /* UNKNOWN / UNDEFINED */
    { 0x08000199u,  35,         77u, RE_PF_SWIZZLE,      "RRRG", "A16L16" }, /* R16G16_UNORM / R16G16_UNORM */
    { 0x08000099u,  35,         77u, RE_PF_SWIZZLE,      "RRRG", "LIN_A16L16" }, /* R16G16_UNORM / R16G16_UNORM */
    { 0x2D200199u,  35,         77u, RE_PF_SWIZZLE,      "RG11", "G16R16" }, /* R16G16_UNORM / R16G16_UNORM */
    { 0x2D200099u,  35,         77u, RE_PF_SWIZZLE,      "RG11", "LIN_G16R16" }, /* R16G16_UNORM / R16G16_UNORM */
    { 0x2D20AB99u,  37,         78u, RE_PF_SWIZZLE,      "RG11", "V16U16" }, /* R16G16_SNORM / R16G16_SNORM */
    { 0x2D20AA99u,  37,         78u, RE_PF_SWIZZLE,      "RG11", "LIN_V16U16" }, /* R16G16_SNORM / R16G16_SNORM */
    { 0x282801B7u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "R10G11B11" }, /* UNKNOWN / UNDEFINED */
    { 0x282800B7u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_R10G11B11" }, /* UNKNOWN / UNDEFINED */
    { 0x282801B8u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "R11G11B10" }, /* UNKNOWN / UNDEFINED */
    { 0x282800B8u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_R11G11B10" }, /* UNKNOWN / UNDEFINED */
    { 0x2A20ABB7u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "W10V11U11" }, /* UNKNOWN / UNDEFINED */
    { 0x2A20AAB7u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_W10V11U11" }, /* UNKNOWN / UNDEFINED */
    { 0x2A20ABB8u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "W11V11U10" }, /* UNKNOWN / UNDEFINED */
    { 0x2A20AAB8u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_W11V11U10" }, /* UNKNOWN / UNDEFINED */
    { 0x2D22AB9Fu,  34,         83u, RE_PF_SWIZZLE,      "RG11", "G16R16F" }, /* R16G16_FLOAT / R16G16_SFLOAT */
    { 0x2D22AA9Fu,  34,         83u, RE_PF_SWIZZLE,      "RG11", "LIN_G16R16F" }, /* R16G16_FLOAT / R16G16_SFLOAT */
    { 0x2D22AB9Cu,  34,         83u, RE_PF_TRANSCODE,    "RG11", "G16R16F_EXPAND" }, /* R16G16_FLOAT / R16G16_SFLOAT */
    { 0x2D22AA9Cu,  34,         83u, RE_PF_TRANSCODE,    "RG11", "LIN_G16R16F_EXPAND" }, /* R16G16_FLOAT / R16G16_SFLOAT */
    { 0x280001A1u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "L32" }, /* UNKNOWN / UNDEFINED */
    { 0x280000A1u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_L32" }, /* UNKNOWN / UNDEFINED */
    { 0x2DA2ABA4u,  41,        100u, RE_PF_NATIVE,       "RGBA", "R32F" }, /* R32_FLOAT / R32_SFLOAT */
    { 0x2DA2AAA4u,  41,        100u, RE_PF_NATIVE,       "RGBA", "LIN_R32F" }, /* R32_FLOAT / R32_SFLOAT */
    { 0x1A20015Au,  11,         91u, RE_PF_NATIVE,       "RGBA", "A16B16G16R16" }, /* R16G16B16A16_UNORM / R16G16B16A16_UNORM */
    { 0x1A20005Au,  11,         91u, RE_PF_NATIVE,       "RGBA", "LIN_A16B16G16R16" }, /* R16G16B16A16_UNORM / R16G16B16A16_UNORM */
    { 0x1A20AB5Au,  13,         92u, RE_PF_NATIVE,       "RGBA", "Q16W16V16U16" }, /* R16G16B16A16_SNORM / R16G16B16A16_SNORM */
    { 0x1A20AA5Au,  13,         92u, RE_PF_NATIVE,       "RGBA", "LIN_Q16W16V16U16" }, /* R16G16B16A16_SNORM / R16G16B16A16_SNORM */
    { 0x1A22AB60u,  10,         97u, RE_PF_NATIVE,       "RGBA", "A16B16G16R16F" }, /* R16G16B16A16_FLOAT / R16G16B16A16_SFLOAT */
    { 0x1A22AA60u,  10,         97u, RE_PF_NATIVE,       "RGBA", "LIN_A16B16G16R16F" }, /* R16G16B16A16_FLOAT / R16G16B16A16_SFLOAT */
    { 0x1A22AB5Du,  10,         97u, RE_PF_TRANSCODE,    "RGBA", "A16B16G16R16F_EXPAND" }, /* R16G16B16A16_FLOAT / R16G16B16A16_SFLOAT */
    { 0x1A22AA5Du,  10,         97u, RE_PF_TRANSCODE,    "RGBA", "LIN_A16B16G16R16F_EXPAND" }, /* R16G16B16A16_FLOAT / R16G16B16A16_SFLOAT */
    { 0x080001A2u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "A32L32" }, /* UNKNOWN / UNDEFINED */
    { 0x080000A2u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_A32L32" }, /* UNKNOWN / UNDEFINED */
    { 0x2D2001A2u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "G32R32" }, /* UNKNOWN / UNDEFINED */
    { 0x2D2000A2u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_G32R32" }, /* UNKNOWN / UNDEFINED */
    { 0x2D20ABA2u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "V32U32" }, /* UNKNOWN / UNDEFINED */
    { 0x2D20AAA2u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_V32U32" }, /* UNKNOWN / UNDEFINED */
    { 0x2D22ABA5u,  16,        103u, RE_PF_SWIZZLE,      "RG11", "G32R32F" }, /* R32G32_FLOAT / R32G32_SFLOAT */
    { 0x2D22AAA5u,  16,        103u, RE_PF_SWIZZLE,      "RG11", "LIN_G32R32F" }, /* R32G32_FLOAT / R32G32_SFLOAT */
    { 0x1A2001A3u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "A32B32G32R32" }, /* UNKNOWN / UNDEFINED */
    { 0x1A2000A3u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_A32B32G32R32" }, /* UNKNOWN / UNDEFINED */
    { 0x1A20ABA3u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "Q32W32V32U32" }, /* UNKNOWN / UNDEFINED */
    { 0x1A20AAA3u,   0,          0u, RE_PF_UNSUPPORTED,  "RGBA", "LIN_Q32W32V32U32" }, /* UNKNOWN / UNDEFINED */
    { 0x1A22ABA6u,   2,        109u, RE_PF_NATIVE,       "RGBA", "A32B32G32R32F" }, /* R32G32B32A32_FLOAT / R32G32B32A32_SFLOAT */
    { 0x1A22AAA6u,   2,        109u, RE_PF_NATIVE,       "RGBA", "LIN_A32B32G32R32F" }, /* R32G32B32A32_FLOAT / R32G32B32A32_SFLOAT */
    { 0x1A2201BFu,  10,         97u, RE_PF_TARGET,       "RGBA", "A2B10G10R10F_EDRAM" }, /* R16G16B16A16_FLOAT / R16G16B16A16_SFLOAT */
    { 0x2D20AB8Du,  35,         77u, RE_PF_TARGET,       "RGBA", "G16R16_EDRAM" }, /* R16G16_UNORM / R16G16_UNORM */
    { 0x1A20AB55u,  10,         97u, RE_PF_TARGET,       "RGBA", "A16B16G16R16_EDRAM" }, /* R16G16B16A16_FLOAT / R16G16B16A16_SFLOAT */
    { 0x28280106u,  88,         44u, RE_PF_SWIZZLE,      "RGB1", "LE_X8R8G8B8" }, /* B8G8R8X8_UNORM / B8G8R8A8_UNORM */
    { 0x18280106u,  87,         44u, RE_PF_NATIVE,       "RGBA", "LE_A8R8G8B8" }, /* B8G8R8A8_UNORM / B8G8R8A8_UNORM */
    { 0x28280136u,  24,         58u, RE_PF_SWIZZLE,      "BGR1", "LE_X2R10G10B10" }, /* R10G10B10A2_UNORM / A2R10G10B10_UNORM_PACK32 */
    { 0x18280136u,  24,         58u, RE_PF_SWIZZLE,      "BGRA", "LE_A2R10G10B10" }, /* R10G10B10A2_UNORM / A2R10G10B10_UNORM_PACK32 */
    { 0x1A20017Au,  61,          9u, RE_PF_TRANSCODE,    "RGBA", "DXT3A" }, /* R8_UNORM / R8_UNORM */
    { 0x1A20007Au,  61,          9u, RE_PF_TRANSCODE,    "RGBA", "LIN_DXT3A" }, /* R8_UNORM / R8_UNORM */
    { 0x1A20017Du,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "DXT3A_1111" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20007Du,  28,         37u, RE_PF_TRANSCODE,    "RGBA", "LIN_DXT3A_1111" }, /* R8G8B8A8_UNORM / R8G8B8A8_UNORM */
    { 0x1A20017Bu,  80,        139u, RE_PF_NATIVE,       "RGBA", "DXT5A" }, /* BC4_UNORM / BC4_UNORM_BLOCK */
    { 0x1A20007Bu,  80,        139u, RE_PF_NATIVE,       "RGBA", "LIN_DXT5A" }, /* BC4_UNORM / BC4_UNORM_BLOCK */
    { 0x1A20017Cu,  49,         16u, RE_PF_TRANSCODE,    "RGBA", "CTX1" }, /* R8G8_UNORM / R8G8_UNORM */
    { 0x1A20007Cu,  49,         16u, RE_PF_TRANSCODE,    "RGBA", "LIN_CTX1" }, /* R8G8_UNORM / R8G8_UNORM */
    { 0x2D200196u,  45,        129u, RE_PF_DEPTH,        "RGBA", "D24S8" }, /* D24_UNORM_S8_UINT / D24_UNORM_S8_UINT */
    { 0x2D200096u,  45,        129u, RE_PF_DEPTH,        "RGBA", "LIN_D24S8" }, /* D24_UNORM_S8_UINT / D24_UNORM_S8_UINT */
    { 0x2DA00196u,  45,        129u, RE_PF_DEPTH,        "RGBA", "D24X8" }, /* D24_UNORM_S8_UINT / D24_UNORM_S8_UINT */
    { 0x2DA00096u,  45,        129u, RE_PF_DEPTH,        "RGBA", "LIN_D24X8" }, /* D24_UNORM_S8_UINT / D24_UNORM_S8_UINT */
    { 0x1A220197u,  20,        130u, RE_PF_DEPTH,        "RGBA", "D24FS8" }, /* D32_FLOAT_S8X24_UINT / D32_SFLOAT_S8_UINT */
    { 0x1A220097u,  20,        130u, RE_PF_DEPTH,        "RGBA", "LIN_D24FS8" }, /* D32_FLOAT_S8X24_UINT / D32_SFLOAT_S8_UINT */
    { 0x1A2201A1u,  40,        126u, RE_PF_DEPTH,        "RGBA", "D32" }, /* D32_FLOAT / D32_SFLOAT */
    { 0x1A2200A1u,  40,        126u, RE_PF_DEPTH,        "RGBA", "LIN_D32" }, /* D32_FLOAT / D32_SFLOAT */
};
#define RE_PC_NUM_PIXEL_FORMATS (sizeof(g_rePcPixelFormats) / sizeof(g_rePcPixelFormats[0]))

typedef struct RePcVertexFormatInfo {
    uint32_t xboxFormat;   /* renderengine::VertexFormat value */
    uint8_t  sizeBytes;    /* element size */
    uint8_t  swapUnit;     /* converter byte-swap unit: 2 or 4 */
    uint16_t dxgiRaw;      /* IA format for the universal (uint) fetch path */
    uint16_t dxgiTyped;    /* IA format when the host fetches it directly, else 0 */
    const char *name;
} RePcVertexFormatInfo;

static const RePcVertexFormatInfo g_rePcVertexFormats[] = {
    { 0x2C83A4u,  4, 4, 42,  41, "FLOAT1" }, /* raw R32_UINT, typed R32_FLOAT */
    { 0x2C23A5u,  8, 4, 17,  16, "FLOAT2" }, /* raw R32G32_UINT, typed R32G32_FLOAT */
    { 0x2A23B9u, 12, 4,  7,   6, "FLOAT3" }, /* raw R32G32B32_UINT, typed R32G32B32_FLOAT */
    { 0x1A23A6u, 16, 4,  3,   2, "FLOAT4" }, /* raw R32G32B32A32_UINT, typed R32G32B32A32_FLOAT */
    { 0x2C83A1u,  4, 4, 42,  43, "INT1" }, /* raw R32_UINT, typed R32_SINT */
    { 0x2C23A2u,  8, 4, 17,  18, "INT2" }, /* raw R32G32_UINT, typed R32G32_SINT */
    { 0x1A23A3u, 16, 4,  3,   4, "INT4" }, /* raw R32G32B32A32_UINT, typed R32G32B32A32_SINT */
    { 0x2C82A1u,  4, 4, 42,  42, "UINT1" }, /* raw R32_UINT, typed R32_UINT */
    { 0x2C22A2u,  8, 4, 17,  17, "UINT2" }, /* raw R32G32_UINT, typed R32G32_UINT */
    { 0x1A22A3u, 16, 4,  3,   3, "UINT4" }, /* raw R32G32B32A32_UINT, typed R32G32B32A32_UINT */
    { 0x2C81A1u,  4, 4, 42,   0, "INT1N" }, /* raw R32_UINT */
    { 0x2C21A2u,  8, 4, 17,   0, "INT2N" }, /* raw R32G32_UINT */
    { 0x1A21A3u, 16, 4,  3,   0, "INT4N" }, /* raw R32G32B32A32_UINT */
    { 0x2C80A1u,  4, 4, 42,   0, "UINT1N" }, /* raw R32_UINT */
    { 0x2C20A2u,  8, 4, 17,   0, "UINT2N" }, /* raw R32G32_UINT */
    { 0x1A20A3u, 16, 4,  3,   0, "UINT4N" }, /* raw R32G32B32A32_UINT */
    { 0x182886u,  4, 4, 30,  87, "D3DCOLOR" }, /* raw R8G8B8A8_UINT, typed B8G8R8A8_UNORM */
    { 0x1A2286u,  4, 4, 30,  30, "UBYTE4" }, /* raw R8G8B8A8_UINT, typed R8G8B8A8_UINT */
    { 0x1A2386u,  4, 4, 30,  32, "BYTE4" }, /* raw R8G8B8A8_UINT, typed R8G8B8A8_SINT */
    { 0x1A2086u,  4, 4, 30,  28, "UBYTE4N" }, /* raw R8G8B8A8_UINT, typed R8G8B8A8_UNORM */
    { 0x1A2186u,  4, 4, 30,  31, "BYTE4N" }, /* raw R8G8B8A8_UINT, typed R8G8B8A8_SNORM */
    { 0x2C2359u,  4, 2, 36,  38, "SHORT2" }, /* raw R16G16_UINT, typed R16G16_SINT */
    { 0x1A235Au,  8, 2, 12,  14, "SHORT4" }, /* raw R16G16B16A16_UINT, typed R16G16B16A16_SINT */
    { 0x2C2259u,  4, 2, 36,  36, "USHORT2" }, /* raw R16G16_UINT, typed R16G16_UINT */
    { 0x1A225Au,  8, 2, 12,  12, "USHORT4" }, /* raw R16G16B16A16_UINT, typed R16G16B16A16_UINT */
    { 0x2C2159u,  4, 2, 36,  37, "SHORT2N" }, /* raw R16G16_UINT, typed R16G16_SNORM */
    { 0x1A215Au,  8, 2, 12,  13, "SHORT4N" }, /* raw R16G16B16A16_UINT, typed R16G16B16A16_SNORM */
    { 0x2C2059u,  4, 2, 36,  35, "USHORT2N" }, /* raw R16G16_UINT, typed R16G16_UNORM */
    { 0x1A205Au,  8, 2, 12,  11, "USHORT4N" }, /* raw R16G16B16A16_UINT, typed R16G16B16A16_UNORM */
    { 0x2A2287u,  4, 4, 42,  25, "UDEC3" }, /* raw R32_UINT, typed R10G10B10A2_UINT */
    { 0x2A2387u,  4, 4, 42,   0, "DEC3" }, /* raw R32_UINT */
    { 0x2A2087u,  4, 4, 42,  24, "UDEC3N" }, /* raw R32_UINT, typed R10G10B10A2_UNORM */
    { 0x2A2187u,  4, 4, 42,   0, "DEC3N" }, /* raw R32_UINT */
    { 0x1A2287u,  4, 4, 42,  25, "UDEC4" }, /* raw R32_UINT, typed R10G10B10A2_UINT */
    { 0x1A2387u,  4, 4, 42,   0, "DEC4" }, /* raw R32_UINT */
    { 0x1A2087u,  4, 4, 42,  24, "UDEC4N" }, /* raw R32_UINT, typed R10G10B10A2_UNORM */
    { 0x1A2187u,  4, 4, 42,   0, "DEC4N" }, /* raw R32_UINT */
    { 0x2A2290u,  4, 4, 42,   0, "UHEND3" }, /* raw R32_UINT */
    { 0x2A2390u,  4, 4, 42,   0, "HEND3" }, /* raw R32_UINT */
    { 0x2A2090u,  4, 4, 42,   0, "UHEND3N" }, /* raw R32_UINT */
    { 0x2A2190u,  4, 4, 42,   0, "HEND3N" }, /* raw R32_UINT */
    { 0x2A2291u,  4, 4, 42,   0, "UDHEN3" }, /* raw R32_UINT */
    { 0x2A2391u,  4, 4, 42,   0, "DHEN3" }, /* raw R32_UINT */
    { 0x2A2091u,  4, 4, 42,   0, "UDHEN3N" }, /* raw R32_UINT */
    { 0x2A2191u,  4, 4, 42,   0, "DHEN3N" }, /* raw R32_UINT */
    { 0x2C235Fu,  4, 2, 36,  34, "FLOAT16_2" }, /* raw R16G16_UINT, typed R16G16_FLOAT */
    { 0x1A2360u,  8, 2, 12,  10, "FLOAT16_4" }, /* raw R16G16B16A16_UINT, typed R16G16B16A16_FLOAT */
    { 0x014C86u,  4, 4, 30,   0, "COLOR" }, /* raw R8G8B8A8_UINT */
};
#define RE_PC_NUM_VERTEX_FORMATS (sizeof(g_rePcVertexFormats) / sizeof(g_rePcVertexFormats[0]))

static inline const RePcPixelFormatInfo *RePcFindPixelFormat(uint32_t xboxFormat)
{
    unsigned i;
    for (i = 0; i < RE_PC_NUM_PIXEL_FORMATS; ++i)
        if (g_rePcPixelFormats[i].xboxFormat == xboxFormat) return &g_rePcPixelFormats[i];
    return 0;
}

static inline const RePcVertexFormatInfo *RePcFindVertexFormat(uint32_t xboxFormat)
{
    unsigned i;
    for (i = 0; i < RE_PC_NUM_VERTEX_FORMATS; ++i)
        if (g_rePcVertexFormats[i].xboxFormat == xboxFormat) return &g_rePcVertexFormats[i];
    return 0;
}

/* ---- State value translation. Index = the value the HAL stores (Xbox D3D9 enum). ---- */

/* D3DBLEND 0..16 -> D3D12_BLEND / VkBlendFactor (0xFF = hole in the Xbox enum).
   14/15 (CONSTANTALPHA / INVCONSTANTALPHA) need D3D12_BLEND_ALPHA_FACTOR (20/21, Windows 11
   SDK); older D3D12 falls back to BLEND_FACTOR (14/15) with the factor's alpha replicated. */
static const uint8_t g_rePcBlendD3D12[17] = { 1, 2, 0xFF, 0xFF, 3, 4, 5, 6, 9, 10, 7, 8, 14, 15, 20, 21, 11 };
static const uint8_t g_rePcBlendVk[17]    = { 0, 1, 0xFF, 0xFF, 2, 3, 6, 7, 4, 5, 8, 9, 10, 11, 12, 13, 14 };

/* D3DBLENDOP 0..4 (ADD SUBTRACT MIN MAX REVSUBTRACT) -> D3D12_BLEND_OP / VkBlendOp. */
static const uint8_t g_rePcBlendOpD3D12[5] = { 1, 2, 4, 5, 3 };
static const uint8_t g_rePcBlendOpVk[5]    = { 0, 1, 3, 4, 2 };

/* D3DCMPFUNC 0..7 (NEVER LESS EQUAL LESSEQUAL GREATER NOTEQUAL GREATEREQUAL ALWAYS):
     D3D12_COMPARISON_FUNC = v + 1, VkCompareOp = v.
   D3DSTENCILOP 0..7 (KEEP ZERO REPLACE INCRSAT DECRSAT INVERT INCR DECR):
     D3D12_STENCIL_OP = v + 1, VkStencilOp = v. */
#define RE_PC_CMP_D3D12(v)     ((uint8_t)((v) + 1))
#define RE_PC_CMP_VK(v)        ((uint8_t)(v))
#define RE_PC_STENCILOP_D3D12(v) ((uint8_t)((v) + 1))
#define RE_PC_STENCILOP_VK(v)    ((uint8_t)(v))

/* D3DTEXTUREADDRESS 0..7 (WRAP MIRROR CLAMP MIRRORONCE BORDER_HALF MIRRORONCE_BORDER_HALF BORDER
   MIRRORONCE_BORDER) -> D3D12_TEXTURE_ADDRESS_MODE / VkSamplerAddressMode. 4, 5 and 7 are the
   Xenos half-border modes and are approximated. */
static const uint8_t g_rePcAddressD3D12[8] = { 1, 2, 3, 5, 4, 5, 4, 5 };
static const uint8_t g_rePcAddressVk[8]    = { 0, 1, 2, 4, 3, 4, 3, 4 };

/* D3DTEXTUREFILTERTYPE as stored in the sampler: 0 point, 1 linear, 2 none (mip only), 4 aniso. */

/* RasterizerState cullmode word: bits 0-1 = CullMode (0 none, 1 front, 2 back),
   bit 2 = front face is clockwise (GPUCULL_*_FRONTFACE_CW). */
#define RE_XCULL_MODE(c)     ((uint32_t)(c) & 3u)
#define RE_XCULL_FRONT_CW(c) (((uint32_t)(c) >> 2) & 1u)

/* RasterizerState fillmode (D3DFILLMODE): 0 solid, 1 point, 0x25 wireframe. */
#define RE_XFILL_SOLID     0x00u
#define RE_XFILL_POINT     0x01u
#define RE_XFILL_WIREFRAME 0x25u

/* PrimitiveType (D3DPRIMITIVETYPE value) -> host topology; RE_TOPO_EMULATE = see design doc 2.6. */
enum RePcTopology {
    RE_TOPO_EMULATE = 0, RE_TOPO_POINTLIST, RE_TOPO_LINELIST, RE_TOPO_LINESTRIP,
    RE_TOPO_TRIANGLELIST, RE_TOPO_TRIANGLESTRIP
};
static const uint8_t g_rePcTopology[19] = {
    RE_TOPO_EMULATE,       /*  0 NA */
    RE_TOPO_POINTLIST,     /*  1 POINTS */
    RE_TOPO_LINELIST,      /*  2 LINES */
    RE_TOPO_LINESTRIP,     /*  3 LINESTRIP */
    RE_TOPO_TRIANGLELIST,  /*  4 TRIANGLES */
    RE_TOPO_EMULATE,       /*  5 TRIANGLEFAN: index remap to a list */
    RE_TOPO_TRIANGLESTRIP, /*  6 TRIANGLESTRIPS */
    RE_TOPO_EMULATE,
    RE_TOPO_EMULATE,       /*  8 RECTS: 3 vertices -> 2 triangles, 4th corner = v0 + v2 - v1 */
    RE_TOPO_EMULATE, RE_TOPO_EMULATE, RE_TOPO_EMULATE, RE_TOPO_EMULATE,
    RE_TOPO_EMULATE,       /* 13 QUADS: index remap 4 -> 6 */
    RE_TOPO_EMULATE, RE_TOPO_EMULATE,
    RE_TOPO_EMULATE, RE_TOPO_EMULATE, RE_TOPO_EMULATE /* 16-18 patches: unsupported */
};

#ifdef __cplusplus
}
#endif

#endif /* RE_PC_FORMAT_TABLES_H */
