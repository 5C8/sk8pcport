// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9's C-style doubly linked lists (SNDLINKLIST of SNDLINKNODE): init, push at the head or tail, pop, remove.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists slinklst.cpp; Skate 2 dropped the
/// code); the functions sit between slib.cpp's and sndi_cos.cpp's code, which fits the ALPHA order (UNPROVEN). Names
/// of parameters are reconstructions.

#include "slinklist.h"

/**
  \brief Empties a list (the nodes are not touched).
  \param pList  The list.
*/
// 0x8312C590
void SNDLINKI_init(SNDLINKLIST *pList)
{
    pList->phead = 0;
    pList->ptail = 0;
    pList->items = 0;
}

/**
  \brief Links a node in at the head of a list.
  \param pList  The list.
  \param pNode  The node (not in a list).
*/
// 0x8312C5A8
void SNDLINKI_push(SNDLINKLIST *pList, SNDLINKNODE *pNode)
{
    pNode->pnext = pList->phead;
    pNode->pprev = 0;
    if (pList->phead)
    {
        pList->phead->pprev = pNode;
        pList->phead = pNode;
    }
    else
    {
        pList->ptail = pNode;
        pList->phead = pNode;
    }
    pList->items++;
}

/**
  \brief Links a node in at the tail of a list.
  \param pList  The list.
  \param pNode  The node (not in a list).
*/
// 0x8312C5F8
void SNDLINKI_pushtail(SNDLINKLIST *pList, SNDLINKNODE *pNode)
{
    pNode->pnext = 0;
    pNode->pprev = pList->ptail;
    if (pList->ptail)
    {
        pList->ptail->pnext = pNode;
        pList->ptail = pNode;
    }
    else
    {
        pList->phead = pNode;
        pList->ptail = pNode;
    }
    pList->items++;
}

/**
  \brief Unlinks the head node of a list. The node's own links are left as they were.
  \param pList  The list.
  \return       The node, NULL when the list is empty.
*/
// 0x8312C648
void *SNDLINKI_pop(SNDLINKLIST *pList)
{
    SNDLINKNODE *pNode = pList->phead;
    if (pNode)
    {
        SNDLINKNODE *pNext = pNode->pnext;
        pList->phead = pNext;
        if (!pNext)
            pList->ptail = 0;
        else
            pNext->pprev = 0;
        pList->items--;
    }
    return pNode;
}

/**
  \brief Unlinks a node from a list. The node's own links are left as they were.
  \param pList  The list.
  \param pNode  The node, which must be in the list.
*/
// 0x8312C698
void SNDLINKI_remove(SNDLINKLIST *pList, SNDLINKNODE *pNode)
{
    if (pNode == pList->phead)
        pList->phead = pList->phead->pnext;
    if (pNode == pList->ptail)
        pList->ptail = pList->ptail->pprev;
    if (pNode->pprev)
        pNode->pprev->pnext = pNode->pnext;
    if (pNode->pnext)
        pNode->pnext->pprev = pNode->pprev;
    pList->items--;
}
