// mods/offboard/convert/vault_separate.cpp - OffBoard part "vault": data/db/offboard.vlt + offboard.bin.
//
// Port of mods/offboard/tools/data/vault_separate.py `build` (SepBuilder) with the vault_offboard.py Builder methods
// it uses, over SkateToolkit's EditableVault (formats/vault.py). The values' source is vault_source.h (retail db.big in
// the mod's schema); Skate 1's skater.vlt / skater.bin come from the player's PC data (little-endian): the build reads
// its Vers word, type table and the rows of the ADD_FIELDS classes from them. The Xbox (big-endian) pair is built
// exactly as the Python builds it, then converted to PC with the patched fmt_vault (ob_pcfmt.h).
#include "offboard/convert/ob_pcfmt.h"
#include "offboard/convert/offboard_convert.h"
#include "offboard/convert/vault_source.h"
#include "offboard/convert/vault_spec.h"
#include "sk8conv/io.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <set>

namespace offboard_conv {
namespace {

using s3vault::Field;
using s3vault::hash;
using sk8::Error;
using sk8::strf;
using Bytes = std::vector<uint8_t>;
namespace S = vault_spec;

const char* const kName = "offboard";
const char* const kExt = "offboard_ext_";
const uint64_t kDefault = hash("default");

std::string utf8_to_latin1(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = (unsigned char)s[i];
        if (c < 0x80) o += char(c);
        else if ((c & 0xE0) == 0xC0 && c < 0xC4 && i + 1 < s.size()) {
            o += char(((c & 0x1F) << 6) | ((unsigned char)s[i + 1] & 0x3F));
            ++i;
        } else throw Error("vault: name not encodable as Latin-1: " + s);
    }
    return o;
}

void be16(Bytes& b, uint16_t v) { b.push_back(uint8_t(v >> 8)); b.push_back(uint8_t(v)); }
void be32(Bytes& b, uint32_t v) { for (int i = 3; i >= 0; --i) b.push_back(uint8_t(v >> (8 * i))); }
void be64(Bytes& b, uint64_t v) { for (int i = 7; i >= 0; --i) b.push_back(uint8_t(v >> (8 * i))); }
void pad_to(Bytes& b, size_t a) { b.resize(b.size() + (a - b.size() % a) % a, 0); }
void cat(Bytes& b, const Bytes& x) { b.insert(b.end(), x.begin(), x.end()); }

// Definition record ">QQHHHBB".
struct Def {
    uint64_t key, type;
    uint16_t offset, size, max;
    uint8_t flags, align;
};
Bytes defs_bytes(const std::vector<Def>& defs) {
    Bytes b;
    for (const Def& d : defs) {
        be64(b, d.key);
        be64(b, d.type);
        be16(b, d.offset);
        be16(b, d.size);
        be16(b, d.max);
        b.push_back(d.flags);
        b.push_back(d.align);
    }
    return b;
}
// ClassLoadData ">QIIIIIIHH".
Bytes class_rec(uint64_t cid, uint32_t nrows, uint32_t ndefs, uint32_t layout, uint16_t h7, uint16_t h8) {
    Bytes b;
    be64(b, cid);
    be32(b, nrows);
    be32(b, ndefs);
    be32(b, 0);
    be32(b, 0);
    be32(b, 0);
    be32(b, layout);
    be16(b, h7);
    be16(b, h8);
    return b;
}
// CollectionLoadData head ">QQQIIIHHII" + type slots + empty entries.
Bytes coll_body(uint64_t id, uint64_t cid, uint64_t parent, uint32_t n, uint32_t ks, const std::vector<uint64_t>& types) {
    const uint32_t slots = uint32_t(types.size() + types.size() % 2);
    Bytes b;
    be64(b, id);
    be64(b, cid);
    be64(b, parent);
    be32(b, n);
    be32(b, ks);
    be32(b, n);
    be16(b, uint16_t(types.size()));
    be16(b, uint16_t(slots));
    be32(b, 0);
    be32(b, 0);
    for (uint32_t i = 0; i < slots; ++i) be64(b, i < types.size() ? types[i] : 0);
    b.resize(b.size() + 16 * size_t(n), 0);
    return b;
}

// ---- SkateToolkit EditableVault (formats/vault.py) -------------------------------------------------------------------

class EditableVault {
public:
    struct Exp {
        uint64_t id, type;
        uint32_t size, off;
    };
    struct Fix {
        int tgt;
        uint64_t loc;
        uint16_t kind, dep;
        uint64_t arg;
    };
    Bytes vlt, bin;
    std::vector<Exp> exports;
    std::vector<Fix> fixups;
    uint32_t dat_off = 0;

