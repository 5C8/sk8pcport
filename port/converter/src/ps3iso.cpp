// PlayStation 3 disc images (ISO 9660 + Joliet, optional per-sector AES): ps3iso.h, docs/ps3_source.md.
//
// ISO 9660: 2048-byte sectors; volume descriptors from sector 16 (type 1 primary, type 2 supplementary =
// Joliet when its escape sequence at 88 is "%/@", "%/C" or "%/E", type 255 ends the set); the root directory
// record is at 156 of a descriptor. Directory record: u8 length, u8 extended attribute length, u32 LE extent
// (+ BE copy), u32 LE data length (+ BE copy), date, u8 flags (2 directory, 0x80 "more extents follow": files
// of 4 GB and more, and PS3 mastering splits files at 1 GB), ..., u8 name length @32, name @33 (Joliet:
// UTF-16BE). Records never cross a sector; a zero length byte means "next sector". Names end in ";1".
//
// PS3 discs: sector 0 = u32 BE number of plain-text ranges, u32 0, then {u32 BE first, u32 BE last} sector
// pairs (inclusive); sector 1 = "PlayStation3\0\0\0\0" + the disc id ("BLES-00125"). Sectors outside the
// plain ranges are AES-128-CBC encrypted on a pressed disc with the per-disc "disc key" (IV = sector number).
#include "sk8conv/ps3iso.h"
#include "sk8conv/endian.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <mutex>

