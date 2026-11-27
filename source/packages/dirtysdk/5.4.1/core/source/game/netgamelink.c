// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock NetGameLink: packet layer peer-to-peer interface over a lower layer "comm" module
/// (CommRef). Queues received packets for the game, piggybacks timing info on sent packets to
/// calculate latency (ping), and keeps statistics about the connection.

#include "commall.h"
#include "dirtydefs.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "netgamelink.h"
#include "netgamepkt.h"
#include "platform/platform.h"

#include <string.h>

/*** Defines **********************************************************************************/

#define NETGAMELINK_MEMID           ('nglk')    //!< memory id of the module state and the receive buffer

#define NETGAMELINK_KEEPALIVE_TIME  (500)       //!< ms without a send before a keepalive (sync) packet

//! bytes of sync info piggybacked on a packet: repl, echo and late (NetGamePacketSyncT without its
//! tail padding)
#define NETGAMELINK_SYNC_SIZE       (10)

/*** Type Definitions *************************************************************************/

/// NetGameLink internal state (504 bytes; opaque to callers).
struct NetGameLinkRefT
{
    //! port used to communicate with server
    CommRef *m_port;
    //! flag to indicate if we own port (if we need to destroy when done)
    int m_portowner;

    //! module memory group
    int m_memgroup;

    //! tick at which last packet was sent to server (in ms)
    unsigned int m_lastsend;
    //! tick at which last sync packet was received from server (in ms)
    unsigned int m_lastrecv;
    //! last echo requested by server (used for rtt calc)
    unsigned int m_lastecho;
    //! last time a sync packet was sent
    unsigned int m_lastsync;
    //! last time the history slot changed
    unsigned int m_lasthist;

    //! the time weighted rtt average
    int m_rttavg;
    //! the time weighted rtt deviation
    int m_rttdev;

    //! external status monitoring
    NetGameLinkStatT m_stats;

    //! stats over a one second period
    int m_inpbyte;      //!< input bytes
    int m_inppack;      //!< input packets
    int m_inprawb;      //!< input raw bytes
    int m_inprawp;      //!< input raw packets
    int m_overhead;     //!< send overhead

    //! point to receive buffer
    char *m_buffer;
    //! length of data in receive buffer
    int m_buflen;
    //! size of receive buffer
    int m_bufmax;

    //! protect resources
    NetCritT crit;
    //! count of missed accesses
    int m_process;

    //! data for m_callproc
    void *m_calldata;
    //! callback for incoming packet notification
    void (*m_callproc)(void *, int);
    //! callback pending
    int m_callpend;

    //! count calls to NetGameLinkRecv() to limit callback access
    int m_recvprocct;

    //! send enable/disable
    int m_sendenabled;
};

/*** Private Functions ************************************************************************/

