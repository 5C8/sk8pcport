// mods/offboard/convert/vault_source.cpp - see vault_source.h (port of tools/data/vault_retail.py).
#include "offboard/convert/vault_source.h"

#include "offboard/convert/vault_spec.h"
#include "sk8mods/convert/mod_data.h"

#include <algorithm>
#include <cstdlib>

namespace offboard_conv {

namespace {
#include "vault_tables.inc"   // kVaultSchemaTsv, kAttribNamesTxt (vault.cmake makes it from tools/data/tables)

using s3vault::Field;
using s3vault::hash;
using sk8::Error;
using sk8::strf;

// Python text-mode lines: universal newlines, the '\n' kept off.
std::vector<std::string> text_lines(const unsigned char* p, size_t n) {
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i < n; ++i) {
        const char c = char(p[i]);
        if (c == '\r') {
            out.push_back(cur);
            cur.clear();
            if (i + 1 < n && p[i + 1] == '\n') ++i;
        } else if (c == '\n') {
            out.push_back(cur);
            cur.clear();
        } else cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string strip(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) ++a;
    while (b > a && isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

std::vector<std::string> split_tab(const std::string& s) {
    std::vector<std::string> p;
    size_t a = 0;
    for (;;) {
        size_t t = s.find('\t', a);
        p.push_back(s.substr(a, t == std::string::npos ? std::string::npos : t - a));
        if (t == std::string::npos) break;
        a = t + 1;
    }
    return p;
}

uint64_t hex64(const std::string& s) {
    char* e = nullptr;
    const unsigned long long v = strtoull(s.c_str(), &e, 16);
    if (s.empty() || *e) throw Error("vault_schema.tsv: bad key " + s);
    return v;
}
int dec(const std::string& s) {
    char* e = nullptr;
    const long v = strtol(s.c_str(), &e, 10);
    if (s.empty() || *e) throw Error("vault_schema.tsv: bad number " + s);
    return int(v);
}

VaultSchema parse_schema() {
    VaultSchema sc;
    for (const std::string& line : text_lines(kVaultSchemaTsv, sizeof(kVaultSchemaTsv))) {
        if ((!line.empty() && line[0] == '#') || strip(line).empty()) continue;
        const std::vector<std::string> p = split_tab(line);
        if (p[0] == "class" && p.size() >= 6) {
            VaultSchema::Class c;
            c.name = p[1];
            c.id = hex64(p[2]);
            if (c.id != hash(c.name)) throw Error("vault_schema.tsv: class key of " + c.name);
            c.layout = uint32_t(dec(p[3]));
            c.h7 = uint16_t(dec(p[4]));
            c.h8 = uint16_t(dec(p[5]));
            sc.classes.push_back(c);
            sc.fields[c.id];
            sc.rows[c.id];
        } else if (p[0] == "field" && p.size() >= 10) {
            Field f;
            f.key = hex64(p[2]);
            f.name = p[3];
            f.type = p[4];
            f.type_id = hash(f.type);
            f.offset = uint16_t(dec(p[5]));
            f.size = uint16_t(dec(p[6]));
            f.max = uint16_t(dec(p[7]));
            f.flags = uint8_t(dec(p[8]));
            f.align = uint8_t(dec(p[9]));
            sc.fields.at(hash(p[1])).push_back(f);
        } else if (p[0] == "row" && p.size() >= 5) {
            sc.rows.at(hash(p[1])).push_back({hex64(p[2]), p[3], p[4] == "-" ? 0 : hex64(p[4])});
        } else if (p[0] == "type" && p.size() >= 3) {
            sc.types.push_back({p[1], uint32_t(dec(p[2]))});
        } else {
            throw Error("vault_schema.tsv: bad line: " + line);
        }
    }
    return sc;
}

} // namespace

const VaultSchema::Class& VaultSchema::cls(uint64_t id) const {
    for (const Class& c : classes)
        if (c.id == id) return c;
    throw Error("vault schema: no class " + s3vault::hex16(id));
}

const VaultSchema& vault_schema() {
    static const VaultSchema s = parse_schema();
    return s;
}

const std::vector<std::string>& vault_table_names() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> out;
        for (const std::string& l : text_lines(kAttribNamesTxt, sizeof(kAttribNamesTxt))) {
            const std::string s = strip(l);
            if (!s.empty() && s[0] != '#') out.push_back(s);
        }
        return out;
    }();
    return v;
}

void add_build_names(s3vault::Names& n) {
    for (const std::string& s : vault_table_names()) n.add(s);
    for (const auto& a : vault_spec::add_fields()) {
        n.add(a.cls);
        for (const char* f : a.fields) n.add(f);
    }
    for (const auto& c : vault_spec::new_classes()) n.add(c.name);
}

// ---- Source --------------------------------------------------------------------------------------------------------

VaultSource::VaultSource(const sk8mods_conv::Skate3Copy& s3) : schema(vault_schema()) {
    add_build_names(names);
    r.reset(new s3vault::Database(s3vault::load_skate3_db(s3, names)));
    const VaultSchema& sc = schema;
    for (const auto& c : sc.classes) {
        names.add(c.name);
        for (const Field& f : sc.fields.at(c.id))
            if (f.name != s3vault::hex16(f.key)) names.add(f.name);
    }
    for (const auto& c : sc.classes)
        for (const auto& rw : sc.rows.at(c.id))
            if (rw.name != s3vault::hex16(rw.id)) names.add(rw.name);
    for (const auto& t : sc.types) type_names_.emplace(hash(t.first), t.first).first->second = t.first;
    for (const auto& c : sc.classes)
        for (const auto& rw : sc.rows.at(c.id)) parent_[{c.id, rw.id}] = rw.parent;
    for (const auto& a : vault_spec::add_fields())
        if (!vault_spec::is_new_class(a.cls)) ext_.insert(hash(a.cls));
    // rule 1
    for (const auto& c : sc.classes) {
        const uint64_t cid = c.id;
        std::map<uint64_t, Field> rfields;
        if (r->has_class(cid))
            for (Field& g : r->fields(cid)) rfields[g.key] = g;
        for (const Field& f : sc.fields.at(cid)) {
            auto it = rfields.find(f.key);
            bool ok = false;
            if (it != rfields.end()) {
                const Field& g = it->second;
                ok = g.type == f.type && g.size == f.size && g.max == f.max && (g.flags & 0x1) == (f.flags & 0x1) &&
                     (ext_.count(cid) || (g.flags & 0x3) == (f.flags & 0x3));
            }
            if (ok) rf_[{cid, f.key}] = it->second;
            else missing_.push_back({c.name, f.name});
        }
    }
    // rule 2
    std::vector<std::string> bad;
    for (const auto& c : sc.classes)
        for (const auto& rw : sc.rows.at(c.id)) {
            if (!r->has_collection(c.id, rw.id)) bad.push_back(c.name + "/" + names(rw.id) + ": no retail row");
            else {
                const uint64_t rp = r->collection_header(c.id, rw.id).parent;
                if (rp != rw.parent)
                    bad.push_back(c.name + "/" + names(rw.id) + ": retail parent " + names(rp) + ", schema " + names(rw.parent));
            }
        }
    if (!bad.empty()) {
        std::string m = "retail db.big does not match the mod's row set:";
        for (const auto& b : bad) m += "\n  " + b;
        throw Error(m);
    }
    for (const auto& x : vault_spec::refspec_array_filter()) {
        const uint64_t cid = hash(x.cls);
        const Field* f = nullptr;
        for (const Field& g : sc.fields.at(cid))
            if (g.name == x.field) {
                f = &g;
                break;
            }
        if (!f) throw Error(std::string("vault schema: no field ") + x.cls + "." + x.field);
        Filter flt;
        for (const auto& rw : sc.rows.at(hash(x.ref_class))) flt.rows.insert(rw.id);
        flt.off = x.key_offset;
        filter_[{cid, f->key}] = flt;
    }
}

std::vector<uint64_t> VaultSource::class_collections(uint64_t cid) const {
    std::vector<uint64_t> out;
    for (const auto& rw : schema.rows.at(cid)) out.push_back(rw.id);
    return out;
}

uint64_t VaultSource::parent(uint64_t cid, uint64_t kid) const {
    auto it = parent_.find({cid, kid});
    if (it == parent_.end()) throw Error("vault source: no schema row " + names(cid) + "/" + names(kid));
    return it->second;
}

const Field* VaultSource::retail_field(uint64_t cid, uint64_t key) const {
    auto it = rf_.find({cid, key});
    return it == rf_.end() ? nullptr : &it->second;
}

std::vector<uint8_t> VaultSource::filter_array(uint64_t cid, uint64_t kid, uint64_t key, const std::vector<uint8_t>& raw) {
    auto it = filter_.find({cid, key});
    if (it == filter_.end()) return raw;
    const Filter& flt = it->second;
    if (raw.size() < 8) throw Error("vault source: short array");
    const uint16_t alloc = sk8::be16(&raw[0]), count = sk8::be16(&raw[2]), esize = sk8::be16(&raw[4]), enc = sk8::be16(&raw[6]);
    if ((enc & 0x8000) || alloc != count) throw Error("vault source: array header");
    std::vector<uint8_t> keep;
    int kept = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const size_t a = 8 + size_t(i) * esize;
        if (a + esize > raw.size() || flt.off + 8 > esize) throw Error("vault source: array element past the end");
        if (flt.rows.count(sk8::be64(&raw[a + flt.off]))) {
            keep.insert(keep.end(), raw.begin() + a, raw.begin() + a + esize);
            ++kept;
        }
    }
    if (kept != count)
        filtered_.insert(std::make_tuple(schema.cls(cid).name, names(kid), names(key), int(count), kept));
    std::vector<uint8_t> out(8);
    sk8::put_be16(&out[0], uint16_t(kept));
    sk8::put_be16(&out[2], uint16_t(kept));
    sk8::put_be16(&out[4], esize);
    sk8::put_be16(&out[6], enc);
    out.insert(out.end(), keep.begin(), keep.end());
    return out;
}

