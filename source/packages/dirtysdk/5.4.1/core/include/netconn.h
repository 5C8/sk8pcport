// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock NetConn (C linkage): network start/stop, user query, connect and disconnect, control
/// and status (with the shutdown flag and interface type values), idle handlers, MAC address and
/// elapsed time.

#ifndef NETCONN_H
#define NETCONN_H

#if defined _MSC_VER
    #pragma once
#endif

// NetConnShutdown flags
#define NETCONN_SHUTDOWN_NETACTIVE  (2)     //!< leave the network up (launching to the dashboard)

// interface types, returned by NetConnStatus('type')
#define NETCONN_IFTYPE_ETHER        (4)     //!< interface is ethernet
#define NETCONN_IFTYPE_PPPOE        (16)    //!< interface is PPPoE

/// DirtySDK networking types (dirtysock.lib).
struct NetConfigRecT
{
    int iIdent;
    int iType;
    char strDev[62];
    char strIsp[62];
    char strLoad[123];
    unsigned char uFlags;
};

typedef struct NetConfigRecT NetConfigRecT;

// internal linkage in C as well as C++ (the binary has one copy per C file that uses it)
static const char _NetConn_HexEncode[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };

#ifdef __cplusplus
extern "C" {
#endif

int NetConnStartup(const char *pParams);

int NetConnShutdown(unsigned int uShutdownFlags);

int NetConnQuery(const char *pGamertag, NetConfigRecT *pList, int iListSize);

int NetConnConnect(const NetConfigRecT *pConfig, const char *pParms);

int NetConnDisconnect(void);

int NetConnControl(int iControl, int iValue, int iValue2, void *pValue, void *pValue2);

int NetConnStatus(int iKind, int iData, void *pBuf, int iBufSize);

void NetConnSleep(int iMilliSecs);

const char *NetConnMAC(void);

unsigned int NetConnElapsed(void);

int NetConnIdleAdd(void (*proc)(void *, unsigned int), void *data);

int NetConnIdleDel(void (*proc)(void *, unsigned int), void *data);

void NetConnIdle(void);

void NetConnIdleShutdown(void);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // NETCONN_H
