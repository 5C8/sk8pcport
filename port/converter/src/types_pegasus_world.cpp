// Pegasus world / placement types: INSTANCEDATA, COLLISIONMODELDATA, LOCATIONDESCDATA,
// TRIGGERINSTANCEDATA, WAYPOINTDATA, SPLINEDATA, MASSIVEDATA. Layouts from packages/pegasus/0.0.22;
// the statements about the shipped data hold for every instance (tests/pegasus). Offsets are from
// the start of the object, cross-object pointers are arena object ids.
//
// rw::math::vpu types are 16 bytes (__vector4): Vector3 / Vector4 are 4 floats (Vector3's fourth is
// padding, written as 0 or 1), Matrix44Affine and Matrix44 are 4 such rows (64 bytes).
#include "pegasus_util.h"

namespace sk8 {

namespace {

using namespace peg;

enum : uint32_t {
    kVolume = 0x00080001,
    kRModelData = 0x00EB0001,
    kCModelData = 0x00EB000A,
};

// A string table that runs from `strings` to the end of the object, and the references into it.
struct Strings {
    uint32_t lo, hi;
    Strings(SwapContext& c, uint32_t strings, uint32_t expected_at, const char* what) : lo(strings), hi(uint32_t(c.size())) {
        if (strings != expected_at) throw Error(strf("%s: string list at 0x%X, expected 0x%X", what, strings, expected_at));
        claim_strings(c, lo, hi, what);
    }
    void ref(const SwapContext& c, uint32_t field, bool may_be_null, const char* what) const {
        uint32_t v = c.r32(field);
        if (!v && may_be_null) return;
        check_string_ref(c, v, lo, hi, what);
    }
};

// ---- RWOBJECTTYPE_INSTANCEDATA (0xEB000D), 16-aligned
// pegasus::tInstanceData / tInstance, include/pegasus/instancedata.h:38-76; fixup
// src/instancedata.cpp:196-236; layout src/instancedata.cpp Initialize.
//   0x00 u32 m_TypeID (hash); 0x04 u32 m_uiNumInstances; 0x08 u32 m_uiNumStrings
//   0x0C tInstancePtr m_Instances   offset (0x20: the 16-aligned end of the struct)
//   0x10 tStringPtr m_StringList    offset -> strings to the end of the object
//   0x14 12 bytes padding
// tInstance (0xA0): 0x00 Matrix44Affine; 0x40 tAABB; 0x60 tRModelData* id or 0; 0x64 tCModelData*
// id or 0; 0x68 u64 m_uiGuid; 0x70 u64 m_uiGuidLocal; 0x78 tAttribPair {u64, u64}; 0x88 m_Name,
// 0x8C m_Description, 0x90 m_Component, 0x94 m_Category (offsets, never 0); 0x98 8 bytes padding.
const FieldDesc kInstanceFields[] = {
    SK8_ARRAY("m_TransformMatrix", 0x00, F32, 16),
    SK8_ARRAY("m_BBox", 0x40, F32, 8),
    SK8_FIELD("m_pRModel", 0x60, ObjectId),
    SK8_FIELD("m_pCModel", 0x64, ObjectId),
    SK8_FIELD("m_uiGuid", 0x68, U64),
    SK8_FIELD("m_uiGuidLocal", 0x70, U64),
    SK8_ARRAY("m_AttribKey", 0x78, U64, 2),
    SK8_FIELD("m_Name", 0x88, OffsetObject),
    SK8_FIELD("m_Description", 0x8C, OffsetObject),
    SK8_FIELD("m_Component", 0x90, OffsetObject),
    SK8_FIELD("m_Category", 0x94, OffsetObject),
    SK8_ARRAY("pad", 0x98, Bytes, 8),
};
SK8_STRUCT_DESC(kInstance, "tInstance", 0xA0, kInstanceFields, nullptr);

void instance_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r32(base + 4), inst = c.r32(base + 0x0C);
    expect(inst == 0x20 && n <= c.size() / 0xA0, "tInstanceData: instance array layout");
    Strings s(c, c.r32(base + 0x10), inst + 0xA0 * n, "tInstanceData strings");
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = inst + 0xA0 * i;
        check_floats(c, e, 24, 1e7f, "tInstance matrix / bbox");
        check_object_id(c, e + 0x60, true, "tInstance.m_pRModel", {kRModelData});
        check_object_id(c, e + 0x64, true, "tInstance.m_pCModel", {kCModelData});
        s.ref(c, e + 0x88, false, "tInstance.m_Name");
        s.ref(c, e + 0x8C, false, "tInstance.m_Description");
        s.ref(c, e + 0x90, false, "tInstance.m_Component");
        s.ref(c, e + 0x94, false, "tInstance.m_Category");
        claim_zero(c, e + 0x98, 8, "tInstance padding");
    }
    claim_zero(c, base + 0x14, 12, "tInstanceData padding");
}
const FieldDesc kInstanceDataFields[] = {
    SK8_FIELD("m_TypeID", 0x00, U32),
    SK8_FIELD("m_uiNumInstances", 0x04, U32),
    SK8_FIELD("m_uiNumStrings", 0x08, U32),
    SK8_PTR_OBJ_STRUCT("m_Instances", 0x0C, kInstance, "m_uiNumInstances"),
    SK8_PTR_OBJ_OPAQUE("m_StringList", 0x10),
};
SK8_STRUCT_DESC(kInstanceData, "tInstanceData", 0x20, kInstanceDataFields, instance_custom);

