// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock LSP lookup for Windows (PC twin of xenon/dirtylspxenon.c). Xbox LIVE title servers (LSP) do not exist on
/// PC: the module can be created, and every query fails at once, so dirtynetwin.c's name lookup falls back to its
/// remap table / DNS path or reports the name as unresolved.

#include "dirtymem.h"
#include "dirtynet.h"
#include "core/source/dirtysock/xbox/dirtylsp.h"
#include "platform/platform.h"

#include <string.h>

#define DIRTYLSP_MEMID      ('dlsp')

/// LSP lookup module state: only the memory group.
struct DirtyLSPRefT
{
    int iMemGroup;
};

DirtyLSPRefT *DirtyLSPCreate(void)
{
    DirtyLSPRefT *pDirtyLSP;
    int iMemGroup = DirtyMemGroupQuery();

    if ((pDirtyLSP = (DirtyLSPRefT *)DirtyMemAlloc(sizeof(*pDirtyLSP), DIRTYLSP_MEMID, iMemGroup)) == NULL)
    {
        return(NULL);
    }
    memset(pDirtyLSP, 0, sizeof(*pDirtyLSP));
    pDirtyLSP->iMemGroup = iMemGroup;
    return(pDirtyLSP);
}

void DirtyLSPDestroy(DirtyLSPRefT *pDirtyLSP)
{
    if (pDirtyLSP != NULL)
    {
        DirtyMemFree(pDirtyLSP, DIRTYLSP_MEMID, pDirtyLSP->iMemGroup);
    }
}

/**
  \brief Start an LSP query: there are no title servers on PC.
  \return  -1 (the enumerator could not be created, as on a console without LIVE).
*/
int DirtyLSPQueryStart(DirtyLSPRefT *pDirtyLSP, HostentT *pHost)
{
    NetPrintfCode("dirtylsppc: no LSP on PC, query for '%s' fails\n", pHost->name);
    return(-1);
}

void DirtyLSPQueryFree(DirtyLSPRefT *pDirtyLSP, HostentT *pHost)
{
}

int DirtyLSPQueryDone(DirtyLSPRefT *pDirtyLSP, HostentT *pHost)
{
    pHost->done = -1;
    return(-1);
}
