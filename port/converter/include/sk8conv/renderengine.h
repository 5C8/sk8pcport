// renderengine lane: Texture, VertexDescriptor, VertexBuffer, IndexBuffer and the GPU data
// (PHYSICAL base resource blocks) they own.
//
// Two layers:
//  1. Swap layer (src/types_renderengine.cpp), registered in the type registry like every other
//     lane: symmetric BE <-> LE swap of the four object types in their Xbox layout, and of the
//     PHYSICAL block each one references (texels by the texture's endian unit, vertices by the
//     paired vertex descriptor, indices by their width). Swap twice = identity.
//  2. PC layout pass (src/renderengine_pc.cpp, renderengine_to_pc): one-way. Rewrites the
//     little-endian Xbox headers into the Rw4* layouts of port/renderengine_pc/include/rw4w32_abi.h
//     and replaces every texture's PHYSICAL block by its raw PC texture data (untiled, mip tail
//     unpacked, no header; layout in rw4w32_abi.h).
//     convert_arena() runs it after a successful swap when the target is RW4w32.
#pragma once
#include "sk8conv/arena.h"
#include "sk8conv/selftest.h"
#include "sk8conv/typedesc.h"

#include <string>
#include <vector>

namespace sk8 {

enum : uint32_t {
    kTypeMeshHelper = 0x00020081,
    kTypeTexture = 0x000200E8,
    kTypeVertexDescriptor = 0x000200E9,
    kTypeVertexBuffer = 0x000200EA,
    kTypeIndexBuffer = 0x000200EB,
    kTypePhysical = 0x00010031,       // Xbox: class 2 PHYSICAL holds all GPU data
    kTypeGpuDataPC = 0x00010030,      // RW4w32: class 1 (DISPOSABLE on the 4-class PC layout, docs/DECISIONS.md)
    kTypeRenderMeshData = 0x00EB0000,
    kTypeRenderBlendShapeData = 0x00EB000E,
};

// ---------------------------------------------------------------- Xenos textures

// GPUDIMENSION
enum { kXDim1D = 0, kXDim2D = 1, kXDim3D = 2, kXDimCube = 3 };

struct XenosFormatInfo {
    uint8_t block_w, block_h, bytes_per_block;   // 0 bytes = not a texture format we know
    const char* name;
};
const XenosFormatInfo& xenos_format_info(uint32_t gpu_format);   // GPUTEXTUREFORMAT 0..63

// The GPUTEXTURE_FETCH_CONSTANT of a D3DBaseTexture (object offset 0x1C), decoded.
struct XenosTexture {
    uint32_t d[6] = {};
    uint32_t gpu_format = 0, endian = 0, pitch_texels = 0;
    bool tiled = false, stacked = false, packed_mips = false;
    uint32_t dimension = kXDim2D;
    uint32_t width = 1, height = 1, depth = 1;   // depth: 3D only
    uint32_t array_size = 1;                     // 6 for a cube, slices of a stacked texture
    uint32_t levels = 1;                         // MaxMipLevel + 1 (Texture::GetNumMipLevels)
    uint32_t min_mip = 0;
    uint32_t base_id = 0;                        // unfixed: arena object id of the pixel data
    uint32_t mip_pages = 0;                      // unfixed: 4 KB pages from the base to the mips
    uint32_t pixel_format = 0;                   // renderengine::PixelFormat (Texture::GetFormat)

