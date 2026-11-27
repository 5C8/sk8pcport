// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock LSP lookup (C linkage, Xbox): SocketLookup resolves a name to an Xbox Live title
/// server (LSP) address by enumerating the title servers (XTitleServerCreateEnumerator) and
/// converting one with XNetServerToInAddr; recent queries are cached. Implemented in dirtylspxenon.c.

#ifndef CORE_SOURCE_DIRTYSOCK_XBOX_DIRTYLSP_H
#define CORE_SOURCE_DIRTYSOCK_XBOX_DIRTYLSP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dirtynet.h"

/// Opaque LSP lookup module state (private to dirtylspxenon.c).
typedef struct DirtyLSPRefT DirtyLSPRefT;

#ifdef __cplusplus
extern "C" {
#endif

DirtyLSPRefT *DirtyLSPCreate(void);

void DirtyLSPDestroy(DirtyLSPRefT *pDirtyLSP);

int DirtyLSPQueryStart(DirtyLSPRefT *pDirtyLSP, HostentT *pHost);

void DirtyLSPQueryFree(DirtyLSPRefT *pDirtyLSP, HostentT *pHost);

int DirtyLSPQueryDone(DirtyLSPRefT *pDirtyLSP, HostentT *pHost);

#ifdef __cplusplus
}
#endif

#endif // CORE_SOURCE_DIRTYSOCK_XBOX_DIRTYLSP_H
