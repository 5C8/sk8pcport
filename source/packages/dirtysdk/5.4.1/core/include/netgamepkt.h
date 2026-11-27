// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock NetGame packet constants and types: the packet kinds and the packet layout that
/// NetGameLink exchanges over a CommRef connection.

#ifndef NETGAMEPKT_H
#define NETGAMEPKT_H

#if defined _MSC_VER
    #pragma once
#endif

/*** Defines **********************************************************************************/

/* sampling period constants
   dont enum these or you will regret it
   (the compiler translates divides by these into logical shifts) */
#define RTT_SAMPLE_PERIOD 1024
#define LATE_SAMPLE_PERIOD 512

/// Identifiers of client/server packets (NetGamePacketHeadT::kind). This version has two kinds below
/// GAME_PACKET_INPUT that the newer DirtySDK dropped (their names are reconstructed; the values are
/// the binary's: NetGameLink accepts kinds 1 to 8, disconnects on kind 2 and sends kinds 7 and 8
/// unreliably, and PlasmaSDK sends user packets as kind 6 or 7). A GAME_PACKET_DISCONNECT packet is
/// not sent: NetGameLinkSend disconnects the link instead (as does one received).
enum
{
    GAME_PACKET_ONE_BEFORE_FIRST = 0,   //!< kinds above this value are valid
    GAME_PACKET_CONNECT,                //!< connect (not used by NetGameLink)
    GAME_PACKET_DISCONNECT,             //!< disconnect the link
    GAME_PACKET_INPUT,                  //!< data exchanged by machines using dist, usually controller inputs
    GAME_PACKET_INPUT_MULTI,            //!< same as INPUT but from the game server
    GAME_PACKET_STATS,                  //!< stats sent by the game server
    GAME_PACKET_USER,                   //!< user packet
    GAME_PACKET_USER_UNRELIABLE,        //!< user packet, to be sent unreliably
    GAME_PACKET_USER_BROADCAST,         //!< user packet, to be sent unreliably to broadcast address
    GAME_PACKET_ONE_PAST_LAST,          //!< used to mark the valid range
    GAME_PACKET_SYNC = 64               //!< OR this value with packet kind to signal that packet conveys sync info
};

//! default max raw data packet size
#define NETGAME_DATAPKT_DEFSIZE (240)

//! max size of packet tail (sync+kind)
#define NETGAME_DATAPKT_MAXTAIL (sizeof(NetGamePacketSyncT))

//! default max stream packet size
#define NETGAME_STRMPKT_DEFSIZE (200)

/*** Type Definitions *************************************************************************/

/// Packet header (common for every packet; not sent).
typedef struct NetGamePacketHeadT
{
    int size;                   //!< total size (including header, 4-byte aligned)
    unsigned short len;         //!< length of packet body
    unsigned char kind;         //!< packet type (see enum above)
    unsigned char pad;          //!< unused (alignment)
} NetGamePacketHeadT;

/// Format of a sync packet (piggybacks onto regular packets; for internal use only). Only the
/// first 10 bytes are sent: the structure size includes two bytes of tail padding.
typedef struct NetGamePacketSyncT
{
    unsigned int repl;          //!< echo of the peer's send tick, adjusted by the time it was held here
    unsigned int echo;          //!< send tick, for the peer to echo back
    short late;                 //!< latency: half of the round trip time average plus deviation
} NetGamePacketSyncT;

/// Format of packets which are exchanged by client/server (260 bytes).
typedef struct NetGamePacketT
{
    //! packet header (not sent)
    NetGamePacketHeadT head;

    //! game packet body
    union
    {
        //! stream data
        struct
        {
            int ident;          //!< stream ident
            int kind;           //!< token
            int size;           //!< packet size
            unsigned char data[NETGAME_STRMPKT_DEFSIZE];    //!< binary data
        } strm;
        //! raw data packet
        unsigned char data[NETGAME_DATAPKT_DEFSIZE];
    } body;

    //! space for game packet tail
    unsigned char tail[NETGAME_DATAPKT_MAXTAIL];
} NetGamePacketT;

#endif // NETGAMEPKT_H