    explicit EditableVault(const s3vault::Vault& v) {
        if (v.endian() != sk8::kBig) throw Error("EditableVault: Xbox vaults only");
        const s3vault::Chunk* d = v.chunk(0x4461744E);
        const s3vault::Chunk* e = v.chunk(0x4578704E);
        const s3vault::Chunk* p = v.chunk(0x5074724E);
        if (!d || !e || !p) throw Error("EditableVault: chunks");
        dat_off = d->offset + 8;
        vlt.assign(v.vlt().begin(), v.vlt().begin() + d->offset + d->size);
        bin = v.bin();
        for (const auto& x : v.exports()) exports.push_back({x.id, x.type, x.size, x.offset});
        int tgt = 0;
        for (const auto& f : v.fixups()) {
            if (f.kind == 2) {
                tgt = f.dep;
                fix_layout_.push_back(f.dep);
                continue;
            }
            if (f.kind == 0) continue;
            fixups.push_back({tgt, f.delta, f.kind, f.dep, f.arg});
        }
        exp_head_.assign(v.vlt().begin() + e->offset + 8, v.vlt().begin() + e->offset + 16);
        size_t term = v.fixups().size();
        for (size_t i = 0; i < v.fixups().size(); ++i)
            if (v.fixups()[i].kind == 0) {
                term = i;
                break;
            }
        ptr_tail_.assign(v.vlt().begin() + std::min<size_t>(p->offset + 8 + 16 * term, p->offset + p->size),
                         v.vlt().begin() + p->offset + p->size);
        for (const auto& c : v.chunks()) {
            chunk_order_.push_back(c.tag);
            chunk_raw_[c.tag].assign(v.vlt().begin() + c.offset, v.vlt().begin() + c.offset + c.size);
        }
        str_end0_ = bin.size() >= 8 ? sk8::be32(&bin[4]) : 0;
    }

    Bytes& buf(int i) { return i == 0 ? vlt : bin; }

    void insert(int b, uint32_t pos, const Bytes& data) {
        const uint32_t n = uint32_t(data.size());
        Bytes& t = buf(b);
        t.insert(t.begin() + pos, data.begin(), data.end());
        if (b == 0)
            for (Exp& x : exports)
                if (x.off >= pos) x.off += n;
        for (Fix& f : fixups) {
            if (f.tgt == b && f.loc >= pos) f.loc += n;
            if (f.kind == 3 && f.dep == b && f.arg >= pos) f.arg += n;
        }
        if (b == 1) {
            const uint32_t end = sk8::be32(&bin[4]);
            if (end >= pos) sk8::put_be32(&bin[4], end + n);
        }
    }

    uint32_t append(int b, const Bytes& data, uint32_t align = 8) {
        Bytes& t = buf(b);
        const size_t pad = (align - t.size() % align) % align;
        const uint32_t pos = uint32_t(t.size() + pad);
        t.resize(t.size() + pad, 0);
        t.insert(t.end(), data.begin(), data.end());
        return pos;
    }

    void set_pointer(int loc_buf, uint64_t loc, uint16_t dep, uint64_t arg) {
        for (Fix& f : fixups)
            if (f.tgt == loc_buf && f.loc == loc) {
                f.kind = 3;
                f.dep = dep;
                f.arg = arg;
                return;
            }
        fixups.push_back({loc_buf, loc, 3, dep, arg});
    }

