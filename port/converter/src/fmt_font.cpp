// Bitmap fonts (.gfn, "FntG"): data/fonts/*.gfn in miscboot.big.
//
// Reader: sk8/code/render/font/font.cpp:186-470 (cFont::LoadFont -> LinkFont, DownloadTexture,
// DownloadTexture_L8 / _ARGB8888, tShape_data); structs sk8/code/render/RenderView.h:410-477.
// Every field is read with a raw cast, so the Xbox file is big-endian:
//   tFontHeader   {s8 id[4]; int size; short version; short num; int flags; s8 xcenter, ycenter,
//                  ascent, descent; int chartbl, kerntbl, shape}            (32 bytes)
//   tCharTbl      {u16 index; u8 width, height; u16 u, v; s8 advance, xoffset, yoffset; u8 pad} (12)
//   tShape        {u32 type:8, next:24; short width, height, centerx, centery;
//                  int shapex:12; u32 referenced:1, swizzled:1, transposed:1, reserved:1;
//                  int shapey:12; u32 mipmaps:4}                                (16)
//   texels        width*height bytes (type 25, L8) or u16 (A1R5G5B5 / A4R4G4B4), tile order.
// The game reads the header, the character table, the shape header and the texels, nothing else
// (LinkFont never reads the kerning table; the extended header words between the header and the
// character table and the FSH attachments behind the texels are never read). The converter
// therefore writes a fresh PC file with exactly those parts, little-endian, and the two bit-field
// words of tShape re-packed for the PC compilers' low-bit-first allocation (the Xbox compiler
// allocates from the top bit: `type` is the top byte of the big-endian word).
// Output layout: header, character table at 0x20, shape at the next 16-byte boundary, texels;
// kerntbl = 0, tShape::next = 0 (last block), referenced = 0 (texels follow the shape header).
#include "fmt_util.h"

#include <cstring>

