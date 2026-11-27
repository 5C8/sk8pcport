// renderengine resource types, swap layer: Texture, VertexDescriptor, VertexBuffer, IndexBuffer
// in their Xbox layout, and the PHYSICAL blocks they own. Symmetric (swap twice = identity).
// The one-way conversion to the RW4w32 layouts is src/renderengine_pc.cpp.
//
// Headers: packages/renderengine_base/1.01.04/include/xbox2/renderengine/{texture,vertexbuffer,
// indexbuffer,vertexdescriptor}.h on top of the D3D structs of xenonsdk d3d9.h; unfixed forms
// (what a file holds) from the Unfix/Fixup callbacks in source/core/target/xbox2/rwg*.cpp.
#include "sk8conv/renderengine.h"

#include "rw4w32_abi.h"

#include <algorithm>

namespace sk8 {

namespace {

// The block a renderengine object owns: object index of a whole dictionary object.
bool resolve_block(SwapContext& c, uint32_t id, const char* what, uint32_t* index) {
    if (!c.arena()) return false;        // an object on its own (synthetic tests)
    uint32_t off = 0;
    if (!c.arena()->resolve(id, index, &off)) throw Error(strf("%s object id 0x%X does not resolve in this arena", what, id));
    if (off) throw Error(strf("%s object id 0x%X is a subreference (offset 0x%X)", what, id, off));
    return true;
}

void refuse_pc_layout(SwapContext& c) {
    // RW4_COMMON_PC is a bit no Xbox D3DResource::Common has set (D3DCOMMON_DEBUG_INTREFCOUNT)
    if (c.from() == kLittle && (c.r32(0) & RW4_COMMON_PC))
        throw Error("object is in the RW4w32 layout: the conversion to PC is one-way");
}

// ---- RWGOBJECTTYPE_TEXTURE (0x200E8), 52 bytes
// D3DBaseTexture: 0x00 Common, 0x04 ReferenceCount, 0x08 Fence, 0x0C ReadFence, 0x10 Identifier,
// 0x14 BaseFlush, 0x18 MipFlush, 0x1C GPUTEXTURE_FETCH_CONSTANT (6 dwords). Texture::Unfix
// (rwgtexture.cpp:730): Format.BaseAddress = arena object id of the pixel block.
// PS3 renderengine::Texture (40 bytes, renderengine.h Ps3Texture), left in its PS3 layout by ps3_to_xb2: the
// header fields by width; the pixels by the texel unit for 16 / 32-bit uncompressed formats (A8R8G8B8 is the
// big-endian word 0xAARRGGBB), DXT blocks are in the standard little-endian order already (not swapped).
void ps3_texture_swap(SwapContext& c, uint32_t base) {
    uint8_t h[40] = {};
    for (size_t i = 0; i < c.size() && i < 40; ++i) h[i] = c.r8(base + uint32_t(i));
    const Ps3Texture t = Ps3Texture::decode(h, c.from());
    c.claim(base + 0x00, 4);                 // format, mips, dimension, cube
    c.swap(base + 0x04, 4);                  // remap
    c.swap(base + 0x08, 2, 3);               // width, height, depth
    c.claim(base + 0x0E, 2);                 // location, pad
    c.swap(base + 0x10, 4, (c.size() - 0x10) / 4);   // pitch, offset, pixel data id, 2 or 3 more words
    const Ps3TextureFormat* f = t.info();
    if (!f) throw Error("PS3 texture format not known: " + t.describe());
    uint32_t index = 0;
    if (!resolve_block(c, t.base_id, "texture pixel", &index)) return;
    SwapContext& px = c.arena()->object(index);
    const uint64_t need = ps3_texture_data_size(t);
    if (need > px.size()) throw Error(strf("PS3 texture needs 0x%llX bytes, the pixel block has 0x%zX (%s)", (unsigned long long)need, px.size(), t.describe().c_str()));
    const unsigned unit = f->block == 1 ? f->bytes : 1;
    if (unit > 1) {
        px.swap(0, unit, px.size() / unit);
        px.claim(uint32_t(px.size() / unit * unit), px.size() % unit);
    } else {
        px.claim(0, px.size());
    }
}

void texture_custom(SwapContext& c, uint32_t base) {
    if (c.size() == 40 || c.size() == 36) return ps3_texture_swap(c, base);   // PS3 (missingtexture.psg: 36)
    // the PC renderengine::Texture (Rw4Texture) is 28 bytes; the Xbox header 52
    if (c.size() != 52) throw Error("object is in the RW4w32 layout: the conversion to PC is one-way");
    c.swap(base, 4, 13);
    uint32_t fetch[6];
    for (int i = 0; i < 6; ++i) fetch[i] = c.r32(base + 0x1C + 4 * i);
    const XenosTexture t = XenosTexture::decode(fetch);
    uint32_t index = 0;
    if (!resolve_block(c, t.base_id, "texture pixel", &index)) return;
    SwapContext& px = c.arena()->object(index);
    const XenosLayout lay = xenos_layout(t);
    if (lay.extent > px.size())
        throw Error(strf("texture layout needs 0x%llX bytes, the pixel block has 0x%zX (%s)", (unsigned long long)lay.extent,
                         px.size(), t.describe().c_str()));
    // the whole block is texels of one unit
    const unsigned unit = t.endian == 1 ? 2 : t.endian == 2 ? 4 : 1;
    if (t.endian == 3) throw Error("texture with the 16in32 endian mode");
    px.swap(0, unit, px.size() / unit);
    px.claim(uint32_t(px.size() / unit * unit), px.size() % unit);
}
// D3DResource (6 dwords), MipFlush, Format (6 dwords; dword 1 bits 12..31 = arena object id of
// the pixels): 13 dwords, swapped by texture_custom after it has checked the object size
const FieldDesc kTextureFields[] = {
    SK8_ARRAY("dwords (swapped by texture_custom)", 0x00, U32, 0),
};
SK8_STRUCT_DESC(kTexture, "renderengine::Texture", 0, kTextureFields, texture_custom);   // 52 (Xbox) or 40 (PS3)

// ---- RWGOBJECTTYPE_VERTEXDESCRIPTOR (0x200E9), 16 + 17 * numElements bytes
// vertexdescriptor.h:77-87 (Element), 237-243 (members), 321 (strides follow the elements).
void vertex_descriptor_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r16(base + 0x08);
    c.claim(base + 0x10 + 16 * n, n);       // stride bytes
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t f = c.r32(base + 0x10 + 16 * i + 4);
        if (!vertex_format_info(f)) throw Error(strf("unknown VertexFormat 0x%X", f));
    }
}
const FieldDesc kVertexElementFields[] = {
    SK8_FIELD("stream", 0x0, U16),
    SK8_FIELD("offset", 0x2, U16),
    SK8_FIELD("format", 0x4, U32),
    SK8_FIELD("method", 0x8, U8),
    SK8_FIELD("usage", 0x9, U8),
    SK8_FIELD("usageIndex", 0xA, U8),
    SK8_FIELD("type", 0xB, U8),
    SK8_FIELD("elementClass", 0xC, U32),
};
SK8_STRUCT_DESC(kVertexElement, "VertexDescriptor::Element", 16, kVertexElementFields, nullptr);
const FieldDesc kVertexDescriptorFields[] = {
    SK8_FIELD("m_d3dVertexDeclaration", 0x00, PointerSlot),     // run-time only
    SK8_FIELD("m_typesFlags", 0x04, U32),
    SK8_FIELD("m_numElements", 0x08, U16),
    SK8_FIELD("m_refCount", 0x0A, U16),
    SK8_FIELD("m_instanceStreams", 0x0C, U16),
    SK8_FIELD("m_pad0", 0x0E, U16),
    SK8_STRUCT("m_elements", 0x10, kVertexElement, "m_numElements"),
};
SK8_STRUCT_DESC(kVertexDescriptor, "renderengine::VertexDescriptor", 0, kVertexDescriptorFields, vertex_descriptor_custom);

