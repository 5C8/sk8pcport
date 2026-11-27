// Xbox 360 (Xenos) texture storage -> PC texture data (raw untiled mips, rw4w32_abi.h).
//
// Header: D3DBaseTexture, packages/xenonsdk/.../include/xbox/d3d9.h, with the
// GPUTEXTURE_FETCH_CONSTANT of d3d9gpu.h:2516-2589 at offset 0x1C. Unfixed form (what an arena
// holds): renderengine Texture::Unfix, renderengine_base/1.01.04/source/core/target/xbox2/
// rwgtexture.cpp:730 (BaseAddress = arena object id of the pixel block, MipAddress = 4 KB pages
// from the start of that block to the mip chain, or 0).
//
// Storage layout (XGraphics; same rules as Xenia's texture_util and SkateToolkit's texture.py,
// which this file follows):
//  - a tiled level is stored in a region whose row pitch and row count are rounded up to 32
//    blocks and is addressed through XGAddress2DTiledOffset (XGAddress3DTiledOffset for a volume,
//    depth rounded up to 4); a linear one row by row, the pitch rounded up to 256 bytes;
//  - each region is 4 KB aligned; mip levels use the power-of-two size of the base level;
//  - with PackedMips set, every level whose shorter side is 16 texels or less lives in one
//    region (the "mip tail") at fixed texel offsets. When that includes level 0 the whole chain
//    is in the base region and the header has no mip page (all 312 shipped cases);
//  - a cube stores its six faces one region after another, level by level.
// Checked on the data set by sk8re census: the layout's extent equals the size of the pixel
// block for all 58,037 shipped textures.
// Output: docs/design_render_pc.md 3.3 and the texture data layout in rw4w32_abi.h: no header,
// per slice / cube face all mips largest first, rows of blocks tightly packed.
#include "sk8conv/renderengine.h"

#include "re_pc_format_tables.h"
#include "rw4w32_abi.h"

#include <algorithm>

