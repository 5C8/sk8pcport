// mods/offboard/convert/audio_offboard.cpp - OffBoard part "audio" (order 40): data/audio/offboard.big.
//
// C++ port of mods/offboard/tools/data/audio_offboard.py `all` as build_overlay.py runs it (its docstring explains
// the formats and the plan; README_audio.md has the boundaries). The Python stays the reference:
//   build  splice requests (accessor keys table + retail vault values) -> Skate 1-format splice bank
//          sk83_offboard.bnk (SPLC v3 splices expanded into variants, samples copied), the minimal Csis interface
//          SK83_AEMS_OffBoard.csi, the shipped AEMS bank fstep_skateshoe1_sm.abk -> Xbox offboard.big (BIG4 like
//          Skate 1's pedestrian.big, SkateToolkit big.write_big without a base archive)
//   test   the Python ran Skate1PC's sk8convert `convert` over a scratch tree holding audio/offboard.big: here the
//          same library call (sk8::convert_data_tree) on ctx.scratch/audio/tree -> the PC offboard.big.
// sk83_offboard_splices.h (the remap table compiled into the game) is written to ctx.scratch/audio/ and checked
// against the checked-in mods/offboard/src/audio/sk83_offboard_splices.h, compiled in here.
#include "offboard/convert/offboard_convert.h"
#include "sk8mods/convert/s3vault.h"

#include "sk8conv/big.h"
#include "sk8conv/endian.h"
#include "sk8conv/io.h"
#include "sk8conv/tree.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <tuple>