    std::pair<Bytes, Bytes> write() {
        if (bin.size() >= 8 && str_end0_) {
            const uint32_t end = sk8::be32(&bin[4]);
            const uint32_t pad = (128 - (end - str_end0_) % 128) % 128;
            if (pad) insert(1, end, Bytes(pad, 0));
        }
        Bytes dat(vlt.begin() + (dat_off - 8), vlt.end());
        pad_to(dat, 16);
        sk8::put_be32(&dat[4], uint32_t(dat.size()));
        Bytes exp = {'E', 'x', 'p', 'N', 0, 0, 0, 0};
        cat(exp, exp_head_);
        sk8::put_be64(&exp[8], exports.size());
        for (const Exp& x : exports) {
            be64(exp, x.id);
            be64(exp, x.type);
            be32(exp, x.size);
            be32(exp, x.off);
        }
        pad_to(exp, 16);
        sk8::put_be32(&exp[4], uint32_t(exp.size()));
        Bytes ptr = {'P', 't', 'r', 'N', 0, 0, 0, 0};
        std::vector<int> order;
        auto add_order = [&](int t) {
            if (std::find(order.begin(), order.end(), t) == order.end()) order.push_back(t);
        };
        for (int t : fix_layout_) add_order(t);
        for (const Fix& f : fixups) add_order(f.tgt);
        for (int t : order) {
            bool any = false;
            for (const Fix& f : fixups)
                if (f.tgt == t) any = true;
            if (!any) continue;
            be32(ptr, 0);
            be16(ptr, 2);
            be16(ptr, uint16_t(t));
            be64(ptr, 0);
            for (const Fix& f : fixups)
                if (f.tgt == t) {
                    be32(ptr, uint32_t(f.loc));
                    be16(ptr, f.kind);
                    be16(ptr, f.dep);
                    be64(ptr, f.arg);
                }
        }
        cat(ptr, ptr_tail_);
        sk8::put_be32(&ptr[4], uint32_t(ptr.size()));
        Bytes out;
        for (uint32_t t : chunk_order_) {
            if (t == 0x4461744E) cat(out, dat);
            else if (t == 0x4578704E) cat(out, exp);
            else if (t == 0x5074724E) cat(out, ptr);
            else cat(out, chunk_raw_[t]);
        }
        return {out, bin};
    }

private:
    std::vector<int> fix_layout_;
    Bytes exp_head_, ptr_tail_;
    std::vector<uint32_t> chunk_order_;
    std::map<uint32_t, Bytes> chunk_raw_;
    uint32_t str_end0_ = 0;
};

// vault_separate.py empty_vault: Vers (Skate 1's, in Xbox order), DepN, StrN, DatN, ExpN, PtrN; .bin = StrE header.
s3vault::Vault empty_vault(const std::string& name, const s3vault::Vault& sk1) {
    if (sk1.u32(0, 0) != 0x56657273 || sk1.u32(0, 4) != 16) throw Error("Skate 1 skater.vlt does not start with Vers");
    Bytes vlt;
    be32(vlt, 0x56657273);
    be32(vlt, 16);
    be64(vlt, sk1.u64(0, 8));
    const std::string n0 = name + ".vlt", n1 = name + ".bin";
    Bytes dep = {'D', 'e', 'p', 'N', 0, 0, 0, 0};
    be64(dep, 2);
    be64(dep, hash(n0));
    be64(dep, hash(n1));
    be32(dep, 0);
    be32(dep, uint32_t(n0.size() + 1));
    for (const std::string* s : {&n0, &n1}) {
        dep.insert(dep.end(), s->begin(), s->end());
        dep.push_back(0);
    }
    pad_to(dep, 16);
    sk8::put_be32(&dep[4], uint32_t(dep.size()));
    cat(vlt, dep);
    const Bytes strn = {'S', 't', 'r', 'N', 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0};
    const Bytes datn = {'D', 'a', 't', 'N', 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0};
    const Bytes expn = {'E', 'x', 'p', 'N', 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0};
    Bytes ptrn = {'P', 't', 'r', 'N', 0, 0, 0, 24};
    ptrn.resize(24, 0);
    cat(vlt, strn);
    cat(vlt, datn);
    cat(vlt, expn);
    cat(vlt, ptrn);
    Bytes bin = {'S', 't', 'r', 'E', 0, 0, 0, 16};
    bin.resize(16, 0);
    return s3vault::Vault(vlt, bin, name, sk8::kBig);
}

// ---- the builder (vault_offboard.py Builder + vault_separate.py SepBuilder) ---------------------------------------------

struct Ent {
    uint64_t key;
    std::string type;
    s3vault::Value val;
    bool inl;
    uint32_t align;
    uint8_t eflags, nflags;
};

class SepBuilder {
public:
    SepBuilder(VaultSource& a, const s3vault::Database& b, EditableVault& ev) : a_(a), b_(b), ev_(ev) {}

