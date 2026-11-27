// Stream / asset tables with N-class resource descriptors (sk8/code/assets/collectionrequest.h).
#include "sk8conv/tree.h"

#include <cstring>

namespace sk8 {

bool ResDesc::operator==(const ResDesc& o) const {
    if (n != o.n) return false;
    for (unsigned i = 0; i < n; ++i)
        if (size[i] != o.size[i] || align[i] != o.align[i]) return false;
    return true;
}

std::string ResDesc::text() const {
    std::string s;
    for (unsigned i = 0; i < n; ++i) s += strf("%s(0x%X,%u)", i ? " " : "", size[i], align[i]);
    return s;
}

ResDesc arena_descriptor(const Arena& a) {
    ResDesc d;
    d.n = a.target->num_resources;
    for (unsigned i = 0; i < d.n; ++i) {
        d.size[i] = a.res_size[i];
        d.align[i] = a.res_align[i];
    }
    return d;
}

ResDesc descriptor_xb2_to_pc(const ResDesc& d) {
    if (d.n == 4) return d;
    if (d.n == 6) {
        // PS3 (docs/ps3_source.md): 0 main, 1 disposable, 4 / 5 GPU data -> PC 0, 1, 1, 1; 2 / 3 unknown
        for (unsigned r : {2u, 3u})
            if (d.size[r]) throw Error(strf("descriptor uses PS3 class %u (0x%X bytes): its meaning is not known", r, d.size[r]));
        static const unsigned kMap[6] = {0, 1, 2, 3, 1, 1};
        ResDesc o;
        o.n = 4;
        for (unsigned i = 0; i < 4; ++i) o.align[i] = 1;
        for (unsigned s = 0; s < 6; ++s) {
            o.size[kMap[s]] += d.size[s];
            if (d.align[s] > o.align[kMap[s]]) o.align[kMap[s]] = d.align[s];
        }
        return o;
    }
    if (d.n != 5) throw Error(strf("descriptor with %u classes", d.n));
    for (unsigned r : {1u, 3u, 4u})
        if (d.size[r]) throw Error(strf("descriptor uses Xbox class %u (0x%X bytes): no PC class for it", r, d.size[r]));
    ResDesc o;
    o.n = 4;
    const ResourceRemap& m = remap_xb2_to_4();
    for (unsigned i = 0; i < 4; ++i) o.align[i] = 1;
    for (unsigned s = 0; s < 5; ++s) {
        const unsigned t = m.to[s];
        o.size[t] += d.size[s];
        if (d.align[s] > o.align[t]) o.align[t] = d.align[s];
    }
    return o;
}

uint32_t asset_map_entry_size(unsigned classes) { return 8 + 4 + 4 + classes * 8 + 4 + 4; }

AssetMap AssetMap::parse(const uint8_t* p, size_t n, Endian e, unsigned classes) {
    AssetMap t;
    Bytes b(p, n, e);
    if (n < 0x18 || memcmp(p, "ATOC", 4) != 0) throw Error("not an ATOC asset table");
    t.version = b.u32(4);
    t.stamp = b.u64(8);
    const uint32_t num = b.u32(0x10);
    t.names = b.u32(0x14);
    const uint32_t es = asset_map_entry_size(classes);
    size_t o = 0x18;
    b.need(o, size_t(num) * es);
    t.entries.resize(num);
    for (uint32_t i = 0; i < num; ++i, o += es) {
        AssetMapEntry& a = t.entries[i];
        a.id = b.u64(o);
        a.type = b.u32(o + 8);
        a.size = b.u32(o + 12);
        a.desc.n = classes;
        for (unsigned k = 0; k < classes; ++k) {
            a.desc.size[k] = b.u32(o + 16 + k * 8);
            a.desc.align[k] = b.u32(o + 20 + k * 8);
        }
        a.name = b.u32(o + 16 + classes * 8);
        a.unused = b.u32(o + 20 + classes * 8);
    }
    if (t.names && t.names != o) throw Error(strf("ATOC name table at 0x%X, entries end at 0x%zX", t.names, o));
    t.trailer.assign(p + o, p + n);
    return t;
}

std::vector<uint8_t> AssetMap::build(Endian e, unsigned classes) const {
    Writer w(e);
    w.bytes(reinterpret_cast<const uint8_t*>("ATOC"), 4);
    w.u32(version);
    w.u64(stamp);
    w.u32(uint32_t(entries.size()));
    w.u32(names ? 0x18 + uint32_t(entries.size()) * asset_map_entry_size(classes) : 0);
    for (const AssetMapEntry& a : entries) {
        if (a.desc.n != classes) throw Error(strf("ATOC entry %016llX has %u classes, table %u", (unsigned long long)a.id, a.desc.n, classes));
        w.u64(a.id);
        w.u32(a.type);
        w.u32(a.size);
        for (unsigned k = 0; k < classes; ++k) {
            w.u32(a.desc.size[k]);
            w.u32(a.desc.align[k]);
        }
        w.u32(a.name);
        w.u32(a.unused);
    }
    w.bytes(trailer);
    return std::move(w.buf);
}

std::string AssetMap::name_of(const AssetMapEntry& en) const {
    if (!names || en.name >= trailer.size()) return "";
    const char* s = reinterpret_cast<const char*>(trailer.data()) + en.name;
    size_t len = strnlen(s, trailer.size() - en.name);
    return std::string(s, len);
}

CollectionMap CollectionMap::parse(const uint8_t* p, size_t n, Endian e) {
    CollectionMap m;
    Bytes b(p, n, e);
    if (n < 32 || memcmp(p, "CMAP", 4) != 0) throw Error("not a CMAP collection map");
    m.version = b.u32(4);
    m.stamp = b.u64(8);
    const uint32_t num = b.u32(0x10);
    m.format = b.u32(0x14);
    m.name_table = b.u32(0x18);
    m.pad = b.u32(0x1C);
    b.need(32, size_t(num) * 40);
    for (uint32_t i = 0; i < num; ++i) {
        const size_t o = 32 + size_t(i) * 40;
        CollectionMapEntry c;
        c.id = b.u64(o);
        c.parent = b.u64(o + 8);
        c.offset = b.u32(o + 16);
        c.size = b.u32(o + 20);
        c.num_assets = b.u32(o + 24);
        c.name = b.u32(o + 28);
        c.pad = b.u32(o + 32);
        if (b.u32(o + 36)) throw Error("CMAP entry: non-zero bytes in the struct's tail padding");
        m.entries.push_back(c);
    }
    m.trailer.assign(p + 32 + size_t(num) * 40, p + n);
    return m;
}

std::vector<uint8_t> CollectionMap::build(Endian e) const {
    Writer w(e);
    w.bytes(reinterpret_cast<const uint8_t*>("CMAP"), 4);
    w.u32(version);
    w.u64(stamp);
    w.u32(uint32_t(entries.size()));
    w.u32(format);
    w.u32(name_table);
    w.u32(pad);
    for (const CollectionMapEntry& c : entries) {
        w.u64(c.id);
        w.u64(c.parent);
        w.u32(c.offset);
        w.u32(c.size);
        w.u32(c.num_assets);
        w.u32(c.name);
        w.u32(c.pad);
        w.u32(0);
    }
    w.bytes(trailer);
    return std::move(w.buf);
}

namespace {

// header {id[4], u32 version, u64 stamp, u32 count, (pad to 24)}, entries {u64 id, u8 x8 | u32 ...}
std::vector<uint8_t> swap_table(const uint8_t* p, size_t n, Endian from, const char* magic, uint32_t entry_size,
                                uint32_t bytes_after_id, std::vector<uint64_t>* ids) {
    if (n < 24 || memcmp(p, magic, 4) != 0) throw Error(std::string("not a ") + magic + " table");
    Bytes b(p, n, from);
    const uint32_t count = b.u32(0x10);
    if (24 + uint64_t(count) * entry_size != n)
        throw Error(strf("%s table: %u entries of %u bytes + 24 != %zu bytes", magic, count, entry_size, n));
    std::vector<uint8_t> out(p, p + n);
    uint8_t* q = out.data();
    swap_bytes(q + 4, 4);
    swap_bytes(q + 8, 8);
    swap_bytes(q + 0x10, 4);
    swap_bytes(q + 0x14, 4);       // struct padding (zero in the shipped files)
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t* en = q + 24 + size_t(i) * entry_size;
        if (ids) ids->push_back(b.u64(24 + size_t(i) * entry_size));
        swap_bytes(en, 8);
        for (uint32_t o = 8 + bytes_after_id; o < entry_size; o += 4) swap_bytes(en + o, 4);
    }
    return out;
}

} // namespace

std::vector<uint8_t> swap_space_table(const uint8_t* p, size_t n, Endian from, std::vector<uint64_t>* ids) {
    // tCollectionSpaceEntry: u64 id, u8 LOD, u8 pad[7] (bytes, kept), 4 x Vector4 float
    return swap_table(p, n, from, "CSPA", 80, 8, ids);
}

std::vector<uint8_t> swap_minimap_table(const uint8_t* p, size_t n, Endian from, std::vector<uint64_t>* ids) {
    // tMiniMapEntry: u64 id, float x, float y
    return swap_table(p, n, from, "MMAP", 16, 0, ids);
}

} // namespace sk8