// ---- RWOBJECTTYPE_COLLISIONMODELDATA (0xEB000A)
// pegasus::tCModelData, include/pegasus/cmodeldata.h:28-55; fixup src/cmodeldata.cpp:166-191.
//   0x00 tCollisionMesh m_BoundingVolume   rw::collision::Volume id or 0
//   0x04 u32 m_iNumMeshes
//   0x08 tMeshData* m_pMeshTable           offset (12) -> {tCollisionMesh m_Mesh (id); tStringPtr m_BoneName}
// tCModelData::GetSize (cmodeldata.cpp) returns (meshes + 1) * sizeof(tMeshData) = 16 for the one
// mesh every shipped object has, which is 4 bytes short of struct + table: the object ends after
// m_pMeshTable[0].m_Mesh and m_BoneName lies outside it (the fixup never touches m_BoneName; only
// sk8/code/recipes/recipehelperfunctions.cpp:577 reads it, cloning a model). So an object is
// exactly 3 words + one id per mesh... with one mesh. Anything else is refused.
void cmodel_custom(SwapContext& c, uint32_t base) {
    expect(c.size() == 16 && c.r32(base + 4) == 1 && c.r32(base + 8) == 12,
           "tCModelData: not the one-mesh 16-byte layout (GetSize is (meshes + 1) * 8)");
    check_object_id(c, base + 0, true, "tCModelData.m_BoundingVolume", {kVolume});
    check_object_id(c, base + 12, false, "tCModelData mesh", {kVolume});
}
const FieldDesc kCModelFields[] = {
    SK8_FIELD("m_BoundingVolume", 0x00, ObjectId),
    SK8_FIELD("m_iNumMeshes", 0x04, U32),
    SK8_FIELD("m_pMeshTable", 0x08, OffsetObject),
    SK8_FIELD("m_pMeshTable[0].m_Mesh", 0x0C, ObjectId),
};
SK8_STRUCT_DESC(kCModel, "tCModelData", 16, kCModelFields, cmodel_custom);

// ---- RWOBJECTTYPE_LOCATIONDESCDATA (0xEB0009), 16-aligned
// pegasus::tLocationDescData / tLocationDesc / tSubLocationDesc, include/pegasus/locationdescdata.h:34-93;
// fixup src/locationdescdata.cpp:198-249.
//   0x00 u32 m_uiNumLocationDescs; 0x04 u32 m_uiNumSubLocationDescs; 0x08 u32 m_uiNumStrings
//   0x0C m_LocationDescs (offset, 0x20); 0x10 m_SubLocationDescs (offset); 0x14 m_StringList (offset);
//   0x18 8 bytes padding
// tLocationDesc (0x80): 0x00 Matrix44Affine; 0x40 tAABB; 0x60 u32 m_iNumSubLocations; 0x64
// m_SubLocations (offset or 0, into the sub-location array); 0x68 m_Name, 0x6C m_Description
// (offsets or 0); 0x70 u64 m_uiGuid; 0x78 u8 m_PadBuffer[8].
// tSubLocationDesc (0x70): 0x00 Matrix44Affine; 0x40 tAABB; 0x60 m_Name, 0x64 m_Description
// (offsets or 0); 0x68 u8 m_PadBuffer[8].
const FieldDesc kLocationFields[] = {
    SK8_ARRAY("m_TransformMatrix", 0x00, F32, 16),
    SK8_ARRAY("m_BBox", 0x40, F32, 8),
    SK8_FIELD("m_iNumSubLocations", 0x60, U32),
    SK8_FIELD("m_SubLocations", 0x64, OffsetObject),
    SK8_FIELD("m_Name", 0x68, OffsetObject),
    SK8_FIELD("m_Description", 0x6C, OffsetObject),
    SK8_FIELD("m_uiGuid", 0x70, U64),
    SK8_ARRAY("m_PadBuffer", 0x78, Bytes, 8),
};
SK8_STRUCT_DESC(kLocation, "tLocationDesc", 0x80, kLocationFields, nullptr);
const FieldDesc kSubLocationFields[] = {
    SK8_ARRAY("m_TransformMatrix", 0x00, F32, 16),
    SK8_ARRAY("m_BBox", 0x40, F32, 8),
    SK8_FIELD("m_Name", 0x60, OffsetObject),
    SK8_FIELD("m_Description", 0x64, OffsetObject),
    SK8_ARRAY("m_PadBuffer", 0x68, Bytes, 8),
};
SK8_STRUCT_DESC(kSubLocation, "tSubLocationDesc", 0x70, kSubLocationFields, nullptr);

