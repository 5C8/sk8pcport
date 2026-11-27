// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intrusive linked lists of SND9 (the Snd9 sound library inside rwaudiocore): singly and doubly linked nodes and
/// the stacks built on them.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (rwaudiocore 4.04.00), the layouts and method lists from its types. csiscore
/// has its own copy of the doubly linked classes (csiscore source\extern\slinklist.h, same mangled names).

#ifndef SLINKLIST_H
#define SLINKLIST_H

#if defined _MSC_VER
    #pragma once
#endif

/// Link of a singly linked list (CListStack); objects are kept in a list by embedding one.
class CListNode
{
    CListNode *pnext;

public:
    // 0x83127F18
    void SetNext(CListNode *pnode)
    {
        pnext = pnode;
    }

    // 0x83127F20
    CListNode *GetNext()
    {
        return pnext;
    }
};

/// Singly linked LIFO list of CListNode (Snd9 fxBusesLinkList).
class CListStack
{
    CListNode *phead;

public:
    // not in the binary
    CListStack()
    {
        phead = 0;
    }

    // 0x83127F28
    void Reset()
    {
        phead = 0;
    }

    // 0x83127F38
    bool IsEmpty()
    {
        return phead == 0;
    }

    // 0x83127F48
    CListNode *GetHead()
    {
        return phead;
    }

    /// Puts pnode on top of the stack.
    // 0x83127F50
    void Push(CListNode *pnode)
    {
        pnode->SetNext(phead);
        phead = pnode;
    }

    /// Takes the top node off the stack; 0 when the stack is empty.
    // 0x83127F60
    CListNode *Pop()
    {
        CListNode *pnode = phead;
        if (pnode)
            phead = pnode->GetNext();
        return pnode;
    }
};

/// Link of a doubly linked list (CListDStack); objects are kept in a list by embedding one.
class CListDNode
{
    CListDNode *pnext;
    CListDNode *pprev;

public:
    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124810
    void SetNext(CListDNode *pnode)
    {
        pnext = pnode;
    }

    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124818
    void SetPrev(CListDNode *pnode)
    {
        pprev = pnode;
    }

    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124820
    CListDNode *GetNext()
    {
        return pnext;
    }

    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124828
    CListDNode *GetPrev()
    {
        return pprev;
    }
};

/// Doubly linked stack of CListDNode: nodes are pushed at the head and can be removed from anywhere (the Snd9
/// format handler and variable timer lists).
class CListDStack
{
    CListDNode *phead;

public:
    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124830
    CListDStack()
    {
        phead = 0;
    }

    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124840
    void Reset()
    {
        phead = 0;
    }

    // 0x83127F80
    bool IsEmpty()
    {
        return phead == 0;
    }

    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124850
    CListDNode *GetHead()
    {
        return phead;
    }

    /// Puts pnode at the head of the list.
    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124858
    void Push(CListDNode *pnode)
    {
        pnode->SetNext(phead);
        pnode->SetPrev(0);
        if (phead)
            phead->SetPrev(pnode);
        phead = pnode;
    }

    CListDNode *Pop();

    /// Unlinks pnode, which must be in the list.
    // not emitted by rwaudiocore; csiscore (csis.obj) copy at 0x83124880
    void Remove(CListDNode *pnode)
    {
        if (pnode == phead)
            phead = phead->GetNext();
        if (pnode->GetPrev())
            pnode->GetPrev()->SetNext(pnode->GetNext());
        if (pnode->GetNext())
            pnode->GetNext()->SetPrev(pnode->GetPrev());
    }
};

/// Link of SND9's C-style doubly linked lists (SNDLINKLIST); embedded first in the listed record (e.g.
/// SNDSTREAMREQUEST). Layout of the Skate 2 PDB (8 bytes); its 4.04.00 header is not known (placed here by kind).
struct SNDLINKNODE
{
    SNDLINKNODE *pnext;
    SNDLINKNODE *pprev;
};

/// C-style doubly linked list of SNDLINKNODEs: head, tail and item count (Skate 2 PDB, 12 bytes).
struct SNDLINKLIST
{
    SNDLINKNODE *phead;
    SNDLINKNODE *ptail;
    int items;
};

// SNDLINKLIST functions (slinklst.cpp).
void SNDLINKI_init(SNDLINKLIST *pList);
void SNDLINKI_push(SNDLINKLIST *pList, SNDLINKNODE *pNode);
void SNDLINKI_pushtail(SNDLINKLIST *pList, SNDLINKNODE *pNode);
void *SNDLINKI_pop(SNDLINKLIST *pList);
void SNDLINKI_remove(SNDLINKLIST *pList, SNDLINKNODE *pNode);

#endif // SLINKLIST_H
