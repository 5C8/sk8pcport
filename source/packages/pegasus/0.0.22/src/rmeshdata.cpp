// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRMeshData: construction, sizes and arena callbacks (render object ids and pointer fixup) of a
/// render mesh.

#include "pegasus/rmeshdata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty mesh (the index and vertex buffers and the vertex count are left as they are).
*/
// 0x83763E40
#line 16
tRMeshData::tRMeshData()
    : m_pVertexDescriptor(NULL)
    , m_pMeshHelper(NULL)
{
    m_DrawParams.m_pDrawParameters = NULL;
    m_pRemapTable = NULL;
    m_bIsIndexed = 0;
    m_uiNumBoneMats = 0;
    m_uiNumBlendShapes = 0;
    m_pBlendShapeTable = NULL;
    m_szBlendShapeNames.Offset = 0;
}

/**
  \brief Empties the mesh (the memory belongs to the resource).
*/
// 0x8375EBA8
#line 32
void tRMeshData::Release()
{
    m_pVertexDescriptor = NULL;
    m_pMeshHelper = NULL;
    m_DrawParams.m_pDrawParameters = NULL;
    m_pRemapTable = NULL;
    m_bIsIndexed = 0;
    m_uiNumBoneMats = 0;
    m_uiNumBlendShapes = 0;
    m_pBlendShapeTable = NULL;
    m_szBlendShapeNames.Offset = 0;
}

/**
  \brief Returns the arena object type of tRMeshData.
*/
// 0x8375EBD8
#line 48
RwObjectType tRMeshData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_RENDERMESHDATA);
}