namespace offboard_conv {
namespace checked_in {
#include "offboard/src/audio/sk83_offboard_splices.h"
}

namespace {

using sk8::Error;
using sk8::strf;

// tables/attrib_names_used.txt, tables/audio_accessor_keys.tsv (audio.cmake)
const char kAttribNames[] =
#include "offboard_audio_attrib_names.inc"
    ;
const char kAccessorKeys[] =
#include "offboard_audio_accessor_keys.inc"
    ;

constexpr int kSk83FoleySystemCrc = 23624;
const char* const kFootstepClass = "playercharacter_footstep";
constexpr int kFootstepClassCrc = 19758;
constexpr int kNewSpliceType = 27;
const std::map<int, const char*> kSk83Banks = {{0, "Skate_Collisions.bnk"}, {1, "Skate_Metal.bnk"}, {7, "sk8_foley.bnk"}};
const std::map<std::string, int> kBankByIdent = {{"Skate_Collisions", 0}, {"Skate_Metal", 1}, {"sk82_cloth_foley", 7}};

// ------------------------------------------------------------------ bytes

uint16_t be16(const std::vector<uint8_t>& d, size_t o) {
    if (o + 2 > d.size()) throw Error(strf("audio: read past end at 0x%zX", o));
    return uint16_t(d[o] << 8 | d[o + 1]);
}
uint32_t be32(const std::vector<uint8_t>& d, size_t o) {
    if (o + 4 > d.size()) throw Error(strf("audio: read past end at 0x%zX", o));
    return uint32_t(d[o]) << 24 | uint32_t(d[o + 1]) << 16 | uint32_t(d[o + 2]) << 8 | d[o + 3];
}
int32_t bei32(const std::vector<uint8_t>& d, size_t o) { return int32_t(be32(d, o)); }
uint8_t byte_at(const std::vector<uint8_t>& d, size_t o) {
    if (o >= d.size()) throw Error(strf("audio: read past end at 0x%zX", o));
    return d[o];
}
double bef(const std::vector<uint8_t>& d, size_t o) {   // struct ">f" -> Python float (exact widening)
    const uint32_t u = be32(d, o);
    float f;
    memcpy(&f, &u, 4);
    return double(f);
}
std::string cstr(const std::vector<uint8_t>& d, size_t o) {   // d[o:d.index(b"\0", o)]
    size_t e = o;
    while (e < d.size() && d[e]) ++e;
    if (e >= d.size()) throw Error("audio: unterminated string");
    return std::string(d.begin() + o, d.begin() + e);
}
void put16(std::vector<uint8_t>& o, uint32_t v) {
    o.push_back(uint8_t(v >> 8));
    o.push_back(uint8_t(v));
}
void put32(std::vector<uint8_t>& o, uint32_t v) {
    put16(o, v >> 16);
    put16(o, v & 0xFFFF);
}

// Python: max(lo, min(hi, int(round(x)))) (round = half to even; NaN / inf raise there)
int clamp_round(double x, int lo, int hi) {
    if (!std::isfinite(x)) throw Error("audio: value is not finite");
    const double r = std::nearbyint(x);
    return r < lo ? lo : r > hi ? hi : int(r);
}
int u16v(double x) { return clamp_round(x, 0, 0xFFFF); }
int s16v(double x) { return clamp_round(x, -0x8000, 0x7FFF); }

// Python text-mode lines (universal newlines)
std::vector<std::string> lines_of(const char* text) {
    std::vector<std::string> out;
    std::string cur;
    for (const char* p = text; *p; ++p) {
        if (*p == '\r' || *p == '\n') {
            out.push_back(cur);
            cur.clear();
            if (*p == '\r' && p[1] == '\n') ++p;
        } else {
            cur += *p;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
std::string strip(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && isspace((unsigned char)s[b])) ++b;
    while (e > b && isspace((unsigned char)s[e - 1])) --e;
    return s.substr(b, e - b);
}

bool ends_with_ci(const std::string& s, const char* tail) {
    const size_t n = strlen(tail);
    if (s.size() < n) return false;
    for (size_t i = 0; i < n; ++i)
        if (tolower((unsigned char)s[s.size() - n + i]) != tail[i]) return false;
    return true;
}

// ------------------------------------------------------------------ readers (audio_offboard.py)

// csi(): Csis interface file header + class names / CRCs
struct Csi {
    int crc = 0;
    std::vector<std::pair<std::string, int>> classes;
};
Csi parse_csi(const std::vector<uint8_t>& d) {
    if (d.size() < 40 || memcmp(d.data(), "MOIR", 4)) throw Error("audio: SK8_AEMS_Foley.csi: no MOIR");
    const int nf = be16(d, 10), nc = be16(d, 12), ng = be16(d, 14);
    (void)ng;
    Csi c;
    c.crc = be16(d, 16);
    size_t p = 40;
    for (int i = 0; i < nf + nc; ++i) {
        const uint32_t no = be32(d, p + 4);
        const int crc = be16(d, p + 8);
        if (i >= nf) c.classes.push_back({cstr(d, no), crc});
        p += 12;
    }
    return c;
}

struct Ref {   // the SPLC v3 sample ref fields the build uses
    int sample_index = 0;
    double volume = 0, pitch = 0, az = 0, offset = 0, duration = 0, fade_in = 0, fade_out = 0, rnd_vol = 0, rnd_pitch = 0;
    int priority = 0, roll_off_type = 0;
};
struct Splice {
    uint32_t name_hash = 0;
    double volume = 0, pitch = 0, rnd_pitch = 0, rnd_vol = 0;
    std::vector<std::vector<Ref>> clusters;   // sample clusters -> refs
};
struct Toc {
    int32_t data = 0, seek = 0;
};
struct Splc3 {
    std::vector<Splice> splices;
    std::vector<std::vector<int>> clusters;   // splice clusters -> member splice indices
    std::vector<Toc> toc;
    size_t base = 0;
    const std::vector<uint8_t>* d = nullptr;
};

// splc3(): SPLC version 3 bank
Splc3 parse_splc3(const std::vector<uint8_t>& d, const std::string& what) {
    if (d.size() < 60 || memcmp(d.data(), "SPLC", 4) || bei32(d, 4) != 3) throw Error("audio: " + what + ": not SPLC v3");
    const int32_t meta = bei32(d, 8), ns = bei32(d, 12), nc = bei32(d, 16), nl = bei32(d, 20), nsamp = bei32(d, 24);
    if (meta < 0 || ns < 0 || nc < 0 || nl < 0 || nsamp < 0) throw Error("audio: " + what + ": bad counts");
    Splc3 b;
    b.d = &d;
    size_t cur = 60 + 36 * size_t(ns) + 72 * size_t(nc) + 24 * size_t(nl);
    for (int32_t i = 0; i < ns; ++i) {
        const size_t at = 60 + 36 * size_t(i);
        Splice s;
        s.name_hash = be32(d, at);
        s.volume = bef(d, at + 8);
        s.pitch = bef(d, at + 12);
        s.rnd_pitch = bef(d, at + 16);
        s.rnd_vol = bef(d, at + 20);
        const int ncl = byte_at(d, at + 7);
        for (int c = 0; c < ncl; ++c) {
            const int nref = byte_at(d, cur + 8);
            std::vector<Ref> refs;
            for (int k = 0; k < nref; ++k) {
                const size_t r0 = cur + 12 + 72 * size_t(k);
                Ref r;
                r.sample_index = be16(d, r0);
                r.volume = bef(d, r0 + 4);
                r.pitch = bef(d, r0 + 8);
                r.az = bef(d, r0 + 16);
                r.offset = bef(d, r0 + 20);
                r.duration = bef(d, r0 + 28);
                r.fade_in = bef(d, r0 + 32);
                r.fade_out = bef(d, r0 + 36);
                r.rnd_vol = bef(d, r0 + 44);
                r.rnd_pitch = bef(d, r0 + 48);
                r.priority = byte_at(d, r0 + 60);
                r.roll_off_type = byte_at(d, r0 + 61);
                byte_at(d, r0 + 68);   // the record must be there (Python reads lfe_only)
                refs.push_back(r);
            }
            cur += 12 + 72 * size_t(nref);
            s.clusters.push_back(std::move(refs));
        }
        b.splices.push_back(std::move(s));
    }
    for (int32_t i = 0; i < nc; ++i) {
        const size_t at = 60 + 36 * size_t(ns) + 72 * size_t(i);
        const int cnt = std::min<int>(byte_at(d, at + 0x44), 32);
        std::vector<int> m;
        for (int k = 0; k < cnt; ++k) m.push_back(be16(d, at + 4 + 2 * size_t(k)));
        b.clusters.push_back(std::move(m));
    }
    size_t toc = 60 + size_t(meta);
    toc += (4 - toc % 4) % 4;
    for (int32_t i = 0; i < nsamp; ++i) b.toc.push_back({bei32(d, toc + 12 * size_t(i)), bei32(d, toc + 12 * size_t(i) + 4)});
    b.base = toc + 12 * size_t(nsamp);
    b.base += (4 - b.base % 4) % 4;
    if (b.base > d.size()) throw Error("audio: " + what + ": sample data past the end");
    return b;
}

// splc3_sample(): sample i from its data offset up to the next sample data / seek table start
std::vector<uint8_t> splc3_sample(const Splc3& b, int i) {
    const std::vector<uint8_t>& d = *b.d;
    if (i < 0 || size_t(i) >= b.toc.size()) throw Error(strf("audio: sample index %d out of range", i));
    std::set<int64_t> starts;
    for (const Toc& t : b.toc) {
        starts.insert(t.data);
        if (t.seek > 0) starts.insert(t.seek);
    }
    starts.insert(int64_t(d.size()) - int64_t(b.base));
    const int64_t s = b.toc[size_t(i)].data;
    auto it = starts.upper_bound(s);
    if (it == starts.end() || s < 0) throw Error("audio: sample past the end of its bank");
    const int64_t e = std::min<int64_t>(*it, int64_t(d.size()) - int64_t(b.base));   // Python slices clamp
    return std::vector<uint8_t>(d.begin() + b.base + size_t(s), d.begin() + b.base + size_t(std::max(e, s)));
}

// ------------------------------------------------------------------ what the OffBoard code asks for

struct Request {
    int type = 0, index = 0;
};

std::string basename_of(const std::string& n) {
    const size_t p = n.find_last_of("/\\");
    return p == std::string::npos ? n : n.substr(p + 1);
}

// resolve_value's pointer test for 4-byte fields (_has_pointer via _value_location)
bool has_pointer(const s3vault::Database& db, uint64_t cid, uint64_t kid, const s3vault::Field& f) {
    for (uint64_t cur = kid; cur;) {
        const s3vault::CollectionHeader h = db.collection_header(cid, cur);
        if (const s3vault::EntryRef* e = h.entry(f.key)) {
            const s3vault::Pointer* p = h.v->pointer(0, e->slot);
            return p && p->kind == 3;
        }
        cur = h.parent;
    }
    if (f.flags & 0x2) {
        const s3vault::CollectionHeader h = db.collection_header(cid, kid);
        int buf;
        uint32_t to;
        if (h.v->ptr(h.off + 40, &buf, &to)) {
            const s3vault::Pointer* p = h.v->pointer(buf, to + f.offset);
            return p && p->kind == 3;
        }
    }
    return false;
}

uint64_t be_int(const std::vector<uint8_t>& b) {   // int(raw.hex(), 16)
    if (b.empty() || b.size() > 8) throw Error("audio: splice index value of unexpected size");
    uint64_t v = 0;
    for (uint8_t c : b) v = v << 8 | c;
    return v;
}

std::vector<Request> splice_requests(const s3vault::Database& db) {
    // accessor_keys()
    std::map<std::string, uint64_t> keys;
    for (const std::string& line : lines_of(kAccessorKeys)) {
        if (line.empty() || line[0] == '#' || strip(line).empty()) continue;
        const size_t t1 = line.find('\t');
        if (t1 == std::string::npos) throw Error("audio: bad accessor key line: " + line);
        const size_t t2 = line.find('\t', t1 + 1);
        keys[line.substr(0, t1)] = std::stoull(line.substr(t1 + 1, t2 == std::string::npos ? std::string::npos : t2 - t1 - 1), nullptr, 16);
    }
    // vault_rows_db(): {field key: (type, raw)} of the inline values of one row (last field of a key wins)
    auto rows = [&](const char* cls, const char* row) {
        const uint64_t cid = s3vault::hash(cls), kid = s3vault::hash(row);
        std::map<uint64_t, std::pair<std::string, std::vector<uint8_t>>> out;
        for (const s3vault::Field& f : db.fields(cid)) {
            const s3vault::RawValue r = db.raw_value(cid, kid, f);
            if (!r.found || !r.has_bytes || r.source != s3vault::RawValue::kInline) continue;
            out[f.key] = {f.type, r.bytes};
        }
        return out;
    };
    const auto gen = rows("aud_general", "footstep"), clo = rows("aud_clothing", "default"), spl = rows("aud_splicer", "water");
    std::vector<Request> req;
    auto add = [&](const std::string& name, const std::map<uint64_t, std::pair<std::string, std::vector<uint8_t>>>& vals) {
        auto it = vals.find(keys.at(name));
        if (it == vals.end()) throw Error("audio: no inline vault value for " + name);
        auto b = kBankByIdent.find(it->second.first);
        if (b == kBankByIdent.end()) throw Error("audio: " + name + ": unknown splice bank type " + it->second.first);
        req.push_back({b->second, int(be_int(it->second.second))});
    };
    auto starts = [](const std::string& s, const char* p) { return s.compare(0, strlen(p), p) == 0; };
    for (const auto& kv : keys) {
        const std::string& n = kv.first;
        if (starts(n, "Cloth_Step") || starts(n, "Rattle_Step") || starts(n, "Push_") || starts(n, "PushWood_") || starts(n, "Step_"))
            add(n, gen);
        else if (starts(n, "Jump_") || starts(n, "Hippy_"))
            add(n, clo);
        else if (n == "Water_Splash_Splice" || n == "Water_Splash_Long_Splice")
            add(n, spl);
    }
    // walk collisions: aud_material rows with Add_In_Walk (vault.dump_class + resolve_value)
    const uint64_t cid = s3vault::hash("aud_material");
    const std::vector<s3vault::Field> fields = db.fields(cid);
    auto field_named = [&](const char* name) -> const s3vault::Field* {   // dict by name: the last one wins
        const s3vault::Field* r = nullptr;
        for (const s3vault::Field& f : fields)
            if (f.name == name) r = &f;
        return r;
    };
    const s3vault::Field* aiw_f = field_named("Add_In_Walk");
    static const std::pair<const char*, int> kWalk[] = {{"Soft_L1", 0},       {"Soft_L3", 0},       {"Medium_L3", 0},
                                                        {"Metal_Soft_L1", 1}, {"Metal_Soft_L3", 1}, {"Metal_Medium_L3", 1}};
    for (uint64_t kid : db.class_collections(cid)) {
        if (!aiw_f) break;
        const s3vault::RawValue a = db.raw_value(cid, kid, *aiw_f);
        if (!a.found || !a.has_bytes) continue;   // missing / None
        if (!ends_with_ci(aiw_f->type, "bool"))
            throw Error("audio: aud_material Add_In_Walk is not a Bool");
        if (a.bytes.empty()) throw Error("audio: aud_material Add_In_Walk has no bytes");
        if (!a.bytes[0]) continue;
        for (const auto& w : kWalk) {
            const s3vault::Field* f = field_named(w.first);
            if (!f) continue;
            const s3vault::RawValue v = db.raw_value(cid, kid, *f);
            if (!v.found) continue;
            if (f->size == 4 && has_pointer(db, cid, kid, *f))
                throw Error(std::string("audio: aud_material ") + w.first + " holds a pointer");
            if (!v.has_bytes) continue;
            req.push_back({w.second, int(be_int(v.bytes))});
        }
    }
    return req;
}

// ------------------------------------------------------------------ v3 -> Skate 1 splices

struct Built {
    std::vector<uint8_t> bnk;
    std::map<std::pair<int, int>, std::pair<int, int>> table;   // (type, index) -> (first, count)
    int sk1_splices = 0;
};

Built build_splice_bank(const std::map<int, Splc3>& banks, const std::vector<Request>& requests) {
    std::set<std::pair<int, int>> order;
    for (const Request& r : requests) order.insert({r.type, r.index});
    std::vector<std::vector<uint8_t>> splices, refs, samples;
    std::map<std::pair<int, int>, int> sample_ix;
    Built out;
    for (const auto& ti : order) {
        const Splc3& b = banks.at(ti.first);
        const int i = ti.second;
        // expand()
        const int n = int(b.splices.size());
        std::vector<int> members;
        if (i < n) members = {i};
        else if (i - n < int(b.clusters.size())) members = b.clusters[size_t(i - n)];
        else members = {n - 1};
        const int first = int(splices.size());
        for (int m : members) {
            if (m < 0 || m >= n) throw Error(strf("audio: splice %d out of range", m));
            const Splice& s = b.splices[size_t(m)];
            size_t nv = 1;
            if (!s.clusters.empty()) {
                nv = 0;
                for (const auto& c : s.clusters) nv = std::max(nv, c.size());
            }
            for (size_t v = 0; v < nv; ++v) {
                std::vector<uint8_t> enc;
                int nrefs = 0;
                for (const auto& c : s.clusters) {
                    if (c.empty()) continue;
                    const Ref& r = c[v % c.size()];
                    const std::pair<int, int> key{ti.first, r.sample_index};
                    auto it = sample_ix.find(key);
                    if (it == sample_ix.end()) {
                        it = sample_ix.emplace(key, int(samples.size())).first;
                        samples.push_back(splc3_sample(b, r.sample_index));
                    }
                    // sk1_ref(): SPLICE_SampleRef
                    const int sample = it->second;
                    if (sample > 0xFFFF) throw Error("audio: too many samples");
                    const int az = r.az == -127.0 ? -127 : std::max(-99, std::min(99, clamp_round(r.az * 99.0 / 180.0, INT32_MIN / 2, INT32_MAX / 2)));
                    put16(enc, uint32_t(sample));
                    enc.push_back(uint8_t(kNewSpliceType));
                    enc.push_back(0);
                    put16(enc, uint32_t(u16v(r.volume * 32768.0)));
                    put16(enc, uint32_t(u16v(r.pitch * 4096.0)));
                    put16(enc, uint32_t(u16v(r.offset * 1000.0)));
                    enc.push_back(uint8_t(int8_t(az)));
                    enc.push_back(0);
                    put16(enc, uint32_t(u16v(r.duration * 1000.0)));
                    put16(enc, uint32_t(u16v(r.fade_in * 1000.0)));
                    put16(enc, uint32_t(u16v(r.fade_out * 1000.0)));
                    put16(enc, uint32_t(u16v(r.rnd_vol * 32767.0)));
                    put16(enc, uint32_t(uint16_t(int16_t(s16v(r.rnd_pitch * 4096.0)))));
                    enc.push_back(uint8_t(r.priority));
                    enc.push_back(uint8_t(r.roll_off_type));
                    ++nrefs;
                }
                if (nrefs > 0xFF) throw Error("audio: too many refs in a splice");
                // sk1_splice(): SPLICE_Data (SpliceIndex set to the position below)
                std::vector<uint8_t> sd;
                put32(sd, s.name_hash);
                put16(sd, 0);
                sd.push_back(uint8_t(kNewSpliceType));
                sd.push_back(uint8_t(nrefs));
                put16(sd, uint32_t(u16v(s.volume * 32768.0)));
                put16(sd, uint32_t(u16v(s.pitch * 4096.0)));
                put16(sd, uint32_t(uint16_t(int16_t(s16v(s.rnd_pitch * 4096.0)))));
                put16(sd, uint32_t(u16v(s.rnd_vol * 32767.0)));
                put32(sd, 0);
                splices.push_back(std::move(sd));
                refs.push_back(std::move(enc));
            }
        }
        out.table[ti] = {first, int(splices.size()) - first};
    }
    std::vector<uint8_t> body;
    for (size_t k = 0; k < splices.size(); ++k) {
        if (k > 0xFFFF) throw Error("audio: too many splices");
        splices[k][4] = uint8_t(k >> 8);
        splices[k][5] = uint8_t(k);
        body.insert(body.end(), splices[k].begin(), splices[k].end());
    }
    for (const auto& r : refs) body.insert(body.end(), r.begin(), r.end());
    std::vector<uint32_t> toc;
    std::vector<uint8_t> data;
    for (const auto& smp : samples) {
        toc.push_back(uint32_t(data.size()));
        data.insert(data.end(), smp.begin(), smp.end());
        data.resize(data.size() + (4 - data.size() % 4) % 4, 0);
    }
    std::vector<uint8_t>& o = out.bnk;
    put32(o, uint32_t(body.size()));
    put32(o, uint32_t(splices.size()));
    o.insert(o.end(), body.begin(), body.end());
    put32(o, uint32_t(samples.size()));
    for (uint32_t t : toc) put32(o, t);
    o.insert(o.end(), data.begin(), data.end());
    out.sk1_splices = int(splices.size());
    return out;
}

// minimal_csi(): sk83's SK8_AEMS_Foley header with only the playercharacter_footstep class
std::vector<uint8_t> minimal_csi(const std::vector<uint8_t>& src) {
    const Csi c = parse_csi(src);
    const bool has = std::find(c.classes.begin(), c.classes.end(), std::make_pair(std::string(kFootstepClass), kFootstepClassCrc)) != c.classes.end();
    if (c.crc != kSk83FoleySystemCrc || !has) throw Error("audio: SK8_AEMS_Foley.csi is not the expected interface (system CRC / footstep class)");
    std::vector<uint8_t> out(src.begin(), src.begin() + 40);
    const uint8_t counts[6] = {0, 0, 0, 1, 0, 0};
    memcpy(&out[10], counts, 6);
    put32(out, 0);    // clients
    put32(out, 52);   // name offset
    put16(out, kFootstepClassCrc);
    put16(out, 0);    // key
    for (const char* p = kFootstepClass; *p; ++p) out.push_back(uint8_t(*p));
    out.push_back(0);
    out.resize(out.size() + (4 - out.size() % 4) % 4, 0);
    return out;
}

// big.write_big(path, files, arc_type=<pedestrian.big's>, sep, compress=False, write_bh=False, keep_order=True), no
// base archive: names in the given order, data aligned to 64, default "L282" trailer (flag 0: nothing packed)
std::vector<uint8_t> write_big_new(const char* type, const std::vector<std::pair<std::string, std::vector<uint8_t>>>& files) {
    const uint32_t align = 64;
    auto al = [](size_t v, size_t a) { return (v + a - 1) & ~(a - 1); };
    size_t header_len = 16 + 8;
    for (const auto& f : files) header_len += 8 + f.first.size() + 1;
    const size_t data_start = al(header_len, align);
    std::vector<uint8_t> out(data_start, 0);
    std::vector<std::pair<uint32_t, uint32_t>> ents;
    for (const auto& f : files) {
        out.resize(al(out.size(), align), 0);
        ents.push_back({uint32_t(out.size()), uint32_t(f.second.size())});
        out.insert(out.end(), f.second.begin(), f.second.end());
    }
    std::vector<uint8_t> h(type, type + 4);
    const uint32_t arc = uint32_t(out.size());
    for (int k = 0; k < 4; ++k) h.push_back(uint8_t(arc >> (8 * k)));   // u32le archive size
    h.resize(16, 0);
    for (size_t i = 0; i < files.size(); ++i) {
        put32(h, ents[i].first);
        put32(h, ents[i].second);
        h.insert(h.end(), files[i].first.begin(), files[i].first.end());
        h.push_back(0);
    }
    const uint32_t n = uint32_t(files.size()), hs = uint32_t(h.size() + 8);
    const uint8_t w[8] = {uint8_t(n >> 24), uint8_t(n >> 16), uint8_t(n >> 8), uint8_t(n),
                          uint8_t(hs >> 24), uint8_t(hs >> 16), uint8_t(hs >> 8), uint8_t(hs)};
    memcpy(&h[8], w, 8);
    const uint8_t trailer[8] = {'L', '2', '8', '2', 0x15, 0x05, 0, 0};
    h.insert(h.end(), trailer, trailer + 8);
    if (h.size() > data_start) throw Error("audio: big header outgrew its space");
    memcpy(out.data(), h.data(), h.size());
    return out;
}

// test()'s read-back checks of the bank (sk1_splice_bank): sizes, sample refs, SNR codecs (v0 / EA-XMA)
void check_sk1_bank(const std::vector<uint8_t>& d) {
    const uint32_t size = be32(d, 0), n = be32(d, 4);
    uint64_t nref = 0;
    for (uint32_t i = 0; i < n; ++i) nref += byte_at(d, 8 + 20 * size_t(i) + 7);
    if (20ull * n + 24 * nref != size) throw Error("audio: sk83_offboard.bnk: sizeData does not match");
    const size_t sb = 8 + size_t(size);
    const uint32_t ns = be32(d, sb);
    const size_t data = sb + 4 + 4 * size_t(ns);
    for (uint32_t k = 0; k < ns; ++k) {
        const uint32_t w0 = be32(d, data + be32(d, sb + 4 + 4 * size_t(k)));
        if ((w0 >> 28) != 0 || ((w0 >> 24) & 0xF) != 3) throw Error("audio: sk83_offboard.bnk: a sample is not SNR v0 EA-XMA");
    }
    const size_t r0 = 8 + 20 * size_t(n);
    for (uint64_t k = 0; k < nref; ++k)
        if (be16(d, r0 + 24 * size_t(k)) >= ns) throw Error("audio: sk83_offboard.bnk: sample ref out of range");
}

bool run_audio(const Ctx& ctx, State& state, std::string* why) {
    const auto t0 = std::chrono::steady_clock::now();
    try {
        if (!ctx.skate3) throw Error("no Skate 3 copy");
        const sk8mods_conv::Skate3Copy& s3 = *ctx.skate3;
        // sk83_audio(): members of audio/audiofiles.big by base name (the last of a name wins)
        const std::string arc = "audio/audiofiles.big";
        std::map<std::string, std::string> by_base;
        for (const std::string& n : s3.member_names(arc)) by_base[basename_of(n)] = n;
        auto member = [&](const std::string& base) {
            auto it = by_base.find(base);
            if (it == by_base.end()) throw Error("audio: " + arc + " has no " + base);
            return s3.read_member(arc, it->second);
        };
        // the vault: table names + db.big (vault_retail.table_names, vault.load_skate3)
        s3vault::Names names;
        for (const std::string& l : lines_of(kAttribNames)) {
            const std::string s = strip(l);
            if (!s.empty() && s[0] != '#') names.add(s);
        }
        const s3vault::Database db = s3vault::load_skate3_db(s3, names);
        const std::vector<Request> req = splice_requests(db);

        std::map<int, std::vector<uint8_t>> bank_bytes;
        std::map<int, Splc3> banks;
        for (const auto& kv : kSk83Banks) bank_bytes[kv.first] = member(kv.second);
        for (const auto& kv : kSk83Banks) banks[kv.first] = parse_splc3(bank_bytes[kv.first], kv.second);
        const Built built = build_splice_bank(banks, req);
        check_sk1_bank(built.bnk);
        const std::vector<uint8_t> csi = minimal_csi(member("SK8_AEMS_Foley.csi"));
        std::vector<uint8_t> abk = member("fstep_skateshoe1_sm.abk");

        // the archive like Skate 1's pedestrian.big (its type; the names have no separator)
        sk8::BigArchive ped;
        ped.open(sk8::path_join(ctx.skate1, "audio/pedestrian.big"));
        std::vector<std::pair<std::string, std::vector<uint8_t>>> files = {   // sorted by name
            {"SK83_AEMS_OffBoard.csi", csi}, {"fstep_skateshoe1_sm.abk", std::move(abk)}, {"sk83_offboard.bnk", built.bnk}};
        const std::vector<uint8_t> xbox = write_big_new(ped.type, files);

        // the remap table compiled into the game (sk83_offboard_splices.h)
        std::string hdr = strf("// Generated by tools/data/audio_offboard.py: sk83 (splice type, index) -> variants in\n"
                               "// sk83_offboard.bnk (Skate 1 SPLICE_TYPE %d). Pick one of [first, first + count) at random\n"
                               "// (sk83 picks a splice of a splice cluster and one ref per sample cluster at random).\n"
                               "struct tSk83SpliceRemap { unsigned char sk83Type; unsigned short sk83Index; unsigned short first; unsigned short count; };\n"
                               "static const tSk83SpliceRemap kSk83SpliceRemap[] = {\n",
                               kNewSpliceType);
        for (const auto& kv : built.table) hdr += strf("    { %d, 0x%X, %d, %d },\n", kv.first.first, kv.first.second, kv.second.first, kv.second.second);
        hdr += "};\n";
        bool same_table = built.table.size() == sizeof(checked_in::kSk83SpliceRemap) / sizeof(checked_in::kSk83SpliceRemap[0]);
        if (same_table) {
            size_t k = 0;
            for (const auto& kv : built.table) {
                const checked_in::tSk83SpliceRemap& e = checked_in::kSk83SpliceRemap[k++];
                if (e.sk83Type != kv.first.first || e.sk83Index != kv.first.second || e.first != kv.second.first || e.count != kv.second.second)
                    same_table = false;
            }
        }
        if (!same_table)
            throw Error("audio: the splice remap table built from this Skate 3 copy differs from the one compiled into the game "
                        "(mods/offboard/src/audio/sk83_offboard_splices.h); see scratch audio/sk83_offboard_splices.h");

        // Xbox -> PC: Skate1PC's own tree driver over a scratch tree holding audio/offboard.big (the Python `test` step)
        if (ctx.scratch.empty()) throw Error("audio: no scratch folder");
        namespace fs = std::filesystem;
        const std::string tree = sk8::path_join(ctx.scratch, "audio/tree"), tree_pc = sk8::path_join(ctx.scratch, "audio/tree_pc");
        std::error_code ec;
        fs::remove_all(fs::u8path(tree), ec);
        fs::remove_all(fs::u8path(tree_pc), ec);
        sk8mods_conv::write_out(tree, "audio/offboard.big", xbox);
        sk8::TreeOptions to;
        const sk8::TreeReport rep = sk8::convert_data_tree(tree, tree_pc, to);
        if (rep.failures || rep.incomplete || rep.cancelled)
            throw Error(strf("audio: converting offboard.big to PC: %llu failures, %llu incomplete\n", (unsigned long long)rep.failures,
                             (unsigned long long)rep.incomplete) +
                        rep.text);
        std::vector<uint8_t> pc = sk8::read_file(sk8::path_join(tree_pc, "audio/offboard.big"));

        // scratch: the Xbox members + archive, the header
        sk8mods_conv::write_out(ctx.scratch, "audio/SK83_AEMS_OffBoard.csi", csi);
        sk8mods_conv::write_out(ctx.scratch, "audio/sk83_offboard.bnk", built.bnk);
        sk8mods_conv::write_out(ctx.scratch, "audio/offboard.big", xbox);
        sk8mods_conv::write_out(ctx.scratch, "audio/sk83_offboard_splices.h", hdr);
        sk8mods_conv::write_out(ctx.scratch, "audio/pc/offboard.big", pc);
        state.files["data/audio/offboard.big"] = std::move(pc);
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        ctx.log(strf("OffBoard audio: splice requests %zu -> %zu distinct sk83 ids -> %d Skate 1 splices, bank %zu bytes; "
                     "remap table matches the game's; %.2f s",
                     req.size(), built.table.size(), built.sk1_splices, built.bnk.size(), s));
        return true;
    } catch (const std::exception& e) {
        *why = e.what();
        return false;
    }
}

} // namespace
} // namespace offboard_conv

OFFBOARD_CONVERT_PART(g_offboard_audio_part, "audio", 40, offboard_conv::run_audio);
