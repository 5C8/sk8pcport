// mods/sk8mods/convert/s3vault.cpp - see s3vault.h (port of SkateToolkit formats/vault.py + vault_build.decompile_row).
#include "sk8mods/convert/s3vault.h"

#include "sk8mods/convert/mod_data.h"
#include "sk8conv/io.h"

#include <algorithm>
#include <set>

namespace s3vault {

using sk8::Error;
using sk8::strf;

// ---- names ---------------------------------------------------------------------------------------------------------

uint64_t hash(const std::string& s) {
    if (s.empty()) return 0;
    const uint8_t* k = reinterpret_cast<const uint8_t*>(s.data());
    const size_t length = s.size();
    uint64_t a = 0xABCDEF0011223344ull, b = a, c = 0x9E3779B97F4A7C13ull;
    auto mix = [&]() {
        a -= b; a -= c; a ^= (c >> 43);
        b -= c; b -= a; b ^= (a << 9);
        c -= a; c -= b; c ^= (b >> 8);
        a -= b; a -= c; a ^= (c >> 38);
        b -= c; b -= a; b ^= (a << 23);
        c -= a; c -= b; c ^= (b >> 5);
        a -= b; a -= c; a ^= (c >> 35);
        b -= c; b -= a; b ^= (a << 49);
        c -= a; c -= b; c ^= (b >> 11);
        a -= b; a -= c; a ^= (c >> 12);
        b -= c; b -= a; b ^= (a << 18);
        c -= a; c -= b; c ^= (b >> 22);
    };
    size_t len = length, i = 0;
    while (len >= 24) {
        a += sk8::le64(k + i);
        b += sk8::le64(k + i + 8);
        c += sk8::le64(k + i + 16);
        mix();
        i += 24;
        len -= 24;
    }
    c += uint64_t(length);
    for (size_t j = 0; j < len; ++j) {
        const uint64_t ch = k[i + j];
        if (j >= 16) c += ch << (8 * (j - 15));
        else if (j >= 8) b += ch << (8 * (j - 8));
        else a += ch << (8 * j);
    }
    mix();
    return c;
}

std::string latin1_to_utf8(const std::string& s) {
    std::string o;
    o.reserve(s.size());
    for (unsigned char ch : s) {
        if (ch < 0x80) o += char(ch);
        else {
            o += char(0xC0 | (ch >> 6));
            o += char(0x80 | (ch & 0x3F));
        }
    }
    return o;
}

uint64_t collection_object_id(const std::string& c, const std::string& r) { return hash(c + "/" + r); }

std::string hex16(uint64_t h) { return strf("%016llx", (unsigned long long)h); }

void Names::add(const std::string& s) {
    if (s.empty()) return;
    map_.emplace(hash(s), s);
}

const std::string* Names::find(uint64_t h) const {
    auto it = map_.find(h);
    return it == map_.end() ? nullptr : &it->second;
}

std::string Names::operator()(uint64_t h) const {
    const std::string* s = find(h);
    return s ? *s : hex16(h);
}

// ---- Vault ---------------------------------------------------------------------------------------------------------

namespace {
uint64_t pkey(int buf, uint64_t loc) { return (uint64_t(uint32_t(buf)) << 32) | uint32_t(loc); }
constexpr uint32_t kDepN = 0x4465704E, kExpN = 0x4578704E, kPtrN = 0x5074724E;
} // namespace

uint16_t Vault::u16(int buf, size_t off) const {
    const auto& b = buffer(buf);
    if (off + 2 > b.size()) throw Error(strf("vault %s: read past the end (%d:0x%zX)", name_.c_str(), buf, off));
    return e_.r16(b.data() + off);
}
uint32_t Vault::u32(int buf, size_t off) const {
    const auto& b = buffer(buf);
    if (off + 4 > b.size()) throw Error(strf("vault %s: read past the end (%d:0x%zX)", name_.c_str(), buf, off));
    return e_.r32(b.data() + off);
}
uint64_t Vault::u64(int buf, size_t off) const {
    const auto& b = buffer(buf);
    if (off + 8 > b.size()) throw Error(strf("vault %s: read past the end (%d:0x%zX)", name_.c_str(), buf, off));
    return e_.r64(b.data() + off);
}

Vault::Vault(std::vector<uint8_t> vlt, std::vector<uint8_t> bin, std::string name, sk8::Endian e)
    : name_(std::move(name)), e_(e), vlt_(std::move(vlt)), bin_(std::move(bin)) {
    uint32_t o = 0;
    while (o < vlt_.size()) {
        const uint32_t tag = u32(0, o), size = u32(0, o + 4);
        if (size < 8) throw Error(strf("vault %s: chunk at 0x%X has size %u", name_.c_str(), o, size));
        chunks_.push_back({tag, o, size});
        o += size;
    }
    const Chunk* dep = chunk(kDepN);
    const Chunk* exp = chunk(kExpN);
    const Chunk* ptr = chunk(kPtrN);
    if (!dep || !exp || !ptr) throw Error("vault " + name_ + ": no DepN / ExpN / PtrN chunk");
    {
        const uint32_t d = dep->offset;
        const uint64_t n = u64(0, d + 8);
        if (n > 1024) throw Error("vault " + name_ + ": DepN count");
        for (uint64_t i = 0; i < n; ++i) dep_ids_.push_back(u64(0, d + 16 + 8 * i));
        const uint32_t base = uint32_t(d + 16 + 12 * n);
        for (uint64_t i = 0; i < n; ++i) {
            const uint32_t at = base + u32(0, d + 16 + 8 * n + 4 * i);
            uint32_t end = at;
            while (end < vlt_.size() && vlt_[end]) ++end;
            dep_names_.emplace_back(reinterpret_cast<const char*>(vlt_.data()) + at, end - at);
        }
    }
    {
        const uint64_t n = u64(0, exp->offset + 8);
        if (16 + 24 * n > exp->size) throw Error("vault " + name_ + ": ExpN overruns its chunk");
        for (uint64_t i = 0; i < n; ++i) {
            const size_t p = exp->offset + 16 + 24 * i;
            exports_.push_back({u64(0, p), u64(0, p + 8), u32(0, p + 16), u32(0, p + 20)});
        }
    }
    {
        int target = 0;
        for (uint32_t p = ptr->offset + 8; p + 16 <= ptr->offset + ptr->size; p += 16) {
            Fixup f{u32(0, p), u16(0, p + 4), u16(0, p + 6), u64(0, p + 8)};
            fixups_.push_back(f);
            if (f.kind == 2) target = f.dep;
            else if (f.kind == 3 || f.kind == 4) pointers_[pkey(target, f.delta)] = Pointer{f.kind, f.dep, f.arg};
        }
    }
    if (bin_.size() >= 8) {
        const uint32_t end = std::min<uint32_t>(u32(1, 4), uint32_t(bin_.size()));
        size_t s = 8;
        for (size_t i = 8; i <= end; ++i) {
            if (i == end || bin_[i] == 0) {
                if (i > s) strings_.emplace_back(reinterpret_cast<const char*>(bin_.data()) + s, i - s);
                s = i + 1;
            }
        }
    }
    for (const Export& x : exports_) {
        if (x.type == kClassType) classes_[u64(0, x.offset)] = x.offset;
        else if (x.type == kCollectionType) {
            const std::pair<uint64_t, uint64_t> k{u64(0, x.offset + 8), u64(0, x.offset)};
            if (collections_.emplace(k, x.offset).second) coll_order_.push_back(k);
            else collections_[k] = x.offset;
        } else if (x.type == kDatabaseType) database_ = x.offset;
    }
}

const Chunk* Vault::chunk(uint32_t tag) const {
    const Chunk* r = nullptr;
    for (const Chunk& c : chunks_)
        if (c.tag == tag) r = &c;
    return r;
}

const Pointer* Vault::pointer(int buf, uint32_t off) const {
    auto it = pointers_.find(pkey(buf, off));
    return it == pointers_.end() ? nullptr : &it->second;
}

bool Vault::ptr(uint32_t off, int* buf, uint32_t* to) const {
    const Pointer* p = pointer(0, off);
    if (!p || p->kind != 3) return false;
    *buf = p->dep;
    *to = uint32_t(p->arg);
    return true;
}

void Vault::build_index() const {
    if (idx_built_) return;
    std::set<std::pair<int, uint64_t>> t;
    by_loc_.assign(2, {});
    for (const auto& kv : pointers_) {
        const Pointer& p = kv.second;
        if (p.kind != 3) continue;
        t.insert({p.dep, p.arg});
        const uint32_t b = uint32_t(kv.first >> 32);
        if (b >= by_loc_.size()) by_loc_.resize(b + 1);
        by_loc_[b].push_back({uint32_t(kv.first), p});
    }
    targets_.assign(t.begin(), t.end());
    for (auto& v : by_loc_)
        std::sort(v.begin(), v.end(), [](const std::pair<uint32_t, Pointer>& a, const std::pair<uint32_t, Pointer>& b) {
            return a.first < b.first;
        });
    for (const Export& x : exports_)
        if (x.type == kCollectionType) export_at_[x.offset] = x.id;
    idx_built_ = true;
}

uint64_t Vault::collection_export_id(uint32_t off) const {
    build_index();
    auto it = export_at_.find(off);
    return it == export_at_.end() ? 0 : it->second;
}

void Vault::strings_in(int buf, uint32_t start, uint32_t end, std::vector<std::pair<uint32_t, std::string>>* strings,
                       std::vector<std::tuple<uint32_t, std::string, uint32_t>>* inner) const {
    build_index();
    if (buf < 0 || size_t(buf) >= by_loc_.size()) return;
    const auto& items = by_loc_[buf];
    auto lo = std::lower_bound(items.begin(), items.end(), start,
                               [](const std::pair<uint32_t, Pointer>& a, uint32_t v) { return a.first < v; });
    for (auto it = lo; it != items.end() && it->first < end; ++it) {
        const Pointer& p = it->second;
        if (p.dep > 1) throw Error(strf("vault %s: pointer into dependency %u", name_.c_str(), p.dep));
        const std::vector<uint8_t>& b = buffer(p.dep);
        const uint64_t t = p.arg;
        uint64_t s0 = t;
        if (t >= b.size()) throw Error(strf("vault %s: pointer target 0x%llX outside its buffer", name_.c_str(),
                                            (unsigned long long)t));
        if (t > 0 && b[t] == 0 && b[t - 1] != 0) {
            // an end pointer: its string starts at the nearest other pointer target with no NUL in between
            auto k = std::lower_bound(targets_.begin(), targets_.end(), std::pair<int, uint64_t>(p.dep, t));
            if (k != targets_.begin()) {
                --k;
                if (k->first == p.dep && std::find(b.begin() + k->second, b.begin() + t, uint8_t(0)) == b.begin() + t)
                    s0 = k->second;
            }
        }
        size_t e = t;
        while (e < b.size() && b[e]) ++e;
        if (e >= b.size()) throw Error(strf("vault %s: text at 0x%llX has no end", name_.c_str(), (unsigned long long)t));
        std::string text(reinterpret_cast<const char*>(b.data()) + s0, e - s0);
        if (s0 == t) strings->push_back({it->first - start, std::move(text)});
        else inner->push_back(std::make_tuple(it->first - start, std::move(text), uint32_t(t - s0)));
    }
}

// ---- Database ------------------------------------------------------------------------------------------------------

const EntryRef* CollectionHeader::entry(uint64_t key) const {
    for (size_t i = entries.size(); i-- > 0;)
        if (entries[i].first == key) return &entries[i].second;
    return nullptr;
}

const char* RawValue::source_name() const {
    switch (source) {
    case kInline: return "inline";
    case kEntry: return "entry";
    case kStatic: return "static";
    case kLayout: return "layout";
    default: return "";
    }
}

Database::Database(std::vector<std::shared_ptr<Vault>> vaults, Names& names) : vaults_(std::move(vaults)), names_(&names) {
    for (const auto& v : vaults_)
        for (const std::string& s : v->strings()) names.add(latin1_to_utf8(s));
    bool first = true;
    for (const auto& v : vaults_)
        if (v->database() >= 0) {
            std::vector<std::pair<std::string, uint32_t>> keep;
            if (!first) keep = type_table_;
            read_types(*v);
            if (!first) type_table_ = keep;
            first = false;
        }
    for (const auto& v : vaults_)
        for (const auto& kv : v->classes()) classes_[kv.first] = {v.get(), kv.second};
    for (const auto& v : vaults_)
        for (const auto& k : v->collection_order()) {
            auto r = colls_.emplace(k, std::make_pair(v.get(), v->collections().at(k)));
            if (r.second) coll_order_.push_back(k);
            else r.first->second = {v.get(), v->collections().at(k)};
        }
}

void Database::read_types(const Vault& v) {
    const uint32_t off = uint32_t(v.database());
    const uint32_t ntypes = v.u32(0, off + 8);
    int buf;
    uint32_t o;
    type_table_.clear();
    if (!v.ptr(off + 12, &buf, &o)) return;
    const std::vector<uint8_t>& b = v.buffer(buf);
    for (uint32_t i = 0; i < ntypes; ++i) {
        size_t e = o;
        while (e < b.size() && b[e]) ++e;
        if (e >= b.size()) throw Error("vault " + v.name() + ": type name table runs off its buffer");
        const std::string s = latin1_to_utf8(std::string(reinterpret_cast<const char*>(b.data()) + o, e - o));
        type_names_[hash(s)] = s;
        names_->add(s);
        type_table_.push_back({s, v.u32(0, off + 16 + 4 * i)});
        o = uint32_t(e + 1);
    }
}

std::pair<const Vault*, uint32_t> Database::class_record(uint64_t cid) const {
    auto it = classes_.find(cid);
    if (it == classes_.end()) throw Error("vault: no class " + names_->operator()(cid));
    return it->second;
}

uint32_t Database::class_layout_size(uint64_t cid) const {
    auto r = class_record(cid);
    return r.first->u32(0, r.second + 28);
}

std::vector<Field> Database::fields(uint64_t cid) const {
    auto r = class_record(cid);
    const Vault& v = *r.first;
    const uint32_t n = v.u32(0, r.second + 12);
    std::vector<Field> out;
    int buf;
    uint32_t p;
    if (!v.ptr(r.second + 16, &buf, &p)) return out;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t o = p + 24 * i;
        Field f;
        f.key = v.u64(buf, o);
        f.type_id = v.u64(buf, o + 8);
        f.offset = v.u16(buf, o + 16);
        f.size = v.u16(buf, o + 18);
        f.max = v.u16(buf, o + 20);
        if (o + 24 > v.buffer(buf).size()) throw Error("vault: definition past the end");
        f.flags = v.buffer(buf)[o + 22];
        f.align = v.buffer(buf)[o + 23];
        f.name = (*names_)(f.key);
        auto t = type_names_.find(f.type_id);
        f.type = t == type_names_.end() ? hex16(f.type_id) : t->second;
        out.push_back(std::move(f));
    }
    return out;
}