/**
  \brief Memory of an empty tRMeshData: its size rounded up to the alignment.
*/
// 0x83767E10
#line 54
rw::ResourceDescriptor tRMeshData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(sizeof(tRMeshData), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tRMeshData.
*/
// 0x8375EBE0
#line 63
unsigned int tRMeshData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of a tRMeshData with its data: the structure (rounded up to the alignment), the draw parameters
         (indexed or not), the blend shape table and the blend shape names.
  \param parameters  Number and kind of draw parameters, number of blend shapes and length of their names.
*/
// 0x8375EBE8
#line 71
unsigned int tRMeshData::GetSize(const tRMeshData::Parameters &parameters)
{
    unsigned int size;
    if (parameters.m_bIndexed)
        size = ALIGNSIZE32(sizeof(tRMeshData), GetAlignment(0)) + parameters.m_iNumParams * sizeof(renderengine::DrawIndexedParameters);
    else
        size = ALIGNSIZE32(sizeof(tRMeshData), GetAlignment(0)) + parameters.m_iNumParams * sizeof(renderengine::DrawParameters);

    unsigned int blendShapeSize = parameters.m_iNumOfBlendShapes * sizeof(tBlendShapeInfo)
        + parameters.m_iBlendNamesLength;

    return blendShapeSize + size;
}

/**
  \brief Constructs a tRMeshData in a resource with its draw parameters behind it, then the blend shape table and
         names. Note: the blend shape table follows a single draw parameter structure, whatever m_iNumParams
         (binary behaviour, kept).
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    Kind of draw parameters and number of blend shapes.
  \return          The tRMeshData.
*/
// 0x83763E70
#line 87
tRMeshData *tRMeshData::Initialize(const rw::Resource &resource, const tRMeshData::Parameters &Params)
{
    tRMeshData *pRMeshData = new (resource.GetMemoryResource()) tRMeshData;

    pRMeshData->m_DrawParams.m_pDrawParameters = reinterpret_cast<renderengine::DrawParameters *>(pRMeshData + 1);
    pRMeshData->m_uiNumBlendShapes = Params.m_iNumOfBlendShapes;
    pRMeshData->m_pBlendShapeTable = NULL;
    pRMeshData->m_szBlendShapeNames.Offset = 0;
    pRMeshData->m_pMeshHelper = NULL;
    pRMeshData->m_pIndexBuffer = NULL;
    pRMeshData->m_pVertexBuffer = NULL;
    pRMeshData->m_uiNumVerts = 0;

    if (Params.m_iNumOfBlendShapes != 0)
    {
        if (Params.m_bIndexed)
            pRMeshData->m_pBlendShapeTable = reinterpret_cast<tBlendShapeInfo *>(pRMeshData->m_DrawParams.m_pDrawIndexedParameters + 1);
        else
            pRMeshData->m_pBlendShapeTable = reinterpret_cast<tBlendShapeInfo *>(pRMeshData->m_DrawParams.m_pDrawParameters + 1);

        pRMeshData->m_szBlendShapeNames.Pointer = reinterpret_cast<unsigned char *>(pRMeshData->m_pBlendShapeTable + pRMeshData->m_uiNumBlendShapes);
    }

    return pRMeshData;
}

/**
  \brief Prepares a mesh for saving: the vertex descriptor, mesh helper, index and vertex buffers (when set),
         remap table and blend shapes become arena object ids; the draw parameters, blend shape names, table and
         name list become offsets from the mesh.
  \param ptr     The tRMeshData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x83767E48
#line 115
rw::core::arena::SizeAndAlignment *tRMeshData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tRMeshData *pRMeshData = static_cast<tRMeshData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();

    rwASSERT(pArena);

    pArena->ReplaceObjectWithId(pRMeshData->m_pVertexDescriptor);
    pArena->ReplaceObjectWithId(pRMeshData->m_pMeshHelper);
    if (pRMeshData->m_pIndexBuffer != NULL)
        pArena->ReplaceObjectWithId(pRMeshData->m_pIndexBuffer);
    if (pRMeshData->m_pVertexBuffer != NULL)
        pArena->ReplaceObjectWithId(pRMeshData->m_pVertexBuffer);
    pArena->ReplaceObjectWithId(pRMeshData->m_pRemapTable);

    Addr2Offset(ptr, pRMeshData->m_DrawParams.m_pDrawParameters);

    for (unsigned int uiBlendShape = 0; uiBlendShape < pRMeshData->m_uiNumBlendShapes; ++uiBlendShape)
    {
        pArena->ReplaceObjectWithId(pRMeshData->m_pBlendShapeTable[uiBlendShape].m_pBlendShapeItem);
        Addr2Offset(ptr, pRMeshData->m_pBlendShapeTable[uiBlendShape].m_szBlendShapeName.Pointer);
    }

    if (pRMeshData->m_pBlendShapeTable != NULL)
        Addr2Offset(ptr, pRMeshData->m_pBlendShapeTable);
    if (pRMeshData->m_szBlendShapeNames.Pointer != NULL)
        Addr2Offset(ptr, pRMeshData->m_szBlendShapeNames.Pointer);
    return offset;
}

/**
  \brief Turns the ids and offsets of an unfixed mesh back into objects and pointers (as Fixup).
*/
// 0x8376A298
#line 198
void tRMeshData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded mesh: the render object ids become objects of the arena (index and vertex buffers
         only when set), the draw parameter, blend shape table, name list and blend shape name offsets become
         pointers.
  \param ptr       The tRMeshData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83767FB0
#line 205
unsigned int tRMeshData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tRMeshData *pRMeshData = static_cast<tRMeshData *>(ptr);

    // (Lines 209-230 of the original produced no code; the assert below passes __LINE__ 232.)
#line 231
    rw::core::arena::Arena *pArena = iterator->GetArena();
    rwASSERT(pArena);

    pArena->ReplaceIdWithObject(pRMeshData->m_pVertexDescriptor);
    pArena->ReplaceIdWithObject(pRMeshData->m_pMeshHelper);
    if (pRMeshData->m_pIndexBuffer != NULL)
        pArena->ReplaceIdWithObject(pRMeshData->m_pIndexBuffer);
    if (pRMeshData->m_pVertexBuffer != NULL)
        pArena->ReplaceIdWithObject(pRMeshData->m_pVertexBuffer);
    pArena->ReplaceIdWithObject(pRMeshData->m_pRemapTable);

    Offset2Addr(ptr, pRMeshData->m_DrawParams.m_pDrawParameters);
    FixupAddress(pRMeshData->m_pBlendShapeTable, ptr);
    FixupAddress(pRMeshData->m_szBlendShapeNames.Pointer, ptr);

    for (unsigned int uiBlendShape = 0; uiBlendShape < pRMeshData->m_uiNumBlendShapes; ++uiBlendShape)
    {
        Offset2Addr(ptr, pRMeshData->m_pBlendShapeTable[uiBlendShape].m_szBlendShapeName.Pointer);
        pArena->ReplaceIdWithObject(pRMeshData->m_pBlendShapeTable[uiBlendShape].m_pBlendShapeItem);
    }

    return 1;
}

/**
  \brief Registers the callback that fixes up tRMeshData objects when an arena is read (no destructor).
*/
// 0x83768178
#line 296
void tRMeshData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tRMeshData objects when an arena is written.
*/
// 0x8376A2A0
#line 305
void tRMeshData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
