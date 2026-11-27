// mods/offboard/convert/anim_convert.cpp - OffBoard part "anim" (order 10): SkaterOffBoardDB.abin + SkaterOffBoard{Left,Right}Hand.abin.
//
// C++ port of mods/offboard/tools/data/anim_convert.py with its default options (as build_overlay.py runs it:
// QuatCompress rotations with --rot-tol 0.5 / --pos-tol 5.0, every bone keeps Skate 3's local translation, the
// looping fallback flag on phase clips). The Python tool is the reference: the Xbox database built here is byte for
// byte its output from the same input, then Skate1PC's fmt_abin (offboard_conv::pc_abin) makes the PC file, as
// build_overlay.py's `sk8convert fmt-convert` did.
//
// Inputs: the Skate 3 copy's big/miscload.big (data/anim/OffBoard.abin, OnBoard.abin, SkaterLeftHand / RightHand.abin) and the
// player's converted Skate 1 data <game>/data/big/anim.big (animationDB.abin, SkaterLeftHand / RightHand.abin, SkaterFaceSim.abin,
// little-endian PC abin: read with the same reader in the other byte order; the one record copied as bytes, the Skate 1
// hierarchy, is swapped back to its Xbox layout).
//
// Arithmetic: numpy float64 arrays = double, float32 arrays = float, in the Python's operation order; numpy reductions
// as numpy runs them (pairwise sum, 0.0 start); numpy's float32 sin / cos are its own SIMD code (FMA3 build,
// loops_trigonometric.dispatch.cpp): ported in np_sincos_f32 with std::fma; float64 atan2 / asin / acos are the
// C library's (numpy calls them too). See README_anim.md.
#include "offboard/convert/anim_db.h"
#include "offboard/convert/ob_pcfmt.h"
#include "offboard/convert/offboard_convert.h"

#include "sk8conv/big.h"
#include "sk8conv/io.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>

