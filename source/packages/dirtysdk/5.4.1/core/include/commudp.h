// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CommUDP (C linkage): UDP transport with virtual connections and error-free transfer,
/// for real-time traffic where latency matters more than bandwidth (8 bytes of overhead per packet).

#ifndef COMMUDP_H
#define COMMUDP_H

#if defined _MSC_VER
    #pragma once
#endif

/// UDP connection state (opaque; defined in commudp.c with the CommRef interface first).
typedef struct CommUDPRef CommUDPRef;

#ifdef __cplusplus
extern "C" {
#endif

CommUDPRef *CommUDPConstruct(int maxwid, int maxinp, int maxout);

void CommUDPDestroy(CommUDPRef *ref);

void CommUDPCallback(CommUDPRef *ref, void (*callback)(void *, int));

int CommUDPResolve(CommUDPRef *ref, const char *addr, char *buf, int len, char div);

void CommUDPUnresolve(CommUDPRef *ref);

int CommUDPUnlisten(CommUDPRef *ref);

int CommUDPUnconnect(CommUDPRef *ref);

int CommUDPStatus(CommUDPRef *ref);

int CommUDPControl(CommUDPRef *pRef, int iControl, int iValue, void *pValue);

unsigned int CommUDPTick(CommUDPRef *ref);

int CommUDPSend(CommUDPRef *ref, const void *buffer, int length, unsigned int flags);

int CommUDPPeek(CommUDPRef *ref, void *target, int length, unsigned int *when);

int CommUDPRecv(CommUDPRef *ref, void *target, int length, unsigned int *when);

int CommUDPListen(CommUDPRef *ref, const char *addr);

int CommUDPConnect(CommUDPRef *ref, const char *addr);

#ifdef __cplusplus
}
#endif

#endif // COMMUDP_H
