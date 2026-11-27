// cmesh-test: every ClusteredMesh of the data set through the typed walker.
#include "sk8conv/arena.h"
#include "sk8conv/collision.h"
#include "sk8conv/source.h"
#include "sk8conv/typedesc.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

namespace sk8 {

namespace {

const uint32_t kTypeClusteredMesh = 0x00080006;

struct MeshRow {
    std::string path;
    uint32_t object = 0, arena_offset = 0, size = 0;
    ClusteredMeshInfo info;
    std::vector<uint8_t> raw;       // only when dumping
};

struct Totals {
    uint64_t arenas = 0, meshes = 0, bytes = 0;
    uint64_t layout_fail = 0, plaus_fail = 0, pad_nonzero_meshes = 0, pad_nonzero_bytes = 0, pad_zero_bytes = 0, covered = 0;
    uint64_t size_field_mismatch = 0, kd_not_at_60 = 0, max_ne_num_clusters = 0;
    uint64_t swap_issue = 0, unclaimed = 0, le_decode_fail = 0, le_hash_diff = 0, round_trip_fail = 0;
    uint64_t relayout_arenas = 0, relayout_moved = 0, relayout_fail = 0, w32_round_trip_fail = 0;
    uint64_t vertices = 0, normals = 0, units = 0, triangles = 0, unit_bytes = 0, branches = 0, clusters = 0;
    uint64_t modes[3] = {}, types[4] = {}, edge = 0, group = 0, surface = 0, unit_normal = 0;
    std::map<uint32_t, uint64_t> flags, id_sizes;
    std::vector<std::string> messages;
    std::vector<MeshRow> rows;
};

bool same_counts(const ClusteredMeshInfo& a, const ClusteredMeshInfo& b) {
    return a.hash == b.hash && a.vertices == b.vertices && a.units == b.units && a.triangles == b.triangles &&
           a.covered_bytes == b.covered_bytes && a.kd_branch_nodes == b.kd_branch_nodes && a.problems.empty() == b.problems.empty();
}

} // namespace

TestResult test_collision(const std::string& root, const CollisionTestOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    std::mutex mu;
    Totals t;
    auto note = [&](const std::string& s) {
        if (t.messages.size() < 40) t.messages.push_back(s);
    };
    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "cmesh-test";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.is_arena || !blob.error.empty()) return;
        Totals l;
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            if (a.target->endian != kBig) return;
            std::vector<uint32_t> meshes;
            for (const ArenaObject& ob : a.objects)
                if (ob.type_id == kTypeClusteredMesh && ob.in_file) meshes.push_back(ob.index);
            if (meshes.empty()) return;
            ++l.arenas;
            std::vector<std::vector<uint8_t>> orig;
            std::vector<ClusteredMeshInfo> be;
            for (uint32_t i : meshes) {
                const ArenaObject& ob = a.objects[i];
                orig.push_back(ob.data);
                ++l.meshes;
                l.bytes += ob.data.size();
                ClusteredMeshInfo info = decode_clustered_mesh(ob.data.data(), ob.data.size(), kBig, ob.offset);
                if (!info.problems.empty()) {
                    // a layout failure is the first (only) problem and leaves covered_bytes at 0
                    if (!info.covered_bytes) ++l.layout_fail;
                    else ++l.plaus_fail;
                    l.messages.push_back(strf("%s #%u: %s", blob.path.c_str(), i, info.problems[0].c_str()));
                }
                l.covered += info.covered_bytes;
                l.pad_zero_bytes += info.pad_zero;
                l.pad_nonzero_bytes += info.pad_nonzero;
                if (info.pad_nonzero) ++l.pad_nonzero_meshes;
                if (info.size_of_this != ob.data.size()) ++l.size_field_mismatch;
                if (info.kd_offset != 0x60) ++l.kd_not_at_60;
                if (info.max_clusters != info.num_clusters) ++l.max_ne_num_clusters;
                l.vertices += info.vertices;
                l.normals += info.normals;
                l.units += info.units;
                l.triangles += info.triangles;
                l.unit_bytes += info.unit_bytes;
                l.branches += info.kd_branch_nodes;
                l.clusters += info.num_clusters;
                for (int k = 0; k < 3; ++k) l.modes[k] += info.clusters_by_mode[k];
                for (int k = 0; k < 4; ++k) l.types[k] += info.units_by_type[k];
                l.edge += info.units_with_edge;
                l.group += info.units_with_group;
                l.surface += info.units_with_surface;
                l.unit_normal += info.units_with_normal;
                ++l.flags[info.flags];
                ++l.id_sizes[info.group_id_size * 16 + info.surface_id_size];
                MeshRow row;
                row.path = blob.path;
                row.object = i;
                row.arena_offset = ob.offset;
                row.size = uint32_t(ob.data.size());
                row.info = info;
                if (!opt.dump_dir.empty()) row.raw = ob.data;
                l.rows.push_back(std::move(row));
                be.push_back(std::move(info));
            }

