// Whole-tree driver: classify every file, convert arenas, rewrite archives, streams and tables.
#include "sk8conv/tree.h"

#include "sk8conv/big.h"
#include "sk8conv/convert.h"
#include "sk8conv/fileconv.h"
#include "sk8conv/io.h"
#include "sk8conv/refpack.h"
#include "sk8conv/typedesc.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <filesystem>
#include <map>
#include <mutex>
#include <numeric>
#include <set>
#include <thread>

namespace fs = std::filesystem;

namespace sk8 {

namespace {

const char kFormatVersion[] = "sk8tree-2";   // 2: Ipod_Stream.mus header fix (music player mute), every import is redone

uint64_t fnv64(const uint8_t* p, size_t n) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 0x100000001B3ull;
    }
    return h;
}
uint64_t fnv64(const std::vector<uint8_t>& v) { return fnv64(v.data(), v.size()); }

double now_s() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

std::string norm_key(std::string s) {
    for (char& c : s) c = c == '\\' ? '/' : (c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c);
    return s;
}

fs::path upath(const std::string& s) { return fs::u8path(s); }

int64_t mtime_of(const std::string& path) { return file_mtime(path); }   // also inside a mounted image

struct Cancelled : Error {
    Cancelled() : Error("cancelled") {}
};

void rename_into(const std::string& tmp, const std::string& dst) {
    std::error_code ec;
    fs::rename(upath(tmp), upath(dst), ec);
    if (ec) {
        fs::remove(upath(dst), ec);
        fs::rename(upath(tmp), upath(dst), ec);
        if (ec) throw Error("cannot rename into " + dst);
    }
}

// ------------------------------------------------------------------ progress

class Meter {
public:
    Meter(TreeProgressFn fn, uint64_t files, uint64_t bytes, const std::atomic<bool>* cancel)
        : fn_(std::move(fn)), cancel_(cancel), t0_(now_s()) {
        p_.files_total = files;
        p_.bytes_total = bytes;
    }
    void bytes(uint64_t n, const std::string& item) {
        if (cancelled()) throw Cancelled();     // inside an archive / stream: stop at this member
        std::lock_guard<std::mutex> g(m_);
        p_.bytes_done += n;
        p_.current = item;
        emit(false);
    }
    bool cancelled() const { return cancel_ && cancel_->load(); }
    void phase(const char* name) {
        std::lock_guard<std::mutex> g(m_);
        p_.phase = name;
        emit(true);
    }
    // per-item bookkeeping after an item: never throws
    void bytes_after(uint64_t n, const std::string& item) {
        std::lock_guard<std::mutex> g(m_);
        p_.bytes_done += n;
        p_.current = item;
        emit(false);
    }
    uint64_t done() {
        std::lock_guard<std::mutex> g(m_);
        return p_.bytes_done;
    }
    void file_done(const std::string& item) {
        std::lock_guard<std::mutex> g(m_);
        ++p_.files_done;
        p_.current = item;
        emit(true);
    }
private:
    void emit(bool force) {
        if (!fn_) return;
        const double t = now_s();
        if (!force && t - last_ < 0.1) return;
        last_ = t;
        p_.elapsed_s = t - t0_;
        p_.eta_s = (p_.bytes_done && p_.elapsed_s > 1.0)
                       ? p_.elapsed_s * double(p_.bytes_total - std::min(p_.bytes_total, p_.bytes_done)) / double(p_.bytes_done)
                       : -1.0;
        fn_(p_);
    }
    TreeProgressFn fn_;
    const std::atomic<bool>* cancel_ = nullptr;
    std::mutex m_;
    TreeProgress p_;
    double t0_, last_ = 0;
};

// ------------------------------------------------------------------ descriptors of converted arenas

struct ArenaRecord {
    ResDesc desc;          // PC descriptor of what was written
    uint32_t size = 0;     // bytes of the written arena
    bool converted = false;
    bool ambiguous = false;
};

class Registry {
public:
    void put(const std::string& key, const ArenaRecord& r) {
        std::lock_guard<std::mutex> g(m_);
        auto it = map_.find(key);
        if (it == map_.end()) map_[key] = r;
        else if (it->second.desc != r.desc || it->second.size != r.size || it->second.converted != r.converted)
            it->second.ambiguous = true;
        cv_.notify_all();
    }
    bool get(const std::string& key, ArenaRecord* r) {
        std::lock_guard<std::mutex> g(m_);
        auto it = map_.find(key);
        if (it == map_.end()) return false;
        *r = it->second;
        return true;
    }
    // blocks until `pred` holds (re-checked whenever an entry is added)
    void wait(const std::function<bool()>& pred) {
        std::unique_lock<std::mutex> g(m_);
        cv_.wait(g, [&] { return pred(); });
    }
    void notify() {
        { std::lock_guard<std::mutex> g(m_); }      // a waiter is either before its check or asleep
        cv_.notify_all();
    }
private:
    std::mutex m_;
    std::condition_variable cv_;
    std::map<std::string, ArenaRecord> map_;
};

// Keys an arena is registered under: its name as stored, and the part from "data/" on (the TOCs
// name arenas "data\content\..." while the loose files sit under "content/data/content/...").
std::vector<std::string> keys_of(const std::string& name) {
    std::vector<std::string> k{norm_key(name)};
    const size_t d = k[0].find("/data/");
    if (d != std::string::npos) k.push_back(k[0].substr(d + 1));
    return k;
}

// ------------------------------------------------------------------ report

struct Tally {
    uint64_t count = 0, bytes = 0;
};

struct Report {
    std::mutex m;
    std::map<std::string, Tally> pending;        // "reason [ext]" -> files / members
    std::map<std::string, Tally> copied, dropped;
    std::map<std::string, Tally> converted;      // registered non-arena formats (fileconv.h)
    std::map<std::string, Tally> blockers;       // arena blockers: type + reason
    Tally arenas_ok, arenas_failed, tocs_ok, tocs_failed;
    uint64_t containers_complete = 0, containers_incomplete = 0, skipped = 0, failures = 0, verified = 0;
    uint64_t written_bytes = 0;
    uint64_t extracted_dropped = 0;              // loose copies of archive members, left out (TreeJob::run)
    std::set<std::string> extracted_from;
    bool cancelled = false;
    std::vector<std::string> errors, notes;
    void add(std::map<std::string, Tally>& m, const std::string& k, uint64_t bytes) {
        Tally& t = m[k];
        ++t.count;
        t.bytes += bytes;
    }
    void fail(const std::string& s) {
        std::lock_guard<std::mutex> g(m);
        ++failures;
        if (errors.size() < 60) errors.push_back(s);
    }
    void note(const std::string& s) {
        std::lock_guard<std::mutex> g(m);
        if (notes.size() < 60) notes.push_back(s);
    }
};

std::string pending_key(const Classification& c, const std::string& name) {
    std::string e = ext_of(name);
    return strf("%-6s %s", e.empty() ? "(none)" : e.c_str(), c.reason);
}

// ------------------------------------------------------------------ state (resume)

struct State {
    std::string stamp;
    uint64_t in_size = 0;
    int64_t in_mtime = 0;
    bool complete = false;
    std::vector<std::pair<std::string, ArenaRecord>> arenas;
    std::vector<std::string> outputs;
};

std::string state_text(const State& s) {
    std::string t = "stamp\t" + s.stamp + "\n";
    t += strf("input\t%llu\t%lld\n", (unsigned long long)s.in_size, (long long)s.in_mtime);
    t += strf("complete\t%d\n", int(s.complete));
    for (const std::string& o : s.outputs) t += "output\t" + o + "\n";
    for (const auto& a : s.arenas) {
        t += strf("arena\t%s\t%u\t%d\t%u", a.first.c_str(), a.second.size, int(a.second.converted), a.second.desc.n);
        for (unsigned i = 0; i < a.second.desc.n; ++i) t += strf("\t%u\t%u", a.second.desc.size[i], a.second.desc.align[i]);
        t += "\n";
    }
    return t;
}

