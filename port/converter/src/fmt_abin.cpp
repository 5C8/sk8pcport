// Animation databases (.abin): Xbox 360 big-endian -> PC little-endian, field by field.
//
// Readers (game source, all raw casts of the loaded file, no swaps):
//   container   sk8/code/anim/DataBase.cpp:91-160 (SetDBContent: DataHeaderSt chain), 228-262
//               (UpdatePartNames writes part name indexes in place)
//   layouts     sk8/code/anim/shared/animformats.h (DataHeaderSt, HierarchyData, AnimationData,
//               PoseData, PhysicsParamData_, Attribute*, BlendSpace*, PhaseBlendData,
//               SwitchNodeData, BlendPosePart / PoseKey), shared/animationpart.h (AnimationPart)
//   SQT frames  sk8/code/anim/animcmd/extractpacked.cpp: Scalar_ExtractPackedN (737-935) reads
//               them as float / uint32 / int16 through pointer casts, Vector_ExtractPackedN
//               (345-724) with 16-byte unaligned vector loads (VEC_LOAD_UNALIGNED)
//   names       packages/scaffold/dev/scaffold/util/FastString.h: Util::FastString<N> is
//               ceil(N/6) uint32 words (six base-38 characters each), compared as integers
//
// File: [DBINFO header (48 bytes, its mSize covers the whole file)] then DataHeaderSt records
// {u32 mSize, mType, mFormat, mPadding (GUID, written at load); FastString<36> mName; 8 pad}
// whose data starts at +48; mSize is a multiple of 16; a record with mSize 0 ends the chain
// (16 bytes, the file's last). Every field is 32-bit except: HierarchyData mNbBones /
// mHasTrajectory (u16), HierarchyPart mIsAnimated / mPartNameIndex (u16), PoseKey (s16, u16),
// AttributeHeader_::mAttributeType (u8), and the SQT frames of an AnimationPart:
//   per frame (GetFrameSize bytes), bone by bone, only the channels the part's masks select:
//     scale      3 x f32                                     (masks[0..1])
//     rotation   u32 QuatCompress word, or 4 x f32 when bit 31 of mBitField is set (masks[2..3])
//     translation 3 x s16 (1/8191 units) when bit 30 is set, else 3 x f32 (masks[4..5]);
//                bone 0 of the part that starts the output (hierarchy part offset 0, the
//                trajectory) always has 3 x f32
// PC layout: the same bytes, each value in its own width little-endian. The runtime contract for
// the decoders is in the report of `fmt-test --only abin` and in docs/DECISIONS.md.
#include "fmt_util.h"
#include "sk8conv/io.h"

#include <cmath>
#include <cstring>
#include <map>
#include <set>

namespace sk8 {
namespace {

enum : uint32_t {
    HT_DBINFO = 1,
    HT_ANIMATION = 2,
    HT_POSE = 3,
    HT_HIERARCHY = 4,
    HT_PHYSICSPARAMS = 5,
    HT_BLENDSPACE = 6,
    HT_PHASEBLEND = 7,
    HT_SWITCHNODE = 8,
};
constexpr uint32_t kHeader = 48;      // kAlignedDataHeaderSize

// Field layout of one AnimationPart frame stream (also used by the verifier's decoder).
struct PartLayout {
    uint32_t masks[6];
    uint32_t bitfield, sqt_offset;
    uint32_t bones, frame_size;
    bool channel, comp_t, comp_q;
    bool traj_first;                  // bone 0 translation is 3 x f32 even with comp_t
    bool bit(int chan, uint32_t bone) const { return (masks[chan * 2 + (bone >> 5)] >> (bone & 31)) & 1; }
    uint32_t size_with(bool traj) const {
        uint32_t s = 0;
        for (uint32_t i = 0; i < bones; ++i) {
            if (bit(0, i)) s += 12;
            if (bit(1, i)) s += comp_q ? 4 : 16;
            if (bit(2, i)) s += (comp_t && !(traj && i == 0)) ? 6 : 12;
        }
        return s;
    }
};

struct WalkStats {
    uint64_t records = 0, clips = 0, poses = 0, parts = 0, frames = 0, hier = 0, attrs = 0, bpp = 0, keys = 0;
    uint64_t traj_by_hier = 0, traj_by_size = 0, traj_disagree = 0, padding = 0;
    std::map<uint32_t, uint64_t> types;
};

// Every walked AnimationPart: offset, frame count, layout (for the verifier's decoder).
struct PartRef {
    size_t off;
    uint32_t frames;
    PartLayout lay;
};

class AbinWalker {
public:
    AbinWalker(FlatSwap& s, WalkStats* st, std::vector<PartRef>* parts) : s_(s), st_(st ? *st : dummy_), parts_(parts) {}