namespace sk8 {

// ------------------------------------------------------------------ AES-128

namespace {

struct AesTables {
    uint8_t s[256], si[256];
    uint32_t te[4][256], td[4][256];
    AesTables() {
        // S-box from the multiplicative inverse in GF(2^8) and the affine map
        uint8_t p = 1, q = 1;
        do {
            p = uint8_t(p ^ (p << 1) ^ ((p & 0x80) ? 0x1B : 0));
            q ^= uint8_t(q << 1);
            q ^= uint8_t(q << 2);
            q ^= uint8_t(q << 4);
            if (q & 0x80) q ^= 0x09;
            const uint8_t x = uint8_t(q ^ rotl8(q, 1) ^ rotl8(q, 2) ^ rotl8(q, 3) ^ rotl8(q, 4));
            s[p] = uint8_t(x ^ 0x63);
        } while (p != 1);
        s[0] = 0x63;
        for (int i = 0; i < 256; ++i) si[s[i]] = uint8_t(i);
        for (int i = 0; i < 256; ++i) {
            const uint8_t a = s[i], b = si[i];
            const uint32_t e = (uint32_t(mul(a, 2)) << 24) | (uint32_t(a) << 16) | (uint32_t(a) << 8) | mul(a, 3);
            const uint32_t d = (uint32_t(mul(b, 14)) << 24) | (uint32_t(mul(b, 9)) << 16) | (uint32_t(mul(b, 13)) << 8) | mul(b, 11);
            for (int k = 0; k < 4; ++k) {
                te[k][i] = ror(e, 8 * k);
                td[k][i] = ror(d, 8 * k);
            }
        }
    }
    static uint8_t rotl8(uint8_t x, int n) { return uint8_t((x << n) | (x >> (8 - n))); }
    static uint32_t ror(uint32_t x, int n) { return n ? (x >> n) | (x << (32 - n)) : x; }
    static uint8_t mul(uint8_t a, uint8_t b) {
        uint8_t r = 0;
        while (b) {
            if (b & 1) r ^= a;
            a = uint8_t((a << 1) ^ ((a & 0x80) ? 0x1B : 0));
            b >>= 1;
        }
        return r;
    }
};

const AesTables& aes_tables() {
    static const AesTables t;
    return t;
}

struct Aes128 {
    uint32_t ek[44], dk[44];
    explicit Aes128(const uint8_t key[16]) {
        const AesTables& T = aes_tables();
        for (int i = 0; i < 4; ++i) ek[i] = be32(key + 4 * i);
        uint8_t rcon = 1;
        for (int i = 4; i < 44; ++i) {
            uint32_t t = ek[i - 1];
            if (i % 4 == 0) {
                t = (uint32_t(T.s[(t >> 16) & 255]) << 24) | (uint32_t(T.s[(t >> 8) & 255]) << 16) |
                    (uint32_t(T.s[t & 255]) << 8) | T.s[t >> 24];
                t ^= uint32_t(rcon) << 24;
                rcon = AesTables::mul(rcon, 2);
            }
            ek[i] = ek[i - 4] ^ t;
        }
        // equivalent inverse cipher: reversed round keys, InvMixColumns on the inner ones
        for (int r = 0; r <= 10; ++r)
            for (int c = 0; c < 4; ++c) {
                uint32_t w = ek[4 * (10 - r) + c];
                if (r > 0 && r < 10)
                    w = T.td[0][T.s[w >> 24]] ^ T.td[1][T.s[(w >> 16) & 255]] ^ T.td[2][T.s[(w >> 8) & 255]] ^ T.td[3][T.s[w & 255]];
                dk[4 * r + c] = w;
            }
    }
    void encrypt(const uint8_t in[16], uint8_t out[16]) const {
        const AesTables& T = aes_tables();
        uint32_t s0 = be32(in) ^ ek[0], s1 = be32(in + 4) ^ ek[1], s2 = be32(in + 8) ^ ek[2], s3 = be32(in + 12) ^ ek[3];
        for (int r = 1; r < 10; ++r) {
            const uint32_t* k = ek + 4 * r;
            const uint32_t t0 = T.te[0][s0 >> 24] ^ T.te[1][(s1 >> 16) & 255] ^ T.te[2][(s2 >> 8) & 255] ^ T.te[3][s3 & 255] ^ k[0];
            const uint32_t t1 = T.te[0][s1 >> 24] ^ T.te[1][(s2 >> 16) & 255] ^ T.te[2][(s3 >> 8) & 255] ^ T.te[3][s0 & 255] ^ k[1];
            const uint32_t t2 = T.te[0][s2 >> 24] ^ T.te[1][(s3 >> 16) & 255] ^ T.te[2][(s0 >> 8) & 255] ^ T.te[3][s1 & 255] ^ k[2];
            const uint32_t t3 = T.te[0][s3 >> 24] ^ T.te[1][(s0 >> 16) & 255] ^ T.te[2][(s1 >> 8) & 255] ^ T.te[3][s2 & 255] ^ k[3];
            s0 = t0, s1 = t1, s2 = t2, s3 = t3;
        }
        const uint32_t* k = ek + 40;
        auto fin = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t key) {
            return ((uint32_t(T.s[a >> 24]) << 24) | (uint32_t(T.s[(b >> 16) & 255]) << 16) | (uint32_t(T.s[(c >> 8) & 255]) << 8) |
                    T.s[d & 255]) ^ key;
        };
        put_be32(out, fin(s0, s1, s2, s3, k[0]));
        put_be32(out + 4, fin(s1, s2, s3, s0, k[1]));
        put_be32(out + 8, fin(s2, s3, s0, s1, k[2]));
        put_be32(out + 12, fin(s3, s0, s1, s2, k[3]));
    }
    void decrypt(const uint8_t in[16], uint8_t out[16]) const {
        const AesTables& T = aes_tables();
        uint32_t s0 = be32(in) ^ dk[0], s1 = be32(in + 4) ^ dk[1], s2 = be32(in + 8) ^ dk[2], s3 = be32(in + 12) ^ dk[3];
        for (int r = 1; r < 10; ++r) {
            const uint32_t* k = dk + 4 * r;
            const uint32_t t0 = T.td[0][s0 >> 24] ^ T.td[1][(s3 >> 16) & 255] ^ T.td[2][(s2 >> 8) & 255] ^ T.td[3][s1 & 255] ^ k[0];
            const uint32_t t1 = T.td[0][s1 >> 24] ^ T.td[1][(s0 >> 16) & 255] ^ T.td[2][(s3 >> 8) & 255] ^ T.td[3][s2 & 255] ^ k[1];
            const uint32_t t2 = T.td[0][s2 >> 24] ^ T.td[1][(s1 >> 16) & 255] ^ T.td[2][(s0 >> 8) & 255] ^ T.td[3][s3 & 255] ^ k[2];
            const uint32_t t3 = T.td[0][s3 >> 24] ^ T.td[1][(s2 >> 16) & 255] ^ T.td[2][(s1 >> 8) & 255] ^ T.td[3][s0 & 255] ^ k[3];
            s0 = t0, s1 = t1, s2 = t2, s3 = t3;
        }
        const uint32_t* k = dk + 40;
        auto fin = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t key) {
            return ((uint32_t(T.si[a >> 24]) << 24) | (uint32_t(T.si[(b >> 16) & 255]) << 16) | (uint32_t(T.si[(c >> 8) & 255]) << 8) |
                    T.si[d & 255]) ^ key;
        };
        put_be32(out, fin(s0, s3, s2, s1, k[0]));
        put_be32(out + 4, fin(s1, s0, s3, s2, k[1]));
        put_be32(out + 8, fin(s2, s1, s0, s3, k[2]));
        put_be32(out + 12, fin(s3, s2, s1, s0, k[3]));
    }
};

