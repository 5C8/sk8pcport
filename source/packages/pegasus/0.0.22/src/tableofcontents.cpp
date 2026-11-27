// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tTableOfContents: arena callbacks (object ids and pointer fixup) of the table of contents, and its
/// iterator over the entries of one object type.

#include "pegasus/tableofcontents.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Registers the callbacks that unfix and refix tTableOfContents objects when an arena is written.
*/
// 0x8376A370
#line 11
void tTableOfContents::RegisterArenaWriteCallbacks()
{

    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

/**
  \brief Registers the callback that fixes up tTableOfContents objects when an arena is read (no destructor).
*/
// 0x83768BF8
#line 21
void tTableOfContents::RegisterArenaReadCallbacks()
{

    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Returns the arena object type of tTableOfContents.
*/
// 0x8375EE78
#line 32
RwObjectType tTableOfContents::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_TABLEOFCONTENTS);
}

/**
  \brief Prepares the table for saving: each entry's object becomes its arena id and its name (when set) an
         offset; then the entry, name and type map pointers become offsets from the table.
  \param pV       The tTableOfContents.
  \param pOffset  Unfix context (its iterator's arena gives the ids).
  \return         pOffset.
*/
// 0x83768C38
#line 39
rw::core::arena::SizeAndAlignment *tTableOfContents::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tTableOfContents *pTOC = static_cast<tTableOfContents *>(pV);
    rw::core::arena::Arena *pArena = pOffset->iterator->GetArena();
    rwASSERT(pArena);

    for (unsigned int i = 0; i < pTOC->m_uiItemsCount; ++i)
    {
        pArena->ReplaceObjectWithId(pTOC->m_pArray[i].m_pObject);
        if (pTOC->m_pArray[i].m_Name.Pointer != NULL)
            pTOC->m_pArray[i].m_Name.Pointer = pTOC->Addr2Offset(pTOC->m_pArray[i].m_Name.Pointer);
    }

    // (Lines 51-61 of the original produced no code.)
#line 62
    pTOC->m_pArray = pTOC->Addr2Offset(pTOC->m_pArray);
    pTOC->m_pNames.Pointer = pTOC->Addr2Offset(pTOC->m_pNames.Pointer);
    pTOC->m_pTypeMap = pTOC->Addr2Offset(pTOC->m_pTypeMap);

    // (Lines 66-71 of the original produced no code.)
#line 72
    return pOffset;
}

/**
  \brief Turns the ids and offsets of an unfixed table back into objects and pointers (as Fixup).
*/
// 0x83768E40
#line 78
void tTableOfContents::Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator)
{
    Fixup(pV, pIterator);
}

/**
  \brief Fixes up a loaded table: the type map, entry and name offsets become pointers; then each entry's object
         id becomes the object of the arena and its name offset (when set) a pointer.
  \param pV         The tTableOfContents.
  \param pIterator  Arena iterator.
  \return           1 (success).
*/
// 0x837649E0
#line 86
unsigned int tTableOfContents::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tTableOfContents *pTOC = static_cast<tTableOfContents *>(pV);

    // (Lines 89-97 of the original produced no code.) The type map and entry addresses are first computed into
    // locals that are never used; the calls are kept because the binary makes them.
#line 98
    tTableOfContents::tTypeMap *pTypeMap = pTOC->Offset2Addr(pTOC->m_pTypeMap);
    tTOCEntry *pArray = pTOC->Offset2Addr(pTOC->m_pArray);

    // (Lines 100-120 of the original produced no code.)
#line 121
    pTOC->m_pTypeMap = pTOC->Offset2Addr(pTOC->m_pTypeMap);
    pTOC->m_pArray = pTOC->Offset2Addr(pTOC->m_pArray);
    pTOC->m_pNames.Pointer = pTOC->Offset2Addr(pTOC->m_pNames.Pointer);

    rw::core::arena::Arena *pArena = pIterator->GetArena();
    rwASSERT(NULL != pArena);

    for (unsigned int i = 0; i < pTOC->m_uiItemsCount; ++i)
    {
        pArena->ReplaceIdWithObject(pTOC->m_pArray[i].m_pObject);
        if (pTOC->m_pArray[i].m_Name.Pointer != NULL)
            pTOC->m_pArray[i].m_Name.Pointer = pTOC->Offset2Addr(pTOC->m_pArray[i].m_Name.Pointer);
    }

    // (Lines 134-135 of the original produced no code.)
#line 136
    return 1;
}

/**
  \brief Starts at the first entry of an object type.
  \param toc   The table of contents.
  \param type  The object type to walk.
*/
// 0x83764BB0
#line 142
tTableOfContents::cTypeIterator::cTypeIterator(const tTableOfContents &toc, RwObjectType type) : m_TOC(toc), m_Type(type)
{
    FindFirst(type);
}

/**
  \brief Whether the iterator has passed the last entry of its type (or of the table).
*/
// 0x8375EE88
#line 150
unsigned int tTableOfContents::cTypeIterator::AtEnd() const
{
    if (m_uiPosition == m_TOC.Items()) return 1;
    return m_Type != m_TOC.m_pArray[m_uiPosition].m_Type;
    // (Lines 154-156 of the original produced no code.)
#line 157
}

/**
  \brief Moves to the first entry of an object type, through the type map; to the end when the table has no
         entry of that type.
  \param type  The object type.
*/
// 0x8375EED0
#line 162
void tTableOfContents::cTypeIterator::FindFirst(RwObjectType type)
{

    for (unsigned int i = 0; i < m_TOC.m_uiTypeCount; ++i)
    {
        if (m_TOC.m_pTypeMap[i].m_Type == type)
        {
            m_uiPosition = m_TOC.m_pTypeMap[i].m_uiIndex;
            return;
        }
    }
    m_uiPosition = m_TOC.Items();
}

} // namespace pegasus