/**
  \brief Send a packet to the peer. Timing info (sync) is piggybacked on it when its kind asks for
         it or when no sync was sent for half the keepalive time, and its kind goes in the byte after
         the body; both are removed again before returning.
  \param ref       Link state.
  \param packet    Completed packet.
  \param currtick  Current tick.
  \return          Negative on a bad error, zero if unable to send now, positive if sent (also when
                   sending is disabled: the packet is dropped).
*/
// 0x83A77A38
static int _NetGameLinkSendPacket(NetGameLinkRefT *ref, NetGamePacketT *packet, unsigned int currtick)
{
    int iResult;
    int iSynced = 0;
    NetGamePacketSyncT sync;
    unsigned int uPacketFlags, uPacketType;

    // sending disabled: drop the packet
    if (ref->m_sendenabled == 0)
    {
        return(1);
    }

    // return error for oversized packets
    if (packet->head.len > ref->m_port->maxwid)
    {
        NetPrintfCode("netgamelink: oversized packet send (%d bytes)\n", packet->head.len);
        return(-1);
    }

    // see if we should add sync info
    if ((packet->head.kind & GAME_PACKET_SYNC) || (currtick-ref->m_lastsync > NETGAMELINK_KEEPALIVE_TIME/2))
    {
        // build the sync packet
        sync.echo = SocketHtonl(currtick);
        sync.repl = SocketHtonl(ref->m_lastecho+(currtick-ref->m_lastrecv));
        sync.late = SocketHtons((ref->m_rttavg+ref->m_rttdev+1)/2);

        // piggyback on existing packet
        memcpy(packet->body.data+packet->head.len, &sync, NETGAMELINK_SYNC_SIZE);
        packet->head.len += NETGAMELINK_SYNC_SIZE;
        packet->head.kind |= GAME_PACKET_SYNC;
        iSynced = 1;
    }

    // put type as last byte
    packet->body.data[packet->head.len] = packet->head.kind;
    // determine packet flags
    uPacketType = packet->head.kind & ~GAME_PACKET_SYNC;
    if (((uPacketType < GAME_PACKET_CONNECT) || (uPacketType > GAME_PACKET_USER_BROADCAST)) && (packet->head.kind != GAME_PACKET_SYNC))
    {
        NetPrintfCode("netgamelink: warning -- send unrecognized packet kind %d\n", packet->head.kind);
    }
    if (uPacketType == GAME_PACKET_USER_UNRELIABLE)
    {
        uPacketFlags = COMM_FLAGS_UNRELIABLE;
    }
    else if (uPacketType == GAME_PACKET_USER_BROADCAST)
    {
        uPacketFlags = COMM_FLAGS_UNRELIABLE|COMM_FLAGS_BROADCAST;
    }
    else
    {
        uPacketFlags = COMM_FLAGS_RELIABLE;
    }

    // send the packet
    iResult = ref->m_port->Send(ref->m_port, packet->body.data, packet->head.len+1, uPacketFlags);

    // if we added sync info, remove it now
    if (iSynced)
    {
        packet->head.len -= NETGAMELINK_SYNC_SIZE;
        packet->head.kind ^= GAME_PACKET_SYNC;
    }

    // make sure send succeeded
    if (iResult > 0)
    {
        // record the send time
        ref->m_lastsend = currtick;
        // if it was a sync packet, update sync info
        if (iSynced)
        {
            ref->m_lastsync = currtick;
        }

        // update the stats
        ref->m_inpbyte += packet->head.len;
        ref->m_inppack += 1;
        ref->m_stats.sent += packet->head.len;
        ref->m_stats.sentlast = ref->m_lastsend;

        // see if we should turn off send light
        if ((ref->m_stats.sentshow != 0) && (ref->m_lastsend-ref->m_stats.sentshow > 100))
        {
            ref->m_stats.sentshow = 0;
            ref->m_stats.senthide = ref->m_lastsend;
        }

        // see if we should turn on send light
        if ((ref->m_stats.senthide != 0) && (ref->m_lastsend-ref->m_stats.senthide > 100))
        {
            ref->m_stats.senthide = 0;
            ref->m_stats.sentshow = ref->m_lastsend;
        }
    }

    // return the result code
    return(iResult);
}