void location_custom(SwapContext& c, uint32_t base) {
    const uint32_t nloc = c.r32(base), nsub = c.r32(base + 4), locs = c.r32(base + 0x0C), subs = c.r32(base + 0x10);
    expect(locs == 0x20 && nloc <= c.size() / 0x80 && nsub <= c.size() / 0x70 && subs == locs + 0x80 * nloc,
           "tLocationDescData: array layout");
    const uint32_t subs_end = subs + 0x70 * nsub;
    Strings s(c, c.r32(base + 0x14), subs_end, "tLocationDescData strings");
    // The fixup rebases the three table offsets without a NULL test, so they are set even when
    // the tables are empty; the framework follows them with a zero count.
    for (uint32_t i = 0; i < nloc; ++i) {
        const uint32_t e = locs + 0x80 * i, n = c.r32(e + 0x60), p = c.r32(e + 0x64);
        check_floats(c, e, 24, 1e7f, "tLocationDesc matrix / bbox");
        if (p || n)
            expect(p >= subs && p <= subs_end && (p - subs) % 0x70 == 0 && n <= (subs_end - p) / 0x70,
                   "tLocationDesc: sub-locations outside the sub-location array");
        s.ref(c, e + 0x68, true, "tLocationDesc.m_Name");
        s.ref(c, e + 0x6C, true, "tLocationDesc.m_Description");
    }
    for (uint32_t i = 0; i < nsub; ++i) {
        const uint32_t e = subs + 0x70 * i;
        check_floats(c, e, 24, 1e7f, "tSubLocationDesc matrix / bbox");
        s.ref(c, e + 0x60, true, "tSubLocationDesc.m_Name");
        s.ref(c, e + 0x64, true, "tSubLocationDesc.m_Description");
    }
    claim_zero(c, base + 0x18, 8, "tLocationDescData padding");
}
const FieldDesc kLocationDataFields[] = {
    SK8_FIELD("m_uiNumLocationDescs", 0x00, U32),
    SK8_FIELD("m_uiNumSubLocationDescs", 0x04, U32),
    SK8_FIELD("m_uiNumStrings", 0x08, U32),
    SK8_PTR_OBJ_STRUCT("m_LocationDescs", 0x0C, kLocation, "m_uiNumLocationDescs"),
    SK8_PTR_OBJ_STRUCT("m_SubLocationDescs", 0x10, kSubLocation, "m_uiNumSubLocationDescs"),
    SK8_PTR_OBJ_OPAQUE("m_StringList", 0x14),
};
SK8_STRUCT_DESC(kLocationData, "tLocationDescData", 0x20, kLocationDataFields, location_custom);

