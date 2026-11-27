// PS3 arenas (docs/ps3_source.md "Arenas"): the renderengine objects of a PS3 arena in the Xbox model, so the
// verified Xbox -> PC path (swap layer, renderengine_to_pc, class remap) converts them; and the PS3 texture data
// straight to the PC layout (no Xenos tiling in between).
//
// Facts this rests on, measured on every arena pair of the US PS3 disc and the Xbox data (object lists line up
// one to one in dictionary order; scripts in the PS3 lane's scripts, vdmap.py / vbcmp.py):
//  - VertexDescriptor: PS3 {u32 0, u32 m_typesFlags (bit per RSX attribute), u16 numStreams (always 1),
//    u16 numElements, u32 attribute mask} + numElements x {u8 GCM type, u8 count, u16 offset, u16 stride,
//    u8 RSX attribute (0 position, 1 blend weight, 2 normal, 3 colour, 4 specular, 5 fog, 6 point size,
//    7 blend indices, 8-13 TEX0-5, 14 tangent, 15 binormal), u8 element class} + 8 bytes ff00ff00 00000000.
//    The Xbox descriptor of the same mesh has the same elements in the same order.
//  - Vertex data: byte-identical to the Xbox data for the same element types, except 4 x u8 elements (UB256:
//    blend indices / weights), which the Xbox stores as a big-endian word with x in the low byte (reversed).
//    PS3 half3 elements are FLOAT16_4 on the Xbox with w = 0 (stride 4 larger per element).
//  - VertexBuffer {u32 data id, 0, u32 size, 0}; IndexBuffer {u32 data id, 0, u32 numIndices, u32 width,
//    u8 1, 0, 0, 0}; index data identical to the Xbox.
//  - tRMeshData: identical up to 0x50; draw parameters {u32 start index, u32 index count, u8 GCM primitive,
//    3 pad} = 12 bytes against the Xbox {D3DPRIMITIVETYPE, baseVertex 0, startIndex, indexCount}.
//  - Base resource classes: 0 (main memory), 5 (GPU data, type 0x10034) and, in cubemap.psg only, 4 (0x10033).
#include "sk8conv/renderengine.h"

#include "rw4w32_abi.h"

#include <algorithm>
#include <map>