s3vault::RawValue VaultSource::raw_value(uint64_t cid, uint64_t kid, const Field& f) {
    const Field* g = retail_field(cid, f.key);
    if (!g) return s3vault::RawValue();
    s3vault::RawValue v = r->raw_value(cid, kid, *g);
    if (!v.found || !filter_.count({cid, f.key}) || v.source != s3vault::RawValue::kEntry || !v.has_bytes) return v;
    uint64_t owner = 0;
    for (uint64_t cur = kid; cur;) {
        const s3vault::CollectionHeader h = r->collection_header(cid, cur);
        if (h.entry(f.key)) {
            owner = cur;
            break;
        }
        cur = h.parent;
    }
    v.bytes = filter_array(cid, owner, f.key, v.bytes);
    return v;
}

const s3vault::Row& VaultSource::row(uint64_t cid, uint64_t kid) {
    auto it = rows_.find({cid, kid});
    if (it != rows_.end()) return it->second;
    s3vault::Row rr = s3vault::decompile_row(*r, cid, kid);
    std::vector<s3vault::RowEntry> keep;
    for (s3vault::RowEntry& e : rr.entries) {
        if (!retail_field(cid, e.key)) continue;
        if (filter_.count({cid, e.key})) {
            if (!e.value.strings.empty() || !e.value.inner.empty())
                throw Error("vault source: text in a filtered array");
            s3vault::Value nv;
            nv.raw = filter_array(cid, kid, e.key, e.value.raw);
            e.value = nv;
        }
        keep.push_back(std::move(e));
    }
    rr.entries = std::move(keep);
    std::vector<uint64_t> types;
    for (uint64_t t : rr.types)
        if (type_names_.count(t)) types.push_back(t);
    rr.types = types;
    const uint32_t lay = schema.cls(cid).layout;
    if (lay && rr.has_layout) {
        std::vector<const Field*> lf;
        for (const Field& f : schema.fields.at(cid))
            if (f.flags & 0x2) lf.push_back(&f);
        bool same = rr.layout.raw.size() == lay;
        for (const Field* f : lf) {
            const Field* g = retail_field(cid, f->key);
            if (!g || g->offset != f->offset) same = false;
        }
        if (!same) {
            s3vault::Value nv;
            nv.raw.assign(lay, 0);
            for (const Field* f : lf) {
                const Field* g = retail_field(cid, f->key);
                if (!g || !(g->flags & 0x2)) continue;
                if (size_t(g->offset) + g->size > rr.layout.raw.size() || size_t(f->offset) + f->size > lay || f->size != g->size)
                    throw Error("vault source: layout field " + f->name + " out of range");
                std::copy(rr.layout.raw.begin() + g->offset, rr.layout.raw.begin() + g->offset + g->size,
                          nv.raw.begin() + f->offset);
                const int64_t d = int64_t(f->offset) - int64_t(g->offset);
                for (const auto& s : rr.layout.strings)
                    if (g->offset <= s.first && s.first < uint32_t(g->offset) + g->size)
                        nv.strings.push_back({uint32_t(s.first + d), s.second});
                for (const auto& s : rr.layout.inner)
                    if (g->offset <= std::get<0>(s) && std::get<0>(s) < uint32_t(g->offset) + g->size)
                        nv.inner.push_back(std::make_tuple(uint32_t(std::get<0>(s) + d), std::get<1>(s), std::get<2>(s)));
            }
            if (!rr.layout.blobs.empty()) throw Error("vault source: blobs in a moved layout");
            rr.layout = nv;
        }
    } else if (lay) {
        rr.has_layout = false;
        rr.layout = s3vault::Value();
    }
    return rows_.emplace(std::make_pair(cid, kid), std::move(rr)).first->second;
}

std::vector<std::string> VaultSource::report() const {
    std::vector<std::string> L;
    L.push_back(strf("schema fields without a retail value (no entry written, accessor returns the default): %d",
                     int(missing_.size())));
    for (const auto& m : missing_) L.push_back("  " + m.first + "." + m.second);
    L.push_back(strf("arrays filtered (REFSPEC_ARRAY_FILTER): %d", int(filtered_.size())));
    for (const auto& x : filtered_)
        L.push_back(strf("  %s/%s.%s: retail %d elements -> %d", std::get<0>(x).c_str(), std::get<1>(x).c_str(),
                         std::get<2>(x).c_str(), std::get<3>(x), std::get<4>(x)));
    return L;
}

} // namespace offboard_conv
