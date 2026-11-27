// Pegasus render-side types: RENDERMESHDATA, RENDERMODELDATA, RENDERMATERIALDATA,
// RENDERBLENDSHAPEDATA. Layouts from packages/pegasus/0.0.22; the statements about the shipped
// data hold for every instance (tests/pegasus). All offsets are from the start of the object
// (pegasus Offset2Addr / FixupAddress with the object as base), all cross-object pointers are
// arena object ids (ReplaceIdWithObject).
#include "pegasus_util.h"

namespace sk8 {

namespace {

using namespace peg;

enum : uint32_t {
    kRMeshData = 0x00EB0000,
    kRMaterialData = 0x00EB0005,
    kRBlendShapeData = 0x00EB000E,
    kMeshHelper = 0x00020081,
    kVertexDescriptor = 0x000200E9,
    kVertexBuffer = 0x000200EA,
    kIndexBuffer = 0x000200EB,
};

// pegasus::tAABB (pegasus.h:25-35): two rw::math::vpu::Vector4 (16 bytes each, __vector4).
const FieldDesc kAabbFields[] = {
    SK8_ARRAY("m_Min", 0x00, F32, 4),
    SK8_ARRAY("m_Max", 0x10, F32, 4),
};
SK8_STRUCT_DESC(kAabb, "tAABB", 32, kAabbFields, nullptr);

// ---- RWOBJECTTYPE_RENDERMESHDATA (0xEB0000), 16-aligned
// pegasus::tRMeshData, include/pegasus/rmeshdata.h:42-87; fixup src/rmeshdata.cpp:195-223;
// sizes src/rmeshdata.cpp GetSize / Initialize (draw parameters right after the struct, then
// the blend shape table, then the blend shape names).
//   0x00 tAABB m_BBox
//   0x20 VertexDescriptor* m_pVertexDescriptor   id
//   0x24 MeshHelper* m_pMeshHelper               id
//   0x28 IndexBuffer* m_pIndexBuffer             id (may be 0)
//   0x2C VertexBuffer* m_pVertexBuffer           id (may be 0)
//   0x30 u32 m_uiNumVerts
//   0x34 m_DrawParams                            offset -> DrawIndexedParameters[] or DrawParameters[]
//   0x38 IndexBuffer* m_pRemapTable              id
//   0x3C u32 m_bIsIndexed
//   0x40 u32 m_uiNumBoneMats
//   0x44 u32 m_uiNumBlendShapes
//   0x48 tBlendShapeInfo* m_pBlendShapeTable     offset or 0
//   0x4C tStringPtr m_szBlendShapeNames          offset or 0
// renderengine::DrawIndexedParameters (xbox2/renderengine/device.h:204) {primType, baseVertexIndex,
// startIndex, indexCount}, DrawParameters (device.h:277) {primType, startVertex, vertexCount}: all
// 32-bit. The parameter count is not stored: it is what fits between the struct and the blend
// shape table (or the object end). Shipped: always indexed, one parameter block.
// tBlendShapeInfo (rmeshdata.h:53-58) {tRBlendShapeData* id; tStringPtr name; u64 hash}: 16 bytes.
const FieldDesc kBlendShapeInfoFields[] = {
    SK8_FIELD("m_pBlendShapeItem", 0x00, ObjectId),
    SK8_FIELD("m_szBlendShapeName", 0x04, OffsetObject),
    SK8_FIELD("m_ui64HashName", 0x08, U64),
};
SK8_STRUCT_DESC(kBlendShapeInfo, "tRMeshData::tBlendShapeInfo", 16, kBlendShapeInfoFields, nullptr);

void rmesh_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    const uint32_t params = c.r32(base + 0x34), indexed = c.r32(base + 0x3C), nblend = c.r32(base + 0x44);
    const uint32_t table = c.r32(base + 0x48), names = c.r32(base + 0x4C);
    expect(params == 0x50, "tRMeshData: draw parameters do not follow the struct");
    expect(indexed <= 1, "tRMeshData: m_bIsIndexed is not 0 or 1");
    const uint32_t stride = indexed ? 16 : 12;
    uint32_t params_end = size;
    if (nblend) {
        expect(table >= params && table <= size && names == table + 16ull * nblend && names <= size,
               "tRMeshData: blend shape table / names are not laid out after the draw parameters");
        params_end = table;
    } else {
        expect(table == 0 && names == 0, "tRMeshData: blend shape pointers without blend shapes");
    }
    expect(params_end > params && (params_end - params) % stride == 0, "tRMeshData: draw parameter block size");
    c.swap(params, 4, (params_end - params) / 4);
    if (nblend) {
        c.apply(kBlendShapeInfo, table, nblend);
        claim_strings(c, names, size, "tRMeshData blend shape names");
        for (uint32_t i = 0; i < nblend; ++i) {
            check_string_ref(c, c.r32(table + 16 * i + 4), names, size, "tBlendShapeInfo.m_szBlendShapeName");
            check_object_id(c, table + 16 * i, false, "tBlendShapeInfo.m_pBlendShapeItem", {kRBlendShapeData});
        }
    }
    check_floats(c, base, 8, 1e7f, "tRMeshData.m_BBox");
    check_object_id(c, base + 0x20, false, "tRMeshData.m_pVertexDescriptor", {kVertexDescriptor});
    check_object_id(c, base + 0x24, false, "tRMeshData.m_pMeshHelper", {kMeshHelper});
    check_object_id(c, base + 0x28, true, "tRMeshData.m_pIndexBuffer", {kIndexBuffer});
    check_object_id(c, base + 0x2C, true, "tRMeshData.m_pVertexBuffer", {kVertexBuffer});
    check_object_id(c, base + 0x38, true, "tRMeshData.m_pRemapTable", {kIndexBuffer});
}
const FieldDesc kRMeshFields[] = {
    SK8_STRUCT("m_BBox", 0x00, kAabb, 1),
    SK8_FIELD("m_pVertexDescriptor", 0x20, ObjectId),
    SK8_FIELD("m_pMeshHelper", 0x24, ObjectId),
    SK8_FIELD("m_pIndexBuffer", 0x28, ObjectId),
    SK8_FIELD("m_pVertexBuffer", 0x2C, ObjectId),
    SK8_FIELD("m_uiNumVerts", 0x30, U32),
    SK8_PTR_OBJ_OPAQUE("m_DrawParams", 0x34),                 // rmesh_custom
    SK8_FIELD("m_pRemapTable", 0x38, ObjectId),
    SK8_FIELD("m_bIsIndexed", 0x3C, U32),
    SK8_FIELD("m_uiNumBoneMats", 0x40, U32),
    SK8_FIELD("m_uiNumBlendShapes", 0x44, U32),
    SK8_PTR_OBJ_OPAQUE("m_pBlendShapeTable", 0x48),           // rmesh_custom
    SK8_PTR_OBJ_OPAQUE("m_szBlendShapeNames", 0x4C),          // rmesh_custom
};
SK8_STRUCT_DESC(kRMesh, "tRMeshData", 0x50, kRMeshFields, rmesh_custom);

// ---- RWOBJECTTYPE_RENDERMODELDATA (0xEB0001), 16-aligned
// pegasus::tRModelData, include/pegasus/rmodeldata.h:51-79; fixup src/rmodeldata.cpp:202-254;
// layout src/rmodeldata.cpp Initialize: struct (0x40), m_iNumBones Matrix44 at the next 16-byte
// boundary, m_iNumMeshes tMeshData, m_iNumBones name offsets, the names.
//   0x00 tAABB m_BBox
//   0x20 Matrix44* m_pIBPMatrices     offset (set even without bones)
//   0x24 tMeshData* m_pMeshTable      offset or 0 -> {tRMeshData* id; tRMaterial* id}
//   0x28 u8** m_pBoneNameTable        offset or 0 -> m_iNumBones offsets from the object
//   0x2C u8* m_pBoneNameList          offset or 0 -> names to the end of the object
//   0x30 u16 m_iNumTotalBones; 0x32 u16 m_iNumMeshes; 0x34 u16 m_iNumBones; 0x36 10 bytes padding
// m_pMaterial is a subreference (section 2) into a RENDERMATERIALDATA object.
const FieldDesc kRModelMeshFields[] = {
    SK8_FIELD("m_pMesh", 0x00, ObjectId),
    SK8_FIELD("m_pMaterial", 0x04, ObjectId),
};
SK8_STRUCT_DESC(kRModelMesh, "tRModelData::tMeshData", 8, kRModelMeshFields, nullptr);

void rmodel_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    const uint32_t ibp = c.r32(base + 0x20), meshes = c.r32(base + 0x24), name_table = c.r32(base + 0x28);
    const uint32_t names = c.r32(base + 0x2C);
    const uint32_t nmeshes = c.r16(base + 0x32), nbones = c.r16(base + 0x34);
    expect(ibp == 0x40, "tRModelData: IBP matrices do not follow the struct");
    uint32_t at = ibp + 64 * nbones;
    c.swap(ibp, 4, 16ull * nbones);
    check_floats(c, ibp, 16ull * nbones, 1e7f, "tRModelData IBP matrix");
    if (nmeshes) {
        expect(meshes == at, "tRModelData: mesh table does not follow the IBP matrices");
        c.apply(kRModelMesh, meshes, nmeshes);
        for (uint32_t i = 0; i < nmeshes; ++i) {
            check_object_id(c, meshes + 8 * i, false, "tRModelData mesh", {kRMeshData});
            check_object_id(c, meshes + 8 * i + 4, false, "tRModelData material", {kRMaterialData});
        }
        at += 8 * nmeshes;
    } else {
        expect(meshes == 0, "tRModelData: mesh table without meshes");
    }
    if (nbones) {
        expect(name_table == at && names == at + 4 * nbones && names <= size, "tRModelData: bone name table layout");
        c.swap(name_table, 4, nbones);
        claim_strings(c, names, size, "tRModelData bone names");
        for (uint32_t i = 0; i < nbones; ++i)
            check_string_ref(c, c.r32(name_table + 4 * i), names, size, "tRModelData bone name");
    } else {
        expect(name_table == 0 && names == 0 && at == size, "tRModelData: bone names without bones");
    }
    check_floats(c, base, 8, 1e7f, "tRModelData.m_BBox");
    claim_zero(c, base + 0x36, 10, "tRModelData padding");
}
const FieldDesc kRModelFields[] = {
    SK8_STRUCT("m_BBox", 0x00, kAabb, 1),
    SK8_PTR_OBJ_OPAQUE("m_pIBPMatrices", 0x20),               // rmodel_custom
    SK8_PTR_OBJ_OPAQUE("m_pMeshTable", 0x24),
    SK8_PTR_OBJ_OPAQUE("m_pBoneNameTable", 0x28),
    SK8_PTR_OBJ_OPAQUE("m_pBoneNameList", 0x2C),
    SK8_FIELD("m_iNumTotalBones", 0x30, U16),
    SK8_FIELD("m_iNumMeshes", 0x32, U16),
    SK8_FIELD("m_iNumBones", 0x34, U16),
};
SK8_STRUCT_DESC(kRModel, "tRModelData", 0x40, kRModelFields, rmodel_custom);