/**
  \brief Receive one packet from the port into the receive buffer: strip its kind byte and sync
         info (updating the round trip time and the ping history), and queue it unless only sync
         info remains. A disconnect packet disconnects the port instead.
  \param ref       Link state.
  \param currtick  Current tick.
  \return          Zero if no packet was processed, positive if one was.
*/
// 0x83A77E90
static int _NetGameLinkRecvPacket0(NetGameLinkRefT *ref, unsigned int currtick)
{
    int size;
    short delta;
    int elapsed;
    unsigned int when, kind;
    NetGamePacketT *packet;
    NetGameLinkHistT *history;

    // calculate buffer space free
    if ((size = ref->m_bufmax-ref->m_buflen) <= 0)
    {
        return(0);
    }
    else if (size > ref->m_port->maxwid)
    {
        size = ref->m_port->maxwid;
    }

    // setup packet buffer
    packet = (NetGamePacketT *)(ref->m_buffer+ref->m_buflen);

    // see if packet is available
    size = ref->m_port->Recv(ref->m_port, &packet->body, size, &when);
    if ((size <= 0) || (size > ref->m_port->maxwid))
    {
        if (size != COMM_NODATA)
        {
            NetPrintfCode("netgamelink: Recv() returned %d\n", size);
        }
        return(0);
    }
    packet->head.len = size;

    ref->m_stats.tick = currtick;
    ref->m_stats.tickseqn += 1;

    // update the stats
    ref->m_stats.rcvdlast = currtick;
    ref->m_stats.rcvd += packet->head.len;

    // see if we should turn off receive light
    if ((ref->m_stats.rcvdshow != 0) && (currtick-ref->m_stats.rcvdshow > 100))
    {
        ref->m_stats.rcvdshow = 0;
        ref->m_stats.rcvdhide = currtick;
    }

    // see if we should turn on receive light
    if ((ref->m_stats.rcvdhide != 0) && (currtick-ref->m_stats.rcvdhide > 100))
    {
        ref->m_stats.rcvdhide = 0;
        ref->m_stats.rcvdshow = currtick;
    }

    // extract the kind field and fix the length
    packet->head.len -= 1;
    packet->head.kind = packet->body.data[packet->head.len];

    // warn if kind is invalid
    kind = packet->head.kind & ~GAME_PACKET_SYNC;
    if (((kind < GAME_PACKET_CONNECT) || (kind > GAME_PACKET_USER_BROADCAST)) && (packet->head.kind != GAME_PACKET_SYNC))
    {
        NetPrintfCode("netgamelink: warning -- recv unrecognized packet kind %d\n", packet->head.kind);
    }

    // see if this packet contains timing info
    if (packet->head.kind & GAME_PACKET_SYNC)
    {
        NetGamePacketSyncT sync;

        // extract the sync info and remove the sync bit
        packet->head.len -= NETGAMELINK_SYNC_SIZE;
        memcpy(&sync, packet->body.data+packet->head.len, NETGAMELINK_SYNC_SIZE);
        packet->head.kind ^= GAME_PACKET_SYNC;

        // figure out elapsed time since last sync packet
        elapsed = when-ref->m_lastrecv;
        if (elapsed < 10)
        {
            elapsed = 10;
        }

        // extract timing information
        ref->m_lastrecv = when;
        ref->m_lastecho = SocketNtohl(sync.echo);
        ref->m_stats.late = SocketNtohs(sync.late);

        // calculate instantaneous rtt (receive time minus the send time the peer echoed)
        delta = (short)(ref->m_lastrecv-SocketNtohl(sync.repl));
        if ((delta >= 0) && (delta <= 2500))
        {
            // perform rtt calc using weighted time average
            if (elapsed < RTT_SAMPLE_PERIOD)
            {
                // figure out weight of existing data
                int weight = RTT_SAMPLE_PERIOD-elapsed;
                // figure deviation first since it uses average
                int deviate = delta-ref->m_rttavg;
                if (deviate < 0)
                    deviate = -deviate;
                // calc weighted deviation
                ref->m_rttdev = (weight*ref->m_rttdev+elapsed*deviate)/RTT_SAMPLE_PERIOD;
                // calc weighted average
                ref->m_rttavg = (weight*ref->m_rttavg+elapsed*delta)/RTT_SAMPLE_PERIOD;
            }
            else
            {
                // if more than our scale has elapsed, use this data
                ref->m_rttavg = delta;
                ref->m_rttdev = 0;
            }

            // save copy of ping in stats table
            ref->m_stats.ping = ref->m_rttavg+ref->m_rttdev;

            // see if this is a new record
            if (when-ref->m_lasthist >= PING_LENGTH)
            {
                // remember the update time
                ref->m_lasthist = when;
                // advance to next ping slot
                ref->m_stats.pingslot = (ref->m_stats.pingslot+1) % PING_HISTORY;
                history = ref->m_stats.pinghist+ref->m_stats.pingslot;

                // save the information
                history->min = delta;
                history->max = delta;
                history->avg = delta;
                history->cnt = 1;
            }
            else
            {
                // update the information
                history = ref->m_stats.pinghist+ref->m_stats.pingslot;
                if (delta < history->min)
                    history->min = delta;
                if (delta > history->max)
                    history->max = delta;
                history->avg = ((history->avg*history->cnt)+delta)/(history->cnt+1);
                history->cnt += 1;
            }

            // save this update time
            ref->m_stats.pingtick = when;
        }
    }

    // a disconnect packet is not queued: disconnect
    if (packet->head.kind == GAME_PACKET_DISCONNECT)
    {
        ref->m_port->Unconnect(ref->m_port);
        return(1);
    }

    // save packet if something remains (was not just sync)
    if (packet->head.kind != 0)
    {
        packet->head.size = (sizeof(packet->head)+packet->head.len+3) & 0x7ffc;
        ref->m_buflen += packet->head.size;
    }
    return(1);
}