namespace sk8 {

namespace {

// RSX vertex attribute -> Xbox VertexDescriptor ElementType, D3DDECLUSAGE, usage index
// (xbox2/renderengine/vertexdescriptor.h; pairs measured for 0-2, 6-10, 14, 15).
struct AttrMap {
    uint8_t type, usage, index;
};
const AttrMap kAttr[16] = {
    {1, 0, 0},   // 0 position      -> XYZ, POSITION
    {15, 1, 0},  // 1 blend weight  -> WEIGHTS, BLENDWEIGHT
    {3, 3, 0},   // 2 normal        -> NORMAL, NORMAL
    {4, 10, 0},  // 3 colour        -> VERTEXCOLOR, COLOR 0
    {23, 10, 1}, // 4 specular      -> SPECULAR, COLOR 1
    {24, 11, 0}, // 5 fog           -> FOG, FOG
    {26, 13, 0}, // 6               -> INDICES2, SAMPLE (as the Xbox files have it)
    {14, 2, 0},  // 7 blend indices -> INDICES, BLENDINDICES
    {6, 5, 0},   {7, 5, 1},  {8, 5, 2}, {9, 5, 3}, {10, 5, 4}, {11, 5, 5},   // 8-13 TEX0-5, TEXCOORD n
    {21, 6, 0},  // 14 tangent      -> TANGENT, TANGENT
    {22, 7, 0},  // 15 binormal     -> BINORMAL, BINORMAL
};

enum class Conv : uint8_t { Copy, Reverse4, PadHalf3 };
// GCM vertex type (CELL_GCM_VERTEX_*) x count -> Xbox VertexFormat
struct FmtMap {
    uint8_t gcm, count;
    uint32_t xbox;
    uint8_t src, dst;
    Conv conv;
};
const FmtMap kFmt[] = {
    {2, 1, 0x2C83A4u, 4, 4, Conv::Copy},       // F x1   -> FLOAT1
    {2, 2, 0x2C23A5u, 8, 8, Conv::Copy},       // F x2   -> FLOAT2
    {2, 3, 0x2A23B9u, 12, 12, Conv::Copy},     // F x3   -> FLOAT3
    {2, 4, 0x1A23A6u, 16, 16, Conv::Copy},     // F x4   -> FLOAT4
    {1, 2, 0x2C2159u, 4, 4, Conv::Copy},       // S1 x2  -> SHORT2N
    {1, 4, 0x1A215Au, 8, 8, Conv::Copy},       // S1 x4  -> SHORT4N
    {5, 2, 0x2C2359u, 4, 4, Conv::Copy},       // S32K x2 -> SHORT2
    {5, 4, 0x1A235Au, 8, 8, Conv::Copy},       // S32K x4 -> SHORT4
    {3, 2, 0x2C235Fu, 4, 4, Conv::Copy},       // SF x2  -> FLOAT16_2
    {3, 3, 0x1A2360u, 6, 8, Conv::PadHalf3},   // SF x3  -> FLOAT16_4, w = 0 (as the Xbox files)
    {3, 4, 0x1A2360u, 8, 8, Conv::Copy},       // SF x4  -> FLOAT16_4
    {6, 1, 0x2A2190u, 4, 4, Conv::Copy},       // CMP    -> HEND3N (same 11:11:10 word)
    {7, 4, 0x1A2286u, 4, 4, Conv::Reverse4},   // UB256 x4 -> UBYTE4 (Xbox word: x in the low byte)
    {4, 4, 0x1A2086u, 4, 4, Conv::Reverse4},   // UB x4  -> UBYTE4N (no shipped instance seen)
};
const FmtMap* find_fmt(uint8_t gcm, uint8_t count) {
    for (const FmtMap& f : kFmt)
        if (f.gcm == gcm && f.count == count) return &f;
    return nullptr;
}

struct ElemPlan {
    uint32_t src_off, dst_off;
    const FmtMap* fmt;
};
struct VdPlan {
    bool ok = false;
    uint32_t src_stride = 0, dst_stride = 0;
    std::vector<ElemPlan> elems;
    bool identity() const {
        if (src_stride != dst_stride) return false;
        for (const ElemPlan& e : elems)
            if (e.src_off != e.dst_off || e.fmt->conv != Conv::Copy) return false;
        return true;
    }
};

// GCM primitive (CELL_GCM_PRIMITIVE_*) -> D3DPRIMITIVETYPE (Xbox d3d9types.h)
uint32_t gcm_prim_to_d3d(uint32_t p) {
    switch (p) {
    case 1: return 1;    // POINTS -> POINTLIST
    case 2: return 2;    // LINES -> LINELIST
    case 4: return 3;    // LINE_STRIP -> LINESTRIP
    case 5: return 4;    // TRIANGLES -> TRIANGLELIST
    case 6: return 6;    // TRIANGLE_STRIP -> TRIANGLESTRIP
    case 7: return 5;    // TRIANGLE_FAN -> TRIANGLEFAN
    case 8: return 13;   // QUADS -> QUADLIST
    default: throw Error(strf("GCM primitive type %u has no Direct3D equivalent", p));
    }
}

void replace(ArenaObject& ob, std::vector<uint8_t> data) {
    ob.data = std::move(data);
    ob.size = uint32_t(ob.data.size());
    ob.tail.clear();
    ob.gap = -1;
}

// PS3 VertexDescriptor -> Xbox VertexDescriptor (big-endian), and the plan for its vertex data.
VdPlan convert_vd(ArenaObject& ob) {
    const std::vector<uint8_t>& d = ob.data;
    if (d.size() < 16) throw Error(strf("vertex descriptor #%u: %zu bytes", ob.index, d.size()));
    const uint32_t streams = be16(&d[8]), n = be16(&d[10]);
    if (d.size() != 16 + 8ull * n + 8) throw Error(strf("vertex descriptor #%u: %zu bytes for %u elements", ob.index, d.size(), n));
    if (streams != 1) throw Error(strf("vertex descriptor #%u: %u streams (only 1 is known)", ob.index, streams));
    if (be32(&d[0]) != 0) throw Error(strf("vertex descriptor #%u: non-zero declaration slot", ob.index));
    VdPlan plan;
    struct In {
        uint8_t type, count, attr, cls;
        uint16_t off, stride;
    };
    std::vector<In> in(n);
    for (uint32_t i = 0; i < n; ++i) {
        const uint8_t* e = &d[16 + 8 * i];
        in[i] = {e[0], e[1], e[6], e[7], be16(e + 2), be16(e + 4)};
        if (i && in[i].stride != in[0].stride) throw Error(strf("vertex descriptor #%u: elements with different strides", ob.index));
        if (in[i].attr > 15) throw Error(strf("vertex descriptor #%u: RSX attribute %u", ob.index, in[i].attr));
        if (in[i].cls != 1) throw Error(strf("vertex descriptor #%u: element class %u", ob.index, in[i].cls));
    }
    plan.src_stride = n ? in[0].stride : 0;
    // new offsets: each element grows by (dst - src); elements after it (by offset) move by that much
    std::vector<uint32_t> order(n);
    for (uint32_t i = 0; i < n; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return in[a].off < in[b].off; });
    std::vector<uint32_t> dst_off(n);
    uint32_t grow = 0;
    plan.elems.resize(n);
    for (uint32_t k : order) {
        const FmtMap* f = find_fmt(in[k].type, in[k].count);
        if (!f) throw Error(strf("vertex descriptor #%u: GCM vertex type %u x%u has no Xbox format", ob.index, in[k].type, in[k].count));
        if (in[k].off + f->src > plan.src_stride) throw Error(strf("vertex descriptor #%u: element past the stride", ob.index));
        dst_off[k] = in[k].off + grow;
        grow += f->dst - f->src;
        plan.elems[k] = {in[k].off, dst_off[k], f};
    }
    for (size_t a = 1; a < order.size(); ++a) {
        const ElemPlan& p = plan.elems[order[a - 1]];
        if (p.src_off + p.fmt->src > plan.elems[order[a]].src_off) throw Error(strf("vertex descriptor #%u: overlapping elements", ob.index));
    }
    plan.dst_stride = plan.src_stride + grow;
    if (plan.dst_stride > 255) throw Error(strf("vertex descriptor #%u: stride %u", ob.index, plan.dst_stride));