const Field* Database::field(const std::vector<Field>& fs, const std::string& name) const {
    std::string low = name;
    for (char& ch : low) ch = char(tolower((unsigned char)ch));
    for (const Field& f : fs)
        if (f.name == name || hex16(f.key) == low) return &f;
    return nullptr;
}

std::pair<const Vault*, uint32_t> Database::collection_record(uint64_t cid, uint64_t kid) const {
    auto it = colls_.find({cid, kid});
    if (it == colls_.end())
        throw Error("vault: no row " + (*names_)(cid) + "/" + (*names_)(kid));
    return it->second;
}

std::vector<uint64_t> Database::class_collections(uint64_t cid) const {
    std::vector<uint64_t> out;
    for (const auto& k : coll_order_)
        if (k.first == cid) out.push_back(k.second);
    return out;
}

CollectionHeader Database::collection_header(uint64_t cid, uint64_t kid) const {
    auto r = collection_record(cid, kid);
    const Vault& v = *r.first;
    const uint32_t off = r.second;
    CollectionHeader h;
    h.v = &v;
    h.off = off;
    h.id = kid;
    h.cls = cid;
    h.parent = v.u64(0, off + 16);
    const uint32_t tl = v.u16(0, off + 38), n = v.u32(0, off + 32);
    for (uint32_t i = 0; i < tl; ++i) h.types.push_back(v.u64(0, off + 48 + 8 * i));
    const uint32_t start = off + 48 + 8 * tl;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t o = start + 16 * i;
        EntryRef e;
        e.slot = o + 8;
        e.word = v.u32(0, o + 8);
        e.tidx = v.u16(0, o + 12);
        e.nflags = v.vlt()[o + 14];
        e.eflags = v.vlt()[o + 15];
        h.entries.push_back({v.u64(0, o), e});
    }
    return h;
}

