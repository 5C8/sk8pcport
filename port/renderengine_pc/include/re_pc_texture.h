/* re_pc_texture.h : how the renderengine PC target uses the 28-byte PC Texture object (rw4w32_abi.h,
 * Burnout Paradise PC layout) at run time. Shared by renderengine_base's target/pc (C++14) and the device
 * core (C++17). The file fields keep their meaning; the run-time-only uses are:
 *
 *   texture   (0x04)  the RHI texture                         (rw4w32_abi.h: "run: the RHI texture")
 *   reserved  (0x08)  the RHI default view (format swizzle)    ("run: free for the PC target")
 *   pool..usage1 (0x0C, 4 bytes)  the Xbox renderengine::PixelFormat Texture::GetFormat() returns: set at
 *                     fixup from the D3DFORMAT table, at Initialize from the parameters (keeps the tiled /
 *                     LIN_ variant a run-time texture was made with). The PC target has no D3D9 pool.
 *   flags     (0x1B)  RW4_TEXFLAG_RENDERTARGET (renderable, resolve destination) plus the run-time bits
 *                     below.
 *
 * Formats: the stored D3DFORMAT names the bits; the host format is DXGI. Converted textures use the
 * converter's table (g_rw4TextureFormats); run-time textures (render targets, fonts, colour cube, video
 * planes) may use formats it does not list, so the PC target derives the D3DFORMAT from the Xbox format's
 * DXGI row (re_pc_format_tables.h) with the table below.
 */
#ifndef RE_PC_TEXTURE_H
#define RE_PC_TEXTURE_H

#include <stdint.h>

#include "re_pc_format_tables.h"
#include "rw4w32_abi.h"

/* Run-time bits of Rw4Texture.flags (files have 0). */
#define RE_PC_TEXFLAG_PENDING 0x10u  /* GPU object not created / not uploaded yet */
#define RE_PC_TEXFLAG_DIRTY   0x20u  /* CPU data changed since the last upload */
#define RE_PC_TEXFLAG_ALIAS   0x40u  /* shares another texture's GPU resource (Xbox2SetAddress) */

static inline uint32_t RePcTextureXboxFormat(const Rw4Texture *t)
{
    return (uint32_t)t->pool | ((uint32_t)t->usage0 << 16) | ((uint32_t)t->usage1 << 24);
}

static inline void RePcTextureSetXboxFormat(Rw4Texture *t, uint32_t xbox)
{
    t->pool = (uint16_t)(xbox & 0xFFFFu);
    t->usage0 = (uint8_t)((xbox >> 16) & 0xFFu);
    t->usage1 = (uint8_t)(xbox >> 24);
}

/* Run-time bits of the vertex buffer's `reserved` word and of the index buffer's `flags` word (the file
   uses bit 0 of the index buffer's: RW4_INDEXBUFFER_FLAG_INDEX32). The vertex buffer type
   (VertexBuffer::TYPE_*) of a run-time buffer is kept in bits 24-31 of `reserved`. */
#define RE_PC_BUF_PENDING   0x100u   /* GPU copy not made yet */
#define RE_PC_BUF_DIRTY     0x200u   /* CPU copy changed since the last upload (Unlock after a write) */
#define RE_PC_BUF_DYNAMIC   0x400u   /* rewritten after its first upload: drawn from the frame ring */
#define RE_PC_BUF_TYPE_SHIFT 24u

/* DXGI_FORMAT -> PC D3DFORMAT for the formats the converter table does not list. */
static inline uint32_t RePcD3dFromDxgi(uint32_t dxgi)
{
    switch (dxgi)
    {
    case 87: return 21;   /* B8G8R8A8 -> A8R8G8B8 */
    case 88: return 22;   /* B8G8R8X8 -> X8R8G8B8 */
    case 28: return 32;   /* R8G8B8A8 -> A8B8G8R8 */
    case 31: return 63;   /* R8G8B8A8_SNORM -> Q8W8V8U8 */
    case 24: return 31;   /* R10G10B10A2 -> A2B10G10R10 */
    case 35: return 34;   /* R16G16 -> G16R16 */
    case 37: return 64;   /* R16G16_SNORM -> V16U16 */
    case 11: return 36;   /* R16G16B16A16 -> A16B16G16R16 */
    case 13: return 110;  /* R16G16B16A16_SNORM -> Q16W16V16U16 */
    case 54: return 111;  /* R16F */
    case 34: return 112;  /* G16R16F */
    case 10: return 113;  /* A16B16G16R16F */
    case 41: return 114;  /* R32F */
    case 16: return 115;  /* G32R32F */
    case 2: return 116;   /* A32B32G32R32F */
    case 61: return 50;   /* R8 -> L8 */
    case 49: return 51;   /* R8G8 -> A8L8 */
    case 51: return 60;   /* R8G8_SNORM -> V8U8 */
    case 56: return 81;   /* R16 -> L16 */
    case 85: return 23;   /* B5G6R5 -> R5G6B5 */
    case 86: return 25;   /* B5G5R5A1 -> A1R5G5B5 */
    case 115: return 26;  /* B4G4R4A4 -> A4R4G4B4 */
    case 45: return 75;   /* D24S8 */
    case 20: return 83;   /* D32_FLOAT_S8X24 -> D24FS8 (closest D3D9 name) */
    case 40: return 71;   /* D32 */
    case 55: return 80;   /* D16 */
    case 71: return RW4_D3DFMT_DXT1;
    case 74: return RW4_D3DFMT_DXT3;
    case 77: return RW4_D3DFMT_DXT5;
    case 80: return RW4_D3DFMT_ATI1;
    case 83: return RW4_D3DFMT_ATI2;
    default: return 0;
    }
}