namespace sk8 {

namespace {

const int kShapeType8Bit = 25;    // font.cpp:38

struct Glyph {
    uint16_t index, u, v;
    uint8_t width, height, pad;
    int8_t advance, xoffset, yoffset;
    bool operator==(const Glyph& o) const {
        return index == o.index && u == o.u && v == o.v && width == o.width && height == o.height && pad == o.pad &&
               advance == o.advance && xoffset == o.xoffset && yoffset == o.yoffset;
    }
};
struct Shape {
    unsigned type = 0;
    int next = 0;
    int16_t width = 0, height = 0, centerx = 0, centery = 0;
    int shapex = 0, shapey = 0;
    unsigned referenced = 0, swizzled = 0, transposed = 0, reserved = 0, mipmaps = 0;
};
struct Font {
    uint8_t id[4];
    int32_t size = 0, flags = 0;
    int16_t version = 0, num = 0;
    int8_t xcenter = 0, ycenter = 0, ascent = 0, descent = 0;
    int32_t chartbl = 0, kerntbl = 0, shape_off = 0;
    std::vector<Glyph> glyphs;
    Shape shape;
    std::vector<uint16_t> texels;     // L8 values or 16-bit texels, host values
};

int sext(uint32_t v, unsigned bits) { return int(v << (32 - bits)) >> (32 - bits); }

// Parses a font as the game reads it. `xbox`: big-endian, top-bit-first bit-fields; else the PC
// form (little-endian, low-bit-first).
Font parse(const std::vector<uint8_t>& d, bool xbox) {
    Bytes b(d.data(), d.size(), xbox ? kBig : kLittle);
    Font f;
    if (d.size() < 32 || memcmp(d.data(), "FntG", 4)) throw Error("no FntG header");
    memcpy(f.id, d.data(), 4);
    f.size = int32_t(b.u32(4));
    f.version = int16_t(b.u16(8));
    f.num = int16_t(b.u16(10));
    f.flags = int32_t(b.u32(12));
    f.xcenter = int8_t(d[16]);
    f.ycenter = int8_t(d[17]);
    f.ascent = int8_t(d[18]);
    f.descent = int8_t(d[19]);
    f.chartbl = int32_t(b.u32(20));
    f.kerntbl = int32_t(b.u32(24));
    f.shape_off = int32_t(b.u32(28));
    if (f.version < 200) throw Error(strf("version %d < 200 (font.cpp:200 asserts)", f.version));
    if (f.num <= 0 || f.chartbl < 32 || uint64_t(f.chartbl) + uint64_t(f.num) * 12 > d.size())
        throw Error(strf("character table (%d entries at 0x%X) out of range", f.num, f.chartbl));
    for (int i = 0; i < f.num; ++i) {
        const size_t o = size_t(f.chartbl) + size_t(i) * 12;
        Glyph g;
        g.index = b.u16(o);
        g.width = d[o + 2];
        g.height = d[o + 3];
        g.u = b.u16(o + 4);
        g.v = b.u16(o + 6);
        g.advance = int8_t(d[o + 8]);
        g.xoffset = int8_t(d[o + 9]);
        g.yoffset = int8_t(d[o + 10]);
        g.pad = d[o + 11];
        f.glyphs.push_back(g);
    }
    if (f.shape_off < 32 || uint64_t(f.shape_off) + 16 > d.size()) throw Error(strf("shape offset 0x%X out of range", f.shape_off));
    const size_t s = size_t(f.shape_off);
    const uint32_t w0 = b.u32(s), w1 = b.u32(s + 12);
    Shape& sh = f.shape;
    if (xbox) {
        sh.type = w0 >> 24;
        sh.next = sext(w0 & 0xFFFFFF, 24);
        sh.shapex = sext(w1 >> 20, 12);
        sh.referenced = (w1 >> 19) & 1;
        sh.swizzled = (w1 >> 18) & 1;
        sh.transposed = (w1 >> 17) & 1;
        sh.reserved = (w1 >> 16) & 1;
        sh.shapey = sext((w1 >> 4) & 0xFFF, 12);
        sh.mipmaps = w1 & 0xF;
    } else {
        sh.type = w0 & 0xFF;
        sh.next = sext(w0 >> 8, 24);
        sh.shapex = sext(w1 & 0xFFF, 12);
        sh.referenced = (w1 >> 12) & 1;
        sh.swizzled = (w1 >> 13) & 1;
        sh.transposed = (w1 >> 14) & 1;
        sh.reserved = (w1 >> 15) & 1;
        sh.shapey = sext((w1 >> 16) & 0xFFF, 12);
        sh.mipmaps = w1 >> 28;
    }
    sh.width = int16_t(b.u16(s + 4));
    sh.height = int16_t(b.u16(s + 6));
    sh.centerx = int16_t(b.u16(s + 8));
    sh.centery = int16_t(b.u16(s + 10));
    if (sh.referenced) throw Error("referenced shape (texels elsewhere): no shipped font has one, layout not handled");
    if (sh.width <= 0 || sh.height <= 0 || sh.width > 4096 || sh.height > 4096) throw Error(strf("shape size %dx%d", sh.width, sh.height));
    const size_t n = size_t(sh.width) * size_t(sh.height), bpp = sh.type == kShapeType8Bit ? 1 : 2;
    if (s + 16 + n * bpp > d.size()) throw Error("texels run past the end of the file");
    f.texels.resize(n);
    for (size_t i = 0; i < n; ++i) f.texels[i] = bpp == 1 ? d[s + 16 + i] : b.u16(s + 16 + 2 * i);
    return f;
}

std::vector<uint8_t> build_pc(const Font& f) {
    const size_t ct = 32, sh = align_up(uint32_t(ct + f.glyphs.size() * 12), 16);
    const size_t bpp = f.shape.type == kShapeType8Bit ? 1 : 2;
    std::vector<uint8_t> o(sh + 16 + f.texels.size() * bpp, 0);
    memcpy(o.data(), f.id, 4);
    put_le32(&o[4], uint32_t(o.size()));
    put_le16(&o[8], uint16_t(f.version));
    put_le16(&o[10], uint16_t(f.num));
    put_le32(&o[12], uint32_t(f.flags));
    o[16] = uint8_t(f.xcenter);
    o[17] = uint8_t(f.ycenter);
    o[18] = uint8_t(f.ascent);
    o[19] = uint8_t(f.descent);
    put_le32(&o[20], uint32_t(ct));
    put_le32(&o[24], 0);
    put_le32(&o[28], uint32_t(sh));
    for (size_t i = 0; i < f.glyphs.size(); ++i) {
        uint8_t* p = &o[ct + 12 * i];
        const Glyph& g = f.glyphs[i];
        put_le16(p, g.index);
        p[2] = g.width;
        p[3] = g.height;
        put_le16(p + 4, g.u);
        put_le16(p + 6, g.v);
        p[8] = uint8_t(g.advance);
        p[9] = uint8_t(g.xoffset);
        p[10] = uint8_t(g.yoffset);
        p[11] = g.pad;
    }
    const Shape& s = f.shape;
    uint8_t* p = &o[sh];
    put_le32(p, (s.type & 0xFF) | (0u << 8));       // next = 0: last block
    put_le16(p + 4, uint16_t(s.width));
    put_le16(p + 6, uint16_t(s.height));
    put_le16(p + 8, uint16_t(s.centerx));
    put_le16(p + 10, uint16_t(s.centery));
    put_le32(p + 12, (uint32_t(s.shapex) & 0xFFF) | (s.referenced << 12) | (s.swizzled << 13) | (s.transposed << 14) | (s.reserved << 15) |
                         ((uint32_t(s.shapey) & 0xFFF) << 16) | (s.mipmaps << 28));
    for (size_t i = 0; i < f.texels.size(); ++i) {
        if (bpp == 1) p[16 + i] = uint8_t(f.texels[i]);
        else put_le16(p + 16 + 2 * i, f.texels[i]);
    }
    return o;
}

std::string plausible(const Font& f) {
    if (f.glyphs.empty()) return "no glyphs";
    int prev = -1;
    for (size_t i = 0; i < f.glyphs.size(); ++i) {
        const Glyph& g = f.glyphs[i];
        if (int(g.index) <= prev) return strf("glyph %zu: code 0x%X not ascending", i, g.index);
        prev = g.index;
        if (g.u + g.width > f.shape.width || g.v + g.height > f.shape.height)
            return strf("glyph %zu (0x%X): rect %u,%u %ux%u outside the %dx%d page", i, g.index, g.u, g.v, g.width, g.height, f.shape.width, f.shape.height);
    }
    if (f.shape.type == kShapeType8Bit) {
        for (uint16_t t : f.texels)
            if (2 * t + 1 > 255) return "L8 texel above 127 (font.cpp:285 asserts)";
    }
    return "";
}

bool font_match(const std::string&, const std::string&, const std::string& ext, const uint8_t* h, size_t n) {
    return ext == ".gfn" && n >= 4 && memcmp(h, "FntG", 4) == 0;
}

FileConvResult font_convert(const FileConvInput& in) {
    Font f;
    try {
        f = parse(*in.data, true);
    } catch (const std::exception& e) {
        return fmt_pending(std::string("font: ") + e.what());
    }
    std::string p = plausible(f);
    if (!p.empty()) return fmt_pending("font: " + p);
    return fmt_converted(build_pc(f), strf("rebuilt: %d glyphs, %dx%d %s page; kerning table and FSH attachments dropped (never read)",
                                          f.num, f.shape.width, f.shape.height, f.shape.type == kShapeType8Bit ? "L8" : "16-bit"));
}

std::string font_verify(const FileConvInput& in, const FileConvResult& r) {
    const Font a = parse(*in.data, true), b = parse(r.out, false);
    if (memcmp(a.id, b.id, 4) || a.version != b.version || a.num != b.num || a.flags != b.flags || a.xcenter != b.xcenter ||
        a.ycenter != b.ycenter || a.ascent != b.ascent || a.descent != b.descent)
        return "header values differ";
    if (!(a.glyphs == b.glyphs)) return "character table differs";
    const Shape &x = a.shape, &y = b.shape;
    if (x.type != y.type || x.width != y.width || x.height != y.height || x.centerx != y.centerx || x.centery != y.centery ||
        x.shapex != y.shapex || x.shapey != y.shapey || x.referenced != y.referenced || x.swizzled != y.swizzled ||
        x.transposed != y.transposed || x.reserved != y.reserved || x.mipmaps != y.mipmaps)
        return "shape header differs";
    if (a.texels != b.texels) return "texels differ";
    if (uint32_t(b.size) != r.out.size()) return "size field";
    return plausible(b);
}

} // namespace

void register_fmt_font() {
    register_file_format({"font", "bitmap font (FntG): rebuilt little-endian with the parts the game reads, tShape bit-fields re-packed",
                          "sk8/code/render/font/font.cpp:186-470, RenderView.h:410-477; font-v1", font_match, font_convert, font_verify});
}

} // namespace sk8