    std::pair<Bytes, Bytes> build() {
        add_strings(collect_strings());
        const auto add = needed_types();
        uint32_t max_layout = 0;
        for (const auto& c : S::new_classes()) max_layout = std::max(max_layout, a_.schema.cls(hash(c.name)).layout);
        max_layout_ = max_layout;
        type_table(add, uint32_t(S::new_classes().size() + S::add_fields().size()), max_layout);
        for (const auto& c : S::new_classes()) new_class(c.name);
        for (const auto& c : S::add_fields()) ext_class(c.cls, c.fields);
        return ev_.write();
    }
    uint32_t max_layout_ = 0;
    int n_classes = 0, n_rows = 0;

private:
    VaultSource& a_;
    const s3vault::Database& b_;
    EditableVault& ev_;
    std::set<std::string> added_strings_;

    uint32_t bin_append(const Bytes& data, uint32_t align) { return ev_.append(1, data, std::max<uint32_t>(4, align)); }

    // --- strings (StrE)
    int64_t existing_string(const std::string& s) {
        const uint32_t end = sk8::be32(&ev_.bin[4]);
        // bytes.find(b"\0" + s + b"\0", 7, end)
        const size_t m = s.size() + 2;
        for (size_t k = 7; k + m <= end && k + m <= ev_.bin.size(); ++k) {
            if (ev_.bin[k] != 0 || ev_.bin[k + m - 1] != 0) continue;
            if (std::equal(s.begin(), s.end(), ev_.bin.begin() + k + 1)) return int64_t(k + 1);
        }
        return -1;
    }
    void add_strings(const std::vector<std::string>& strings) {
        const uint32_t end = sk8::be32(&ev_.bin[4]);
        Bytes blob;
        for (const std::string& s : strings) {
            if (added_strings_.count(s) || existing_string(s) >= 0) continue;
            blob.insert(blob.end(), s.begin(), s.end());
            blob.push_back(0);
            added_strings_.insert(s);
        }
        if (blob.empty()) return;
        pad_to(blob, 128);
        ev_.insert(1, end, blob);
    }
    uint32_t string_offset(const std::string& s) {
        const int64_t o = existing_string(s);
        if (o < 0) throw Error("vault: string not added: " + s);
        return uint32_t(o);
    }

    std::vector<uint64_t> ancestors_first_a(uint64_t cid, const std::vector<uint64_t>& rows) {
        std::vector<uint64_t> out;
        std::function<void(uint64_t)> add = [&](uint64_t k) {
            if (std::find(out.begin(), out.end(), k) != out.end()) return;
            const uint64_t p = a_.parent(cid, k);
            if (p) add(p);
            out.push_back(k);
        };
        for (uint64_t k : rows) add(k);
        return out;
    }
    std::vector<uint64_t> ancestors_first_b(uint64_t cid, const std::vector<uint64_t>& rows) {
        std::vector<uint64_t> out;
        std::function<void(uint64_t)> add = [&](uint64_t k) {
            if (std::find(out.begin(), out.end(), k) != out.end()) return;
            const uint64_t p = b_.collection_header(cid, k).parent;
            if (p) add(p);
            out.push_back(k);
        };
        for (uint64_t k : rows) add(k);
        return out;
    }
    std::vector<uint64_t> rows_of(const S::NewClass& c) {
        const uint64_t cid = hash(c.name);
        std::vector<uint64_t> ks;
        if (c.rows.empty()) ks = a_.class_collections(cid);
        else
            for (const char* r : c.rows) ks.push_back(hash(r));
        return ancestors_first_a(cid, ks);
    }