bool read_state(const std::string& path, State* s) {
    if (!file_exists(path)) return false;
    std::vector<uint8_t> raw = read_file(path);
    std::string text(raw.begin(), raw.end());
    size_t pos = 0;
    while (pos < text.size()) {
        size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        std::vector<std::string> f;
        size_t a = 0;
        for (;;) {
            size_t t = line.find('\t', a);
            f.push_back(line.substr(a, t == std::string::npos ? std::string::npos : t - a));
            if (t == std::string::npos) break;
            a = t + 1;
        }
        if (f[0] == "stamp" && f.size() == 2) s->stamp = f[1];
        else if (f[0] == "input" && f.size() == 3) {
            s->in_size = strtoull(f[1].c_str(), nullptr, 10);
            s->in_mtime = strtoll(f[2].c_str(), nullptr, 10);
        } else if (f[0] == "complete" && f.size() == 2) s->complete = f[1] == "1";
        else if (f[0] == "output" && f.size() == 2) s->outputs.push_back(f[1]);
        else if (f[0] == "arena" && f.size() >= 5) {
            ArenaRecord r;
            r.size = uint32_t(strtoul(f[2].c_str(), nullptr, 10));
            r.converted = f[3] == "1";
            r.desc.n = unsigned(strtoul(f[4].c_str(), nullptr, 10));
            if (r.desc.n > kMaxResources || f.size() != 5 + 2 * r.desc.n) return false;
            for (unsigned i = 0; i < r.desc.n; ++i) {
                r.desc.size[i] = uint32_t(strtoul(f[5 + 2 * i].c_str(), nullptr, 10));
                r.desc.align[i] = uint32_t(strtoul(f[6 + 2 * i].c_str(), nullptr, 10));
            }
            s->arenas.push_back({f[1], r});
        }
    }
    return true;
}

// ------------------------------------------------------------------ one arena

struct ArenaOut {
    bool ok = false;
    std::vector<uint8_t> data;     // PC arena when ok, else the input (carried over)
    ArenaRecord rec;
    std::vector<TypeIssue> issues;
    std::string error;
};

ArenaOut convert_one_arena(std::vector<uint8_t> in) {
    ArenaOut o;
    ArenaConvertResult r = convert_arena(in.data(), in.size(), target_pc());
    if (r.ok) {
        o.ok = true;
        o.data = std::move(r.out);
        Arena a = Arena::parse(o.data.data(), o.data.size());
        if (a.target != &target_pc()) throw Error("converted arena is not RW4w32 (4 classes)");
        o.rec.desc = arena_descriptor(a);
        o.rec.converted = true;
    } else {
        o.issues = std::move(r.issues);
        o.error = std::move(r.error);
        o.data = std::move(in);
        try {
            Arena a = Arena::parse(o.data.data(), o.data.size());
            o.rec.desc = descriptor_xb2_to_pc(arena_descriptor(a));
        } catch (const std::exception&) {
            o.rec.desc.n = 0;
        }
    }
    o.rec.size = uint32_t(o.data.size());
    return o;
}

void tally_arena(Report& rep, const ArenaOut& a, const std::string& path) {
    std::lock_guard<std::mutex> g(rep.m);
    if (a.ok) {
        ++rep.arenas_ok.count;
        rep.arenas_ok.bytes += a.data.size();
        return;
    }
    ++rep.arenas_failed.count;
    rep.arenas_failed.bytes += a.data.size();
    for (const TypeIssue& i : a.issues) rep.add(rep.blockers, strf("0x%08X %-34s %s", i.type_id, rw_type_name(i.type_id), i.what.c_str()), 0);
    if (!a.error.empty()) {
        rep.add(rep.blockers, "error: " + a.error.substr(0, 120), 0);
        if (rep.errors.size() < 60) rep.notes.push_back(path + ": " + a.error);
    }
}

// ------------------------------------------------------------------ ATOC tables

// assman::FilenameToAssetID of a base name that is not "0x<hex>": rw::RwHash64String (FNV-1, 64-bit:
// multiply, then xor) of the whole name, extension included (assetutil.cpp).
uint64_t asset_name_id(const std::string& base) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (unsigned char c : base) {
        h *= 0x100000001B3ull;
        h ^= c;
    }
    return h;
}

std::string base_name(const std::string& path) {
    const size_t k = path.find_last_of("\\/");
    return k == std::string::npos ? path : path.substr(k + 1);
}

// Rewrites an Xbox ATOC (.toc / .xst) for PC: little-endian, 4-class descriptors and sizes of
// the arenas as written, ".rx2" -> ".rw4" in the name table. `lookup` gives the written arena of
// an entry (by name or id). Returns false (and the reason) when an entry has no written arena.
// Classes of a big-endian ATOC: 5 (Xbox, 64-byte entries) or 6 (PS3, 72-byte entries), from the entry size the
// table's layout implies (the name table offset, or the file size without one).
unsigned atoc_classes(const std::vector<uint8_t>& in) {
    if (in.size() < 0x18) throw Error("ATOC too short");
    const uint32_t num = be32(&in[0x10]), names = be32(&in[0x14]);
    for (unsigned c : {5u, 6u}) {
        const uint64_t end = 0x18 + uint64_t(num) * asset_map_entry_size(c);
        if (names ? end == names : end == in.size()) return c;
    }
    return file_conv_config().platform == SourcePlatform::PS3 ? 6 : 5;
}

// Rebuilds the name table with every arena extension of the source (".rx2", PS3 ".psg" / ".rps3") replaced by
// ".rw4" (the name the PC game builds, ASSMANEX_ARENA_EXT); entries that shared a string still share it. Used
// when a rename changes the length (".rps3"); the end of the table keeps its alignment.
void rename_atoc_arenas(AssetMap& t) {
    if (!t.names) return;
    std::vector<uint32_t> offs;
    for (const AssetMapEntry& e : t.entries) offs.push_back(e.name);
    std::sort(offs.begin(), offs.end());
    offs.erase(std::unique(offs.begin(), offs.end()), offs.end());
    std::map<uint32_t, uint32_t> moved;      // old offset -> new offset
    std::vector<uint8_t> nt;
    for (uint32_t o : offs) {
        if (o >= t.trailer.size()) continue;
        const char* s = reinterpret_cast<const char*>(t.trailer.data()) + o;
        std::string n(s, strnlen(s, t.trailer.size() - o));
        const std::string e = ext_of(n);
        if (e == ".rx2" || e == ".psg" || e == ".rps3") n = n.substr(0, n.size() - e.size()) + ".rw4";
        moved[o] = uint32_t(nt.size());
        nt.insert(nt.end(), n.begin(), n.end());
        nt.push_back(0);
    }
    unsigned align = 1;
    while (align < 16 && t.trailer.size() % (align * 2) == 0) align *= 2;
    for (AssetMapEntry& e : t.entries)
        if (moved.count(e.name)) e.name = moved[e.name];
    while (nt.size() % align) nt.push_back(0);
    t.trailer = std::move(nt);
}

