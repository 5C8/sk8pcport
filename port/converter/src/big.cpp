#include "sk8conv/big.h"
#include "sk8conv/job.h"
#include "sk8conv/refpack.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <numeric>

namespace sk8 {

uint32_t djb2(const std::string& s) {
    uint32_t h = 5381;
    for (unsigned char c : s) h = h * 33 + c;
    return h;
}

// ------------------------------------------------------------------ .bh

BhIndex BhIndex::parse(const uint8_t* p, size_t n, Endian ee) {
    BhIndex b;
    if (n < 32 || memcmp(p, "Viv4", 4) != 0) throw Error("not a Viv4 .bh index");
    uint32_t count = be32(p + 8);
    if (uint64_t(count) * 16 + 20 > n) throw Error(".bh index truncated");
    b.entries.resize(count);
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* e = p + 16 + size_t(i) * 16;
        b.entries[i] = {ee.r32(e), ee.r32(e + 4), ee.r32(e + 8), ee.r32(e + 12)};
    }
    b.big_size = ee.r32(p + 16 + size_t(count) * 16);
    return b;
}

std::vector<uint8_t> BhIndex::build(Endian ee) const {
    uint32_t size = uint32_t(16 + entries.size() * 16 + 16);
    std::vector<uint8_t> p(size, 0);
    memcpy(p.data(), "Viv4", 4);
    put_le32(&p[4], size);
    put_be32(&p[8], uint32_t(entries.size()));
    put_be32(&p[12], size);
    for (size_t i = 0; i < entries.size(); ++i) {
        uint8_t* e = &p[16 + i * 16];
        ee.w32(e, entries[i].offset);
        ee.w32(e + 4, entries[i].stored_size);
        ee.w32(e + 8, entries[i].size);
        ee.w32(e + 12, entries[i].hash);
    }
    ee.w32(&p[16 + entries.size() * 16], big_size);
    return p;
}

// ------------------------------------------------------------------ reading

void BigArchive::open(const std::string& path) {
    file_.open(path);
    entries.clear();
    if (file_.size() < 16) throw Error(path + ": too small for a BIG archive");
    uint8_t head[16];
    file_.read_at(0, head, 16);
    if (memcmp(head, "BIGF", 4) != 0 && memcmp(head, "BIG4", 4) != 0)
        throw Error(strf("%s: unsupported archive magic %02X %02X %02X %02X", path.c_str(), head[0], head[1],
                         head[2], head[3]));
    memcpy(type, head, 4);
    arc_size_field = le32(head + 4);
    uint32_t num = be32(head + 8);
    header_size = be32(head + 12);
    if (header_size < 16 || header_size > file_.size()) throw Error(path + ": bad BIG header size");
    std::vector<uint8_t> hdr = file_.read_vec(0, header_size);
    size_t pos = 16;
    entries.reserve(num);
    for (uint32_t i = 0; i < num; ++i) {
        if (pos + 9 > hdr.size()) throw Error(path + ": BIG table runs past the header");
        BigEntry e;
        e.offset = be32(&hdr[pos]);
        e.stored_size = e.size = be32(&hdr[pos + 4]);
        pos += 8;
        size_t end = pos;
        while (end < hdr.size() && hdr[end]) ++end;
        if (end >= hdr.size()) throw Error(path + ": unterminated name in BIG table");
        e.name.assign(reinterpret_cast<const char*>(&hdr[pos]), end - pos);
        pos = end + 1;
        if (uint64_t(e.offset) + e.stored_size > file_.size())
            throw Error(strf("%s: member %s lies outside the archive", path.c_str(), e.name.c_str()));
        entries.push_back(std::move(e));
    }
    trailer.assign(hdr.begin() + long(pos), hdr.end());

    uint32_t bits = 0;
    data_end = header_size;
    for (const BigEntry& e : entries) {
        if (e.stored_size) bits |= e.offset;
        data_end = std::max(data_end, e.offset + e.stored_size);
    }
    data_align = bits ? std::min<uint32_t>(bits & (0u - bits), 4096) : 64;
    tail = file_.read_vec(data_end, size_t(file_.size() - data_end));

    // The table has no compression flag; the game sniffs the RefPack signature
    // (rwbighandler.cpp:518), so do the same.
    for (BigEntry& e : entries) {
        if (e.stored_size < 6) continue;
        uint8_t h[16];
        size_t k = std::min<size_t>(e.stored_size, sizeof h);
        file_.read_at(e.offset, h, k);
        uint32_t usize = 0;
        if (refpack_sniff(h, k, e.stored_size, &usize)) {
            e.compressed = true;
            e.size = usize;
        }
    }
}