// ---- RWGOBJECTTYPE_VERTEXBUFFER (0x200EA), 40 bytes
// D3DVertexBuffer: D3DResource (24) + GPUVERTEX_FETCH_CONSTANT {dword0 = Type:2 | BaseAddress:30,
// dword1 = Endian:2 | Size:24 | ...} + m_bufferSize + m_type. VertexBuffer::Unfix: BaseAddress =
// arena object id of the vertices.
void vertex_buffer_custom(SwapContext& c, uint32_t base) {
    refuse_pc_layout(c);
    const uint32_t id = c.r32(base + 0x18) >> 2;
    const uint32_t size = c.r32(base + 0x20);
    uint32_t index = 0;
    if (!resolve_block(c, id, "vertex data", &index)) return;
    ArenaSwap& sw = *c.arena();
    SwapContext& vx = sw.object(index);
    if (size > vx.size()) throw Error(strf("m_bufferSize 0x%X is larger than the vertex block 0x%zX", size, vx.size()));

    // every (descriptor, stream) this buffer is drawn with must swap it the same way
    std::string sig;
    VertexDecl decl;
    uint32_t stream = 0;
    for (const VertexBufferUse& u : re_vertex_buffer_uses(sw)) {
        if (u.vb_index != c.object_index()) continue;
        VertexDecl d = read_vertex_decl(sw.object(u.vd_index));
        std::string s = d.signature(u.stream);
        if (sig.empty()) {
            sig = s;
            decl = std::move(d);
            stream = u.stream;
        } else if (s != sig) {
            throw Error("vertex buffer is used with two different vertex descriptors");
        }
    }
    if (sig.empty()) {
        // No mesh references it. With the block blanked (self test on masked arenas) there is
        // nothing to swap; a real block cannot be converted without its declaration.
        if (is_base_resource_type(sw.arena().objects[index].type_id))
            throw Error("vertex buffer is not referenced by any mesh: no vertex descriptor to swap it with");
        return;
    }
    std::vector<VertexSwapRun> runs;
    std::string why;
    if (!vertex_swap_plan(decl, stream, &runs, &why)) throw Error("vertex descriptor: " + why);
    const uint32_t stride = decl.stride_of(stream);
    if (size % stride) throw Error(strf("m_bufferSize 0x%X is not a multiple of the stride %u", size, stride));
    for (uint32_t v = 0; v < size / stride; ++v)
        for (const VertexSwapRun& r : runs) vx.swap(v * stride + r.offset, r.unit, r.count);
}
const FieldDesc kVertexBufferFields[] = {
    SK8_ARRAY("D3DResource", 0x00, U32, 6),
    SK8_ARRAY("Format", 0x18, U32, 2),      // dword 0 bits 2..31: arena object id of the vertices
    SK8_FIELD("m_bufferSize", 0x20, U32),
    SK8_FIELD("m_type", 0x24, U32),
};
SK8_STRUCT_DESC(kVertexBuffer, "renderengine::VertexBuffer", 40, kVertexBufferFields, vertex_buffer_custom);