bool convert_asset_map(const std::vector<uint8_t>& in, std::vector<uint8_t>* out, std::string* why,
                       const std::function<bool(const AssetMap&, const AssetMapEntry&, ArenaRecord*)>& lookup) {
    const unsigned classes = atoc_classes(in);
    AssetMap t = AssetMap::parse(in.data(), in.size(), kBig, classes);
    if (t.build(kBig, classes) != in) throw Error("ATOC does not rebuild byte for byte");
    bool complete = true;
    for (AssetMapEntry& e : t.entries) {
        ArenaRecord r;
        if (e.type != kAssetTypeArena) {
            e.desc = descriptor_xb2_to_pc(e.desc);
            continue;
        }
        if (!lookup(t, e, &r) || r.ambiguous || r.desc.n != 4) {
            if (complete && why) *why = strf("no written arena for entry %016llX '%s'", (unsigned long long)e.id, t.name_of(e).c_str());
            complete = false;
            e.desc = descriptor_xb2_to_pc(e.desc);
            continue;
        }
        if (!r.converted) {
            if (complete && why) *why = strf("arena of entry '%s' is not converted", t.name_of(e).c_str());
            complete = false;
        }
        e.size = r.size;
        e.desc = r.desc;
    }
    // An entry's id is FilenameToAssetID of its name. Renaming ".rx2" -> ".rw4" changes the name the
    // game builds (ASSMANEX_ARENA_EXT), so ids that were the hash of the old name are re-hashed.
    std::vector<std::string> old_names(t.entries.size());
    for (size_t i = 0; i < t.entries.size(); ++i) old_names[i] = t.name_of(t.entries[i]);
    bool same_length = true;
    for (const std::string& n : old_names)
        if (ext_of(n) == ".rps3") same_length = false;
    if (same_length) {
        // ".rx2" / ".psg" -> ".rw4" in place (the Xbox output is what it always was)
        for (size_t i = 0; i + 5 <= t.trailer.size(); ++i) {
            uint8_t* q = &t.trailer[i];
            const bool rx2 = q[0] == '.' && (q[1] | 0x20) == 'r' && (q[2] | 0x20) == 'x' && q[3] == '2' && q[4] == 0;
            const bool psg = q[0] == '.' && (q[1] | 0x20) == 'p' && (q[2] | 0x20) == 's' && (q[3] | 0x20) == 'g' && q[4] == 0;
            if (rx2 || psg) {
                q[1] = 'r';
                q[2] = 'w';
                q[3] = '4';
            }
        }
    } else {
        rename_atoc_arenas(t);
    }
    // PS3 tables name their arenas with '/', the Xbox ones (what the game opens) with '\\'
    if (file_conv_config().platform == SourcePlatform::PS3)
        for (uint8_t& ch : t.trailer)
            if (ch == '/') ch = '\\';
    for (size_t i = 0; i < t.entries.size(); ++i) {
        AssetMapEntry& e = t.entries[i];
        const std::string before = base_name(old_names[i]), after = base_name(t.name_of(e));
        if (before != after && e.id == asset_name_id(before)) e.id = asset_name_id(after);
    }
    *out = t.build(kLittle, 4);
    return complete;
}

// ------------------------------------------------------------------ registered non-arena formats

FileConvResult run_file_format(const Classification& c, const std::string& rel, const std::vector<uint8_t>& data,
                               SiblingReader sibling) {
    FileConvResult r;
    if (!c.format) {
        r.why = "no format";
        return r;
    }
    try {
        FileConvInput in;
        in.rel = rel;
        in.data = &data;
        in.sibling = std::move(sibling);
        r = c.format->convert(in);
    } catch (const std::exception& e) {
        r = FileConvResult();
        r.why = std::string("error: ") + e.what();
    }
    if (r.status != FileConvResult::Converted) r.out.clear();
    return r;
}

std::string format_key(const Classification& c, const std::string& name, const FileConvResult& r) {
    return pending_key(c, name) + (r.why.empty() ? "" : " [" + r.why.substr(0, 100) + "]");
}

// ------------------------------------------------------------------ the job

struct Plan {
    std::string rel;
    uint64_t size = 0;
    Classification cls{ItemKind::Pending, ""};
    std::vector<std::string> companions;       // rel paths of .bh / stream tables
    bool has_toc = false;                      // archive with an ATOC member: written last
};

class TreeJob {
public:
    TreeJob(const std::string& in, const std::string& out, const TreeOptions& o)
        : in_(in), out_(out), opt_(o), stamp_(converter_stamp()) {}
    TreeReport run();

private:
    std::string in_path(const std::string& rel) const { return path_join(in_, rel); }
    std::string out_path(const std::string& rel) const { return path_join(out_, rel); }
    std::string state_path(const std::string& rel) const { return path_join(path_join(out_, ".sk8convert"), rel + ".state"); }
    bool up_to_date(const Plan& p);
    void save_state(const Plan& p, bool complete, const std::vector<std::string>& outputs,
                    const std::vector<std::pair<std::string, ArenaRecord>>& arenas);
    void do_loose(const Plan& p);
    void do_big(const Plan& p);
    void do_stream(const Plan& p);
    uint64_t input_bytes(const Plan& p) const {
        uint64_t b = p.size;
        for (const std::string& c : p.companions)
            for (const Plan& q : all_)
                if (q.rel == c) b += q.size;
        return b;
    }

    std::string in_, out_;
    TreeOptions opt_;
    std::string stamp_;
    std::vector<Plan> all_;
    Registry reg_;
    Report rep_;
    std::unique_ptr<Meter> meter_;
};

bool TreeJob::up_to_date(const Plan& p) {
    if (opt_.force) return false;
    State s;
    try {
        if (!read_state(state_path(p.rel), &s)) return false;
    } catch (const std::exception&) {
        return false;
    }
    if (s.stamp != stamp_ || s.in_size != p.size || s.in_mtime != mtime_of(in_path(p.rel)) || !s.complete) return false;
    for (const std::string& o : s.outputs)
        if (!file_exists(out_path(o))) return false;
    for (const auto& a : s.arenas)
        for (const std::string& k : keys_of(a.first)) reg_.put(k, a.second);
    return true;
}

void TreeJob::save_state(const Plan& p, bool complete, const std::vector<std::string>& outputs,
                         const std::vector<std::pair<std::string, ArenaRecord>>& arenas) {
    State s;
    s.stamp = stamp_;
    s.in_size = p.size;
    s.in_mtime = mtime_of(in_path(p.rel));
    s.complete = complete;
    s.outputs = outputs;
    s.arenas = arenas;
    write_text(state_path(p.rel), state_text(s));
}

void TreeJob::do_loose(const Plan& p) {
    const std::string name = pc_output_name(p.rel);
    switch (p.cls.kind) {
    case ItemKind::Arena: {
        ArenaOut a = convert_one_arena(read_file(in_path(p.rel)));
        tally_arena(rep_, a, p.rel);
        for (const std::string& k : keys_of(p.rel)) reg_.put(k, a.rec);
        if (!a.ok) {
            // not written: a big-endian arena never passes through as a loose file
            std::lock_guard<std::mutex> g(rep_.m);
            rep_.add(rep_.pending, "arena  not convertible yet (undescribed types): not written", p.size);
            return;
        }
        if (opt_.verify) {
            Arena b = Arena::parse(a.data.data(), a.data.size());
            if (arena_descriptor(b) != a.rec.desc) rep_.fail(p.rel + ": re-read descriptor differs");
        }
        write_file(out_path(name), a.data);
        save_state(p, true, {name}, {{p.rel, a.rec}});
        std::lock_guard<std::mutex> g(rep_.m);
        rep_.written_bytes += a.data.size();
        return;
    }
    case ItemKind::Copy: {
        copy_file_to(in_path(p.rel), out_path(name));   // also out of a mounted disc image
        save_state(p, true, {name}, {});
        std::lock_guard<std::mutex> g(rep_.m);
        rep_.add(rep_.copied, pending_key(p.cls, p.rel), p.size);
        rep_.written_bytes += p.size;
        return;
    }
    case ItemKind::Toc: {
        std::vector<uint8_t> out;
        std::string why;
        bool ok = convert_asset_map(read_file(in_path(p.rel)), &out, &why,
                                    [&](const AssetMap& t, const AssetMapEntry& e, ArenaRecord* r) {
                                        return reg_.get(norm_key(t.name_of(e)), r);
                                    });
        write_file(out_path(name), out);
        save_state(p, ok, {name}, {});
        std::lock_guard<std::mutex> g(rep_.m);
        if (ok) ++rep_.tocs_ok.count;
        else {
            ++rep_.tocs_failed.count;
            rep_.notes.push_back(p.rel + ": " + why);
        }
        return;
    }
    case ItemKind::Convert: {
        FileConvResult r = run_file_format(p.cls, p.rel, read_file(in_path(p.rel)),
                                           [&](const std::string& n, std::vector<uint8_t>* d) {
                                               const std::string q = path_join(in_, n);
                                               if (!file_exists(q)) return false;
                                               *d = read_file(q);
                                               return true;
                                           });
        if (r.status != FileConvResult::Converted) {
            // not written: big-endian content never passes through as a loose file
            std::lock_guard<std::mutex> g(rep_.m);
            rep_.add(rep_.pending, format_key(p.cls, p.rel, r) + " (not written)", p.size);
            return;
        }
        write_file(out_path(name), r.out);
        save_state(p, true, {name}, {});
        std::lock_guard<std::mutex> g(rep_.m);
        rep_.add(rep_.converted, pending_key(p.cls, p.rel), p.size);
        rep_.written_bytes += r.out.size();
        return;
    }
    default: {
        std::lock_guard<std::mutex> g(rep_.m);
        rep_.add(p.cls.kind == ItemKind::Drop ? rep_.dropped : rep_.pending, pending_key(p.cls, p.rel), p.size);
        return;
    }
    }
}