uint32_t Database::key_shift(uint64_t cid, uint64_t kid) const {
    auto r = collection_record(cid, kid);
    return r.first->u32(0, r.second + 28);
}

std::vector<uint64_t> Database::lineage(uint64_t cid, uint64_t kid) const {
    std::vector<uint64_t> out;
    for (uint64_t cur = kid; cur;) {
        out.push_back(cur);
        if (out.size() > 4096) throw Error("vault: inheritance cycle at " + (*names_)(kid));
        auto r = collection_record(cid, cur);
        cur = r.first->u64(0, r.second + 16);
    }
    return out;
}

namespace {
std::vector<uint8_t> slice(const std::vector<uint8_t>& b, size_t from, size_t n) {
    if (from >= b.size()) return {};
    return std::vector<uint8_t>(b.begin() + from, b.begin() + std::min(b.size(), from + n));
}
} // namespace

RawValue Database::raw_value(uint64_t cid, uint64_t kid, const Field& f) const {
    RawValue r;
    size_t guard = 0;
    for (uint64_t cur = kid; cur;) {
        if (++guard > 4096) throw Error("vault: inheritance cycle at " + (*names_)(kid));
        const CollectionHeader h = collection_header(cid, cur);
        if (const EntryRef* e = h.entry(f.key)) {
            r.found = true;
            if (e->nflags & 0x40) {
                r.source = RawValue::kInline;
                r.has_bytes = true;
                const uint8_t* w = h.v->vlt().data() + e->slot;
                r.bytes.assign(w, w + std::max(1, std::min(4, int(f.size))));
                return r;
            }
            r.source = RawValue::kEntry;
            int buf;
            uint32_t p;
            if (!h.v->ptr(e->slot, &buf, &p)) return r;
            r.has_bytes = true;
            const std::vector<uint8_t>& b = h.v->buffer(buf);
            if (f.max > 1 || (f.flags & 0x1)) {
                const uint16_t count = h.v->u16(buf, p + 2), esize = h.v->u16(buf, p + 4), enc = h.v->u16(buf, p + 6);
                r.bytes = slice(b, p, 8 + ((enc & 0x8000) ? 8 : 0) + size_t(count) * std::max(esize, f.size));
            } else {
                r.bytes = slice(b, p, f.size);
            }
            return r;
        }
        cur = h.parent;
    }
    auto cr = class_record(cid);
    int buf;
    uint32_t p;
    if (f.flags & 0x10) {
        if (cr.first->ptr(cr.second + 24, &buf, &p)) {
            r.found = r.has_bytes = true;
            r.source = RawValue::kStatic;
            r.bytes = slice(cr.first->buffer(buf), size_t(p) + f.offset, f.size);
            return r;
        }
    }
    if (f.flags & 0x2) {
        auto rec = collection_record(cid, kid);
        if (rec.first->ptr(rec.second + 40, &buf, &p)) {
            r.found = r.has_bytes = true;
            r.source = RawValue::kLayout;
            r.bytes = slice(rec.first->buffer(buf), size_t(p) + f.offset, f.size);
            return r;
        }
    }
    return r;
}