/**
  \brief Call _NetGameLinkRecvPacket0 if we haven't already.
  \param ref       Link state.
  \param currtick  Current tick.
  \return          Zero if no packet was processed, positive if one was.
*/
// 0x83A77E10
static int _NetGameLinkRecvPacket(NetGameLinkRefT *ref, unsigned int currtick)
{
    int retval;

    // limit call depth to prevent a callback from calling us more than once
    if (ref->m_recvprocct > 0)
    {
        return(0);
    }

    ref->m_recvprocct = 1;
    retval = _NetGameLinkRecvPacket0(ref, currtick);
    ref->m_recvprocct = 0;

    return(retval);
}

/**
  \brief Main send/receive processing: receive pending packets, update the once-per-second rate
         statistics and the send/receive indicators, and send a keepalive (sync) packet when nothing
         was sent for NETGAMELINK_KEEPALIVE_TIME.
  \param ref       Link state.
  \param currtick  Current tick.
*/
// 0x83A77638
static void _NetGameLinkProcess(NetGameLinkRefT *ref, unsigned int currtick)
{
    unsigned int range;

    // grab any pending packets
    while (_NetGameLinkRecvPacket(ref, currtick) > 0)
    {
        ref->m_callpend += 1;
    }

    // mark as processing complete
    ref->m_process = 0;

    // handle stats update (once per second)
    ref->m_stats.tick = currtick;
    ref->m_stats.tickseqn += 1;
    range = currtick-ref->m_stats.stattick;
    if (range >= 1000)
    {
        // calc bytes per second, raw bytes per second, and network bytes per second
        ref->m_stats.bps = (ref->m_inpbyte*1000)/range;
        ref->m_stats.rps = (ref->m_port->datasent-ref->m_inprawb)*1000;
        ref->m_stats.nps = ((ref->m_port->datasent-ref->m_inprawb)+(ref->m_port->overhead-ref->m_overhead))*1000;
        ref->m_stats.rps /= range;
        ref->m_stats.nps /= range;
        // calculate packets per second and raw packets per second
        ref->m_stats.pps = ((ref->m_inppack*1000)+500)/range;
        ref->m_stats.rpps = ((ref->m_port->packsent-ref->m_inprawp)*1000+500)/range;
        // reset tracking variables
        ref->m_inpbyte = ref->m_inppack = 0;
        ref->m_inprawb = ref->m_port->datasent;
        ref->m_inprawp = ref->m_port->packsent;
        ref->m_overhead = ref->m_port->overhead;

        // remember stat update time
        ref->m_stats.stattick = currtick;
    }

    // see if we should turn off send light
    if ((ref->m_stats.sentshow != 0) && (currtick-ref->m_stats.sentshow > 100))
    {
        ref->m_stats.sentshow = 0;
        ref->m_stats.senthide = currtick;
    }

    // see if we should turn on send light
    if ((ref->m_stats.senthide != 0) && (currtick-ref->m_stats.senthide > 100) && (currtick-ref->m_stats.sentlast < 50))
    {
        ref->m_stats.senthide = 0;
        ref->m_stats.sentshow = currtick;
    }

    // see if we should turn off receive light
    if ((ref->m_stats.rcvdshow != 0) && (currtick-ref->m_stats.rcvdshow > 100))
    {
        ref->m_stats.rcvdshow = 0;
        ref->m_stats.rcvdhide = currtick;
    }

    // see if we should turn on receive light
    if ((ref->m_stats.rcvdhide != 0) && (currtick-ref->m_stats.rcvdhide > 100) && (currtick-ref->m_stats.rcvdlast < 50))
    {
        ref->m_stats.rcvdhide = 0;
        ref->m_stats.rcvdshow = currtick;
    }

    // send keepalive if needed
    if (currtick-ref->m_lastsend > NETGAMELINK_KEEPALIVE_TIME)
    {
        // make sure we do not overflow output queue
        int queue = ref->m_port->Send(ref->m_port, NULL, 0, COMM_FLAGS_RELIABLE);
        // the exact buffer limit is unimportant, but it needs something
        // to avoid overrun during a semi-persistant failure
        if ((queue > 0) && (queue < (ref->m_port->maxout/4)))
        {
            // send sync packet
            NetGamePacketT spacket;
            spacket.head.kind = GAME_PACKET_SYNC;
            spacket.head.len = 0;
            _NetGameLinkSendPacket(ref, &spacket, currtick);
        }
    }
}

