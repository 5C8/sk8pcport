#include "sk8conv/convert.h"
#include "sk8conv/renderengine.h"
#include "sk8conv/source.h"

#include <algorithm>
#include <map>
#include <mutex>

namespace sk8 {

std::string ArenaConvertResult::text() const {
    if (ok) return "ok";
    if (!error.empty()) return error;
    std::string s;
    for (const TypeIssue& i : issues)
        s += strf("type 0x%08X (%s) x%u: %s; ", i.type_id, rw_type_name(i.type_id), i.objects, i.what.c_str());
    return s;
}

std::string pc_output_name(const std::string& rel) {
    // Xbox and PS3 names (docs/ps3_source.md: PS3 arenas .psg, Apt textures .rps3, streams .ps*) -> PC
    static const char* const kMap[][2] = {{".rx2", ".rw4"},  {".xsf", ".csf"}, {".xsm", ".csm"}, {".xss", ".css"},
                                          {".xst", ".cst"},  {".xmm", ".cmm"}, {".psg", ".rw4"}, {".rps3", ".rw4"},
                                          {".psf", ".csf"},  {".psm", ".csm"}, {".pss", ".css"}, {".pst", ".cst"},
                                          {".pmm", ".cmm"}};
    std::string ext = ext_of(rel);
    for (const auto& m : kMap)
        if (ext == m[0]) return replace_ext(rel, m[1]);
    return rel;
}

ArenaConvertResult convert_arena(const uint8_t* data, size_t n, const ArenaTarget& to) {
    ArenaConvertResult r;
    try {
        Arena a = Arena::parse(data, n);
        // PS3 arena: renderengine objects and classes in the Xbox model first (docs/ps3_source.md)
        if (a.target == &target_ps3()) ps3_to_xb2(a);
        if (a.target->endian != to.endian) {
            ArenaSwap sw(a, a.target->endian);
            sw.run(true);
            if (!sw.ok()) {
                r.issues = sw.issues();
                return r;
            }
        }
        // renderengine resources: Xbox headers -> Rw4* layouts, texture pixels -> DDS (one-way)
        if (to.endian == kLittle && a.target->endian != kLittle) renderengine_to_pc(a);
        // PC output: Xbox classes -> the 4 PC classes (DISPOSABLE takes the GPU data)
        if (to.num_resources != a.target->num_resources && to.num_resources == target_pc().num_resources) remap_xb2_to_pc(a);
        r.out = a.write(to);
        r.ok = true;
    } catch (const std::exception& e) {
        r.error = e.what();
    }
    return r;
}

ConvertReport convert_tree(const std::string& in_root, const std::string& out_root, const ConvertOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(in_root);
    struct Row {
        bool arena = false, ok = false;
        std::vector<TypeIssue> issues;
        std::string error;
    };
    std::vector<Row> rows(ds->blobs.size());
    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "convert";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        Row& row = rows[blob.info->index];
        if (!blob.error.empty()) {
            row.arena = true;
            row.error = blob.error;
            return;
        }
        if (!blob.is_arena) return;
        row.arena = true;
        ArenaConvertResult r = convert_arena(blob.data.data(), blob.data.size(), target_pc());
        row.ok = r.ok;
        row.issues = std::move(r.issues);
        row.error = std::move(r.error);
        if (r.ok && !opt.dry_run && blob.info->kind == BlobKind::Loose) {
            std::string rel = ds->containers[blob.info->container].rel;
            write_file(path_join(out_root, pc_output_name(rel)), r.out);
        }
    });

    ConvertReport rep;
    struct Block {
        uint64_t arenas = 0, objects = 0;
    };
    std::map<std::pair<uint32_t, std::string>, Block> blockers;
    std::string errors;
    for (const BlobInfo& b : ds->blobs) {
        const Row& row = rows[b.index];
        if (!row.arena) {
            ++rep.other_files;
            continue;
        }
        ++rep.arenas;
        if (row.ok) {
            ++rep.converted;
            continue;
        }
        ++rep.failed;
        if (!row.error.empty() && errors.size() < 8000) errors += "  " + ds->blob_path(b) + ": " + row.error + "\n";
        for (const TypeIssue& i : row.issues) {
            Block& k = blockers[{i.type_id, i.what}];
            ++k.arenas;
            k.objects += i.objects;
        }
    }
    rep.text = strf("convert: %llu arenas, %llu converted to RW4w32, %llu NOT converted (nothing written for them)\n",
                    (unsigned long long)rep.arenas, (unsigned long long)rep.converted, (unsigned long long)rep.failed);
    if (!blockers.empty()) {
        rep.text += "blocking types (type id, name, objects, arenas, reason):\n";
        for (const auto& kv : blockers)
            rep.text += strf("  0x%08X %-36s %9llu objects in %6llu arenas: %s\n", kv.first.first,
                             rw_type_name(kv.first.first), (unsigned long long)kv.second.objects,
                             (unsigned long long)kv.second.arenas, kv.first.second.c_str());
    }
    if (!errors.empty()) rep.text += "errors:\n" + errors;
    return rep;
}

} // namespace sk8