    void run() {
        const size_t n = s_.size();
        if (n < 16 || n % 16) throw Error(strf("size %zu is not a multiple of 16", n));
        // the database's hierarchy (part offsets decide which part holds the trajectory bone)
        size_t o = s_.u32(4) == HT_DBINFO ? kHeader : 0;
        for (size_t p = o; p + 8 <= n;) {
            const uint32_t sz = s_.u32(p);
            if (sz == 0) break;
            if (s_.u32(p + 4) == HT_HIERARCHY) {
                if (have_hier_) throw Error("two hierarchies");
                read_hier_parts(p + kHeader);
                have_hier_ = true;
            }
            if (sz % 16 || sz < kHeader || sz > n - p) throw Error(strf("record at 0x%zX: bad size 0x%X", p, sz));
            p += sz;
        }
        if (o) header(0, n);
        for (;;) {
            s_.need(o, 4);
            const uint32_t sz = s_.u32(o);
            if (sz == 0) {
                s_.sw(o, 4);
                pad_fill(o + 4, n - o - 4);
                break;
            }
            const uint32_t type = s_.u32(o + 4);
            ++st_.records;
            ++st_.types[type];
            header(o, o + sz);
            rec_ = o;
            rec_end_ = o + sz;
            const size_t d = o + kHeader;
            switch (type) {
            case HT_HIERARCHY: hierarchy(d); break;
            case HT_ANIMATION: animation(d); break;
            case HT_POSE: pose(d); break;
            case HT_PHYSICSPARAMS: physics(d); break;
            case HT_BLENDSPACE: blendspace(d); break;
            case HT_PHASEBLEND: phaseblend(d); break;
            case HT_SWITCHNODE: switchnode(d); break;
            default: throw Error(strf("record at 0x%zX: unknown type %u", o, type));
            }
            pad_fill(o, sz);
            o += sz;
        }
    }

private:
    // Unclaimed bytes of [off, off+len) that are padding: 0x00 or 0xCD (the tool's fill).
    void pad_fill(size_t off, size_t len) {
        for (size_t i = off; i < off + len; ++i)
            if (!s_.claimed(i) && (s_.src()[i] == 0 || s_.src()[i] == 0xCD)) {
                s_.pad(i, 1);
                ++st_.padding;
            }
    }
    void in_rec(size_t off, size_t len, const char* what) const {
        if (off < rec_ + kHeader || off > rec_end_ || len > rec_end_ - off)
            throw Error(strf("record at 0x%zX: %s (0x%zX + %zu) outside the record", rec_, what, off, len));
    }
    void words(size_t off, size_t count, const char* what) {
        in_rec(off, count * 4, what);
        s_.sw(off, 4, count);
    }
    void header(size_t o, size_t end) {
        if (end - o < kHeader) throw Error(strf("record at 0x%zX: shorter than its header", o));
        s_.sw(o, 4, 4);        // mSize mType mFormat mPadding
        s_.sw(o + 16, 4, 6);   // FastString<36> mName
        pad_fill(o + 40, 8);
    }
    void read_hier_parts(size_t d) {
        const uint32_t nb = s_.u16(d), np = s_.u32(d + 4);
        const size_t parts = d + 8 + 8 * size_t(nb);
        for (uint32_t i = 0; i < np; ++i) hier_offsets_.push_back(s_.u32(parts + 36 * i + 28));
    }

