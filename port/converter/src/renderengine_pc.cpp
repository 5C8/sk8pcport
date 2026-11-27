// renderengine resource types, PC layout pass (one-way): the little-endian Xbox headers the
// swap layer leaves become the Rw4* structs of port/renderengine_pc/include/rw4w32_abi.h, and
// each texture's pixel block becomes raw PC texture data (no header) (docs/design_render_pc.md 3.2-3.4).
// Object ids, object counts and the sizes of main-memory objects do not change; only the
// texture blocks of the GPU-data resource change size and alignment (Arena::write relays out).
#include "sk8conv/renderengine.h"

#include "rw4w32_abi.h"

#include <algorithm>
#include <cmath>

namespace sk8 {

namespace {

struct Owner {
    uint32_t count = 0, first = 0;
};

uint32_t whole_object(ArenaSwap& rd, uint32_t id, const ArenaObject& from, const char* what) {
    uint32_t index = 0, off = 0;
    if (!rd.resolve(id, &index, &off) || off)
        throw Error(strf("object #%u (%s): %s object id 0x%X does not name a whole object of this arena", from.index,
                         rw_type_name(from.type_id), what, id));
    return index;
}

} // namespace

const ArenaTarget& renderengine_pc_target() { return target_pc(); }

void renderengine_remap_to_pc(Arena& a) { remap_xb2_to_pc(a); }

bool renderengine_is_pc(const Arena& a) {
    if (a.target->endian != kLittle) return false;
    for (const ArenaObject& ob : a.objects)
    {
        if (ob.type_id == kTypeTexture && ob.data.size() == sizeof(Rw4Texture)) return true;   // Xbox: 52 bytes
        if (ob.type_id == kTypeVertexBuffer && ob.data.size() == sizeof(Rw4VertexBuffer)) return true;   // Xbox: 40
        if (ob.type_id == kTypeIndexBuffer && ob.data.size() == sizeof(Rw4IndexBuffer)) return true;     // Xbox: 36
    }
    return false;
}

uint32_t hend3n_to_dec3n(uint32_t v, float* max_err) {
    // HEND3N: x bits 0-10, y 11-21 (signed 11), z 22-31 (signed 10), Xenos snorm = max(v / (2^(n-1) - 1), -1)
    auto sext = [](uint32_t x, int bits) { return int32_t(x << (32 - bits)) >> (32 - bits); };
    const int32_t in[3] = {sext(v & 0x7FF, 11), sext((v >> 11) & 0x7FF, 11), sext(v >> 22, 10)};
    const int32_t scale[3] = {1023, 1023, 511};
    uint32_t out = 0;
    for (int k = 0; k < 3; ++k) {
        const float f = std::max(float(in[k]) / float(scale[k]), -1.0f);
        int32_t q = int32_t(std::lround(f * 511.0f));
        q = std::min(511, std::max(-511, q));
        if (max_err) *max_err = std::max(*max_err, std::fabs(float(q) / 511.0f - f));
        out |= (uint32_t(q) & 0x3FFu) << (10 * k);
    }
    return out;     // DEC3N: x bits 0-9, y 10-19, z 20-29, w (30-31) = 0
}

void renderengine_to_pc(Arena& a, ReConvertStats* stats) {
    // reader over the (little-endian) objects; nothing is swapped through it
    ArenaSwap rd(a, kLittle);
    std::vector<Owner> owners(a.objects.size());
    auto own = [&](uint32_t block, const ArenaObject& by) {
        const ArenaObject& b = a.objects[block];
        if (!is_base_resource_type(b.type_id))
            throw Error(strf("object #%u (%s): its data object #%u is a %s, not a base resource block", by.index,
                             rw_type_name(by.type_id), block, rw_type_name(b.type_id)));
        Owner& o = owners[block];
        if (o.count++ == 0) o.first = by.index;
        else
            throw Error(strf("base resource block #%u (0x%X bytes) is referenced by two objects: #%u (%s) and #%u (%s)", block,
                             b.size, o.first, rw_type_name(a.objects[o.first].type_id), by.index, rw_type_name(by.type_id)));
    };

    // The Xbox declaration each vertex buffer is drawn with (the swap layer has checked that
    // all its uses agree), read before the descriptors are rewritten.
    std::vector<int32_t> use_of(a.objects.size(), -1);
    std::vector<VertexBufferUse> uses = re_vertex_buffer_uses(rd);
    std::vector<VertexDecl> decls(a.objects.size());
    for (size_t k = 0; k < uses.size(); ++k) {
        if (use_of[uses[k].vb_index] < 0) use_of[uses[k].vb_index] = int32_t(k);
        if (decls[uses[k].vd_index].elements.empty()) decls[uses[k].vd_index] = read_vertex_decl(rd.object(uses[k].vd_index));
    }
    for (const ArenaObject& ob : a.objects)
        if (ob.type_id == kTypeVertexDescriptor && decls[ob.index].elements.empty()) decls[ob.index] = read_vertex_decl(rd.object(ob.index));

    const size_t count = a.objects.size();
    for (size_t i = 0; i < count; ++i) {
        ArenaObject& ob = a.objects[i];
        uint8_t* p = ob.data.data();
        switch (ob.type_id) {
        case kTypeTexture: {
            if (ob.data.size() == 40 || ob.data.size() == 36) {
                // PS3 renderengine::Texture (40 bytes; 36 in missingtexture.psg, little-endian after the swap layer) -> Rw4Texture
                const Ps3Texture t = Ps3Texture::decode(p, kLittle);
                const Ps3TextureFormat* f = t.info();
                if (!f) throw Error(strf("texture #%u: %s", ob.index, ("PS3 texture format not known: " + t.describe()).c_str()));
                if (t.width > 0xFFFF || t.height > 0xFFFF || t.depth > 0xFF || t.levels > 0xFF) throw Error(strf("texture #%u: size does not fit", ob.index));
                const uint32_t block = whole_object(rd, t.base_id, ob, "pixel data");
                own(block, ob);
                ArenaObject& px = a.objects[block];
                TextureData td;
                try {
                    td = ps3_to_pc_data(t, px.data.data(), px.data.size());
                } catch (const Error& e) {
                    throw Error(strf("texture #%u: %s", ob.index, e.what()));
                }
                px.data = std::move(td.bytes);
                px.align = RW4_TEXTURE_DATA_ALIGNMENT;
                px.tail.clear();
                px.gap = -1;
                std::vector<uint8_t> pc(sizeof(Rw4Texture), 0);
                uint8_t* q = pc.data();
                put_le32(q + 0x00, t.base_id);
                put_le16(q + 0x0C, RW4_D3DPOOL_MANAGED);
                put_le32(q + 0x10, f->d3d);
                put_le16(q + 0x14, uint16_t(t.width));
                put_le16(q + 0x16, uint16_t(t.height));
                q[0x18] = uint8_t(t.dimension == 3 ? t.depth : 1);
                q[0x19] = uint8_t(t.levels);
                q[0x1A] = uint8_t(t.cube ? RW4_TEXTYPE_CUBE : t.dimension == 3 ? RW4_TEXTYPE_VOLUME : RW4_TEXTYPE_2D);
                q[0x1B] = 0;
                ob.data = std::move(pc);
                ob.tail.clear();
                ob.gap = -1;
                break;
            }
            // Xbox D3DBaseTexture (52 bytes) -> PC renderengine::Texture (Rw4Texture, 28 bytes)
            if (ob.data.size() != 52) throw Error(strf("texture #%u: size %zu, expected the 52-byte Xbox header", ob.index, ob.data.size()));
            uint32_t w[13];
            for (int k = 0; k < 13; ++k) w[k] = le32(p + 4 * k);
            const XenosTexture t = XenosTexture::decode(w + 7);
            const Rw4TextureFormatMap* fm = Rw4FindTextureFormatByXbox(t.pixel_format);
            if (!fm) throw Error(strf("texture #%u: PixelFormat 0x%08X has no PC D3DFORMAT (rw4w32_abi.h g_rw4TextureFormats)", ob.index, t.pixel_format));
            if (t.dimension != kXDim2D && t.dimension != kXDimCube && t.dimension != kXDim3D) throw Error(strf("texture #%u: 1D texture", ob.index));
            if (t.width > 0xFFFF || t.height > 0xFFFF || t.depth > 0xFF || t.levels > 0xFF) throw Error(strf("texture #%u: size does not fit", ob.index));
            const uint32_t block = whole_object(rd, t.base_id, ob, "pixel data");
            own(block, ob);
            ArenaObject& px = a.objects[block];
            TextureData td;
            try {
                td = xenos_to_pc_data(t, px.data.data(), px.data.size(), true);
            } catch (const Error& e) {
                throw Error(strf("texture #%u: %s", ob.index, e.what()));
            }
            px.data = std::move(td.bytes);
            px.align = RW4_TEXTURE_DATA_ALIGNMENT;
            px.tail.clear();
            px.gap = -1;
            std::vector<uint8_t> pc(sizeof(Rw4Texture), 0);
            uint8_t* q = pc.data();
            put_le32(q + 0x00, t.base_id);                  // data: object id
            put_le16(q + 0x0C, RW4_D3DPOOL_MANAGED);
            put_le32(q + 0x10, fm->d3d);
            put_le16(q + 0x14, uint16_t(t.width));
            put_le16(q + 0x16, uint16_t(t.height));
            q[0x18] = uint8_t(t.dimension == kXDim3D ? t.depth : 1);
            q[0x19] = uint8_t(t.levels);
            q[0x1A] = uint8_t(t.dimension == kXDimCube ? RW4_TEXTYPE_CUBE : t.dimension == kXDim3D ? RW4_TEXTYPE_VOLUME : RW4_TEXTYPE_2D);
            q[0x1B] = 0;
            ob.data = std::move(pc);
            ob.tail.clear();
            ob.gap = -1;
            break;
        }
        case kTypeVertexBuffer: {
            // Xbox D3DVertexBuffer (40 bytes) -> PC renderengine::VertexBuffer (Rw4VertexBuffer, 16)
            if (ob.data.size() != 40) throw Error(strf("vertex buffer #%u: size %zu, expected the 40-byte Xbox header", ob.index, ob.data.size()));
            const uint32_t d0 = le32(p + 0x18), d1 = le32(p + 0x1C), size = le32(p + 0x20), type = le32(p + 0x24);
            if ((d0 & 3) != 3 || (d1 & 3) != 2 || ((d1 >> 2) & 0xFFFFFF) * 4 != size || type != 0)
                throw Error(strf("vertex buffer #%u: fetch constant 0x%08X 0x%08X / m_type %u not the static 8in32 form the PC layout assumes",
                                 ob.index, d0, d1, type));
            const uint32_t id = d0 >> 2;
            const uint32_t block = whole_object(rd, id, ob, "vertex data");
            own(block, ob);
            if (use_of[i] < 0) throw Error(strf("vertex buffer #%u is not paired with a vertex descriptor", ob.index));
            const VertexBufferUse& u = uses[size_t(use_of[i])];
            const VertexDecl& d = decls[u.vd_index];
            const uint32_t stride = d.stride_of(u.stream);
            // the data is little-endian already (swap layer); re-encode the Xbox-only types
            std::vector<uint8_t>& vx = a.objects[block].data;
            if (size > vx.size() || !stride) throw Error(strf("vertex buffer #%u: size / stride", ob.index));
            for (const VertexElement& e : d.elements) {
                if (e.stream != u.stream) continue;
                const Rw4DeclTypeMap* m = Rw4FindDeclTypeByXbox(e.format);
                if (!m) throw Error(strf("vertex buffer #%u: VertexFormat 0x%X has no PC D3DDECLTYPE", ob.index, e.format));
                if (!m->reencode) continue;
                for (uint32_t v = 0; v < size / stride; ++v) {
                    uint8_t* q = vx.data() + size_t(v) * stride + e.offset;
                    put_le32(q, hend3n_to_dec3n(le32(q), stats ? &stats->hend3n_max_err : nullptr));
                    if (stats) ++stats->hend3n_values;
                }
            }
            std::vector<uint8_t> pc(sizeof(Rw4VertexBuffer), 0);
            put_le32(pc.data() + 0x00, id);
            put_le32(pc.data() + 0x08, size);
            ob.data = std::move(pc);
            ob.tail.clear();
            ob.gap = -1;
            break;
        }
        case kTypeIndexBuffer: {
            // Xbox D3DIndexBuffer (36 bytes) -> PC renderengine::IndexBuffer (Rw4IndexBuffer, 16)
            if (ob.data.size() != 36) throw Error(strf("index buffer #%u: size %zu, expected the 36-byte Xbox header", ob.index, ob.data.size()));
            const uint32_t common = le32(p), id = le32(p + 0x18), num = le32(p + 0x20);
            const uint32_t block = whole_object(rd, id, ob, "index data");
            own(block, ob);
            const bool index32 = (common & RW4_COMMON_INDEX32) != 0;
            if (uint64_t(num) * (index32 ? 4 : 2) > a.objects[block].data.size()) throw Error(strf("index buffer #%u: indices past the data", ob.index));
            std::vector<uint8_t> pc(sizeof(Rw4IndexBuffer), 0);
            put_le32(pc.data() + 0x00, num);
            put_le32(pc.data() + 0x04, id);
            put_le32(pc.data() + 0x0C, index32 ? RW4_INDEXBUFFER_FLAG_INDEX32 : 0);
            ob.data = std::move(pc);
            ob.tail.clear();
            ob.gap = -1;
            break;
        }
        case kTypeVertexDescriptor: {
            // Xbox VertexDescriptor (16 + 17n) -> PC renderengine::VertexDescriptor (16 + 16n)
            const VertexDecl& d = decls[i];
            const uint32_t n = uint32_t(d.elements.size());
            if (ob.data.size() < 16 + 17ull * n) throw Error(strf("vertex descriptor #%u: size", ob.index));
            if (le16(p + 0x0C) != 0) throw Error(strf("vertex descriptor #%u: instance streams 0x%X (no PC field)", ob.index, le16(p + 0x0C)));
            if (n > 255) throw Error(strf("vertex descriptor #%u: %u elements", ob.index, n));
            std::vector<uint8_t> pc(RW4_VERTEXDESCRIPTOR_SIZE(n), 0);
            uint8_t* q = pc.data();
            uint32_t streams = 0;
            for (const VertexElement& e : d.elements) streams = std::max<uint32_t>(streams, e.stream + 1u);
            put_le32(q + 0x00, 1);
            put_le32(q + 0x08, le32(p + 0x04));        // m_typesFlags
            q[0x0C] = uint8_t(n);
            q[0x0D] = uint8_t(streams);
            for (uint32_t k = 0; k < n; ++k) {
                const VertexElement& e = d.elements[k];
                const Rw4DeclTypeMap* m = Rw4FindDeclTypeByXbox(e.format);
                if (!m) throw Error(strf("vertex descriptor #%u: VertexFormat 0x%X has no PC D3DDECLTYPE", ob.index, e.format));
                if (e.stream > 255 || d.stride_of(e.stream) > 255) throw Error(strf("vertex descriptor #%u: stream / stride", ob.index));
                uint8_t* el = q + 0x10 + 16 * k;
                el[0x0] = uint8_t(e.stream);
                el[0x1] = uint8_t(d.stride_of(e.stream));
                put_le16(el + 0x2, e.offset);
                el[0x4] = m->pc;
                el[0x8] = e.method;
                el[0x9] = e.usage;
                el[0xA] = e.usage_index;
                el[0xB] = e.type;
                put_le32(el + 0xC, e.element_class);
            }
            ob.data = std::move(pc);
            ob.tail.clear();
            ob.gap = -1;
            break;
        }
        default: break;
        }
    }
    // every GPU-data block belongs to exactly one typed object
    for (const ArenaObject& ob : a.objects)
        if (is_base_resource_type(ob.type_id) && owners[ob.index].count == 0)
            throw Error(strf("base resource block #%u (0x%zX bytes) is not referenced by any texture, vertex buffer or index buffer",
                             ob.index, ob.data.size()));
}

} // namespace sk8