/* The DXGI format of a texture's data. */
static inline uint32_t RePcTextureDxgi(const Rw4Texture *t)
{
    const Rw4TextureFormatMap *m = Rw4FindTextureFormatByD3d(t->format);
    if (m != 0)
        return m->dxgi;
    {
        const RePcPixelFormatInfo *info = RePcFindPixelFormat(RePcTextureXboxFormat(t));
        if (info == 0)
            info = RePcFindPixelFormat(RePcTextureXboxFormat(t) ^ RE_XPF_TILED_MASK);
        return info != 0 ? info->dxgi : 0;
    }
}

/* Xbox PixelFormat -> (PC D3DFORMAT, DXGI) for a run-time texture. 0 when the PC has no such format. */
static inline uint32_t RePcD3dFromXbox(uint32_t xbox, uint32_t *dxgi)
{
    const Rw4TextureFormatMap *m = Rw4FindTextureFormatByXbox(xbox);
    if (m == 0)
        m = Rw4FindTextureFormatByXbox(xbox ^ RE_XPF_TILED_MASK);
    if (m != 0)
    {
        *dxgi = m->dxgi;
        return m->d3d;
    }
    {
        const RePcPixelFormatInfo *info = RePcFindPixelFormat(xbox);
        if (info == 0)
            info = RePcFindPixelFormat(xbox ^ RE_XPF_TILED_MASK);
        *dxgi = info != 0 ? info->dxgi : 0;
        return info != 0 ? RePcD3dFromDxgi(info->dxgi) : 0;
    }
}

/* Block size of a DXGI format: bytes per block and block edge (4 for BC, else 1); 0 when unknown. */
static inline uint32_t RePcDxgiBlock(uint32_t dxgi, uint32_t *blockDim)
{
    uint32_t dim = 1, bytes = 0;
    switch (dxgi)
    {
    case 70: case 71: case 72: case 79: case 80: case 81: dim = 4; bytes = 8; break;   /* BC1, BC4 */
    case 73: case 74: case 75: case 76: case 77: case 78: case 82: case 83: case 84:
    case 97: case 98: case 99: dim = 4; bytes = 16; break;                              /* BC2, BC3, BC5, BC7 */
    case 2: case 3: case 4: bytes = 16; break;
    case 6: case 7: case 8: bytes = 12; break;
    case 10: case 11: case 12: case 13: case 14: case 16: case 17: case 18: case 19: case 20: case 21: case 22: bytes = 8; break;
    case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32:
    case 33: case 34: case 35: case 36: case 37: case 38: case 39: case 40: case 41: case 42: case 43:
    case 44: case 45: case 46: case 47: case 87: case 88: case 90: case 91: case 92: case 93: bytes = 4; break;
    case 48: case 49: case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 57: case 58: case 59:
    case 85: case 86: case 115: bytes = 2; break;
    case 60: case 61: case 62: case 63: case 64: case 65: bytes = 1; break;
    default: bytes = 0; break;
    }
    if (blockDim != 0)
        *blockDim = dim;
    return bytes;
}

/* Stored dimension -> faces in the data (D3D9 managed order: per face, all mips). */
static inline uint32_t RePcTextureFaces(const Rw4Texture *t)
{
    return t->type == RW4_TEXTYPE_CUBE ? 6u : 1u;
}

static inline uint32_t RePcTextureDepth(const Rw4Texture *t)
{
    return t->type == RW4_TEXTYPE_VOLUME && t->depth > 1 ? t->depth : 1u;
}

/* Bytes of one level of one face, from the DXGI format (covers run-time formats the converter table lacks). */
static inline uint32_t RePcTextureLevelSize(uint32_t dxgi, uint32_t width, uint32_t height, uint32_t depth, uint32_t mip,
                                            uint32_t *rowPitch, uint32_t *slicePitch)
{
    uint32_t dim, bytes = RePcDxgiBlock(dxgi, &dim);
    uint32_t w = width >> mip, h = height >> mip, d = depth >> mip, row, rows;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (d < 1) d = 1;
    row = ((w + dim - 1) / dim) * bytes;
    rows = (h + dim - 1) / dim;
    if (rowPitch != 0) *rowPitch = row;
    if (slicePitch != 0) *slicePitch = row * rows;
    return row * rows * d;
}

/* Offset of one level of one face in the data object, and the whole size (mipLevel = mips -> end). */
static inline uint32_t RePcTextureOffset(uint32_t dxgi, uint32_t faces, uint32_t width, uint32_t height, uint32_t depth,
                                         uint32_t mips, uint32_t face, uint32_t mipLevel)
{
    uint32_t perFace = 0, inFace = 0, m;
    for (m = 0; m < mips; ++m)
    {
        const uint32_t bytes = RePcTextureLevelSize(dxgi, width, height, depth, m, 0, 0);
        if (m < mipLevel) inFace += bytes;
        perFace += bytes;
    }
    (void)faces;
    return perFace * face + inFace;
}

static inline uint32_t RePcTextureSize(uint32_t dxgi, uint32_t faces, uint32_t width, uint32_t height, uint32_t depth,
                                       uint32_t mips)
{
    return RePcTextureOffset(dxgi, faces, width, height, depth, mips, faces, 0);
}

#endif /* RE_PC_TEXTURE_H */
