// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Intrusive singly linked list of the file system (devices, queued operations, stream taps,
/// filters and chunks): the elements derive from ListNodeS, which holds the link.

#ifndef RW_CORE_FILESYS_DETAIL_LIST_H
#define RW_CORE_FILESYS_DETAIL_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace rw {
namespace core {
namespace filesys {
namespace detail {

template <typename T>
class ListSingleIterator;

/// ListSingle: an intrusive singly linked list of T (a class derived from ListNodeS) that keeps
/// its head, its tail and its node count. The list does not own its nodes. Instantiated for the
/// Manager's Device list, a Device's AsyncOp queue and a Stream's TapStruct, FilterStruct and
/// ChunkStruct lists. Push, Append, Pop, GetNode, InsertAfter and Remove are in list_inlines.h.
template <typename T>
class ListSingle
{
    T *mHead;
    T *mTail;
    unsigned int mNumNodes;

public:
    // 0x833D80C0: Device, 0x833D8118: AsyncOp, 0x833D81D8: FilterStruct, 0x833D8230: TapStruct,
    // 0x833D8290: ChunkStruct
    ListSingle()
    : mHead(NULL),
      mTail(NULL),
      mNumNodes(0)
    {
    }

    // 0x833D80D8: Device, 0x833D8130: AsyncOp, 0x833D81F0: FilterStruct, 0x833D8248: TapStruct,
    // 0x833D82A8: ChunkStruct
    /**
      \brief Empties the list, clearing the link of every node on it so that the nodes can be put
      on another list. The nodes themselves are not destroyed.
    */
    ~ListSingle()
    {
        // The tail's link is already NULL, so the walk stops at the tail without storing to it.
        T *node = mHead;
        while (node != NULL && node->next != NULL)
        {
            T *next = static_cast<T *>(node->next);
            node->next = NULL;
            node = next;
        }

        mHead = mTail = NULL;
        mNumNodes = 0;
    }

    void Push(T *node);

    void Append(T *node);

    T *Pop();

    // 0x833D8110: Device, 0x833D8228: FilterStruct, 0x833D8280: TapStruct, 0x833D82E0: ChunkStruct
    T *GetHead() const
    {
        return mHead;
    }

    // Not in the binary (inlined or unused): no body to verify.
    T *GetTail() const;

    // 0x833D8288: TapStruct
    unsigned int GetCount() const
    {
        return mNumNodes;
    }

    T *GetNode(unsigned int index);

    void InsertAfter(T *node, T *newnode);

    bool Remove(T *node, T *prev);

    // 0x833DA878: Device, 0x833DA888: AsyncOp, 0x833DA898: FilterStruct, 0x833DA8A8: TapStruct
    /**
      \brief Returns an iterator on the first node (an iterator on NULL when the list is empty).
    */
    ListSingleIterator<T> Begin()
    {
        return ListSingleIterator<T>(mHead);
    }
};

/// ListSingleIterator: a forward iterator over a ListSingle; it holds the current node, NULL past
/// the tail.
template <typename T>
class ListSingleIterator
{
    T *mNode;

public:
    // 0x833D8168: AsyncOp, 0x833D81A0: Device, 0x833D82E8: FilterStruct, 0x833D8320: TapStruct
    ListSingleIterator()
    : mNode(NULL)
    {
    }

    // 0x833D8358: AsyncOp, 0x833D8360: Device, 0x833D8368: FilterStruct, 0x833D8370: TapStruct
    ListSingleIterator(T *node)
    : mNode(node)
    {
    }

    // 0x833D8178: AsyncOp, 0x833D81B0: Device, 0x833D82F8: FilterStruct, 0x833D8330: TapStruct
    /**
      \brief Moves to the next node (stays on NULL at the end).
      \return The new current node.
    */
    T *operator++()
    {
        if (mNode != NULL)
            mNode = static_cast<T *>(mNode->next);
        return mNode;
    }

    // Not in the binary (inlined or unused): no body to verify.
    T *operator++(int);

    // Not in the binary (inlined or unused): no body to verify.
    bool operator!=(const ListSingleIterator<T> &);

    // 0x833D8198: AsyncOp, 0x833D81D0: Device, 0x833D8318: FilterStruct, 0x833D8350: TapStruct
    T *operator*() const
    {
        return mNode;
    }
};

/// ListNodeS: the link of a ListSingle element (the next node, NULL at the tail and off-list).
class ListNodeS
{
public:
    ListNodeS *next;

    // 0x833D5E38
    ListNodeS()
    : next(NULL)
    {
    }

    // 0x833D5E48
    ~ListNodeS()
    {
        next = NULL;
    }
};

} // namespace detail
} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_DETAIL_LIST_H
