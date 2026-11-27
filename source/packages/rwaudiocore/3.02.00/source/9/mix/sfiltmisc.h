// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Common part of the SND9 mixer filters: the filter node every filter state starts with, and the chain functions
/// of sfilter.cpp.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfiltmisc.h); which declarations it held is UNPROVEN
/// (the Skate 2 PDB has no type source lines). Moved here from smixer.h (strip64).

#ifndef SFILTMISC_H
#define SFILTMISC_H

#if defined _MSC_VER
    #pragma once
#endif

/// One filter of a voice's filter chain (SFILTER_add keeps the chain sorted by priority): the filter function,
/// its restore (cleanup) function, the chain links, its priority (MIX_filterremove also finds a user filter by it)
/// and the requester. Every filter state starts with one. Layout of the Skate 2 PDB (28 bytes).
struct SFILTERNODE
{
    int (*filterfn)(void *, int, void *, void *, int);
    void (*restorefn)(void *);
    SFILTERNODE *pfnnext;
    SFILTERNODE *pfnnext2;
    SFILTERNODE *pfnprev1;
    SFILTERNODE *pfnprev2;
    unsigned short priority;
    unsigned char requester;
    unsigned char clean;
};

extern "C" {

/// Inserts a filter into a chain by priority (sfilter.cpp).
void SFILTER_add(SFILTERNODE **ppHead, SFILTERNODE *pNode);

/// Unlinks a filter from a chain (sfilter.cpp).
void SFILTER_remove(SFILTERNODE **ppHead, SFILTERNODE *pNode);

/// Calls a filter's restore function (sfilter.cpp).
int SFILTER_destroy(SFILTERNODE *pnode);

/// Restores a filter and, first, every input filter not restored yet (sfilter.cpp).
void SFILTER_cleanup(SFILTERNODE *pnode);

/// Feeds output node1output (1 or 2) of pnode1 into input node2input (1 or 2) of pnode2 (sfilter.cpp).
int SFILTER_connect(SFILTERNODE *pnode1, SFILTERNODE *pnode2, int node1output, int node2input);

/// Undoes SFILTER_connect (sfilter.cpp).
int SFILTER_disconnect(SFILTERNODE *pnode1, SFILTERNODE *pnode2, int node1output, int node2input);

} // extern "C"

#endif // SFILTMISC_H