    std::vector<uint8_t> x(16 + 17 * n, 0);
    uint32_t flags = 0;
    for (uint32_t i = 0; i < n; ++i) {
        const AttrMap& m = kAttr[in[i].attr];
        flags |= 1u << m.type;
        uint8_t* e = &x[16 + 16 * i];
        put_be16(e + 0x0, 0);                               // stream
        put_be16(e + 0x2, uint16_t(dst_off[i]));
        put_be32(e + 0x4, plan.elems[i].fmt->xbox);
        e[0x8] = 0;                                         // D3DDECLMETHOD_DEFAULT
        e[0x9] = m.usage;
        e[0xA] = m.index;
        e[0xB] = m.type;
        put_be32(e + 0xC, 1);                               // ELEMENTCLASS_PERVERTEX
        x[16 + 16 * n + i] = uint8_t(plan.dst_stride);
    }
    put_be32(&x[0x00], 0);                                  // m_d3dVertexDeclaration (run time)
    put_be32(&x[0x04], flags);                              // m_typesFlags: bit per ElementType
    put_be16(&x[0x08], uint16_t(n));
    put_be16(&x[0x0A], 0x0100);                             // m_refCount as in every Xbox file
    replace(ob, std::move(x));
    plan.ok = true;
    return plan;
}

std::vector<uint8_t> convert_vertices(const std::vector<uint8_t>& src, uint32_t size, const VdPlan& p, uint32_t* new_size) {
    if (!p.src_stride || size % p.src_stride) throw Error(strf("vertex data 0x%X is not a multiple of the stride %u", size, p.src_stride));
    const uint32_t count = size / p.src_stride;
    *new_size = count * p.dst_stride;
    std::vector<uint8_t> out;
    if (p.identity()) {
        out = src;
        return out;
    }
    // bytes no element covers (none in the shipped layouts) and the block padding become zeros
    out.assign(std::max<size_t>(*new_size, src.size() + (*new_size - size)), 0);
    for (uint32_t v = 0; v < count; ++v) {
        const uint8_t* s = &src[size_t(v) * p.src_stride];
        uint8_t* t = &out[size_t(v) * p.dst_stride];
        for (const ElemPlan& e : p.elems) {
            const uint8_t* a = s + e.src_off;
            uint8_t* b = t + e.dst_off;
            switch (e.fmt->conv) {
            case Conv::Copy: memcpy(b, a, e.fmt->src); break;
            case Conv::Reverse4: b[0] = a[3]; b[1] = a[2]; b[2] = a[1]; b[3] = a[0]; break;
            case Conv::PadHalf3: memcpy(b, a, 6); b[6] = b[7] = 0; break;
            }
        }
    }
    return out;
}

} // namespace