Database load_skate3_db(const sk8mods_conv::Skate3Copy& s3, Names& names) {
    std::vector<std::shared_ptr<Vault>> vs;
    for (const char* n : {"skaterschema", "skatercollections"}) {
        const std::string base = std::string("data/db/") + n;
        vs.push_back(std::make_shared<Vault>(s3.read_member("big/db.big", base + ".vlt"),
                                             s3.read_member("big/db.big", base + ".bin"), n, sk8::kBig));
    }
    return Database(std::move(vs), names);
}

std::shared_ptr<Vault> load_vault_files(const std::string& vlt_path, const std::string& bin_path, const std::string& name,
                                        sk8::Endian e) {
    return std::make_shared<Vault>(sk8::read_file(vlt_path), sk8::read_file(bin_path), name, e);
}

// ---- decompile_row -------------------------------------------------------------------------------------------------

namespace {

Value make_value(const Vault& v, int bi, uint32_t start, uint32_t ln, const std::vector<uint32_t>& blob_at) {
    Value val;
    val.raw = slice(v.buffer(bi), start, ln);
    std::set<uint32_t> skip;
    for (uint32_t bo : blob_at) {
        const Pointer* p = v.pointer(bi, start + bo + 4);
        if (!p || p->kind != 3 || bo + 8 > ln) continue;
        const uint32_t n = v.endian().r32(val.raw.data() + bo);
        val.blobs.push_back({bo + 4, slice(v.buffer(p->dep), size_t(p->arg), n)});
        skip.insert(bo + 4);
    }
    v.strings_in(bi, start, start + ln, &val.strings, &val.inner);
    if (!skip.empty()) {
        val.strings.erase(std::remove_if(val.strings.begin(), val.strings.end(),
                                         [&](const std::pair<uint32_t, std::string>& x) { return skip.count(x.first) != 0; }),
                          val.strings.end());
        val.inner.erase(std::remove_if(val.inner.begin(), val.inner.end(),
                                       [&](const std::tuple<uint32_t, std::string, uint32_t>& x) {
                                           return skip.count(std::get<0>(x)) != 0;
                                       }),
                        val.inner.end());
    }
    return val;
}

uint32_t block_len(const Vault& v, const Field& f, int buf, uint32_t o) {
    if (f.max > 1 || (f.flags & 0x1)) {
        const uint16_t alloc = v.u16(buf, o), count = v.u16(buf, o + 2), esize = v.u16(buf, o + 4), enc = v.u16(buf, o + 6);
        return 8 + ((enc & 0x8000) ? 8 : 0) + uint32_t(std::max(alloc, count)) * std::max(esize, f.size);
    }
    return f.size;
}

} // namespace

