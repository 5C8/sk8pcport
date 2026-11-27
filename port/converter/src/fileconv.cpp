// Non-arena file format registry (see include/sk8conv/fileconv.h).
#include "sk8conv/fileconv.h"

#include "sk8conv/endian.h"
#include "sk8conv/io.h"
#include "sk8conv/refpack.h"
#include "sk8conv/selftest.h"
#include "sk8conv/source.h"

#include <algorithm>
#include <cstring>
#include <map>

#include <mutex>

namespace sk8 {

namespace {
std::vector<FileFormat>& formats() {
    static std::vector<FileFormat> v;
    return v;
}
std::once_flag g_once;
} // namespace

void register_file_format(const FileFormat& f) {
    for (const FileFormat& g : formats())
        if (std::string(g.name) == f.name) throw Error(std::string("file format registered twice: ") + f.name);
    formats().push_back(f);
}

void register_all_file_formats() {
    std::call_once(g_once, [] {
        register_fmt_shader();
        register_fmt_misc();
        register_fmt_font();
        register_fmt_recipe();
        register_fmt_vault();
        register_fmt_apt();
        register_fmt_abin();
        register_fmt_colourcube();
        register_fmt_aud_aems();
        register_fmt_aud_spch();
        register_fmt_aud_path();
        register_fmt_aud_misc();
        register_fmt_inputcfg();
        // other lanes: add register_fmt_<name>() here
    });
}

const FileFormat* find_file_format(const std::string& rel, const uint8_t* head, size_t len) {
    register_all_file_formats();
    const size_t slash = rel.find_last_of("/\\");
    const std::string base = lower(rel.substr(slash == std::string::npos ? 0 : slash + 1));
    const std::string ext = ext_of(rel);
    for (const FileFormat& f : formats())
        if (f.match(rel, base, ext, head, len)) return &f;
    return nullptr;
}

std::vector<const FileFormat*> all_file_formats() {
    register_all_file_formats();
    std::vector<const FileFormat*> v;
    for (const FileFormat& f : formats()) v.push_back(&f);
    return v;
}

FileConvConfig& file_conv_config() {
    static FileConvConfig c;
    return c;
}

const char* source_platform_name(SourcePlatform p) { return p == SourcePlatform::PS3 ? "ps3" : "xbox360"; }

SourcePlatform detect_source_platform(const std::string& data_root) {
    for (const FileInfo& f : list_files(data_root)) {
        const std::string e = ext_of(f.rel);
        if (e == ".psg" || e == ".psf" || e == ".rps3") return SourcePlatform::PS3;
    }
    return SourcePlatform::Xbox360;
}

// ------------------------------------------------------------------ nested archives

namespace {

struct NestedMember {
    std::string name;
    size_t offset = 0, size = 0;
};

// The member table of a BIGF / BIG4 archive held in memory (Skate 1 nests only uncompressed BIG4 archives in the
// speech archives): magic, u32le archive size, u32be count, u32be header size, then {u32be offset, u32be size,
// name NUL} per member.
std::vector<NestedMember> nested_members(const std::vector<uint8_t>& b) {
    if (b.size() < 16 || (memcmp(b.data(), "BIGF", 4) != 0 && memcmp(b.data(), "BIG4", 4) != 0))
        throw Error("nested archive: no BIGF / BIG4 magic");
    const uint32_t count = be32(&b[8]), header = be32(&b[12]);
    if (header > b.size()) throw Error("nested archive: header past the end");
    std::vector<NestedMember> v;
    size_t p = 16;
    for (uint32_t i = 0; i < count; ++i) {
        if (p + 9 > header) throw Error("nested archive: table past the header");
        NestedMember m;
        m.offset = be32(&b[p]);
        m.size = be32(&b[p + 4]);
        p += 8;
        while (p < header && b[p]) m.name.push_back(char(b[p++]));
        ++p;
        if (m.offset > b.size() || m.size > b.size() - m.offset) throw Error("nested archive: member past the end: " + m.name);
        v.push_back(m);
    }
    return v;
}

} // namespace

bool convert_nested_big(const std::vector<uint8_t>& in, std::vector<uint8_t>* out, bool* changed, std::string* why) {
    register_all_file_formats();
    *changed = false;
    // French and German nis.big hold a member "nis.big" of 14143 zero bytes (an authoring leftover, never
    // opened): not an archive, carried over as it is.
    if (std::all_of(in.begin(), in.end(), [](uint8_t c) { return c == 0; })) return true;
    std::vector<NestedMember> ms;
    try {
        ms = nested_members(in);
    } catch (const std::exception& e) {
        *why = e.what();
        return false;
    }
    *out = in;
    for (const NestedMember& m : ms) {
        const uint8_t* p = in.data() + m.offset;
        if (refpack_parse_header(p, m.size, nullptr)) continue;   // none in Skate 1; would need a re-pack
        const FileFormat* f = find_file_format(m.name, p, std::min<size_t>(64, m.size));
        if (!f) continue;
        std::vector<uint8_t> data(p, p + m.size);
        FileConvInput ci;
        ci.rel = m.name;
        ci.data = &data;
        ci.sibling = [&](const std::string& n, std::vector<uint8_t>* d) {
            for (const NestedMember& o : ms)
                if (lower(o.name) == lower(n)) {
                    d->assign(in.begin() + o.offset, in.begin() + o.offset + o.size);
                    return true;
                }
            return false;
        };
        FileConvResult r;
        try {
            r = f->convert(ci);
        } catch (const std::exception& e) {
            *why = m.name + ": " + e.what();
            return false;
        }
        if (r.status != FileConvResult::Converted) {
            *why = m.name + ": " + r.why;
            return false;
        }
        if (r.out.size() != m.size) {
            *why = m.name + ": converted size differs (a nested archive keeps its layout)";
            return false;
        }
        memcpy(out->data() + m.offset, r.out.data(), m.size);
        *changed = true;
    }
    return true;
}

// ------------------------------------------------------------------ fmt-test

TestResult test_file_formats(const std::string& root, const TestOptions& opt, const std::string& only) {
    register_all_file_formats();
    file_conv_config().platform = detect_source_platform(root);
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    struct Row {
        uint64_t files = 0, converted = 0, pending = 0, verified = 0, failed = 0, bytes_in = 0, bytes_out = 0;
        std::map<std::string, uint64_t> reasons;
        std::vector<std::string> failures;
    };
    std::map<std::string, Row> rows;
    std::mutex m;
    // members of one archive by lower-cased name (sibling lookups)
    std::vector<std::map<std::string, uint32_t>> by_name(ds->containers.size());
    for (size_t c = 0; c < ds->containers.size(); ++c)
        if (ds->containers[c].big)
            for (size_t i = 0; i < ds->containers[c].big->entries.size(); ++i)
                by_name[c][lower(ds->containers[c].big->entries[i].name)] = uint32_t(i);
    static const char* const kSkip[] = {".sns", ".dat", ".xsf", ".pdb", ".dll", ".map", ".rx2"};
    std::vector<size_t> todo;
    for (const BlobInfo& b : ds->blobs) {
        if (b.kind == BlobKind::XsfRecord) continue;
        const std::string nm = b.kind == BlobKind::Loose ? ds->containers[b.container].rel : b.name;
        const std::string e = ext_of(nm);
        bool skip = false;
        for (const char* k : kSkip) skip |= e == k;
        if (!skip) todo.push_back(b.index);
    }
    auto test_one = [&](const std::string& path, const std::string& nm, const std::vector<uint8_t>& data, const SiblingReader& sib) {
        const FileFormat* f = find_file_format(nm, data.data(), std::min<size_t>(64, data.size()));
        if (!f || (!only.empty() && only != f->name)) return;
        FileConvInput in;
        in.rel = nm;
        in.data = &data;
        in.sibling = sib;
        FileConvResult r;
        try {
            r = f->convert(in);
        } catch (const std::exception& e) {
            r = FileConvResult();
            r.why = std::string("error: ") + e.what();
        }
        std::string vf;
        bool verified = false;
        if (r.status == FileConvResult::Converted && f->verify) {
            try {
                vf = f->verify(in, r);
            } catch (const std::exception& e) {
                vf = std::string("verify threw: ") + e.what();
            }
            verified = vf.empty();
        }
        std::lock_guard<std::mutex> g(m);
        Row& row = rows[f->name];
        ++row.files;
        row.bytes_in += data.size();
        if (r.status == FileConvResult::Converted) {
            ++row.converted;
            row.bytes_out += r.out.size();
            if (verified) ++row.verified;
            if (!vf.empty()) {
                ++row.failed;
                if (row.failures.size() < 20) row.failures.push_back(path + ": " + vf);
            }
        } else {
            ++row.pending;
            ++row.reasons[r.why.substr(0, 140)];
        }
    };
    parallel_for(todo.size(), opt.threads, [&](size_t t, unsigned) {
        const BlobInfo& b = ds->blobs[todo[t]];
        Blob bl = ds->load(b, false);
        if (!bl.error.empty() || !bl.loaded) return;
        const std::string nm = b.kind == BlobKind::Loose ? ds->containers[b.container].rel : b.name;
        const DataSet::Container& ct = ds->containers[b.container];
        SiblingReader sib = [&](const std::string& n, std::vector<uint8_t>* d) {
            if (ct.big) {
                auto it = by_name[b.container].find(lower(n));
                if (it == by_name[b.container].end()) return false;
                *d = ct.big->read(it->second);
                return true;
            }
            const std::string q = path_join(root, n);
            if (!file_exists(q)) return false;
            *d = read_file(q);
            return true;
        };
        if (ext_of(nm) == ".big") {
            // an archive nested in an archive (speech headers): its members are tested one by one
            std::vector<NestedMember> ms;
            try {
                ms = nested_members(bl.data);
            } catch (const std::exception&) {
                return;
            }
            for (const NestedMember& m : ms) {
                std::vector<uint8_t> d(bl.data.begin() + m.offset, bl.data.begin() + m.offset + m.size);
                SiblingReader nsib = [&](const std::string& n, std::vector<uint8_t>* o) {
                    for (const NestedMember& x : ms)
                        if (lower(x.name) == lower(n)) {
                            o->assign(bl.data.begin() + x.offset, bl.data.begin() + x.offset + x.size);
                            return true;
                        }
                    return false;
                };
                test_one(nm + "/" + m.name, m.name, d, nsib);
            }
            return;
        }
        test_one(bl.path, nm, bl.data, sib);
    });
    TestResult res;
    res.report = strf("fmt-test %s\n", root.c_str());
    res.report += "format        files  converted  verified  pending  verify-fail      MB in     MB out\n";
    for (const FileFormat* f : all_file_formats()) {
        if (!only.empty() && only != f->name) continue;
        const Row& r = rows[f->name];
        res.report += strf("%-12s %6llu %10llu %9llu %8llu %12llu %10.2f %10.2f\n", f->name, (unsigned long long)r.files,
                           (unsigned long long)r.converted, (unsigned long long)r.verified, (unsigned long long)r.pending,
                           (unsigned long long)r.failed, double(r.bytes_in) / 1048576.0, double(r.bytes_out) / 1048576.0);
    }
    for (const auto& kv : rows) {
        for (const auto& rs : kv.second.reasons)
            res.report += strf("  pending %-10s %6llu  %s\n", kv.first.c_str(), (unsigned long long)rs.second, rs.first.c_str());
        for (const std::string& fl : kv.second.failures) res.report += strf("  FAIL %-10s %s\n", kv.first.c_str(), fl.c_str());
        res.failures += kv.second.failed;
    }
    return res;
}

} // namespace sk8