    std::vector<std::string> collect_strings() {
        std::vector<std::string> out;
        auto push = [&](const s3vault::Value& v) {
            for (const auto& x : v.strings) out.push_back(x.second);
            for (const auto& x : v.inner) out.push_back(std::get<1>(x));
        };
        for (const auto& c : S::new_classes()) {
            const uint64_t cid = hash(c.name);
            for (uint64_t kid : rows_of(c)) {
                const s3vault::Row& r = a_.row(cid, kid);
                for (const auto& e : r.entries) push(e.value);
                if (r.has_layout) push(r.layout);
            }
        }
        std::vector<std::string> uniq;
        std::set<std::string> seen;
        for (const auto& s : out)
            if (seen.insert(s).second) uniq.push_back(s);
        return uniq;
    }

    const Field& field_by_name(uint64_t cid, const std::string& name) {
        std::string low = name;
        for (char& ch : low) ch = char(tolower((unsigned char)ch));
        for (const Field& f : a_.fields(cid))
            if (f.name == name || s3vault::hex16(f.key) == low) return f;
        throw Error("vault schema: " + s3vault::hex16(cid) + " has no field " + name);
    }

    // --- types
    std::vector<std::pair<std::string, uint32_t>> needed_types() {
        std::vector<std::pair<std::string, int64_t>> need;   // insertion order, last value
        std::map<std::string, int64_t> ta;
        for (const auto& t : a_.schema.types) ta[t.first] = t.second;
        auto put = [&](const Field& f) {
            const std::string t = S::tname(f.type);
            auto it = ta.find(f.type);
            const int64_t size = it == ta.end() ? -1 : it->second;
            for (auto& n : need)
                if (n.first == t) {
                    n.second = size;
                    return;
                }
            need.push_back({t, size});
        };
        for (const auto& c : S::new_classes())
            for (const Field& f : a_.fields(hash(c.name))) put(f);
        for (const auto& c : S::add_fields())
            for (const char* n : c.fields) put(field_by_name(hash(c.cls), n));
        std::map<std::string, uint32_t> have;
        for (const auto& t : b_.type_table()) have[t.first] = t.second;
        std::vector<std::pair<std::string, uint32_t>> add;
        for (const auto& n : need) {
            auto h = have.find(n.first);
            if (h != have.end()) {
                if (n.second >= 0 && h->second != n.second)
                    throw Error(strf("type %s: sk83 size %d, Skate 1 %u", n.first.c_str(), int(n.second), h->second));
                continue;
            }
            if (n.second < 0) throw Error("type " + n.first + ": no size in the schema");
            add.push_back({n.first, uint32_t(n.second)});
        }
        return add;
    }

    void type_table(const std::vector<std::pair<std::string, uint32_t>>& add, uint32_t nclasses, uint32_t max_layout) {
        std::vector<std::pair<std::string, uint32_t>> types = b_.type_table();
        types.insert(types.end(), add.begin(), add.end());
        Bytes blob;
        for (const auto& t : types) {
            const std::string l = utf8_to_latin1(t.first);
            blob.insert(blob.end(), l.begin(), l.end());
            blob.push_back(0);
        }
        const uint32_t npos = bin_append(blob, 4);
        Bytes rec;
        be32(rec, nclasses);
        be32(rec, max_layout);
        be32(rec, uint32_t(types.size()));
        be32(rec, 0);
        for (const auto& t : types) be32(rec, t.second);
        const uint32_t pos = ev_.append(0, rec, 8);
        ev_.set_pointer(0, pos + 12, 1, npos);
        ev_.exports.push_back({hash(std::string(kName) + "/types"), hash("OffBoard::TypeTableLoadData"), uint32_t(rec.size()), pos});
    }