// ---- .big

void TreeJob::do_big(const Plan& p) {
    BigArchive a;
    a.open(in_path(p.rel));
    const size_t n = a.entries.size();
    struct Member {
        Classification cls{ItemKind::Pending, ""};
        bool keep = true;
    };
    std::vector<Member> mem(n);
    bool any_output = false;
    parallel_for(n, opt_.threads, [&](size_t i, unsigned) {
        // classify on the decompressed head (first 64 bytes)
        std::vector<uint8_t> head;
        if (a.entries[i].compressed) {
            std::vector<uint8_t> s = a.read_stored(i), full;
            // compressed heads need a full decode; members are small enough
            refpack_decompress(s.data(), s.size(), full);
            head.assign(full.begin(), full.begin() + std::min<size_t>(64, full.size()));
        } else {
            head = a.read_head(i, 64);
        }
        mem[i].cls = classify(a.entries[i].name, head.data(), head.size());
        // nested archives exist only in the audio archives (speech headers, NIS): their members are converted in
        // place (convert_nested_big), the archive keeps its layout
        if (mem[i].cls.kind == ItemKind::Big) mem[i].cls = {ItemKind::Copy, "nested audio archive (speech headers / NIS): members converted in place"};
        if (mem[i].cls.kind == ItemKind::Drop) mem[i].keep = false;
    });
    for (size_t i = 0; i < n; ++i)
        if (mem[i].cls.kind == ItemKind::Arena || mem[i].cls.kind == ItemKind::Copy || mem[i].cls.kind == ItemKind::Toc ||
            mem[i].cls.kind == ItemKind::Convert)
            any_output = true;
    if (!any_output) {
        // nothing in it is handled yet (audio banks): the archive is pending as a whole
        std::lock_guard<std::mutex> g(rep_.m);
        for (size_t i = 0; i < n; ++i)
            rep_.add(mem[i].keep ? rep_.pending : rep_.dropped, pending_key(mem[i].cls, a.entries[i].name), a.entries[i].size);
        rep_.add(rep_.pending, "(archive) nothing in it is convertible yet: not written", p.size);
        return;
    }

    std::vector<uint32_t> keep_idx;
    for (size_t i = 0; i < n; ++i) {
        if (mem[i].keep) keep_idx.push_back(uint32_t(i));
        else {
            std::lock_guard<std::mutex> g(rep_.m);
            rep_.add(rep_.dropped, pending_key(mem[i].cls, a.entries[i].name) + " (left out of its archive)", a.entries[i].size);
        }
    }
    std::vector<std::string> names;
    // PS3 archives name members with '/', the Xbox ones (and the paths the game hashes / looks up) with '\\'
    const bool ps3_names = file_conv_config().platform == SourcePlatform::PS3;
    for (uint32_t i : keep_idx) {
        std::string nm = pc_output_name(a.entries[i].name);
        if (ps3_names)
            for (char& ch : nm)
                if (ch == '/') ch = '\\';
        names.push_back(nm);
    }
    // data in the original order, ATOC members last (they need the descriptors of the others)
    std::vector<uint32_t> order(keep_idx.size());
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(), [&](uint32_t x, uint32_t y) {
        const bool tx = mem[keep_idx[x]].cls.kind == ItemKind::Toc, ty = mem[keep_idx[y]].cls.kind == ItemKind::Toc;
        if (tx != ty) return ty;
        return a.entries[keep_idx[x]].offset < a.entries[keep_idx[y]].offset;
    });

    std::atomic<uint32_t> arenas_left{0};
    for (uint32_t i : keep_idx) arenas_left += mem[i].cls.kind == ItemKind::Arena;
    std::vector<uint64_t> hash(keep_idx.size(), 0);
    std::vector<uint32_t> usize(keep_idx.size(), 0);
    std::vector<std::pair<std::string, ArenaRecord>> arenas;
    std::mutex am;
    std::atomic<bool> complete{true};

    BigWriteOptions wo;
    memcpy(wo.type, a.type, 5);
    wo.data_align = a.data_align;
    wo.trailer = a.trailer;
    wo.fix_trailer_flag = true;
    wo.tail = a.tail;
    wo.threads = opt_.threads;
    wo.compress = false;              // members are packed here, per their original form
    wo.data_order = order;
    wo.bh_entry_endian = kLittle;

    const std::string out_big = pc_output_name(p.rel);
    const std::string tmp = out_path(out_big) + ".tmp";
    BigWriteResult wr;
    {
        FileSink sink(tmp);
        wr = write_big(sink, names, [&](size_t k) -> BigMember {
            const uint32_t i = keep_idx[k];
            const BigEntry& e = a.entries[i];
            const Member& m = mem[i];
            BigMember out;
            out.name = names[k];
            std::vector<uint8_t> data;
            bool changed = true;
            switch (m.cls.kind) {
            case ItemKind::Arena: {
                struct Done {
                    std::atomic<uint32_t>& left;
                    Registry& reg;
                    ~Done() {
                        --left;
                        reg.notify();
                    }
                } done{arenas_left, reg_};
                ArenaOut ar = convert_one_arena(a.read(i));
                tally_arena(rep_, ar, p.rel + ":" + e.name);
                if (!ar.ok) complete = false;
                {
                    std::lock_guard<std::mutex> g(am);
                    arenas.push_back({e.name, ar.rec});
                }
                for (const std::string& key : keys_of(e.name)) reg_.put(key, ar.rec);
                changed = ar.ok;
                data = std::move(ar.data);
                break;
            }
            case ItemKind::Toc: {
                // every arena of this archive first (they sort before the tables)
                reg_.wait([&] { return arenas_left.load() == 0; });
                std::string why;
                std::vector<uint8_t> conv;
                bool ok = convert_asset_map(a.read(i), &conv, &why, [&](const AssetMap& t, const AssetMapEntry& en, ArenaRecord* r) {
                    return reg_.get(norm_key(t.name_of(en)), r);
                });
                {
                    std::lock_guard<std::mutex> g(rep_.m);
                    if (ok) ++rep_.tocs_ok.count;
                    else {
                        ++rep_.tocs_failed.count;
                        if (rep_.notes.size() < 60) rep_.notes.push_back(p.rel + ":" + e.name + ": " + why);
                    }
                }
                if (!ok) complete = false;
                data = std::move(conv);
                break;
            }
            case ItemKind::Convert: {
                FileConvResult r = run_file_format(m.cls, e.name, a.read(i), [&](const std::string& nm, std::vector<uint8_t>* d) {
                    for (size_t j = 0; j < n; ++j)
                        if (lower(a.entries[j].name) == lower(nm)) {
                            *d = a.read(j);
                            return true;
                        }
                    return false;
                });
                std::lock_guard<std::mutex> g(rep_.m);
                if (r.status == FileConvResult::Converted) {
                    rep_.add(rep_.converted, pending_key(m.cls, e.name), e.size);
                    data = std::move(r.out);
                } else {
                    changed = false;
                    complete = false;
                    rep_.add(rep_.pending, format_key(m.cls, e.name, r) + " (carried over unconverted inside its archive)", e.size);
                }
                break;
            }
            case ItemKind::Copy:
                changed = false;
                if (ext_of(e.name) == ".big") {
                    std::vector<uint8_t> conv;
                    std::string why;
                    bool any = false;
                    const bool ok = convert_nested_big(a.read(i), &conv, &any, &why);
                    std::lock_guard<std::mutex> g(rep_.m);
                    if (!ok) {
                        complete = false;
                        rep_.add(rep_.pending, "nested archive [" + why.substr(0, 100) + "] (carried over unconverted inside its archive)", e.size);
                        break;
                    }
                    if (any) {
                        changed = true;
                        data = std::move(conv);
                        rep_.add(rep_.converted, pending_key(m.cls, e.name), e.size);
                        break;
                    }
                }
                {
                    std::lock_guard<std::mutex> g(rep_.m);
                    rep_.add(rep_.copied, pending_key(m.cls, e.name), e.size);
                }
                break;
            default:
                changed = false;
                complete = false;
                {
                    std::lock_guard<std::mutex> g(rep_.m);
                    rep_.add(rep_.pending, pending_key(m.cls, e.name) + " (carried over unconverted inside its archive)", e.size);
                }
                break;
            }
            if (!changed) {
                // the stored form as it was (exact for copies and carried-over members)
                out.data = a.read_stored(i);
                out.stored = true;
                out.stored_compressed = e.compressed;
                out.unpacked_size = e.size;
                out.offset_zero = e.offset == 0 && e.stored_size == 0;
                if (opt_.verify) {
                    std::vector<uint8_t> u = a.read(i);
                    hash[k] = fnv64(u);
                    usize[k] = uint32_t(u.size());
                }
            } else {
                hash[k] = fnv64(data);
                usize[k] = uint32_t(data.size());
                out.stored = true;
                out.unpacked_size = uint32_t(data.size());
                std::vector<uint8_t> c;
                if (e.compressed || refpack_parse_header(data.data(), data.size(), nullptr)) {
                    refpack_compress(data.data(), data.size(), c, opt_.effort);
                    out.data = std::move(c);
                    out.stored_compressed = true;
                } else {
                    out.data = std::move(data);
                }
            }
            meter_->bytes(e.stored_size, p.rel + ":" + e.name);
            return out;
        }, wo);
        sink.close();
    }
    std::vector<std::string> outputs{out_big};
    std::string bh_rel;
    for (const std::string& c : p.companions)
        if (ext_of(c) == ".bh") bh_rel = c;
    if (!bh_rel.empty()) {
        write_file(out_path(bh_rel), wr.bh.build(kLittle));
        outputs.push_back(bh_rel);
    }
    rename_into(tmp, out_path(out_big));

    if (opt_.verify) {
        BigArchive b;
        b.open(out_path(out_big));
        bool ok = b.entries.size() == names.size();
        if (!ok) rep_.fail(out_big + ": re-read member count differs");
        std::atomic<uint64_t> bad{0};
        parallel_for(ok ? names.size() : 0, opt_.threads, [&](size_t k, unsigned) {
            const BigEntry& e = b.entries[k];
            if (e.name != names[k] || e.offset != wr.entries[k].offset || e.stored_size != wr.entries[k].stored_size) {
                ++bad;
                rep_.fail(out_big + ":" + names[k] + ": re-read table entry differs");
                return;
            }
            std::vector<uint8_t> u = b.read(k);
            if (u.size() != usize[k] || fnv64(u) != hash[k]) {
                ++bad;
                rep_.fail(out_big + ":" + names[k] + ": re-read member differs from the converted data");
                return;
            }
            if (is_arena(u.data(), u.size())) {
                Arena x = Arena::parse(u.data(), u.size());
                ArenaRecord r;
                if (!reg_.get(norm_key(a.entries[keep_idx[k]].name), &r) || r.size != u.size() ||
                    (x.target == &target_pc() ? arena_descriptor(x) : descriptor_xb2_to_pc(arena_descriptor(x))) != r.desc) {
                    ++bad;
                    rep_.fail(out_big + ":" + names[k] + ": re-read arena descriptor differs from the registered one");
                }
            }
            if (ext_of(names[k]) == ".toc" && u.size() >= 4 && memcmp(u.data(), "ATOC", 4) == 0) {
                // every entry against the arena written for it
                AssetMap t = AssetMap::parse(u.data(), u.size(), kLittle, 4);
                for (const AssetMapEntry& en : t.entries) {
                    std::string nm = t.name_of(en);
                    std::string key = norm_key(nm);
                    ArenaRecord r;
                    bool found = false;
                    if (key.size() > 4 && key.compare(key.size() - 4, 4, ".rw4") == 0) {
                        // the source member's name: Xbox .rx2, PS3 .psg / .rps3
                        for (const char* x : {".rx2", ".psg", ".rps3"})
                            if (!found) found = reg_.get(key.substr(0, key.size() - 4) + x, &r);
                    } else {
                        found = reg_.get(key, &r);
                    }
                    if (!found || (r.converted && (r.desc != en.desc || r.size != en.size))) {
                        ++bad;
                        rep_.fail(out_big + ":" + names[k] + ": entry '" + nm + "' does not match its written arena");
                        break;
                    }
                }
            }
        });
        if (!bh_rel.empty()) {
            std::vector<uint8_t> raw = read_file(out_path(bh_rel));
            BhIndex bh = BhIndex::parse(raw.data(), raw.size(), kLittle);
            bool same = bh.entries.size() == b.entries.size();
            for (size_t k = 0; same && k < bh.entries.size(); ++k) {
                const BhEntry& x = bh.entries[k];
                const BigEntry& e = b.entries[k];
                same = x.offset == e.offset && x.stored_size == e.stored_size && x.hash == djb2(e.name) &&
                       (!e.stored_size || x.size == (e.compressed ? e.size : 0u));
            }
            if (!same) rep_.fail(bh_rel + ": re-read .bh does not match the archive");
        }
        std::lock_guard<std::mutex> g(rep_.m);
        if (!bad && ok) ++rep_.verified;
    }
    save_state(p, complete, outputs, arenas);
    std::lock_guard<std::mutex> g(rep_.m);
    if (complete) ++rep_.containers_complete;
    else ++rep_.containers_incomplete;
    rep_.written_bytes += fs::file_size(upath(out_path(out_big)));
}