void ps3_to_xb2(Arena& a) {
    if (a.target != &target_ps3()) throw Error("ps3_to_xb2: not a PS3 arena");
    for (unsigned r : {2u, 3u}) {
        if (a.res_size[r] || a.res_used_size[r])
            throw Error(strf("arena uses PS3 base resource class %u (size 0x%X): its meaning is not known", r, a.res_size[r]));
        for (const ArenaObject& ob : a.objects)
            if (ob.resource == r) throw Error(strf("object #%u lives in PS3 base resource class %u", ob.index, r));
    }

    // vertex buffer -> descriptor pairs (through tRMeshData / tRBlendShapeData / MeshHelper, as on the Xbox)
    std::vector<VertexBufferUse> uses;
    {
        ArenaSwap sw(a, kBig);
        uses = re_vertex_buffer_uses(sw);
    }
    std::map<uint32_t, VdPlan> plans;     // descriptor index -> plan
    for (ArenaObject& ob : a.objects)
        if (ob.type_id == kTypeVertexDescriptor) {
            try {
                plans[ob.index] = convert_vd(ob);
            } catch (const Error& e) {
                throw Error(std::string("PS3 ") + e.what());
            }
        }
    auto resolve_whole = [&](uint32_t id, const ArenaObject& by, const char* what) {
        if (id >= a.objects.size() || !is_base_resource_type(a.objects[id].type_id))
            throw Error(strf("PS3 object #%u (%s): %s id 0x%X is not a GPU data block", by.index, rw_type_name(by.type_id), what, id));
        return id;
    };

    for (ArenaObject& ob : a.objects) {
        const std::vector<uint8_t>& d = ob.data;
        switch (ob.type_id) {
        case kTypeVertexBuffer: {
            if (d.size() != 16 || be32(&d[4]) || be32(&d[12]))
                throw Error(strf("PS3 vertex buffer #%u: not the 16-byte {id, 0, size, 0} form", ob.index));
            const uint32_t id = resolve_whole(be32(&d[0]), ob, "vertex data");
            uint32_t size = be32(&d[8]);
            const VdPlan* plan = nullptr;
            for (const VertexBufferUse& u : uses) {
                if (u.vb_index != ob.index) continue;
                if (u.stream != 0) throw Error(strf("PS3 vertex buffer #%u: used as stream %u", ob.index, u.stream));
                const VdPlan& p = plans.at(u.vd_index);
                if (plan && (plan->src_stride != p.src_stride || plan->dst_stride != p.dst_stride || plan->elems.size() != p.elems.size()))
                    throw Error(strf("PS3 vertex buffer #%u: drawn with two different vertex layouts", ob.index));
                if (plan)
                    for (size_t k = 0; k < p.elems.size(); ++k)
                        if (p.elems[k].src_off != plan->elems[k].src_off || p.elems[k].dst_off != plan->elems[k].dst_off ||
                            p.elems[k].fmt != plan->elems[k].fmt)
                            throw Error(strf("PS3 vertex buffer #%u: drawn with two different vertex layouts", ob.index));
                plan = &p;
            }
            if (!plan) throw Error(strf("PS3 vertex buffer #%u is not referenced by any mesh", ob.index));
            ArenaObject& blk = a.objects[id];
            if (size > blk.data.size()) throw Error(strf("PS3 vertex buffer #%u: size 0x%X past its data", ob.index, size));
            uint32_t new_size = size;
            std::vector<uint8_t> v = convert_vertices(blk.data, size, *plan, &new_size);
            replace(blk, std::move(v));
            size = new_size;
            if (size % 4) throw Error(strf("PS3 vertex buffer #%u: size 0x%X", ob.index, size));
            std::vector<uint8_t> x(40, 0);
            put_be32(&x[0x00], 1);                          // D3DResource Common / ReferenceCount as on the Xbox
            put_be32(&x[0x04], 1);
            put_be32(&x[0x14], 0xFFFF0000u);
            put_be32(&x[0x18], (id << 2) | 3);              // GPUVERTEX_FETCH_CONSTANT: Type 3, BaseAddress = id
            put_be32(&x[0x1C], 0x10000000u | ((size / 4) << 2) | 2);   // Endian 8in32, Size in words
            put_be32(&x[0x20], size);                       // m_bufferSize
            put_be32(&x[0x24], 0);                          // m_type: static
            replace(ob, std::move(x));
            break;
        }
        case kTypeIndexBuffer: {
            if (d.size() != 20 || be32(&d[4]) || d[16] != 1 || d[17] || d[18] || d[19])
                throw Error(strf("PS3 index buffer #%u: not the 20-byte {id, 0, count, width, 1} form", ob.index));
            const uint32_t id = resolve_whole(be32(&d[0]), ob, "index data");
            const uint32_t num = be32(&d[8]), width = be32(&d[12]);
            if (width != 2 && width != 4) throw Error(strf("PS3 index buffer #%u: index width %u", ob.index, width));
            if (uint64_t(num) * width > a.objects[id].data.size()) throw Error(strf("PS3 index buffer #%u: indices past the data", ob.index));
            std::vector<uint8_t> x(36, 0);
            put_be32(&x[0x00], 0x20000002u | (width == 4 ? 0x80000000u : 0));   // Common (+ D3DINDEXBUFFER_INDEX32)
            put_be32(&x[0x04], 1);
            put_be32(&x[0x14], 0xFFFF0000u);
            put_be32(&x[0x18], id);                         // Address = arena object id
            put_be32(&x[0x1C], align_up(num * width, 16));  // Size as the Xbox files have it
            put_be32(&x[0x20], num);
            replace(ob, std::move(x));
            break;
        }
        case kTypeRenderMeshData: {
            // draw parameters 12 -> 16 bytes; the blend shape table / names after them move
            if (d.size() < 0x50 || be32(&d[0x34]) != 0x50) throw Error(strf("PS3 tRMeshData #%u: draw parameters not at 0x50", ob.index));
            const bool indexed = be32(&d[0x3C]) != 0;
            const uint32_t nblend = be32(&d[0x44]), table = be32(&d[0x48]), names = be32(&d[0x4C]);
            const uint32_t end = nblend ? table : uint32_t(d.size());
            if (end < 0x50 || end > d.size()) throw Error(strf("PS3 tRMeshData #%u: blend shape table at 0x%X", ob.index, table));
            const uint32_t nparams = (end - 0x50) / 12;
            if (!nparams || (nblend && (end - 0x50) % 12 > 4)) throw Error(strf("PS3 tRMeshData #%u: draw parameter block", ob.index));
            const uint32_t xstride = indexed ? 16 : 12;
            std::vector<uint8_t> x(d.begin(), d.begin() + 0x50);
            for (uint32_t k = 0; k < nparams; ++k) {
                const uint8_t* p = &d[0x50 + 12 * k];
                uint8_t q[16] = {};
                const uint32_t prim = gcm_prim_to_d3d(p[8]);
                if (p[9] || p[10] || p[11]) throw Error(strf("PS3 tRMeshData #%u: draw parameter padding", ob.index));
                put_be32(q + 0, prim);
                if (indexed) {
                    put_be32(q + 4, 0);                     // baseVertexIndex (0 in every Xbox file)
                    put_be32(q + 8, be32(p));               // startIndex
                    put_be32(q + 12, be32(p + 4));          // indexCount
                } else {
                    put_be32(q + 4, be32(p));               // startVertex
                    put_be32(q + 8, be32(p + 4));           // vertexCount
                }
                x.insert(x.end(), q, q + xstride);
            }
            if (nblend) {
                const int64_t delta = int64_t(x.size()) - int64_t(table);
                x.insert(x.end(), d.begin() + table, d.end());
                put_be32(&x[0x48], uint32_t(table + delta));
                put_be32(&x[0x4C], uint32_t(names + delta));
                for (uint32_t k = 0; k < nblend; ++k) {
                    uint8_t* e = &x[size_t(table + delta) + 16 * k + 4];
                    put_be32(e, uint32_t(be32(e) + delta));
                }
            }
            replace(ob, std::move(x));
            break;
        }
        default: break;
        }
    }
    // classes: PS3 {0 main, 4 and 5 GPU data} -> Xbox {0 main, 2 PHYSICAL}; 1 (disposable) stays 1. Class 4
    // (type 0x10033) holds the one swizzled A8R8G8B8 volume (content/textures/cubemap.psg), class 5 (0x10034)
    // all other GPU data: presumably RSX main-memory and local-memory data; both are GPU data on the PC.
    static const ResourceRemap kPs3ToXb2 = {{0, 1, 3, 4, 2, 2, 0, 0}};
    a.remap_resources(target_xb2(), kPs3ToXb2);
}

