// mods/offboard/convert/anim_db.cpp - see anim_db.h. Every float step mirrors skate_toolkit/formats/abin.py
// (numpy float32 arrays = float, Python floats / float64 arrays = double, numpy 2 scalar rules: a Python float meeting
// an np.float32 is cast to float32 first).
#include "offboard/convert/anim_db.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace offboard_conv {
namespace anim {

// ------------------------------------------------------------------ names

namespace {
constexpr uint64_t kSeed = 79235168;
const char kCharset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_";

bool encode6(const std::string& s, uint32_t* out) {
    uint64_t v = 0, seed = kSeed;
    for (char c : s) {
        uint64_t ch;
        if (c >= '0' && c <= '9') ch = uint64_t(c - 47);
        else if (c >= 'A' && c <= 'Z') ch = uint64_t(c - 54);
        else if (c >= 'a' && c <= 'z') ch = uint64_t(c - 86);
        else if (c == '_') ch = 37;
        else return false;
        v += ch * seed;
        seed /= 38;
    }
    *out = uint32_t(v);
    return true;
}

bool decode6(uint32_t w, std::string* out) {
    uint64_t v = w, seed = kSeed;
    while (v > 0 && seed > 0) {
        const uint64_t i = v / seed;
        if (i == 0 || i > 37) return false;
        out->push_back(kCharset[i - 1]);
        v %= seed;
        seed /= 38;
    }
    return true;
}

uint32_t bswap(uint32_t v) { return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24); }

float f_of(uint32_t u) {
    float f;
    memcpy(&f, &u, 4);
    return f;
}
} // namespace

bool name_words(const std::string& name_in, uint32_t out[6]) {
    const std::string name = name_in.substr(0, 36);
    for (int i = 0; i < 6; ++i) {
        const std::string chunk = size_t(i * 6) < name.size() ? name.substr(size_t(i * 6), 6) : std::string();
        if (!encode6(chunk, &out[i])) return false;
    }
    return true;
}

std::string decode_name(const uint32_t w[6]) {
    std::string s;
    for (int i = 0; i < 6; ++i)
        if (!decode6(w[i], &s)) return "?";
    return s;
}

void Frames::init(int frames, int bones) {
    nf = frames;
    nb = bones;
    v.assign(size_t(frames) * bones * 10, 0.0);
    for (size_t i = 0; i < size_t(frames) * bones; ++i) {
        v[i * 10 + 0] = v[i * 10 + 1] = v[i * 10 + 2] = 1.0;
        v[i * 10 + 6] = 1.0;
    }
}

// ------------------------------------------------------------------ database