// ---- .xsf + tables

void TreeJob::do_stream(const Plan& p) {
    // Xbox .xsf + .xsm .xst .xss .xmm, or PS3 .psf + .psm .pst .pss .pmm (docs/ps3_source.md: the same tables,
    // records at 0x100 strides, ATOC entries with 6 classes)
    const bool ps3 = ext_of(p.rel) == ".psf";
    std::map<std::string, std::string> tab;       // ".xsm" -> rel (PS3 tables under their Xbox extension)
    for (const std::string& c : p.companions) {
        std::string e = ext_of(c);
        if (ps3 && e.size() == 4 && e[1] == 'p') e[1] = 'x';
        tab[e] = c;
    }
    if (!tab.count(".xsm")) throw Error(p.rel + ": no .xsm collection map");
    InputFile f;
    f.open(in_path(p.rel));
    XsfFile x = XsfFile::scan(f);
    if (x.trailing_bytes) throw Error(p.rel + ": bytes after the last record");
    std::vector<uint8_t> hdr = f.read_vec(0, x.header_size);
    std::vector<uint8_t> xsm_raw = read_file(in_path(tab[".xsm"]));
    CollectionMap cmap = CollectionMap::parse(xsm_raw.data(), xsm_raw.size(), kBig);
    if (cmap.build(kBig) != xsm_raw) throw Error(tab[".xsm"] + ": does not rebuild byte for byte");
    if (cmap.format != x.format) throw Error(p.rel + ": stream format differs from the collection map's");

    // collections own consecutive records: offset = first record, size = sum of strides
    std::vector<uint32_t> coll_first(cmap.entries.size());
    {
        std::map<uint64_t, size_t> rec_at;
        for (size_t i = 0; i < x.records.size(); ++i) rec_at[x.records[i].record_offset] = i;
        std::vector<uint8_t> used(x.records.size(), 0);
        for (size_t c = 0; c < cmap.entries.size(); ++c) {
            const CollectionMapEntry& ce = cmap.entries[c];
            auto it = rec_at.find(ce.offset);
            if (it == rec_at.end()) throw Error(strf("%s: collection %zu does not start at a record", p.rel.c_str(), c));
            uint64_t sz = 0;
            for (uint32_t k = 0; k < ce.num_assets; ++k) {
                if (it->second + k >= x.records.size() || used[it->second + k]++) throw Error(p.rel + ": collections overlap");
                sz += x.records[it->second + k].stride;
            }
            if (sz != ce.size) throw Error(strf("%s: collection %zu size %u, its records take %llu", p.rel.c_str(), c, ce.size, (unsigned long long)sz));
            coll_first[c] = uint32_t(it->second);
        }
    }
    // record layout: offset 0x80 after the header, stride = offset + size rounded up to 0x80 (PS3: 0x100); the PC
    // stream is written with the Xbox layout
    const uint32_t kRecAlign = 0x80, src_align = ps3 ? 0x100 : 0x80;
    for (const XsfRecord& r : x.records)
        if (r.stride != align_up(r.offset + r.size, src_align) || r.offset != src_align)
            throw Error(strf("%s: record layout is not {offset 0x%X, stride aligned to 0x%X}", p.rel.c_str(), src_align, src_align));
    if (ps3) {
        // PS3 header: 0x100 bytes, of which the Xbox / PC header's 0x80 hold data
        if (x.header_size != 0x100) throw Error(p.rel + ": PS3 stream header is not 0x100 bytes");
        for (size_t i = 0x80; i < hdr.size(); ++i)
            if (hdr[i]) throw Error(p.rel + ": PS3 stream header has data past 0x80");
        hdr.resize(0x80);
        x.header_size = 0x80;
    }

    AssetMap atoc;
    bool have_xst = tab.count(".xst") != 0;
    const unsigned src_classes = ps3 ? 6 : 5;
    if (have_xst) {
        std::vector<uint8_t> raw = read_file(in_path(tab[".xst"]));
        atoc = AssetMap::parse(raw.data(), raw.size(), kBig, src_classes);
        if (atoc.build(kBig, src_classes) != raw) throw Error(tab[".xst"] + ": does not rebuild byte for byte");
    }

    const std::string out_rel = pc_output_name(p.rel), tmp = out_path(out_rel) + ".tmp";
    const size_t n = x.records.size();
    std::vector<uint64_t> new_off(n), hashes(n);
    std::vector<uint32_t> new_size(n), new_stride(n), arena_size(n);
    std::vector<ArenaRecord> recs(n);
    bool complete = true;
    {
        FileSink sink(tmp);
        Writer h(kLittle);
        h.bytes(reinterpret_cast<const uint8_t*>("SFIL"), 4);
        h.u32(x.version);
        h.u64(x.stamp);
        h.u32(x.header_size);
        h.u32(x.num_collections);
        h.u32(x.format);
        h.bytes(hdr.data() + 0x1C, hdr.size() - 0x1C);
        sink.write(h.buf.data(), h.buf.size());
        uint64_t pos = h.buf.size();
        const unsigned threads = opt_.threads ? opt_.threads : default_threads();
        // records are converted on the workers and written here in order while the next ones convert
        std::vector<std::vector<uint8_t>> payload(n);
        std::vector<uint8_t> okv(n, 1);
        ordered_pipeline(n, threads, size_t(threads) * 4, [&](size_t i, unsigned) {
            const XsfRecord& r = x.records[i];
            ArenaOut ar = convert_one_arena(x.read_asset(f, r));
            tally_arena(rep_, ar, strf("%s:%016llX", p.rel.c_str(), (unsigned long long)r.id));
            okv[i] = ar.ok;
            recs[i] = ar.rec;
            arena_size[i] = uint32_t(ar.data.size());
            hashes[i] = fnv64(ar.data);
            if (x.format == 1) refpack_compress(ar.data.data(), ar.data.size(), payload[i], opt_.effort);
            else payload[i] = std::move(ar.data);
            meter_->bytes(r.stride, p.rel);
        }, [&](size_t i) {
            if (!okv[i]) complete = false;
            const uint32_t size = uint32_t(payload[i].size());
            const uint32_t stride = align_up(kRecAlign + size, kRecAlign);
            Writer rh(kLittle);
            rh.u64(x.records[i].id);
            rh.u32(size);
            rh.u32(kRecAlign);
            rh.u32(stride);
            rh.zeros(kRecAlign - rh.size());
            rh.bytes(payload[i]);
            rh.zeros(stride - rh.size());
            if (pos + stride > 0xFFFFFFFFull) throw Error(out_rel + ": stream exceeds 4 GB (u32 collection offsets)");
            new_off[i] = pos;
            new_size[i] = size;
            new_stride[i] = stride;
            sink.write(rh.buf.data(), rh.buf.size());
            pos += stride;
            std::vector<uint8_t>().swap(payload[i]);
        });
        sink.close();
    }
    // tables
    std::vector<std::string> outputs{out_rel};
    CollectionMap cm2 = cmap;
    for (size_t c = 0; c < cm2.entries.size(); ++c) {
        CollectionMapEntry& ce = cm2.entries[c];
        const uint32_t first = coll_first[c];
        ce.offset = uint32_t(new_off[first]);
        uint64_t sz = 0;
        for (uint32_t k = 0; k < ce.num_assets; ++k) sz += new_stride[first + k];
        ce.size = uint32_t(sz);
    }
    write_file(out_path(pc_output_name(tab[".xsm"])), cm2.build(kLittle));
    outputs.push_back(pc_output_name(tab[".xsm"]));
    std::map<uint64_t, size_t> by_id;
    for (size_t i = 0; i < n; ++i) by_id[x.records[i].id] = i;
    if (have_xst) {
        std::vector<uint8_t> out;
        std::string why;
        std::vector<uint8_t> raw = read_file(in_path(tab[".xst"]));
        bool ok = convert_asset_map(raw, &out, &why, [&](const AssetMap&, const AssetMapEntry& e, ArenaRecord* r) {
            auto it = by_id.find(e.id);
            if (it == by_id.end()) return false;
            *r = recs[it->second];
            return true;
        });
        if (!ok) complete = false;
        write_file(out_path(pc_output_name(tab[".xst"])), out);
        outputs.push_back(pc_output_name(tab[".xst"]));
    }
    std::vector<uint64_t> space_ids, mm_ids;
    if (tab.count(".xss")) {
        std::vector<uint8_t> raw = read_file(in_path(tab[".xss"]));
        write_file(out_path(pc_output_name(tab[".xss"])), swap_space_table(raw.data(), raw.size(), kBig, &space_ids));
        outputs.push_back(pc_output_name(tab[".xss"]));
    }
    if (tab.count(".xmm")) {
        std::vector<uint8_t> raw = read_file(in_path(tab[".xmm"]));
        write_file(out_path(pc_output_name(tab[".xmm"])), swap_minimap_table(raw.data(), raw.size(), kBig, &mm_ids));
        outputs.push_back(pc_output_name(tab[".xmm"]));
    }
    rename_into(tmp, out_path(out_rel));

    if (opt_.verify) {
        // re-read the stream and its tables as the PC game will (little-endian raw structs)
        uint64_t bad = 0;
        auto fail = [&](const std::string& s) {
            ++bad;
            rep_.fail(out_rel + ": " + s);
        };
        InputFile g;
        g.open(out_path(out_rel));
        XsfFile y = XsfFile::scan(g, kLittle);
        if (y.records.size() != n || y.trailing_bytes || y.num_collections != x.num_collections || y.format != x.format)
            fail("re-read record walk differs");
        std::vector<uint8_t> raw = read_file(out_path(pc_output_name(tab[".xsm"])));
        CollectionMap m = CollectionMap::parse(raw.data(), raw.size(), kLittle);
        std::map<uint64_t, size_t> at;
        for (size_t i = 0; i < y.records.size(); ++i) at[y.records[i].record_offset] = i;
        std::set<uint64_t> coll_ids;
        for (size_t c = 0; c < m.entries.size(); ++c) {
            const CollectionMapEntry& ce = m.entries[c];
            coll_ids.insert(ce.id);
            auto it = at.find(ce.offset);
            uint64_t sz = 0;
            if (it == at.end()) {
                fail(strf("collection %zu offset 0x%X is not a record", c, ce.offset));
                continue;
            }
            for (uint32_t k = 0; k < ce.num_assets && it->second + k < y.records.size(); ++k) {
                if (y.records[it->second + k].id != x.records[coll_first[c] + k].id) fail(strf("collection %zu lists other records", c));
                sz += y.records[it->second + k].stride;
            }
            if (sz != ce.size) fail(strf("collection %zu size %u, records take %llu", c, ce.size, (unsigned long long)sz));
            if (ce.id != cmap.entries[c].id || ce.parent != cmap.entries[c].parent || ce.num_assets != cmap.entries[c].num_assets)
                fail(strf("collection %zu ids / counts differ from the input", c));
        }
        AssetMap t;
        std::map<uint64_t, const AssetMapEntry*> te;
        if (have_xst) {
            std::vector<uint8_t> r2 = read_file(out_path(pc_output_name(tab[".xst"])));
            t = AssetMap::parse(r2.data(), r2.size(), kLittle, 4);
            for (const AssetMapEntry& e : t.entries) te[e.id] = &e;
            if (t.entries.size() != atoc.entries.size()) fail("asset table entry count differs");
        }
        std::atomic<uint64_t> pbad{0};
        parallel_for(std::min(n, y.records.size()), opt_.threads, [&](size_t i, unsigned) {
            const XsfRecord& r = y.records[i];
            std::vector<uint8_t> asset = y.read_asset(g, r);
            if (r.id != x.records[i].id || asset.size() != arena_size[i] || fnv64(asset) != hashes[i]) {
                ++pbad;
                rep_.fail(strf("%s: record %zu differs from the converted asset", out_rel.c_str(), i));
                return;
            }
            if (!have_xst) return;
            auto it = te.find(r.id);
            if (it == te.end()) {
                ++pbad;
                rep_.fail(strf("%s: record %016llX has no asset table entry", out_rel.c_str(), (unsigned long long)r.id));
                return;
            }
            // what ProcessArena compares: the table's descriptor and the arena's own
            Arena a = Arena::parse(asset.data(), asset.size());
            ResDesc d = arena_descriptor(a);
            if (a.target != &target_pc()) d = descriptor_xb2_to_pc(d);     // carried over, not converted
            if (it->second->size != asset.size() || it->second->desc != d) {
                ++pbad;
                rep_.fail(strf("%s: record %016llX: table says %u bytes %s, arena is %zu bytes %s", out_rel.c_str(),
                               (unsigned long long)r.id, it->second->size, it->second->desc.text().c_str(), asset.size(), d.text().c_str()));
            }
        });
        bad += pbad;
        for (uint64_t id : space_ids)
            if (!coll_ids.count(id)) fail(strf("space table id %016llX is not a collection", (unsigned long long)id));
        if (tab.count(".xss")) {
            std::vector<uint8_t> r3 = read_file(out_path(pc_output_name(tab[".xss"])));
            std::vector<uint64_t> back;
            std::vector<uint8_t> be = swap_space_table(r3.data(), r3.size(), kLittle, &back);
            if (be != read_file(in_path(tab[".xss"])) || back != space_ids) fail("space table does not swap back to the input");
        }
        if (tab.count(".xmm")) {
            std::vector<uint8_t> r4 = read_file(out_path(pc_output_name(tab[".xmm"])));
            std::vector<uint64_t> back;
            std::vector<uint8_t> be = swap_minimap_table(r4.data(), r4.size(), kLittle, &back);
            if (be != read_file(in_path(tab[".xmm"])) || back != mm_ids) fail("minimap table does not swap back to the input");
        }
        std::lock_guard<std::mutex> gl(rep_.m);
        if (!bad) ++rep_.verified;
    }
    save_state(p, complete, outputs, {});
    std::lock_guard<std::mutex> gl(rep_.m);
    if (complete) ++rep_.containers_complete;
    else ++rep_.containers_incomplete;
    rep_.written_bytes += fs::file_size(upath(out_path(out_rel)));
}

