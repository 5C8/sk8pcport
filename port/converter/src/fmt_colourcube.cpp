// Colour-grading cubes (data/colourcubes/cc_*.rgb in miscboot.big): 32x32x32 RGB, 98,304 bytes, no header.
//
// Reader: sk8/code/render/PostProcessor.cpp PostFX::LoadColourCubes (raw SyncLoad) ->
// ColourCubeManager::SetData -> colourcube::Blender (copies / blends the cubes element by element into
// the locked 32x32x32 A8R8G8B8 Texture3D) -> uberPostFX_PS samples the volume (tint_texture) at
// (G, 1 - R, B) of the scene colour.
//
// Xbox file: the texels in the Xenos 3D-tiled order of that volume, bytes B, G, R (the console blender
// works element-wise and the console texture is tiled the same way, so nothing ever untiled them).
// The grading of input (R, G, B) (0..31) sits at calc_offset32(R, G, B) below, from the Skate colour-cube
// editor (Skate-Colourcube-Editor sk8_xbox_cc.py; verified: cc_danny decodes to the identity
// within 0.5/255 mean, the other cubes to moderate grades, against ~62/255 read linearly).
//
// PC file: the texels in the linear order of the PC volume (x fastest, then y, then z), texel (x, y, z)
// = the grading of R = 31 - y, G = x, B = z (the shader's lookup), bytes R, G, B: the PC blender writes
// source bytes s0 s1 s2 of a texel to destination bytes 2 1 0 (+ alpha 3), i.e. B8G8R8A8 memory with
// R = s0 (measured with the PC colourcube library).
#include "fmt_util.h"

#include <cmath>
#include <cstring>

namespace sk8 {

namespace {

const unsigned kSize = 32;
const size_t kBytes = size_t(kSize) * kSize * kSize * 3;

// sk8_xbox_cc.py calc_offset32(z, x, y): called with (R, G, B).
unsigned calc_offset32(unsigned z, unsigned x, unsigned y) {
    y = kSize - 1 - y;
    auto b = [](unsigned v, unsigned n) { return (v >> n) & 1u; };
    return (b(z, 4) << 14) | (b(z, 3) << 13) | (b(z, 2) << 12) | (b(y, 4) << 11) | (b(z, 1) << 10) |
           ((b(z, 2) << 9) ^ (b(y, 3) << 9)) | (b(z, 0) << 8) | (b(y, 2) << 7) | (b(y, 1) << 6) |
           ((b(z, 2) << 5) ^ (b(y, 3) << 5) ^ (b(x, 4) << 5)) | (b(x, 3) << 4) | (b(x, 2) << 3) | (b(y, 0) << 2) |
           (b(x, 1) << 1) | b(x, 0);
}

// PS3 file (docs/DECISIONS.md 2026-11-19, docs/ps3_source.md): the same cube in Z-curve order, bytes B, G, R; the
// grading of (R, G, B) sits at the index with bit 3i+2 = bit i of R, 3i = bit i of G, 3i+1 = bit i of 31 - B
// (sk8_ps3_cc.py z_curve_index; verified: the PS3 cc_danny decodes to the identity within 0.47/255 mean).
unsigned ps3_offset32(unsigned r, unsigned g, unsigned bl) {
    unsigned o = 0;
    for (unsigned i = 0; i < 5; ++i)
        o |= (((r >> i) & 1u) << (3 * i + 2)) | (((g >> i) & 1u) << (3 * i)) | ((((kSize - 1 - bl) >> i) & 1u) << (3 * i + 1));
    return o;
}

unsigned src_offset32(unsigned r, unsigned g, unsigned bl) {
    return file_conv_config().platform == SourcePlatform::PS3 ? ps3_offset32(r, g, bl) : calc_offset32(r, g, bl);
}

size_t pc_index(unsigned r, unsigned g, unsigned bl) {
    const unsigned x = g, y = kSize - 1 - r, z = bl;
    return ((size_t(z) * kSize + y) * kSize + x) * 3;
}

bool cc_match(const std::string& rel, const std::string& lower_name, const std::string& ext, const uint8_t*, size_t n) {
    (void)rel;
    return ext == ".rgb" && n >= 0 && lower_name.compare(0, 3, "cc_") == 0;
}

FileConvResult cc_convert(const FileConvInput& in) {
    const std::vector<uint8_t>& d = *in.data;
    if (d.size() != kBytes) return fmt_pending(strf("colour cube: %zu bytes, expected %zu", d.size(), kBytes));
    std::vector<uint8_t> out(kBytes);
    double err = 0;
    for (unsigned r = 0; r < kSize; ++r)
        for (unsigned g = 0; g < kSize; ++g)
            for (unsigned bl = 0; bl < kSize; ++bl) {
                const size_t s = size_t(src_offset32(r, g, bl)) * 3, o = pc_index(r, g, bl);
                out[o + 0] = d[s + 2];   // R
                out[o + 1] = d[s + 1];   // G
                out[o + 2] = d[s + 0];   // B
                err += (std::fabs(d[s + 2] - r * 255.0 / 31) + std::fabs(d[s + 1] - g * 255.0 / 31) +
                        std::fabs(d[s + 0] - bl * 255.0 / 31)) / 3;
            }
    return fmt_converted(std::move(out), strf("untiled (%s -> linear, BGR -> RGB); mean |grade - identity| %.1f/255",
                                              file_conv_config().platform == SourcePlatform::PS3 ? "PS3 Z-curve" : "Xenos 3D tiling",
                                              err / (kSize * kSize * kSize)));
}

std::string cc_verify(const FileConvInput& in, const FileConvResult& r) {
    if (r.out.size() != kBytes) return "size";
    const std::vector<uint8_t>& d = *in.data;
    for (unsigned rr = 0; rr < kSize; ++rr)
        for (unsigned g = 0; g < kSize; ++g)
            for (unsigned bl = 0; bl < kSize; ++bl) {
                const size_t s = size_t(src_offset32(rr, g, bl)) * 3, o = pc_index(rr, g, bl);
                if (r.out[o] != d[s + 2] || r.out[o + 1] != d[s + 1] || r.out[o + 2] != d[s]) return "texel differs";
            }
    return "";
}

} // namespace

void register_fmt_colourcube() {
    register_file_format({"colourcube", "colour-grading cube (.rgb): Xenos 3D-tiled (PS3: Z-curve) BGR -> linear RGB in the PC volume's order",
                          "sk8/code/render/PostProcessor.cpp LoadColourCubes, colourcube/blend.cpp, uberpostfx_ps; colourcube-v1",
                          cc_match, cc_convert, cc_verify});
}

} // namespace sk8