uint32_t Db::u32(size_t o) const {
    if (o + 4 > data.size()) throw std::runtime_error("abin: read past the end");
    const uint8_t* p = &data[o];
    return be ? (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]
              : uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
uint16_t Db::u16(size_t o) const {
    if (o + 2 > data.size()) throw std::runtime_error("abin: read past the end");
    const uint8_t* p = &data[o];
    return be ? uint16_t((p[0] << 8) | p[1]) : uint16_t(p[0] | (p[1] << 8));
}
float Db::f32(size_t o) const { return f_of(u32(o)); }

Db::Db(std::vector<uint8_t> bytes, bool big_endian) : data(std::move(bytes)), be(big_endian) {
    size_t p = data.size() >= 8 && u32(4) == HT_DBINFO ? 0x30 : 0;
    while (p + 8 <= data.size()) {
        const uint32_t size = u32(p), typ = u32(p + 4);
        if (size == 0) break;
        Rec r;
        r.offset = p;
        r.size = size;
        r.type = typ;
        r.codec = u32(p + 8);
        r.guid = u32(p + 12);
        for (int i = 0; i < 6; ++i) r.words[i] = u32(p + 16 + 4 * i);
        r.name = decode_name(r.words);
        r.data = p + 0x30;
        records.push_back(r);
        p += size;
    }
    const Rec* h = nullptr;
    for (const Rec& r : records)
        if (r.type == HT_HIER) {
            h = &r;
            break;
        }
    if (!h) throw std::runtime_error("no skeleton in this database");
    const size_t o = h->data;
    const int nb = u16(o);
    const uint32_t npart = u32(o + 4);
    num_bones = nb;
    for (int i = 0; i < nb; ++i) {
        const int32_t pp = int32_t(u32(o + 8 + 4 * size_t(i)));
        parents.push_back(pp >= 0 && pp < nb && pp != i ? pp : -1);
    }
    for (uint32_t i = 0; i < npart; ++i) {
        const size_t r = o + 8 + 8 * size_t(nb) + 36 * size_t(i);
        uint32_t w[6];
        for (int k = 0; k < 6; ++k) w[k] = u32(r + 4 * k);
        HierPart hp;
        hp.name = decode_name(w);
        hp.cnt = int(u32(r + 24));
        hp.first = int(u32(r + 28));
        parts.push_back(hp);
    }
    // the name maps: the last record of a name wins; sorted by the name words read little-endian from the Xbox bytes
    // (the toolkit's key: struct.unpack("<6I") of the big-endian file)
    auto last_of = [&](uint32_t t, bool pose) {
        std::map<std::vector<uint32_t>, size_t> m;   // name words -> record index
        for (size_t i = 0; i < records.size(); ++i)
            if (records[i].type == t) m[std::vector<uint32_t>(records[i].words, records[i].words + 6)] = i;
        std::vector<std::pair<std::vector<uint32_t>, size_t>> v;
        for (const auto& e : m) {
            std::vector<uint32_t> key(6);
            for (int k = 0; k < 6; ++k) key[k] = bswap(e.first[k]);
            v.push_back({key, e.second});
        }
        std::sort(v.begin(), v.end());
        std::vector<DbClip> out;
        for (const auto& e : v) out.push_back(make_clip(records[e.second], pose));
        return out;
    };
    clips = last_of(HT_CLIP, false);
    poses = last_of(HT_POSE, true);
    for (size_t i = 0; i < records.size(); ++i)
        by_key_[std::vector<uint32_t>(records[i].words, records[i].words + 6)] = i;
    for (size_t i = 0; i < clips.size(); ++i) clip_ix_[clips[i].rec->name] = int(i);
}

DbClip Db::make_clip(const Rec& r, bool pose) const {
    DbClip c;
    c.rec = &r;
    const size_t o = r.data;
    c.codec.clear();
    for (int s = 0; s <= 24; s += 8) {
        const uint32_t ch = (r.codec >> s) & 0xFF;
        if (ch >= 0x20 && ch < 0x7F) c.codec.push_back(char(ch));
    }
    const bool sk81 = r.codec == 1 || r.codec == 3;
    if (sk81) c.codec = "SK81";
    uint32_t n;
    size_t tab;
    if (pose) {
        n = u32(o);
        tab = o + 4;
    } else {
        c.fps = f32(o + 0x20);
        c.num_frames = int(f32(o + 0x24));
        c.attributes = u32(o + 0x2C);
        c.blend_parts = u32(o + 0x30);
        c.bitfield = u32(o + 0x34);
        n = (c.bitfield >> 8) & 0x1F;
        tab = o + 0x38;
    }
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = u32(tab + 4 * i);
        DbPart pt;
        pt.offset = o + (e & 0xFFFFFF);
        pt.sk81 = sk81;
        if (sk81) {
            pt.header = u32(pt.offset + 24);
            pt.part_index = int((pt.header >> 25) & 0x1F);
            pt.bones = int(((pt.header >> 1) & 0x7F) + 1);
        } else {
            pt.header = u32(pt.offset);
            pt.part_index = int((pt.header >> 1) & 0x1F);
            pt.bones = int(((pt.header >> 6) & 0x3F) + 1);
        }
        c.parts.push_back(pt);
    }
    return c;
}

const Rec* Db::record(const std::string& name) const {
    uint32_t w[6];
    if (!name_words(name, w)) return nullptr;
    auto it = by_key_.find(std::vector<uint32_t>(w, w + 6));
    return it == by_key_.end() ? nullptr : &records[it->second];
}

int Db::clip_index(const std::string& name) const {
    auto it = clip_ix_.find(name);
    return it == clip_ix_.end() ? -1 : it->second;
}

int Db::pose_index(const std::string& name) const {
    for (size_t i = 0; i < poses.size(); ++i)
        if (poses[i].rec->name == name) return int(i);
    return -1;
}