    // --- values
    uint32_t put_value_block(const s3vault::Value& v, uint32_t align) {
        if (!v.blobs.empty()) throw Error("vault: blob values");
        const uint32_t pos = bin_append(v.raw, std::max<uint32_t>(align, v.raw.size() >= 16 ? 16 : 4));
        for (const auto& s : v.strings) ev_.set_pointer(1, pos + s.first, 1, string_offset(s.second));
        for (const auto& s : v.inner) ev_.set_pointer(1, pos + std::get<0>(s), 1, string_offset(std::get<1>(s)) + std::get<2>(s));
        return pos;
    }

    void write_entries(uint32_t coll_off, uint32_t first, const std::vector<Ent>& ents, const std::vector<uint64_t>& types) {
        const uint32_t tl = sk8::be16(&ev_.vlt[coll_off + 38]);
        const uint32_t start = coll_off + 48 + 8 * tl;
        for (size_t i = 0; i < ents.size(); ++i) {
            const Ent& e = ents[i];
            const uint8_t nflags = e.nflags & uint8_t(~(0x40 | S::kStripNodeFlags));
            const uint32_t o = start + 16 * uint32_t(first + i);
            const uint64_t th = hash(e.type);
            auto ti = std::find(types.begin(), types.end(), th);
            if (ti == types.end()) throw Error("vault: entry type not in the row's types: " + e.type);
            const uint16_t tidx = uint16_t(ti - types.begin());
            uint8_t* p = &ev_.vlt[o];
            sk8::put_be64(p, e.key);
            sk8::put_be16(p + 12, tidx);
            p[15] = e.eflags;
            if (e.inl) {
                uint8_t word[4] = {0, 0, 0, 0};
                for (size_t k = 0; k < 4 && k < e.val.raw.size(); ++k) word[k] = e.val.raw[k];
                if (!e.val.strings.empty()) memset(word, 0, 4);
                memcpy(p + 8, word, 4);
                p[14] = uint8_t(nflags | 0x40);
                for (const auto& s : e.val.strings) ev_.set_pointer(0, o + 8, 1, string_offset(s.second));
            } else {
                memset(p + 8, 0, 4);
                p[14] = nflags;
                if (!e.val.raw.empty()) ev_.set_pointer(0, o + 8, 1, put_value_block(e.val, e.align));
            }
        }
    }

    // --- new classes
    void new_class(const char* c) {
        const uint64_t cid = hash(c);
        const VaultSchema::Class& hdr = a_.schema.cls(cid);
        const std::vector<Field>& fields = a_.fields(cid);
        std::vector<Def> defs;
        for (const Field& f : fields)
            defs.push_back({f.key, hash(S::tname(f.type)), f.offset, f.size, f.max, uint8_t(f.flags & ~S::kStripFlags), f.align});
        std::stable_sort(defs.begin(), defs.end(), [](const Def& x, const Def& y) { return x.key < y.key; });
        const S::NewClass* nc = nullptr;
        for (const auto& n : S::new_classes())
            if (std::string(n.name) == c) nc = &n;
        const std::vector<uint64_t> rows = rows_of(*nc);
        const uint32_t dpos = bin_append(defs_bytes(defs), 16);
        const Bytes rec = class_rec(cid, uint32_t(rows.size()), uint32_t(defs.size()), hdr.layout, hdr.h7, hdr.h8);
        const uint32_t pos = ev_.append(0, rec, 8);
        ev_.set_pointer(0, pos + 16, 1, dpos);
        ev_.exports.push_back({cid, s3vault::kClassType, 40, pos});
        ++n_classes;
        std::map<uint64_t, const Field*> fmap;
        for (const Field& f : fields) fmap[f.key] = &f;
        for (uint64_t kid : rows) write_new_row(c, cid, a_.row(cid, kid), fmap);
    }