// ---------------------------------------------------------------- textures

Ps3Texture Ps3Texture::decode(const uint8_t* p, Endian e) {
    Ps3Texture t;
    t.format = p[0];
    t.levels = std::max<uint32_t>(1, p[1]);
    t.dimension = p[2];
    t.cube = p[3] != 0;
    t.width = e.r16(p + 0x08);
    t.height = e.r16(p + 0x0A);
    t.depth = e.r16(p + 0x0C);
    t.pitch = e.r32(p + 0x10);
    t.base_id = e.r32(p + 0x18);
    t.linear = (t.format & 0x20) != 0;
    return t;
}

const Ps3TextureFormat* Ps3Texture::info() const {
    // CELL_GCM_TEXTURE_* with the LN (0x20) / UN (0x40) bits removed
    static const Ps3TextureFormat k[] = {
        {0x81, RW4_D3DFMT_L8, 1, 1},        {0x82, RW4_D3DFMT_A1R5G5B5, 1, 2}, {0x83, RW4_D3DFMT_A4R4G4B4, 1, 2},
        {0x84, RW4_D3DFMT_R5G6B5, 1, 2},    {0x85, RW4_D3DFMT_A8R8G8B8, 1, 4}, {0x86, RW4_D3DFMT_DXT1, 4, 8},
        {0x87, RW4_D3DFMT_DXT3, 4, 16},     {0x88, RW4_D3DFMT_DXT5, 4, 16},
    };
    for (const Ps3TextureFormat& f : k)
        if (f.gcm == (format & ~0x60u)) return &f;
    return nullptr;
}