const uint64_t kSector = 2048;

void sector_iv(uint64_t sector, uint8_t iv[16]) {
    memset(iv, 0, 16);
    put_be64(iv + 8, sector);
}

void cbc_decrypt(const Aes128& aes, uint64_t first_sector, uint8_t* data, size_t sectors) {
    for (size_t s = 0; s < sectors; ++s) {
        uint8_t iv[16], prev[16], blk[16];
        sector_iv(first_sector + s, iv);
        uint8_t* p = data + s * kSector;
        for (size_t o = 0; o < kSector; o += 16) {
            memcpy(prev, p + o, 16);
            aes.decrypt(p + o, blk);
            for (int i = 0; i < 16; ++i) p[o + i] = uint8_t(blk[i] ^ iv[i]);
            memcpy(iv, prev, 16);
        }
    }
}

void cbc_encrypt(const Aes128& aes, uint64_t first_sector, uint8_t* data, size_t sectors) {
    for (size_t s = 0; s < sectors; ++s) {
        uint8_t iv[16];
        sector_iv(first_sector + s, iv);
        uint8_t* p = data + s * kSector;
        for (size_t o = 0; o < kSector; o += 16) {
            for (int i = 0; i < 16; ++i) iv[i] ^= p[o + i];
            aes.encrypt(iv, p + o);
            memcpy(iv, p + o, 16);
        }
    }
}

bool hex_key(const std::string& text, uint8_t key[16]) {
    std::string h;
    for (char c : text)
        if (!(c == ' ' || c == '\t' || c == '\r' || c == '\n')) h += c;
    if (h.size() >= 2 && h[0] == '0' && (h[1] == 'x' || h[1] == 'X')) h.erase(0, 2);
    if (h.size() != 32) return false;
    for (int i = 0; i < 16; ++i) {
        int v = 0;
        for (int k = 0; k < 2; ++k) {
            const char c = h[size_t(2 * i + k)];
            int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) return false;
            v = v * 16 + d;
        }
        key[i] = uint8_t(v);
    }
    return true;
}

} // namespace

void ps3_decrypt_sectors(const uint8_t key[16], uint64_t first_sector, uint8_t* data, size_t sectors) {
    cbc_decrypt(Aes128(key), first_sector, data, sectors);
}

void ps3_encrypt_sectors(const uint8_t key[16], uint64_t first_sector, uint8_t* data, size_t sectors) {
    cbc_encrypt(Aes128(key), first_sector, data, sectors);
}

std::string ps3_aes_selftest() {
    uint8_t key[16], pt[16], ct[16], out[16];
    // FIPS-197 appendix C.1
    hex_key("000102030405060708090a0b0c0d0e0f", key);
    hex_key("00112233445566778899aabbccddeeff", pt);
    hex_key("69c4e0d86a7b0430d8cdb78070b4c55a", ct);
    Aes128 a(key);
    a.encrypt(pt, out);
    if (memcmp(out, ct, 16) != 0) return "AES-128 encrypt (FIPS-197 C.1) wrong";
    a.decrypt(ct, out);
    if (memcmp(out, pt, 16) != 0) return "AES-128 decrypt (FIPS-197 C.1) wrong";
    // SP 800-38A F.2.1 (CBC-AES128), first block, IV 000102..0f
    hex_key("2b7e151628aed2a6abf7158809cf4f3c", key);
    hex_key("6bc1bee22e409f96e93d7e117393172a", pt);
    hex_key("7649abac8119b246cee98e9b12e9197d", ct);
    Aes128 b(key);
    uint8_t x[16];
    for (int i = 0; i < 16; ++i) x[i] = uint8_t(pt[i] ^ i);
    b.encrypt(x, out);
    if (memcmp(out, ct, 16) != 0) return "AES-128-CBC encrypt (SP 800-38A F.2.1) wrong";
    b.decrypt(ct, out);
    for (int i = 0; i < 16; ++i) out[i] = uint8_t(out[i] ^ i);
    if (memcmp(out, pt, 16) != 0) return "AES-128-CBC decrypt (SP 800-38A F.2.1) wrong";
    // sector round trip
    std::vector<uint8_t> s(3 * kSector), o;
    for (size_t i = 0; i < s.size(); ++i) s[i] = uint8_t(i * 7 + (i >> 11));
    o = s;
    ps3_encrypt_sectors(key, 0x5C0, s.data(), 3);
    if (s == o) return "sector encryption did nothing";
    ps3_decrypt_sectors(key, 0x5C0, s.data(), 3);
    if (s != o) return "sector decryption does not invert encryption";
    return "";
}

