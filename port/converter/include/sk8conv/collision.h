// rw::collision arena objects (packages/rwphysics_base/5.01.00): the typed walk of a
// ClusteredMesh block and an endian-independent decoder used to verify conversions.
//
// A ClusteredMesh object is one block:
//   0x00 ClusteredMesh header (0x60)           Aggregate {AABBox, vTable, tag bits, volumes} + mesh fields
//   KDTree (0x30) + BranchNode[numBranchNodes] (32 bytes each, 16-aligned)
//   unsigned int mCluster[mMaxClusters]         offsets of the clusters from the mesh
//   clusters (16-aligned): 16-byte header, vertices (float4 | int32 x3 origin + uint16 x3 | int32 x3),
//                          normals (float4), unit stream (bytes)
// mKDTree, mCluster and KDTree::m_branchNodes are offsets from the start of the arena.
// The unit stream is byte-oriented: type/flags, [count], vertex ids, [edge codes], [group id],
// [surface id]; two-byte ids are read low byte first by the game on every platform
// (rwcclusteredmesh.cpp GetUnitVolumes: id = b[0] + b[1] * 256), so the stream is never swapped.
#pragma once
#include "sk8conv/endian.h"
#include "sk8conv/job.h"
#include "sk8conv/selftest.h"

#include <string>
#include <vector>

namespace sk8 {

// One typed run of a ClusteredMesh block.
struct CMeshRegion {
    enum Kind : uint8_t {
        Header,         // 0x60 bytes, described by the field table
        KdHeader,       // 0x30 bytes
        KdBranch,       // count x 32 bytes: 6 x u32, 2 x f32
        ClusterTable,   // count x u32
        ClusterHeader,  // 4 x u16, 3 x u8, 5 pad bytes
        VertexFloat,    // count x 4 f32
        VertexOrigin,   // 3 x i32 (16-bit mode)
        Vertex16,       // count x 3 u16
        Vertex32,       // count x 3 i32
        Normals,        // count x 4 f32
        Units,          // count bytes
    };
    Kind kind;
    uint32_t offset;    // from the start of the object
    uint32_t count;
    uint32_t cluster;   // cluster index for the cluster regions
};

// Reads the mesh's own header fields (in byte order `e`) and lists every typed run. `arena_offset`
// is the object's offset in the arena (its pointers are arena-relative). Throws sk8::Error when
// the layout is not self-consistent (a run past the end of the object, overlapping runs, a unit
// stream that does not end at its recorded size).
std::vector<CMeshRegion> clustered_mesh_layout(const uint8_t* p, size_t n, Endian e, uint32_t arena_offset);

struct ClusteredMeshInfo {
    uint32_t num_clusters = 0, max_clusters = 0, num_units = 0, max_units = 0, size_of_this = 0;
    uint32_t flags = 0, group_id_size = 0, surface_id_size = 0;
    uint32_t kd_offset = 0, kd_branch_nodes = 0, kd_entries = 0;
    float granularity = 0;
    uint64_t vertices = 0, normals = 0, units = 0, triangles = 0, unit_bytes = 0;
    uint32_t clusters_by_mode[3] = {};
    uint64_t units_by_type[4] = {};
    uint64_t units_with_edge = 0, units_with_group = 0, units_with_surface = 0, units_with_normal = 0;
    uint64_t covered_bytes = 0;         // bytes of the typed runs
    uint64_t pad_zero = 0, pad_nonzero = 0;     // the rest of the object
    double corner_sum[3] = {};          // sum of the corner positions of every triangle (cross-checks)
    uint64_t surface_sum = 0;           // sum of the surface id of every triangle
    uint64_t hash = 0;                  // FNV-1a over every decoded value: equal for the BE and LE form
    std::vector<std::string> problems;  // plausibility failures (empty = fine)
};

// Decodes a mesh in byte order `e` and checks it: vertices inside the mesh bounding box (within
// the compression granularity), unit vertex ids below the cluster's vertex count, unit and
// cluster totals, KD-tree parents / axes / child indices, and the KD-tree leaves naming the
// units in order (ClusteredMesh::IsValid, rwcclusteredmesh.cpp:330-497).
ClusteredMeshInfo decode_clustered_mesh(const uint8_t* p, size_t n, Endian e, uint32_t arena_offset);

struct CollisionTestOptions : TestOptions {
    std::string dump_dir;       // when set: writes every mesh as <dir>/<n>.cmesh plus index.tsv
    uint32_t dump_limit = 0;    // 0 = all
};

// Every ClusteredMesh of the data set: layout covers the object, BE -> LE -> BE is the identity,
// the decoded values of the LE form equal those of the BE form, plausibility checks pass, and
// the arena-relative pointers follow the object when the arena is laid out again.
TestResult test_collision(const std::string& root, const CollisionTestOptions& opt);

} // namespace sk8