std::string Ps3Texture::describe() const {
    return strf("GCM format 0x%02X %ux%ux%u, %u levels, dimension %u%s%s", format, width, height, depth, levels, dimension,
                cube ? ", cube" : "", linear ? ", linear" : "");
}

namespace {
uint32_t ilog2(uint32_t v) {
    uint32_t r = 0;
    while ((1u << r) < v) ++r;
    return r;
}
// RSX swizzle: texel (x, y, z) of a power-of-two level -> its index in the stored order (bits of x, y, z
// interleaved, x first, while each coordinate still has bits).
uint64_t swizzle_index(uint32_t x, uint32_t y, uint32_t z, uint32_t lw, uint32_t lh, uint32_t ld) {
    uint64_t out = 0;
    unsigned bit = 0;
    for (uint32_t i = 0; i < std::max(lw, std::max(lh, ld)); ++i) {
        if (i < lw) out |= uint64_t((x >> i) & 1) << bit++;
        if (i < lh) out |= uint64_t((y >> i) & 1) << bit++;
        if (i < ld) out |= uint64_t((z >> i) & 1) << bit++;
    }
    return out;
}
} // namespace

uint64_t ps3_texture_data_size(const Ps3Texture& t) {
    const Ps3TextureFormat* f = t.info();
    if (!f) return 0;
    uint64_t face = 0;
    for (uint32_t l = 0; l < t.levels; ++l) {
        const uint32_t w = std::max(1u, t.width >> l), h = std::max(1u, t.height >> l);
        const uint32_t d = t.dimension == 3 ? std::max(1u, t.depth >> l) : 1;
        face += uint64_t((w + f->block - 1) / f->block) * ((h + f->block - 1) / f->block) * f->bytes * d;
    }
    return t.cube ? align_up(face, 128) * 5 + face : face;     // faces 128-aligned; the last one is not padded
}