std::string Ps3ImageInfo::description() const {
    std::string s = "PS3 disc image";
    if (!disc_id.empty()) s += " " + disc_id;
    if (encrypted_sectors == 0) s += ", plain ISO 9660";
    else if (decrypted_image) s += ", decrypted";
    else s += ", encrypted, disc key " + key_file;
    return s;
}

// ------------------------------------------------------------------ ISO 9660 image

namespace {

std::string norm(const std::string& rel) {
    std::string s;
    s.reserve(rel.size());
    for (char c : rel) {
        if (c == '\\') c = '/';
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        s += c;
    }
    while (!s.empty() && s.back() == '/') s.pop_back();
    while (!s.empty() && s[0] == '/') s.erase(0, 1);
    return s;
}

std::string utf16be_to_utf8(const uint8_t* p, size_t n) {
    std::string s;
    for (size_t i = 0; i + 1 < n; i += 2) {
        uint32_t c = (uint32_t(p[i]) << 8) | p[i + 1];
        if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) {
            const uint32_t lo = (uint32_t(p[i + 2]) << 8) | p[i + 3];
            if (lo >= 0xDC00 && lo < 0xE000) {
                c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
                i += 2;
            }
        }
        if (c < 0x80) s += char(c);
        else if (c < 0x800) s += char(0xC0 | (c >> 6)), s += char(0x80 | (c & 63));
        else if (c < 0x10000) s += char(0xE0 | (c >> 12)), s += char(0x80 | ((c >> 6) & 63)), s += char(0x80 | (c & 63));
        else s += char(0xF0 | (c >> 18)), s += char(0x80 | ((c >> 12) & 63)), s += char(0x80 | ((c >> 6) & 63)), s += char(0x80 | (c & 63));
    }
    return s;
}

class Ps3IsoFs : public ImageFs {
public:
    explicit Ps3IsoFs(const std::string& path) {
        file_.open(path);
        mtime_ = file_mtime(path);
    }

    // Reads the region table and the directory tree; decides about encryption. Throws with a message for a person.
    void scan(Ps3ImageInfo* info) {
        if (file_.size() < 18 * kSector) throw Error("the file is too small for a disc image");
        uint8_t s0[kSector], s1[kSector];
        file_.read_at(0, s0, kSector);
        file_.read_at(kSector, s1, kSector);
        if (memcmp(s1, "PlayStation3", 12) == 0) {
            size_t n = 0;
            while (n < 32 && s1[16 + n] > ' ' && s1[16 + n] < 0x7F) ++n;
            info_.disc_id.assign(reinterpret_cast<const char*>(s1 + 16), n);
            read_regions(s0);
        }
        // volume descriptors
        const uint8_t* root = nullptr;
        bool joliet = false;
        std::vector<uint8_t> vds;
        for (uint64_t s = 16; s < 64 && (s + 1) * kSector <= file_.size(); ++s) {
            std::vector<uint8_t> vd(kSector);
            read(s * kSector, vd.data(), kSector);
            if (memcmp(vd.data() + 1, "CD001", 5) != 0) break;
            if (vd[0] == 255) break;
            const bool j = vd[0] == 2 && vd[88] == '%' && vd[89] == '/' && (vd[90] == '@' || vd[90] == 'C' || vd[90] == 'E');
            if ((vd[0] == 1 && !root) || (j && !joliet)) {
                vds = vd;
                joliet = j;
                root = vds.data() + 156;
                if (j) break;
            }
        }
        if (!root) throw Error("no ISO 9660 volume (\"CD001\" at sector 16)");
        joliet_ = joliet;
        Node r;
        r.dir = true;
        nodes_[""] = r;
        walk_dir(le32(root + 2), le32(root + 10), "", 0);
        decide_encryption();
        if (info) *info = info_;
    }

