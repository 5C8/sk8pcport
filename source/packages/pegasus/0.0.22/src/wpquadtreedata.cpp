// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWorldPainterQuadTreeData: construction, sizes and arena callbacks (pointer fixup) of the world
/// painter quad trees.

#include "pegasus/pegasus.h"
#include "pegasus/wpquadtreedata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty quad tree.
*/
// 0x8375F228
#line 15
tWorldPainterQuadTreeData::tWorldPainterQuadTreeData()
{
    m_uiNumNodes = 0;
    m_pRootNode = NULL;
}

/**
  \brief Empties the quad tree (the nodes belong to the resource).
*/
// 0x8375F238
#line 24
void tWorldPainterQuadTreeData::Release()
{
    m_uiNumNodes = 0;
    m_pRootNode = NULL;
}

/**
  \brief Returns the arena object type of tWorldPainterQuadTreeData.
*/
// 0x8375F248
#line 33
RwObjectType tWorldPainterQuadTreeData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_WORLDPAINTERQUADTREEDATA);
}

/**
  \brief Memory of an empty tWorldPainterQuadTreeData: its size rounded up to the alignment.
*/
// 0x837692E8
#line 39
rw::ResourceDescriptor tWorldPainterQuadTreeData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tWorldPainterQuadTreeData.
*/
// 0x8375F258
#line 48
unsigned int tWorldPainterQuadTreeData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tWorldPainterQuadTreeData structure alone.
*/
// 0x8375F260
#line 56
unsigned int tWorldPainterQuadTreeData::GetSize(unsigned int numValues)
{
    return sizeof(tWorldPainterQuadTreeData);
}

/**
  \brief Size of a tWorldPainterQuadTreeData with its nodes behind it.
  \param Params  The number of nodes.
*/
// 0x8375F268
#line 64
unsigned int tWorldPainterQuadTreeData::GetSize(tWorldPainterQuadTreeData::Parameters &Params)
{
    // The structure size is already a multiple of the alignment.
    return GetSize(0) + Params.m_uiNumNodes * sizeof(tNode);
}

/**
  \brief Not supported: a quad tree is always made with its nodes (asserts).
  \return NULL.
*/
// 0x8375F280
#line 72
tWorldPainterQuadTreeData *tWorldPainterQuadTreeData::Initialize(const rw::Resource &resource)
{
    rwASSERT(false);
    return NULL;
}

/**
  \brief Constructs a tWorldPainterQuadTreeData in a resource with its nodes behind it.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of nodes.
  \return          The tWorldPainterQuadTreeData.
*/
// 0x837656A8
#line 81
tWorldPainterQuadTreeData *tWorldPainterQuadTreeData::Initialize(const rw::Resource &resource, const tWorldPainterQuadTreeData::Parameters &Params)
{
    tWorldPainterQuadTreeData *pWPQuadTreeData = new (resource.GetMemoryResource()) tWorldPainterQuadTreeData;
    pWPQuadTreeData->m_uiNumNodes = Params.m_uiNumNodes;
    pWPQuadTreeData->m_pRootNode = reinterpret_cast<tNode *>(pWPQuadTreeData + 1);

    return pWPQuadTreeData;
}

/**
  \brief Prepares the quad tree for saving: the node table pointer becomes an offset from the
         tWorldPainterQuadTreeData (the nodes refer to each other by index).
  \param ptr     The tWorldPainterQuadTreeData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x837656F0
#line 92
rw::core::arena::SizeAndAlignment *tWorldPainterQuadTreeData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tWorldPainterQuadTreeData *pWPQuadTreeData = static_cast<tWorldPainterQuadTreeData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    // (Lines 96-116 of the original produced no code.)
#line 117
    Addr2Offset(ptr, pWPQuadTreeData->m_pRootNode);
    return offset;
}

/**
  \brief Turns the offset of an unfixed quad tree back into a pointer (as Fixup).
*/
// 0x83769320
#line 123
void tWorldPainterQuadTreeData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up a loaded quad tree: the node table offset becomes a pointer.
  \param ptr       The tWorldPainterQuadTreeData.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x83765780
#line 130
unsigned int tWorldPainterQuadTreeData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tWorldPainterQuadTreeData *pWPQuadTreeData = static_cast<tWorldPainterQuadTreeData *>(ptr);
    rwASSERT(iterator->GetArena());

    // (Lines 134-142 of the original produced no code.)
#line 143
    Offset2Addr(ptr, pWPQuadTreeData->m_pRootNode);

    // (Lines 145-160 of the original produced no code.)
#line 161
    return 1;
}

/**
  \brief Registers the callback that fixes up tWorldPainterQuadTreeData objects when an arena is read (no
         destructor).
*/
// 0x83765800
#line 166
void tWorldPainterQuadTreeData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tWorldPainterQuadTreeData objects when an arena is
         written.
*/
// 0x83769328
#line 175
void tWorldPainterQuadTreeData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
