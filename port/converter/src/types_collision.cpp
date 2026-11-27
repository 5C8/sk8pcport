// rw::collision arena types (packages/rwphysics_base/5.01.00): ClusteredMesh (0x80006) with its
// KDTree and clusters, TriangleKDTreeProcedural (0x80003) and AABBox (0x80005). Volume (0x80001)
// is in types_simple.cpp.
//
// The census finds only ClusteredMesh in the shipped data (3,320 objects); the other two are
// registered by the game (sk8/code/util/arenasystem.cpp:90-97) and described from their headers,
// but no shipped object exercises them.
#include "sk8conv/collision.h"
#include "sk8conv/typedesc.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace sk8 {

namespace {

// ---- layouts (32-bit)
//
// rw::collision::Aggregate, include/cmn/rw/collision/aggregate.h:59-63
//   0x00 AABBox m_AABB          min, max: rw::math::vpu::Vector3 = 4 floats each (x, y, z, pad)
//   0x20 VTable* m_vTable        set by Fixup (the file holds the writer's pointer value)
//   0x24 u32 m_numTagBits; 0x28 u32 m_numVolumes; 0x2C u32 pad
// rw::collision::ClusteredMesh : Procedural : Aggregate, include/cmn/rw/collision/clusteredmesh.h:45-60
//   0x30 KDTree* mKDTree         arena-relative (CommonFixupCode, rwcclusteredmesh.cpp:1649)
//   0x34 u32* mCluster           arena-relative; the entries are offsets from the mesh (GetCluster)
//   0x38 u32 mNumClusters, mMaxClusters, mNumUnits, mMaxUnits
//   0x48 float mVertexCompressionGranularity; 0x4C u32 mSizeOfThis
//   0x50 u16 mFlags, mDefaultGroupId, mDefaultSurfaceId
//   0x56 u8 mDefaultEdgeAngle, mGroupIdSize, mSurfaceIdSize; 0x59 padding to 0x60
// rw::collision::KDTree, include/cmn/rw/collision/kdtree.h:421-424
//   0x00 BranchNode* m_branchNodes   KDTree::Fixup (rwckdtree.cpp:281) adds (kdtree - iterator->offset),
//                                    where iterator->offset is the arena offset of the owning object:
//                                    the file holds (offset of the nodes from the KDTree) + (arena
//                                    offset of the object). It moves with the object like the others.
//   0x04 u32 m_numBranchNodes, m_numEntries; 0x0C pad; 0x10 AABBox m_bbox      (0x30 bytes)
// KDTree::BranchNode (kdtree.h:60-66): u32 m_parent, m_axis; NodeRef m_childRefs[2] {u32 m_content,
//   m_index}; float m_extents[2]                                                (32 bytes)
// ClusteredMeshCluster (clusteredmesh.h:236-246): u16 unitCount, unitDataSize, unitDataStart,
//   normalStart; u8 vertexCount, normalCount, compressionMode; u8 padding[5]; Vector3 vertexArray[]
//   unitDataStart / normalStart count 16-byte quadwords from vertexArray.
const uint32_t kMeshHeaderSize = 0x60, kKdHeaderSize = 0x30, kBranchSize = 32, kClusterHeaderSize = 16;
enum { kUnitTypeMask = 15, kUnitTriList = 3, kUnitQuad = 2, kUnitNormal = 16, kUnitEdge = 32, kUnitGroup = 64, kUnitSurface = 128 };
enum { kCmFlagInt16Normal = 2, kCmFlag20BitClusterIndex = 4 };

uint32_t region_bytes(const CMeshRegion& r) {
    switch (r.kind) {
    case CMeshRegion::Header: return kMeshHeaderSize;
    case CMeshRegion::KdHeader: return kKdHeaderSize;
    case CMeshRegion::KdBranch: return r.count * kBranchSize;
    case CMeshRegion::ClusterTable: return r.count * 4;
    case CMeshRegion::ClusterHeader: return kClusterHeaderSize;
    case CMeshRegion::VertexFloat: return r.count * 16;
    case CMeshRegion::VertexOrigin: return 12;
    case CMeshRegion::Vertex16: return r.count * 6;
    case CMeshRegion::Vertex32: return r.count * 12;
    case CMeshRegion::Normals: return r.count * 16;
    case CMeshRegion::Units: return r.count;
    }
    return 0;
}

// Size of the unit at `u` (ClusteredMesh::GetUnitSize, rwcclusteredmesh.cpp:753-782). 0 when it
// does not fit in `avail` bytes.
template <class R>
uint32_t unit_size(const R& rd, uint32_t u, uint32_t avail, uint32_t group_size, uint32_t surface_size) {
    if (avail < 1) return 0;
    const uint8_t f = rd.r8(u);
    uint32_t i = 1, tris = 1;
    switch (f & kUnitTypeMask) {
    case kUnitQuad: tris = 2; break;
    case kUnitTriList:
        if (avail < 2) return 0;
        tris = rd.r8(u + i++);
        break;
    default: break;
    }
    i += tris + 2;
    if (f & kUnitEdge) i += tris + 2;
    if (f & kUnitGroup) i += group_size;
    if (f & kUnitSurface) i += surface_size;
    return i <= avail ? i : 0;
}

// The typed runs of a mesh, from its own header fields. R has r8 / r16 / r32 (source values) and
// size().
template <class R>
std::vector<CMeshRegion> layout(const R& rd, uint32_t arena_offset) {
    std::vector<CMeshRegion> out;
    const uint64_t n = rd.size();
    if (n < kMeshHeaderSize) throw Error("ClusteredMesh smaller than its header");
    auto add = [&](CMeshRegion::Kind k, uint64_t off, uint32_t count, uint32_t cluster) {
        CMeshRegion r{k, uint32_t(off), count, cluster};
        if (off > n || region_bytes(r) > n - off)
            throw Error(strf("ClusteredMesh run %d of %u elements at 0x%llX runs past the object end 0x%llX", int(k),
                             count, (unsigned long long)off, (unsigned long long)n));
        if (region_bytes(r)) out.push_back(r);
    };
    auto rel = [&](uint32_t ptr, const char* what) -> uint32_t {
        if (ptr < arena_offset || ptr - arena_offset >= n)
            throw Error(strf("ClusteredMesh %s 0x%X is not inside the object (arena offset 0x%X, size 0x%llX)", what, ptr,
                             arena_offset, (unsigned long long)n));
        return ptr - arena_offset;
    };
    add(CMeshRegion::Header, 0, 1, 0);
    const uint32_t kd = rel(rd.r32(0x30), "mKDTree");
    const uint32_t table = rel(rd.r32(0x34), "mCluster");
    const uint32_t num_clusters = rd.r32(0x38), max_clusters = rd.r32(0x3C);
    const uint32_t group_size = rd.r8(0x57), surface_size = rd.r8(0x58);
    if (num_clusters > max_clusters) throw Error("ClusteredMesh mNumClusters > mMaxClusters");
    if (group_size > 2 || surface_size > 2) throw Error("ClusteredMesh id size above 2 bytes");
    if (uint64_t(max_clusters) * 4 > n) throw Error("ClusteredMesh mMaxClusters does not fit the object");

    add(CMeshRegion::KdHeader, kd, 1, 0);
    const uint32_t branches = rd.r32(kd + 4);
    if (branches) {
        if (uint64_t(branches) * kBranchSize > n) throw Error("KDTree branch node count does not fit the object");
        add(CMeshRegion::KdBranch, uint64_t(kd) + rel(rd.r32(kd), "KDTree::m_branchNodes"), branches, 0);
    }
    add(CMeshRegion::ClusterTable, table, max_clusters, 0);

    for (uint32_t ci = 0; ci < num_clusters; ++ci) {
        const uint64_t c = rd.r32(table + ci * 4);
        add(CMeshRegion::ClusterHeader, c, 1, ci);
        const uint32_t co = uint32_t(c);
        const uint32_t unit_count = rd.r16(co), unit_bytes = rd.r16(co + 2), unit_start = rd.r16(co + 4),
                       normal_start = rd.r16(co + 6);
        const uint32_t verts = rd.r8(co + 8), normals = rd.r8(co + 9), mode = rd.r8(co + 10);
        const uint64_t va = c + kClusterHeaderSize;
        uint32_t vert_bytes = 0;
        switch (mode) {
        case 0:
            add(CMeshRegion::VertexFloat, va, verts, ci);
            vert_bytes = verts * 16;
            break;
        case 1:
            add(CMeshRegion::VertexOrigin, va, 1, ci);
            add(CMeshRegion::Vertex16, va + 12, verts, ci);
            vert_bytes = 12 + verts * 6;
            break;
        case 2:
            add(CMeshRegion::Vertex32, va, verts, ci);
            vert_bytes = verts * 12;
            break;
        default: throw Error(strf("ClusteredMesh cluster %u: unknown vertex compression mode %u", ci, mode));
        }
        // ClusteredMesh::IsValid, rwcclusteredmesh.cpp:343-369
        if (normal_start != align_up(vert_bytes, 16) / 16 || unit_start != normal_start + normals)
            throw Error(strf("ClusteredMesh cluster %u: normalStart %u / unitDataStart %u do not follow %u vertices (mode %u) and %u normals",
                             ci, normal_start, unit_start, verts, mode, normals));
        add(CMeshRegion::Normals, va + uint64_t(normal_start) * 16, normals, ci);
        const uint64_t ud = va + uint64_t(unit_start) * 16;
        add(CMeshRegion::Units, ud, unit_bytes, ci);
        // the unit stream must hold exactly unitCount units in unitDataSize bytes
        uint32_t at = 0, units = 0;
        while (at < unit_bytes) {
            const uint32_t s = unit_size(rd, uint32_t(ud) + at, unit_bytes - at, group_size, surface_size);
            if (!s) throw Error(strf("ClusteredMesh cluster %u: unit %u at 0x%X runs past the unit data (0x%X bytes)", ci, units, at, unit_bytes));
            at += s;
            ++units;
        }
        if (units != unit_count)
            throw Error(strf("ClusteredMesh cluster %u: %u units in the stream, header says %u", ci, units, unit_count));
    }
    // no two runs may share a byte
    std::vector<std::pair<uint32_t, uint32_t>> ext;
    for (const CMeshRegion& r : out) ext.push_back({r.offset, r.offset + region_bytes(r)});
    std::sort(ext.begin(), ext.end());
    for (size_t i = 1; i < ext.size(); ++i)
        if (ext[i].first < ext[i - 1].second)
            throw Error(strf("ClusteredMesh runs overlap at 0x%X", ext[i].first));
    return out;
}

struct RawReader {
    const uint8_t* p;
    size_t n;
    Endian e;
    size_t size() const { return n; }
    void need(uint64_t o, uint32_t k) const {
        if (o + k > n) throw Error(strf("ClusteredMesh read at 0x%llX past the object end 0x%zX", (unsigned long long)o, n));
    }
    uint8_t r8(uint32_t o) const { need(o, 1); return p[o]; }
    uint16_t r16(uint32_t o) const { need(o, 2); return e.r16(p + o); }
    uint32_t r32(uint32_t o) const { need(o, 4); return e.r32(p + o); }
    float f32(uint32_t o) const {
        uint32_t v = r32(o);
        float f;
        memcpy(&f, &v, 4);
        return f;
    }
};

struct CtxReader {
    SwapContext& c;
    size_t size() const { return c.size(); }
    uint8_t r8(uint32_t o) const { return c.r8(o); }
    uint16_t r16(uint32_t o) const { return c.r16(o); }
    uint32_t r32(uint32_t o) const { return c.r32(o); }
};

// ---- field tables

const FieldDesc kKdTreeFields[] = {
    // an arena pointer only when there are branch nodes (kd_tree below); with none the slot holds
    // a meaningless number (139 shipped meshes: NULL minus the writer's relocation)
    SK8_FIELD("m_branchNodes", 0x00, PointerSlot),
    SK8_FIELD("m_numBranchNodes", 0x04, U32),
    SK8_FIELD("m_numEntries", 0x08, U32),
    SK8_FIELD("pad", 0x0C, U32),
    SK8_ARRAY("m_bbox", 0x10, F32, 8),
};
SK8_STRUCT_DESC(kKdTree, "rw::collision::KDTree", 0x30, kKdTreeFields, nullptr);

const FieldDesc kBranchFields[] = {
    SK8_FIELD("m_parent", 0x00, U32),
    SK8_FIELD("m_axis", 0x04, U32),
    SK8_ARRAY("m_childRefs", 0x08, U32, 4),
    SK8_ARRAY("m_extents", 0x18, F32, 2),
};
SK8_STRUCT_DESC(kBranch, "rw::collision::KDTree::BranchNode", 32, kBranchFields, nullptr);

const FieldDesc kClusterHeaderFields[] = {
    SK8_FIELD("unitCount", 0x00, U16),
    SK8_FIELD("unitDataSize", 0x02, U16),
    SK8_FIELD("unitDataStart", 0x04, U16),
    SK8_FIELD("normalStart", 0x06, U16),
    SK8_FIELD("vertexCount", 0x08, U8),
    SK8_FIELD("normalCount", 0x09, U8),
    SK8_FIELD("compressionMode", 0x0A, U8),
    SK8_ARRAY("padding", 0x0B, Bytes, 5),
};
SK8_STRUCT_DESC(kClusterHeader, "rw::collision::ClusteredMeshCluster", 16, kClusterHeaderFields, nullptr);

uint32_t own_arena_offset(SwapContext& c, const char* what) {
    if (!c.arena()) throw Error(std::string(what) + ": arena-relative pointers need the arena (object offset)");
    return c.arena()->arena().objects[c.object_index()].offset;
}

// Everything after the 0x60-byte header, by the mesh's own fields.
void clustered_mesh_body(SwapContext& c, uint32_t base) {
    if (base != 0) throw Error("ClusteredMesh is not at the start of its object");
    const uint32_t self = own_arena_offset(c, "ClusteredMesh");
    if (c.r16(0x50) & kCmFlagInt16Normal) {
        // no decoder for 16-bit normals in this code base (the flag is never tested); refuse
        // rather than guess the element width
        throw Error("CMFLAG_INT16NORMAL is set: 16-bit normal layout is not described");
    }
    CtxReader rd{c};
    for (const CMeshRegion& r : layout(rd, self)) {
        switch (r.kind) {
        case CMeshRegion::Header: break;                               // the field table did it
        case CMeshRegion::KdHeader: c.apply(kKdTree, r.offset, 1); break;
        case CMeshRegion::KdBranch:
            c.arena_pointer(c.r32(0x30) - self);        // KDTree::m_branchNodes
            c.apply(kBranch, r.offset, r.count);
            break;
        case CMeshRegion::ClusterTable: c.swap(r.offset, 4, r.count); break;
        case CMeshRegion::ClusterHeader: c.apply(kClusterHeader, r.offset, 1); break;
        case CMeshRegion::VertexFloat: c.swap(r.offset, 4, uint64_t(r.count) * 4); break;
        case CMeshRegion::VertexOrigin: c.swap(r.offset, 4, 3); break;
        case CMeshRegion::Vertex16: c.swap(r.offset, 2, uint64_t(r.count) * 3); break;
        case CMeshRegion::Vertex32: c.swap(r.offset, 4, uint64_t(r.count) * 3); break;
        case CMeshRegion::Normals: c.swap(r.offset, 4, uint64_t(r.count) * 4); break;
        case CMeshRegion::Units: c.claim(r.offset, r.count); break;      // byte stream
        }
    }
}

const FieldDesc kClusteredMeshFields[] = {
    SK8_ARRAY("m_AABB", 0x00, F32, 8),
    SK8_FIELD("m_vTable", 0x20, PointerSlot),
    SK8_FIELD("m_numTagBits", 0x24, U32),
    SK8_FIELD("m_numVolumes", 0x28, U32),
    SK8_FIELD("pad", 0x2C, U32),
    SK8_PTR_ARENA_OPAQUE("mKDTree", 0x30),
    SK8_PTR_ARENA_OPAQUE("mCluster", 0x34),
    SK8_FIELD("mNumClusters", 0x38, U32),
    SK8_FIELD("mMaxClusters", 0x3C, U32),
    SK8_FIELD("mNumUnits", 0x40, U32),
    SK8_FIELD("mMaxUnits", 0x44, U32),
    SK8_FIELD("mVertexCompressionGranularity", 0x48, F32),
    SK8_FIELD("mSizeOfThis", 0x4C, U32),
    SK8_FIELD("mFlags", 0x50, U16),
    SK8_FIELD("mDefaultGroupId", 0x52, U16),
    SK8_FIELD("mDefaultSurfaceId", 0x54, U16),
    SK8_FIELD("mDefaultEdgeAngle", 0x56, U8),
    SK8_FIELD("mGroupIdSize", 0x57, U8),
    SK8_FIELD("mSurfaceIdSize", 0x58, U8),
    SK8_ARRAY("padding", 0x59, Bytes, 7),
};
SK8_STRUCT_DESC(kClusteredMesh, "rw::collision::ClusteredMesh", 0x60, kClusteredMeshFields, clustered_mesh_body);

// ---- RWCOBJECTTYPE_TRIANGLEKDTREEPROCEDURAL (0x80003); no shipped object
// include/cmn/rw/collision/trianglekdtreeprocedural.h:31-47: Aggregate (0x30), then
//   0x30 u32 m_numVerts; 0x34 Triangle* m_tris; 0x38 Vector3* m_verts; 0x3C KDTree* m_map;
//   0x40 u32* m_flags          all four arena-relative (rwctrianglekdtreeprocedural.cpp:501-546,
//   whose Unfix also lists what to swap: m_verts[m_numVerts], m_tris[m_numVolumes] (4 x u32),
//   m_flags[(m_numVolumes + 7) >> 3] (u32)).
void triangle_kdtree_body(SwapContext& c, uint32_t base) {
    if (base != 0) throw Error("TriangleKDTreeProcedural is not at the start of its object");
    const uint32_t self = own_arena_offset(c, "TriangleKDTreeProcedural");
    auto rel = [&](uint32_t field, const char* what) -> uint32_t {
        const uint32_t ptr = c.r32(field);
        if (ptr < self || ptr - self >= c.size()) throw Error(strf("%s 0x%X is not inside the object", what, ptr));
        return ptr - self;
    };
    const uint32_t volumes = c.r32(0x28), verts = c.r32(0x30);
    c.swap(rel(0x34, "m_tris"), 4, uint64_t(volumes) * 4);
    c.swap(rel(0x38, "m_verts"), 4, uint64_t(verts) * 4);
    c.swap(rel(0x40, "m_flags"), 4, (uint64_t(volumes) + 7) >> 3);
    const uint32_t kd = rel(0x3C, "m_map");
    c.apply(kKdTree, kd, 1);
    const uint32_t branches = c.r32(kd + 4);
    if (branches) {
        c.arena_pointer(kd);
        const uint32_t bp = c.r32(kd);
        if (bp < self || uint64_t(bp - self) + kd >= c.size()) throw Error("KDTree::m_branchNodes is not inside the object");
        c.apply(kBranch, kd + (bp - self), branches);
    }
}
const FieldDesc kTriangleKdTreeFields[] = {
    SK8_ARRAY("m_AABB", 0x00, F32, 8),
    SK8_FIELD("m_vTable", 0x20, PointerSlot),
    SK8_FIELD("m_numTagBits", 0x24, U32),
    SK8_FIELD("m_numVolumes", 0x28, U32),
    SK8_FIELD("pad", 0x2C, U32),
    SK8_FIELD("m_numVerts", 0x30, U32),
    SK8_PTR_ARENA_OPAQUE("m_tris", 0x34),
    SK8_PTR_ARENA_OPAQUE("m_verts", 0x38),
    SK8_PTR_ARENA_OPAQUE("m_map", 0x3C),
    SK8_PTR_ARENA_OPAQUE("m_flags", 0x40),
};
SK8_STRUCT_DESC(kTriangleKdTree, "rw::collision::TriangleKDTreeProcedural", 0x44, kTriangleKdTreeFields, triangle_kdtree_body);

// ---- RWCOBJECTTYPE_BBOX (0x80005); no shipped object
// AABBoxTemplate<..., AABBoxMemoryDumpPolicy>, include/cmn/rw/collision/aabbox.h: m_min, m_max
// (Vector3, 16 bytes each); "needs no pointer fixups" (aabbox.h:36).
const FieldDesc kBBoxFields[] = {
    SK8_ARRAY("m_min", 0x00, F32, 4),
    SK8_ARRAY("m_max", 0x10, F32, 4),
};
SK8_STRUCT_DESC(kBBox, "rw::collision::AABBox", 0x20, kBBoxFields, nullptr);

uint64_t fnv(uint64_t h, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        h ^= (v >> (i * 8)) & 0xFF;
        h *= 0x100000001B3ull;
    }
    return h;
}

} // namespace