    void hierarchy(size_t d) {
        ++st_.hier;
        in_rec(d, 8, "hierarchy");
        const uint32_t nb = s_.u16(d), np = s_.u32(d + 4);
        s_.sw(d, 2, 2);
        s_.sw(d + 4, 4);
        words(d + 8, nb, "parents");
        words(d + 8 + 4 * size_t(nb), nb, "mirrors");
        const size_t parts = d + 8 + 8 * size_t(nb);
        uint32_t total = 0;
        for (uint32_t i = 0; i < np; ++i) {
            const size_t p = parts + 36 * size_t(i);
            words(p, 8, "part");              // name, mNbBones, mPartOffset
            in_rec(p + 32, 4, "part");
            s_.sw(p + 32, 2, 2);              // mIsAnimated, mPartNameIndex
            if (s_.u32(p + 28) != total) throw Error(strf("hierarchy part %u: offset %u, expected %u", i, s_.u32(p + 28), total));
            total += s_.u32(p + 24);
        }
        if (total != nb) throw Error(strf("hierarchy parts hold %u bones of %u", total, nb));
        for (uint32_t i = 0; i < nb; ++i) {
            const int32_t par = int32_t(s_.u32(d + 8 + 4 * i));
            const int32_t mir = int32_t(s_.u32(d + 8 + 4 * (nb + i)));
            if (par < -1 || par >= int32_t(nb) || mir < -1 || mir >= int32_t(nb)) throw Error(strf("hierarchy bone %u: parent %d mirror %u", i, par, mir));
        }
        const size_t names = align_up(uint32_t(parts + 36 * size_t(np)), 4);
        words(names, 5 * size_t(nb), "bone names");   // FastString<30>
    }

    PartLayout layout_of(size_t p) const {
        PartLayout l;
        for (int k = 0; k < 6; ++k) l.masks[k] = s_.u32(p + 4 * k);
        l.bitfield = s_.u32(p + 24);
        l.sqt_offset = s_.u32(p + 28);
        l.bones = ((l.bitfield >> 1) & 0x3F) + 1;
        l.frame_size = (l.bitfield >> 7) & 0x3FFFF;
        l.channel = l.bitfield & 1;
        l.comp_t = (l.bitfield & 0x40000000) != 0;
        l.comp_q = (l.bitfield & 0x80000000) == 0;
        l.traj_first = false;
        return l;
    }

    // AnimationPart at p with `frames` frames; `end` bounds its data.
    void part(size_t p, uint32_t frames) {
        ++st_.parts;
        in_rec(p, 32, "animation part");
        PartLayout l = layout_of(p);
        words(p, 8, "part header");
        // trajectory rule: the frame size must match the layout with or without it
        const uint32_t plain = l.size_with(false), traj = l.size_with(true);
        const uint32_t name_index = (l.bitfield >> 25) & 0x1F;
        int by_hier = -1;
        if (have_hier_ && name_index < hier_offsets_.size()) by_hier = hier_offsets_[name_index] == 0;
        if (plain != traj) {
            if (l.frame_size == traj) l.traj_first = true;
            else if (l.frame_size != plain)
                throw Error(strf("part at 0x%zX: frame size %u fits neither layout (%u / %u)", p, l.frame_size, plain, traj));
            if (by_hier >= 0) {
                ++st_.traj_by_hier;
                if (bool(by_hier) != l.traj_first) ++st_.traj_disagree;
            } else
                ++st_.traj_by_size;
        } else {
            if (l.frame_size != plain) throw Error(strf("part at 0x%zX: frame size %u, layout %u", p, l.frame_size, plain));
            l.traj_first = by_hier == 1;
        }
        if (st_.traj_disagree) throw Error(strf("part at 0x%zX: trajectory bone disagrees with the hierarchy", p));
        size_t coef_end = p + 32;
        if (l.channel) {
            words(p + 32, l.bones, "channel coefficients");
            coef_end += 4 * size_t(l.bones);
        }
        if (l.sqt_offset < coef_end - p) throw Error(strf("part at 0x%zX: SQT data overlaps its header", p));
        size_t f = p + l.sqt_offset;
        in_rec(f, size_t(frames) * l.frame_size, "SQT frames");
        for (uint32_t fr = 0; fr < frames; ++fr) {
            const size_t start = f;
            for (uint32_t i = 0; i < l.bones; ++i) {
                if (l.bit(0, i)) { s_.sw(f, 4, 3); f += 12; }
                if (l.bit(1, i)) {
                    if (l.comp_q) { s_.sw(f, 4, 1); f += 4; }
                    else { s_.sw(f, 4, 4); f += 16; }
                }
                if (l.bit(2, i)) {
                    if (l.comp_t && !(l.traj_first && i == 0)) { s_.sw(f, 2, 3); f += 6; }
                    else { s_.sw(f, 4, 3); f += 12; }
                }
            }
            if (f - start != l.frame_size) throw Error("frame size mismatch");
        }
        st_.frames += frames;
        if (parts_) parts_->push_back({p, frames, l});
    }