TreeReport TreeJob::run() {
    register_all_types();
    file_conv_config().platform = detect_source_platform(in_);
    const double t0 = now_s();
    std::vector<FileInfo> files = list_files(in_);
    // Archives first: their tables say which loose files are copies of archive members extracted beside the
    // archive (see extracted_member below).
    struct BigScan {
        bool ok = false, has_toc = false;
        std::string error;
    };
    std::map<std::string, BigScan> bigs_scanned;                         // rel -> scan
    std::map<std::string, std::pair<uint64_t, std::string>> extracted;   // lower rel -> {member size, archive rel}
    for (const FileInfo& fi : files) {
        if (ext_of(fi.rel) != ".big") continue;
        BigScan& s = bigs_scanned[fi.rel];
        try {
            BigArchive a;
            a.open(in_path(fi.rel));
            const std::string dir = lower(dir_of(fi.rel));
            for (const BigEntry& e : a.entries) {
                s.has_toc |= ext_of(e.name) == ".toc";
                const std::string m = norm_key(e.name);
                if (!dir.empty() && m.compare(0, 5, "data/") == 0) extracted[dir + "/" + m] = {e.size, fi.rel};
            }
            s.ok = true;
        } catch (const std::exception& e) {
            s.error = e.what();
        }
    }
    // A member named "data\<path>" is a path from the game's root (the game opens it through the archive, or
    // as <data root>/<path>); the same bytes extracted beside the archive, at <archive dir>/data/<path>, sit
    // at a path the game never opens. The 2007-10-11 folder has one such extraction: content/data/content/
    // (8242 files, 975 MB, createacharacter.big's members; the retail disc has none). Converting it took
    // most of a folder import's time on a USB disk. Name and size must both match.
    auto extracted_member = [&](const FileInfo& fi) -> const std::string* {
        auto it = extracted.find(norm_key(fi.rel));
        return it != extracted.end() && it->second.first == fi.size ? &it->second.second : nullptr;
    };
    std::map<std::string, size_t> by_rel;
    for (const FileInfo& fi : files) {
        Plan p;
        p.rel = fi.rel;
        p.size = fi.size;
        if (const std::string* big = extracted_member(fi)) {
            p.cls = {ItemKind::Drop, "copy of an archive member extracted beside its archive (never opened by the game)"};
            {
                std::lock_guard<std::mutex> g(rep_.m);
                ++rep_.extracted_dropped;
                if (rep_.extracted_from.insert(*big).second && rep_.notes.size() < 60)
                    rep_.notes.push_back(dir_of(fi.rel) + "/...: extraction of " + *big + " members, left out");
            }
        } else {
            uint8_t head[64];
            size_t k = 0;
            try {
                InputFile f;
                f.open(in_path(fi.rel));
                k = size_t(std::min<uint64_t>(f.size(), sizeof head));
                f.read_at(0, head, k);
            } catch (const std::exception&) {
            }
            p.cls = classify(fi.rel, head, k);
        }
        by_rel[lower(fi.rel)] = all_.size();
        all_.push_back(std::move(p));
    }
    // companions: .bh with its .big, stream tables with their .xsf
    for (Plan& p : all_) {
        if (p.cls.kind != ItemKind::Companion) continue;
        const std::string e = ext_of(p.rel);
        const bool ps3_table = e == ".psm" || e == ".pst" || e == ".pss" || e == ".pmm";
        const std::string owner = lower(replace_ext(p.rel, e == ".bh" ? ".big" : ps3_table ? ".psf" : ".xsf"));
        auto it = by_rel.find(owner);
        if (it == by_rel.end()) {
            p.cls = {ItemKind::Pending, e == ".bh" ? ".bh without its .big" : "stream table without its .xsf"};
            continue;
        }
        all_[it->second].companions.push_back(p.rel);
    }
    for (Plan& p : all_) {
        if (p.cls.kind != ItemKind::Big) continue;
        const BigScan& s = bigs_scanned[p.rel];
        p.has_toc = s.has_toc;
        if (!s.ok) {
            p.cls = {ItemKind::Pending, "unreadable archive"};
            rep_.fail(p.rel + ": " + s.error);
        }
    }

    // the meter counts the bytes there is work for (pending / dropped files take no time)
    auto works = [](const Plan& p) { return p.cls.kind != ItemKind::Pending && p.cls.kind != ItemKind::Drop; };
    uint64_t total_bytes = 0, work_bytes = 0;
    for (const Plan& p : all_) {
        total_bytes += p.size;
        if (works(p)) work_bytes += p.size;
    }
    meter_.reset(new Meter(opt_.progress, all_.size(), work_bytes, opt_.cancel));

    if (opt_.dry_run) {
        for (const Plan& p : all_) {
            if (p.cls.kind == ItemKind::Companion) continue;
            rep_.add(p.cls.kind == ItemKind::Drop ? rep_.dropped : p.cls.kind == ItemKind::Pending ? rep_.pending : rep_.copied,
                     strf("%-9s ", item_kind_name(p.cls.kind)) + pending_key(p.cls, p.rel), p.size);
        }
    } else {
        make_dirs(out_);
        // 1. loose files (parallel), 2. streams, 3. archives without tables, 4. archives with tables,
        // 5. loose tables
        std::vector<size_t> loose, streams, bigs, toc_bigs, tocs;
        for (size_t i = 0; i < all_.size(); ++i) {
            const Plan& p = all_[i];
            switch (p.cls.kind) {
            case ItemKind::Stream: streams.push_back(i); break;
            case ItemKind::Big: (p.has_toc ? toc_bigs : bigs).push_back(i); break;
            case ItemKind::Toc: tocs.push_back(i); break;
            case ItemKind::Companion: break;
            default: loose.push_back(i); break;
            }
        }
        std::atomic<bool> cancelled{false};
        auto guarded = [&](size_t i, const std::function<void(const Plan&)>& fn) {
            const Plan& p = all_[i];
            if (meter_->cancelled()) {
                cancelled = true;
                return;
            }
            const uint64_t before = meter_->done();
            try {
                if (p.cls.kind != ItemKind::Pending && p.cls.kind != ItemKind::Drop && up_to_date(p)) {
                    std::lock_guard<std::mutex> g(rep_.m);
                    ++rep_.skipped;
                } else {
                    fn(p);
                }
            } catch (const Cancelled&) {
                cancelled = true;
                return;
            } catch (const std::exception& e) {
                if (meter_->cancelled()) {   // a worker of an archive stopped by the cancel
                    cancelled = true;
                    return;
                }
                rep_.fail(p.rel + ": " + e.what());
            }
            // archives and streams advance by member while they run (they run one at a time)
            const bool inner = p.cls.kind == ItemKind::Big || p.cls.kind == ItemKind::Stream;
            const uint64_t counted = inner ? meter_->done() - before : 0, all = works(p) ? input_bytes(p) : 0;
            meter_->bytes_after(all > counted ? all - counted : 0, p.rel);
            for (const std::string& c : p.companions) meter_->file_done(c);
            meter_->file_done(p.rel);
        };
        // Large loose files (movies, music streams: read whole, a few words changed, written whole) are pure disk
        // traffic: on a hard disk sixteen of them at once seek between files and hold gigabytes of memory (the
        // 32-bit helper). They run two at a time, largest first, beside the small files on the other workers.
        const uint64_t kLargeLoose = 16ull << 20;
        std::vector<size_t> large, small;
        for (size_t i : loose) (all_[i].size >= kLargeLoose ? large : small).push_back(i);
        std::stable_sort(large.begin(), large.end(), [&](size_t x, size_t y) { return all_[x].size > all_[y].size; });
        const unsigned threads = opt_.threads ? opt_.threads : default_threads();
        const unsigned large_threads = std::min(2u, threads);
        meter_->phase("loose files");
        std::exception_ptr large_error;
        std::thread large_job([&] {
            try {
                parallel_for(large.size(), large_threads, [&](size_t k, unsigned) { guarded(large[k], [&](const Plan& p) { do_loose(p); }); });
            } catch (...) {
                large_error = std::current_exception();
            }
        });
        try {
            parallel_for(small.size(), std::max(1u, threads > large_threads ? threads - large_threads : 1u),
                         [&](size_t k, unsigned) { guarded(small[k], [&](const Plan& p) { do_loose(p); }); });
        } catch (...) {
            large_job.join();
            throw;
        }
        large_job.join();
        if (large_error) std::rethrow_exception(large_error);
        meter_->phase("streams");
        for (size_t i : streams) guarded(i, [&](const Plan& p) { do_stream(p); });
        meter_->phase("archives");
        for (size_t i : bigs) guarded(i, [&](const Plan& p) { do_big(p); });
        for (size_t i : toc_bigs) guarded(i, [&](const Plan& p) { do_big(p); });
        meter_->phase("tables");
        for (size_t i : tocs) guarded(i, [&](const Plan& p) { do_loose(p); });
        rep_.cancelled = cancelled.load();
    }

    TreeReport out;
    out.seconds = now_s() - t0;
    out.failures = rep_.failures;
    out.incomplete = rep_.containers_incomplete;
    out.cancelled = rep_.cancelled;
    out.files = all_.size();
    out.arenas_failed = rep_.arenas_failed.count;
    out.tables_failed = rep_.tocs_failed.count;
    for (const auto& kv : rep_.pending) out.pending[kv.first] = kv.second.count;
    for (const auto& kv : rep_.dropped) out.dropped[kv.first] = kv.second.count;
    std::string& s = out.text;
    auto u = [](uint64_t v) { return (unsigned long long)v; };
    s += strf("convert %s -> %s%s: %zu files, %.1f MB in, %.1f s\n", in_.c_str(), out_.c_str(), opt_.dry_run ? " (DRY RUN: classification only, nothing is converted or counted below)" : "",
              all_.size(), double(total_bytes) / 1048576.0, out.seconds);
    s += strf("  arenas converted to RW4w32 (4 classes): %llu (%.1f MB); NOT convertible yet: %llu (%.1f MB)\n", u(rep_.arenas_ok.count),
              double(rep_.arenas_ok.bytes) / 1048576.0, u(rep_.arenas_failed.count), double(rep_.arenas_failed.bytes) / 1048576.0);
    s += strf("  asset tables converted: %llu complete, %llu with entries whose arena is not converted\n", u(rep_.tocs_ok.count),
              u(rep_.tocs_failed.count));
    s += strf("  containers written: %llu complete, %llu incomplete (members carried over unconverted); up to date, skipped: %llu\n",
              u(rep_.containers_complete), u(rep_.containers_incomplete), u(rep_.skipped));
    if (opt_.verify) s += strf("  containers re-read and verified: %llu\n", u(rep_.verified));
    s += strf("  bytes written: %.1f MB; failures: %llu%s\n", double(rep_.written_bytes) / 1048576.0, u(rep_.failures),
              rep_.cancelled ? "; CANCELLED (outputs written so far are kept, the next run resumes)" : "");
    auto table = [&](const char* title, const std::map<std::string, Tally>& m) {
        if (m.empty()) return;
        s += strf("%s (files or archive members, MB):\n", title);
        for (const auto& kv : m) s += strf("  %7llu %9.1f  %s\n", u(kv.second.count), double(kv.second.bytes) / 1048576.0, kv.first.c_str());
    };
    table(opt_.dry_run ? "handled" : "copied unchanged (endian-neutral)", rep_.copied);
    table("converted (non-arena formats)", rep_.converted);
    table("PENDING (not converted)", rep_.pending);
    table("dropped (not assets)", rep_.dropped);
    if (rep_.extracted_dropped)
        s += strf("  of these, %llu loose copies of archive members extracted beside their archive (never opened by the game)\n",
                  u(rep_.extracted_dropped));
    if (!rep_.blockers.empty()) {
        s += "arena blockers (type, reason: arenas):\n";
        for (const auto& kv : rep_.blockers) s += strf("  %7llu  %s\n", u(kv.second.count), kv.first.c_str());
    }
    for (const std::string& e : rep_.errors) s += "  FAIL " + e + "\n";
    for (const std::string& e : rep_.notes) s += "  note " + e + "\n";
    return out;
}

} // namespace

std::string converter_stamp() {
    register_all_types();
    std::string s = kFormatVersion;
    s += strf(";pc=%s/%u", target_pc().tag, target_pc().num_resources);
    uint64_t h = 0xCBF29CE484222325ull;
    for (const TypeDesc* t : all_types()) {
        std::string d = strf("%08X/%d/%s/%s;", t->type_id, int(t->cls), t->name, t->source);
        h = (h ^ fnv64(reinterpret_cast<const uint8_t*>(d.data()), d.size())) * 0x100000001B3ull;
    }
    for (const FileFormat* f : all_file_formats()) {
        std::string d = strf("fmt/%s/%s;", f->name, f->source);
        h = (h ^ fnv64(reinterpret_cast<const uint8_t*>(d.data()), d.size())) * 0x100000001B3ull;
    }
    return s + strf(";types=%016llX", (unsigned long long)h);
}

TreeReport convert_data_tree(const std::string& in_root, const std::string& out_root, const TreeOptions& opt) {
    TreeJob job(in_root, out_root, opt);
    return job.run();
}

} // namespace sk8