std::vector<uint8_t> BigArchive::read_stored(size_t i) const {
    const BigEntry& e = entries.at(i);
    return file_.read_vec(e.offset, e.stored_size);
}

std::vector<uint8_t> BigArchive::read_head(size_t i, size_t n) const {
    const BigEntry& e = entries.at(i);
    return file_.read_vec(e.offset, std::min<size_t>(n, e.stored_size));
}

std::vector<uint8_t> BigArchive::read(size_t i) const {
    std::vector<uint8_t> s = read_stored(i);
    if (!entries[i].compressed) return s;
    std::vector<uint8_t> out;
    try {
        refpack_decompress(s.data(), s.size(), out);
    } catch (const Error& e) {
        throw Error(file_.path() + ": " + entries[i].name + ": " + e.what());
    }
    return out;
}

// ------------------------------------------------------------------ sinks

FileSink::FileSink(const std::string& path) : path_(path) {
    std::string d = dir_of(path);
    if (!d.empty()) make_dirs(d);
#ifdef _WIN32
    f_ = _wfopen(std::filesystem::u8path(path).wstring().c_str(), L"wb");   // UTF-8 path (non-ASCII folders)
#else
    f_ = fopen(path.c_str(), "wb");
#endif
    if (!f_) throw Error("cannot create " + path);
}
FileSink::~FileSink() { close(); }
void FileSink::close() {
    if (f_) fclose(static_cast<FILE*>(f_));
    f_ = nullptr;
}
void FileSink::write(const uint8_t* p, size_t n) {
    if (n && fwrite(p, 1, n, static_cast<FILE*>(f_)) != n) throw Error("write failed: " + path_);
    size_ += n;
}
void FileSink::write_at(uint64_t off, const uint8_t* p, size_t n) {
    FILE* f = static_cast<FILE*>(f_);
    fflush(f);
#ifdef _WIN32
    if (_fseeki64(f, (long long)off, SEEK_SET) != 0) throw Error("seek failed: " + path_);
#else
    if (fseeko(f, off_t(off), SEEK_SET) != 0) throw Error("seek failed: " + path_);
#endif
    if (n && fwrite(p, 1, n, f) != n) throw Error("write failed: " + path_);
    fflush(f);
#ifdef _WIN32
    _fseeki64(f, 0, SEEK_END);
#else
    fseeko(f, 0, SEEK_END);
#endif
}

// ------------------------------------------------------------------ writing

