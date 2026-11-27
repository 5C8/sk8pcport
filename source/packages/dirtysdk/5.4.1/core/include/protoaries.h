// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoAries (C linkage): Aries packets (12-byte kind/code/length header and body) over a TCP
/// connection, plain or through ProtoSSL, optionally encrypted with a CryptStp1 ticket key.

#ifndef PROTOARIES_H
#define PROTOARIES_H

#if defined _MSC_VER
    #pragma once
#endif

/// Opaque ProtoAries connection state (allocated by ProtoAriesCreate; defined in protoaries.c).
typedef struct ProtoAriesRefT ProtoAriesRefT;

/// Connection security chosen with ProtoAriesSecure; only PROTOARIES_SECURE_SSL turns ProtoSSL on.
typedef enum ProtoAriesSecureE
{
    PROTOARIES_SECURE_NONE = 0,
    PROTOARIES_SECURE_SSL = 1,
    PROTOARIES_SECURE_TICKET = 2
} ProtoAriesSecureE;

#ifdef __cplusplus
extern "C" {
#endif

ProtoAriesRefT *ProtoAriesCreate(int iMaxBuf);

void ProtoAriesDestroy(ProtoAriesRefT *pProtoAries);

int ProtoAriesStatus(ProtoAriesRefT *pProtoAries, int iSelect, void *pBuf, int iBufLen);

int ProtoAriesConnect(ProtoAriesRefT *pProtoAries, const char *pServer, unsigned int uAddr, int iPort);

int ProtoAriesUnconnect(ProtoAriesRefT *pProtoAries);

int ProtoAriesListen(ProtoAriesRefT *pProtoAries, unsigned int uAddr, int iPort);

int ProtoAriesUnlisten(ProtoAriesRefT *pProtoAries);

void ProtoAriesSecure(ProtoAriesRefT *pProtoAries, ProtoAriesSecureE eSecure);

void ProtoAriesSetKey(ProtoAriesRefT *pProtoAries, const void *pKey, unsigned int uKeySize);

void ProtoAriesUpdate(ProtoAriesRefT *pProtoAries);

int ProtoAriesSend(ProtoAriesRefT *pProtoAries, int iKind, int iCode, const char *pBody, int iBodyLen);

int ProtoAriesPeek(ProtoAriesRefT *pProtoAries, int *pKind, int *pCode, char **ppBody);

int ProtoAriesRecv(ProtoAriesRefT *pProtoAries, int *pKind, int *pCode, char *pBody, int iSize);

unsigned int ProtoAriesTick(ProtoAriesRefT *pProtoAries);

#ifdef __cplusplus
}
#endif

#endif // PROTOARIES_H
