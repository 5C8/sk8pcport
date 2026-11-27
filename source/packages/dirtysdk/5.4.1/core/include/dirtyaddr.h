// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock DirtyAddr (C linkage): the platform-neutral machine address text (on Xbox 360 '$' and the
/// 16 hex digits of the 64-bit XUID) and its conversion to and from the host address.

#ifndef DIRTYADDR_H
#define DIRTYADDR_H

#if defined _MSC_VER
    #pragma once
#endif

/// Machine address as text, passed between peers (64 bytes).
typedef struct DirtyAddrT
{
    char strMachineAddr[64];
} DirtyAddrT;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int DirtyAddrToHostAddr(void *pOutput, int iBufLen, const DirtyAddrT *pAddr);

unsigned int DirtyAddrFromHostAddr(DirtyAddrT *pAddr, const void *pInput);

unsigned int DirtyAddrGetLocalAddr(DirtyAddrT *pAddr);

#ifdef __cplusplus
}
#endif

#endif // DIRTYADDR_H
