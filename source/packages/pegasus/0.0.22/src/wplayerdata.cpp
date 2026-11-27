// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWorldPainterLayerData: construction, sizes and arena callbacks (quad tree and dictionary ids) of
/// the world painter layers.

#include "pegasus/wplayerdata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs a layer with no quad tree, no dictionary and no layer type (guid -1).
*/
// 0x8375F1D0
#line 15
tWorldPainterLayerData::tWorldPainterLayerData()
{
    m_pQuadTree = NULL;
    m_pDictionary = NULL;
    m_iLayerTypeGuid = -1;
}

/**
  \brief Clears the layer (the quad tree and dictionary belong to the arena).
*/
// 0x8375F1E8
#line 25
void tWorldPainterLayerData::Release()
{
    m_pQuadTree = NULL;
    m_pDictionary = NULL;
    m_iLayerTypeGuid = -1;
}

/**
  \brief Returns the arena object type of tWorldPainterLayerData.
*/
// 0x8375F200
#line 35
RwObjectType tWorldPainterLayerData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_WORLDPAINTERLAYERDATA);
}

/**
  \brief Memory of a tWorldPainterLayerData: its size rounded up to the alignment.
*/
// 0x83769130
#line 41
rw::ResourceDescriptor tWorldPainterLayerData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tWorldPainterLayerData.
*/
// 0x8375F210
#line 50
unsigned int tWorldPainterLayerData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of a tWorldPainterLayerData.
*/
// 0x8375F218
#line 58
unsigned int tWorldPainterLayerData::GetSize(unsigned int numValues)
{
    return sizeof(tWorldPainterLayerData);
}

/**
  \brief Size of a tWorldPainterLayerData (a layer has no data of its own behind it).
*/
// 0x8375F220
#line 66
unsigned int tWorldPainterLayerData::GetSize(tWorldPainterLayerData::Parameters &Params)
{
    return sizeof(tWorldPainterLayerData);
}

/**
  \brief Constructs an empty tWorldPainterLayerData in a resource.
  \return The tWorldPainterLayerData (NULL when the resource has no memory).
*/
// 0x83765630
#line 74
tWorldPainterLayerData *tWorldPainterLayerData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tWorldPainterLayerData;
}

/**
  \brief Constructs an empty tWorldPainterLayerData in a resource, then clears it again. Note: the Release call
         writes through the pointer even when the resource has no memory (binary behaviour, kept).
  \return The tWorldPainterLayerData.
*/
// 0x83765660
#line 82
tWorldPainterLayerData *tWorldPainterLayerData::Initialize(const rw::Resource &resource, const tWorldPainterLayerData::Parameters &Params)
{
    tWorldPainterLayerData *pWPLayerData = new (resource.GetMemoryResource()) tWorldPainterLayerData;

    // (Lines 86-87 of the original produced no code.)
#line 88
    pWPLayerData->Release();
    return pWPLayerData;
}

/**
  \brief Prepares the layer for saving: its quad tree and dictionary become arena object ids.
  \param ptr     The tWorldPainterLayerData.
  \param offset  Unfix context (its iterator's arena gives the ids).
  \return        offset.
*/
// 0x83769168
#line 93
rw::core::arena::SizeAndAlignment *tWorldPainterLayerData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tWorldPainterLayerData *pWPLayerData = static_cast<tWorldPainterLayerData *>(ptr);
    rw::core::arena::Arena *pArena = offset->iterator->GetArena();
    rwASSERT(pArena);

    pArena->ReplaceObjectWithId(pWPLayerData->m_pQuadTree);
    pArena->ReplaceObjectWithId(pWPLayerData->m_pDictionary);

    // (Lines 101-104 of the original produced no code.)
#line 105
    return offset;
}

/**
  \brief Turns the ids of an unfixed layer back into objects (as Fixup).
*/
// 0x8376A3B0
#line 110
void tWorldPainterLayerData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded layer: its quad tree and dictionary ids become objects of the arena.
  \param ptr       The tWorldPainterLayerData.
  \param iterator  Arena iterator.
  \return          1 (success).
*/
// 0x83769200
#line 117
unsigned int tWorldPainterLayerData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tWorldPainterLayerData *pWPLayerData = static_cast<tWorldPainterLayerData *>(ptr);
    rw::core::arena::Arena *pArena = iterator->GetArena();
    rwASSERT(pArena);

    // (Lines 122-131 of the original produced no code.)
#line 132
    pArena->ReplaceIdWithObject(pWPLayerData->m_pQuadTree);
    pArena->ReplaceIdWithObject(pWPLayerData->m_pDictionary);


    return 1;
}

/**
  \brief Registers the callback that fixes up tWorldPainterLayerData objects when an arena is read (no
         destructor).
*/
// 0x837692A8
#line 141
void tWorldPainterLayerData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tWorldPainterLayerData objects when an arena is written.
*/
// 0x8376A3B8
#line 150
void tWorldPainterLayerData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