// ---- RWOBJECTTYPE_RENDERMATERIALDATA (0xEB0005)
// pegasus::tRMaterialData / tRMaterial, include/pegasus/rmaterialdata.h:27-83; fixup
// src/rmaterialdata.cpp:188-242; layout src/rmaterialdata.cpp Initialize: struct (20 bytes),
// materials, channels at the next 8-byte boundary, strings to the end of the object.
//   0x00 u32 m_uiNumMaterials; 0x04 u32 m_uiNumChannels
//   0x08 tRMaterial* m_pMaterials     offset -> {u32 m_uiNumChannels; u32 m_uiFlags; tChannel* offset}
//   0x0C tChannel* m_pChannels        offset
//   0x10 tStringPtr m_StringList      offset
// tChannel (24 bytes): 0x00 tStringPtr m_ShaderInput (offset); 0x04 tRasterNamePtr m_StreamName
// (offset of a string); 0x08 u64 m_uiGuid; 0x10 void* m_pStream (the fixup asserts NULL: set at run
// time); 0x14 u16 m_uiFlags; 0x16 u16 m_uiImageChannel.
// The materials are what RENDERMATERIALSUBREF subreferences (and tRModelData::m_pMaterial) point at.
const FieldDesc kRMaterialFields[] = {
    SK8_FIELD("m_uiNumChannels", 0x00, U32),
    SK8_FIELD("m_uiFlags", 0x04, U32),
    SK8_FIELD("m_pChannels", 0x08, OffsetObject),
};
SK8_STRUCT_DESC(kRMaterial, "tRMaterial", 12, kRMaterialFields, nullptr);
const FieldDesc kRChannelFields[] = {
    SK8_FIELD("m_ShaderInput", 0x00, OffsetObject),
    SK8_FIELD("m_StreamName", 0x04, OffsetObject),
    SK8_FIELD("m_uiGuid", 0x08, U64),
    SK8_FIELD("m_pStream", 0x10, PointerSlot),
    SK8_FIELD("m_uiFlags", 0x14, U16),
    SK8_FIELD("m_uiImageChannel", 0x16, U16),
};
SK8_STRUCT_DESC(kRChannel, "tRMaterial::tChannel", 24, kRChannelFields, nullptr);

