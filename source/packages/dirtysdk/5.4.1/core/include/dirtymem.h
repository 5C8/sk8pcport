// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock memory groups (C linkage): the group stack and the debug alloc/free log, plus the
/// socket module create/destroy/local address entry points.

#ifndef DIRTYMEM_H
#define DIRTYMEM_H

#if defined _MSC_VER
    #pragma once
#endif

#ifdef __cplusplus
extern "C" {
#endif

void SocketCreate(int iThreadPrio);

void SocketDestroy(unsigned int uFlags);

unsigned int SocketGetLocalAddr(void);

void DirtyMemGroupEnter(int iGroup);

void DirtyMemGroupLeave(void);

int DirtyMemGroupQuery(void);

// allocate memory -- implemented by the application (PlasmaSDK alloc.cpp)
void *DirtyMemAlloc(int iSize, int iMemModule, int iMemGroup);

// free memory -- implemented by the application (PlasmaSDK alloc.cpp)
void DirtyMemFree(void *pMem, int iMemModule, int iMemGroup);

void DirtyMemDebugAlloc(void *pMem, int iSize, int iMemModule, int iMemGroup);

void DirtyMemDebugFree(void *pMem, int iSize, int iMemModule, int iMemGroup);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // DIRTYMEM_H