    void write_new_row(const std::string& c, uint64_t cid, const s3vault::Row& r, const std::map<uint64_t, const Field*>& fmap) {
        std::vector<Ent> ents;
        for (const auto& e : r.entries) {
            auto fi = fmap.find(e.key);
            const Field* f = fi == fmap.end() ? nullptr : fi->second;
            std::string t;
            auto tn = a_.type_names().find(e.type_id);
            if (tn != a_.type_names().end()) t = S::tname(tn->second);
            else if (f) t = S::tname(f->type);
            else throw Error("vault: entry of an unknown field and type");
            const uint32_t align = e.align ? e.align : (f ? 1u << f->align : 4u);
            ents.push_back({e.key, t, e.value, e.inline_, align, e.entry_flags, e.node_flags});
        }
        std::vector<std::string> types;
        auto addt = [&](const std::string& t) {
            if (std::find(types.begin(), types.end(), t) == types.end()) types.push_back(t);
        };
        for (uint64_t x : r.types) {
            auto tn = a_.type_names().find(x);
            if (tn != a_.type_names().end()) addt(S::tname(tn->second));
        }
        for (const Ent& e : ents) addt(e.type);
        std::vector<uint64_t> th;
        for (const auto& t : types) th.push_back(hash(t));
        const uint32_t n = uint32_t(ents.size());
        const Bytes body = coll_body(r.id, cid, r.parent, n, r.key_shift, th);
        const uint32_t pos = ev_.append(0, body, 8);
        if (r.has_layout && !r.layout.raw.empty()) ev_.set_pointer(0, pos + 40, 1, put_value_block(r.layout, 16));
        write_entries(pos, 0, ents, th);
        uint64_t oid = r.export_id;
        if (!oid) {
            const std::string* nm = a_.names.find(r.id);
            if (!nm) nm = b_.names().find(r.id);
            oid = s3vault::collection_object_id(c, nm ? *nm : s3vault::hex16(r.id));
        }
        ev_.exports.push_back({oid, s3vault::kCollectionType, uint32_t(body.size()), pos});
        ++n_rows;
    }