// ------------------------------------------------------------------ RD / Skate 1 rotations

namespace {

// abin.quat_decompress: float32 angles, the C library's double cos / sin, float32 products (numpy 2: the Python float
// is cast to float32), w in double
void tk_quat_decompress(uint32_t q, double out[4]) {
    const uint32_t qa = (q >> 21) & 0x7FF, qb = (q >> 11) & 0x3FF, qc = q & 0x7FF;
    const float th = float(qa) * float(2 * 3.141592653589793 / 2047.0) - float(3.141592653589793);
    const float ph = float(qb) * float(3.141592653589793 / 1023.0) - float(3.141592653589793 / 2);
    const float s = float(qc) / 2047.0f;
    const float cph = float(std::cos(double(ph))), sph = float(std::sin(double(ph)));
    const float cth = float(std::cos(double(th))), sth = float(std::sin(double(th)));
    out[0] = double((s * cph) * cth);
    out[1] = double((s * cph) * sth);
    out[2] = double(s * sph);
    out[3] = std::sqrt(std::max(0.0, 1.0 - double(s) * double(s)));
}

bool bit(const uint32_t m[6], int k, int i) { return (m[k * 2 + (i >> 5)] >> (i & 31)) & 1; }

// abin.rd_frame: (part bones) SQT of an RD part at a frame
void rd_frame(const Db& db, const DbPart& part, int frame, std::vector<double>* out, int* nb_out) {
    const size_t base = part.offset;
    const uint32_t h0 = db.u32(base), h2 = db.u32(base + 8), h3 = db.u32(base + 12);
    const int nb = int(((h0 >> 6) & 0x3F) + 1);
    const size_t ch = base + h2;
    uint32_t m[6];
    for (int k = 0; k < 6; ++k) m[k] = db.u32(ch + 4 * k);
    const uint32_t fsize = db.u16(ch + 24);
    const uint8_t ct = db.data.at(ch + 27), cq = db.data.at(ch + 28);
    size_t p = base + h3 + size_t(frame) * fsize;
    out->assign(size_t(nb) * 10, 0.0);
    for (int i = 0; i < nb; ++i) {
        double* o = &(*out)[size_t(i) * 10];
        o[0] = o[1] = o[2] = 1.0;
        o[6] = 1.0;
        if (bit(m, 0, i)) {
            for (int k = 0; k < 3; ++k) o[k] = double(db.f32(p + 4 * k));
            p += 12;
        }
        if (bit(m, 1, i)) {
            if (cq) {
                tk_quat_decompress(db.u32(p), o + 3);
                p += 4;
            } else {
                for (int k = 0; k < 4; ++k) o[3 + k] = double(db.f32(p + 4 * k));
                p += 16;
            }
        }
        if (bit(m, 2, i)) {
            if (ct) {
                const float k = float(db.u16(p + 6)) / 32768.0f;
                for (int c = 0; c < 3; ++c) o[7 + c] = double(float(db.i16(p + 2 * c)) * k);
                p += 8;
            } else {
                for (int k = 0; k < 3; ++k) o[7 + k] = double(db.f32(p + 4 * k));
                p += 12;
            }
        }
    }
    *nb_out = nb;
}

// abin.sk81_frames: (frames, part bones) of a Skate 1 part (the toolkit's reading: frame size from bits 8..15,
// translation s16 * 4 / 32768 when bit 30 is set and the part is not part 0, rotations always QuatCompress)
void sk81_frames(const Db& db, const DbPart& part, int nf, std::vector<double>* out) {
    const size_t o = part.offset;
    uint32_t m[6];
    for (int k = 0; k < 6; ++k) m[k] = db.u32(o + 4 * k);
    const uint32_t bf = db.u32(o + 24), so = db.u32(o + 28);
    const size_t fs = size_t((bf >> 8) & 0xFF) * 2;
    const int nb = part.bones;
    const bool s16 = (bf & 0x40000000) && part.part_index != 0;
    out->assign(size_t(nf) * nb * 10, 0.0);
    for (int f = 0; f < nf; ++f) {
        size_t p = o + so + size_t(f) * fs;
        for (int i = 0; i < nb; ++i) {
            double* v = &(*out)[(size_t(f) * nb + i) * 10];
            v[0] = v[1] = v[2] = 1.0;
            v[6] = 1.0;
            if (bit(m, 0, i)) {
                for (int k = 0; k < 3; ++k) v[k] = double(db.f32(p + 4 * k));
                p += 12;
            }
            if (bit(m, 1, i)) {
                tk_quat_decompress(db.u32(p), v + 3);
                p += 4;
            }
            if (bit(m, 2, i)) {
                if (!s16) {
                    for (int k = 0; k < 3; ++k) v[7 + k] = double(db.f32(p + 4 * k));
                    p += 12;
                } else {
                    for (int k = 0; k < 3; ++k) v[7 + k] = double(db.i16(p + 2 * k)) * (4.0 / 32768.0);
                    p += 6;
                }
            }
        }
    }
}

} // namespace

