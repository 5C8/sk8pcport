// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 list: intrusive doubly linked list of CMassiveListNode with a current-position cursor.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVELIST_H
#define MASSIVELIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveListNode.h"

namespace MassiveAdClient3 {

/// Doubly linked list of CMassiveListNode (16 bytes): head, tail, a cursor for the GoTo* iteration and the node count.
/// The zone manager, ad objects and request queues keep their objects in these.
class CMassiveList
{
public:
    // 0x834A5080
    CMassiveList()
    {
        m_pHead = 0;
        m_pTail = 0;
        m_pCurr = 0;
        m_uSize = 0;
    }

    ~CMassiveList();

    int Prepend(CMassiveListNode *pNode);

    int Append(CMassiveListNode *pNode);

    CMassiveListNode *Find(void *pData);

    int Remove(CMassiveListNode *pNode, int bDelete);

    /**
     \brief Removes and deletes the node that holds pData.
     \param pData    The listed object.
     \param bDelete  Not used: the node is always deleted.
     \return         1 if a node was removed, 0 if pData is not in the list.
    */
    // 0x834A5098
    int Remove(void *pData, int bDelete)
    {
        CMassiveListNode *pNode = Find(pData);
        return Remove(pNode, 1);
    }

    void RemoveAll();

    int MoveToEnd(void *pData);

    // 0x834A50D8
    int IsEmpty()
    {
        return m_uSize > 0 ? 0 : 1;
    }

    // 0x834A8850
    unsigned int GetSize()
    {
        return m_uSize;
    }

    CMassiveListNode *GoToStart();

    CMassiveListNode *GoToEnd();

    CMassiveListNode *GoToNext();

    CMassiveListNode *GoToPrevious();

    // 0x834A50F0
    CMassiveListNode *GetCurr()
    {
        return m_pCurr;
    }

    void *GetCurrData();

    static void *operator new[](unsigned int size);

    static void operator delete[](void *pMemory);

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

private:
    CMassiveListNode *m_pHead;
    CMassiveListNode *m_pTail;
    CMassiveListNode *m_pCurr;
    unsigned int m_uSize;
};

} // namespace MassiveAdClient3

#endif // MASSIVELIST_H