TextureData ps3_to_pc_data(const Ps3Texture& t, const uint8_t* px, size_t n) {
    const Ps3TextureFormat* f = t.info();
    if (!f) throw Error("PS3 texture format not known: " + t.describe());
    if (t.dimension != 2 && t.dimension != 3) throw Error("PS3 texture dimension: " + t.describe());
    if (t.dimension == 3 && t.cube) throw Error("PS3 cube volume: " + t.describe());
    const bool swizzled = f->block == 1 && !t.linear;
    const bool pow2 = !(t.width & (t.width - 1)) && !(t.height & (t.height - 1)) && !(t.depth & (t.depth - 1));
    if (swizzled && !pow2) throw Error("PS3 swizzled texture with a size that is not a power of two: " + t.describe());
    if (f->block == 1 && t.linear && (t.levels > 1 || t.pitch != t.width * f->bytes))
        throw Error("PS3 linear texture with a row pitch or mip levels: " + t.describe());
    const uint64_t need = ps3_texture_data_size(t);
    if (need > n) throw Error(strf("PS3 texture data 0x%zX bytes, the layout needs 0x%llX (%s)", n, (unsigned long long)need, t.describe().c_str()));
    TextureData out;
    out.d3d = f->d3d;
    const uint32_t faces = t.cube ? 6 : 1;
    uint64_t face_stride = 0;
    for (uint32_t l = 0; l < t.levels; ++l) {
        const uint32_t w = std::max(1u, t.width >> l), h = std::max(1u, t.height >> l);
        const uint32_t d = t.dimension == 3 ? std::max(1u, t.depth >> l) : 1;
        face_stride += uint64_t((w + f->block - 1) / f->block) * ((h + f->block - 1) / f->block) * f->bytes * d;
    }
    if (t.cube) face_stride = align_up(face_stride, 128);
    for (uint32_t face = 0; face < faces; ++face) {
        uint64_t pos = face * face_stride;
        for (uint32_t l = 0; l < t.levels; ++l) {
            const uint32_t w = std::max(1u, t.width >> l), h = std::max(1u, t.height >> l);
            const uint32_t d = t.dimension == 3 ? std::max(1u, t.depth >> l) : 1;
            const uint64_t bytes = uint64_t((w + f->block - 1) / f->block) * ((h + f->block - 1) / f->block) * f->bytes * d;
            const size_t at = out.bytes.size();
            out.bytes.resize(at + size_t(bytes));
            if (!swizzled) {
                memcpy(&out.bytes[at], px + pos, size_t(bytes));
            } else {
                const uint32_t lw = ilog2(w), lh = ilog2(h), ld = ilog2(d);
                for (uint32_t z = 0; z < d; ++z)
                    for (uint32_t y = 0; y < h; ++y)
                        for (uint32_t x = 0; x < w; ++x) {
                            const uint64_t si = swizzle_index(x, y, z, lw, lh, ld);
                            memcpy(&out.bytes[at + ((size_t(z) * h + y) * w + x) * f->bytes], px + pos + si * f->bytes, f->bytes);
                        }
            }
            pos += bytes;
        }
    }
    return out;
}

} // namespace sk8