void rmaterial_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    const uint32_t nmat = c.r32(base), nchan = c.r32(base + 4), mats = c.r32(base + 8), chans = c.r32(base + 12);
    const uint32_t strings = c.r32(base + 16);
    expect(mats == 20, "tRMaterialData: materials do not follow the struct");
    expect(nmat <= size / 12 && nchan <= size / 24, "tRMaterialData: counts larger than the object");
    const uint32_t mats_end = mats + 12 * nmat;
    expect(chans == align_up(mats_end, 8) && strings == chans + 24 * nchan && strings <= size,
           "tRMaterialData: channel / string layout");
    claim_zero(c, mats_end, chans - mats_end, "tRMaterialData padding before the channels");
    claim_strings(c, strings, size, "tRMaterialData strings");
    uint32_t total = 0;
    for (uint32_t i = 0; i < nmat; ++i) {
        const uint32_t m = mats + 12 * i, n = c.r32(m), p = c.r32(m + 8);
        expect(p >= chans && p <= strings && (p - chans) % 24 == 0 && n <= (strings - p) / 24,
               "tRMaterial: channels outside the channel table");
        total += n;
    }
    expect(total == nchan, "tRMaterialData: materials do not use every channel exactly once");
    for (uint32_t i = 0; i < nchan; ++i) {
        const uint32_t ch = chans + 24 * i;
        check_string_ref(c, c.r32(ch), strings, size, "tChannel.m_ShaderInput");
        check_string_ref(c, c.r32(ch + 4), strings, size, "tChannel.m_StreamName");
        expect(c.r32(ch + 0x10) == 0, "tChannel.m_pStream is not NULL in the file");
    }
}
const FieldDesc kRMaterialDataFields[] = {
    SK8_FIELD("m_uiNumMaterials", 0x00, U32),
    SK8_FIELD("m_uiNumChannels", 0x04, U32),
    SK8_PTR_OBJ_STRUCT("m_pMaterials", 0x08, kRMaterial, "m_uiNumMaterials"),
    SK8_PTR_OBJ_STRUCT("m_pChannels", 0x0C, kRChannel, "m_uiNumChannels"),
    SK8_PTR_OBJ_OPAQUE("m_StringList", 0x10),                 // rmaterial_custom
};
SK8_STRUCT_DESC(kRMaterialDataDesc, "tRMaterialData", 20, kRMaterialDataFields, rmaterial_custom);

