// Simple fixed-layout types outside rw::core whose headers leave no doubt, and which the PC build
// keeps as they are (platform-independent "cmn" headers). The census (docs/census) says which
// types ship; renderengine resource types, ClusteredMesh and the pegasus types belong to their
// own lanes (src/types_<lane>.cpp).
#include "sk8conv/typedesc.h"

namespace sk8 {

namespace {

// ---- RWCOBJECTTYPE_VOLUME (0x80001), 96 bytes
// rw::collision::Volume, packages/rwphysics_base/5.01.00/include/cmn/rw/collision/volume.h:1032-1074;
// fixup source/collision/core/volume/rwcvolume.cpp:300-312 (Volume::Fixup):
//   vTable holds the VolumeType enum in the file and becomes vTableArray[type];
//   for VOLUMETYPEAGGREGATE, aggregateData.agg is an arena object id.
//   0x00 Matrix44Affine transform   4 x Vector3 (16 bytes each: x, y, z, pad)
//   0x40 VTable* vTable             file: VolumeType
//   0x44 union (12 bytes)           aggregate {Aggregate* agg} | sphere {void*} | capsule {float hh}
//                                   | triangle {float edgeCos0..2} | box {float hx, hy, hz}
//                                   | cylinder {float hh, innerRadius}
//   0x50 float radius; 0x54 u32 groupID; 0x58 u32 surfaceID; 0x5C u32 m_flags
enum { kVolNull, kVolSphere, kVolCapsule, kVolTriangle, kVolBox, kVolCylinder, kVolAggregate, kVolCount };

void volume_union(SwapContext& c, uint32_t base) {
    const uint32_t type = c.r32(base + 0x40);
    const uint32_t u = base + 0x44;
    unsigned words = 0;        // 32-bit members of the active union variant
    switch (type) {
    case kVolNull: words = 0; break;
    case kVolSphere: words = 1; break;       // void* nothing
    case kVolCapsule: words = 1; break;
    case kVolTriangle: words = 3; break;
    case kVolBox: words = 3; break;
    case kVolCylinder: words = 2; break;
    case kVolAggregate: {
        words = 1;
        uint32_t id = c.r32(u), index = 0, off = 0;
        if (c.arena() && id && !c.arena()->resolve(id, &index, &off))
            throw Error(strf("aggregate object id 0x%X does not resolve in this arena", id));
        break;
    }
    default:
        throw Error(strf("unknown VolumeType %u", type));
    }
    c.swap(u, 4, words);
    // the rest of the union is not read for this variant; keep the bytes as they are
    c.claim(u + words * 4, 12 - words * 4);
}

const FieldDesc kVolumeFields[] = {
    SK8_ARRAY("transform", 0x00, F32, 16),
    SK8_FIELD("vTable", 0x40, PointerSlot),      // VolumeType in the file
    // 0x44: union, see volume_union (ObjectId when the type is AGGREGATE)
    SK8_FIELD("radius", 0x50, F32),
    SK8_FIELD("groupID", 0x54, U32),
    SK8_FIELD("surfaceID", 0x58, U32),
    SK8_FIELD("m_flags", 0x5C, U32),
};
SK8_STRUCT_DESC(kVolume, "rw::collision::Volume", 96, kVolumeFields, volume_union);

// ---- RWGOBJECTTYPE_MESHHELPER (0x20081), 8 + 4 * (index buffers + vertex buffers) bytes
// renderengine::MeshHelper, packages/renderengine_base/1.01.04/include/cmn/renderengine/meshhelper.h
// (m_numIndexBuffers, m_numVertexBuffers, void* m_buffers[]); fixup source/helpers/rwgmeshhelper.cpp:211
// (Refix): every m_buffers slot is an arena object id (index buffers first, then vertex buffers).
void mesh_helper_check(SwapContext& c, uint32_t base) {
    uint64_t n = uint64_t(c.r32(base)) + c.r32(base + 4);
    if (8 + n * 4 != c.size())
        throw Error(strf("buffer counts (%u + %u) do not match the object size %zu", c.r32(base), c.r32(base + 4), c.size()));
}
const FieldDesc kMeshHelperFields[] = {
    SK8_FIELD("m_numIndexBuffers", 0x00, U32),
    SK8_FIELD("m_numVertexBuffers", 0x04, U32),
    SK8_TO_END("m_buffers", 0x08, ObjectId),
};
SK8_STRUCT_DESC(kMeshHelper, "renderengine::MeshHelper", 0, kMeshHelperFields, mesh_helper_check);

} // namespace

void register_types_simple() {
    register_type({0x00080001, "VOLUME", TypeClass::Described, &kVolume,
                   "rwphysics_base volume.h:1032-1074, rwcvolume.cpp:300 (Volume::Fixup)"});
    register_type({0x00020081, "MESHHELPER", TypeClass::Described, &kMeshHelper,
                   "renderengine_base cmn/renderengine/meshhelper.h, rwgmeshhelper.cpp:211"});
}

} // namespace sk8
