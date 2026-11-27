// Vertex data: byte swap per element, by the swap unit of the element's VertexFormat
// (docs/design_render_pc.md 2.3: "swap each element by its swap unit, change nothing else").
// The format table is g_rePcVertexFormats of port/renderengine_pc/include/re_pc_format_tables.h.
#include "sk8conv/renderengine.h"

#include "re_pc_format_tables.h"

#include <algorithm>

namespace sk8 {

const VertexFormatInfo* vertex_format_info(uint32_t f) {
    static std::vector<VertexFormatInfo> table = [] {
        std::vector<VertexFormatInfo> v;
        for (size_t i = 0; i < RE_PC_NUM_VERTEX_FORMATS; ++i) {
            const RePcVertexFormatInfo& s = g_rePcVertexFormats[i];
            v.push_back({s.xboxFormat, s.sizeBytes, s.swapUnit, s.name});
        }
        return v;
    }();
    for (const VertexFormatInfo& i : table)
        if (i.format == f) return &i;
    return nullptr;
}

// renderengine::VertexDescriptor, include/xbox2/renderengine/vertexdescriptor.h:237-243:
//   0x08 u16 m_numElements; 0x10 Element[n] {u16 stream, u16 offset, u32 format, u8 method,
//   usage, usageIndex, type, u32 elementClass}; then the stride bytes, indexed by stream.
VertexDecl read_vertex_decl(SwapContext& c) {
    VertexDecl d;
    const uint32_t n = c.r16(0x08);
    if (16 + 17ull * n > c.size()) throw Error(strf("vertex descriptor: %u elements do not fit %zu bytes", n, c.size()));
    d.elements.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = 0x10 + 16 * i;
        VertexElement& el = d.elements[i];
        el.stream = c.r16(e);
        el.offset = c.r16(e + 2);
        el.format = c.r32(e + 4);
        el.method = c.r8(e + 8);
        el.usage = c.r8(e + 9);
        el.usage_index = c.r8(e + 10);
        el.type = c.r8(e + 11);
        el.element_class = c.r32(e + 12);
    }
    d.strides.resize(n);
    for (uint32_t i = 0; i < n; ++i) d.strides[i] = c.r8(0x10 + 16 * n + i);
    return d;
}

std::string VertexDecl::signature(uint32_t stream) const {
    std::string s = strf("%u:", stride_of(stream));
    std::vector<const VertexElement*> el;
    for (const VertexElement& e : elements)
        if (e.stream == stream) el.push_back(&e);
    std::stable_sort(el.begin(), el.end(), [](const VertexElement* a, const VertexElement* b) { return a->offset < b->offset; });
    for (const VertexElement* e : el) {
        const VertexFormatInfo* fi = vertex_format_info(e->format);
        s += strf("%u=%s/%u.%u ", e->offset, fi ? fi->name : strf("0x%X", e->format).c_str(), e->usage, e->usage_index);
    }
    if (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

bool vertex_swap_plan(const VertexDecl& decl, uint32_t stream, std::vector<VertexSwapRun>* runs, std::string* why) {
    const uint32_t stride = decl.stride_of(stream);
    runs->clear();
    if (!stride) {
        if (why) *why = strf("stream %u has no stride", stream);
        return false;
    }
    std::vector<uint8_t> used(stride, 0);
    for (const VertexElement& e : decl.elements) {
        if (e.stream != stream) continue;
        const VertexFormatInfo* fi = vertex_format_info(e.format);
        if (!fi) {
            if (why) *why = strf("unknown VertexFormat 0x%X", e.format);
            return false;
        }
        if (uint32_t(e.offset) + fi->size > stride) {
            if (why) *why = strf("element at %u (%s) runs past the stride %u", e.offset, fi->name, stride);
            return false;
        }
        bool dup = true, free_ = true;
        for (uint32_t i = 0; i < fi->size; ++i) {
            uint8_t want = uint8_t(fi->swap_unit | (i % fi->swap_unit == 0 ? 0x80 : 0));
            if (used[e.offset + i]) free_ = false;
            if (used[e.offset + i] != want) dup = false;
        }
        if (dup) continue;      // two elements reading the same bytes the same way
        if (!free_) {
            if (why) *why = strf("element at %u (%s) overlaps another element with a different layout", e.offset, fi->name);
            return false;
        }
        for (uint32_t i = 0; i < fi->size; ++i) used[e.offset + i] = uint8_t(fi->swap_unit | (i % fi->swap_unit == 0 ? 0x80 : 0));
        runs->push_back({e.offset, fi->swap_unit, uint32_t(fi->size / fi->swap_unit)});
    }
    return true;
}

bool swap_vertices(uint8_t* data, size_t size, const VertexDecl& decl, uint32_t stream, std::string* why) {
    std::vector<VertexSwapRun> runs;
    if (!vertex_swap_plan(decl, stream, &runs, why)) return false;
    const uint32_t stride = decl.stride_of(stream);
    const size_t count = size / stride;
    for (size_t v = 0; v < count; ++v) {
        uint8_t* p = data + v * stride;
        for (const VertexSwapRun& r : runs)
            for (uint32_t k = 0; k < r.count; ++k) swap_bytes(p + r.offset + k * r.unit, r.unit);
    }
    return true;
}

} // namespace sk8