    static XenosTexture decode(const uint32_t fetch[6]);
    uint32_t rw4_type() const;                   // Rw4TextureType
    std::string describe() const;
};

// Where a level of one face / slice lives in the Xbox pixel block.
struct XenosLevelLoc {
    uint64_t offset = 0;         // of the level's storage region for face 0
    uint64_t face_stride = 0;    // distance to the same level of the next face / array slice
    uint32_t pitch_blocks = 0;   // storage row pitch
    uint32_t rows_blocks = 0;    // storage rows (tile aligned)
    uint32_t x_blocks = 0, y_blocks = 0;   // position inside the region (packed mip tail)
    uint32_t w_blocks = 0, h_blocks = 0;   // size of the level itself
    uint32_t depth = 1;          // 3D slices of this level
    bool packed = false;
};
struct XenosLayout {
    std::vector<XenosLevelLoc> levels;
    uint64_t extent = 0;         // bytes of the pixel block the layout covers (4 KB granular)
};
XenosLayout xenos_layout(const XenosTexture& t);

// Result of converting one texture's pixel block.
struct TextureData {
    std::vector<uint8_t> bytes;  // raw pixel data, rw4w32_abi.h order (no header)
    uint32_t d3d = 0;            // PC D3DFORMAT stored in Rw4Texture.format
    uint32_t dxgi = 0;
};
// `pixels` = the Xbox pixel block; `swapped` says whether it has already been byte-swapped by
// the texture's endian unit (true after the swap layer ran). Throws sk8::Error on a format the
// converter does not handle or a block too small for the layout.
TextureData xenos_to_pc_data(const XenosTexture& t, const uint8_t* pixels, size_t n, bool swapped);
// bytes of one swap unit for the texture's endian field: 1, 2 or 4 (16in32 is handled apart)
void xenos_swap_block(uint8_t* p, size_t n, uint32_t endian);

// ---------------------------------------------------------------- PS3 (src/ps3_renderengine.cpp)

// A PS3 arena in the Xbox model: VertexDescriptor / VertexBuffer / IndexBuffer and tRMeshData draw parameters
// rewritten to their Xbox layouts (big-endian), vertex data converted to the Xbox element encodings, base resource
// classes 6 -> 5 (GPU data class 5 -> PHYSICAL 2), target xb2. Textures keep their 40-byte PS3 layout: the swap
// layer and renderengine_to_pc convert them (Ps3Texture). Throws on anything it does not know.
void ps3_to_xb2(Arena& a);

struct Ps3TextureFormat {
    uint32_t gcm;                // CELL_GCM_TEXTURE_* without the LN / UN bits
    uint32_t d3d;                // PC D3DFORMAT (Rw4Texture.format)
    uint8_t block, bytes;        // block size in texels (4 = DXT), bytes per block / texel
};
// The PS3 renderengine::Texture (40 bytes, CellGcmTexture based): 0x00 u8 format (| 0x20 linear), 0x01 u8 mip
// levels, 0x02 u8 dimension (2 = 2D, 3 = 3D), 0x03 u8 cube map, 0x04 u32 remap, 0x08 u16 width, 0x0A height,
// 0x0C depth, 0x0E u8 location, 0x10 u32 pitch, 0x14 u32 offset, 0x18 u32 arena object id of the pixel data,
// 0x1C.. 3 more words (2 in content/textures/missingtexture.psg, a 36-byte object).
struct Ps3Texture {
    uint32_t format = 0, levels = 1, dimension = 2, width = 1, height = 1, depth = 1, pitch = 0, base_id = 0;
    bool cube = false, linear = false;
    static Ps3Texture decode(const uint8_t* object, Endian e);
    const Ps3TextureFormat* info() const;     // nullptr: not a format the converter knows
    std::string describe() const;
};
// Bytes of the PS3 pixel data (levels per face, cube faces start 128-aligned, the last is not padded); 0 for an
// unknown format.
uint64_t ps3_texture_data_size(const Ps3Texture& t);
// PS3 pixel data (already swapped by the texel unit for uncompressed formats: A8R8G8B8 bytes B,G,R,A) -> raw PC
// data in the rw4w32_abi.h order: unswizzled, levels packed per face, no face padding. DXT blocks are stored in
// the standard (little-endian) order on the PS3 and are copied.
TextureData ps3_to_pc_data(const Ps3Texture& t, const uint8_t* pixels, size_t n);

// ---------------------------------------------------------------- vertex formats

struct VertexFormatInfo {
    uint32_t format;
    uint8_t size, swap_unit;
    const char* name;
};
const VertexFormatInfo* vertex_format_info(uint32_t xbox_vertex_format);   // nullptr when unknown

struct VertexElement {
    uint16_t stream = 0, offset = 0;
    uint32_t format = 0;
    uint8_t method = 0, usage = 0, usage_index = 0, type = 0;
    uint32_t element_class = 0;
};
struct VertexDecl {
    std::vector<VertexElement> elements;
    std::vector<uint8_t> strides;            // one byte per element slot, as stored
    uint32_t stride_of(uint32_t stream) const { return stream < strides.size() ? strides[stream] : 0; }
    std::string signature(uint32_t stream) const;   // "stride:off=FORMAT/usage+idx,..."
};
// Reads a VertexDescriptor object through a SwapContext (source-order values).
VertexDecl read_vertex_decl(SwapContext& c);
// The byte swaps of one vertex of `stream`: element offset, swap unit, units. False (and *why)
// when an element has an unknown format, does not fit the stride, or overlaps another one with
// a different layout.
struct VertexSwapRun {
    uint32_t offset, unit, count;
};
bool vertex_swap_plan(const VertexDecl& decl, uint32_t stream, std::vector<VertexSwapRun>* runs, std::string* why);
// Swaps `count` vertices of `stride` bytes in place by the elements of `stream`. Bytes of a
// vertex no element covers are left as they are. Returns false (and fills *why) when the
// elements do not fit the stride or overlap.
bool swap_vertices(uint8_t* data, size_t size, const VertexDecl& decl, uint32_t stream, std::string* why);

// ---------------------------------------------------------------- arena passes

// Which vertex descriptor (and which of its streams) a vertex buffer is drawn with, found
// through pegasus tRMeshData {m_pVertexDescriptor, m_pMeshHelper, m_pVertexBuffer}
// (pegasus/rmeshdata.h) and tRBlendShapeData {m_pVertexDescriptor, m_pMeshHelper}
// (rblendshapedata.h): stream s of the descriptor reads vertex buffer s of the mesh helper.
struct VertexBufferUse {
    uint32_t vb_index, vd_index, stream, via_index;   // object indices; via = the pegasus object
};
std::vector<VertexBufferUse> re_vertex_buffer_uses(ArenaSwap& sw);

// One-way: Xbox layout (already little-endian) -> RW4w32 layouts + raw texture data. Throws on anything
// it cannot convert, naming the object. See the top of this file.
struct ReConvertStats {
    float hend3n_max_err = 0;    // largest |DEC3N - HEND3N| per component, in normalized units
    uint64_t hend3n_values = 0;
};
void renderengine_to_pc(Arena& a, ReConvertStats* stats = nullptr);
// HEND3N word (x 11, y 11, z 10 bits, signed normalized) -> DEC3N word (10:10:10, w = 0)
uint32_t hend3n_to_dec3n(uint32_t hend3n, float* max_err);
// true when the arena holds renderengine objects already in the PC layout (RW4_COMMON_PC set).
bool renderengine_is_pc(const Arena& a);
// The RW4w32 target with the PC class set (4 descriptors: GPU data in class 1, type 0x10030) and
// the Xbox -> PC class map. Calls remap_resources when the arena still has the Xbox classes.
const ArenaTarget& renderengine_pc_target();
void renderengine_remap_to_pc(Arena& a);

// ---------------------------------------------------------------- data set tools / tests

struct ReToolOptions {
    unsigned threads = 0;
    ProgressFn progress;
    std::string out_dir;         // re-census: TSVs; re-sample: converted texture objects + data + Xbox dumps
    unsigned sample = 0;         // re-sample: textures per distinct format/type class
};
// Histograms of what ships: texture formats / sizes / mips / types, layout extent check,
// vertex formats and descriptors, buffer pairing, block ownership.
TestResult re_census(const std::string& root, const ReToolOptions& opt);
// Full conversion of every arena's renderengine objects with the other types masked:
// swap twice = identity, PC layout checks (texture metadata, sizes, relayout re-read), block ownership.
TestResult re_test(const std::string& root, const ReToolOptions& opt);
// Vertex sanity statistics per descriptor signature on the converted (little-endian) buffers.
TestResult re_vertex_stats(const std::string& root, const ReToolOptions& opt);
// Writes a sample of converted textures (Rw4Texture + data) together with the Xbox source objects, for the
// external decoder comparison (tests/re_compare.py).
TestResult re_sample(const std::string& root, const ReToolOptions& opt);

} // namespace sk8
