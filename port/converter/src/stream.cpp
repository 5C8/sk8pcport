#include "sk8conv/stream.h"
#include "sk8conv/refpack.h"

namespace sk8 {

XsfFile XsfFile::scan(const InputFile& f, Endian e) {
    XsfFile x;
    uint8_t h[0x20];
    if (f.size() < sizeof h) throw Error(f.path() + ": too small for a stream file");
    f.read_at(0, h, sizeof h);
    if (memcmp(h, "SFIL", 4) != 0) throw Error(f.path() + ": not an SFIL stream file");
    x.version = e.r32(h + 4);
    x.stamp = e.r64(h + 8);
    x.header_size = e.r32(h + 0x10);
    x.num_collections = e.r32(h + 0x14);
    x.format = e.r32(h + 0x18);
    if (x.version != 2) throw Error(strf("%s: stream version %u, expected 2", f.path().c_str(), x.version));
    if (x.format > 1) throw Error(strf("%s: unknown stream format %u", f.path().c_str(), x.format));
    uint64_t o = x.header_size;
    while (o + 20 <= f.size()) {
        uint8_t r[20];
        f.read_at(o, r, sizeof r);
        XsfRecord rec;
        rec.id = e.r64(r);
        rec.size = e.r32(r + 8);
        rec.offset = e.r32(r + 12);
        rec.stride = e.r32(r + 16);
        rec.record_offset = o;
        if (rec.offset < 20 || rec.stride < uint64_t(rec.offset) + rec.size || o + rec.stride > f.size()) break;
        x.records.push_back(rec);
        o += rec.stride;
    }
    x.trailing_bytes = f.size() - o;
    return x;
}

std::vector<uint8_t> XsfFile::read_stored(const InputFile& f, const XsfRecord& r) const {
    return f.read_vec(r.record_offset + r.offset, r.size);
}

std::vector<uint8_t> XsfFile::read_asset(const InputFile& f, const XsfRecord& r) const {
    std::vector<uint8_t> s = read_stored(f, r);
    if (format == 0) return s;
    std::vector<uint8_t> out;
    refpack_decompress(s.data(), s.size(), out);
    return out;
}

AtocFile AtocFile::parse(const uint8_t* p, size_t n, Endian e) {
    AtocFile t;
    Bytes b(p, n, e);
    if (n < 0x18 || memcmp(p, "ATOC", 4) != 0) throw Error("not an ATOC asset table");
    t.version = b.u32(4);
    t.stamp = b.u64(8);
    uint32_t num = b.u32(0x10);
    t.names = b.u32(0x14);
    size_t o = 0x18;
    b.need(o, size_t(num) * 64);
    t.entries.resize(num);
    for (uint32_t i = 0; i < num; ++i, o += 64) {
        AtocEntry& a = t.entries[i];
        a.id = b.u64(o);
        a.type = b.u32(o + 8);
        a.size = b.u32(o + 12);
        for (int k = 0; k < 5; ++k) {
            a.res_size[k] = b.u32(o + 16 + k * 8);
            a.res_align[k] = b.u32(o + 20 + k * 8);
        }
        a.name = b.u32(o + 56);
        a.unused = b.u32(o + 60);
    }
    t.trailer.assign(p + o, p + n);
    return t;
}

std::vector<uint8_t> AtocFile::build(Endian e) const {
    Writer w(e);
    w.bytes(reinterpret_cast<const uint8_t*>("ATOC"), 4);
    w.u32(version);
    w.u64(stamp);
    w.u32(uint32_t(entries.size()));
    w.u32(names);
    for (const AtocEntry& a : entries) {
        w.u64(a.id);
        w.u32(a.type);
        w.u32(a.size);
        for (int k = 0; k < 5; ++k) {
            w.u32(a.res_size[k]);
            w.u32(a.res_align[k]);
        }
        w.u32(a.name);
        w.u32(a.unused);
    }
    w.bytes(trailer);
    return std::move(w.buf);
}

} // namespace sk8
