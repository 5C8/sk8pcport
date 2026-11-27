#include "sk8conv/census.h"
#include "sk8conv/arena.h"
#include "sk8conv/source.h"
#include "sk8conv/typedesc.h"

#include <algorithm>
#include <map>
#include <set>

namespace sk8 {

namespace {

struct TypeAgg {
    uint64_t objects = 0, bytes = 0;
    uint32_t min_size = 0xFFFFFFFFu, max_size = 0;
    uint32_t align_bits = 0;        // OR of every alignment seen
    unsigned resource = 0;
    void add(uint32_t size, uint32_t align, unsigned res) {
        ++objects;
        bytes += size;
        min_size = std::min(min_size, size);
        max_size = std::max(max_size, size);
        align_bits |= align;
        resource = res;
    }
};

struct ArenaRow {
    bool is_arena = false;
    bool loaded = false;
    std::string error;
    uint32_t size = 0, id = 0, objects = 0, subrefs = 0, ext_arenas = 0, atom_table = 0;
    uint32_t res_size[kMaxResources] = {};
    bool definition = false, has_res0_tail = false, has_file_tail = false, has_gaps = false;
    std::map<uint32_t, TypeAgg> types;
    std::map<uint32_t, uint32_t> subref_types;
    std::vector<uint32_t> types_listed_unused;   // in the Types section but with no object
};

std::string hex8(uint32_t v) { return strf("0x%08X", v); }

} // namespace

CensusResult run_census(const std::string& root, const CensusOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    std::vector<ArenaRow> rows(ds->blobs.size());

    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "census";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        ArenaRow& r = rows[blob.info->index];
        r.is_arena = blob.is_arena;
        r.loaded = blob.loaded;
        r.error = blob.error;
        if (!blob.is_arena || !blob.error.empty()) return;
        r.size = uint32_t(blob.data.size());
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            r.id = a.id;
            r.objects = uint32_t(a.objects.size());
            r.subrefs = uint32_t(a.subrefs.size());
            r.ext_arenas = a.ext_arenas.size() > 3 ? uint32_t(a.ext_arenas.size() - 3) : 0;
            r.atom_table = a.atom_table;
            for (unsigned i = 0; i < a.target->num_resources; ++i) r.res_size[i] = a.res_size[i];
            r.definition = a.definition_arena;
            r.has_res0_tail = !a.res0_tail.empty();
            r.has_file_tail = !a.file_tail.empty();
            std::set<uint32_t> used;
            for (const ArenaObject& ob : a.objects) {
                r.types[ob.type_id].add(ob.size, ob.align, ob.resource);
                used.insert(ob.type_id);
                if (ob.gap >= 0 || !ob.tail.empty()) r.has_gaps = true;
            }
            for (uint32_t t : a.types)
                if (!used.count(t)) r.types_listed_unused.push_back(t);
            for (const auto& e : a.subref_dict) ++r.subref_types[e[5]];
        } catch (const std::exception& e) {
            r.error = e.what();
        }
    });

    // ---- aggregate (serial, in blob order: deterministic)
    struct Total {
        TypeAgg agg;
        uint64_t arenas = 0;
        uint64_t arenas_kind[3] = {};
        std::string example;
    };
    std::map<uint32_t, Total> types;
    std::map<uint32_t, uint64_t> subref_types, listed_unused;
    struct ExtAgg {
        uint64_t blobs = 0, stored = 0, arenas = 0;
    };
    std::map<std::string, ExtAgg> exts;     // "<kind>\t<ext>"
    uint64_t arenas = 0, arena_bytes = 0, objects = 0, failures = 0, kind_arenas[3] = {};
    uint64_t n_def = 0, n_tail0 = 0, n_ftail = 0, n_gaps = 0, n_subref_arenas = 0, n_ext = 0, n_atoms = 0, n_subrefs = 0;
    uint64_t res_bytes[kMaxResources] = {};
    std::string fail_text;
    std::string arena_tsv = "kind\tpath\tsize\tarena_id\tobjects\tsubrefs\text_arenas\tres0\tres1\tres2\tres3\tres4\tflags\ttypes\n";

    for (const DataSet::Container& c : ds->containers) {
        if (!c.error.empty()) {
            ++failures;
            fail_text += "FAIL " + c.rel + ": " + c.error + "\n";
        }
    }
    for (const BlobInfo& b : ds->blobs) {
        const ArenaRow& r = rows[b.index];
        const std::string path = ds->blob_path(b);
        std::string name = b.kind == BlobKind::Loose ? ds->containers[b.container].rel : b.name;
        std::string ext = b.kind == BlobKind::XsfRecord ? "(record)" : ext_of(name);
        ExtAgg& ea = exts[std::string(blob_kind_name(b.kind)) + "\t" + (ext.empty() ? "(none)" : ext)];
        ++ea.blobs;
        ea.stored += b.stored_size;
        if (!r.error.empty()) {
            ++failures;
            if (failures <= 100) fail_text += "FAIL " + path + ": " + r.error + "\n";
            if (!r.is_arena) continue;
        }
        if (!r.is_arena) continue;
        ++ea.arenas;
        ++arenas;
        ++kind_arenas[int(b.kind)];
        if (!r.error.empty()) continue;
        arena_bytes += r.size;
        objects += r.objects;
        n_def += r.definition;
        n_tail0 += r.has_res0_tail;
        n_ftail += r.has_file_tail;
        n_gaps += r.has_gaps;
        n_subref_arenas += r.subrefs != 0;
        n_subrefs += r.subrefs;
        n_ext += r.ext_arenas != 0;
        n_atoms += r.atom_table != 0;
        for (unsigned i = 0; i < kMaxResources; ++i) res_bytes[i] += r.res_size[i];
        std::string tl;
        for (const auto& kv : r.types) {
            Total& t = types[kv.first];
            const TypeAgg& g = kv.second;
            t.agg.objects += g.objects;
            t.agg.bytes += g.bytes;
            t.agg.min_size = std::min(t.agg.min_size, g.min_size);
            t.agg.max_size = std::max(t.agg.max_size, g.max_size);
            t.agg.align_bits |= g.align_bits;
            t.agg.resource = g.resource;
            ++t.arenas;
            ++t.arenas_kind[int(b.kind)];
            if (t.example.empty()) t.example = path;
            tl += strf("%s%X:%llu", tl.empty() ? "" : " ", kv.first, (unsigned long long)g.objects);
        }
        for (const auto& kv : r.subref_types) subref_types[kv.first] += kv.second;
        for (uint32_t t : r.types_listed_unused) ++listed_unused[t];
        std::string flags;
        if (r.definition) flags += "definition ";
        if (r.has_res0_tail) flags += "res0tail ";
        if (r.has_file_tail) flags += "filetail ";
        if (r.has_gaps) flags += "gaps ";
        if (r.atom_table) flags += "atoms ";
        arena_tsv += strf("%s\t%s\t%u\t0x%08X\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%s\n", blob_kind_name(b.kind),
                          path.c_str(), r.size, r.id, r.objects, r.subrefs, r.ext_arenas, r.res_size[0], r.res_size[1],
                          r.res_size[2], r.res_size[3], r.res_size[4], flags.c_str(), tl.c_str());
    }

    // ---- stream tables against the arenas they describe
    uint64_t atoc_checked = 0, atoc_mismatch = 0, atoc_missing = 0, xsf_trailing = 0;
    for (size_t ci = 0; ci < ds->containers.size(); ++ci) {
        const DataSet::Container& c = ds->containers[ci];
        if (c.kind != BlobKind::XsfRecord || !c.error.empty()) continue;
        if (c.xsf.trailing_bytes) ++xsf_trailing;
        std::string xst = replace_ext(path_join(root, c.rel), ".xst");
        if (!file_exists(xst)) continue;
        try {
            std::vector<uint8_t> raw = read_file(xst);
            AtocFile toc = AtocFile::parse(raw.data(), raw.size());
            if (toc.build(kBig) != raw) {
                ++failures;
                fail_text += "FAIL " + xst + ": ATOC rebuild differs\n";
            }
            std::map<uint64_t, const AtocEntry*> by_id;
            for (const AtocEntry& e : toc.entries) by_id[e.id] = &e;
            for (const BlobInfo& b : ds->blobs) {
                if (b.container != ci) continue;
                const ArenaRow& r = rows[b.index];
                auto it = by_id.find(b.asset_id);
                if (it == by_id.end()) {
                    ++atoc_missing;
                    continue;
                }
                ++atoc_checked;
                const AtocEntry& e = *it->second;
                bool ok = r.is_arena && e.type == kAssetTypeArena && e.size == r.size;
                for (int k = 0; ok && k < 5; ++k) ok = e.res_size[k] == r.res_size[k];
                if (!ok) {
                    ++atoc_mismatch;
                    if (atoc_mismatch <= 20)
                        fail_text += strf("NOTE %s: asset table entry (type 0x%08X size %u) does not match the record (%u bytes, arena=%d)\n",
                                          ds->blob_path(b).c_str(), e.type, e.size, r.size, int(r.is_arena));
                }
            }
        } catch (const std::exception& e) {
            ++failures;
            fail_text += "FAIL " + xst + ": " + e.what() + "\n";
        }
    }

    // ---- outputs
    CensusResult res;
    std::string types_tsv = "type_id\tname\tstatus\tobjects\tarenas\tbytes\tmin_size\tmax_size\tresource\talign_bits\tarenas_loose\tarenas_big\tarenas_xsf\texample\n";
    std::string table;
    uint64_t undescribed_objects = 0;
    for (const auto& kv : types) {
        const Total& t = kv.second;
        const char* name = rw_type_name(kv.first);
        const char* status = type_status(kv.first);
        bool unknown = strcmp(name, "?") == 0;
        res.unknown_types += unknown;
        if (strcmp(status, "UNDESCRIBED") == 0) {
            ++res.undescribed_types;
            undescribed_objects += t.agg.objects;
        }
        types_tsv += strf("%s\t%s\t%s\t%llu\t%llu\t%llu\t%u\t%u\t%u\t0x%X\t%llu\t%llu\t%llu\t%s\n", hex8(kv.first).c_str(), name,
                          status, (unsigned long long)t.agg.objects, (unsigned long long)t.arenas,
                          (unsigned long long)t.agg.bytes, t.agg.min_size, t.agg.max_size, t.agg.resource, t.agg.align_bits,
                          (unsigned long long)t.arenas_kind[0], (unsigned long long)t.arenas_kind[1],
                          (unsigned long long)t.arenas_kind[2], t.example.c_str());
        table += strf("  %-10s %-36s %-12s %9llu %7llu %14llu  %s\n", hex8(kv.first).c_str(), name, status,
                      (unsigned long long)t.agg.objects, (unsigned long long)t.arenas, (unsigned long long)t.agg.bytes,
                      t.agg.min_size == t.agg.max_size ? strf("size %u", t.agg.min_size).c_str()
                                                       : strf("size %u..%u", t.agg.min_size, t.agg.max_size).c_str());
    }
    std::string files_tsv = "kind\text\tblobs\tstored_bytes\tarenas\n";
    for (const auto& kv : exts)
        files_tsv += strf("%s\t%llu\t%llu\t%llu\n", kv.first.c_str(), (unsigned long long)kv.second.blobs,
                          (unsigned long long)kv.second.stored, (unsigned long long)kv.second.arenas);

    std::string s;
    s += "Skate 1 arena census\n";
    s += "root: " + root + "\n\n";
    s += strf("blobs walked: %zu (%zu containers)\n", ds->blobs.size(), ds->containers.size());
    s += strf("arenas: %llu  (loose %llu, in .big %llu, in .xsf %llu), %llu bytes, %llu objects\n",
              (unsigned long long)arenas, (unsigned long long)kind_arenas[0], (unsigned long long)kind_arenas[1],
              (unsigned long long)kind_arenas[2], (unsigned long long)arena_bytes, (unsigned long long)objects);
    s += strf("bytes per base resource class: main %llu, disposable %llu, physical %llu, uninitialized %llu, disposable-uninitialized %llu\n",
              (unsigned long long)res_bytes[0], (unsigned long long)res_bytes[1], (unsigned long long)res_bytes[2],
              (unsigned long long)res_bytes[3], (unsigned long long)res_bytes[4]);
    s += strf("arenas with subreferences: %llu (%llu records); with external arena references: %llu; with an atom table: %llu\n",
              (unsigned long long)n_subref_arenas, (unsigned long long)n_subrefs, (unsigned long long)n_ext,
              (unsigned long long)n_atoms);
    s += strf("definition arenas (objects past the end of a resource): %llu; data after the subreference dictionary: %llu; bytes after the last resource: %llu; irregular gaps/tails: %llu\n",
              (unsigned long long)n_def, (unsigned long long)n_tail0, (unsigned long long)n_ftail, (unsigned long long)n_gaps);
    s += strf("stream asset tables: %llu records checked against .xst entries, %llu mismatches, %llu records without an entry; .xsf files with trailing bytes: %llu\n",
              (unsigned long long)atoc_checked, (unsigned long long)atoc_mismatch, (unsigned long long)atoc_missing,
              (unsigned long long)xsf_trailing);
    s += strf("failures (unreadable containers / blobs / arenas): %llu\n\n", (unsigned long long)failures);
    s += strf("object types: %zu distinct; unknown ids (no name): %llu; without a field description: %llu types, %llu objects\n\n",
              types.size(), (unsigned long long)res.unknown_types, (unsigned long long)res.undescribed_types,
              (unsigned long long)undescribed_objects);
    s += "  type id    name                                 status         objects  arenas          bytes  sizes\n";
    s += table;
    s += "\nsubreference dictionary type ids (records):\n";
    for (const auto& kv : subref_types)
        s += strf("  %s %-36s %llu\n", hex8(kv.first).c_str(), rw_type_name(kv.first), (unsigned long long)kv.second);
    s += "\ntypes listed in a Types section without any object of that type (arenas):\n";
    for (const auto& kv : listed_unused)
        s += strf("  %s %-36s %llu\n", hex8(kv.first).c_str(), rw_type_name(kv.first), (unsigned long long)kv.second);
    if (!fail_text.empty()) s += "\n" + fail_text;

    res.summary = s;
    res.arenas = arenas;
    res.failures = failures;
    if (!opt.out_dir.empty()) {
        make_dirs(opt.out_dir);
        write_text(path_join(opt.out_dir, "census_types.tsv"), types_tsv);
        write_text(path_join(opt.out_dir, "census_arenas.tsv"), arena_tsv);
        write_text(path_join(opt.out_dir, "census_files.tsv"), files_tsv);
        write_text(path_join(opt.out_dir, "census_summary.txt"), s);
    }
    return res;
}

} // namespace sk8
