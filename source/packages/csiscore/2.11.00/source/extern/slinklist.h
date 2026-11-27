// (c) Electronic Arts. All Rights Reserved.

/// \file
/// csiscore's intrusive doubly linked list: CListDNode links and the CListDStack built on them (the
/// Csis subscriber lists).
/// csiscore.lib shipped without debug info, so this file was rebuilt from the binary: the file name
/// comes from the Skate 2 PDB module file list of csis.cpp (csiscore 2.11.00, as here), the layouts
/// and method lists from its types. rwaudiocore has its own copy of these classes (rwaudiocore
/// source\9\cmn\slinklist.h, same mangled names and code).

#ifndef CSIS_EXTERN_SLINKLIST_H
#define CSIS_EXTERN_SLINKLIST_H

#if defined _MSC_VER
    #pragma once
#endif

/// Link of a doubly linked list (CListDStack); objects are kept in a list by embedding one.
class CListDNode
{
    CListDNode *pnext;
    CListDNode *pprev;

public:
    // 0x83124810
    void SetNext(CListDNode *pnode)
    {
        pnext = pnode;
    }

    // 0x83124818
    void SetPrev(CListDNode *pnode)
    {
        pprev = pnode;
    }

    // 0x83124820
    CListDNode *GetNext()
    {
        return pnext;
    }

    // 0x83124828
    CListDNode *GetPrev()
    {
        return pprev;
    }
};

/// Doubly linked stack of CListDNode: nodes are pushed at the head and can be removed from anywhere.
class CListDStack
{
    CListDNode *phead;

public:
    // 0x83124830
    CListDStack()
    {
        phead = 0;
    }

    // 0x83124840
    void Reset()
    {
        phead = 0;
    }

    // not in the binary (csiscore); rwaudiocore's copy is 0x83127F80
    bool IsEmpty()
    {
        return phead == 0;
    }

    // 0x83124850
    CListDNode *GetHead()
    {
        return phead;
    }

    /// Puts pnode at the head of the list.
    // 0x83124858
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
    // 0x83124880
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

#endif // CSIS_EXTERN_SLINKLIST_H
