// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's filter chains: inserting and removing a voice's filters by priority, and the graph functions of
/// the software effects (sfxrevc.cpp), which connect filters with two inputs and two outputs and restore them.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// SFILTER_add and SFILTER_remove are in the Skate 2 sfilter.cpp (parameter names of the Skate 2 PDB); destroy,
/// cleanup, connect and disconnect follow them before sfir.cpp's code (placement UNPROVEN). Names of locals are
/// reconstructions.

#include "sfiltmisc.h"

/**
  \brief Inserts a filter into a chain, before the first filter whose priority is not lower.
  \param pphead  The chain's head.
  \param pnew    The filter.
*/
// 0x8313A9C0
extern "C" void SFILTER_add(SFILTERNODE **pphead, SFILTERNODE *pnew)
{
    SFILTERNODE *pprev = 0;
    SFILTERNODE *pnode = *pphead;
    while (pnode && pnode->priority < pnew->priority)
    {
        pprev = pnode;
        pnode = pnode->pfnnext;
    }

    pnew->pfnnext = pnode;
    if (pnode)
    {
        pnode->pfnprev1 = pnew;
    }
    if (!pprev)
    {
        *pphead = pnew;
    }
    else
    {
        pprev->pfnnext = pnew;
        pnew->pfnprev1 = pprev;
    }
}

/**
  \brief Unlinks a filter from a chain (nothing happens when it is not in the chain).
  \param pphead  The chain's head.
  \param pcur    The filter.
*/
// 0x8313AA20
extern "C" void SFILTER_remove(SFILTERNODE **pphead, SFILTERNODE *pcur)
{
    SFILTERNODE *pnode = *pphead;
    if (pcur == pnode)
    {
        *pphead = pnode->pfnnext;
        return;
    }

    while (pnode->pfnnext && pnode->pfnnext != pcur)
    {
        pnode = pnode->pfnnext;
    }
    if (pnode->pfnnext && pnode->pfnnext == pcur)
    {
        if (pnode->pfnnext->pfnnext)
        {
            pnode->pfnnext->pfnnext->pfnprev1 = pnode;
        }
        pnode->pfnnext = pnode->pfnnext->pfnnext;
    }
}

/**
  \brief Calls a filter's restore function, if it has one.
  \param pnode  The filter.
  \return       0.
*/
// 0x8313AA98
extern "C" int SFILTER_destroy(SFILTERNODE *pnode)
{
    if (pnode->restorefn)
    {
        pnode->restorefn(pnode);
    }
    return 0;
}

/**
  \brief Restores a filter graph from its output: each input not restored yet first, then the filter itself, which
         is then marked clean (a filter feeding two others is restored once).
  \param pnode  The filter.
*/
// 0x8313AAD0
extern "C" void SFILTER_cleanup(SFILTERNODE *pnode)
{
    if (pnode->pfnnext && !pnode->pfnnext->clean)
    {
        SFILTER_cleanup(pnode->pfnnext);
    }
    if (pnode->pfnnext2 && !pnode->pfnnext2->clean)
    {
        SFILTER_cleanup(pnode->pfnnext2);
    }
    if (pnode->restorefn)
    {
        pnode->restorefn(pnode);
    }
    pnode->clean = 1;
}

/**
  \brief Feeds an output of one filter into an input of another: pnode2 pulls its frames from pnode1 and passes the
         output number as its requester.
  \param pnode1       The filter whose output is used.
  \param pnode2       The filter whose input is fed.
  \param node1output  Output of pnode1 (1 or 2).
  \param node2input   Input of pnode2 (1 or 2).
  \return             0, or -1 when the numbers are not 1 or 2 or the input is already fed.
*/
// 0x8313AB50
extern "C" int SFILTER_connect(SFILTERNODE *pnode1, SFILTERNODE *pnode2, int node1output, int node2input)
{
    if (node1output == 1)
    {
        if (node2input == 1)
        {
            if (!pnode2->pfnnext)
            {
                pnode1->pfnprev1 = pnode2;
                pnode2->pfnnext = pnode1;
                pnode2->requester = 1;
                return 0;
            }
        }
        else if (node2input == 2)
        {
            if (!pnode2->pfnnext2)
            {
                pnode1->pfnprev1 = pnode2;
                pnode2->pfnnext2 = pnode1;
                pnode2->requester = 1;
                return 0;
            }
        }
    }
    else if (node1output == 2)
    {
        if (node2input == 1)
        {
            if (!pnode2->pfnnext)
            {
                pnode1->pfnprev2 = pnode2;
                pnode2->pfnnext = pnode1;
                pnode2->requester = 2;
                return 0;
            }
        }
        else if (node2input == 2)
        {
            if (!pnode2->pfnnext2)
            {
                pnode1->pfnprev2 = pnode2;
                pnode2->pfnnext2 = pnode1;
                pnode2->requester = 2;
                return 0;
            }
        }
    }
    return -1;
}

/**
  \brief Undoes SFILTER_connect.
  \param pnode1       The filter whose output was used.
  \param pnode2       The filter whose input was fed.
  \param node1output  Output of pnode1 (1 or 2).
  \param node2input   Input of pnode2 (1 or 2).
  \return             0, or -1 when the two were not connected that way.
*/
// 0x8313AC20
extern "C" int SFILTER_disconnect(SFILTERNODE *pnode1, SFILTERNODE *pnode2, int node1output, int node2input)
{
    if (node1output == 1)
    {
        if (node2input == 1)
        {
            if (pnode1->pfnprev1 == pnode2 && pnode2->pfnnext == pnode1)
            {
                pnode1->pfnprev1 = 0;
                pnode2->pfnnext = 0;
                return 0;
            }
        }
        else if (node2input == 2)
        {
            if (pnode1->pfnprev1 == pnode2 && pnode2->pfnnext2 == pnode1)
            {
                pnode1->pfnprev1 = 0;
                pnode2->pfnnext2 = 0;
                return 0;
            }
        }
    }
    else if (node1output == 2)
    {
        if (node2input == 1)
        {
            if (pnode1->pfnprev2 == pnode2 && pnode2->pfnnext == pnode1)
            {
                pnode1->pfnprev2 = 0;
                pnode2->pfnnext = 0;
                return 0;
            }
        }
        else if (node2input == 2)
        {
            if (pnode1->pfnprev2 == pnode2 && pnode2->pfnnext2 == pnode1)
            {
                pnode1->pfnprev2 = 0;
                pnode2->pfnnext2 = 0;
                return 0;
            }
        }
    }
    return -1;
}