namespace offboard_conv {
namespace {

using namespace anim;

constexpr uint32_t SK81_FORMAT = 3;
constexpr double TSCALE = 8191.0;
constexpr uint32_t LOOP = 0x10000000, CHANNEL = 0x20000000, PHASE = 0x40000000;
constexpr double ROT_TOL = 0.5, POS_TOL = 5.0;
constexpr double kPi = 3.141592653589793;
const char* const ONBOARD_EXTRA[] = {"B_HIPPYJUMP_ANTIC", "B_HIPPYJUMP_CYC", "B_HIPPYJUMP_INTO", "T_HIPPYJUMP_ANTIC_CYC",
                                     "T_HIPPYJUMP_OUT_N_0_CYC", "DROPIN_RIDE_CYC", "DROPIN_RIDE_FAKIE_CYC"};

struct Fail : std::runtime_error {
    explicit Fail(const std::string& m) : std::runtime_error(m) {}
};

// ------------------------------------------------------------------ numpy pieces

// numpy's pairwise sum (DOUBLE_pairwise_sum), as add.reduce runs it over a contiguous axis
double pairwise_sum(const double* a, size_t n) {
    if (n < 8) {
        double res = 0.0;
        for (size_t i = 0; i < n; ++i) res += a[i];
        return res;
    }
    if (n <= 128) {
        double r[8];
        for (int j = 0; j < 8; ++j) r[j] = a[j];
        size_t i = 8;
        for (; i < n - (n % 8); i += 8)
            for (int j = 0; j < 8; ++j) r[j] += a[i + j];
        double res = ((r[0] + r[1]) + (r[2] + r[3])) + ((r[4] + r[5]) + (r[6] + r[7]));
        for (; i < n; ++i) res += a[i];
        return res;
    }
    size_t n2 = n / 2;
    n2 -= n2 % 8;
    return pairwise_sum(a, n2) + pairwise_sum(a + n2, n - n2);
}

inline double sum4(double a, double b, double c, double d) { return (((0.0 + a) + b) + c) + d; }
inline double sum3(double a, double b, double c) { return ((0.0 + a) + b) + c; }
inline double norm4(const double* q) { return std::sqrt(sum4(q[0] * q[0], q[1] * q[1], q[2] * q[2], q[3] * q[3])); }
inline double norm3(const double* v) { return std::sqrt(sum3(v[0] * v[0], v[1] * v[1], v[2] * v[2])); }

// numpy float32 sin / cos (simd_sincos_f32, the FMA3 path; |x| within the Cody-Waite range)
float np_sincos_f32(float x, bool cosine) {
    const float max_cody = cosine ? 71476.0625f : 117435.992f;
    if (!(std::fabs(x) <= max_cody)) throw Fail("np_sincos_f32: argument outside the SIMD range");
    float quadrant = x * 0x1.45f306p-1f;
    quadrant = quadrant + 0x1.800000p+23f;
    quadrant = quadrant - 0x1.800000p+23f;
    float r = std::fma(quadrant, -0x1.921fb0p+00f, x);
    r = std::fma(quadrant, -0x1.5110b4p-22f, r);
    r = std::fma(quadrant, -0x1.846988p-48f, r);
    const float r2 = r * r;
    float c = std::fma(0x1.98e616p-16f, r2, -0x1.6c06dcp-10f);
    c = std::fma(c, r2, 0x1.55553cp-05f);
    c = std::fma(c, r2, -0x1.000000p-01f);
    c = std::fma(c, r2, 0x1.000000p+00f);
    float s = std::fma(0x1.7d3bbcp-19f, r2, -0x1.a06bbap-13f);
    s = std::fma(s, r2, 0x1.11119ap-07f);
    s = std::fma(s, r2, -0x1.555556p-03f);
    s = std::fma(s, r2, 0.0f);
    s = std::fma(s, r, r);
    int iq = int(std::nearbyint(quadrant));
    if (cosine) iq += 1;
    float res = (iq & 1) == 0 ? s : c;
    if ((iq & 2) == 2) res = 0.0f - res;
    return res;
}

// anim_convert.quat_decompress (numpy float32; numpy's sin / cos): per field tables
struct QdTables {
    float ca[2048], sa[2048], cb[1024], sb[1024], len[2048], w[2048];
    QdTables() {
        const float ka = float(6.2831855 / 2047.0), kb = float(3.1415927 / 1023.0);
        for (int i = 0; i < 2048; ++i) {
            const float a = float(i) * ka - 3.1415927f;
            ca[i] = np_sincos_f32(a, true);
            sa[i] = np_sincos_f32(a, false);
            const float l = float(i) * float(1.0 / 2047.0);
            len[i] = l;
            w[i] = std::sqrt(std::max(0.0f, 1.0f - l * l));
        }
        for (int i = 0; i < 1024; ++i) {
            const float b = float(i) * kb - 1.5707964f;
            cb[i] = np_sincos_f32(b, true);
            sb[i] = np_sincos_f32(b, false);
        }
    }
};
const QdTables& qd() {
    static const QdTables t;
    return t;
}

inline void quat_decompress(uint32_t w, double out[4]) {
    const QdTables& T = qd();
    const uint32_t yaw = (w >> 21) & 0x7FF, pitch = (w >> 11) & 0x3FF, ln = w & 0x7FF;
    const float length = T.len[ln], cp = T.cb[pitch];
    out[0] = double((T.ca[yaw] * length) * cp);
    out[1] = double((T.sa[yaw] * length) * cp);
    out[2] = double(T.sb[pitch] * length);
    out[3] = double(T.w[ln]);
}

// anim_convert.quat_compress for one quaternion
uint32_t quat_compress(const double* qin) {
    double q[4];
    const double n = norm4(qin);
    for (int k = 0; k < 4; ++k) q[k] = qin[k] / n;
    if (q[3] < 0)
        for (int k = 0; k < 4; ++k) q[k] *= -1.0;
    const double s = std::min(1.0, norm3(q));
    const double th = s > 0 ? std::atan2(q[1], q[0]) : 0.0;
    const double ph = s > 0 ? std::asin(std::min(std::max(q[2] / std::max(s, 1e-30), -1.0), 1.0)) : 0.0;
    const double fa = (th + kPi) * 2047.0 / (2 * kPi);
    const double fb = (ph + kPi / 2) * 1023.0 / kPi;
    const double fc = s * 2047.0;
    const int64_t ra = int64_t(std::nearbyint(fa)), rb = int64_t(std::nearbyint(fb)), rc = int64_t(std::nearbyint(fc));
    uint32_t best = 0;
    double bestd = -1.0;
    for (int da = -1; da <= 1; ++da)
        for (int db = -1; db <= 1; ++db)
            for (int dc = -1; dc <= 1; ++dc) {
                int64_t a = (ra + da) % 2048;
                if (a < 0) a += 2048;
                a &= 0x7FF;
                const int64_t b = std::min<int64_t>(std::max<int64_t>(rb + db, 0), 1023);
                const int64_t c = std::min<int64_t>(std::max<int64_t>(rc + dc, 0), 2047);
                const uint32_t w = uint32_t((a << 21) | (b << 11) | c);
                double dq[4];
                quat_decompress(w, dq);
                const double d = std::fabs(sum4(dq[0] * q[0], dq[1] * q[1], dq[2] * q[2], dq[3] * q[3]));
                if (d > bestd) {
                    best = w;
                    bestd = d;
                }
            }
    return best;
}

// qmul / qconj / qrot / qangle (x, y, z, w)
inline void qmul(const double* a, const double* b, double* o) {
    const double x1 = a[0], y1 = a[1], z1 = a[2], w1 = a[3], x2 = b[0], y2 = b[1], z2 = b[2], w2 = b[3];
    o[0] = w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2;
    o[1] = w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2;
    o[2] = w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2;
    o[3] = w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2;
}
inline void cross(const double* a, const double* b, double* o) {
    o[0] = a[1] * b[2] - a[2] * b[1];
    o[1] = a[2] * b[0] - a[0] * b[2];
    o[2] = a[0] * b[1] - a[1] * b[0];
}
inline void qrot(const double* q, const double* v, double* o) {
    double c[3], t[3], c2[3];
    cross(q, v, c);
    for (int k = 0; k < 3; ++k) t[k] = 2.0 * c[k];
    cross(q, t, c2);
    for (int k = 0; k < 3; ++k) o[k] = v[k] + q[3] * t[k] + c2[k];
}
inline void qconj(const double* q, double* o) {
    o[0] = q[0] * -1.0;
    o[1] = q[1] * -1.0;
    o[2] = q[2] * -1.0;
    o[3] = q[3] * 1.0;
}
inline double qangle(const double* a, const double* b) {
    const double dot = std::fabs(sum4(a[0] * b[0], a[1] * b[1], a[2] * b[2], a[3] * b[3]));
    const double d = dot / std::max(norm4(a) * norm4(b), 1e-12);
    return (2.0 * std::acos(std::min(std::max(d, 0.0), 1.0))) * (180.0 / 3.141592653589793238462643383279502884);
}

// compose(pose, clip) for one bone: s = ps cs, q = pq cq, t = pt + pq ct
inline void compose1(const double* p, const double* c, double* o) {
    for (int k = 0; k < 3; ++k) o[k] = p[k] * c[k];
    qmul(p + 3, c + 3, o + 3);
    double r[3];
    qrot(p + 3, c + 7, r);
    for (int k = 0; k < 3; ++k) o[7 + k] = p[7 + k] + r[k];
}
inline void decompose1(const double* p, const double* l, double* o) {
    double pc[4];
    qconj(p + 3, pc);
    for (int k = 0; k < 3; ++k) o[k] = l[k] / p[k];
    qmul(pc, l + 3, o + 3);
    double d[3];
    for (int k = 0; k < 3; ++k) d[k] = l[7 + k] - p[7 + k];
    qrot(pc, d, o + 7);
}
Frames compose(const Frames& pose, const Frames& clip) {
    Frames o;
    o.nf = clip.nf;
    o.nb = clip.nb;
    o.v.resize(clip.v.size());
    for (int f = 0; f < clip.nf; ++f)
        for (int b = 0; b < clip.nb; ++b) compose1(pose.at(0, b), clip.at(f, b), o.at(f, b));
    return o;
}

// model_space: (F, n, 3) joint positions; parentless bones (other than 0) hang under 0
std::vector<double> model_space(const std::vector<int>& parents, const Frames& local) {
    const int n = local.nb, F = local.nf;
    std::vector<double> pos(size_t(F) * n * 3, 0.0), rot(size_t(F) * n * 4, 0.0);
    for (int i = 0; i < n; ++i) {
        int p = parents[size_t(i)];
        if (p < 0 && i != 0) p = 0;
        for (int f = 0; f < F; ++f) {
            const double* l = local.at(f, i);
            double* pi = &pos[(size_t(f) * n + i) * 3];
            double* ri = &rot[(size_t(f) * n + i) * 4];
            if (p < 0) {
                for (int k = 0; k < 3; ++k) pi[k] = l[7 + k];
                const double nn = norm4(l + 3);
                for (int k = 0; k < 4; ++k) ri[k] = l[3 + k] / nn;
            } else {
                const double* pp = &pos[(size_t(f) * n + p) * 3];
                const double* rp = &rot[(size_t(f) * n + p) * 4];
                double t[3], r[3], q[4];
                for (int k = 0; k < 3; ++k) t[k] = l[7 + k] * 1.0;
                qrot(rp, t, r);
                for (int k = 0; k < 3; ++k) pi[k] = pp[k] + r[k];
                qmul(rp, l + 3, q);
                const double nn = norm4(q);
                for (int k = 0; k < 4; ++k) ri[k] = q[k] / nn;
            }
        }
    }
    return pos;
}

void normalize_rotations(Frames& fr) {
    for (int f = 0; f < fr.nf; ++f)
        for (int b = 0; b < fr.nb; ++b) {
            double* q = fr.at(f, b) + 3;
            const double n = norm4(q);
            for (int k = 0; k < 4; ++k) q[k] /= n;
        }
}

// ------------------------------------------------------------------ bytes

void put32(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back(uint8_t(x >> 24));
    v.push_back(uint8_t(x >> 16));
    v.push_back(uint8_t(x >> 8));
    v.push_back(uint8_t(x));
}
void put16(std::vector<uint8_t>& v, uint16_t x) {
    v.push_back(uint8_t(x >> 8));
    v.push_back(uint8_t(x));
}
void set32(std::vector<uint8_t>& v, size_t o, uint32_t x) {
    v[o] = uint8_t(x >> 24);
    v[o + 1] = uint8_t(x >> 16);
    v[o + 2] = uint8_t(x >> 8);
    v[o + 3] = uint8_t(x);
}
uint32_t bits_of(float f) {
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}
void putf(std::vector<uint8_t>& v, double x) { put32(v, bits_of(float(x))); }
void pad16(std::vector<uint8_t>& v) { v.resize((v.size() + 15) & ~size_t(15), 0); }
// struct.unpack(">f") -> Python float -> struct.pack(">f"): the value round trip (a signalling NaN comes back quiet)
uint32_t f32_roundtrip(uint32_t u) {
    if ((u & 0x7F800000) == 0x7F800000 && (u & 0x7FFFFF)) u |= 0x400000;
    return u;
}
uint32_t popcount(uint32_t x) {
    uint32_t n = 0;
    for (; x; x &= x - 1) ++n;
    return n;
}

std::vector<uint8_t> rec_bytes(uint32_t typ, uint32_t fmt, const std::string& name, std::vector<uint8_t> body) {
    pad16(body);
    uint32_t w[6];
    if (!name_words(name, w)) throw Fail("name not encodable: " + name);
    std::vector<uint8_t> h;
    put32(h, uint32_t(0x30 + body.size()));
    put32(h, typ);
    put32(h, fmt);
    put32(h, 0);
    for (uint32_t x : w) put32(h, x);
    h.resize(h.size() + 8, 0);
    h.insert(h.end(), body.begin(), body.end());
    return h;
}

// The Skate 1 hierarchy record as the Xbox file stores it, from the converted PC file (fmt_abin swaps these fields in
// place: header words, HierarchyData u16 x2 + u32, parents, mirrors, 36-byte parts (8 words + 2 u16), bone names
// FastString<30> at the next 4-byte boundary; the rest is padding, left as it is)
std::vector<uint8_t> hierarchy_xbox(const Db& db, const Rec& r) {
    std::vector<uint8_t> out(db.data.begin() + long(r.offset), db.data.begin() + long(r.offset + r.size));
    if (db.be) return out;
    auto sw32 = [&](size_t o) {
        if (o + 4 > out.size()) throw Fail("Skate 1 hierarchy record: field outside the record");
        std::swap(out[o], out[o + 3]);
        std::swap(out[o + 1], out[o + 2]);
    };
    auto sw16 = [&](size_t o) {
        if (o + 2 > out.size()) throw Fail("Skate 1 hierarchy record: field outside the record");
        std::swap(out[o], out[o + 1]);
    };
    for (int i = 0; i < 10; ++i) sw32(size_t(4 * i));
    const size_t d = 48;
    const uint32_t nb = db.u16(r.offset + d), np = db.u32(r.offset + d + 4);
    sw16(d);
    sw16(d + 2);
    sw32(d + 4);
    for (uint32_t i = 0; i < 2 * nb; ++i) sw32(d + 8 + 4 * size_t(i));
    const size_t parts = d + 8 + 8 * size_t(nb);
    for (uint32_t i = 0; i < np; ++i) {
        const size_t p = parts + 36 * size_t(i);
        for (int k = 0; k < 8; ++k) sw32(p + 4 * size_t(k));
        sw16(p + 32);
        sw16(p + 34);
    }
    const size_t names = ((r.offset + parts + 36 * size_t(np) + 3) & ~size_t(3)) - r.offset;
    for (uint32_t i = 0; i < 5 * nb; ++i) sw32(names + 4 * size_t(i));
    return out;
}

// ------------------------------------------------------------------ plan / parts

struct PlanPart {
    int pi, first, cnt;
    uint32_t m[6];
    bool s16;
    bool has_coefs;
    std::vector<uint32_t> coefs;   // float bits
    bool float_rot;
};

// align_rotation_storage: dynamic programming over (rotations so far mod 4, last storage); Python dict order kept
int align_rotation_storage(std::vector<PlanPart>& plan) {
    std::vector<PlanPart*> items;
    for (PlanPart& e : plan)
        if (popcount(e.m[2]) + popcount(e.m[3]) > 0) items.push_back(&e);
    struct St {
        int mod, last;   // last: -1 None, 0 packed, 1 f32
        double cost;
        std::vector<bool> ch;
    };
    std::vector<St> states = {{0, -1, 0.0, {}}};
    for (PlanPart* e : items) {
        const int nq = int(popcount(e->m[2]) + popcount(e->m[3]));
        std::vector<int> options = e->float_rot ? std::vector<int>{1} : std::vector<int>{0, 1};
        std::vector<St> nxt;
        for (const St& s : states)
            for (int f : options) {
                if (s.last != -1 && f != s.last && s.mod != 0) continue;
                const int mod = (s.mod + nq) % 4;
                const double c = s.cost + double(nq * (f ? 16 : 4));
                auto it = std::find_if(nxt.begin(), nxt.end(), [&](const St& x) { return x.mod == mod && x.last == f; });
                if (it == nxt.end()) {
                    St n{mod, f, c, s.ch};
                    n.ch.push_back(f != 0);
                    nxt.push_back(n);
                } else if (c < it->cost) {
                    it->cost = c;
                    it->ch = s.ch;
                    it->ch.push_back(f != 0);
                }
            }
        states = nxt;
    }
    const St* best = nullptr;
    for (const St& s : states)
        if (!best || s.cost < best->cost) best = &s;
    int promoted = 0;
    if (best)
        for (size_t i = 0; i < items.size() && i < best->ch.size(); ++i)
            if (best->ch[i] && !items[i]->float_rot) {
                items[i]->float_rot = true;
                ++promoted;
            }
    return promoted;
}

// part_bytes: a Skate 1 AnimationPart for target bones [first, first + cnt); qwords = the QuatCompress words of
// every (frame, bone) of the clip (the same values part_bytes would compute)
std::vector<uint8_t> part_bytes(const Frames& target, const std::vector<uint32_t>& qwords, const PlanPart& e) {
    const int nf = target.nf, nb = e.cnt;
    auto bit = [&](int k, int i) { return (e.m[k * 2 + (i >> 5)] >> (i & 31)) & 1; };
    const bool traj_first = e.first == 0;
    std::vector<uint8_t> frames;
    size_t fs = 0;
    for (int i = 0; i < nb; ++i) {
        if (bit(0, i)) fs += 12;
        if (bit(1, i)) fs += e.float_rot ? 16 : 4;
        if (bit(2, i)) fs += (e.s16 && !(traj_first && i == 0)) ? 6 : 12;
    }
    frames.reserve(fs * size_t(nf));
    for (int f = 0; f < nf; ++f)
        for (int i = 0; i < nb; ++i) {
            const double* v = target.at(f, e.first + i);
            if (bit(0, i))
                for (int k = 0; k < 3; ++k) putf(frames, v[k]);
            if (bit(1, i)) {
                if (e.float_rot) {
                    double q[4];
                    const double n = norm4(v + 3);
                    for (int k = 0; k < 4; ++k) q[k] = v[3 + k] / n;
                    const double sg = q[3] < 0 ? -1.0 : 1.0;
                    for (int k = 0; k < 4; ++k) putf(frames, q[k] * sg);
                } else {
                    put32(frames, qwords[size_t(f) * target.nb + size_t(e.first + i)]);
                }
            }
            if (bit(2, i)) {
                if (e.s16 && !(traj_first && i == 0)) {
                    for (int k = 0; k < 3; ++k) {
                        const double t = std::min(std::max(std::nearbyint(v[7 + k] * TSCALE), -32768.0), 32767.0);
                        put16(frames, uint16_t(int16_t(t)));
                    }
                } else {
                    for (int k = 0; k < 3; ++k) putf(frames, v[7 + k]);
                }
            }
        }
    if (fs >= (1u << 18)) throw Fail("part frame size too large");
    const size_t head = 32 + (e.has_coefs ? 4 * size_t(nb) : 0);
    const size_t sqt = (head + 15) & ~size_t(15);
    uint32_t bf = (e.has_coefs ? 1u : 0u) | (uint32_t(nb - 1) << 1) | (uint32_t(fs) << 7) | (uint32_t(e.pi) << 25);
    bf |= (e.s16 ? 0x40000000u : 0u) | (e.float_rot ? 0x80000000u : 0u);
    std::vector<uint8_t> out;
    for (uint32_t x : e.m) put32(out, x);
    put32(out, bf);
    put32(out, uint32_t(sqt));
    if (e.has_coefs)
        for (uint32_t c : e.coefs) put32(out, c);
    out.resize(sqt, 0);
    out.insert(out.end(), frames.begin(), frames.end());
    pad16(out);
    return out;
}

std::vector<std::string> node_children(const Db& db, const Rec& r) {
    const size_t o = r.data;
    std::vector<std::string> out;
    auto name_at = [&](size_t p) {
        uint32_t w[6];
        for (int k = 0; k < 6; ++k) w[k] = db.u32(p + 4 * size_t(k));
        return decode_name(w);
    };
    if (r.type == HT_PHASEBLEND) {
        const uint32_t nc = db.u32(o + 8);
        for (uint32_t i = 0; i < nc; ++i) out.push_back(name_at(o + 36 + 24 * size_t(i)));
    } else if (r.type == HT_SELECTION) {
        const uint32_t n = db.u32(o + 8), eoff = db.u32(o + 12);
        size_t p = o + eoff;
        for (uint32_t i = 0; i < n; ++i) {
            out.push_back(name_at(p + 4));
            const uint32_t sz = db.u32(p);
            if (sz == 0) throw Fail("selection space entry of size 0");
            p += sz;
        }
    } else if (r.type == HT_SWITCH) {
        const uint32_t co = db.u32(o + 20), nc = db.u32(o + 28);
        for (uint32_t i = 0; i < nc; ++i) out.push_back(name_at(o + co + 24 * size_t(i)));
    }
    return out;
}

// ------------------------------------------------------------------ hand pose databases

// anim_convert.hand_poses: Skate 3's hand poses past Skate 1's as Skate 1 hand clip values (rotations only). Step 1, per
// bone a constant correction R = the normalized sum over the shared frames of conj(m(q83)) q81 (sign-aligned to the
// first): m(q83) R, m negating x, y for the right hand (Skate 1 stores the right hand mirrored, Skate 3 does not). Step 2,
// root to tip: each bone with a child turned by the shortest rotation that points it (Skate 1's bone, from Skate 1's
// joint) at Skate 3's child joint (Skate 3's rig + pose), both in the wrist frame, so the carried deck sits between the
// thumb and the fingers as in Skate 3.
struct HandPoses {
    Frames v;          // (n3 - n1, bones) s 1, q, t 0
    int n1 = 0, n3 = 0;
};
HandPoses hand_poses(const Db& a, const Db& b, bool mirror) {
    bool same = a.num_bones == b.num_bones && a.parents == b.parents && a.parts.size() == b.parts.size();
    for (size_t i = 0; same && i < a.parts.size(); ++i) same = a.parts[i].name == b.parts[i].name;
    if (!same) throw Fail("hand rigs differ");
    if (a.clips.empty() || b.clips.empty()) throw Fail("a hand database has no pose clip");
    const Frames x = a.clip_frames(0), y = b.clip_frames(0);
    HandPoses out;
    out.n1 = y.nf;
    out.n3 = x.nf;
    const int nb = x.nb;
    if (out.n3 <= out.n1) throw Fail("Skate 3's hand pose clip has no poses past Skate 1's");
    out.v.init(out.n3 - out.n1, nb);
    auto m = [&](const double* q, double* o) {
        o[0] = mirror ? -q[0] : q[0];
        o[1] = mirror ? -q[1] : q[1];
        o[2] = q[2];
        o[3] = q[3];
    };
    auto dot4 = [](const double* p, const double* q) { return ((p[0] * q[0] + p[1] * q[1]) + p[2] * q[2]) + p[3] * q[3]; };
    // step 1: per-bone correction from the shared poses
    std::vector<double> corr(size_t(nb) * 4);
    for (int k = 0; k < nb; ++k) {
        double acc[4] = {0.0, 0.0, 0.0, 0.0}, ref[4] = {0, 0, 0, 0};
        for (int f = 0; f < out.n1; ++f) {
            double q3[4], c[4], d[4];
            m(x.at(f, k) + 3, q3);
            c[0] = -q3[0];
            c[1] = -q3[1];
            c[2] = -q3[2];
            c[3] = q3[3];
            qmul(c, y.at(f, k) + 3, d);
            if (f == 0)
                for (int i = 0; i < 4; ++i) ref[i] = d[i];
            if (dot4(d, ref) < 0.0)
                for (int i = 0; i < 4; ++i) d[i] = -d[i];
            for (int i = 0; i < 4; ++i) acc[i] = acc[i] + d[i];
        }
        const double n = std::sqrt(dot4(acc, acc));
        for (int i = 0; i < 4; ++i) corr[size_t(k) * 4 + size_t(i)] = acc[i] / n;
    }
    // step 2: each bone with a child turned to point (Skate 1's bone, from Skate 1's joint) at Skate 3's child joint
    auto unit3 = [](const double* v, double* o) {
        const double n = std::sqrt((v[0] * v[0] + v[1] * v[1]) + v[2] * v[2]);
        for (int i = 0; i < 3; ++i) o[i] = v[i] / n;
    };
    auto unit4 = [&](double* q) {
        const double n = std::sqrt(dot4(q, q));
        for (int i = 0; i < 4; ++i) q[i] = q[i] / n;
    };
    const int p1i = b.pose_index("RIG_TPOSE"), p3i = a.pose_index("RIG_TPOSE");
    if (p1i < 0 || p3i < 0) throw Fail("a hand database has no RIG_TPOSE");
    Frames p1 = b.pose(p1i), p3 = a.pose(p3i);
    for (int k = 0; k < nb; ++k) {
        unit4(p1.at(0, k) + 3);
        unit4(p3.at(0, k) + 3);
    }
    std::vector<int> child(size_t(nb), -1);
    for (int k = 0; k < nb; ++k)
        if (a.parents[size_t(k)] >= 0 && child[size_t(a.parents[size_t(k)])] < 0) child[size_t(a.parents[size_t(k)])] = k;
    const double ident[4] = {0, 0, 0, 1.0}, zero[3] = {0, 0, 0};
    std::vector<double> w3(size_t(nb) * 4), j3(size_t(nb) * 3), w1(size_t(nb) * 4), j1(size_t(nb) * 3);
    for (int f = out.n1; f < out.n3; ++f) {
        for (int k = 0; k < nb; ++k) {
            const int pk = a.parents[size_t(k)];
            const double* c = x.at(f, k);
            double lq[4], lt[3], r[3];
            qmul(p3.at(0, k) + 3, c + 3, lq);
            qrot(p3.at(0, k) + 3, c + 7, lt);
            for (int i = 0; i < 3; ++i) lt[i] = p3.at(0, k)[7 + i] + lt[i];
            const double* pw = pk < 0 ? ident : &w3[size_t(pk) * 4];
            const double* pj = pk < 0 ? zero : &j3[size_t(pk) * 3];
            qmul(pw, lq, &w3[size_t(k) * 4]);
            qrot(pw, lt, r);
            for (int i = 0; i < 3; ++i) j3[size_t(k) * 3 + size_t(i)] = pj[i] + r[i];
        }
        for (int k = 0; k < nb; ++k) {
            const int pk = a.parents[size_t(k)];
            const double* pw = pk < 0 ? ident : &w1[size_t(pk) * 4];
            const double* pj = pk < 0 ? zero : &j1[size_t(pk) * 3];
            double r[3], q3[4], t1[4], t2[4], w[4];
            qrot(pw, p1.at(0, k) + 7, r);
            for (int i = 0; i < 3; ++i) j1[size_t(k) * 3 + size_t(i)] = pj[i] + r[i];
            m(x.at(f, k) + 3, q3);
            qmul(q3, &corr[size_t(k) * 4], t1);
            qmul(p1.at(0, k) + 3, t1, t2);
            qmul(pw, t2, w);
            const int c = child[size_t(k)];
            if (c >= 0) {
                double hv[3], have[3], wv[3], want[3], arc[4], nw[4];
                qrot(w, p1.at(0, c) + 7, hv);
                unit3(hv, have);
                for (int i = 0; i < 3; ++i) wv[i] = j3[size_t(c) * 3 + size_t(i)] - j1[size_t(k) * 3 + size_t(i)];
                unit3(wv, want);
                const double d = (have[0] * want[0] + have[1] * want[1]) + have[2] * want[2];
                arc[0] = have[1] * want[2] - have[2] * want[1];
                arc[1] = have[2] * want[0] - have[0] * want[2];
                arc[2] = have[0] * want[1] - have[1] * want[0];
                arc[3] = 1.0 + d;
                unit4(arc);
                qmul(arc, w, nw);
                for (int i = 0; i < 4; ++i) w[i] = nw[i];
            }
            for (int i = 0; i < 4; ++i) w1[size_t(k) * 4 + size_t(i)] = w[i];
            const double pc[4] = {-pw[0], -pw[1], -pw[2], pw[3]};
            const double* q1 = p1.at(0, k) + 3;
            const double qc1[4] = {-q1[0], -q1[1], -q1[2], q1[3]};
            double tt[4];
            qmul(pc, w, tt);
            qmul(qc1, tt, out.v.at(f - out.n1, k) + 3);
        }
    }
    return out;
}

// anim_convert.hand_database: SkaterOffBoard<Side>Hand.abin (Xbox): DBINFO OB_<SIDE>HAND, Skate 1's hand hierarchy record
// (GUID 0), the clip OB_POSES (one Skate 1 part, f32 rotations of every bone), the end.
std::vector<uint8_t> hand_database(const std::string& side, const Db& a, const Db& b, int* n1, int* n3) {
    const HandPoses hp = hand_poses(a, b, side == "Right");
    *n1 = hp.n1;
    *n3 = hp.n3;
    const int nf = hp.v.nf, nb = hp.v.nb;
    if (nb > 32) throw Fail("hand rig of more than 32 bones");
    PlanPart e{};
    e.pi = 0;
    e.first = 0;
    e.cnt = nb;
    e.m[2] = nb == 32 ? 0xFFFFFFFFu : (1u << nb) - 1u;
    e.s16 = false;
    e.has_coefs = false;
    e.float_rot = true;
    const std::vector<uint8_t> part = part_bytes(hp.v, std::vector<uint32_t>(), e);
    std::vector<uint8_t> body(56 + 4, 0);
    pad16(body);
    const uint32_t part_off = uint32_t(body.size());
    body.insert(body.end(), part.begin(), part.end());
    pad16(body);
    const DbClip& clip = b.clips[0];
    const size_t o = clip.rec->data;
    for (int k = 0; k < 8; ++k) set32(body, 4 * size_t(k), f32_roundtrip(b.u32(o + 4 * size_t(k))));
    set32(body, 32, f32_roundtrip(b.u32(o + 32)));
    set32(body, 36, bits_of(float(double(nf))));
    set32(body, 40, f32_roundtrip(b.u32(o + 40)));
    set32(body, 44, 0);
    set32(body, 48, 0);
    set32(body, 52, (clip.bitfield & ~0x3FFFF00u) | (1u << 8));
    set32(body, 56, part_off);
    const Rec* hier = nullptr;
    for (const Rec& r : b.records)
        if (r.type == HT_HIER) {
            hier = &r;
            break;
        }
    if (!hier) throw Fail("Skate 1 hand database has no hierarchy");
    std::vector<uint8_t> db_body = hierarchy_xbox(b, *hier);
    set32(db_body, 12, 0);
    const std::vector<uint8_t> rec = rec_bytes(HT_CLIP, SK81_FORMAT, "OB_POSES", std::move(body));
    db_body.insert(db_body.end(), rec.begin(), rec.end());
    std::vector<uint8_t> out;
    put32(out, uint32_t(0x30 + db_body.size()));
    put32(out, HT_DBINFO);
    put32(out, 0);
    put32(out, 0);
    std::string up = side;
    for (char& c : up) c = char(toupper((unsigned char)c));
    uint32_t iw[6];
    if (!name_words("OB_" + up + "HAND", iw)) throw Fail("hand database name");
    for (uint32_t w : iw) put32(out, w);
    out.resize(out.size() + 8, 0);
    out.insert(out.end(), db_body.begin(), db_body.end());
    out.resize(out.size() + 16, 0);
    return out;
}

// ------------------------------------------------------------------ inputs

std::string norm_member(std::string s) {
    for (char& c : s) c = c == '\\' ? '/' : char(tolower((unsigned char)c));
    return s;
}

std::vector<uint8_t> big_member(const sk8::BigArchive& b, const std::string& member, const char* what) {
    const std::string want = norm_member(member);
    for (size_t i = 0; i < b.entries.size(); ++i)
        if (norm_member(b.entries[i].name) == want) return b.read(i);
    throw Fail(std::string(what) + " has no member " + member);
}

void write_report(const Ctx& ctx, const std::string& rel, const std::string& text) {
    if (ctx.scratch.empty()) return;
    sk8mods_conv::write_out(ctx.scratch, rel, text);
}

// ------------------------------------------------------------------ the part

bool run_anim(const Ctx& ctx, State& state, std::string* why) {
    const auto t0 = std::chrono::steady_clock::now();
    try {
        if (!ctx.skate3) throw Fail("no Skate 3 copy");
        const char* misc = "big/miscload.big";
        std::map<std::string, Db> dbs;
        dbs.emplace("OffBoard", Db(ctx.skate3->read_member(misc, "data/anim/OffBoard.abin"), true));
        dbs.emplace("OnBoard", Db(ctx.skate3->read_member(misc, "data/anim/OnBoard.abin"), true));

        sk8::BigArchive s1big;
        s1big.open(sk8::path_join(ctx.skate1, "big/anim.big"));
        const char* s1what = "Skate 1 big/anim.big";
        const Db s1(big_member(s1big, "data/anim/animationDB.abin", s1what), false);
        const Db face81(big_member(s1big, "data/anim/SkaterFaceSim.abin", s1what), false);
        // a PC (little-endian) file read as such has its DBINFO type 1 at +4; an Xbox file would not decode
        std::set<std::string> s1_names;
        for (const Rec& r : s1.records) s1_names.insert(r.name);
        const Rec* hier = nullptr;
        for (const Rec& r : s1.records)
            if (r.type == HT_HIER) {
                hier = &r;
                break;
            }
        const int p81 = s1.pose_index("RIG_TPOSE");
        if (p81 < 0) throw Fail("Skate 1 animationDB.abin has no RIG_TPOSE");
        Frames pose81 = s1.pose(p81);
        const std::vector<int>& parents = s1.parents;

        std::map<std::string, Frames> pose83;
        for (auto& kv : dbs) {
            const Db& db = kv.second;
            bool same = db.num_bones == s1.num_bones && db.parents == s1.parents && db.parts.size() == s1.parts.size();
            for (size_t i = 0; same && i < db.parts.size(); ++i) same = db.parts[i].name == s1.parts[i].name;
            if (!same) throw Fail(kv.first + ".abin: skeleton differs from Skate 1's");
            const int pi = db.pose_index("RIG_TPOSE");
            if (pi < 0) throw Fail(kv.first + ".abin has no RIG_TPOSE");
            pose83[kv.first] = db.pose(pi);
        }
        for (auto& kv : pose83) normalize_rotations(kv.second);
        normalize_rotations(pose81);

        // what goes in: every OffBoard clip / node, + the OnBoard extras and their children
        std::vector<std::pair<std::string, const Rec*>> want;
        std::set<std::string> seen;
        std::function<bool(const std::string&, const std::string&)> add = [&](const std::string& k, const std::string& name) {
            const Db& db = dbs.at(k);
            const Rec* r = db.record(name);
            if (!r || seen.count(name)) return r != nullptr;
            seen.insert(name);
            want.push_back({k, r});
            for (const std::string& c : node_children(db, *r))
                if (!add(k, c)) throw Fail(k + ": child " + c + " of " + name + " missing");
            return true;
        };
        for (const Rec& r : dbs.at("OffBoard").records)
            if (r.type == HT_CLIP || r.type == HT_PHASEBLEND || r.type == HT_SELECTION || r.type == HT_BLENDSPACE ||
                r.type == HT_SWITCH)
                add("OffBoard", r.name);
        for (const char* n : ONBOARD_EXTRA)
            if (!add("OnBoard", n)) throw Fail(std::string("OnBoard.abin has no ") + n);
        for (const auto& w : want)
            if (w.second->type == HT_BLENDSPACE || w.second->type == HT_SWITCH)
                throw Fail("node type not handled: " + w.second->name);

        // hand pose databases: Skate 3's hand poses past Skate 1's, registered by the mod after Skate 1's (H54), so blend
        // pose keys keep Skate 3's pose ids
        const char* const sides[2] = {"Left", "Right"};
        std::vector<uint8_t> hand_xbox[2];
        int hand_n1[2] = {0, 0}, hand_n3[2] = {0, 0};
        for (int h = 0; h < 2; ++h) {
            const std::string member = std::string("data/anim/Skater") + sides[h] + "Hand.abin";
            const Db a(ctx.skate3->read_member(misc, member), true);
            const Db b(big_member(s1big, member, s1what), false);
            hand_xbox[h] = hand_database(sides[h], a, b, &hand_n1[h], &hand_n3[h]);
        }
        if (hand_n1[1] != hand_n1[0] || hand_n3[1] != hand_n3[0]) throw Fail("the hands' pose counts differ");
        const int s1_hand_frames = hand_n1[0], s3_hand_frames = hand_n3[0];
        const int s1_face_frames = face81.clips.at(0).num_frames;

        std::vector<std::pair<std::string, std::vector<uint8_t>>> recs;
        std::map<std::pair<std::string, int>, int> hand_keys;
        int stat_parts = 0, stat_float_rot = 0, stat_align = 0, stat_float_trans = 0, stat_frames = 0;
        const char* decode_dump = getenv("OFFBOARD_ANIM_DECODE_DUMP");   // dev: the decoded Skate 3 clips (anim_check.py)
        FILE* ddump = decode_dump ? fopen(decode_dump, "wb") : nullptr;

        for (const auto& w : want) {
            const Rec& r = *w.second;
            if (r.type != HT_CLIP) continue;
            const Db& db = dbs.at(w.first);
            const int ci = db.clip_index(r.name);
            if (ci < 0) throw Fail("clip " + r.name + " not in the clip map");
            const DbClip& clip = db.clips[size_t(ci)];
            if (clip.codec != "VBR") throw Fail(r.name + ": codec " + clip.codec + " (VBR expected)");
            Frames f83 = db.clip_frames(ci);
            const int nf = f83.nf, nbones = f83.nb;
            if (ddump) {
                const uint32_t hdr[3] = {uint32_t(r.name.size()), uint32_t(nf), uint32_t(nbones)};
                fwrite(hdr, 4, 3, ddump);
                fwrite(r.name.data(), 1, r.name.size(), ddump);
                for (double x : f83.v) {
                    const float fx = float(x);
                    fwrite(&fx, 4, 1, ddump);
                }
            }
            normalize_rotations(f83);
            const Frames& p83 = pose83.at(w.first);
            Frames local = compose(p83, f83);
            Frames target;
            target.nf = nf;
            target.nb = nbones;
            target.v.resize(local.v.size());
            for (int f = 0; f < nf; ++f)
                for (int b = 0; b < nbones; ++b) decompose1(pose81.at(0, b), local.at(f, b), target.at(f, b));

            uint32_t bitfield = clip.bitfield;
            if (bitfield & PHASE) bitfield |= LOOP;
            const bool channel = (bitfield & CHANNEL) != 0;
            std::map<int, const DbPart*> sk83_parts;
            for (const DbPart& pt : clip.parts) sk83_parts[pt.part_index] = &pt;
            std::vector<PlanPart> plan;
            for (size_t pi = 0; pi < s1.parts.size(); ++pi) {
                const int first = s1.parts[pi].first, cnt = s1.parts[pi].cnt;
                PlanPart e{};
                e.pi = int(pi);
                e.first = first;
                e.cnt = cnt;
                for (int i = 0; i < cnt; ++i) {
                    double ms = 0, mt = 0, ma = 0;
                    const double ident[4] = {0, 0, 0, 1.0};
                    bool ma_nan = false;
                    for (int f = 0; f < nf; ++f) {
                        const double* v = target.at(f, first + i);
                        for (int k = 0; k < 3; ++k) ms = std::max(ms, std::fabs(v[k] - 1.0));
                        const double a = qangle(v + 3, ident);
                        if (a != a) ma_nan = true;
                        ma = std::max(ma, a);
                        for (int k = 0; k < 3; ++k) mt = std::max(mt, std::fabs(v[7 + k]));
                    }
                    if (ma_nan) throw Fail(r.name + ": NaN rotation");
                    if (ms > 1e-5) e.m[i >> 5] |= 1u << (i & 31);
                    if (ma > 1e-4) e.m[2 + (i >> 5)] |= 1u << (i & 31);
                    if (mt > 0.0) e.m[4 + (i >> 5)] |= 1u << (i & 31);
                }
                e.has_coefs = false;
                if (channel) {
                    e.has_coefs = true;
                    auto it = sk83_parts.find(int(pi));
                    bool got = false;
                    if (it != sk83_parts.end()) {
                        const DbPart& pt = *it->second;
                        if (db.u32(pt.offset) & 1) {
                            for (int k = 0; k < pt.bones; ++k)
                                e.coefs.push_back(f32_roundtrip(db.u32(pt.offset + 16 + 4 * size_t(k))));
                            got = true;
                        }
                    }
                    if (!got) e.coefs.assign(size_t(cnt), 0u);
                    if (int(e.coefs.size()) != cnt) throw Fail(r.name + ": channel coefficient count differs from the part");
                }
                bool any = false;
                for (uint32_t x : e.m) any |= x != 0;
                if (!any && !channel) continue;
                double tmax = 0.0;
                for (int f = 0; f < nf; ++f)
                    for (int i = first == 0 ? 1 : 0; i < cnt; ++i)
                        for (int k = 0; k < 3; ++k) tmax = std::max(tmax, std::fabs(target.at(f, first + i)[7 + k]));
                e.s16 = tmax < 32767.0 / TSCALE;
                if (!e.s16) ++stat_float_trans;
                e.float_rot = false;
                plan.push_back(e);
            }

            // rotation storage per part (QuatCompress unless --rot-tol / --pos-tol)
            std::vector<uint32_t> qwords(size_t(nf) * nbones);
            Frames qc = target;
            for (int f = 0; f < nf; ++f)
                for (int b = 0; b < nbones; ++b) {
                    const uint32_t qw = quat_compress(target.at(f, b) + 3);
                    qwords[size_t(f) * nbones + b] = qw;
                    quat_decompress(qw, qc.at(f, b) + 3);
                }
            const std::vector<double> exact = model_space(parents, compose(pose81, target));
            std::map<int, size_t> part_of;
            for (size_t k = 0; k < plan.size(); ++k)
                for (int i = 0; i < plan[k].cnt; ++i) part_of[plan[k].first + i] = k;
            for (PlanPart& e : plan) {
                double mx = 0;
                bool anyb = false;
                for (int i = 0; i < e.cnt; ++i) {
                    if (!((e.m[2 + (i >> 5)] >> (i & 31)) & 1)) continue;
                    anyb = true;
                    for (int f = 0; f < nf; ++f)
                        mx = std::max(mx, qangle(qc.at(f, e.first + i) + 3, target.at(f, e.first + i) + 3));
                }
                if (anyb && mx > ROT_TOL) {
                    e.float_rot = true;
                    ++stat_float_rot;
                }
            }
            for (;;) {
                Frames sim = target;
                for (const PlanPart& e : plan)
                    if (!e.float_rot)
                        for (int f = 0; f < nf; ++f)
                            for (int i = 0; i < e.cnt; ++i)
                                for (int k = 0; k < 4; ++k) sim.at(f, e.first + i)[3 + k] = qc.at(f, e.first + i)[3 + k];
                const std::vector<double> got = model_space(parents, compose(pose81, sim));
                std::vector<double> err(size_t(nbones), 0.0);
                for (int b = 0; b < nbones; ++b) {
                    double m = 0;
                    for (int f = 0; f < nf; ++f) {
                        const size_t o = (size_t(f) * nbones + b) * 3;
                        const double dv[3] = {got[o] - exact[o], got[o + 1] - exact[o + 1], got[o + 2] - exact[o + 2]};
                        const double n = norm3(dv);
                        if (n != n) throw Fail(r.name + ": NaN joint error");
                        if (f == 0 || n > m) m = n;
                    }
                    err[size_t(b)] = m;
                }
                int b = 0;
                for (int i = 1; i < nbones; ++i)
                    if (err[size_t(i)] > err[size_t(b)]) b = i;
                if (err[size_t(b)] * 1000.0 <= POS_TOL) break;
                int j = b;
                PlanPart* e = nullptr;
                while (j >= 0) {
                    auto it = part_of.find(j);
                    if (it != part_of.end() && !plan[it->second].float_rot) {
                        e = &plan[it->second];
                        break;
                    }
                    j = j == 0 ? -1 : (parents[size_t(j)] >= 0 ? parents[size_t(j)] : 0);
                }
                if (!e) break;
                e->float_rot = true;
                ++stat_float_rot;
            }
            stat_align += align_rotation_storage(plan);

            std::vector<std::pair<int, std::vector<uint8_t>>> parts;
            for (const PlanPart& e : plan) {
                ++stat_parts;
                parts.push_back({e.pi, part_bytes(target, qwords, e)});
            }
            // clip record body
            const size_t nparts = parts.size();
            std::vector<uint8_t> body(56 + 4 * nparts, 0);
            pad16(body);
            std::vector<uint32_t> offs;
            for (const auto& pb : parts) {
                offs.push_back(uint32_t(body.size()));
                body.insert(body.end(), pb.second.begin(), pb.second.end());
            }
            // blend pose parts (4-byte table, then the parts)
            const size_t o = r.data;
            const uint32_t nbpp = (clip.bitfield >> 13) & 0x1F;
            const size_t bpp_off = body.size();
            body.resize(body.size() + 4 * size_t(nbpp), 0);
            std::vector<uint32_t> pofs;
            for (uint32_t i = 0; i < nbpp; ++i) {
                const size_t b = o + db.u32(o + clip.blend_parts + 4 * size_t(i));
                const uint32_t nk = db.u32(b + 48);
                uint32_t pw[6];
                for (int k = 0; k < 6; ++k) pw[k] = db.u32(b + 4 * size_t(k));
                const std::string name = decode_name(pw);
                pofs.push_back(uint32_t(body.size()));
                if (b + 48 > db.data.size()) throw Fail("blend pose part outside the file");
                body.insert(body.end(), db.data.begin() + long(b), db.data.begin() + long(b + 48));
                put32(body, nk);
                for (uint32_t k = 0; k < nk; ++k) {
                    const int16_t t = db.i16(b + 52 + 4 * size_t(k));
                    uint32_t fr = db.u16(b + 54 + 4 * size_t(k));
                    if ((name == "LEFTHAND" || name == "RIGHTHAND") && int(fr) >= s1_hand_frames) {
                        if (int(fr) >= s3_hand_frames)
                            throw Fail(r.name + ": hand key " + std::to_string(fr) + " past Skate 3's " +
                                       std::to_string(s3_hand_frames) + " hand poses");
                        ++hand_keys[{name, int(fr)}];
                    }
                    if (name == "FACE" && int(fr) >= s1_face_frames)
                        throw Fail(r.name + ": face key " + std::to_string(fr) + " past Skate 1's " +
                                   std::to_string(s1_face_frames) + " face poses");
                    put16(body, uint16_t(t));
                    put16(body, uint16_t(fr));
                }
            }
            for (size_t i = 0; i < pofs.size(); ++i) set32(body, bpp_off + 4 * i, pofs[i]);
            pad16(body);
            const size_t attr_off = body.size();
            const uint32_t nattr = clip.bitfield & 0xFF;
            {
                size_t a = o + clip.attributes;
                for (uint32_t i = 0; i < nattr; ++i) {
                    const uint32_t sz = db.u32(a);
                    if (sz % 16 || sz == 0 || a + sz > db.data.size()) throw Fail(r.name + ": attribute size");
                    const uint8_t at = db.data.at(a + 32);
                    if (at != 0 && at != 1 && at != 3) throw Fail(r.name + ": attribute type");
                    body.insert(body.end(), db.data.begin() + long(a), db.data.begin() + long(a + sz));
                    a += sz;
                }
            }
            bitfield = (bitfield & ~0x3FFFF00u) | (uint32_t(nparts) << 8) | (nbpp << 13);
            for (int k = 0; k < 8; ++k) set32(body, 4 * size_t(k), f32_roundtrip(db.u32(o + 4 * size_t(k))));
            for (int k = 0; k < 3; ++k) set32(body, 32 + 4 * size_t(k), f32_roundtrip(db.u32(o + 32 + 4 * size_t(k))));
            set32(body, 44, nattr ? uint32_t(attr_off) : 0);
            set32(body, 48, nbpp ? uint32_t(bpp_off) : 0);
            set32(body, 52, bitfield);
            for (size_t i = 0; i < offs.size(); ++i) set32(body, 56 + 4 * i, offs[i]);
            recs.push_back({r.name, rec_bytes(HT_CLIP, SK81_FORMAT, r.name, std::move(body))});
            stat_frames += nf;
        }
        if (ddump) fclose(ddump);

        // nodes as stored
        for (const auto& w : want) {
            const Rec& r = *w.second;
            if (r.type != HT_PHASEBLEND && r.type != HT_SELECTION) continue;
            const Db& db = dbs.at(w.first);
            std::vector<uint8_t> body(db.data.begin() + long(r.data), db.data.begin() + long(r.offset + r.size));
            recs.push_back({r.name, rec_bytes(r.type, SK81_FORMAT, r.name, std::move(body))});
        }

        // database: DBINFO, the Skate 1 hierarchy (Xbox bytes, GUID 0), clips, nodes, end
        std::vector<uint8_t> body = hierarchy_xbox(s1, *hier);
        set32(body, 12, 0);
        for (const auto& rb : recs) body.insert(body.end(), rb.second.begin(), rb.second.end());
        std::vector<uint8_t> out;
        put32(out, uint32_t(0x30 + body.size()));
        put32(out, HT_DBINFO);
        put32(out, 0);
        put32(out, 0);
        uint32_t iw[6];
        name_words("OFFBOARD", iw);
        for (uint32_t x : iw) put32(out, x);
        out.resize(out.size() + 8, 0);
        out.insert(out.end(), body.begin(), body.end());
        out.resize(out.size() + 16, 0);

        // checks: names unique, none also in Skate 1's animationDB, clip limit
        std::vector<std::string> names;
        int nclips = 0;
        for (const auto& rb : recs) names.push_back(rb.first);
        for (const auto& w : want)
            if (w.second->type == HT_CLIP) ++nclips;
        std::vector<std::string> sorted_names = names;
        std::sort(sorted_names.begin(), sorted_names.end());
        for (size_t i = 1; i < sorted_names.size(); ++i)
            if (sorted_names[i] == sorted_names[i - 1]) throw Fail("duplicate record name " + sorted_names[i]);
        for (const std::string& n : sorted_names)
            if (s1_names.count(n)) throw Fail("record name also in Skate 1's animationDB: " + n);
        if (nclips > 2048) throw Fail("more than MAX_ANIMS_PER_DB (2048) clips");

        std::vector<uint8_t> pc;
        if (!pc_abin("SkaterOffBoardDB.abin", out, &pc, why)) return false;
        state.files["data/anim/SkaterOffBoardDB.abin"] = std::move(pc);
        for (int h = 0; h < 2; ++h) {
            const std::string name = std::string("SkaterOffBoard") + sides[h] + "Hand.abin";
            std::vector<uint8_t> hpc;
            if (!pc_abin(name.c_str(), hand_xbox[h], &hpc, why)) return false;
            state.files["data/anim/" + name] = std::move(hpc);
        }
        state.clip_names = sorted_names;

        // reports (scratch): the Xbox databases, clip_names.txt, hand_pose_keys.tsv, a summary
        std::string cn;
        for (const std::string& n : sorted_names) cn += n + "\n";
        if (!ctx.scratch.empty()) {
            sk8mods_conv::write_out(ctx.scratch, "anim/SkaterOffBoardDB.abin", out);
            write_report(ctx, "anim/clip_names.txt", cn);
            for (int h = 0; h < 2; ++h)
                sk8mods_conv::write_out(ctx.scratch, std::string("anim/SkaterOffBoard") + sides[h] + "Hand.abin", hand_xbox[h]);
            std::string hp = "pose\tkeys_left\tkeys_right\n";
            for (int fr = s1_hand_frames; fr < s3_hand_frames; ++fr) {
                const auto l = hand_keys.find({"LEFTHAND", fr}), rr = hand_keys.find({"RIGHTHAND", fr});
                const int nl = l == hand_keys.end() ? 0 : l->second, nr = rr == hand_keys.end() ? 0 : rr->second;
                if (!nl && !nr) continue;
                char line[64];
                snprintf(line, sizeof line, "%d\t%d\t%d\n", fr, nl, nr);
                hp += line;
            }
            write_report(ctx, "anim/hand_pose_keys.tsv", hp);
        }
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        char msg[512];
        snprintf(msg, sizeof msg,
                 "  anim: %d clips (%d frames), %zu records, %zu bytes (Xbox %zu, sha1 %s); parts %d, f32 rotations %d "
                 "(+%d batch-aligned), f32 translations %d; hand poses %d..%d (Xbox sha1 %.12s / %.12s); %.1f s",
                 nclips, stat_frames, recs.size(), state.files["data/anim/SkaterOffBoardDB.abin"].size(), out.size(),
                 sk8mods_conv::sha1_hex(out.data(), out.size()).c_str(), stat_parts, stat_float_rot, stat_align,
                 stat_float_trans, s1_hand_frames, s3_hand_frames - 1,
                 sk8mods_conv::sha1_hex(hand_xbox[0].data(), hand_xbox[0].size()).c_str(),
                 sk8mods_conv::sha1_hex(hand_xbox[1].data(), hand_xbox[1].size()).c_str(), secs);
        if (ctx.log) ctx.log(msg);
        write_report(ctx, "anim/report.txt", std::string(msg) + "\n");
        return true;
    } catch (const std::exception& e) {
        *why = e.what();
        return false;
    }
}

} // namespace

OFFBOARD_CONVERT_PART(g_anim_part, "anim", 10, run_anim);

} // namespace offboard_conv