Row decompile_row(const Database& db, uint64_t cid, uint64_t kid) {
    auto rec = db.collection_record(cid, kid);
    const Vault& v = *rec.first;
    const uint32_t off = rec.second;
    Row c;
    c.class_id = v.u64(0, off + 8);
    c.id = v.u64(0, off);
    c.export_id = v.collection_export_id(off);
    c.parent = v.u64(0, off + 16);
    c.key_shift = v.u32(0, off + 28);
    const uint32_t n = v.u32(0, off + 32);
    const uint32_t tl = v.u16(0, off + 38), used = v.u16(0, off + 36);
    for (uint32_t i = 0; i < std::min(tl, used); ++i) c.types.push_back(v.u64(0, off + 48 + 8 * i));
    std::vector<Field> fl;
    if (db.has_class(c.class_id)) fl = db.fields(c.class_id);
    std::map<uint64_t, const Field*> fields;
    for (const Field& f : fl) fields[f.key] = &f;
    const uint32_t start = off + 48 + 8 * tl;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t o = start + 16 * i;
        RowEntry en;
        en.key = v.u64(0, o);
        const uint16_t tidx = v.u16(0, o + 12);
        en.type_id = tidx < c.types.size() ? c.types[tidx] : 0;
        en.node_flags = v.vlt()[o + 14];
        en.entry_flags = v.vlt()[o + 15];
        en.inline_ = (en.node_flags & 0x40) != 0;
        auto fi = fields.find(en.key);
        const Field* f = fi == fields.end() ? nullptr : fi->second;
        if (f) en.align = 1u << f->align;
        if (en.inline_) {
            en.value.raw = slice(v.vlt(), o + 8, 4);
            v.strings_in(0, o + 8, o + 12, &en.value.strings, &en.value.inner);
        } else {
            const Pointer* p = v.pointer(0, o + 8);
            if (p && p->kind == 3) {
                const uint32_t ln = f ? block_len(v, *f, p->dep, uint32_t(p->arg)) : 4;
                std::vector<uint32_t> blob_at;
                if (f && f->type == "Attrib::Blob") blob_at.push_back(0);
                en.value = make_value(v, p->dep, uint32_t(p->arg), ln, blob_at);
            }
        }
        c.entries.push_back(std::move(en));
    }
    const Pointer* p = v.pointer(0, off + 40);
    if (p && p->kind == 3 && db.has_class(c.class_id)) {
        const uint32_t size = db.class_layout_size(c.class_id);
        std::vector<uint32_t> blob_at;
        uint32_t la = 0, lu = 0;
        bool any = false;
        for (const Field& f : fl)
            if (f.flags & 0x2) {
                if (f.type == "Attrib::Blob") blob_at.push_back(f.offset);
                la = std::max(la, 1u << f.align);
                lu = std::max<uint32_t>(lu, uint32_t(f.offset) + f.size);
                any = true;
            }
        c.layout_align = any ? la : 4;
        c.layout_used = any ? lu : size;
        const uint32_t use = std::min(size, c.layout_used);
        c.has_layout = true;
        c.layout = make_value(v, p->dep, uint32_t(p->arg), use, blob_at);
        if (use < size) c.layout.raw.resize(c.layout.raw.size() + (size - use), 0);
    }
    return c;
}

} // namespace s3vault
