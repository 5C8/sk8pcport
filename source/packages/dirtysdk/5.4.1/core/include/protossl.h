// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoSSL (C linkage): EA's own SSL implementation, a socket-like interface for secure
/// (or plain) connections: create, connect or listen/accept, send, receive and status.

#ifndef PROTOSSL_H
#define PROTOSSL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>
#include <winsockx.h>

/// SSL connection state (opaque; defined in protossl.c).
typedef struct ProtoSSLRefT ProtoSSLRefT;

#ifdef __cplusplus
extern "C" {
#endif

ProtoSSLRefT *ProtoSSLCreate(void);

void ProtoSSLReset(ProtoSSLRefT *pState);

void ProtoSSLDestroy(ProtoSSLRefT *pState);

ProtoSSLRefT *ProtoSSLAccept(ProtoSSLRefT *pState, int iSecure, struct sockaddr *pAddr, int *pAddrlen);

int ProtoSSLBind(ProtoSSLRefT *pState, const struct sockaddr *pAddr, int iAddrlen);

int ProtoSSLConnect(ProtoSSLRefT *pState, int iSecure, const char *pAddr, unsigned int uAddr, int iPort);

int ProtoSSLListen(ProtoSSLRefT *pState, int iBacklog);

int ProtoSSLDisconnect(ProtoSSLRefT *pState);

void ProtoSSLUpdate(ProtoSSLRefT *pState);

int ProtoSSLSend(ProtoSSLRefT *pState, const char *pBuffer, int iLength);

int ProtoSSLRecv(ProtoSSLRefT *pState, char *pBuffer, int iLength);

int ProtoSSLStat(ProtoSSLRefT *pState, int iSelect, void *pBuffer, int iLength);

#ifdef __cplusplus
}
#endif

#endif // PROTOSSL_H