// ---- RWOBJECTTYPE_TRIGGERINSTANCEDATA (0xEB0019), 16-aligned
// pegasus::tTriggerInstanceData / tTriggerInstance, include/pegasus/triggerinstancedata.h:36-83;
// fixup src/triggerinstancedata.cpp:201-239. Header as tInstanceData (0x20 bytes).
// tTriggerInstance (0xF0): 0x00 Matrix44Affine; 0x40 tAABB; 0x60 Vector3 m_BasePlaneNormal; 0x70
// Vector3 m_BasePlaneLeadingEdge[2]; 0x90 Vector3 m_BasePlaneTrailingEdge[2]; 0xB0 u64 m_uiGuid;
// 0xB8 u64 m_uiGuidLocal; 0xC0 tAttribPair; 0xD0 u64 m_TriggerData; 0xD8 u32 m_TriggerType
// (eTriggerInstanceType); 0xDC tCModelData* id or 0; 0xE0 tStringPtr m_Name (offset); 0xE4 u8
// m_PadBuffer[12].
const FieldDesc kTriggerFields[] = {
    SK8_ARRAY("m_TransformMatrix", 0x00, F32, 16),
    SK8_ARRAY("m_BBox", 0x40, F32, 8),
    SK8_ARRAY("m_BasePlaneNormal", 0x60, F32, 4),
    SK8_ARRAY("m_BasePlaneLeadingEdge", 0x70, F32, 8),
    SK8_ARRAY("m_BasePlaneTrailingEdge", 0x90, F32, 8),
    SK8_FIELD("m_uiGuid", 0xB0, U64),
    SK8_FIELD("m_uiGuidLocal", 0xB8, U64),
    SK8_ARRAY("m_AttribKey", 0xC0, U64, 2),
    SK8_FIELD("m_TriggerData", 0xD0, U64),
    SK8_FIELD("m_TriggerType", 0xD8, U32),
    SK8_FIELD("m_pCModel", 0xDC, ObjectId),
    SK8_FIELD("m_Name", 0xE0, OffsetObject),
    SK8_ARRAY("m_PadBuffer", 0xE4, Bytes, 12),
};
SK8_STRUCT_DESC(kTrigger, "tTriggerInstance", 0xF0, kTriggerFields, nullptr);

void trigger_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r32(base + 4), inst = c.r32(base + 0x0C);
    expect(inst == 0x20 && n <= c.size() / 0xF0, "tTriggerInstanceData: instance array layout");
    Strings s(c, c.r32(base + 0x10), inst + 0xF0 * n, "tTriggerInstanceData strings");
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = inst + 0xF0 * i;
        check_floats(c, e, 44, 1e7f, "tTriggerInstance matrix / bbox / base plane");
        expect(c.r32(e + 0xD8) <= 2, "tTriggerInstance.m_TriggerType is not an eTriggerInstanceType");
        check_object_id(c, e + 0xDC, true, "tTriggerInstance.m_pCModel", {kCModelData});
        s.ref(c, e + 0xE0, false, "tTriggerInstance.m_Name");
    }
    claim_zero(c, base + 0x14, 12, "tTriggerInstanceData padding");
}
const FieldDesc kTriggerDataFields[] = {
    SK8_FIELD("m_TypeID", 0x00, U32),
    SK8_FIELD("m_uiNumInstances", 0x04, U32),
    SK8_FIELD("m_uiNumStrings", 0x08, U32),
    SK8_PTR_OBJ_STRUCT("m_Instances", 0x0C, kTrigger, "m_uiNumInstances"),
    SK8_PTR_OBJ_OPAQUE("m_StringList", 0x10),
};
SK8_STRUCT_DESC(kTriggerData, "tTriggerInstanceData", 0x20, kTriggerDataFields, trigger_custom);

