// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 list node: one link of a CMassiveList, holding an untyped pointer to the listed object.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVELISTNODE_H
#define MASSIVELISTNODE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace MassiveAdClient3 {

/// Link of the intrusive doubly linked CMassiveList (12 bytes); the list owns the links, not the data they point at.
class CMassiveListNode
{
    friend class CMassiveList;

public:
    CMassiveListNode(void *pData);

    ~CMassiveListNode();

    // Not in the binary (always inlined): the library's code outside CMassiveList reads the links through these.
    CMassiveListNode *GetNext()
    {
        return m_pNext;
    }

    void *GetData()
    {
        return m_pData;
    }

    static void *operator new[](unsigned int size);

    static void operator delete[](void *pMemory);

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

private:
    CMassiveListNode *m_pNext;
    CMassiveListNode *m_pPrev;
    void *m_pData;
};

} // namespace MassiveAdClient3

#endif // MASSIVELISTNODE_H