// ------------------------------------------------------------------ VBR

namespace {

struct VbrTables {
    float idct[8][8];
    float iq[256][8];
    VbrTables() {
        const double pi = 3.141592653589793;
        for (int k = 0; k < 8; ++k) {
            for (int n = 0; n < 8; ++n)
                idct[k][n] = float(std::cos(double(((float(k) + 0.5f) * float(n) * float(pi)) / 8.0f))) * 0.25f;
            idct[k][0] *= 0.5f;
        }
        float base[8];
        for (int i = 0; i < 8; ++i) base[i] = float(std::log(double(float(i + 2)))) / 32768.0f;
        for (int ch = 0; ch < 256; ++ch) {
            const float row = 1.0f + float(ch) * 0.2f;
            for (int i = 0; i < 8; ++i) iq[ch][i] = row * base[i];
        }
    }
};
const VbrTables& vbr_tables() {
    static const VbrTables t;
    return t;
}

} // namespace

VbrOut vbr_decode_part(const Db& db, size_t off) {
    if (!db.be) throw std::runtime_error("VBR data is big-endian (Skate 3)");
    const VbrTables& T = vbr_tables();
    const std::vector<uint8_t>& d = db.data;
    const uint32_t h0 = db.u32(off), h2 = db.u32(off + 8), h3 = db.u32(off + 12);
    const int nb = int(((h0 >> 6) & 0x3F) + 1);
    const size_t hp = off + h2;
    const uint32_t runs = db.u16(hp), nfr = db.u16(hp + 2);
    const float dmin = db.f32(hp + 4), dmax = db.f32(hp + 8);
    const uint32_t nch = d.at(hp + 12), pal = d.at(hp + 13);
    const uint32_t nblk = (nfr + 7) / 8;
    const size_t ci = (hp + 16 + 4 * size_t(pal) + 2 * size_t(nblk) + 15) & ~size_t(15);
    std::vector<float> palette(pal);
    for (uint32_t i = 0; i < pal; ++i) palette[i] = db.f32(hp + 16 + 4 * size_t(i));
    std::vector<uint32_t> blocks(nblk);
    for (uint32_t i = 0; i < nblk; ++i) blocks[i] = db.u16(hp + 16 + 4 * size_t(pal) + 2 * size_t(i));
    if (nch > 3) throw std::runtime_error("VBR part with more than 3 channels");
    struct Chan {
        uint32_t ne, nc, sz;
        float mn, rng;
    };
    std::vector<Chan> chans(nch);
    for (uint32_t k = 0; k < nch; ++k) {
        const size_t c = ci + 16 * size_t(k);
        chans[k].ne = db.u16(c);
        chans[k].nc = db.u16(c + 2);
        const float mn = db.f32(c + 4), mx = db.f32(c + 8);
        chans[k].sz = d.at(c + 12);
        chans[k].mn = mn;
        chans[k].rng = mx - mn;
    }
    size_t p = off + h3;
    std::vector<std::vector<float>> consts(nch);
    for (uint32_t ch = 0; ch < nch; ++ch) {
        const size_t n = size_t(chans[ch].sz) * chans[ch].nc;
        for (size_t i = 0; i < n; ++i) {
            const uint8_t idx = d.at(p + i);
            if (idx >= pal) throw std::runtime_error("VBR palette index out of range");
            consts[ch].push_back(palette[idx] * chans[ch].rng + chans[ch].mn);
        }
        p += n;
    }
    std::vector<uint8_t> isconst;
    {
        uint8_t cur = 0;
        for (uint32_t i = 0; i < runs; ++i) {
            isconst.insert(isconst.end(), d.at(p), cur);
            ++p;
            cur ^= 1;
        }
    }
    size_t nfo = 0;
    for (const Chan& c : chans) nfo += size_t(c.ne) * c.sz;
    std::vector<uint32_t> widths(nfo);
    for (size_t i = 0; i < nfo; ++i) widths[i] = db.u32(p + 4 * i);
    p += 4 * nfo;
    const float scale = std::fabs(dmin) >= std::fabs(dmax) ? std::fabs(dmin) : std::fabs(dmax);   // Python max(a, b)
    std::vector<std::pair<size_t, size_t>> starts;
    {
        size_t e = 0;
        for (const Chan& c : chans) {
            starts.push_back({e, e + size_t(c.ne) * c.sz});
            e += size_t(c.ne) * c.sz;
        }
    }
    std::vector<float> norm(size_t(nblk) * 8 * nfo, 0.0f);
    std::vector<float> coefs(nfo * 8);
    for (uint32_t blk = 0; blk < nblk; ++blk) {
        const uint32_t bs = blocks[blk];
        // _vbr_unpack over c = d[p + nch : p + bs + 16]
        std::fill(coefs.begin(), coefs.end(), 0.0f);
        if (nfo) {
            const size_t c0 = p + nch, cend = std::min(d.size(), p + bs + 16);
            const size_t n = cend > c0 ? cend - c0 : 0;
            auto cb = [&](size_t i) -> uint64_t { return i < n ? d[c0 + i] : 0; };
            if (n == 0) throw std::runtime_error("VBR block past the end");
            uint64_t sel = cb(1) | (cb(2) << 8) | (cb(3) << 16) | (cb(4) << 24);
            int selc = 32;
            size_t rp = 4;
            size_t mp = 1 + ((cb(0) + 7) >> 3);
            uint64_t mag = 0;
            int magc = 0;
            for (size_t b = 0; b < nfo; ++b) {
                const uint32_t w = widths[b];
                for (int k = 0; k < 8; ++k) {
                    const int nbits = int((w >> (4 * k)) & 15);
                    if (nbits == 0) continue;
                    const uint64_t s = sel & 1;
                    sel >>= 1;
                    selc -= 1;
                    if (s) {
                        while (magc <= 56) {
                            mag |= cb(mp) << magc;
                            ++mp;
                            magc += 8;
                        }
                        const uint64_t sg = mag & 1;
                        const uint64_t m = (mag >> 1) & ((uint64_t(1) << nbits) - 1);
                        mag >>= 1 + nbits;
                        magc -= 1 + nbits;
                        coefs[b * 8 + k] = sg ? float(m) : -float(int64_t(m)) + 0.0f;
                    }
                }
                if (selc <= 8) {
                    const uint64_t ch = cb(rp + 1) | (cb(rp + 2) << 8) | (cb(rp + 3) << 16);
                    rp += 3;
                    sel = (sel | (ch << selc)) & 0xFFFFFFFFull;
                    selc += 24;
                }
            }
        }
        for (uint32_t ch = 0; ch < nch; ++ch) {
            const size_t a = starts[ch].first, b = starts[ch].second;
            if (a == b) continue;
            const uint8_t table = d.at(p + ch);
            const float s2 = scale * scale;
            const float bias = scale * float(1.0 / 32768.0);
            float q[8];
            for (int k = 0; k < 8; ++k) q[k] = T.iq[table][k] * s2 + bias;
            for (int fib = 0; fib < 8; ++fib) {
                float cf[8];
                for (int k = 0; k < 8; ++k) cf[k] = q[k] * T.idct[fib][k];
                float* row = &norm[(size_t(blk) * 8 + fib) * nfo];
                for (size_t j = a; j < b; ++j) {
                    float s = 0.0f;
                    for (int k = 0; k < 8; ++k) s = s + coefs[j * 8 + k] * cf[k];
                    row[j] = (s + 0.5f) * chans[ch].rng + chans[ch].mn;
                }
            }
        }
        p += bs;
    }
    VbrOut out;
    out.nf = int(nfr);
    out.nb = nb;
    out.v.assign(size_t(nfr) * nb * 10, 0.0f);
    for (size_t i = 0; i < size_t(nfr) * nb; ++i) {
        out.v[i * 10 + 0] = out.v[i * 10 + 1] = out.v[i * 10 + 2] = 1.0f;
        out.v[i * 10 + 6] = 1.0f;
    }
    static const int kLo[3] = {0, 3, 7};
    size_t ip = 0, cidx = 0;
    for (uint32_t ch = 0; ch < nch; ++ch) {
        const int lo = kLo[ch];
        const uint32_t sz = chans[ch].sz;
        if (lo + sz > 10) throw std::runtime_error("VBR channel size");
        size_t cp = 0;
        for (uint32_t j = 0; j < chans[ch].ne + chans[ch].nc; ++j) {
            const uint8_t c = cidx < isconst.size() ? isconst[cidx] : 0;
            ++cidx;
            if (c) {
                if (cp + sz > consts[ch].size()) throw std::runtime_error("VBR constants short");
                if (int(j) < nb)
                    for (uint32_t f = 0; f < nfr; ++f)
                        for (uint32_t k = 0; k < sz; ++k) out.v[(size_t(f) * nb + j) * 10 + lo + k] = consts[ch][cp + k];
                cp += sz;
            } else {
                if (ip + sz > nfo) throw std::runtime_error("VBR animated floats short");
                if (int(j) < nb)
                    for (uint32_t f = 0; f < nfr; ++f)
                        for (uint32_t k = 0; k < sz; ++k)
                            out.v[(size_t(f) * nb + j) * 10 + lo + k] = norm[size_t(f) * nfo + ip + k];
                ip += sz;
            }
        }
    }
    return out;
}