    // --- ext classes
    void ext_class(const char* c, const std::vector<const char*>& fl) {
        const uint64_t cid = hash(c);
        const std::string ext = std::string(kExt) + c;
        const uint64_t xid = hash(ext);
        std::vector<const Field*> fields;
        for (const char* nm : fl) fields.push_back(&field_by_name(cid, nm));
        std::vector<Def> defs;
        for (const Field* f : fields)
            defs.push_back({f->key, hash(S::tname(f->type)), 0, f->size, f->max,
                            uint8_t((f->flags & ~0x2 & ~S::kStripFlags) | 0x4), f->align});
        std::stable_sort(defs.begin(), defs.end(), [](const Def& x, const Def& y) { return x.key < y.key; });
        std::vector<uint64_t> s1 = b_.class_collections(cid);
        std::sort(s1.begin(), s1.end());
        const std::vector<uint64_t> s1rows = ancestors_first_b(cid, s1);
        std::vector<uint64_t> rows = s1rows;
        for (const char* r : S::new_rows_of(c)) {
            const uint64_t k = hash(r);
            if (std::find(s1rows.begin(), s1rows.end(), k) == s1rows.end()) rows.push_back(k);
        }
        const uint32_t dpos = bin_append(defs_bytes(defs), 16);
        const uint32_t pos = ev_.append(0, class_rec(xid, uint32_t(rows.size()), uint32_t(defs.size()), 0, 0, 0), 8);
        ev_.set_pointer(0, pos + 16, 1, dpos);
        ev_.exports.push_back({xid, s3vault::kClassType, 40, pos});
        ++n_classes;
        for (uint64_t kid : rows) {
            uint64_t parent;
            uint32_t ks;
            std::string nm;
            if (std::find(s1rows.begin(), s1rows.end(), kid) != s1rows.end()) {
                parent = b_.collection_header(cid, kid).parent;
                ks = b_.key_shift(cid, kid);
                nm = b_.names()(kid);
            } else {
                parent = 0;
                ks = a_.key_shift(cid, kid);
                nm = a_.names(kid);
            }
            std::vector<Ent> ents;
            if (!parent) {
                const uint64_t src_row = a_.has_row(cid, kid) ? kid : kDefault;
                if (!a_.has_row(cid, src_row)) throw Error(std::string(c) + "/" + nm + ": no sk83 row to take values from");
                for (const Field* f : fields) {
                    const std::string t = S::tname(f->type);
                    const s3vault::RawValue v = a_.raw_value(cid, src_row, *f);
                    if (!v.found || !v.has_bytes)
                        throw Error(std::string(c) + "/" + a_.names(src_row) + "." + f->name + " has no sk83 value");
                    const bool inl = v.bytes.size() <= 4 && f->max <= 1 && !(f->flags & 1);
                    s3vault::Value val;
                    val.raw = v.bytes;
                    ents.push_back({f->key, t, val, inl, 1u << f->align, 0, uint8_t((f->flags & 1) ? 2 : 0)});
                }
            }
            std::vector<std::string> types;
            for (const Ent& e : ents)
                if (std::find(types.begin(), types.end(), e.type) == types.end()) types.push_back(e.type);
            std::vector<uint64_t> th;
            for (const auto& t : types) th.push_back(hash(t));
            const uint32_t n = uint32_t(ents.size());
            const Bytes body = coll_body(kid, xid, parent, n, n ? ks : 0, th);
            const uint32_t cpos = ev_.append(0, body, 8);
            write_entries(cpos, 0, ents, th);
            ev_.exports.push_back({s3vault::collection_object_id(ext, nm), s3vault::kCollectionType, uint32_t(body.size()), cpos});
            ++n_rows;
        }
    }
};

bool run_vault(const Ctx& ctx, State& state, std::string* why) {
    const auto t0 = std::chrono::steady_clock::now();
    try {
        if (!ctx.skate3) throw Error("no Skate 3 copy");
        VaultSource a(*ctx.skate3);
        s3vault::Names bn;
        add_build_names(bn);
        const std::string db = sk8::path_join(ctx.skate1, "db");
        auto sk1 = s3vault::load_vault_files(sk8::path_join(db, "skater.vlt"), sk8::path_join(db, "skater.bin"), "skater",
                                             sk8::kLittle);
        s3vault::Database b({sk1}, bn);
        s3vault::Vault empty = empty_vault(kName, *sk1);
        EditableVault ev(empty);
        ev.vlt.resize(ev.dat_off);   // the empty DatN's 8 pad bytes: records start right after the chunk header
        SepBuilder bld(a, b, ev);
        const auto xbox = bld.build();
        for (const std::string& l : a.report()) ctx.log("  vault: " + l);
        Bytes pcv, pcb;
        if (!pc_vault(xbox.first, xbox.second, "vlt", &pcv, why) || !pc_vault(xbox.first, xbox.second, "bin", &pcb, why))
            return false;
        state.files["data/db/offboard.vlt"] = pcv;
        state.files["data/db/offboard.bin"] = pcb;
        if (const char* d = getenv("OFFBOARD_CONVERT_DUMP")) {
            sk8mods_conv::write_out(d, "xbox/offboard.vlt", xbox.first);
            sk8mods_conv::write_out(d, "xbox/offboard.bin", xbox.second);
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        ctx.log(strf("  vault: offboard.vlt %zu + offboard.bin %zu bytes (Xbox %zu + %zu), %d classes, %d rows, max layout %u, "
                     "%.0f ms",
                     pcv.size(), pcb.size(), xbox.first.size(), xbox.second.size(), bld.n_classes, bld.n_rows,
                     bld.max_layout_, ms));
    } catch (const std::exception& e) {
        *why = e.what();
        return false;
    }
    return true;
}

} // namespace

OFFBOARD_CONVERT_PART(g_vault_part, "vault", 20, run_vault);

} // namespace offboard_conv