// ---- RWOBJECTTYPE_WAYPOINTDATA (0xEB001A), 16-aligned
// pegasus::tWayPointData / tWayPointGroup / tWayPoint, include/pegasus/waypointdata.h:36-97; fixup
// src/waypointdata.cpp:212-265.
//   0x00 u32 m_uiNumWayPointGroups; 0x04 u32 m_uiNumWayPoints; 0x08 u32 m_uiNumStrings
//   0x0C m_WayPointGroups (offset, 0x20); 0x10 m_WayPoints (offset); 0x14 m_StringList (offset);
//   0x18 8 bytes padding
// tWayPointGroup (0x60): 0x00 Vector4 m_Centroid; 0x10 tAABB; 0x30 u64 m_uiGuid; 0x38 u64
// m_uiGuidLocal; 0x40 tAttribPair; 0x50 u32 m_NumWayPoints; 0x54 m_WayPoints (offset or 0, into the
// way point array); 0x58 m_Name, 0x5C m_Description (offsets or 0).
// tWayPoint (0x30): 0x00 Vector4 m_Position; 0x10 Vector4 m_Orientation; 0x20 u32 m_ID; 0x24
// m_Group (offset or 0, of its group); 0x28 m_Name, 0x2C m_Description (offsets or 0).
const FieldDesc kWayPointGroupFields[] = {
    SK8_ARRAY("m_Centroid", 0x00, F32, 4),
    SK8_ARRAY("m_BBox", 0x10, F32, 8),
    SK8_FIELD("m_uiGuid", 0x30, U64),
    SK8_FIELD("m_uiGuidLocal", 0x38, U64),
    SK8_ARRAY("m_AttribKey", 0x40, U64, 2),
    SK8_FIELD("m_NumWayPoints", 0x50, U32),
    SK8_FIELD("m_WayPoints", 0x54, OffsetObject),
    SK8_FIELD("m_Name", 0x58, OffsetObject),
    SK8_FIELD("m_Description", 0x5C, OffsetObject),
};
SK8_STRUCT_DESC(kWayPointGroup, "tWayPointGroup", 0x60, kWayPointGroupFields, nullptr);
const FieldDesc kWayPointFields[] = {
    SK8_ARRAY("m_Position", 0x00, F32, 4),
    SK8_ARRAY("m_Orientation", 0x10, F32, 4),
    SK8_FIELD("m_ID", 0x20, U32),
    SK8_FIELD("m_Group", 0x24, OffsetObject),
    SK8_FIELD("m_Name", 0x28, OffsetObject),
    SK8_FIELD("m_Description", 0x2C, OffsetObject),
};
SK8_STRUCT_DESC(kWayPoint, "tWayPoint", 0x30, kWayPointFields, nullptr);

void waypoint_custom(SwapContext& c, uint32_t base) {
    const uint32_t ngroups = c.r32(base), npoints = c.r32(base + 4), groups = c.r32(base + 0x0C), points = c.r32(base + 0x10);
    expect(groups == 0x20 && ngroups <= c.size() / 0x60 && npoints <= c.size() / 0x30 && points == groups + 0x60 * ngroups,
           "tWayPointData: array layout");
    const uint32_t points_end = points + 0x30 * npoints;
    Strings s(c, c.r32(base + 0x14), points_end, "tWayPointData strings");
    for (uint32_t i = 0; i < ngroups; ++i) {
        const uint32_t e = groups + 0x60 * i, n = c.r32(e + 0x50), p = c.r32(e + 0x54);
        check_floats(c, e, 12, 1e7f, "tWayPointGroup centroid / bbox");
        if (p || n)
            expect(p >= points && p <= points_end && (p - points) % 0x30 == 0 && n <= (points_end - p) / 0x30,
                   "tWayPointGroup: way points outside the way point array");
        s.ref(c, e + 0x58, true, "tWayPointGroup.m_Name");
        s.ref(c, e + 0x5C, true, "tWayPointGroup.m_Description");
    }
    for (uint32_t i = 0; i < npoints; ++i) {
        const uint32_t e = points + 0x30 * i, g = c.r32(e + 0x24);
        check_floats(c, e, 8, 1e7f, "tWayPoint position / orientation");
        if (g) expect(g >= groups && g < points && (g - groups) % 0x60 == 0, "tWayPoint.m_Group is not a group");
        s.ref(c, e + 0x28, true, "tWayPoint.m_Name");
        s.ref(c, e + 0x2C, true, "tWayPoint.m_Description");
    }
    claim_zero(c, base + 0x18, 8, "tWayPointData padding");
}
const FieldDesc kWayPointDataFields[] = {
    SK8_FIELD("m_uiNumWayPointGroups", 0x00, U32),
    SK8_FIELD("m_uiNumWayPoints", 0x04, U32),
    SK8_FIELD("m_uiNumStrings", 0x08, U32),
    SK8_PTR_OBJ_STRUCT("m_WayPointGroups", 0x0C, kWayPointGroup, "m_uiNumWayPointGroups"),
    SK8_PTR_OBJ_STRUCT("m_WayPoints", 0x10, kWayPoint, "m_uiNumWayPoints"),
    SK8_PTR_OBJ_OPAQUE("m_StringList", 0x14),
};
SK8_STRUCT_DESC(kWayPointData, "tWayPointData", 0x20, kWayPointDataFields, waypoint_custom);