// ------------------------------------------------------------------ evaluation

Frames Db::eval_parts(const std::vector<DbPart>& pts, int nf, const std::string& codec) const {
    Frames out;
    out.init(nf, num_bones);
    for (const DbPart& pt : pts) {
        if (pt.part_index >= int(parts.size())) continue;
        const int first = parts[size_t(pt.part_index)].first, cnt = parts[size_t(pt.part_index)].cnt;
        if (first < 0 || first + std::min(cnt, pt.bones) > num_bones) throw std::runtime_error("part outside the skeleton");
        if (codec == "VBR") {
            const VbrOut v = vbr_decode_part(*this, pt.offset);
            const int n = std::min(cnt, v.nb), f = std::min(nf, v.nf);
            for (int fr = 0; fr < f; ++fr)
                for (int b = 0; b < n; ++b)
                    for (int c = 0; c < 10; ++c) out.at(fr, first + b)[c] = double(v.v[(size_t(fr) * v.nb + b) * 10 + c]);
        } else if (codec == "SK81") {
            std::vector<double> v;
            sk81_frames(*this, pt, nf, &v);
            const int n = std::min(cnt, pt.bones);
            for (int fr = 0; fr < nf; ++fr)
                for (int b = 0; b < n; ++b)
                    for (int c = 0; c < 10; ++c) out.at(fr, first + b)[c] = v[(size_t(fr) * pt.bones + b) * 10 + c];
        } else if (codec == "RD") {
            for (int fr = 0; fr < nf; ++fr) {
                std::vector<double> v;
                int pnb = 0;
                rd_frame(*this, pt, fr, &v, &pnb);
                const int n = std::min(cnt, pnb);
                for (int b = 0; b < n; ++b)
                    for (int c = 0; c < 10; ++c) out.at(fr, first + b)[c] = v[size_t(b) * 10 + c];
            }
        } else {
            throw std::runtime_error("codec " + codec + " not handled");
        }
    }
    return out;
}

Frames Db::pose(int index) const {
    const DbClip& p = poses.at(size_t(index));
    return eval_parts(p.parts, 1, p.codec);
}

Frames Db::clip_frames(int index) const {
    const DbClip& c = clips.at(size_t(index));
    return eval_parts(c.parts, c.num_frames, c.codec);
}

} // namespace anim
} // namespace offboard_conv
