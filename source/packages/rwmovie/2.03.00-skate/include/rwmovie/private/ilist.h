// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::IListNode and rw::IList: the node and list interfaces of the rwmovie private containers.
/// The rwmovie library shipped without debug info: the inline bodies were rebuilt from the binary (Skate It
/// puts ~IListNode on ilist.h:61 and ~IList on ilist.h:216).

#ifndef RWMOVIE_PRIVATE_ILIST_H
#define RWMOVIE_PRIVATE_ILIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rwmovie/private/struct.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {

class ISorter;

/// A node of a list: holds one element (copied in and out through an ICloner) and links to the next node.
class IListNode
{
public:
    virtual void *GetDataPtr() const = 0;

    virtual int SetData(const void *, const unsigned int, ICloner *) = 0;

    virtual int GetData(void *, const unsigned int, ICloner *) const = 0;

    virtual IListNode *GetNext() const = 0;

    virtual void SetNext(IListNode *) = 0;

    // 0x839D5C60 (out-of-line copy in slist.obj)
    virtual ~IListNode()
    {
    }
};

/// Interface of a list of fixed-size elements (element size and alignment, allocator, node access, insertion of an element
/// or a whole list at the ends or at a node or index, sorted insertion, merge, remove, reverse, sort and permute).
class IList
{
public:
    virtual void SetAllocator(EA::Allocator::ICoreAllocator *) = 0;

    virtual EA::Allocator::ICoreAllocator *GetAllocator() const = 0;

    virtual void SetElementSize(unsigned int) = 0;

    virtual unsigned int GetElementSize() const = 0;

    virtual void SetElementAlignment(unsigned int) = 0;

    virtual unsigned int GetElementAlignment() const = 0;

    virtual void SetAllocHint(unsigned int) = 0;

    virtual unsigned int GetAllocHint() const = 0;

    virtual void LockMemory(unsigned int) = 0;

    virtual void UnlockMemory() = 0;

    virtual IListNode *GetHead() const = 0;

    virtual IListNode *GetTail() const = 0;

    virtual IListNode *GetNode(const unsigned int) const = 0;

    virtual IListNode *FindNode(const void *, IComparator *) const = 0;

    virtual bool IsMember(IListNode *) const = 0;

    virtual unsigned int GetLength() const = 0;

    virtual int Append(const void *, ICloner *) = 0;

    virtual int Append(const IList *, ICloner *) = 0;

    virtual int Prepend(const void *, ICloner *) = 0;

    virtual int Prepend(const IList *, ICloner *) = 0;

    virtual int InsertBefore(const void *, IListNode *, ICloner *) = 0;

    virtual int InsertBefore(const IList *, IListNode *, ICloner *) = 0;

    virtual int InsertAfter(const void *, IListNode *, ICloner *) = 0;

    virtual int InsertAfter(const IList *, IListNode *, ICloner *) = 0;

    virtual int InsertAt(const void *, const unsigned int, ICloner *) = 0;

    virtual int InsertAt(const IList *, const unsigned int, ICloner *) = 0;

    virtual int InsertSorted(const void *, IComparator *, ICloner *) = 0;

    virtual int Merge(const IList *, IComparator *, ICloner *) = 0;

    virtual int Remove(IListNode *, IDestructor *) = 0;

    virtual int Remove(void *, IComparator *, IDestructor *) = 0;

    virtual void Clear(IDestructor *) = 0;

    virtual int Reverse() = 0;

    virtual int Sort(ISorter *, IComparator *) = 0;

    virtual int Permute(const unsigned int *const) = 0;

    // 0x839D5CB8 (out-of-line copy in slist.obj)
    virtual ~IList()
    {
    }
};

} // namespace rw

#endif // RWMOVIE_PRIVATE_ILIST_H
