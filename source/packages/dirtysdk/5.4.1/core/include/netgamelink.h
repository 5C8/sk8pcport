// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock NetGameLink (C linkage): the game packet link over a CommRef connection (packet send,
/// peek and receive, latency and bandwidth statistics, a receive callback), with its statistics types.

#ifndef NETGAMELINK_H
#define NETGAMELINK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netgamepkt.h"

/*** Defines **********************************************************************************/

#define PING_HISTORY    32      //!< must be a power of 2
#define PING_LENGTH     250     //!< sample every 250 ms
#define PING_DEFAULT    200     //!< default value if no sample available

/*** Type Definitions *************************************************************************/

/// Link state (opaque; defined in netgamelink.c).
typedef struct NetGameLinkRefT NetGameLinkRefT;

/// Ping history entry (8 bytes).
typedef struct NetGameLinkHistT
{
    unsigned short min;         //!< minimum ping value
    unsigned short max;         //!< maximum ping value
    unsigned short avg;         //!< average ping value
    unsigned short cnt;         //!< number of samples
} NetGameLinkHistT;

/// Link and connection statistics (368 bytes), returned by NetGameLinkStatus.
typedef struct NetGameLinkStatT
{
    volatile unsigned int tick;     //!< most recent tick (used for other tick calculations)
    volatile unsigned int tickseqn; //!< changed every time thread stuff updates the tick

    unsigned int ping;          //!< peer to peer ping
    unsigned int late;          //!< overall latency of game (show this to user)
    unsigned int conn;          //!< when connection established
    unsigned int sent;          //!< number of bytes sent
    unsigned int rcvd;          //!< number of bytes received
    unsigned int sentlast;      //!< when data most recently sent
    unsigned int rcvdlast;      //!< when data most recently received
    unsigned int sentshow;      //!< show send-data indicator
    unsigned int rcvdshow;      //!< show recv-data indicator
    unsigned int senthide;      //!< hide send-data indicator (ignore -- use show)
    unsigned int rcvdhide;      //!< hide recv-data indicator (ignore -- use recv)
    unsigned int bps;           //!< bytes per second (user data)
    unsigned int rps;           //!< raw bytes per second (data sent to network)
    unsigned int nps;           //!< network bytes per second (rps + estimated frame overhead)
    unsigned int pps;           //!< packets per second (user packets)
    unsigned int rpps;          //!< raw packets per second (packets sent to network)
    unsigned int stattick;      //!< the tick at which period stats were updated
    unsigned int packsent;      //!< number of packets sent (CommRef count)
    unsigned int packrcvd;      //!< number of packets received (CommRef count)
    unsigned int packlost;      //!< number of packets lost (CommRef count)

    unsigned char isconn;       //!< listening or connecting
    unsigned char isopen;       //!< listening, connecting, or connected
    unsigned char pad0[2];      //!< pad to four-byte alignment

    unsigned int pingtick;      //!< when the last ping sample was taken
    unsigned int pingslot;      //!< current ping history slot (a new slot every 250 ms)
    unsigned int pad1[3];
    NetGameLinkHistT pinghist[PING_HISTORY];    //!< ping history (circular)
} NetGameLinkStatT;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

NetGameLinkRefT *NetGameLinkCreate(void *pCommRef, int owner, int buflen);

void NetGameLinkDestroy(NetGameLinkRefT *ref);

void NetGameLinkCallback(NetGameLinkRefT *ref, void *calldata, void (*callproc)(void *, int));

const NetGameLinkStatT *NetGameLinkStatus(NetGameLinkRefT *ref);

int NetGameLinkSend(NetGameLinkRefT *ref, NetGamePacketT *pkt, int len);

int NetGameLinkPeek(NetGameLinkRefT *ref, NetGamePacketT **pkt);

int NetGameLinkRecv(NetGameLinkRefT *ref, NetGamePacketT *buf, int len);

int NetGameLinkControl(NetGameLinkRefT *ref, int iKind, int iData);

#ifdef __cplusplus
}
#endif

#endif // NETGAMELINK_H