            // BE -> LE through the type description
            {
                ArenaSwap sw(a, kBig);
                sw.run(false);
                for (const TypeIssue& is : sw.issues()) {
                    if (is.type_id != kTypeClusteredMesh) continue;
                    if (is.what.find("unclaimed") != std::string::npos) l.unclaimed += is.objects;
                    else l.swap_issue += is.objects;
                    l.messages.push_back(blob.path + ": " + is.what);
                }
            }
            for (size_t k = 0; k < meshes.size(); ++k) {
                const ArenaObject& ob = a.objects[meshes[k]];
                ClusteredMeshInfo le = decode_clustered_mesh(ob.data.data(), ob.data.size(), kLittle, ob.offset);
                if (!le.problems.empty()) {
                    ++l.le_decode_fail;
                    l.messages.push_back(strf("%s #%u (LE): %s", blob.path.c_str(), meshes[k], le.problems[0].c_str()));
                } else if (!same_counts(le, be[k])) {
                    ++l.le_hash_diff;
                }
                if (ob.arena_ptrs.size() < 2) {
                    ++l.swap_issue;
                    l.messages.push_back(blob.path + ": arena pointers were not recorded");
                }
            }

            // relayout: grow and re-align the main-memory objects, write RW4w32, read it back;
            // every mesh must decode to the same values at its new offset
            {
                Arena b = a;        // LE contents, pointer records
                std::vector<uint32_t> old_off;
                for (uint32_t i : meshes) old_off.push_back(b.objects[i].offset);
                bool grew = false;
                for (ArenaObject& ob : b.objects) {
                    if (ob.resource != 0 || ob.type_id == kTypeClusteredMesh || !ob.in_file) continue;
                    ob.data.resize(ob.data.size() + 40 + (ob.index % 3) * 4, 0);
                    grew = true;
                }
                if (grew) {
                    ++l.relayout_arenas;
                    b.target = &target_w32();      // contents are little-endian now
                    remap_xb2_to_pc(b);            // the PC output layout: 4 classes
                    std::vector<uint8_t> out = b.write(target_pc());
                    Arena c = Arena::parse(out.data(), out.size());
                    for (size_t k = 0; k < meshes.size(); ++k) {
                        const ArenaObject& ob = c.objects[meshes[k]];
                        if (ob.offset != old_off[k]) ++l.relayout_moved;
                        ClusteredMeshInfo m = decode_clustered_mesh(ob.data.data(), ob.data.size(), kLittle, ob.offset);
                        if (!m.problems.empty() || !same_counts(m, be[k])) {
                            ++l.relayout_fail;
                            l.messages.push_back(strf("%s #%u (after relayout): %s", blob.path.c_str(), meshes[k],
                                                      m.problems.empty() ? "decoded values differ" : m.problems[0].c_str()));
                        }
                    }
                }
            }

            // container round trip with the meshes converted: w32 file -> parse -> LE -> BE == input
            {
                std::vector<uint8_t> w32 = a.write(target_w32());
                Arena c = Arena::parse(w32.data(), w32.size());
                ArenaSwap sw(c, kLittle);
                sw.run(false);
                for (size_t k = 0; k < meshes.size(); ++k)
                    if (c.objects[meshes[k]].data != orig[k]) ++l.w32_round_trip_fail;
            }
            // LE -> BE in place
            {
                ArenaSwap sw(a, kLittle);
                sw.run(false);
                for (size_t k = 0; k < meshes.size(); ++k)
                    if (a.objects[meshes[k]].data != orig[k]) ++l.round_trip_fail;
            }
        } catch (const std::exception& e) {
            ++l.swap_issue;
            l.messages.push_back(blob.path + ": " + e.what());
        }
        std::lock_guard<std::mutex> lock(mu);
#define SK8_ADD(f) t.f += l.f
        SK8_ADD(arenas); SK8_ADD(meshes); SK8_ADD(bytes); SK8_ADD(layout_fail); SK8_ADD(plaus_fail);
        SK8_ADD(pad_nonzero_meshes); SK8_ADD(pad_nonzero_bytes); SK8_ADD(pad_zero_bytes); SK8_ADD(covered);
        SK8_ADD(size_field_mismatch); SK8_ADD(kd_not_at_60); SK8_ADD(max_ne_num_clusters); SK8_ADD(swap_issue);
        SK8_ADD(unclaimed); SK8_ADD(le_decode_fail); SK8_ADD(le_hash_diff); SK8_ADD(round_trip_fail);
        SK8_ADD(relayout_arenas); SK8_ADD(relayout_moved); SK8_ADD(relayout_fail); SK8_ADD(w32_round_trip_fail);
        SK8_ADD(vertices); SK8_ADD(normals); SK8_ADD(units); SK8_ADD(triangles); SK8_ADD(unit_bytes);
        SK8_ADD(branches); SK8_ADD(clusters); SK8_ADD(edge); SK8_ADD(group); SK8_ADD(surface); SK8_ADD(unit_normal);
