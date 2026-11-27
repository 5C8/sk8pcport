// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tSimpleTriMeshData: construction, sizes and arena callbacks (pointer fixup) of the simple triangle
/// meshes.

#include "pegasus/simpletrimeshdata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty mesh.
*/
// 0x8375ED38
#line 16
tSimpleTriMeshData::tSimpleTriMeshData()
{
    m_uiNumVertexPositions = 0;
    m_uiNumVertexNormals = 0;
    m_uiNumVertexIndices = 0;
    m_pVertexPositions = NULL;
    m_pVertexNormals = NULL;
    m_pVertexIndices = NULL;
}

/**
  \brief Empties the mesh (the memory belongs to the resource).
*/
// 0x8375ED58
#line 29
void tSimpleTriMeshData::Release()
{
    m_uiNumVertexPositions = 0;
    m_uiNumVertexNormals = 0;
    m_uiNumVertexIndices = 0;
    m_pVertexPositions = NULL;
    m_pVertexNormals = NULL;
    m_pVertexIndices = NULL;
}

/**
  \brief Returns the arena object type of tSimpleTriMeshData.
*/
// 0x8375ED78
#line 42
RwObjectType tSimpleTriMeshData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_SIMPLETRIMESHDATA);
}

/**
  \brief Memory of an empty tSimpleTriMeshData: its size rounded up to the alignment.
*/
// 0x837689A8
#line 48
rw::ResourceDescriptor tSimpleTriMeshData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tSimpleTriMeshData.
*/
// 0x8375ED88
#line 57
unsigned int tSimpleTriMeshData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tSimpleTriMeshData structure alone.
*/
// 0x8375ED90
#line 65
unsigned int tSimpleTriMeshData::GetSize(unsigned int numValues)
{
    return sizeof(tSimpleTriMeshData);
}

/**
  \brief Size of a tSimpleTriMeshData with its tables: the structure (not rounded up), the vertex positions,
         the vertex normals and the vertex indices.
*/
// 0x8375ED98
#line 76
unsigned int tSimpleTriMeshData::GetSize(unsigned int numVertexPositions, unsigned int numVertexNormals, unsigned int numVertexIndices)
{
    return sizeof(tSimpleTriMeshData) + numVertexPositions * sizeof(rw::math::fpu::Vector3Template<float>) + numVertexNormals * sizeof(rw::math::fpu::Vector3Template<float>) + numVertexIndices * sizeof(unsigned int);
}

/**
  \brief Constructs an empty tSimpleTriMeshData in a resource.
  \return The tSimpleTriMeshData (NULL when the resource has no memory).
*/
// 0x83764040
#line 84
tSimpleTriMeshData *tSimpleTriMeshData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tSimpleTriMeshData;
}

/**
  \brief Prepares the mesh for saving: the vertex position, normal and index table pointers become offsets from
         the tSimpleTriMeshData.
  \param ptr     The tSimpleTriMeshData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x83764078
#line 91
rw::core::arena::SizeAndAlignment *tSimpleTriMeshData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tSimpleTriMeshData *pSimpleTriMeshData = static_cast<tSimpleTriMeshData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    Addr2Offset(ptr, pSimpleTriMeshData->m_pVertexPositions);
    Addr2Offset(ptr, pSimpleTriMeshData->m_pVertexNormals);
    Addr2Offset(ptr, pSimpleTriMeshData->m_pVertexIndices);

    // (Lines 100-122 of the original produced no code.)
#line 123
    return offset;
}

/**
  \brief Turns the offsets of an unfixed mesh back into pointers (as Fixup).
*/
// 0x837689E0
#line 128
void tSimpleTriMeshData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded mesh: the vertex position, normal and index table offsets become pointers.
  \param ptr       The tSimpleTriMeshData.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x83764120
#line 135
unsigned int tSimpleTriMeshData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tSimpleTriMeshData *pSimpleTriMeshData = static_cast<tSimpleTriMeshData *>(ptr);

    // The original checks the arena three times (asserts on lines 140, 153 and 163; the lines between them
    // produced no code).
#line 140
    rwASSERT(iterator->GetArena());
#line 153
    rwASSERT(iterator->GetArena());

    Offset2Addr(ptr, pSimpleTriMeshData->m_pVertexPositions);
    Offset2Addr(ptr, pSimpleTriMeshData->m_pVertexNormals);
    Offset2Addr(ptr, pSimpleTriMeshData->m_pVertexIndices);
#line 163
    rwASSERT(iterator->GetArena());

    // (Lines 164-179 of the original produced no code.)
#line 180
    return 1;
}

/**
  \brief Registers the callback that fixes up tSimpleTriMeshData objects when an arena is read (no destructor).
*/
// 0x83764238
#line 185
void tSimpleTriMeshData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tSimpleTriMeshData objects when an arena is written.
*/
// 0x837689E8
#line 194
void tSimpleTriMeshData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