// ---- RWOBJECTTYPE_SPLINEDATA (0xEB0004), 16-aligned
// pegasus::tSplineData / tSplineHeader / tSplineSegment, include/pegasus/splinedata.h:35-85; fixup
// src/splinedata.cpp:188-244.
//   0x00 u32 m_uiNumSplines; 0x04 u32 m_uiNumSegments; 0x08 m_Splines (offset, 0x10); 0x0C
//   m_Segments (offset: 0x10 + 32 * splines, which is 16-aligned)
// tSplineHeader (0x20): 0x00 u64 m_uiGuid; 0x08 u64 m_uiGuidLocal; 0x10 tInstancePtr m_Instance (not
// touched by the fixup: 0 in the file, bound at run time); 0x14 m_Head, 0x18 m_Tail (offsets or 0,
// of segments); 0x1C u32 m_Pad.
// tSplineSegment (0x90): 0x00 Matrix44 m_BasisMatrix; 0x40 Vector4 m_Inverse; 0x50 tAABB; 0x70
// float m_fLength; 0x74 float m_fDistance; 0x78 m_Spline (offset or 0, of its header); 0x7C m_Prev,
// 0x80 m_Next (offsets or 0, of segments); 0x84 12 bytes padding.
// The SPLINESUBREF subreferences point at the headers.
const FieldDesc kSplineHeaderFields[] = {
    SK8_FIELD("m_uiGuid", 0x00, U64),
    SK8_FIELD("m_uiGuidLocal", 0x08, U64),
    SK8_FIELD("m_Instance", 0x10, PointerSlot),
    SK8_FIELD("m_Head", 0x14, OffsetObject),
    SK8_FIELD("m_Tail", 0x18, OffsetObject),
    SK8_FIELD("m_Pad", 0x1C, U32),
};
SK8_STRUCT_DESC(kSplineHeader, "tSplineHeader", 0x20, kSplineHeaderFields, nullptr);
const FieldDesc kSplineSegmentFields[] = {
    SK8_ARRAY("m_BasisMatrix", 0x00, F32, 16),
    SK8_ARRAY("m_Inverse", 0x40, F32, 4),
    SK8_ARRAY("m_BBox", 0x50, F32, 8),
    SK8_FIELD("m_fLength", 0x70, F32),
    SK8_FIELD("m_fDistance", 0x74, F32),
    SK8_FIELD("m_Spline", 0x78, OffsetObject),
    SK8_FIELD("m_Prev", 0x7C, OffsetObject),
    SK8_FIELD("m_Next", 0x80, OffsetObject),
    SK8_ARRAY("pad", 0x84, Bytes, 12),
};
SK8_STRUCT_DESC(kSplineSegment, "tSplineSegment", 0x90, kSplineSegmentFields, nullptr);

void spline_custom(SwapContext& c, uint32_t base) {
    const uint32_t nspl = c.r32(base), nseg = c.r32(base + 4), spl = c.r32(base + 8), seg = c.r32(base + 12);
    expect(spl == 0x10 && nspl <= c.size() / 0x20 && nseg <= c.size() / 0x90 && seg == spl + 0x20 * nspl &&
               seg + 0x90ull * nseg == c.size(),
           "tSplineData: array layout");
    const uint32_t seg_end = seg + 0x90 * nseg;
    auto is_segment = [&](uint32_t p) { return p >= seg && p < seg_end && (p - seg) % 0x90 == 0; };
    for (uint32_t i = 0; i < nspl; ++i) {
        const uint32_t e = spl + 0x20 * i;
        expect(c.r32(e + 0x10) == 0, "tSplineHeader.m_Instance is set in the file");
        for (uint32_t f : {e + 0x14, e + 0x18})
            if (c.r32(f)) expect(is_segment(c.r32(f)), "tSplineHeader: head / tail is not a segment");
    }
    for (uint32_t i = 0; i < nseg; ++i) {
        const uint32_t e = seg + 0x90 * i, s = c.r32(e + 0x78);
        check_floats(c, e, 30, 1e7f, "tSplineSegment");
        if (s) expect(s >= spl && s < seg && (s - spl) % 0x20 == 0, "tSplineSegment.m_Spline is not a spline header");
        for (uint32_t f : {e + 0x7C, e + 0x80})
            if (c.r32(f)) expect(is_segment(c.r32(f)), "tSplineSegment: prev / next is not a segment");
        claim_zero(c, e + 0x84, 12, "tSplineSegment padding");
    }
}
const FieldDesc kSplineDataFields[] = {
    SK8_FIELD("m_uiNumSplines", 0x00, U32),
    SK8_FIELD("m_uiNumSegments", 0x04, U32),
    SK8_PTR_OBJ_STRUCT("m_Splines", 0x08, kSplineHeader, "m_uiNumSplines"),
    SK8_PTR_OBJ_STRUCT("m_Segments", 0x0C, kSplineSegment, "m_uiNumSegments"),
};
SK8_STRUCT_DESC(kSplineData, "tSplineData", 0x10, kSplineDataFields, spline_custom);