#undef SK8_ADD
        for (int k = 0; k < 3; ++k) t.modes[k] += l.modes[k];
        for (int k = 0; k < 4; ++k) t.types[k] += l.types[k];
        for (auto& kv : l.flags) t.flags[kv.first] += kv.second;
        for (auto& kv : l.id_sizes) t.id_sizes[kv.first] += kv.second;
        for (auto& m : l.messages) note(m);
        for (auto& r : l.rows) t.rows.push_back(std::move(r));
    });

    // deterministic order whatever the thread schedule
    std::sort(t.rows.begin(), t.rows.end(), [](const MeshRow& a, const MeshRow& b) {
        return a.path != b.path ? a.path < b.path : a.object < b.object;
    });
    if (!opt.dump_dir.empty()) {
        std::string index = "n\tpath\tobject\tarena_offset\tsize\ttriangles\tunits\tvertices\tcorner_x\tcorner_y\tcorner_z\tsurface_sum\thash\n";
        uint32_t n = 0;
        for (const MeshRow& r : t.rows) {
            if (opt.dump_limit && n >= opt.dump_limit) break;
            write_file(path_join(opt.dump_dir, strf("%05u.cmesh", n)), r.raw);
            index += strf("%u\t%s\t%u\t%u\t%u\t%llu\t%llu\t%llu\t%.9g\t%.9g\t%.9g\t%llu\t%016llX\n", n, r.path.c_str(), r.object,
                          r.arena_offset, r.size, (unsigned long long)r.info.triangles, (unsigned long long)r.info.units,
                          (unsigned long long)r.info.vertices, r.info.corner_sum[0], r.info.corner_sum[1], r.info.corner_sum[2],
                          (unsigned long long)r.info.surface_sum, (unsigned long long)r.info.hash);
            ++n;
        }
        write_text(path_join(opt.dump_dir, "index.tsv"), index);
    }

    TestResult res;
    res.failures = t.layout_fail + t.plaus_fail + t.pad_nonzero_meshes + t.swap_issue + t.unclaimed + t.le_decode_fail +
                   t.le_hash_diff + t.round_trip_fail + t.relayout_fail + t.w32_round_trip_fail;
    std::string& s = res.report;
    auto u = [](uint64_t v) { return (unsigned long long)v; };
    s += strf("cmesh-test: %llu ClusteredMesh objects in %llu arenas, %llu bytes\n", u(t.meshes), u(t.arenas), u(t.bytes));
    s += strf("  layout (walker driven by the mesh header): %llu failures; typed runs cover %llu bytes, padding %llu zero bytes, "
              "%llu non-zero bytes in %llu meshes\n",
              u(t.layout_fail), u(t.covered), u(t.pad_zero_bytes), u(t.pad_nonzero_bytes), u(t.pad_nonzero_meshes));
    s += strf("  covered + padding = %llu bytes (object bytes %llu)\n", u(t.covered + t.pad_zero_bytes + t.pad_nonzero_bytes), u(t.bytes));
    s += strf("  plausibility (vertices in the box, vertex ids, unit totals, KD-tree parents/axes/children/leaf order): %llu failures\n",
              u(t.plaus_fail));
    s += strf("  swap BE -> LE: %llu issues, %llu objects with unclaimed non-zero bytes; LE decode failures %llu, LE values differ %llu\n",
              u(t.swap_issue), u(t.unclaimed), u(t.le_decode_fail), u(t.le_hash_diff));
    s += strf("  swap twice (BE -> LE -> BE) differs: %llu; through an RW4w32 file and back differs: %llu\n", u(t.round_trip_fail),
              u(t.w32_round_trip_fail));
    s += strf("  relayout (other main-memory objects grown, PC RW4w32 (4 classes) written and re-read): %llu arenas, %llu meshes moved, %llu failures\n",
              u(t.relayout_arenas), u(t.relayout_moved), u(t.relayout_fail));
    s += strf("  content: %llu clusters (float %llu, 16-bit %llu, 32-bit %llu), %llu vertices, %llu normals, %llu units "
              "(old-tri %llu, tri %llu, quad %llu, list %llu), %llu triangles, %llu unit bytes, %llu KD branch nodes\n",
              u(t.clusters), u(t.modes[0]), u(t.modes[1]), u(t.modes[2]), u(t.vertices), u(t.normals), u(t.units), u(t.types[0]),
              u(t.types[1]), u(t.types[2]), u(t.types[3]), u(t.triangles), u(t.unit_bytes), u(t.branches));
    s += strf("  units with edge codes %llu, group id %llu, surface id %llu, UNITFLAG_NORMAL %llu\n", u(t.edge), u(t.group),
              u(t.surface), u(t.unit_normal));
    s += "  mFlags:";
    for (auto& kv : t.flags) s += strf(" 0x%X x%llu", kv.first, u(kv.second));
    s += "; (group id size, surface id size):";
    for (auto& kv : t.id_sizes) s += strf(" (%u, %u) x%llu", kv.first >> 4, kv.first & 15, u(kv.second));
    s += strf("\n  mSizeOfThis != object size: %llu; KDTree not at 0x60: %llu; mMaxClusters != mNumClusters: %llu\n",
              u(t.size_field_mismatch), u(t.kd_not_at_60), u(t.max_ne_num_clusters));
    for (const std::string& m : t.messages) s += "  ! " + m + "\n";
    s += strf("cmesh-test: %llu failures\n", u(res.failures));
    return res;
}

} // namespace sk8