    bool find(const std::string& rel, Node* node) const override {
        auto it = nodes_.find(norm(rel));
        if (it == nodes_.end()) return false;
        *node = it->second;
        return true;
    }
    std::vector<FileInfo> list(const std::string& rel) const override {
        std::vector<FileInfo> out;
        const std::string d = norm(rel);
        const std::string pre = d.empty() ? std::string() : d + "/";
        for (const auto& f : files_)
            if (pre.empty() || (f.first.size() > pre.size() && norm(f.first).compare(0, pre.size(), pre) == 0))
                out.push_back({f.first.substr(pre.size()), f.second});
        return out;
    }
    const InputFile& image() const override { return file_; }
    int64_t mtime() const override { return mtime_; }
    void read_at(uint64_t offset, void* dst, size_t n) const override { read(offset, dst, n); }

private:
    struct Range { uint64_t first, end; };   // [first, end) sectors

    void read_regions(const uint8_t* s0) {
        const uint32_t n = be32(s0);
        const uint64_t total = file_.size() / kSector;
        if (n == 0 || n > 255 || 8 + uint64_t(n) * 8 > kSector) return;   // no table: treat the image as plain
        std::vector<Range> r;
        for (uint32_t i = 0; i < n; ++i) {
            const uint64_t a = be32(s0 + 8 + 8 * i), b = be32(s0 + 12 + 8 * i);
            if (b < a || (!r.empty() && a < r.back().end)) return;   // not a region table
            r.push_back({a, b + 1});
        }
        if (r[0].first != 0) return;
        plain_ = r;
        info_.plain_ranges = n;
        uint64_t covered = 0;
        for (const Range& x : plain_) covered += std::min(x.end, total) - std::min(x.first, total);
        info_.encrypted_sectors = total - covered;
    }

    // true + the end of the run (exclusive sector) for sectors that are encrypted on the disc
    bool encrypted_at(uint64_t sector, uint64_t* run_end) const {
        auto it = std::upper_bound(plain_.begin(), plain_.end(), sector, [](uint64_t s, const Range& r) { return s < r.first; });
        if (it != plain_.begin()) {
            const Range& p = *(it - 1);
            if (sector < p.end) {
                *run_end = p.end;
                return false;
            }
        }
        *run_end = it == plain_.end() ? UINT64_MAX : it->first;
        return true;
    }

    void read(uint64_t off, void* dst, size_t n) const {
        if (!aes_) {
            file_.read_at(off, dst, n);
            return;
        }
        uint8_t* p = static_cast<uint8_t*>(dst);
        thread_local std::vector<uint8_t> buf;
        while (n) {
            const uint64_t sec = off / kSector;
            uint64_t run_end;
            const bool enc = encrypted_at(sec, &run_end);
            const uint64_t run_bytes = run_end == UINT64_MAX ? UINT64_MAX : run_end * kSector - off;
            size_t take = size_t(std::min<uint64_t>(n, run_bytes));
            if (!enc) {
                file_.read_at(off, p, take);
            } else {
                take = std::min<size_t>(take, size_t(4) << 20);
                const uint64_t s_end = (off + take + kSector - 1) / kSector;
                const size_t bytes = size_t(s_end - sec) * kSector;
                buf.resize(bytes);
                const size_t avail = size_t(std::min<uint64_t>(bytes, file_.size() - sec * kSector));
                file_.read_at(sec * kSector, buf.data(), avail);
                if (avail < bytes) memset(buf.data() + avail, 0, bytes - avail);
                cbc_decrypt(*aes_, sec, buf.data(), bytes / kSector);
                memcpy(p, buf.data() + (off - sec * kSector), take);
            }
            p += take;
            off += take;
            n -= take;
        }
    }