BigWriteResult write_big(Sink& out, const std::vector<std::string>& names,
                         const std::function<BigMember(size_t)>& fetch, const BigWriteOptions& opt) {
    const size_t n = names.size();
    BigWriteResult res;
    res.entries.resize(n);
    size_t header_len = 16 + opt.trailer.size();
    for (size_t i = 0; i < n; ++i) {
        res.entries[i].name = names[i];
        header_len += 8 + names[i].size() + 1;
    }
    const uint32_t align = opt.data_align ? opt.data_align : 1;
    uint64_t pos = align_up64(header_len, align);
    {
        std::vector<uint8_t> z(size_t(pos), 0);
        out.write(z.data(), z.size());
    }

    std::vector<uint32_t> order = opt.data_order;
    if (order.empty()) {
        order.resize(n);
        std::iota(order.begin(), order.end(), 0u);
    }
    if (order.size() != n) throw Error("write_big: data_order does not list every member");

    struct Packed {
        std::vector<uint8_t> bytes;
        uint32_t size = 0;
        bool compressed = false;
        bool offset_zero = false;
    };
    unsigned threads = opt.threads ? opt.threads : default_threads();
    bool any_compressed = false;
    static const uint8_t zeros[4096] = {0};
    // members are packed on the workers and written here in order while the next ones are packed
    std::vector<Packed> packed(n);
    ordered_pipeline(n, threads, size_t(threads) * 4, [&](size_t k, unsigned) {
            BigMember m = fetch(order[k]);
            Packed& p = packed[k];
            if (m.stored) {
                p.compressed = m.stored_compressed;
                p.size = m.stored_compressed ? m.unpacked_size : uint32_t(m.data.size());
                p.offset_zero = m.offset_zero;
                p.bytes = std::move(m.data);
                return;
            }
            p.size = uint32_t(m.data.size());
            if (opt.compress && m.data.size() >= 16) {
                std::vector<uint8_t> c;
                refpack_compress(m.data.data(), m.data.size(), c, opt.effort);
                if (c.size() < m.data.size()) {
                    p.bytes = std::move(c);
                    p.compressed = true;
                    return;
                }
            }
            // Stored raw. A raw member that happens to begin with a RefPack signature would be
            // decompressed by the game, so it must be packed even if that makes it larger.
            if (refpack_parse_header(m.data.data(), m.data.size(), nullptr)) {
                refpack_compress(m.data.data(), m.data.size(), p.bytes, opt.effort);
                p.compressed = true;
                return;
            }
            p.bytes = std::move(m.data);
        }, [&](size_t k) {
            Packed& p = packed[k];
            BigEntry& e = res.entries[order[k]];
            uint64_t a = align_up64(pos, align);
            for (uint64_t gap = a - pos; gap;) {
                size_t z = size_t(std::min<uint64_t>(gap, sizeof zeros));
                out.write(zeros, z);
                gap -= z;
            }
            pos = a;
            if (pos + p.bytes.size() > 0xFFFFFFFFull) throw Error("write_big: archive exceeds 4 GB");
            e.offset = (p.bytes.empty() && p.offset_zero) ? 0 : uint32_t(pos);
            e.stored_size = uint32_t(p.bytes.size());
            e.size = p.size;
            e.compressed = p.compressed;
            any_compressed |= p.compressed;
            out.write(p.bytes.data(), p.bytes.size());
            pos += p.bytes.size();
            res.packed_bytes += p.bytes.size();
            res.unpacked_bytes += p.size;
            std::vector<uint8_t>().swap(p.bytes);
        });
    out.write(opt.tail.data(), opt.tail.size());

    std::vector<uint8_t> trailer = opt.trailer;
    if (opt.fix_trailer_flag && trailer.size() >= 8 && memcmp(trailer.data(), "L282\x15\x05", 6) == 0)
        trailer[7] = any_compressed ? (memcmp(opt.type, "BIG4", 4) == 0 ? 1 : 3) : 0;

    std::vector<uint8_t> h(header_len, 0);
    memcpy(h.data(), opt.type, 4);
    put_le32(&h[4], uint32_t(pos));
    put_be32(&h[8], uint32_t(n));
    put_be32(&h[12], uint32_t(header_len));
    size_t o = 16;
    for (const BigEntry& e : res.entries) {
        put_be32(&h[o], e.offset);
        put_be32(&h[o + 4], e.stored_size);
        memcpy(&h[o + 8], e.name.c_str(), e.name.size() + 1);
        o += 8 + e.name.size() + 1;
    }
    if (!trailer.empty()) memcpy(&h[o], trailer.data(), trailer.size());
    out.write_at(0, h.data(), h.size());

    res.bh.entries.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const BigEntry& e = res.entries[i];
        uint32_t unpack = 0;
        // an empty member shares its offset with the next one and reports that member's size
        for (size_t j = i; j < n && res.entries[j].offset == e.offset; ++j) {
            if (res.entries[j].stored_size) {
                if (res.entries[j].compressed) unpack = res.entries[j].size;
                break;
            }
        }
        res.bh.entries[i] = {e.offset, e.stored_size, unpack, djb2(e.name)};
    }
    res.bh.big_size = uint32_t(pos);
    return res;
}

} // namespace sk8