std::vector<CMeshRegion> clustered_mesh_layout(const uint8_t* p, size_t n, Endian e, uint32_t arena_offset) {
    RawReader rd{p, n, e};
    return layout(rd, arena_offset);
}

ClusteredMeshInfo decode_clustered_mesh(const uint8_t* p, size_t n, Endian e, uint32_t arena_offset) {
    ClusteredMeshInfo info;
    RawReader rd{p, n, e};
    auto bad = [&](const std::string& s) {
        if (info.problems.size() < 16) info.problems.push_back(s);
    };
    std::vector<CMeshRegion> regions;
    try {
        regions = layout(rd, arena_offset);
    } catch (const std::exception& ex) {
        bad(ex.what());
        return info;
    }
    uint64_t h = 0xCBF29CE484222325ull;
    float bmin[3], bmax[3];
    for (int k = 0; k < 3; ++k) {
        bmin[k] = rd.f32(k * 4);
        bmax[k] = rd.f32(0x10 + k * 4);
        if (!(bmin[k] <= bmax[k])) bad(strf("bounding box axis %d: min %g > max %g", k, bmin[k], bmax[k]));
    }
    for (uint32_t o = 0; o < 0x50; o += 4) h = fnv(h, rd.r32(o) - ((o == 0x30 || o == 0x34) ? arena_offset : 0));
    for (uint32_t o = 0x50; o < 0x56; o += 2) h = fnv(h, rd.r16(o));
    for (uint32_t o = 0x56; o < 0x59; ++o) h = fnv(h, rd.r8(o));
    info.num_clusters = rd.r32(0x38);
    info.max_clusters = rd.r32(0x3C);
    info.num_units = rd.r32(0x40);
    info.max_units = rd.r32(0x44);
    info.granularity = rd.f32(0x48);
    info.size_of_this = rd.r32(0x4C);
    info.flags = rd.r16(0x50);
    info.group_id_size = rd.r8(0x57);
    info.surface_id_size = rd.r8(0x58);
    info.kd_offset = rd.r32(0x30) - arena_offset;
    const uint32_t volumes = rd.r32(0x28);
    if (!(info.granularity > 0) || !std::isfinite(info.granularity)) bad(strf("granularity %g", info.granularity));
    if (info.num_units > info.max_units) bad("mNumUnits > mMaxUnits");
    if (info.size_of_this > n) bad(strf("mSizeOfThis 0x%X is larger than the object 0x%zX", info.size_of_this, n));
    if (volumes != info.num_units) bad(strf("m_numVolumes %u != mNumUnits %u", volumes, info.num_units));

    const float gran = info.granularity;
    std::vector<double> cv;      // decoded vertices of the current cluster
    const uint32_t default_surface = rd.r16(0x54);
    auto check_vertex = [&](uint32_t ci, uint32_t vi, const double v[3]) {
        cv.insert(cv.end(), v, v + 3);
        for (int k = 0; k < 3; ++k) {
            const double tol = 2.0 * gran + 1e-4 * std::max(1.0, std::fabs(v[k]));
            if (!(v[k] >= bmin[k] - tol && v[k] <= bmax[k] + tol)) {
                bad(strf("cluster %u vertex %u axis %d = %g outside the bounding box [%g, %g]", ci, vi, k, v[k], bmin[k], bmax[k]));
                return;
            }
        }
    };

    struct Cluster {
        uint32_t verts = 0, unit_count = 0, unit_bytes = 0, units_at = 0;
    };
    std::vector<Cluster> clusters(info.num_clusters);
    std::vector<uint8_t> cover(n, 0);
    int32_t origin[3] = {0, 0, 0};
    const uint32_t kd = info.kd_offset;
    uint32_t branch_at = 0;
    for (const CMeshRegion& r : regions) {
        const uint32_t bytes = region_bytes(r);
        memset(cover.data() + r.offset, 1, bytes);
        info.covered_bytes += bytes;
        switch (r.kind) {
        case CMeshRegion::Header: break;
        case CMeshRegion::KdHeader:
            info.kd_branch_nodes = rd.r32(kd + 4);
            info.kd_entries = rd.r32(kd + 8);
            h = fnv(h, info.kd_branch_nodes);
            h = fnv(h, info.kd_entries);
            for (uint32_t o = 0x10; o < 0x30; o += 4) h = fnv(h, rd.r32(kd + o));
            for (int k = 0; k < 3; ++k) {
                // the tree covers the mesh box
                const float tmin = rd.f32(kd + 0x10 + k * 4), tmax = rd.f32(kd + 0x20 + k * 4);
                if (!(tmin <= tmax)) bad(strf("KDTree bounding box axis %d: min %g > max %g", k, tmin, tmax));
            }
            break;
        case CMeshRegion::KdBranch:
            branch_at = r.offset;
            for (uint32_t o = 0; o < bytes; o += 4) h = fnv(h, rd.r32(r.offset + o));
            break;
        case CMeshRegion::ClusterTable:
            for (uint32_t i = 0; i < r.count; ++i) h = fnv(h, rd.r32(r.offset + i * 4));
            break;
        case CMeshRegion::ClusterHeader: {
            cv.clear();
            Cluster& c = clusters[r.cluster];
            c.unit_count = rd.r16(r.offset);
            c.unit_bytes = rd.r16(r.offset + 2);
            c.verts = rd.r8(r.offset + 8);
            const uint32_t mode = rd.r8(r.offset + 10);
            ++info.clusters_by_mode[mode];
            info.vertices += c.verts;
            info.normals += rd.r8(r.offset + 9);
            for (uint32_t o = 0; o < 8; o += 2) h = fnv(h, rd.r16(r.offset + o));
            for (uint32_t o = 8; o < 11; ++o) h = fnv(h, rd.r8(r.offset + o));
            break;
        }
        case CMeshRegion::VertexFloat:
            for (uint32_t i = 0; i < r.count; ++i) {
                double v[3];
                for (int k = 0; k < 3; ++k) v[k] = rd.f32(r.offset + i * 16 + k * 4);
                for (int k = 0; k < 4; ++k) h = fnv(h, rd.r32(r.offset + i * 16 + k * 4));
                check_vertex(r.cluster, i, v);
            }
            break;
        case CMeshRegion::VertexOrigin:
            for (int k = 0; k < 3; ++k) {
                origin[k] = int32_t(rd.r32(r.offset + k * 4));
                h = fnv(h, uint32_t(origin[k]));
            }
            break;
        case CMeshRegion::Vertex16:
            for (uint32_t i = 0; i < r.count; ++i) {
                double v[3];
                for (int k = 0; k < 3; ++k) {
                    const uint32_t q = rd.r16(r.offset + i * 6 + k * 2);
                    h = fnv(h, q);
                    v[k] = (double(origin[k]) + q) * gran;
                }
                check_vertex(r.cluster, i, v);
            }
            break;
        case CMeshRegion::Vertex32:
            for (uint32_t i = 0; i < r.count; ++i) {
                double v[3];
                for (int k = 0; k < 3; ++k) {
                    const int32_t q = int32_t(rd.r32(r.offset + i * 12 + k * 4));
                    h = fnv(h, uint32_t(q));
                    v[k] = double(q) * gran;
                }
                check_vertex(r.cluster, i, v);
            }
            break;
        case CMeshRegion::Normals:
            for (uint32_t i = 0; i < r.count; ++i) {
                double len = 0;
                for (int k = 0; k < 4; ++k) h = fnv(h, rd.r32(r.offset + i * 16 + k * 4));
                for (int k = 0; k < 3; ++k) len += double(rd.f32(r.offset + i * 16 + k * 4)) * rd.f32(r.offset + i * 16 + k * 4);
                if (!(len > 0.98 && len < 1.02)) bad(strf("cluster %u normal %u has squared length %g", r.cluster, i, len));
            }
            break;
        case CMeshRegion::Units: {
            Cluster& c = clusters[r.cluster];
            c.units_at = r.offset;
            info.unit_bytes += r.count;
            uint32_t at = 0;
            while (at < r.count) {
                const uint32_t u = r.offset + at;
                const uint8_t f = p[u];
                const uint32_t type = f & kUnitTypeMask;
                if (type > kUnitTriList) {
                    bad(strf("cluster %u: unit type %u", r.cluster, type));
                    break;
                }
                uint32_t i = 1, tris = 1;
                if (type == kUnitQuad) tris = 2;
                else if (type == kUnitTriList) tris = p[u + i++];
                ++info.units_by_type[type];
                ++info.units;
                info.triangles += tris;
                if (f & kUnitNormal) ++info.units_with_normal;
                if (f & kUnitEdge) ++info.units_with_edge;
                if (f & kUnitGroup) ++info.units_with_group;
                if (f & kUnitSurface) ++info.units_with_surface;
                for (uint32_t k = 0; k < tris + 2; ++k)
                    if (p[u + i + k] >= c.verts)
                        bad(strf("cluster %u: unit at 0x%X uses vertex %u of %u", r.cluster, at, p[u + i + k], c.verts));
                const uint32_t s = unit_size(rd, u, r.count - at, info.group_id_size, info.surface_id_size);
                for (uint32_t k = 0; k < s; ++k) h = fnv(h, p[u + k]);
                {
                    // triangle corners: a triangle 0 1 2, a quad 0 1 2 + 3 2 1, a list i i+1 i+2
                    auto corner = [&](uint32_t k) {
                        const uint32_t vi = p[u + i + k];
                        if (size_t(vi) * 3 + 2 < cv.size())
                            for (int a = 0; a < 3; ++a) info.corner_sum[a] += cv[vi * 3 + a];
                    };
                    if (type == kUnitQuad) {
                        for (uint32_t k : {0u, 1u, 2u, 3u, 2u, 1u}) corner(k);
                    } else {
                        for (uint32_t t = 0; t < tris; ++t)
                            for (uint32_t k = 0; k < 3; ++k) corner(t + k);
                    }
                    uint32_t sid = default_surface;
                    if (f & kUnitSurface) {
                        const uint32_t so = s - info.surface_id_size;
                        sid = p[u + so] + (info.surface_id_size == 2 ? p[u + so + 1] * 256u : 0u);
                    }
                    info.surface_sum += uint64_t(sid) * tris;
                }
                at += s;
            }
            break;
        }
        }
    }
    for (size_t i = 0; i < n; ++i) {
        if (cover[i]) continue;
        if (p[i]) ++info.pad_nonzero;
        else ++info.pad_zero;
    }
    uint64_t unit_total = 0;
    for (const Cluster& c : clusters) unit_total += c.unit_count;
    if (unit_total != info.num_units) bad(strf("clusters hold %llu units, mNumUnits is %u", (unsigned long long)unit_total, info.num_units));
    if (info.kd_entries != info.num_units) bad(strf("KDTree has %u entries, mNumUnits is %u", info.kd_entries, info.num_units));

    // KD-tree: depth first, child 0 before child 1; the leaves must name the units in order
    // (ClusteredMesh::IsValid, rwcclusteredmesh.cpp:372-494; KDTree::IsValid, rwckdtree.cpp:105)
    {
        const uint32_t shift = 16 + (info.flags & kCmFlag20BitClusterIndex), mask = (1u << shift) - 1;
        struct Node {
            uint32_t content, index, parent;
        };
        std::vector<Node> stack;
        stack.push_back({info.kd_branch_nodes ? 0xFFFFFFFFu : info.kd_entries, 0, 0});
        uint32_t next_branch = 0, cl = 0, off = 0, in_cluster = 0;
        uint64_t visited_units = 0, guard = 0;
        while (!stack.empty() && info.problems.size() < 16) {
            const Node nd = stack.back();
            stack.pop_back();
            if (++guard > uint64_t(info.kd_branch_nodes) * 2 + 2) {
                bad("KDTree walk does not terminate");
                break;
            }
            if (nd.content == 0xFFFFFFFFu) {
                if (nd.index >= info.kd_branch_nodes) {
                    bad(strf("KDTree child branch index %u of %u", nd.index, info.kd_branch_nodes));
                    continue;
                }
                if (nd.index != next_branch) bad(strf("KDTree branch %u visited out of order (expected %u)", nd.index, next_branch));
                ++next_branch;
                const uint32_t b = branch_at + nd.index * kBranchSize;
                if (rd.r32(b) != nd.parent) bad(strf("KDTree branch %u parent %u, expected %u", nd.index, rd.r32(b), nd.parent));
                const uint32_t axis = rd.r32(b + 4);
                if (axis > 2) {
                    bad(strf("KDTree branch %u axis %u", nd.index, axis));
                    continue;
                }
                for (int k = 0; k < 2; ++k) {
                    const float ext = rd.f32(b + 0x18 + k * 4);
                    const float tol = 2 * gran + 1e-3f * std::max(1.0f, std::fabs(ext));
                    if (!(ext >= bmin[axis] - tol && ext <= bmax[axis] + tol))
                        bad(strf("KDTree branch %u extent %g outside the box [%g, %g]", nd.index, ext, bmin[axis], bmax[axis]));
                }
                stack.push_back({rd.r32(b + 0x10), rd.r32(b + 0x14), nd.index});      // child 1
                stack.push_back({rd.r32(b + 0x08), rd.r32(b + 0x0C), nd.index});      // child 0, popped first
            } else {
                const uint32_t count = nd.content, first = nd.index;
                if (count) {
                    const uint32_t lo = first & mask, ci = first >> shift;
                    if (ci >= info.num_clusters) {
                        bad(strf("KDTree leaf names cluster %u of %u", ci, info.num_clusters));
                        continue;
                    }
                    if (ci != cl || lo != off)
                        bad(strf("KDTree leaf starts at cluster %u offset 0x%X, the next unit is cluster %u offset 0x%X", ci, lo, cl, off));
                }
                for (uint32_t i = 0; i < count; ++i) {
                    if (cl >= info.num_clusters) {
                        bad("KDTree leaves name more units than the clusters hold");
                        break;
                    }
                    const Cluster& c = clusters[cl];
                    const uint32_t s = off < c.unit_bytes
                                           ? unit_size(rd, c.units_at + off, c.unit_bytes - off, info.group_id_size, info.surface_id_size)
                                           : 0;
                    if (!s) {
                        bad(strf("KDTree leaf entry runs past the unit data of cluster %u", cl));
                        break;
                    }
                    off += s;
                    ++visited_units;
                    if (++in_cluster == c.unit_count) {
                        if (off != c.unit_bytes) bad(strf("cluster %u: units end at 0x%X, unitDataSize 0x%X", cl, off, c.unit_bytes));
                        ++cl;
                        off = 0;
                        in_cluster = 0;
                    }
                }
            }
        }
        if (info.problems.empty()) {
            if (next_branch != info.kd_branch_nodes) bad(strf("KDTree walk reached %u of %u branch nodes", next_branch, info.kd_branch_nodes));
            if (visited_units != info.num_units) bad(strf("KDTree leaves name %llu units, mNumUnits is %u", (unsigned long long)visited_units, info.num_units));
        }
    }
    info.hash = h;
    return info;
}

void register_types_collision() {
    register_type({0x00080006, "CLUSTEREDMESH", TypeClass::Described, &kClusteredMesh,
                   "rwphysics_base clusteredmesh.h:45-60,236-246, kdtree.h:60-66,421-424; rwcclusteredmesh.cpp:1615 (Fixup), 1649 (CommonFixupCode), 753 (GetUnitSize)"});
    register_type({0x00080003, "TRIANGLEKDTREEPROCEDURAL", TypeClass::Described, &kTriangleKdTree,
                   "rwphysics_base trianglekdtreeprocedural.h:31-47, rwctrianglekdtreeprocedural.cpp:501-546; no shipped object"});
    register_type({0x00080005, "BBOX", TypeClass::Described, &kBBox,
                   "rwphysics_base aabbox.h:36 (no fixups); no shipped object"});
}

} // namespace sk8
