// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tTableOfContents: the table of contents of a pegasus arena (its objects by type and name).

#ifndef PEGASUS_TABLEOFCONTENTS_H
#define PEGASUS_TABLEOFCONTENTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "pegasus/raindata.h"

namespace pegasus {

/// Table-of-contents entry of a pegasus data file: name, guid and object type.
struct tTOCEntry
{
    tStringPtr m_Name;
    unsigned __int64 m_uiGuid;
    RwObjectType m_Type;
    void *m_pObject;
};

/// Pegasus arena object: m_uiItemsCount tTOCEntry records with their names, and a map from each object type to its
/// first entry (m_pTypeMap, m_uiTypeCount types); the pointers are offsets from the table while it is unfixed.
struct tTableOfContents
{
    /// Walks the entries of one object type.
    class cTypeIterator
    {
        const tTableOfContents &m_TOC;
        const RwObjectType m_Type;
        unsigned int m_uiPosition;

    public:
        cTypeIterator(const tTableOfContents &toc, RwObjectType type);

        unsigned int AtEnd() const;

        const tTOCEntry &GetItem() const;

        const tStringPtr GetName() const;

        const tTableOfContents::cTypeIterator &operator++();

    private:
        void FindFirst(RwObjectType type);
    };

    /// An object type and the index of its first entry.
    struct tTypeMap
    {
        RwObjectType m_Type;
        unsigned int m_uiIndex;
    };

    unsigned int m_uiItemsCount;
    tTOCEntry *m_pArray;
    tStringPtr m_pNames;
    unsigned int m_uiTypeCount;
    tTableOfContents::tTypeMap *m_pTypeMap;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

private:
    tTableOfContents(int);

public:
    tTableOfContents();

    static tTableOfContents *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    /**
      \brief The entry with index id (asserts id < Items()).
    */
    // 0x82888990
    const tTOCEntry &GetItem(unsigned int id) const
    {
#line 21
        rwASSERT(id < Items());
        return m_pArray[id];
    }

    const tStringPtr GetName(unsigned int) const;

    // 0x8287F500
    unsigned int Items() const
    {
        return m_uiItemsCount;
    }

    template <typename T>
    T *Addr2Offset(T *pAddr);

    template <typename T>
    T *Offset2Addr(T *pAddr);
};

/**
  \brief The offset of pAddr from the table (data about to be saved); it must lie after the table.
*/
// 0x83761290: Addr2Offset<unsigned char>
template <typename T>
inline T *tTableOfContents::Addr2Offset(T *pAddr)
{
    int iOffset = (int)((unsigned char *)pAddr - (unsigned char *)this);
#line 114
    rwASSERT(iOffset > 0);
    return (T *)iOffset;
}

/**
  \brief The address of the offset pAddr from the table (data just loaded); the offset may not be 0.
*/
// 0x83761408: Offset2Addr<tTableOfContents::tTypeMap>
template <typename T>
inline T *tTableOfContents::Offset2Addr(T *pAddr)
{
#line 123
    rwASSERT(NULL != pAddr);
    return (T *)((unsigned int)pAddr + (unsigned int)this);
}

} // namespace pegasus

#endif // PEGASUS_TABLEOFCONTENTS_H