// ---- RWGOBJECTTYPE_INDEXBUFFER (0x200EB), 36 bytes
// D3DIndexBuffer: D3DResource (24; Common bit 31 = D3DINDEXBUFFER_INDEX32) + Address + Size,
// then m_numIndices. IndexBuffer::Unfix: Address = arena object id of the indices.
void index_buffer_custom(SwapContext& c, uint32_t base) {
    refuse_pc_layout(c);
    const uint32_t common = c.r32(base + 0x00), id = c.r32(base + 0x18), num = c.r32(base + 0x20);
    uint32_t index = 0;
    if (!resolve_block(c, id, "index data", &index)) return;
    SwapContext& ix = c.arena()->object(index);
    const unsigned width = (common & RW4_COMMON_INDEX32) ? 4 : 2;
    if (uint64_t(num) * width > ix.size())
        throw Error(strf("%u %u-bit indices do not fit the index block 0x%zX", num, width * 8, ix.size()));
    ix.swap(0, width, num);
}
const FieldDesc kIndexBufferFields[] = {
    SK8_ARRAY("D3DResource", 0x00, U32, 6),
    SK8_FIELD("Address", 0x18, ObjectId),
    SK8_FIELD("Size", 0x1C, U32),
    SK8_FIELD("m_numIndices", 0x20, U32),
};
SK8_STRUCT_DESC(kIndexBuffer, "renderengine::IndexBuffer", 36, kIndexBufferFields, index_buffer_custom);

} // namespace

