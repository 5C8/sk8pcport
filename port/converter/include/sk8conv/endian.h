// Endian-explicit byte access. No host-endian assumptions anywhere: every read and write goes
// through byte shifts, so the same code runs on little- and big-endian hosts, 32- or 64-bit.
#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace sk8 {

struct Error : std::runtime_error {
    explicit Error(const std::string& m) : std::runtime_error(m) {}
};

std::string strf(const char* fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 1, 2)))
#endif
    ;

inline uint16_t be16(const uint8_t* p) { return uint16_t((p[0] << 8) | p[1]); }
inline uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}
inline uint64_t be64(const uint8_t* p) { return (uint64_t(be32(p)) << 32) | be32(p + 4); }
inline uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }
inline uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
inline uint64_t le64(const uint8_t* p) { return uint64_t(le32(p)) | (uint64_t(le32(p + 4)) << 32); }

inline void put_be16(uint8_t* p, uint16_t v) { p[0] = uint8_t(v >> 8); p[1] = uint8_t(v); }
inline void put_be32(uint8_t* p, uint32_t v) {
    p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v);
}
inline void put_be64(uint8_t* p, uint64_t v) { put_be32(p, uint32_t(v >> 32)); put_be32(p + 4, uint32_t(v)); }
inline void put_le16(uint8_t* p, uint16_t v) { p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); }
inline void put_le32(uint8_t* p, uint32_t v) {
    p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); p[2] = uint8_t(v >> 16); p[3] = uint8_t(v >> 24);
}
inline void put_le64(uint8_t* p, uint64_t v) { put_le32(p, uint32_t(v)); put_le32(p + 4, uint32_t(v >> 32)); }

// Byte order of a data block, chosen at run time.
struct Endian {
    bool big = true;
    constexpr Endian() = default;
    constexpr explicit Endian(bool b) : big(b) {}
    uint16_t r16(const uint8_t* p) const { return big ? be16(p) : le16(p); }
    uint32_t r32(const uint8_t* p) const { return big ? be32(p) : le32(p); }
    uint64_t r64(const uint8_t* p) const { return big ? be64(p) : le64(p); }
    void w16(uint8_t* p, uint16_t v) const { if (big) put_be16(p, v); else put_le16(p, v); }
    void w32(uint8_t* p, uint32_t v) const { if (big) put_be32(p, v); else put_le32(p, v); }
    void w64(uint8_t* p, uint64_t v) const { if (big) put_be64(p, v); else put_le64(p, v); }
    constexpr Endian other() const { return Endian(!big); }
    constexpr bool operator==(Endian o) const { return big == o.big; }
    constexpr bool operator!=(Endian o) const { return big != o.big; }
};
constexpr Endian kBig{true};
constexpr Endian kLittle{false};

// Reverses `width` bytes in place (width 1, 2, 4 or 8).
inline void swap_bytes(uint8_t* p, unsigned width) {
    for (unsigned i = 0, j = width - 1; i < j; ++i, --j) {
        uint8_t t = p[i];
        p[i] = p[j];
        p[j] = t;
    }
}

inline uint32_t align_up(uint32_t v, uint32_t a) { return a > 1 ? (v + a - 1) / a * a : v; }
inline uint64_t align_up64(uint64_t v, uint64_t a) { return a > 1 ? (v + a - 1) / a * a : v; }

// Bounds-checked view of a byte block.
class Bytes {
public:
    Bytes() = default;
    Bytes(const uint8_t* p, size_t n, Endian e = kBig) : p_(p), n_(n), e_(e) {}
    const uint8_t* data() const { return p_; }
    size_t size() const { return n_; }
    Endian endian() const { return e_; }
    void need(size_t off, size_t len) const {
        if (off > n_ || len > n_ - off)
            throw Error(strf("read of %zu bytes at 0x%zX past end 0x%zX", len, off, n_));
    }
    uint8_t u8(size_t o) const { need(o, 1); return p_[o]; }
    uint16_t u16(size_t o) const { need(o, 2); return e_.r16(p_ + o); }
    uint32_t u32(size_t o) const { need(o, 4); return e_.r32(p_ + o); }
    uint64_t u64(size_t o) const { need(o, 8); return e_.r64(p_ + o); }
    const uint8_t* at(size_t o, size_t len) const { need(o, len); return p_ + o; }
private:
    const uint8_t* p_ = nullptr;
    size_t n_ = 0;
    Endian e_ = kBig;
};

// Growable output buffer with a byte order.
class Writer {
public:
    explicit Writer(Endian e = kBig) : e_(e) {}
    std::vector<uint8_t> buf;
    Endian endian() const { return e_; }
    size_t size() const { return buf.size(); }
    void u8(uint8_t v) { buf.push_back(v); }
    void u16(uint16_t v) { size_t o = grow(2); e_.w16(&buf[o], v); }
    void u32(uint32_t v) { size_t o = grow(4); e_.w32(&buf[o], v); }
    void u64(uint64_t v) { size_t o = grow(8); e_.w64(&buf[o], v); }
    void bytes(const uint8_t* p, size_t n) { if (n) buf.insert(buf.end(), p, p + n); }
    void bytes(const std::vector<uint8_t>& v) { bytes(v.data(), v.size()); }
    void zeros(size_t n) { buf.resize(buf.size() + n, 0); }
    void pad_to(size_t align) { if (align > 1) zeros((align - buf.size() % align) % align); }
    void patch32(size_t o, uint32_t v) { e_.w32(&buf[o], v); }
private:
    size_t grow(size_t n) { size_t o = buf.size(); buf.resize(o + n); return o; }
    Endian e_;
};

} // namespace sk8