// ---- RWOBJECTTYPE_RENDERBLENDSHAPEDATA (0xEB000E)
// pegasus::tRBlendShapeData, include/pegasus/rblendshapedata.h:36-50; fixup
// src/rblendshapedata.cpp:152-177.
//   0x00 VertexDescriptor* id; 0x04 MeshHelper* id; 0x08 u32 m_uiNumMeshes
//   0x0C tRMeshData** m_ppMeshTable   offset -> m_uiNumMeshes ids
//   0x10 u32 m_uiNumBlendVertexWeights
//   0x14 float* m_pBlendVertexWeights offset -> m_uiNumBlendVertexWeights floats
// Shipped (1,658): one mesh, table at 0x18, m_uiNumBlendVertexWeights == 0 and m_pBlendVertexWeights
// a stale build-machine address (0xE4xxxxxx..0xFDxxxxxx) that the fixup still rebases; nothing
// reads it without weights. It is swapped as the 32-bit pointer slot it is.
void rblend_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    const uint32_t nmeshes = c.r32(base + 8), table = c.r32(base + 12), nweights = c.r32(base + 16);
    const uint32_t weights = c.r32(base + 20);
    expect(table == 0x18 && nmeshes <= (size - 0x18) / 4, "tRBlendShapeData: mesh table layout");
    uint32_t end = table + 4 * nmeshes;
    if (nweights) {
        expect(weights == end && nweights <= (size - end) / 4, "tRBlendShapeData: weights do not follow the mesh table");
        c.swap(weights, 4, nweights);
        check_floats(c, weights, nweights, 1e6f, "tRBlendShapeData weight");
        end += 4 * nweights;
    }
    expect(end == size, "tRBlendShapeData: object size");
    check_object_id(c, base + 0, false, "tRBlendShapeData.m_pVertexDescriptor", {kVertexDescriptor});
    check_object_id(c, base + 4, false, "tRBlendShapeData.m_pMeshHelper", {kMeshHelper});
    for (uint32_t i = 0; i < nmeshes; ++i)
        check_object_id(c, table + 4 * i, false, "tRBlendShapeData mesh", {kRMeshData});
}
const FieldDesc kRBlendFields[] = {
    SK8_FIELD("m_pVertexDescriptor", 0x00, ObjectId),
    SK8_FIELD("m_pMeshHelper", 0x04, ObjectId),
    SK8_FIELD("m_uiNumMeshes", 0x08, U32),
    SK8_PTR_OBJ("m_ppMeshTable", 0x0C, ObjectId, "m_uiNumMeshes"),
    SK8_FIELD("m_uiNumBlendVertexWeights", 0x10, U32),
    SK8_PTR_OBJ_OPAQUE("m_pBlendVertexWeights", 0x14),        // rblend_custom
};
SK8_STRUCT_DESC(kRBlend, "tRBlendShapeData", 0x18, kRBlendFields, rblend_custom);

} // namespace

void register_types_pegasus_render() {
    register_type({kRMeshData, "RENDERMESHDATA", TypeClass::Described, &kRMesh,
                   "pegasus rmeshdata.h:42-87, rmeshdata.cpp:195"});
    register_type({0x00EB0001, "RENDERMODELDATA", TypeClass::Described, &kRModel,
                   "pegasus rmodeldata.h:51-79, rmodeldata.cpp:202"});
    register_type({kRMaterialData, "RENDERMATERIALDATA", TypeClass::Described, &kRMaterialDataDesc,
                   "pegasus rmaterialdata.h:27-83, rmaterialdata.cpp:188"});
    register_type({kRBlendShapeData, "RENDERBLENDSHAPEDATA", TypeClass::Described, &kRBlend,
                   "pegasus rblendshapedata.h:36-50, rblendshapedata.cpp:152"});
}

} // namespace sk8