namespace sk8 {

namespace {

const XenosFormatInfo kFormats[64] = {
    /* 0 */ {0, 0, 0, "1_REVERSE"},
    /* 1 */ {0, 0, 0, "1"},
    /* 2 */ {1, 1, 1, "8"},
    /* 3 */ {1, 1, 2, "1_5_5_5"},
    /* 4 */ {1, 1, 2, "5_6_5"},
    /* 5 */ {1, 1, 2, "6_5_5"},
    /* 6 */ {1, 1, 4, "8_8_8_8"},
    /* 7 */ {1, 1, 4, "2_10_10_10"},
    /* 8 */ {1, 1, 1, "8_A"},
    /* 9 */ {1, 1, 1, "8_B"},
    /* 10 */ {1, 1, 2, "8_8"},
    /* 11 */ {2, 1, 4, "Cr_Y1_Cb_Y0_REP"},
    /* 12 */ {2, 1, 4, "Y1_Cr_Y0_Cb_REP"},
    /* 13 */ {1, 1, 4, "16_16_EDRAM"},
    /* 14 */ {1, 1, 4, "8_8_8_8_A"},
    /* 15 */ {1, 1, 2, "4_4_4_4"},
    /* 16 */ {1, 1, 4, "10_11_11"},
    /* 17 */ {1, 1, 4, "11_11_10"},
    /* 18 */ {4, 4, 8, "DXT1"},
    /* 19 */ {4, 4, 16, "DXT2_3"},
    /* 20 */ {4, 4, 16, "DXT4_5"},
    /* 21 */ {1, 1, 8, "16_16_16_16_EDRAM"},
    /* 22 */ {1, 1, 4, "24_8"},
    /* 23 */ {1, 1, 4, "24_8_FLOAT"},
    /* 24 */ {1, 1, 2, "16"},
    /* 25 */ {1, 1, 4, "16_16"},
    /* 26 */ {1, 1, 8, "16_16_16_16"},
    /* 27 */ {1, 1, 2, "16_EXPAND"},
    /* 28 */ {1, 1, 4, "16_16_EXPAND"},
    /* 29 */ {1, 1, 8, "16_16_16_16_EXPAND"},
    /* 30 */ {1, 1, 2, "16_FLOAT"},
    /* 31 */ {1, 1, 4, "16_16_FLOAT"},
    /* 32 */ {1, 1, 8, "16_16_16_16_FLOAT"},
    /* 33 */ {1, 1, 4, "32"},
    /* 34 */ {1, 1, 8, "32_32"},
    /* 35 */ {1, 1, 16, "32_32_32_32"},
    /* 36 */ {1, 1, 4, "32_FLOAT"},
    /* 37 */ {1, 1, 8, "32_32_FLOAT"},
    /* 38 */ {1, 1, 16, "32_32_32_32_FLOAT"},
    /* 39 */ {0, 0, 0, "32_AS_8"},
    /* 40 */ {0, 0, 0, "32_AS_8_8"},
    /* 41 */ {0, 0, 0, "16_MPEG"},
    /* 42 */ {0, 0, 0, "16_16_MPEG"},
    /* 43 */ {0, 0, 0, "8_INTERLACED"},
    /* 44 */ {0, 0, 0, "32_AS_8_INTERLACED"},
    /* 45 */ {0, 0, 0, "32_AS_8_8_INTERLACED"},
    /* 46 */ {0, 0, 0, "16_INTERLACED"},
    /* 47 */ {0, 0, 0, "16_MPEG_INTERLACED"},
    /* 48 */ {0, 0, 0, "16_16_MPEG_INTERLACED"},
    /* 49 */ {4, 4, 16, "DXN"},
    /* 50 */ {1, 1, 4, "8_8_8_8_AS_16_16_16_16"},
    /* 51 */ {4, 4, 8, "DXT1_AS_16_16_16_16"},
    /* 52 */ {4, 4, 16, "DXT2_3_AS_16_16_16_16"},
    /* 53 */ {4, 4, 16, "DXT4_5_AS_16_16_16_16"},
    /* 54 */ {1, 1, 4, "2_10_10_10_AS_16_16_16_16"},
    /* 55 */ {1, 1, 4, "10_11_11_AS_16_16_16_16"},
    /* 56 */ {1, 1, 4, "11_11_10_AS_16_16_16_16"},
    /* 57 */ {0, 0, 0, "32_32_32_FLOAT"},
    /* 58 */ {4, 4, 8, "DXT3A"},
    /* 59 */ {4, 4, 8, "DXT5A"},
    /* 60 */ {4, 4, 8, "CTX1"},
    /* 61 */ {4, 4, 8, "DXT3A_AS_1_1_1_1"},
    /* 62 */ {0, 0, 0, "?62"},
    /* 63 */ {1, 1, 4, "2_10_10_10_FLOAT_EDRAM"},
};

uint32_t log2_ceil(uint32_t v) {
    uint32_t r = 0;
    while ((1u << r) < v) ++r;
    return r;
}
uint32_t log2_exact(uint32_t v) {
    uint32_t r = 0;
    while ((1u << r) < v) ++r;
    return r;
}

// XGAddress2DTiledOffset: byte offset of block (x, y) in a tiled region `pitch` blocks wide.
inline uint32_t tiled_offset_2d(uint32_t x, uint32_t y, uint32_t pitch, uint32_t log_bpb) {
    uint32_t macro = ((x >> 5) + (y >> 5) * (pitch >> 5)) << (log_bpb + 7);
    uint32_t micro = ((x & 7) + ((y & 0xE) << 2)) << log_bpb;
    uint32_t off = macro + ((micro & ~0xFu) << 1) + (micro & 0xF) + ((y & 1) << 4);
    return ((off & ~0x1FFu) << 3) + ((y & 16) << 7) + ((off & 0x1C0) << 2) + (((((y & 8) >> 2) + (x >> 3)) & 3) << 6) +
           (off & 0x3F);
}

// XGAddress3DTiledOffset (Xenia texture_util GetTiledOffset3D, from XGRAPHICS::TileVolume).
inline uint32_t tiled_offset_3d(uint32_t x, uint32_t y, uint32_t z, uint32_t pitch, uint32_t height, uint32_t log_bpb) {
    uint32_t macro_outer = ((y >> 4) + (z >> 2) * (height >> 4)) * (pitch >> 5);
    uint32_t macro = ((((x >> 5) + macro_outer) << (log_bpb + 6)) & 0xFFFFFFFu) << 1;
    uint32_t micro = (((x & 7) + ((y & 6) << 2)) << (log_bpb + 6)) >> 6;
    uint32_t offset_outer = ((y >> 3) + (z >> 2)) & 1;
    uint32_t offset1 = offset_outer + ((((x >> 3) + (offset_outer << 1)) & 3) << 1);
    uint32_t offset2 = ((macro + (micro & ~15u)) << 1) + (micro & 15) + ((z & 3) << (log_bpb + 6)) + ((y & 1) << 4);
    uint32_t address = (offset1 & 1) << 3;
    address += (offset2 >> 6) & 7;
    address <<= 3;
    address += offset1 & ~1u;
    address <<= 2;
    address += offset2 & ~511u;
    address <<= 3;
    address += offset2 & 63;
    return address;
}

// Texel offset of a mip level inside the packed mip tail (Xenia GetPackedMipOffset, 2D).
bool packed_mip_offset(uint32_t width, uint32_t height, uint32_t mip, uint32_t* x, uint32_t* y) {
    uint32_t lw = log2_ceil(width), lh = log2_ceil(height), ls = std::min(lw, lh);
    *x = *y = 0;
    if (ls > 4 + mip) return false;
    uint32_t base = ls > 4 ? ls - 4 : 0, pm = mip - base;
    if (pm < 3) {
        if (lw > lh) *y = 16u >> pm;
        else *x = 16u >> pm;
    } else {
        if (lw > lh) *x = (1u << (lw - base)) >> (pm - 2);
        else *y = (1u << (lh - base)) >> (pm - 2);
    }
    return true;
}

} // namespace

const XenosFormatInfo& xenos_format_info(uint32_t gpu_format) { return kFormats[gpu_format & 63]; }

XenosTexture XenosTexture::decode(const uint32_t f[6]) {
    XenosTexture t;
    for (int i = 0; i < 6; ++i) t.d[i] = f[i];
    const uint32_t d0 = f[0], d1 = f[1], d2 = f[2], d3 = f[3], d4 = f[4], d5 = f[5];
    t.tiled = (d0 >> 31) != 0;
    t.pitch_texels = ((d0 >> 22) & 0x1FF) * 32;
    t.gpu_format = d1 & 0x3F;
    t.endian = (d1 >> 6) & 3;
    t.stacked = ((d1 >> 10) & 1) != 0;
    t.base_id = d1 >> 12;
    t.dimension = (d5 >> 9) & 3;
    t.packed_mips = ((d5 >> 11) & 1) != 0;
    t.mip_pages = d5 >> 12;
    switch (t.dimension) {
    case kXDim1D:
        t.width = (d2 & 0xFFFFFF) + 1;
        break;
    case kXDim3D:
        t.width = (d2 & 0x7FF) + 1;
        t.height = ((d2 >> 11) & 0x7FF) + 1;
        t.depth = ((d2 >> 22) & 0x3FF) + 1;
        break;
    default:
        t.width = (d2 & 0x1FFF) + 1;
        t.height = ((d2 >> 13) & 0x1FFF) + 1;
        if (t.dimension == kXDimCube) t.array_size = 6;
        else if (t.stacked) t.array_size = ((d2 >> 26) & 0x3F) + 1;
        break;
    }
    t.min_mip = (d4 >> 2) & 0xF;
    t.levels = ((d4 >> 6) & 0xF) + 1;
    // Texture::GetFormat (rwgtexture.cpp:655): D3DFORMAT = texture format | endian << 6 |
    // tiled << 8 | signs << 9 | number format << 17 | swizzle << 18
    const uint32_t signs = (d0 >> 2) & 0xFF, numfmt = d3 & 1, swizzle = (d3 >> 1) & 0xFFF;
    t.pixel_format = t.gpu_format | (t.endian << 6) | (uint32_t(t.tiled) << 8) | (signs << 9) | (numfmt << 17) | (swizzle << 18);
    return t;
}

uint32_t XenosTexture::rw4_type() const {
    switch (dimension) {
    case kXDim1D: return RW4_TEXTURE_1D;
    case kXDim3D: return RW4_TEXTURE_3D;
    case kXDimCube: return RW4_TEXTURE_CUBE;
    default: return stacked ? RW4_TEXTURE_2D_ARRAY : RW4_TEXTURE_2D;
    }
}

std::string XenosTexture::describe() const {
    static const char* const dims[4] = {"1D", "2D", "3D", "cube"};
    return strf("%s %s%s fmt %u (%s) endian %u pf 0x%08X %ux%ux%u array %u mips %u%s pitch %u mip page %u", dims[dimension],
                stacked ? "stacked " : "", tiled ? "tiled" : "linear", gpu_format, xenos_format_info(gpu_format).name, endian,
                pixel_format, width, height, depth, array_size, levels, packed_mips ? " packed" : "", pitch_texels, mip_pages);
}

XenosLayout xenos_layout(const XenosTexture& t) {
    const XenosFormatInfo& fi = xenos_format_info(t.gpu_format);
    if (!fi.bytes_per_block) throw Error(strf("texture format %u (%s) has no known storage layout", t.gpu_format, fi.name));
    if (t.dimension == kXDim1D) throw Error("1D textures are not handled (none ship)");
    if (t.dimension == kXDim3D && (t.levels > 1 || !t.tiled))
        throw Error("3D textures with mip levels or linear storage are not handled (none ship)");
    if (t.stacked) throw Error("stacked (array) textures are not handled (none ship)");
    const uint32_t bw = fi.block_w, bh = fi.block_h, bpb = fi.bytes_per_block;
    const uint32_t lw = log2_ceil(t.width), lh = log2_ceil(t.height), ls = std::min(lw, lh);
    const uint32_t packed_level = t.packed_mips ? (ls > 4 ? ls - 4 : 0) : 0xFFFFFFFFu;
    const uint32_t slices = t.array_size;

    // storage region of a surface of w x h texels
    auto region = [&](uint32_t w, uint32_t h, bool base, XenosLevelLoc* loc) -> uint64_t {
        uint32_t wb = std::max(1u, (w + bw - 1) / bw), hb = std::max(1u, (h + bh - 1) / bh);
        uint32_t pitch;
        if (t.tiled) {
            pitch = align_up(wb, 32);
        } else {
            uint32_t pb = base && t.pitch_texels ? std::max(wb, t.pitch_texels / bw) : wb;
            pitch = align_up(pb * bpb, 256) / bpb;
        }
        loc->pitch_blocks = pitch;
        loc->rows_blocks = t.tiled ? align_up(hb, 32) : hb;
        const uint32_t depth = t.dimension == kXDim3D ? align_up(t.depth, 4) : 1;
        return align_up64(uint64_t(pitch) * loc->rows_blocks * bpb * depth, 4096);
    };
    auto level_blocks = [&](uint32_t lv, XenosLevelLoc* loc) {
        uint32_t w = std::max(1u, t.width >> lv), h = std::max(1u, t.height >> lv);
        loc->w_blocks = std::max(1u, (w + bw - 1) / bw);
        loc->h_blocks = std::max(1u, (h + bh - 1) / bh);
    };

    XenosLayout out;
    out.levels.resize(t.levels);
    // base level
    XenosLevelLoc base;
    const uint64_t base_size = region(t.width, t.height, true, &base);
    base.offset = 0;
    base.face_stride = base_size;
    level_blocks(0, &base);
    base.depth = t.dimension == kXDim3D ? t.depth : 1;
    if (packed_level == 0) {
        uint32_t x, y;
        packed_mip_offset(t.width, t.height, 0, &x, &y);
        base.x_blocks = x / bw;
        base.y_blocks = y / bh;
        base.packed = true;
    }
    out.levels[0] = base;
    out.extent = base_size * slices;
    if (t.levels == 1) return out;
    if (packed_level == 0) {
        // the whole chain is one mip tail in the base region
        if (t.mip_pages) throw Error("texture whose level 0 is in the mip tail has a mip page (no shipped case)");
        for (uint32_t lv = 1; lv < t.levels; ++lv) {
            XenosLevelLoc loc = base;
            uint32_t x, y;
            packed_mip_offset(t.width, t.height, lv, &x, &y);
            loc.x_blocks = x / bw;
            loc.y_blocks = y / bh;
            level_blocks(lv, &loc);
            out.levels[lv] = loc;
        }
        return out;
    }

    // mip chain: after the base unless the header gives its page
    uint64_t pos = t.mip_pages ? uint64_t(t.mip_pages) * 4096 : base_size * slices;
    XenosLevelLoc tail;       // the packed tail region, once placed
    bool have_tail = false;
    for (uint32_t lv = 1; lv < t.levels; ++lv) {
        XenosLevelLoc loc;
        if (lv >= packed_level) {
            if (!have_tail) {
                // the tail region is sized like level packed_level of the power-of-two chain
                uint64_t size = region(std::max(1u, (1u << lw) >> packed_level), std::max(1u, (1u << lh) >> packed_level), false, &tail);
                tail.offset = pos;
                tail.face_stride = size;
                pos += size * slices;
                have_tail = true;
            }
            loc = tail;
            uint32_t x, y;
            packed_mip_offset(t.width, t.height, lv, &x, &y);
            loc.x_blocks = x / bw;
            loc.y_blocks = y / bh;
            loc.packed = true;
        } else {
            uint64_t size = region(std::max(1u, (1u << lw) >> lv), std::max(1u, (1u << lh) >> lv), false, &loc);
            loc.offset = pos;
            loc.face_stride = size;
            pos += size * slices;
        }
        level_blocks(lv, &loc);
        out.levels[lv] = loc;
    }
    out.extent = std::max(out.extent, pos);
    return out;
}

void xenos_swap_block(uint8_t* p, size_t n, uint32_t endian) {
    switch (endian) {
    case 1:
        for (size_t i = 0; i + 1 < n; i += 2) std::swap(p[i], p[i + 1]);
        break;
    case 2:
        for (size_t i = 0; i + 3 < n; i += 4) {
            std::swap(p[i], p[i + 3]);
            std::swap(p[i + 1], p[i + 2]);
        }
        break;
    case 3:
        for (size_t i = 0; i + 3 < n; i += 4) {
            std::swap(p[i], p[i + 2]);
            std::swap(p[i + 1], p[i + 3]);
        }
        break;
    default: break;
    }
}

namespace {

// ---- transcodes of the formats no host API has (docs/design_render_pc.md 2.2, column C)

// CTX1: 2-channel DXT1-like block {u16 colour0, u16 colour1, 4 x u8 2-bit indices}, always the
// four-colour mode; in a colour word X is the high byte, Y the low byte. -> R8G8.
void ctx1_to_rg8(const uint8_t* blocks, uint32_t wb, uint32_t hb, uint32_t w, uint32_t h, std::vector<uint8_t>* out) {
    size_t base = out->size();
    out->resize(base + size_t(w) * h * 2);
    uint8_t* dst = out->data() + base;
    for (uint32_t by = 0; by < hb; ++by) {
        for (uint32_t bx = 0; bx < wb; ++bx) {
            const uint8_t* b = blocks + (size_t(by) * wb + bx) * 8;
            uint32_t c0 = le16(b), c1 = le16(b + 2);
            uint32_t pal[4][2];
            pal[0][0] = c0 >> 8; pal[0][1] = c0 & 0xFF;
            pal[1][0] = c1 >> 8; pal[1][1] = c1 & 0xFF;
            for (int k = 0; k < 2; ++k) {
                pal[2][k] = (2 * pal[0][k] + pal[1][k] + 1) / 3;
                pal[3][k] = (pal[0][k] + 2 * pal[1][k] + 1) / 3;
            }
            for (uint32_t py = 0; py < 4; ++py) {
                uint32_t y = by * 4 + py;
                if (y >= h) break;
                uint32_t bits = b[4 + py];
                for (uint32_t px = 0; px < 4; ++px) {
                    uint32_t x = bx * 4 + px;
                    if (x >= w) break;
                    uint32_t idx = (bits >> (2 * px)) & 3;
                    dst[(size_t(y) * w + x) * 2] = uint8_t(pal[idx][0]);
                    dst[(size_t(y) * w + x) * 2 + 1] = uint8_t(pal[idx][1]);
                }
            }
        }
    }
}

// DXT3A: the explicit 4-bit alpha block of DXT3 on its own. -> R8.
void dxt3a_to_r8(const uint8_t* blocks, uint32_t wb, uint32_t hb, uint32_t w, uint32_t h, std::vector<uint8_t>* out) {
    size_t base = out->size();
    out->resize(base + size_t(w) * h);
    uint8_t* dst = out->data() + base;
    for (uint32_t by = 0; by < hb; ++by) {
        for (uint32_t bx = 0; bx < wb; ++bx) {
            const uint8_t* b = blocks + (size_t(by) * wb + bx) * 8;
            for (uint32_t py = 0; py < 4; ++py) {
                uint32_t y = by * 4 + py;
                if (y >= h) break;
                uint32_t row = le16(b + py * 2);
                for (uint32_t px = 0; px < 4; ++px) {
                    uint32_t x = bx * 4 + px;
                    if (x >= w) break;
                    dst[size_t(y) * w + x] = uint8_t(((row >> (4 * px)) & 0xF) * 17);
                }
            }
        }
    }
}

enum class Store { Native, Ctx1, Dxt3a };

} // namespace

TextureData xenos_to_pc_data(const XenosTexture& t, const uint8_t* pixels, size_t n, bool swapped) {
    const XenosFormatInfo& fi = xenos_format_info(t.gpu_format);
    const RePcPixelFormatInfo* pf = RePcFindPixelFormat(t.pixel_format);
    if (!pf) throw Error(strf("PixelFormat 0x%08X is not in re_pc_format_tables.h (%s)", t.pixel_format, t.describe().c_str()));
    if (pf->handling == RE_PF_UNSUPPORTED || pf->handling == RE_PF_TARGET || pf->handling == RE_PF_DEPTH || !pf->dxgi)
        throw Error(strf("PixelFormat 0x%08X (%s) cannot be a stored texture", t.pixel_format, pf->name));
    Store store = Store::Native;
    uint32_t out_bw = fi.block_w, out_bh = fi.block_h, out_bpb = fi.bytes_per_block;
    if (pf->handling == RE_PF_TRANSCODE) {
        if (t.gpu_format == 60) { store = Store::Ctx1; out_bw = out_bh = 1; out_bpb = 2; }
        else if (t.gpu_format == 58) { store = Store::Dxt3a; out_bw = out_bh = 1; out_bpb = 1; }
        else throw Error(strf("PixelFormat 0x%08X (%s) needs a transcode the converter does not have (no shipped texture uses it)",
                              t.pixel_format, pf->name));
    }
    if (t.min_mip != 0) throw Error(strf("texture with MinMipLevel %u", t.min_mip));

    const XenosLayout lay = xenos_layout(t);
    const uint32_t bpb = fi.bytes_per_block, log_bpb = log2_exact(bpb);
    if ((1u << log_bpb) != bpb) throw Error("block size is not a power of two");

    const bool volume = t.dimension == kXDim3D;
    if (volume && store != Store::Native) throw Error("transcoded 3D texture");
    TextureData img;
    img.dxgi = pf->dxgi;
    std::vector<uint8_t>& o = img.bytes;
    o.clear();
    std::vector<uint8_t> level;
    for (uint32_t slice = 0; slice < t.array_size; ++slice) {
        for (uint32_t lv = 0; lv < t.levels; ++lv) {
            const XenosLevelLoc& L = lay.levels[lv];
            const uint64_t reg = L.offset + uint64_t(slice) * L.face_stride;
            level.resize(size_t(L.w_blocks) * L.h_blocks * L.depth * bpb);
            uint8_t* dst = level.data();
            for (uint32_t z = 0; z < L.depth; ++z) {
                for (uint32_t y = 0; y < L.h_blocks; ++y) {
                    for (uint32_t x = 0; x < L.w_blocks; ++x, dst += bpb) {
                        uint64_t off = reg;
                        if (volume) off += tiled_offset_3d(x, y, z, L.pitch_blocks, L.rows_blocks, log_bpb);
                        else if (t.tiled) off += tiled_offset_2d(x + L.x_blocks, y + L.y_blocks, L.pitch_blocks, log_bpb);
                        else off += (uint64_t(y + L.y_blocks) * L.pitch_blocks + x + L.x_blocks) * bpb;
                        if (off + bpb > n)
                            throw Error(strf("level %u slice %u reads 0x%llX past the pixel block end 0x%zX (%s)", lv, slice,
                                             (unsigned long long)off, n, t.describe().c_str()));
                        memcpy(dst, pixels + off, bpb);
                    }
                }
            }
            if (!swapped) xenos_swap_block(level.data(), level.size(), t.endian);
            const uint32_t w = std::max(1u, t.width >> lv), h = std::max(1u, t.height >> lv);
            switch (store) {
            case Store::Native: o.insert(o.end(), level.begin(), level.end()); break;
            case Store::Ctx1: ctx1_to_rg8(level.data(), L.w_blocks, L.h_blocks, w, h, &o); break;
            case Store::Dxt3a: dxt3a_to_r8(level.data(), L.w_blocks, L.h_blocks, w, h, &o); break;
            }
        }
    }

    // the ABI's size rule (rw4w32_abi.h, Rw4TextureLevelSize over the PC D3DFORMAT) must give
    // exactly what was written
    const Rw4TextureFormatMap* fm = Rw4FindTextureFormatByXbox(t.pixel_format);
    if (!fm || fm->dxgi != pf->dxgi) throw Error(strf("PixelFormat 0x%08X has no matching PC D3DFORMAT row", t.pixel_format));
    uint64_t want = 0;
    for (uint32_t slice = 0; slice < t.array_size; ++slice)
        for (uint32_t lv = 0; lv < t.levels; ++lv) want += Rw4TextureLevelSize(fm->d3d, t.width, t.height, volume ? t.depth : 1, lv);
    if (want != o.size())
        throw Error(strf("texture data is 0x%zX bytes, the ABI size rule says 0x%llX (D3DFORMAT 0x%X)", o.size(), (unsigned long long)want, fm->d3d));
    img.d3d = fm->d3d;
    (void)out_bw;
    (void)out_bh;
    (void)out_bpb;
    return img;
}

} // namespace sk8
