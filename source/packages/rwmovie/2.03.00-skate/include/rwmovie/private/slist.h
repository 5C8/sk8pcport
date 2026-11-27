// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::SNode and rw::SList: the node and the singly linked list implementation of IList.
/// The rwmovie library shipped without debug info: the inline bodies were rebuilt from the binary (Skate It has
/// them in this header, SNode from line 32, the SList accessors on lines 112-205).

#ifndef RWMOVIE_PRIVATE_SLIST_H
#define RWMOVIE_PRIVATE_SLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "ilist.h"

namespace rw {

class ISorter;

/// A node of a singly linked list: the element is stored right after the node object (GetDataPtr, SetData and
/// GetData are in snode.cpp).
class SNode : public IListNode
{
    IListNode *mNext;

public:
    // 0x839D7BD0 (out-of-line copy in slist.obj)
    SNode()
    {
        mNext = NULL;
    }

    // 0x839D7BE8 (out-of-line copy in slist.obj)
    virtual ~SNode()
    {
        mNext = NULL;
    }

    virtual void *GetDataPtr() const;

    virtual int SetData(const void *, const unsigned int, ICloner *);

    virtual int GetData(void *, const unsigned int, ICloner *) const;

    // 0x839D7C00 (out-of-line copy in slist.obj)
    virtual IListNode *GetNext() const
    {
        return mNext;
    }

    // 0x839D7C08 (out-of-line copy in slist.obj)
    virtual void SetNext(IListNode *next)
    {
        mNext = next;
    }
};

/// Singly linked list of fixed-size elements (IList over SNode nodes): head and tail node, length, the allocator
/// the nodes come from, and the element size and alignment.
class SList : public IList
{
protected:
    SNode *mHead;
    SNode *mTail;
    unsigned int mLength;
    EA::Allocator::ICoreAllocator *mAllocator;
    unsigned int mElementSize;
    unsigned int mUserAlignment;

public:
    SList(EA::Allocator::ICoreAllocator *, unsigned int, unsigned int);

    SList();

    virtual ~SList();

    // 0x839D5D60 (out-of-line copies of these accessors in slist.obj, 0x839D5D60..0x839D5DC0)
    virtual void SetAllocator(EA::Allocator::ICoreAllocator *allocator)
    {
        mAllocator = allocator;
    }

    virtual EA::Allocator::ICoreAllocator *GetAllocator() const
    {
        return mAllocator;
    }

    virtual void SetElementSize(unsigned int elementSize)
    {
        mElementSize = elementSize;
    }

    virtual unsigned int GetElementSize() const
    {
        return mElementSize;
    }

    virtual void SetElementAlignment(unsigned int alignment)
    {
        mUserAlignment = alignment;
    }

    virtual unsigned int GetElementAlignment() const
    {
        return mUserAlignment;
    }

    /// The list allocates every node on its own: the hint is ignored.
    virtual void SetAllocHint(unsigned int)
    {
    }

    virtual unsigned int GetAllocHint() const
    {
        return 1;
    }

    /// Nothing to lock: the nodes are allocated one by one.
    virtual void LockMemory(unsigned int)
    {
    }

    virtual void UnlockMemory()
    {
    }

    virtual IListNode *GetHead() const
    {
        return mHead;
    }

    virtual IListNode *GetTail() const
    {
        return mTail;
    }

    virtual IListNode *GetNode(const unsigned int) const;

    virtual IListNode *FindNode(const void *, IComparator *) const;

    IListNode *GetPrev(const IListNode *) const;

    virtual bool IsMember(IListNode *) const;

    virtual unsigned int GetLength() const
    {
        return mLength;
    }

    virtual int Append(const void *, ICloner *);

    virtual int Append(const IList *, ICloner *);

    virtual int Prepend(const void *, ICloner *);

    virtual int Prepend(const IList *, ICloner *);

    virtual int InsertBefore(const void *, IListNode *, ICloner *);

    virtual int InsertBefore(const IList *, IListNode *, ICloner *);

    virtual int InsertAfter(const void *, IListNode *, ICloner *);

    virtual int InsertAfter(const IList *, IListNode *, ICloner *);

    virtual int InsertAt(const void *, const unsigned int, ICloner *);

    virtual int InsertAt(const IList *, const unsigned int, ICloner *);

    virtual int InsertSorted(const void *, IComparator *, ICloner *);

    virtual int Merge(const IList *, IComparator *, ICloner *);

    virtual int Remove(IListNode *, IDestructor *);

    virtual int Remove(void *, IComparator *, IDestructor *);

    virtual void Clear(IDestructor *);

    virtual int Reverse();

    virtual int Sort(ISorter *, IComparator *);

    virtual int Permute(const unsigned int *const);

protected:
    SNode *LoadNewNode(const void *, ICloner *);
};

} // namespace rw

#endif // RWMOVIE_PRIVATE_SLIST_H
