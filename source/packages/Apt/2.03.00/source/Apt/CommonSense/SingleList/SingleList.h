// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CommonSense::SingleList: a minimal singly linked list whose nodes come from a policy's allocator.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (instances for
/// AptFile * and AptSharedPtr<AptLinkerThingy> with AptSingleListPolicy), the Skate 2 PDB (Apt 2.07.01,
/// CommonSense/SingleList/SingleList.h), Skate It (Apt 2.06.01) and the Apt 3.02.02 SingleList.h.
/// Only the members the binary has are written (no ConstIterator, Reverse, Swap, InsertAfter).

#ifndef INCLUDED_commonsense_singlelist_singlelist_H
#define INCLUDED_commonsense_singlelist_singlelist_H

#include <stddef.h>

namespace CommonSense {
    namespace SingleList {

/**
  \brief Singly linked list of T. Policy::Allocator provides the node memory:
  `static void *Alloc(size_t)` and `static void Free(void *, size_t)`.
*/
template <class T, class Policy>
class SingleList
{
    /// One list node: the element and the link to the next node.
    struct Node
    {
        typedef typename Policy::Allocator Allocator;

        // 0x839F23F8: SingleList<AptFile *, AptSingleListPolicy>
        // 0x83A14DF8: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        Node(const T &x, Node *y = 0) : mData(x), mNext(y) {}
        T mData;
        Node *mNext;

        // 0x83A07770: SingleList<AptFile *, AptSingleListPolicy>
        // 0x83A077E8: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        void *operator new(size_t s) { return Allocator::Alloc(s); }
        // 0x83A07780: SingleList<AptFile *, AptSingleListPolicy>
        // 0x83A077F8: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        void operator delete(void *p, size_t s) { Allocator::Free(p, s); }
    };

    Node *mHead;
public:

    /// Forward iterator over the nodes.
    class Iterator
    {
        Node *mRep;

    public:
        friend class SingleList;

        // 0x839F2350: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F2240: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        Iterator(Node *x = 0) : mRep(x) {}
        // 0x839F20F8: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F1B38: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        Iterator(const Iterator &x) : mRep(x.mRep) {}
        // 0x839F2108: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F1B48: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        Iterator &operator=(const Iterator &x)
        {
            mRep = x.mRep;
            return *this;
        }
        // 0x839F2118: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F1B58: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        Iterator &operator++()
        {
            mRep = mRep->mNext;
            return *this;
        }
        // 0x839F1B68: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        Iterator operator++(int)
        {
            Iterator tmp(*this);
            mRep = mRep->mNext;
            return tmp;
        }
        // 0x839F2128: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F1B80: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        T &operator*() const { return mRep->mData; }

        // 0x839F2130: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F1B88: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        bool operator==(const Iterator &x) const
        {
            return mRep == x.mRep;
        }

        // 0x839F2148: SingleList<AptFile *, AptSingleListPolicy>
        // 0x839F1BA0: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
        bool operator!=(const Iterator &x) const
        {
            return mRep != x.mRep;
        }
    };

    // 0x839F1AF0: SingleList<AptFile *, AptSingleListPolicy>
    // 0x839F1B10: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    SingleList() : mHead(0) {}

    // 0x83A14D60: SingleList<AptFile *, AptSingleListPolicy>
    // 0x83A23E68: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    ~SingleList() { Clear(); }
    // 0x83A10340: SingleList<AptFile *, AptSingleListPolicy>
    // 0x83A20A70: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    void Clear() { while (!Empty()) PopFront(); }

    // 0x83A0FEB8: SingleList<AptFile *, AptSingleListPolicy>
    // 0x83A1D090: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    void PushFront(const T &x)
    {
        Node *tmp = new Node(x);
        tmp->mNext = mHead;
        mHead = tmp;
    }

    // 0x83A0FF38: SingleList<AptFile *, AptSingleListPolicy>
    // 0x83A1D1C0: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    void PopFront()
    {
        if (mHead)
        {
            Node *newhead = mHead->mNext;
            delete mHead;
            mHead = newhead;
        }
    }

    // 0x839F1B00: SingleList<AptFile *, AptSingleListPolicy>
    // 0x839F1B20: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    bool Empty() { return mHead == 0; }

    // 0x839FC2A8: SingleList<AptFile *, AptSingleListPolicy>
    // 0x839FC2C8: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    Iterator Begin() { return Iterator(mHead); }
    // 0x839FC2B8: SingleList<AptFile *, AptSingleListPolicy>
    // 0x839FC2D8: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    Iterator End() { return Iterator(); }

    // 0x83A0FF88: SingleList<AptFile *, AptSingleListPolicy>
    void EraseAfter(Iterator &x)
    {
        Node *tmp = x.mRep->mNext;
        if (x.mRep->mNext) x.mRep->mNext = x.mRep->mNext->mNext;
        delete tmp;
    }

    // Expensive: prefer EraseAfter
    // 0x83A10020: SingleList<AptFile *, AptSingleListPolicy>
    // 0x83A208A8: SingleList<AptSharedPtr<AptLinkerThingy>, AptSingleListPolicy>
    void Erase(Iterator &x)
    {
        if (x.mRep == mHead)
        {
            PopFront();
        }
        else
        {
            // Find the node before x and unlink the one after it. This version does not check that x
            // is in the list (the binary reads the predecessor's link without a NULL test; Apt 3.02.02
            // added one).
            Node *tmp = mHead;
            while (tmp && tmp->mNext != x.mRep)
            {
                tmp = tmp->mNext;
            }
            Iterator prev(tmp);
            EraseAfter(prev);
        }
    }
};

    }
}

#endif