std::vector<VertexBufferUse> re_vertex_buffer_uses(ArenaSwap& sw) {
    std::vector<VertexBufferUse> out;
    Arena& a = sw.arena();
    auto obj = [&](uint32_t id, uint32_t type, uint32_t* index) {
        uint32_t off = 0;
        return id && sw.resolve(id, index, &off) && off == 0 && a.objects[*index].type_id == type;
    };
    auto add = [&](uint32_t vb, uint32_t vd, uint32_t stream, uint32_t via) {
        for (const VertexBufferUse& u : out)
            if (u.vb_index == vb && u.vd_index == vd && u.stream == stream) return;
        out.push_back({vb, vd, stream, via});
    };
    // Values of a pegasus object in source order. While its type has no description (the
    // pegasus lane registers them) nothing ever swaps the object, so it is still in the Xbox
    // byte order whatever direction this ArenaSwap runs in.
    auto rd = [&](const ArenaObject& ob, uint32_t off) {
        const TypeDesc* td = find_type(ob.type_id);
        if (td && td->cls == TypeClass::Described) return sw.object(ob.index).r32(off);
        return be32(ob.data.data() + off);
    };
    for (const ArenaObject& ob : a.objects) {
        uint32_t vd_id = 0, mh_id = 0, vb_id = 0;
        if (ob.type_id == kTypeRenderMeshData && ob.data.size() >= 0x30) {
            // pegasus::tRMeshData: 0x00 tAABB (2 x Vector4), 0x20 m_pVertexDescriptor,
            // 0x24 m_pMeshHelper, 0x28 m_pIndexBuffer, 0x2C m_pVertexBuffer (arena object ids)
            vd_id = rd(ob, 0x20);
            mh_id = rd(ob, 0x24);
            vb_id = rd(ob, 0x2C);
        } else if (ob.type_id == kTypeRenderBlendShapeData && ob.data.size() >= 8) {
            // pegasus::tRBlendShapeData: 0x00 m_pVertexDescriptor, 0x04 m_pMeshHelper
            vd_id = rd(ob, 0x00);
            mh_id = rd(ob, 0x04);
        } else {
            continue;
        }
        uint32_t vd = 0, mh = 0, vb = 0;
        if (!obj(vd_id, kTypeVertexDescriptor, &vd)) continue;
        if (obj(vb_id, kTypeVertexBuffer, &vb)) add(vb, vd, 0, ob.index);
        if (obj(mh_id, kTypeMeshHelper, &mh)) {
            // renderengine::MeshHelper: m_numIndexBuffers, m_numVertexBuffers, ids (index
            // buffers first); vertex buffer s feeds stream s
            SwapContext& m = sw.object(mh);
            if (m.size() < 8) continue;
            const uint32_t ni = m.r32(0), nv = m.r32(4);
            if (8 + 4ull * (ni + nv) > m.size()) continue;
            for (uint32_t s = 0; s < nv; ++s)
                if (obj(m.r32(8 + 4 * (ni + s)), kTypeVertexBuffer, &vb)) add(vb, vd, s, ob.index);
        }
    }
    return out;
}

void register_types_renderengine() {
    register_type({kTypeTexture, "TEXTURE", TypeClass::Described, &kTexture,
                   "renderengine_base xbox2/renderengine/texture.h, rwgtexture.cpp:730 (Unfix); d3d9gpu.h:2516"});
    register_type({kTypeVertexDescriptor, "VERTEXDESCRIPTOR", TypeClass::Described, &kVertexDescriptor,
                   "renderengine_base xbox2/renderengine/vertexdescriptor.h:77-87, 237-243"});
    register_type({kTypeVertexBuffer, "VERTEXBUFFER", TypeClass::Described, &kVertexBuffer,
                   "renderengine_base xbox2/renderengine/vertexbuffer.h, rwgvertexbuffer.cpp:228 (Fixup)"});
    register_type({kTypeIndexBuffer, "INDEXBUFFER", TypeClass::Described, &kIndexBuffer,
                   "renderengine_base xbox2/renderengine/indexbuffer.h, rwgindexbuffer.cpp:222 (Fixup)"});
}

} // namespace sk8
