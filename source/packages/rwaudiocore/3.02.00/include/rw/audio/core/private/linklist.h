// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intrusive linked lists of rwaudiocore: singly and doubly linked nodes and the stacks and queues built on them.

#ifndef RW_AUDIO_CORE_PRIVATE_LINKLIST_H
#define RW_AUDIO_CORE_PRIVATE_LINKLIST_H

#if defined _MSC_VER
    #pragma once
#endif

/// The object a list node is embedded in: pObject (a node, may be NULL) moved back by the offset of member in TClass.
/// As EAAudioCore's EAAUDIOCORE_GETOBJECTFROMMEMBER (linklist.h); the RWAUDIOCORE_ name is a reconstruction. Its
/// null test shows in the binary (Collection::GetNodes).
#define RWAUDIOCORE_GETOBJECTFROMMEMBER(pObject, TClass, member)                                                \
    (reinterpret_cast<TClass *>(pObject ? reinterpret_cast<unsigned int>(pObject) -                              \
                                              (reinterpret_cast<unsigned int>(&(reinterpret_cast<TClass *>(pObject))->member) - \
                                               reinterpret_cast<unsigned int>(pObject))                         \
                                        : 0))

namespace rw {
namespace audio {
namespace core {

/// Link of a doubly linked list (ListDQueue, ListDStack); objects are kept in a list by embedding one.
class ListDNode
{
    ListDNode *pnext;
    ListDNode *pprev;

public:
    // 0x83127780
    void SetNext(ListDNode *pnode)
    {
        pnext = pnode;
    }

    // 0x83127788
    void SetPrev(ListDNode *pnode)
    {
        pprev = pnode;
    }

    // 0x83127790
    ListDNode *GetNext()
    {
        return pnext;
    }

    // 0x83127798
    ListDNode *GetPrev()
    {
        return pprev;
    }
};

/// Queue of doubly linked nodes (head, tail and entry count).
class ListDQueue
{
    ListDNode *phead;
    ListDNode *ptail;
    int entries;

public:
    // 0x83127958
    ListDQueue()
    {
        phead = 0;
        ptail = 0;
        entries = 0;
    }

    // 0x83127970
    void Reset()
    {
        phead = 0;
        ptail = 0;
        entries = 0;
    }

    // not in the binary
    bool IsEmpty()
    {
        return phead ? false : true;
    }

    // not in the binary
    ListDNode *GetHead()
    {
        return phead;
    }

    // not in the binary
    ListDNode *GetTail()
    {
        return ptail;
    }

    // not in the binary
    int GetEntries()
    {
        return entries;
    }

    // not in the binary
    void Push(ListDNode *pnode)
    {
        pnode->SetNext(phead);
        pnode->SetPrev(0);
        if (phead)
            phead->SetPrev(pnode);
        if (!ptail)
            ptail = pnode;
        phead = pnode;
        entries++;
    }

    // 0x83127988
    void PushTail(ListDNode *pnode)
    {
        pnode->SetNext(0);
        pnode->SetPrev(ptail);
        if (!phead)
            phead = pnode;
        else
            ptail->SetNext(pnode);
        ptail = pnode;
        entries++;
    }

    // 0x831279D8
    ListDNode *Pop()
    {
        ListDNode *pnode = phead;
        if (phead)
        {
            phead = phead->GetNext();
            if (!phead)
                ptail = 0;
            else
                phead->SetPrev(0);
            entries--;
        }
        return pnode;
    }
};

/// Stack of doubly linked nodes, from which any node can be removed.
class ListDStack
{
    ListDNode *phead;

public:
    // 0x831277A0
    ListDStack()
    {
        phead = 0;
    }

    // 0x831277B0
    void Reset()
    {
        phead = 0;
    }

    // 0x831277C0
    bool IsEmpty()
    {
        return phead ? false : true;
    }

    // 0x831277D0
    ListDNode *GetHead()
    {
        return phead;
    }

    // 0x831277D8
    void Push(ListDNode *pnode)
    {
        pnode->SetNext(phead);
        pnode->SetPrev(0);
        if (phead)
            phead->SetPrev(pnode);
        phead = pnode;
    }

    // 0x83127800
    ListDNode *Pop()
    {
        ListDNode *pnode = phead;
        if (phead)
        {
            phead = phead->GetNext();
            if (phead)
                phead->SetPrev(0);
        }
        return pnode;
    }

    /// Unlinks pnode, which may be anywhere in the stack.
    // 0x83127830
    void Remove(ListDNode *pnode)
    {
        if (pnode == phead)
            phead = phead->GetNext();
        if (pnode->GetPrev())
        {
            ListDNode *pprevnode = pnode->GetPrev();
            pprevnode->SetNext(pnode->GetNext());
        }
        if (pnode->GetNext())
        {
            ListDNode *pnextnode = pnode->GetNext();
            pnextnode->SetPrev(pnode->GetPrev());
        }
    }
};

/// Link of a singly linked list (ListQueue, ListStack).
class ListNode
{
    ListNode *pnext;

public:
    // 0x83127770
    void SetNext(ListNode *pnode)
    {
        pnext = pnode;
    }

    // 0x83127778
    ListNode *GetNext()
    {
        return pnext;
    }
};

/// Queue of singly linked nodes (head, tail and entry count).
class ListQueue
{
    ListNode *phead;
    ListNode *ptail;
    int entries;

public:
    // 0x83127870
    ListQueue()
    {
        phead = 0;
        ptail = 0;
        entries = 0;
    }

    // 0x83127888
    void Reset()
    {
        phead = 0;
        ptail = 0;
        entries = 0;
    }

    // not in the binary
    bool IsEmpty()
    {
        return phead ? false : true;
    }

    // 0x831278A0
    ListNode *GetHead()
    {
        return phead;
    }

    // not in the binary
    ListNode *GetTail()
    {
        return ptail;
    }

    // not in the binary
    int GetEntries()
    {
        return entries;
    }

    // 0x831278A8
    void Push(ListNode *pnode)
    {
        pnode->SetNext(phead);
        if (!ptail)
            ptail = pnode;
        phead = pnode;
        entries++;
    }

    // 0x831278D8
    void PushTail(ListNode *pnode)
    {
        pnode->SetNext(0);
        if (!phead)
            phead = pnode;
        else
            ptail->SetNext(pnode);
        ptail = pnode;
        entries++;
    }

    // 0x83127920
    ListNode *Pop()
    {
        ListNode *pnode = phead;
        if (phead)
        {
            phead = phead->GetNext();
            if (!phead)
                ptail = 0;
            entries--;
        }
        return pnode;
    }
};

/// Stack of singly linked nodes.
class ListStack
{
    ListNode *phead;

public:
    // not in the binary
    ListStack()
    {
        phead = 0;
    }

    // not in the binary
    void Reset()
    {
        phead = 0;
    }

    // not in the binary
    bool IsEmpty()
    {
        return phead ? false : true;
    }

    // not in the binary
    ListNode *GetHead()
    {
        return phead;
    }

    // not in the binary
    void Push(ListNode *pnode)
    {
        pnode->SetNext(phead);
        phead = pnode;
    }

    // not in the binary
    ListNode *Pop()
    {
        ListNode *pnode = phead;
        if (phead)
            phead = phead->GetNext();
        return pnode;
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_LINKLIST_H