    void attributes(size_t a, uint32_t count) {
        for (uint32_t i = 0; i < count; ++i) {
            ++st_.attrs;
            in_rec(a, kHeader, "attribute");
            const uint32_t sz = s_.u32(a);
            const uint8_t type = s_.u8(a + 32);
            s_.sw(a, 4, 3);        // mSize mBeginTime mEndTime
            s_.sw(a + 12, 4, 5);   // FastString<30> mName
            s_.bytes(a + 32, 1);   // mAttributeType
            uint32_t value = 0;
            switch (type) {
            case 0: value = 4; break;        // AttributeReal (+ 3 padding words)
            case 1: value = 16; break;       // AttributeVec: Vector3 (4 floats)
            case 3: value = 24; break;       // AttributeContact: FastString<30> + float
            default: throw Error(strf("attribute type %u has no described value", type));
            }
            if (sz % 16 || sz < kHeader + value) throw Error(strf("attribute at 0x%zX: size %u", a, sz));
            words(a + kHeader, value / 4, "attribute value");
            in_rec(a, sz, "attribute");
            pad_fill(a, sz);
            a += sz;
        }
    }

    void animation(size_t d) {
        ++st_.clips;
        in_rec(d, 56, "animation");
        words(d, 8, "trajectory delta");             // Vector3 (x y z w), Quaternion
        const float nf = s_.f32(d + 36);
        const uint32_t ao = s_.u32(d + 44), bo = s_.u32(d + 48), bf = s_.u32(d + 52);
        words(d + 32, 6, "animation header");        // fps frames speed attrs* bpp* bitfield
        const uint32_t nparts = (bf >> 8) & 0x1F, nattr = bf & 0xFF, nbpp = (bf >> 13) & 0x1F;
        if (!(nf >= 0 && nf < 65536 && nf == std::floor(nf))) throw Error(strf("animation at 0x%zX: %g frames", d, nf));
        words(d + 56, nparts, "part offsets");
        if (nattr) attributes(d + ao, nattr);
        if (nbpp) {
            words(d + bo, nbpp, "blend pose part offsets");
            for (uint32_t i = 0; i < nbpp; ++i) {
                ++st_.bpp;
                const size_t b = d + s_.u32(d + bo + 4 * i);
                words(b, 12, "blend pose part names");
                words(b + 48, 1, "blend pose key count");
                const uint32_t nk = s_.u32(b + 48);
                in_rec(b + 52, 4 * size_t(nk), "pose keys");
                s_.sw(b + 52, 2, 2 * size_t(nk));    // PoseKey {s16 time, u16 frame}
                st_.keys += nk;
            }
        }
        for (uint32_t i = 0; i < nparts; ++i) part(d + (s_.u32(d + 56 + 4 * i) & 0xFFFFFF), uint32_t(nf));
    }

    void pose(size_t d) {
        ++st_.poses;
        in_rec(d, 4, "pose");
        const uint32_t n = s_.u32(d);
        words(d, 1 + size_t(n), "pose");
        for (uint32_t i = 0; i < n; ++i) part(d + (s_.u32(d + 4 + 4 * i) & 0xFFFFFF), 1);
    }

    void physics(size_t d) {
        in_rec(d, 16, "physics");
        const uint32_t nb = s_.u32(d);
        words(d, 4, "physics header");
        words(d + 16, 28 * size_t(nb), "physics bones");   // PhysicsParamBoneData_: 112 bytes of floats + FastString<30>
    }