// ---- RWOBJECTTYPE_MASSIVEDATA (0xEB0016), 16-aligned
// pegasus::tMassiveData / tEntity, include/pegasus/massivedata.h:36-100; fixup
// src/massivedata.cpp:161-180.
//   0x00 int m_iNumEntities; 0x04 tEntity* m_pEntities (offset, 0x10); 0x08 8 bytes padding
// tEntity (0x70): 0x00 Vector4 m_Coords[4]; 0x40 Vector4 m_Centroid; 0x50 Vector4 m_Normal; 0x60 u64
// m_uiGuid; 0x68 u32 m_uiRotationType (tRotationType); 0x6C u32 m_Pad[1] (0xEFBEADDE in every
// shipped entity: the exporter's 0xDEADBEEF marker, byte-reversed).
// Nothing in the structure is an opaque blob: the "Massive" crowd placement data is these quads.
const FieldDesc kMassiveEntityFields[] = {
    SK8_ARRAY("m_Coords", 0x00, F32, 16),
    SK8_ARRAY("m_Centroid", 0x40, F32, 4),
    SK8_ARRAY("m_Normal", 0x50, F32, 4),
    SK8_FIELD("m_uiGuid", 0x60, U64),
    SK8_FIELD("m_uiRotationType", 0x68, U32),
    SK8_FIELD("m_Pad", 0x6C, U32),
};
SK8_STRUCT_DESC(kMassiveEntity, "tMassiveData::tEntity", 0x70, kMassiveEntityFields, nullptr);

void massive_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r32(base), ents = c.r32(base + 4);
    expect(ents == 0x10 && n <= c.size() / 0x70 && ents + 0x70ull * n == c.size(), "tMassiveData: entity array layout");
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = ents + 0x70 * i;
        check_floats(c, e, 24, 1e7f, "tMassiveData::tEntity");
        const uint32_t rot = c.r32(e + 0x68);
        expect(rot <= 2 || rot == 0xFFFFFFFFu, "tEntity.m_uiRotationType is not a tRotationType");
    }
    claim_zero(c, base + 8, 8, "tMassiveData padding");
}
const FieldDesc kMassiveFields[] = {
    SK8_FIELD("m_iNumEntities", 0x00, U32),
    SK8_PTR_OBJ_STRUCT("m_pEntities", 0x04, kMassiveEntity, "m_iNumEntities"),
};
SK8_STRUCT_DESC(kMassive, "tMassiveData", 0x10, kMassiveFields, massive_custom);

} // namespace

void register_types_pegasus_world() {
    register_type({0x00EB000D, "INSTANCEDATA", TypeClass::Described, &kInstanceData,
                   "pegasus instancedata.h:38-76, instancedata.cpp:196"});
    register_type({kCModelData, "COLLISIONMODELDATA", TypeClass::Described, &kCModel,
                   "pegasus cmodeldata.h:28-55, cmodeldata.cpp:166"});
    register_type({0x00EB0009, "LOCATIONDESCDATA", TypeClass::Described, &kLocationData,
                   "pegasus locationdescdata.h:34-93, locationdescdata.cpp:198"});
    register_type({0x00EB0019, "TRIGGERINSTANCEDATA", TypeClass::Described, &kTriggerData,
                   "pegasus triggerinstancedata.h:36-83, triggerinstancedata.cpp:201"});
    register_type({0x00EB001A, "WAYPOINTDATA", TypeClass::Described, &kWayPointData,
                   "pegasus waypointdata.h:36-97, waypointdata.cpp:212"});
    register_type({0x00EB0004, "SPLINEDATA", TypeClass::Described, &kSplineData,
                   "pegasus splinedata.h:35-85, splinedata.cpp:188"});
    register_type({0x00EB0016, "MASSIVEDATA", TypeClass::Described, &kMassive,
                   "pegasus massivedata.h:36-100, massivedata.cpp:161"});
}

} // namespace sk8