    void walk_dir(uint32_t sector, uint32_t size, const std::string& prefix, int depth) {
        if (size == 0) return;
        if (depth > 64) throw Error("disc image: directories nested too deep (damaged image?)");
        const uint64_t at = uint64_t(sector) * kSector;
        if (at > file_.size() || size > file_.size() - at) throw Error("disc image: a directory lies past the end of the file (truncated image?)");
        std::vector<uint8_t> t(size);
        read(at, t.data(), size);
        std::string pending;   // multi-extent file being collected (disc-case path)
        Node pend;
        for (size_t i = 0; i < t.size();) {
            const uint8_t len = t[i];
            if (len == 0) {
                i = (i / kSector + 1) * kSector;
                continue;
            }
            if (len < 34 || i + len > t.size()) throw Error("disc image: damaged directory record");
            const uint8_t* r = &t[i];
            i += len;
            const uint8_t nl = r[32];
            if (33u + nl > len) throw Error("disc image: damaged directory record");
            if (nl == 1 && (r[33] == 0 || r[33] == 1)) continue;   // "." / ".."
            std::string name = joliet_ ? utf16be_to_utf8(r + 33, nl) : std::string(reinterpret_cast<const char*>(r + 33), nl);
            const size_t semi = name.find(';');
            if (semi != std::string::npos) name.resize(semi);
            if (!name.empty() && name.back() == '.') name.pop_back();
            if (!joliet_) name = norm(name);   // primary names are upper case: the data folder is lower case
            const uint32_t ext = le32(r + 2) + r[1], dlen = le32(r + 10);
            const uint8_t flags = r[25];
            const std::string rel = prefix.empty() ? name : prefix + "/" + name;
            if (flags & 2) {
                Node d;
                d.dir = true;
                nodes_[norm(rel)] = d;
                walk_dir(ext, dlen, rel, depth + 1);
                continue;
            }
            const uint64_t off = uint64_t(ext) * kSector;
            if (!pending.empty() && pending == rel) {
                // next extent of a multi-extent file: must follow the previous one directly
                if (pend.size % kSector != 0 || off != pend.offset + pend.size)
                    throw Error("disc image: " + rel + " is stored in pieces that are not contiguous (not supported)");
                pend.size += dlen;
            } else {
                if (!pending.empty()) throw Error("disc image: " + pending + " ends with a \"more extents\" record");
                pend = Node();
                pend.offset = off;
                pend.size = dlen;
            }
            if (flags & 0x80) {
                pending = rel;
                continue;
            }
            pending.clear();
            if (pend.offset > file_.size() || pend.size > file_.size() - pend.offset)
                throw Error("disc image: " + rel + " lies past the end of the file (truncated image?)");
            if (!nodes_.count(norm(rel))) files_.emplace_back(rel, pend.size);
            nodes_[norm(rel)] = pend;
        }
        if (!pending.empty()) throw Error("disc image: " + pending + " ends with a \"more extents\" record");
    }

    // Is the encrypted part of the image plain already? Files with a known magic that start in an encrypted
    // range answer it; with a disc key, they also prove the key.
    void decide_encryption() {
        if (info_.encrypted_sectors == 0) return;
        struct Probe { std::string rel; uint64_t offset; };
        std::vector<Probe> probes;
        for (const auto& f : files_) {
            const Node& n = nodes_[norm(f.first)];
            uint64_t e;
            if (n.size < 16 || !encrypted_at(n.offset / kSector, &e)) continue;
            if (magic_for(f.first).empty()) continue;
            probes.push_back({f.first, n.offset});
            if (probes.size() >= 8) break;
        }
        auto plain = [&](bool decrypt) {
            int good = 0, bad = 0;
            for (const Probe& p : probes) {
                std::vector<uint8_t> s(kSector);
                file_.read_at(p.offset, s.data(), kSector);
                if (decrypt) cbc_decrypt(*aes_, p.offset / kSector, s.data(), 1);
                const std::string m = magic_for(p.rel);
                (memcmp(s.data(), m.data(), m.size()) == 0 ? good : bad)++;
            }
            return good > 0 && good >= bad;
        };
        if (probes.empty() || plain(false)) {
            // no file to tell by (then reading decides: a damaged file fails its own checks) or already plain
            info_.decrypted_image = true;
            return;
        }
        std::string key_path;
        uint8_t key[16];
        if (!find_key(&key_path, key))
            throw Error("this PlayStation 3 disc image is encrypted (a raw / Redump-style dump, " +
                        strf("%llu", (unsigned long long)info_.encrypted_sectors) +
                        " encrypted sectors). Put its disc key next to it as \"" + base_name() +
                        ".dkey\" (32 hexadecimal digits), or use a decrypted image or the extracted disc folder");
        aes_.reset(new Aes128(key));
        if (!plain(true)) {
            aes_.reset();
            throw Error("the disc key in " + key_path + " does not decrypt this PlayStation 3 disc image (wrong key for this disc?)");
        }
        info_.key_file = key_path;
    }