    // Every 32-bit word of [off, off+len) not claimed yet (blend space volumes: NMatrix,
    // NVector normals, float heights, u32 animation indexes: all 32-bit).
    void rest_words(size_t off, size_t len, const char* what) {
        in_rec(off, len, what);
        if (len % 4) throw Error(strf("%s at 0x%zX: %zu bytes, not whole words", what, off, len));
        for (size_t i = off; i < off + len; i += 4)
            if (!s_.claimed(i)) s_.sw(i, 4);
    }

    void blendspace(size_t d) {
        in_rec(d, 20, "blend space");
        const uint32_t na = s_.u32(d), no = s_.u32(d + 4), ns = s_.u32(d + 8), so = s_.u32(d + 12);
        words(d, 5, "blend space header");
        words(d + no, 6 * size_t(na), "blend space animation names");
        size_t set = d + so;
        for (uint32_t i = 0; i < ns; ++i) {
            in_rec(set, 44, "volume set");
            const uint32_t ssz = s_.u32(set), nd = s_.u32(set + 28), dno = s_.u32(set + 32), nv = s_.u32(set + 36), vo = s_.u32(set + 40);
            words(set, 11, "volume set header");
            words(set + dno, 5 * size_t(nd), "dimension names");
            size_t v = set + vo;
            for (uint32_t k = 0; k < nv; ++k) {
                in_rec(v, 20, "volume");
                const uint32_t vsz = s_.u32(v), ai = s_.u32(v + 4), he = s_.u32(v + 8), no2 = s_.u32(v + 12), mn = s_.u32(v + 16);
                if (ai > vsz || he > vsz || no2 > vsz || 20 + 4 * size_t(mn) * mn > vsz) throw Error(strf("volume at 0x%zX: offsets outside", v));
                words(v, 5 + size_t(mn) * mn, "volume");
                rest_words(v, vsz, "volume");
                v += vsz;
            }
            if (ssz < 44) throw Error("volume set size");
            set += ssz;
        }
    }

    void phaseblend(size_t d) {
        in_rec(d, 36, "phase blend");
        const uint32_t na = s_.u32(d), ao = s_.u32(d + 4), nc = s_.u32(d + 8);
        words(d, 4, "phase blend header");
        words(d + 16, 5, "blend attribute name");
        words(d + 36, 6 * size_t(nc), "children");
        if (na) attributes(d + ao, na);
    }

    void switchnode(size_t d) {
        in_rec(d, 36, "switch node");
        const uint32_t co = s_.u32(d + 20), vo = s_.u32(d + 24), nc = s_.u32(d + 28);
        words(d, 9, "switch node header");
        words(d + co, 6 * size_t(nc), "children");
        words(d + vo, 5 * size_t(nc), "values");
    }

