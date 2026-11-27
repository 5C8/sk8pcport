// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 list: linking, unlinking and cursor iteration of CMassiveListNode chains.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveList.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

/**
 \brief Links a node in front of the list.
 \param pNode  The node (unlinked).
 \return       1, or 0 if pNode is NULL.
*/
// 0x834AD010
int CMassiveList::Prepend(CMassiveListNode *pNode)
{
    if (!pNode)
    {
        return 0;
    }

    if (!m_pHead)
    {
        m_pTail = pNode;
    }
    else
    {
        pNode->m_pNext = m_pHead;
        m_pHead->m_pPrev = pNode;
    }

    m_pHead = pNode;
    m_uSize++;
    return 1;
}

/**
 \brief Links a node at the end of the list and makes it the current node.
 \param pNode  The node (unlinked).
 \return       1, or 0 if pNode is NULL.
*/
// 0x834AD060
int CMassiveList::Append(CMassiveListNode *pNode)
{
    if (!pNode)
    {
        return 0;
    }

    if (!m_pHead)
    {
        m_pHead = pNode;
    }
    else
    {
        m_pTail->m_pNext = pNode;
        pNode->m_pPrev = m_pTail;
    }

    m_pTail = pNode;
    m_pCurr = pNode;
    m_uSize++;
    return 1;
}

/**
 \brief Finds the node that holds an object.
 \param pData  The listed object.
 \return       Its node, or NULL.
*/
// 0x834AD0B8
CMassiveListNode *CMassiveList::Find(void *pData)
{
    for (CMassiveListNode *pNode = m_pHead; pNode; pNode = pNode->m_pNext)
    {
        if (pNode->m_pData == pData)
        {
            return pNode;
        }
    }

    return 0;
}

/**
 \brief Moves the cursor to the first node.
 \return  The first node, or NULL if the list is empty.
*/
// 0x834AD128
CMassiveListNode *CMassiveList::GoToStart()
{
    m_pCurr = m_pHead;
    return m_pCurr;
}

/**
 \brief Moves the cursor to the last node.
 \return  The last node, or NULL if the list is empty.
*/
// 0x834AD138
CMassiveListNode *CMassiveList::GoToEnd()
{
    m_pCurr = m_pTail;
    return m_pCurr;
}

/**
 \brief Advances the cursor.
 \return  The next node, or NULL at the end (or when there is no current node).
*/
// 0x834AD148
CMassiveListNode *CMassiveList::GoToNext()
{
    if (!m_pCurr)
    {
        return 0;
    }

    m_pCurr = m_pCurr->m_pNext;
    return m_pCurr;
}

/**
 \brief Moves the cursor back.
 \return  The previous node, or NULL at the start (or when there is no current node).
*/
// 0x834AD170
CMassiveListNode *CMassiveList::GoToPrevious()
{
    if (!m_pCurr)
    {
        return 0;
    }

    m_pCurr = m_pCurr->m_pPrev;
    return m_pCurr;
}

/**
 \brief Returns the object at the cursor.
 \return  The current node's object, or NULL when there is no current node.
*/
// 0x834AD198
void *CMassiveList::GetCurrData()
{
    if (m_pCurr)
    {
        return m_pCurr->m_pData;
    }

    return 0;
}

/**
 \brief Allocates an array of lists through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834AD1B8
void *CMassiveList::operator new[](unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees an array of lists through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834AD1C8
void CMassiveList::operator delete[](void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Allocates a list through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834AD1E8
void *CMassiveList::operator new(unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees a list through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834AD1F8
void CMassiveList::operator delete(void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Unlinks a node, moving the cursor past it, and optionally deletes it.
 \param pNode    The node (must be in this list).
 \param bDelete  Nonzero to delete the node after unlinking it.
 \return         1, or 0 if pNode is NULL.
*/
// 0x834AD218
int CMassiveList::Remove(CMassiveListNode *pNode, int bDelete)
{
    if (!pNode)
    {
        return 0;
    }

    if (m_pHead == pNode)
    {
        m_pHead = pNode->m_pNext;
    }

    if (m_pTail == pNode)
    {
        m_pTail = pNode->m_pPrev;
    }

    if (pNode->m_pPrev)
    {
        pNode->m_pPrev->m_pNext = pNode->m_pNext;
    }

    if (pNode->m_pNext)
    {
        pNode->m_pNext->m_pPrev = pNode->m_pPrev;
    }

    if (pNode == m_pCurr)
    {
        m_pCurr = pNode->m_pNext;
    }

    if (bDelete)
    {
        delete pNode;
    }

    m_uSize--;
    return 1;
}

/**
 \brief Unlinks and deletes every node (the listed objects are not deleted).
*/
// 0x834AD2E8
void CMassiveList::RemoveAll()
{
    while (m_pHead)
    {
        Remove(m_pHead, 1);
    }
}

/**
 \brief Destroys the list and its nodes.
*/
// 0x834AD330
CMassiveList::~CMassiveList()
{
    RemoveAll();
}

/**
 \brief Moves the node that holds an object to the end of the list (and makes it current).
 \param pData  The listed object.
 \return       1, or 0 if pData is not in the list.
*/
// 0x834AD338
int CMassiveList::MoveToEnd(void *pData)
{
    CMassiveListNode *pNode = Find(pData);
    if (!pNode)
    {
        return 0;
    }

    Remove(pNode, 0);
    Append(pNode);
    return 1;
}

} // namespace MassiveAdClient3