    static std::string magic_for(const std::string& rel) {
        const std::string l = norm(rel);
        auto ends = [&](const char* e) {
            const size_t k = strlen(e);
            return l.size() >= k && l.compare(l.size() - k, k, e) == 0;
        };
        if (ends("eboot.bin") || ends(".self") || ends(".sprx")) return "SCE";
        if (ends(".big")) return "BIG";
        if (ends(".png")) return "\x89PNG";
        if (ends(".sfo")) return std::string("\0PSF", 4);
        return std::string();
    }

    std::string base_name() const {
        std::string p = file_.path();
        const size_t slash = p.find_last_of("/\\");
        std::string b = slash == std::string::npos ? p : p.substr(slash + 1);
        const size_t dot = b.rfind('.');
        return dot == std::string::npos ? b : b.substr(0, dot);
    }

    // <image>.dkey, <image without extension>.dkey / .key, or the one .dkey file in the image's folder:
    // 32 hexadecimal digits, or 16 raw bytes.
    bool find_key(std::string* path, uint8_t key[16]) const {
        const std::string img = file_.path();
        std::vector<std::string> cands = {replace_ext(img, ".dkey"), img + ".dkey", replace_ext(img, ".key")};
        const std::string dir = dir_of(img);
        try {
            std::vector<FileInfo> fl = list_files(dir.empty() ? "." : dir);
            std::vector<std::string> dk;
            for (const FileInfo& f : fl)
                if (f.rel.find('/') == std::string::npos && ext_of(f.rel) == ".dkey") dk.push_back(path_join(dir, f.rel));
            if (dk.size() == 1) cands.push_back(dk[0]);
        } catch (const std::exception&) {
        }
        for (const std::string& c : cands) {
            if (!file_exists(c)) continue;
            std::vector<uint8_t> d;
            try {
                d = read_file(c);
            } catch (const std::exception&) {
                continue;
            }
            if (d.size() == 16 && !hex_key(std::string(d.begin(), d.end()), key)) {
                memcpy(key, d.data(), 16);
                *path = c;
                return true;
            }
            if (d.size() < 256 && hex_key(std::string(d.begin(), d.end()), key)) {
                *path = c;
                return true;
            }
        }
        return false;
    }

    InputFile file_;
    int64_t mtime_ = 0;
    bool joliet_ = false;
    std::vector<Range> plain_;
    std::unique_ptr<Aes128> aes_;
    Ps3ImageInfo info_;
    std::map<std::string, Node> nodes_;
    std::vector<std::pair<std::string, uint64_t>> files_;
};

} // namespace

bool is_ps3_disc_image(const std::string& path) {
    try {
        if (is_directory(path)) return false;
        InputFile f;
        f.open(path);
        if (f.size() < 18 * kSector) return false;
        uint8_t s[kSector];
        f.read_at(kSector, s, 16);
        if (memcmp(s, "PlayStation3", 12) == 0) return true;
        f.read_at(16 * kSector, s, 8);
        if (memcmp(s + 1, "CD001", 5) != 0) return false;
        // a plain ISO 9660 image of a PS3 disc (no sector 0 / 1 header): needs PS3_GAME/PARAM.SFO
        std::shared_ptr<Ps3IsoFs> fs(new Ps3IsoFs(path));
        Ps3ImageInfo info;
        fs->scan(&info);
        ImageFs::Node n;
        return fs->find("PS3_GAME/PARAM.SFO", &n) && !n.dir;
    } catch (const std::exception&) {
        return false;
    }
}

std::string mount_ps3_iso(const std::string& iso_path, Ps3ImageInfo* info) {
    std::shared_ptr<Ps3IsoFs> fs(new Ps3IsoFs(iso_path));
    fs->scan(info);
    return mount_image(fs);
}

} // namespace sk8