    FlatSwap& s_;
    WalkStats dummy_;
    WalkStats& st_;
    std::vector<PartRef>* parts_;
    bool have_hier_ = false;
    std::vector<uint32_t> hier_offsets_;
    size_t rec_ = 0, rec_end_ = 0;
};

// ------------------------------------------------------------------ verifier decoder
//
// Decodes every frame of every walked part the way Scalar_ExtractPackedN reads it (scale,
// QuatDecompress / float rotation, translation floats or s16 * 1/8191), from a buffer in either
// byte order, into a flat list of floats [s3 q4 t3] per animated bone channel set.

float f_of(uint32_t v) {
    float f;
    memcpy(&f, &v, 4);
    return f;
}

struct Decoded {
    std::vector<float> v;
    double max_qerr = 0, max_t = 0, max_traj_t = 0, max_s = 0;
    uint64_t nonfinite = 0, quats = 0;
    uint64_t trans = 0, far = 0;      // bone translations, those beyond 100 m
    uint64_t steps = 0, flips = 0;    // consecutive-frame rotation pairs, jumps (> 90 deg, new axis)
};

void quat_decompress(uint32_t q, float out[4]) {
    // QuatDecompress (shared/quatcompress.h:473), with the C library sin / cos
    const uint32_t yaw = (q >> 21) & 0x7FF, pitch = (q >> 11) & 0x3FF, len = q & 0x7FF;
    const float length = float(len) * (1.0f / 2047.0f);
    const float a = float(yaw) * (6.2831855f / 2047.0f) - 3.1415927f;
    const float b = float(pitch) * (3.1415927f / 1023.0f) - 1.5707964f;
    const float cp = std::cos(b);
    out[0] = std::cos(a) * length * cp;
    out[1] = std::sin(a) * length * cp;
    out[2] = std::sin(b) * length;
    out[3] = std::sqrt(1.0f - length * length);
}

Decoded decode_parts(const uint8_t* buf, size_t n, Endian e, const std::vector<PartRef>& parts) {
    Decoded d;
    auto r32 = [&](size_t o) { if (o + 4 > n) throw Error("decode past end"); return e.r32(buf + o); };
    auto r16 = [&](size_t o) { if (o + 2 > n) throw Error("decode past end"); return e.r16(buf + o); };
    for (const PartRef& p : parts) {
        const PartLayout& l = p.lay;
        size_t f = p.off + l.sqt_offset;
        std::vector<float> prev(4 * size_t(l.bones), 0.0f);
        for (uint32_t fr = 0; fr < p.frames; ++fr)
            for (uint32_t i = 0; i < l.bones; ++i) {
                float s[3] = {1, 1, 1}, q[4] = {0, 0, 0, 1}, t[3] = {0, 0, 0};
                if (l.bit(0, i)) { for (int k = 0; k < 3; ++k) s[k] = f_of(r32(f + 4 * k)); f += 12; }
                if (l.bit(1, i)) {
                    if (l.comp_q) { quat_decompress(r32(f), q); f += 4; }
                    else { for (int k = 0; k < 4; ++k) q[k] = f_of(r32(f + 4 * k)); f += 16; }
                    ++d.quats;
                    if (fr) {
                        // q and -q are one rotation: the angle between them is 2 acos |dot|
                        const float* pq = &prev[4 * size_t(i)];
                        const double dot = std::fabs(double(pq[0]) * q[0] + double(pq[1]) * q[1] + double(pq[2]) * q[2] + double(pq[3]) * q[3]);
                        // a spinning bone (wheels) turns fast about one axis: not a jump
                        const double la = std::sqrt(double(pq[0]) * pq[0] + double(pq[1]) * pq[1] + double(pq[2]) * pq[2]);
                        const double lb = std::sqrt(double(q[0]) * q[0] + double(q[1]) * q[1] + double(q[2]) * q[2]);
                        const double axis = std::fabs(double(pq[0]) * q[0] + double(pq[1]) * q[1] + double(pq[2]) * q[2]) / std::max(la * lb, 1e-9);
                        ++d.steps;
                        if (dot < 0.7071 && axis <= 0.95) ++d.flips;
                    }
                    memcpy(&prev[4 * size_t(i)], q, sizeof q);
                    d.max_qerr = std::max(d.max_qerr, std::fabs(std::sqrt(double(q[0]) * q[0] + double(q[1]) * q[1] + double(q[2]) * q[2] + double(q[3]) * q[3]) - 1.0));
                }
                const bool traj = l.traj_first && i == 0;
                if (l.bit(2, i)) {
                    if (l.comp_t && !traj) {
                        for (int k = 0; k < 3; ++k) t[k] = float(int16_t(r16(f + 2 * k))) * (1.0f / 8191.0f);
                        f += 6;
                    } else {
                        for (int k = 0; k < 3; ++k) t[k] = f_of(r32(f + 4 * k));
                        f += 12;
                    }
                }
                for (float x : s) d.v.push_back(x);
                for (float x : q) d.v.push_back(x);
                for (float x : t) d.v.push_back(x);
                for (float x : s) d.max_s = std::max(d.max_s, double(std::fabs(x)));
                const double tl = std::sqrt(double(t[0]) * t[0] + double(t[1]) * t[1] + double(t[2]) * t[2]);
                if (traj) d.max_traj_t = std::max(d.max_traj_t, tl);
                else {
                    d.max_t = std::max(d.max_t, tl);
                    ++d.trans;
                    if (!(tl <= 100.0)) ++d.far;
                }
            }
    }
    for (float x : d.v)
        if (!std::isfinite(x)) ++d.nonfinite;
    return d;
}

// ------------------------------------------------------------------ registration

bool match_abin(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t) {
    return ext == ".abin";
}

FileConvResult convert_abin(const FileConvInput& in) {
    try {
        WalkStats st;
        std::vector<uint8_t> out = flat_convert(*in.data, [&](FlatSwap& s) { AbinWalker(s, &st, nullptr).run(); }, "abin");
        return fmt_converted(std::move(out), strf("%llu records, %llu clips, %llu poses, %llu parts, %llu frames",
                                                  (unsigned long long)st.records, (unsigned long long)st.clips,
                                                  (unsigned long long)st.poses, (unsigned long long)st.parts,
                                                  (unsigned long long)st.frames));
    } catch (const std::exception& e) {
        return fmt_pending(std::string("abin: ") + e.what());
    }
}

// Round trip, then the frames decoded from the big-endian input and the little-endian output
// must be bit-identical, finite, with unit quaternions (|q| - 1 < 1e-3; QuatCompress words decode
// to unit length by construction, float rotations are the tool's) and bounded translations.
std::string verify_abin(const FileConvInput& in, const FileConvResult& r) {
    std::string rt = flat_roundtrip(*in.data, r.out, [](FlatSwap& s) { AbinWalker(s, nullptr, nullptr).run(); }, "abin");
    if (!rt.empty()) return rt;
    std::vector<PartRef> pb, pl;
    {
        FlatSwap s(*in.data, kBig);
        AbinWalker(s, nullptr, &pb).run();
    }
    {
        FlatSwap s(r.out, kLittle);
        AbinWalker(s, nullptr, &pl).run();
    }
    if (pb.size() != pl.size()) return "part lists differ";
    const Decoded db = decode_parts(in.data->data(), in.data->size(), kBig, pb);
    const Decoded dl = decode_parts(r.out.data(), r.out.size(), kLittle, pl);
    if (db.v.size() != dl.v.size() || memcmp(db.v.data(), dl.v.data(), db.v.size() * sizeof(float)) != 0)
        return "decoded frames differ between the big-endian input and the little-endian output";
    if (dl.nonfinite) return strf("%llu non-finite decoded values", (unsigned long long)dl.nonfinite);
    if (dl.max_qerr > 1e-3) return strf("rotation off unit length by %g", dl.max_qerr);
    // bones: character rigs are ~1 m, NIS camera / prop rigs reach ~40 m from their root;
    // trajectories of NIS scenes are world positions (the city spans a few km)
    // three NIS scenes hold one or two authoring glitch frames (every part of the skater at
    // 50-1800 m in the same frame, the frames around it normal): count, do not take the max
    if (dl.far * 100 > dl.trans) return strf("%llu of %llu bone translations beyond 100 m (max %g)", (unsigned long long)dl.far,
                                             (unsigned long long)dl.trans, dl.max_t);
    if (dl.max_traj_t > 5000.0) return strf("trajectory translation %g m", dl.max_traj_t);
    // shipped data: 0.017 % of the steps jump (camera cuts of NIS scenes), at most 3.8 % in a file
    // (80 steps); a misread stream jumps on about every step
    if (dl.flips * 10 > dl.steps + 50) return strf("%llu of %llu frame steps jump by more than 90 degrees about a new axis",
                                                       (unsigned long long)dl.flips, (unsigned long long)dl.steps);
    if (dl.max_s > 100.0) return strf("scale %g", dl.max_s);
    return "";
}

} // namespace

void register_fmt_abin() {
    FileFormat f;
    f.name = "abin";
    f.reason = "animation database (.abin): DataHeaderSt records, packed SQT frames";
    f.source = "sk8/code/anim/DataBase.cpp:91, shared/animformats.h, shared/animationpart.h, animcmd/extractpacked.cpp:737 (abin v1)";
    f.match = match_abin;
    f.convert = convert_abin;
    f.verify = verify_abin;
    register_file_format(f);
}

} // namespace sk8
