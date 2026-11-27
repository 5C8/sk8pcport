// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Inline members of rw::core::filesys::detail::ListSingle (declared in list.h) that insert,
/// remove and look up nodes.

#ifndef RW_CORE_FILESYS_DETAIL_LIST_INLINES_H
#define RW_CORE_FILESYS_DETAIL_LIST_INLINES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "list.h"
#include "eaassert/eaassert.h"

namespace rw {
namespace core {
namespace filesys {
namespace detail {

// 0x833D84F8: AsyncOp
/// Inserts node at the head of the list.
template <typename T>
inline void ListSingle<T>::Push(T *node)
{
    node->next = mHead;
    mHead = node;
    ++mNumNodes;
    if (node->next == NULL) // the list was empty
        mTail = node;
}

// 0x833D8378: Device, 0x833D8728: FilterStruct, 0x833D87B8: TapStruct, 0x833D8920: ChunkStruct
/// Adds node at the tail of the list.
template <typename T>
inline void ListSingle<T>::Append(T *node)
{
    T *tail = mTail;
    node->next = NULL;
    mTail = node;
    ++mNumNodes;
    if (tail == NULL) // the list was empty
        mHead = node;
    else
        tail->next = node;
}

// 0x833D8528: AsyncOp, 0x833D8760: FilterStruct, 0x833D87F0: TapStruct, 0x833D8958: ChunkStruct
/// Removes the head node and returns it (its link cleared), or NULL if the list was empty.
template <typename T>
inline T *ListSingle<T>::Pop()
{
    T *node = mHead;
    if (mHead != NULL) // mHead, not node: inlined in Device::ThreadEntry, the caller's NULL test stays
    {
        if (mHead == mTail)
        {
            mHead = NULL;
            mTail = NULL;
        }
        else
        {
            mHead = static_cast<T *>(mHead->next);
        }
        --mNumNodes;
        node->next = NULL;
    }
    return node;
}

// 0x833D8848: TapStruct
/**
  \brief Returns the node at a position, counted from the head (0).
  \param index  The position, at most GetCount() (which gives NULL, the tail's link).
  \return       The node.
*/
template <typename T>
inline T *ListSingle<T>::GetNode(unsigned int index)
{
    EA_ASSERT(index <= mNumNodes);

    T *retNode = mHead;

    while (index-- != 0)
    {
        EA_ASSERT(retNode != NULL);
        retNode = static_cast<T *>(retNode->next);
    }
    return retNode;
}

// 0x833D8580: AsyncOp
/// Inserts newnode after node, or at the head of the list when node is NULL.
template <typename T>
inline void ListSingle<T>::InsertAfter(T *node, T *newnode)
{
    if (node == NULL)
    {
        Push(newnode);
    }
    else
    {
        if (node->next == NULL)
            mTail = newnode;
        newnode->next = node->next;
        node->next = newnode;
        ++mNumNodes;
    }
}

// 0x833D83B0: Device, 0x833D85E0: AsyncOp
/**
  \brief Removes node (searched for from prev, else from the head); true if it was listed.
*/
template <typename T>
inline bool ListSingle<T>::Remove(T *node, T *prev)
{
    bool removed = false;

    EA_ASSERT(node != NULL);

    if (node == mHead)
    {
        removed = true;
        --mNumNodes;
        if (node == mTail)
            mHead = mTail = NULL;
        else
            mHead = static_cast<T *>(node->next);
    }
    else if (mHead != NULL)
    {
        // Walk from prev (or from the head) to node's predecessor.
        if (prev == NULL)
            prev = mHead;
        while (prev->next != NULL && prev->next != node)
            prev = static_cast<T *>(prev->next);

        if (prev->next != NULL && prev->next == node)
        {
            removed = true;
            --mNumNodes;
            prev->next = node->next;
            if (node == mTail)
                mTail = prev;
        }
    }

    if (removed)
        node->next = NULL;
    return removed;
}

} // namespace detail
} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_DETAIL_LIST_INLINES_H