/**
  \brief Main notification from lower layer (the port's event callback): process the link and call
         the user callback if packets arrived; if the link is busy, count the missed event for the
         next NetGameLinkSend.
  \param what   Port (its refptr is the link state).
  \param event  Event type (unused).
*/
// 0x83A77558
static void _NetGameLinkNotify(CommRef *what, int event)
{
    NetGameLinkRefT *ref = (NetGameLinkRefT *)what->refptr;

    // make sure we are exclusive
    if (NetCritTry(&ref->crit))
    {
        // do the processing
        _NetGameLinkProcess(ref, NetTick());

        // do callback if needed (1: packets received)
        if ((ref->m_buflen > 0) && (ref->m_callproc != NULL) && (ref->m_callpend > 0))
        {
            ref->m_callpend = 0;
            (ref->m_callproc)(ref->m_calldata, 1);
        }

        // free access
        NetCritLeave(&ref->crit);
    }
    else
    {
        // count the miss
        ref->m_process += 1;
    }
}

/*** Public Functions *************************************************************************/

/**
  \brief Construct the game link over a connected port.
  \param pCommRef  The port (CommRef).
  \param owner     If nonzero, NetGameLink takes ownership of the port (destroys it when done).
  \param buflen    Length of the receive buffer (at least 4096 is used).
  \return          The new link state, or NULL if it could not be allocated.
*/
// 0x83A772F0
NetGameLinkRefT *NetGameLinkCreate(void *pCommRef, int owner, int buflen)
{
    int index;
    unsigned int tick;
    CommRef *port = (CommRef *)pCommRef;
    NetGameLinkRefT *ref;
    int iMemGroup;

    // query current mem group data
    iMemGroup = DirtyMemGroupQuery();

    // allocate and init module state
    if ((ref = (NetGameLinkRefT *)DirtyMemAlloc(sizeof(*ref), NETGAMELINK_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("netgamelink: unable to allocate module state\n");
        return(NULL);
    }
    memset(ref, 0, sizeof(*ref));
    ref->m_memgroup = iMemGroup;

    // assign port info
    ref->m_port = port;
    ref->m_portowner = owner;

    // allocate input buffer
    if (buflen < 4096)
    {
        buflen = 4096;
    }
    ref->m_buffer = (char *)DirtyMemAlloc(buflen, NETGAMELINK_MEMID, ref->m_memgroup);
    ref->m_bufmax = buflen;

    // reset the timing info
    ref->m_rttavg = 0;
    ref->m_rttdev = 0;

    // setup connection time for reference
    tick = NetTick();
    ref->m_stats.conn = tick;
    ref->m_stats.senthide = tick;
    ref->m_stats.rcvdhide = tick;
    ref->m_stats.rcvdlast = tick;
    ref->m_stats.sentlast = tick;
    ref->m_stats.stattick = tick;
    ref->m_stats.isconn = FALSE;
    ref->m_stats.isopen = FALSE;

    // fill ping history with bogus starting data
    for (index = 0; index < PING_HISTORY; ++index)
    {
        ref->m_stats.pinghist[index].min = PING_DEFAULT;
        ref->m_stats.pinghist[index].max = PING_DEFAULT;
        ref->m_stats.pinghist[index].avg = PING_DEFAULT;
        ref->m_stats.pinghist[index].cnt = 1;
    }

    // setup critical section
    NetCritInit(&ref->crit, "netgamelink");

    // setup for callbacks
    port->refptr = ref;
    port->Callback(port, _NetGameLinkNotify);

    // default sending to enabled
    ref->m_sendenabled = TRUE;
    return(ref);
}

/**
  \brief Destroy the game link (and the port, if the link owns it).
  \param ref  Link state.
*/
// 0x83A78508
void NetGameLinkDestroy(NetGameLinkRefT *ref)
{
    // dont need callback
    ref->m_port->Callback(ref->m_port, NULL);

    // we own the port -- get rid of it
    if (ref->m_portowner)
        ref->m_port->Destroy(ref->m_port);

    // free receive buffer
    DirtyMemFree(ref->m_buffer, NETGAMELINK_MEMID, ref->m_memgroup);

    // free critical section
    NetCritKill(&ref->crit);

    // free our memory
    DirtyMemFree(ref, NETGAMELINK_MEMID, ref->m_memgroup);
}

/**
  \brief Register a callback function, called with kind 1 when packets were received.
  \param ref       Link state.
  \param calldata  Caller reference data.
  \param callproc  Callback function.
*/
// 0x83A785B8
void NetGameLinkCallback(NetGameLinkRefT *ref, void *calldata, void (*callproc)(void *, int))
{
    ref->m_calldata = calldata;
    ref->m_callproc = callproc;
}

/**
  \brief Return current link status: updates the tick, the connection flags and the port's packet
         counts in the statistics.
  \param ref  Link state.
  \return     The link statistics.
*/
// 0x83A785F8
const NetGameLinkStatT *NetGameLinkStatus(NetGameLinkRefT *ref)
{
    volatile unsigned int seqn;
    unsigned int portstat;

    do
    {
        // remember pre-update ticks
        seqn = ref->m_stats.tickseqn;

        // update tick is same as movement tick
        ref->m_stats.tick = NetTick();

    // if things changed during our assignment, do it again
    } while (ref->m_stats.tickseqn != seqn);

    // update port status
    portstat = ref->m_port->Status(ref->m_port);
    ref->m_stats.isconn = (portstat == COMM_CONNECTING);
    ref->m_stats.isopen = ((portstat == COMM_CONNECTING) || (portstat == COMM_ONLINE));

    // update packet counters
    ref->m_stats.packsent = ref->m_port->packsent;
    ref->m_stats.packrcvd = ref->m_port->packrcvd;
    ref->m_stats.packlost = ref->m_port->packlost;

    return(&ref->m_stats);
}

/**
  \brief Send one packet or a list of packets (packed one after the other, each head.size bytes,
         which this function sets). A disconnect packet disconnects the port instead of being sent.
  \param ref  Link state.
  \param pkt  Packet (list).
  \param len  Total size of the packet list, or 1 for a single packet.
  \return     Number of bytes of the packets sent (head.size each).
*/
// 0x83A78720
int NetGameLinkSend(NetGameLinkRefT *ref, NetGamePacketT *pkt, int len)
{
    int cnt = 0, err;
    unsigned int currtick = NetTick();

    // get exclusive access
    NetCritEnter(&ref->crit);

    // walk the packet list
    while (len > 0)
    {
        if (pkt->head.kind == GAME_PACKET_DISCONNECT)
        {
            ref->m_port->Unconnect(ref->m_port);
        }
        else if ((err = _NetGameLinkSendPacket(ref, pkt, currtick)) <= 0)
        {
            // don't spam on overflow
            if (err != 0)
            {
                NetPrintfCode("netgamelink: error %d sending packet\n", err);
            }
            break;
        }

        // calc packet size for them
        pkt->head.size = (sizeof(pkt->head)+pkt->head.len+sizeof(NetGamePacketSyncT)+3) & 0x7ffc;
        // count the packet size
        cnt += pkt->head.size;
        // stop if this was single packet
        if (len == 1)
        {
            break;
        }

        // skip to next packet
        len -= pkt->head.size;
        pkt = (NetGamePacketT *)(((char *)pkt)+pkt->head.size);
    }

    // see if we need to handle missed event
    if (ref->m_process > 0)
    {
        NetPrintfCode("netgamelink: processing missed event\n");
        _NetGameLinkProcess(ref, currtick);
    }

    // release exclusive access
    NetCritLeave(&ref->crit);

    // return bytes sent
    return(cnt);
}

/**
  \brief Peek into the receive buffer.
  \param ref  Link state.
  \param pkt  Optional storage for a pointer to the first queued packet (NULL if none).
  \return     Number of bytes queued.
*/
// 0x83A788A0
int NetGameLinkPeek(NetGameLinkRefT *ref, NetGamePacketT **pkt)
{
    int iBufLen = ref->m_buflen;

    if (pkt != NULL)
    {
        *pkt = (iBufLen > 0) ? (NetGamePacketT *)ref->m_buffer : NULL;
    }

    // return buffer size
    return(iBufLen);
}

/**
  \brief Receive queued packets (receiving from the port first if none are queued): as many whole
         packets as fit in len bytes, or the first packet if len is 1.
  \param ref  Link state.
  \param buf  Storage for the packet list (NULL to discard the packets).
  \param len  Size of buf, or 1 for one packet.
  \return     Number of bytes received (0 if no data available).
*/
// 0x83A78928
int NetGameLinkRecv(NetGameLinkRefT *ref, NetGamePacketT *buf, int len)
{
    NetGamePacketT *pkt;
    unsigned int currtick = NetTick();
    int idx;

    // disable callback
    NetCritEnter(&ref->crit);

    // if no data in queue, check with lower layer
    if (ref->m_buflen == 0)
    {
        while (_NetGameLinkRecvPacket(ref, currtick) > 0)
            ;
    }

    // see if there is anything to process
    if (ref->m_buflen == 0)
    {
        len = 0;
    }
    else
    {
        // single packet: its size
        if (len == 1)
        {
            len = ((NetGamePacketT *)ref->m_buffer)->head.size;
        }

        if (ref->m_buflen <= len)
        {
            // everything fits: copy the whole buffer
            if (buf != NULL)
            {
                memcpy(buf, ref->m_buffer, ref->m_buflen);
            }
            len = ref->m_buflen;
            ref->m_buflen = 0;
        }
        else
        {
            // find how many whole packets fit
            idx = 0;
            for (;;)
            {
                pkt = (NetGamePacketT *)(ref->m_buffer+idx);
                if (idx+pkt->head.size > len)
                {
                    break;
                }
                idx += pkt->head.size;
            }

            // copy them and remove them from the buffer
            if (idx > 0)
            {
                if (buf != NULL)
                {
                    memcpy(buf, ref->m_buffer, idx);
                }
                memmove(ref->m_buffer, ref->m_buffer+idx, ref->m_buflen-idx);
                ref->m_buflen -= idx;
            }
            len = idx;
        }
    }

    // enable access
    NetCritLeave(&ref->crit);

    // return length
    return(len);
}

/**
  \brief NetGameLink control function.
  \param ref    Link state.
  \param iKind  Control selector: 'send' enables (iData nonzero) or disables sending, 'slen' returns
                the port's output queue position, 'sque' returns TRUE if the output queue is empty.
  \param iData  Selector-specific value.
  \return       Selector specific, or -1 for an unknown selector.
*/
// 0x83A78B10
int NetGameLinkControl(NetGameLinkRefT *ref, int iKind, int iData)
{
    // set send/recv value
    if (iKind == 'send')
    {
        ref->m_sendenabled = iData;
        return(1);
    }
    // queue checks
    if ((iKind == 'sque') || (iKind == 'slen'))
    {
        // get output queue position
        int iQueue = ref->m_port->Send(ref->m_port, NULL, 0, COMM_FLAGS_RELIABLE);

        if (iKind == 'sque')
        {
            // if output queue position is one send queue is empty (assume error=empty)
            iQueue = (iQueue > 0) ? (iQueue == 1) : TRUE;
        }
        return(iQueue);
    }
    return(-1);
}
