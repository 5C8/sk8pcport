// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock core API (C linkage): library start/stop, tick, critical sections and the socket calls
/// (open, bind, connect, send/receive, lookup).

#ifndef DIRTYDEFS_H
#define DIRTYDEFS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>
#include <winsockx.h>

/// Host name lookup record (defined in dirtynet.h).
typedef struct HostentT HostentT;
/// Critical section (40 bytes of platform data, initialized by NetCritInit).
typedef struct NetCritT
{
    int data[10];
} NetCritT;
/// Opaque socket handle (private to the platform dirtynet implementation).
typedef struct SocketT SocketT;

#ifdef __cplusplus
extern "C" {
#endif

void NetLibCreate(int iThreadPrio);

void NetLibDestroy(void);

void NetPrintfHook(int (*pPrintfDebugHook)(void *, const char *), void *pParm);

unsigned int NetTick(void);

void NetCritInit(NetCritT *pCrit, const char *pCritName);

void NetCritKill(NetCritT *pCrit);

int NetCritTry(NetCritT *pCrit);

void NetCritEnter(NetCritT *pCrit);

void NetCritLeave(NetCritT *pCrit);

SocketT *SocketOpen(int af, int type, int proto);

int SocketClose(SocketT *sock);

int SocketBind(SocketT *sock, const struct sockaddr *name, int namelen);

int SocketConnect(SocketT *sock, struct sockaddr *name, int namelen);

int SocketListen(SocketT *sock, int backlog);

SocketT *SocketAccept(SocketT *sock, struct sockaddr *addr, int *addrlen);

int SocketSendto(SocketT *pSocket, const char *buf, int len, int flags, const struct sockaddr *to, int tolen);

int SocketRecvfrom(SocketT *pSock, char *pBuf, int iLen, int iFlags, struct sockaddr *pFrom, int *pFromLen);

int SocketInfo(SocketT *pSocket, int iInfo, int iData, void *pBuf, int iLen);

int SocketCallback(SocketT *sock, int mask, int idle, void *ref, int (*proc)(SocketT *, int, void *));

int SocketControl(SocketT *pSocket, int iOption, int iData1, void *pData2, void *pData3);

HostentT *SocketLookup(const char *text, int timeout);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // DIRTYDEFS_H
