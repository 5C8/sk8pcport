// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CommUDP: reliable UDP transport with virtual connections. Every reliable packet carries an
/// 8-byte sequence/ack header; while the data rate is low, packets are resent redundantly inside later
/// packets so lost ones are recovered quickly, and both sides may connect at once (firewall traversal).

#include "commall.h"
#include "commudp.h"
#include "dirtydefs.h"
#include "dirtylib.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "platform/platform.h"

#include <string.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

#define COMMUDP_MEMID           ('cudp')        //!< memory id of the module state and buffers

#define BUSY_KEEPALIVE          (100)           //!< ms without a send before acks/unacked data force a keepalive
#define IDLE_KEEPALIVE          (2500)          //!< ms without a send before an idle keepalive
#define PENETRATE_RATE          (1000)          //!< ms between POKE packets of a listening port with a peer
#define UNACK_LIMIT             (2048)          //!< unacknowledged bytes that may be in flight (and that force an ack)
#define REDUNDANT_LIMIT         (64)            //!< combined size limit of a packet with redundant resends
#define SUBPACKET_LIMIT         (250)           //!< largest packet that can be sent inside a multi-packet

#define COMMUDP_SEQ_MULTI_SHIFT (28)            //!< position of the extra packet count in a multi-packet sequence
#define COMMUDP_SEQ_MULTI_INC   (1 << COMMUDP_SEQ_MULTI_SHIFT)  //!< one more packet in a multi-packet
#define COMMUDP_SEQ_MASK        (COMMUDP_SEQ_MULTI_INC - 1)     //!< sequence number without the packet count

/*** Macros ***********************************************************************************/

// This module's sockaddr port and address stores compile differently from the dirtynet.h forms
// (which prototunnel.c and voipconnection.c compile to): the port bytes are stored zero-extended,
// through an unsigned char view of sa_data, and the address bytes as char values. The other
// sockaddr accessors are the dirtynet.h ones.
#undef SockaddrInSetPort
#define SockaddrInSetPort(addr,val) { ((unsigned char *)(addr)->sa_data)[0] = (unsigned char)((val)>>8); ((unsigned char *)(addr)->sa_data)[1] = (unsigned char)(val); }
#undef SockaddrInSetAddr
#define SockaddrInSetAddr(addr,val) { unsigned int val2 = (val); (addr)->sa_data[5] = (char)val2; val2 >>= 8; (addr)->sa_data[4] = (char)val2; val2 >>= 8; (addr)->sa_data[3] = (char)val2; val2 >>= 8; (addr)->sa_data[2] = (char)val2; }

/*** Type Definitions *************************************************************************/

/// Protocol packet types: values of the sequence field below RAW_PACKET_DATA. Sequence numbers
/// RAW_PACKET_UNREL..RAW_PACKET_DATA-1 number the unreliable packets, RAW_PACKET_DATA and up the reliable
/// ones; a multi-packet adds COMMUDP_SEQ_MULTI_INC per extra packet it carries.
enum
{
    RAW_PACKET_INIT = 1,        //!< initiate a connection
    RAW_PACKET_CONN = 2,        //!< confirm a connection
    RAW_PACKET_DISC = 3,        //!< terminate a connection
    RAW_PACKET_NAK = 4,         //!< force resend of lost data
    RAW_PACKET_POKE = 5,        //!< try and poke through firewall
    RAW_PACKET_UNREL = 128,     //!< first unreliable packet sequence number (must be power of two)
    RAW_PACKET_DATA = 256       //!< first reliable packet sequence number (must be power of two)
};

/// Packet header (20 bytes) for handshake, ack and nak packets built on the stack: the internal head
/// (data length, receive tick) and the sent body (sequence/type, ack, client id of INIT/POKE packets).
typedef struct RawUDPPacketHeadT
{
    struct
    {
        int len;
        unsigned int when;
    } head;
    struct
    {
        unsigned int seq;
        unsigned int ack;
        unsigned int cid;
    } body;
} RawUDPPacketHeadT;

/// Full packet (1272 bytes) as kept in the send and receive queues: the internal head (data length,
/// send/receive tick) and the body that goes on the wire (sequence, ack, up to 1256 bytes of data).
typedef struct RawUDPPacketT
{
    struct
    {
        int len;
        unsigned int when;
    } head;
    struct
    {
        unsigned int seq;
        unsigned int ack;
        unsigned char data[1256];
    } body;
} RawUDPPacketT;

/// CommUDP connection state (256 bytes; commudp.h declares it opaque): the CommRef interface first, the
/// list link, the (possibly shared) socket and peer address, the connection state and identifiers, the
/// receive and send ring buffers of fixed-width packet records with their sequence numbers, and the
/// tick, event and callback bookkeeping.
struct CommUDPRef
{
    CommRef common;
    CommUDPRef *link;
    SocketT *socket;
    struct sockaddr peeraddr;
    enum
    {
        DEAD = 0,
        IDLE = 1,
        CONN = 2,
        LIST = 3,
        OPEN = 4,
        CLOSE = 5
    } state;
    unsigned int connident;
    unsigned int clientident;
    int rcvwid;
    int rcvlen;
    int rcvinp;
    int rcvout;
    char *rcvbuf;
    unsigned int rcvseq;
    unsigned int urcvseq;
    unsigned int rcvack;
    int rcvuna;
    int sndwid;
    int sndlen;
    int sndinp;
    int sndout;
    int sndnxt;
    char *sndbuf;
    unsigned int sndseq;
    unsigned int usndseq;
    unsigned int snderr;
    unsigned int sendtick;
    unsigned int recvtick;
    unsigned int idletick;
    volatile int callback;
    unsigned int gotevent;
    void (*callproc)(void *, int);
};

// C gives the enumerators of the state enum above file scope; C++ scopes them inside CommUDPRef.
#ifdef __cplusplus
#define DEAD    CommUDPRef::DEAD
#define IDLE    CommUDPRef::IDLE
#define CONN    CommUDPRef::CONN
#define LIST    CommUDPRef::LIST
#define OPEN    CommUDPRef::OPEN
#define CLOSE   CommUDPRef::CLOSE
#endif

/*** Variables ********************************************************************************/

//! packet type names for the handshake debug output
static const char *g_strConnNames[6] = { "RAW_PACKET_INVALID", "RAW_PACKET_INIT", "RAW_PACKET_CONN", "RAW_PACKET_DISC", "RAW_PACKET_NAK", "RAW_PACKET_POKE" };

//! socket events that found the module busy (handled by the next send)
static int g_missed;

//! serializes the socket event callback and sends
static NetCritT g_crit;

//! linked list of all connections
static CommUDPRef *g_link;

/*** Private Functions ************************************************************************/

/**
  \brief Store the peer address and port (from the packet source) and the local address and port
         (from the socket binding) in the common reference.
  \param ref  Connection state.
  \param sin  Address the peer sent from.
*/
// 0x83A75CA8
static void _CommUDPSetAddrInfo(CommUDPRef *ref, struct sockaddr *sin)
{
    struct sockaddr SockAddr;

    // save peer addr/port info in common ref
    ref->common.peerip = SockaddrInGetAddr(sin);
    ref->common.peerport = SockaddrInGetPort(sin);

    // save host addr/port info in common ref
    SocketInfo(ref->socket, 'bind', 0, &SockAddr, sizeof(SockAddr));
    ref->common.hostip = SocketGetLocalAddr();
    ref->common.hostport = SockaddrInGetPort(&SockAddr);

    NetPrintfCode("commudp: peer=%s:%d ", SocketInAddrGetText(ref->common.peerip), ref->common.peerport);
    NetPrintfCode("commudp: host=%s:%d\n", SocketInAddrGetText(ref->common.hostip), ref->common.hostport);
}

/**
  \brief Set the connection socket, here and in the common reference.
  \param pRef     Connection state.
  \param pSocket  Socket (NULL for none).
*/
// 0x83A73550
static void _CommUDPSetSocket(CommUDPRef *pRef, SocketT *pSocket)
{
    pRef->socket = pSocket;
    pRef->common.sockptr = pSocket;
}

/**
  \brief Set connident to the hash of the connection identifier, the text after '#' in the address
         string, if there is one.
  \param ref       Connection state.
  \param pStrConn  Address string passed to CommUDPListen or CommUDPConnect.
*/
// 0x83A76AD0
static void _CommUDPSetConnID(CommUDPRef *ref, const char *pStrConn)
{
    const char *pConnID = strchr(pStrConn, '#');
    if (pConnID != NULL)
    {
        ref->connident = NetHash(pConnID+1);
    }
}

/**
  \brief Reset the transfer state: empty queues and initial sequence numbers.
  \param ref  Connection state.
*/
// 0x83A76D58
static void _CommUDPResetTransfer(CommUDPRef *ref)
{
    // reset the send queue
    ref->sndinp = 0;
    ref->sndout = 0;
    ref->sndnxt = 0;
    // reset the sequence numbers
    ref->sndseq = RAW_PACKET_DATA;
    ref->usndseq = RAW_PACKET_UNREL;
    // reset the receive queue
    ref->rcvinp = 0;
    ref->rcvout = 0;
    // reset the expected sequence numbers
    ref->rcvseq = RAW_PACKET_DATA;
    ref->urcvseq = RAW_PACKET_UNREL;
    // no unacked data
    ref->rcvuna = 0;
    // make sendtick really old (in protocol terms)
    ref->sendtick = NetTick()-5000;
    // recvtick must be older than tick because the first packet that arrives may come in moments before
    // this initialization takes place and without this adjustment code can compute an elapsed receive time
    // of 0xffffffff
    ref->recvtick = NetTick()-5000;
}

/**
  \brief Compute the bandwidth overhead of a packet beyond its UDP payload.
  \param ref     Connection state.
  \param pktlen  UDP payload size.
  \return        Overhead in bytes: IP and UDP headers plus the Xbox 360 secure network (VDP over IPsec)
                 port, padding and header bytes.
*/
// 0x83A73A28
static int _CommUDPOverhead(CommUDPRef *ref, int pktlen)
{
    // start with basic IP+UDP header size
    int overhead = 28;

    // ports other than the default 1000 are sent along: 2 bytes if both are in the compressed range
    // 1001-1254, else 4 bytes
    if ((ref->common.hostport == 1000) && (ref->common.peerport == 1000))
    {
        // both ports default: nothing extra
    }
    else if ((ref->common.hostport > 1000) && (ref->common.hostport < 1255) && (ref->common.peerport > 1000) && (ref->common.peerport < 1255))
    {
        overhead += 2;
    }
    else
    {
        overhead += 4;
    }

    // payload padded to a multiple of 8 bytes, plus 16 bytes of security header and trailer
    overhead += (8 - (pktlen % 8)) % 8 + 16;
    return(overhead);
}

/**
  \brief Send a packet to the peer (sequence and ack in network order on the wire, host order again
         after) and update the send statistics.
  \param ref       Connection state.
  \param packet    Packet to send (head.len bytes of data).
  \param peeraddr  Address to send to.
  \param currtick  Current tick.
  \return          Bytes sent, or -1 on error (snderr holds the socket result).
*/
// 0x83A738A0
static int _CommUDPWrite(CommUDPRef *ref, RawUDPPacketT *packet, struct sockaddr *peeraddr, unsigned int currtick)
{
    int err;
    int len;

    // figure full packet length (seq/ack fields + variable data)
    len = sizeof(packet->body)-sizeof(packet->body.data)+packet->head.len;

    // translate seq and ack to network order for send
    packet->body.seq = SocketHtonl(packet->body.seq);
    packet->body.ack = SocketHtonl(packet->body.ack);

    // send the packet
    err = SocketSendto(ref->socket, (char *)&packet->body, len, 0, peeraddr, sizeof(*peeraddr));

    // translate seq and ack back to host order
    packet->body.seq = SocketNtohl(packet->body.seq);
    packet->body.ack = SocketNtohl(packet->body.ack);

    // check for success
    if (err == len)
    {
        // update last send time
        ref->sendtick = currtick;
        // do stats
        ref->common.datasent += len;
        ref->common.packsent += 1;
        ref->common.overhead += _CommUDPOverhead(ref, len);
        // a reliable packet carries an up to date ack, so the unacked data count starts over
        if (packet->body.seq >= RAW_PACKET_DATA)
        {
            ref->rcvuna = 0;
        }
    }
    else
    {
        NetPrintfCode("commudp: SocketSendto() returned %d\n", err);
        ref->snderr = err;
        err = -1;
    }
    return(err);
}

/**
  \brief Close the connection (sends a DISC packet if it is open).
  \param ref       Connection state.
  \param currtick  Current tick.
  \return          Zero.
*/
// 0x83A73788
static int _CommUDPClose(CommUDPRef *ref, unsigned int currtick)
{
    RawUDPPacketHeadT packet;

    // if we're open, shut down connection
    if (ref->state == OPEN)
    {
        // see if any output data pending
        if (ref->sndnxt != ref->sndinp)
        {
            NetPrintfCode("commudp: unsent data pending\n");
        }
        else if (ref->sndout != ref->sndinp)
        {
            NetPrintfCode("commudp: unacked data pending\n");
        }

        // send a disconnect message
        packet.head.len = 0;
        packet.body.seq = RAW_PACKET_DISC;
        packet.body.ack = ref->connident;
        _CommUDPWrite(ref, (RawUDPPacketT *)&packet, &ref->peeraddr, currtick);
    }

    // set to disconnect state
    NetPrintfCode("commudp: closed connection\n");
    ref->connident = 0;
    ref->state = CLOSE;
    return(0);
}

/**
  \brief Process a setup/teardown packet (INIT, POKE, CONN or DISC) from the peer.
  \param ref       Connection state.
  \param packet    Received packet.
  \param sin       Address the packet came from.
  \param currtick  Current tick.
*/
// 0x83A75A90
static void _CommUDPProcessSetup(CommUDPRef *ref, const RawUDPPacketT *packet, struct sockaddr *sin, unsigned int currtick)
{
    // make sure the session identifier matches
    if (packet->body.ack != ref->connident)
    {
        NetPrintfCode("commudp: warning - connident mismatch (expected=0x%08x got=0x%08x)\n", ref->connident, packet->body.ack);
        // an init packet with a different session identifier indicates that the old session has closed
        if (packet->body.seq == RAW_PACKET_INIT)
        {
            ref->state = CLOSE;
        }
        return;
    }

    // update valid receive time -- must put into past to avoid race condition
    ref->recvtick = currtick-1000;

    // response to connection/poke query
    if ((packet->body.seq == RAW_PACKET_INIT) || (packet->body.seq == RAW_PACKET_POKE))
    {
        RawUDPPacketHeadT connpacket;

        // set host/peer addr/port info
        _CommUDPSetAddrInfo(ref, sin);

        // send CONN in response to INIT/POKE
        NetPrintfCode("commudp: sending CONN packet to %s:%d connident=0x%08x\n", SocketInAddrGetText(SockaddrInGetAddr(&ref->peeraddr)),
            SockaddrInGetPort(&ref->peeraddr), ref->connident);
        connpacket.head.len = 0;
        connpacket.body.seq = RAW_PACKET_CONN;
        connpacket.body.ack = ref->connident;
        _CommUDPWrite(ref, (RawUDPPacketT *)&connpacket, &ref->peeraddr, currtick);
        return;
    }

    // response to a connect confirmation
    if (packet->body.seq == RAW_PACKET_CONN)
    {
        // change to open if not already there
        if (ref->state == CONN)
        {
            // set host/peer addr/port info
            _CommUDPSetAddrInfo(ref, sin);
            ref->state = OPEN;
        }
        return;
    }

    // response to disconnect message
    if (packet->body.seq == RAW_PACKET_DISC)
    {
        // close the connection
        if (ref->state == OPEN)
        {
            ref->state = CLOSE;
        }
        NetPrintfCode("commudp: received DISC packet\n");
    }
}

/**
  \brief Send an INIT packet (with the client id) to the peer to initiate a connection.
  \param ref       Connection state.
  \param currtick  Current tick.
*/
// 0x83A75E08
static void _CommUDPProcessInit(CommUDPRef *ref, unsigned int currtick)
{
    RawUDPPacketHeadT packet;

    // send INIT to peer
    NetPrintfCode("commudp: sending INIT packet to %s:%d connident=0x%08x clientident=0x%08x\n", SocketInAddrGetText(SockaddrInGetAddr(&ref->peeraddr)),
        SockaddrInGetPort(&ref->peeraddr), ref->connident, ref->clientident);
    packet.head.len = 4;
    packet.body.seq = RAW_PACKET_INIT;
    packet.body.ack = ref->connident;
    packet.body.cid = SocketHtonl(ref->clientident);
    _CommUDPWrite(ref, (RawUDPPacketT *)&packet, &ref->peeraddr, currtick);
}

/**
  \brief Send queued data as far as the unacked limit allows: each packet sent combines up to 8 new
         packets (the oldest goes first, the others follow with a trailing length byte each) and, while
         room is left, redundant copies of already sent ones.
  \param ref       Connection state.
  \param currtick  Current tick.
*/
// 0x83A744E0
static void _CommUDPProcessOutput(CommUDPRef *ref, unsigned int currtick)
{
    int index;
    int count;
    int tlimit = UNACK_LIMIT;
    int plimit = 512;
    static RawUDPPacketT multi;
    RawUDPPacketT *buffer;
    static unsigned int mlimit = 0x20000000;

    // figure unacked data length
    for (index = ref->sndout; index != ref->sndnxt; index = (index+ref->sndwid)%ref->sndlen)
    {
        buffer = (RawUDPPacketT *)&ref->sndbuf[index];
        // count down the limit
        tlimit -= buffer->head.len;
    }

    // allow a minimum send rate (256 bytes per 250 ms)
    if ((tlimit < 256) && (currtick-ref->sendtick > 250))
    {
        tlimit = 256;
    }

    // send as much data as limit allows
    while (tlimit > 0)
    {
        // limit size of forward packet consolidation
        plimit = SocketInfo(NULL, 'maxp', 0, NULL, 0) - sizeof(multi.body) + sizeof(multi.body.data);
        if (plimit > tlimit)
        {
            plimit = tlimit;
        }

        // attempt forward consolidation of packets
        for (count = 0; (count < 8) && (plimit > 0) && (ref->sndnxt != ref->sndinp); ++count)
        {
            buffer = (RawUDPPacketT *)&ref->sndbuf[ref->sndnxt];
            // the data plus its length byte
            plimit -= buffer->head.len+1;
            // if not the first packet, then we must be careful about size
            if ((count > 0) && (plimit <= 0))
            {
                break;
            }
            ref->sndnxt = (ref->sndnxt+ref->sndwid)%ref->sndlen;
            // a packet too large for the one-byte length must be the last one taken (the first sent)
            if (buffer->head.len > SUBPACKET_LIMIT)
            {
                ++count;
                break;
            }
        }
        if (count == 0)
        {
            break;
        }

        // setup main packet
        index = (ref->sndnxt+ref->sndlen-ref->sndwid)%ref->sndlen;
        buffer = (RawUDPPacketT *)&ref->sndbuf[index];
        memcpy(&multi, buffer, sizeof(buffer->head)+8+buffer->head.len);

        // add in required preceding packets
        for (count -= 1; count > 0; --count)
        {
            // move to preceding packet
            index = (index+ref->sndlen-ref->sndwid)%ref->sndlen;
            buffer = (RawUDPPacketT *)&ref->sndbuf[index];
            // if they want a callback, do it now
            if (ref->common.SendCallback != NULL)
            {
                ref->common.SendCallback((CommRef *)ref, buffer->body.data, buffer->head.len, 0);
            }
            // combine the packets: data, then its length byte
            multi.body.seq += COMMUDP_SEQ_MULTI_INC;
            memcpy(multi.body.data+multi.head.len, buffer->body.data, buffer->head.len);
            multi.head.len += buffer->head.len;
            multi.body.data[multi.head.len++] = (unsigned char)buffer->head.len;
        }

        // add in optional redundant packets
        while ((index != ref->sndout) && (multi.body.seq <= mlimit))
        {
            // move to preceding packet
            index = (index+ref->sndlen-ref->sndwid)%ref->sndlen;
            buffer = (RawUDPPacketT *)&ref->sndbuf[index];
            // see if combined length would be a problem
            if (multi.head.len+buffer->head.len > REDUNDANT_LIMIT)
            {
                break;
            }
            // if they want a callback, do it now
            if (ref->common.SendCallback != NULL)
            {
                ref->common.SendCallback((CommRef *)ref, buffer->body.data, buffer->head.len, 0);
            }
            // combine the packets
            multi.body.seq += COMMUDP_SEQ_MULTI_INC;
            memcpy(multi.body.data+multi.head.len, buffer->body.data, buffer->head.len);
            multi.head.len += buffer->head.len;
            multi.body.data[multi.head.len++] = (unsigned char)buffer->head.len;
        }

        // adjust the max redundancy: back to one extra packet once everything unacked went along,
        // else allow twice as many next time (up to 15)
        if (index == ref->sndout)
        {
            mlimit = 0x20000000;
        }
        else
        {
            mlimit = (mlimit < 0x80000000 ? mlimit*2 : 0xf0000000);
        }

        // update the ack value (one less than one we are waiting for)
        ref->rcvack = ref->rcvseq;
        multi.body.ack = ref->rcvack-1;

        // go ahead and send the packet
        if (_CommUDPWrite(ref, &multi, &ref->peeraddr, currtick) < 0)
        {
            break;
        }

        // count the bandwidth for this packet
        tlimit -= multi.head.len;
    }
}

/**
  \brief Perform flow control based on the ack of a received packet: drop the acked packets from the
         send queue; a NAK also restarts sending at the first unacked packet.
  \param ref       Connection state.
  \param packet    Received packet header.
  \param currtick  Current tick.
*/
// 0x83A75F18
static void _CommUDPProcessFlow(CommUDPRef *ref, RawUDPPacketHeadT *packet, unsigned int currtick)
{
    int nak;
    unsigned int ack;

    // grab the ack point and nak flag (a NAK carries the sequence number it waits for)
    nak = (packet->body.seq == RAW_PACKET_NAK);
    ack = (nak ? packet->body.ack-1 : packet->body.ack);

    // advance ack point
    while (ref->sndout != ref->sndinp)
    {
        RawUDPPacketT *buffer = (RawUDPPacketT *)&ref->sndbuf[ref->sndout];
        // see if this packet has been acked
        if (ack < buffer->body.seq)
        {
            break;
        }
        // if about to send this packet, skip to next
        if (ref->sndnxt == ref->sndout)
        {
            ref->sndnxt = (ref->sndnxt+ref->sndwid)%ref->sndlen;
        }
        // remove the packet from the queue
        ref->sndout = (ref->sndout+ref->sndwid)%ref->sndlen;
    }

    // reset send point for nak
    if (nak)
    {
        ref->sndnxt = ref->sndout;
        // immediate restart
        _CommUDPProcessOutput(ref, currtick);
    }
}

/**
  \brief Process a received data packet: queue it for the application, or answer a gap in the
         reliable sequence with a NAK.
  \param ref       Connection state.
  \param packet    Packet header (sequence, ack, data length).
  \param data      Packet data.
  \param currtick  Current tick.
  \return          -1 nak sent, 0 old (or empty) packet, 1 new packet queued, 2 input buffer full.
*/
// 0x83A760B8
static int _CommUDPProcessInput(CommUDPRef *ref, RawUDPPacketHeadT *packet, unsigned char *data, unsigned int currtick)
{
    RawUDPPacketT *buffer;

    // make sure there is room in the input buffer
    if ((ref->rcvinp+ref->rcvwid)%ref->rcvlen == ref->rcvout)
    {
        NetPrintfCode("commudp: input buffer overflow\n");
        return(2);
    }

    if ((packet->body.seq >= RAW_PACKET_UNREL) && (packet->body.seq < RAW_PACKET_DATA))
    {
        // unreliable packet: count the packets skipped since the last one
        int queuepos;
        int pktsfree;
        int delta;

        queuepos = (ref->rcvinp+ref->rcvlen-ref->rcvout)%ref->rcvlen;
        pktsfree = (ref->rcvlen-queuepos)/ref->rcvwid;
        delta = (packet->body.seq-ref->urcvseq) & (RAW_PACKET_UNREL-1);
        if ((packet->body.seq > ref->urcvseq) || (delta < 32))
        {
            ref->common.packlost += delta;
        }

        // the unreliable sequence wraps within RAW_PACKET_UNREL..RAW_PACKET_DATA-1
        ref->urcvseq = packet->body.seq+1;
        if (ref->urcvseq >= RAW_PACKET_DATA)
        {
            ref->urcvseq = ref->urcvseq-RAW_PACKET_DATA+RAW_PACKET_UNREL;
        }

        // keep a few slots free for reliable data
        if (pktsfree <= 4)
        {
            return(2);
        }
    }
    else
    {
        // ignore old packets
        if (packet->body.seq < ref->rcvseq)
        {
            return(0);
        }

        // a packet was lost: ask for it again
        if (packet->body.seq > ref->rcvseq)
        {
            ref->common.packlost += packet->body.seq-ref->rcvseq;
            packet->body.seq = RAW_PACKET_NAK;
            packet->body.ack = ref->rcvseq;
            packet->head.len = 0;
            _CommUDPWrite(ref, (RawUDPPacketT *)packet, &ref->peeraddr, currtick);
            return(-1);
        }

        // a keepalive has no data to queue
        if (packet->head.len == 0)
        {
            return(0);
        }
    }

    // queue the packet: header, then data
    buffer = (RawUDPPacketT *)&ref->rcvbuf[ref->rcvinp];
    memcpy(buffer, packet, sizeof(*packet));
    memcpy(buffer->body.data, data, packet->head.len);
    ref->callback += 1;
    ref->rcvinp = (ref->rcvinp+ref->rcvwid)%ref->rcvlen;

    // advance the reliable sequence and count the unacked bytes
    if (packet->body.seq >= RAW_PACKET_DATA)
    {
        ref->rcvseq += 1;
        ref->rcvuna += buffer->head.len;
    }

    // signal the data arrival
    ref->gotevent |= 1;
    if (ref->common.RecvCallback != NULL)
    {
        ref->common.RecvCallback((CommRef *)ref, buffer->body.data, buffer->head.len, buffer->head.when);
    }
    ref->callback -= 1;
    return(1);
}

/**
  \brief Send a POKE packet (with the client id) to the peer to open the way through its firewall.
  \param ref       Connection state.
  \param currtick  Current tick.
*/
// 0x83A764B0
static void _CommUDPProcessPoke(CommUDPRef *ref, unsigned int currtick)
{
    RawUDPPacketHeadT packet;

    // send POKE to peer
    NetPrintfCode("commudp: sending POKE packet to %s:%d connident=0x%08x clientident=0x%08x\n", SocketInAddrGetText(SockaddrInGetAddr(&ref->peeraddr)),
        SockaddrInGetPort(&ref->peeraddr), ref->connident, ref->clientident);
    packet.head.len = 4;
    packet.body.seq = RAW_PACKET_POKE;
    packet.body.ack = ref->connident;
    packet.body.cid = SocketHtonl(ref->clientident);
    _CommUDPWrite(ref, (RawUDPPacketT *)&packet, &ref->peeraddr, currtick);
}

/**
  \brief Send a keepalive: the most recent unacked packet again if everything was sent, else an
         empty packet with the current ack.
  \param ref       Connection state.
  \param currtick  Current tick.
*/
// 0x83A765C0
static void _CommUDPProcessAlive(CommUDPRef *ref, unsigned int currtick)
{
    RawUDPPacketHeadT packet;

    // see if we should resend most recent packet
    if ((ref->sndout != ref->sndinp) && (ref->sndnxt == ref->sndinp))
    {
        // this should result in a multi-send
        ref->sndnxt = (ref->sndnxt+ref->sndlen-ref->sndwid)%ref->sndlen;
        _CommUDPProcessOutput(ref, currtick);
        return;
    }

    // set our packet number
    packet.body.seq = ref->sndseq;
    // acknowledge packet prior to one we are waiting for
    ref->rcvack = ref->rcvseq;
    packet.body.ack = ref->rcvack-1;
    // no data means keepalive
    packet.head.len = 0;
    _CommUDPWrite(ref, (RawUDPPacketT *)&packet, &ref->peeraddr, currtick);
}

/**
  \brief Send the queued packets that were not sent yet (before closing).
  \param ref       Connection state.
  \param limit     Unused (callers pass 200).
  \param currtick  Current tick.
  \return          Number of packets in the send queue.
*/
// 0x83A73B28
static unsigned int _CommUDPFlush(CommUDPRef *ref, unsigned int limit, unsigned int currtick)
{
    int iNumPackets;
    int index;
    RawUDPPacketT *buffer;

    iNumPackets = ((ref->sndinp+ref->sndlen-ref->sndout)%ref->sndlen)/ref->sndwid;
    NetPrintfCode("commudp: flushing %d packets in send queue\n", iNumPackets);
    for (index = ref->sndout; index != ref->sndnxt; index = (index+ref->sndwid)%ref->sndlen)
    {
        buffer = (RawUDPPacketT *)&ref->sndbuf[index];
        _CommUDPWrite(ref, buffer, &ref->peeraddr, currtick);
    }
    return(iNumPackets);
}

/**
  \brief Receive at most one packet (from the first socket that has one) and run every connection:
         packet processing, connect retries, output, timeouts, firewall pokes, callbacks and keepalives;
         then handle connection packets no connection claimed (port mangling, listening ports).
  \param currtick  Current tick (refreshed per connection).
  \return          Number of packets received (0 or 1).
*/
// 0x83A74BC0
static int _CommUDPThreadData(unsigned int currtick)
{
    int len;
    int count = 0;
    CommUDPRef *ref;
    CommUDPRef *pListen = NULL;
    struct sockaddr sin;
    static RawUDPPacketT packet;
    SocketT *pSocket;
    unsigned int connidentmatch;

    // init sockaddr (else unused bytes cause mismatch during ident)
    memset(&sin, 0, sizeof(sin));

    // scan sockets for incoming packet
    packet.head.len = -1;
    pSocket = NULL;
    for (ref = g_link; ref != NULL; ref = ref->link)
    {
        // make sure we need to scan this one
        if ((ref->socket != NULL) && (ref->socket != pSocket))
        {
            // see if data is pending
            pSocket = ref->socket;
            len = sizeof(sin);
            len = SocketRecvfrom(pSocket, (char *)&packet.body, sizeof(packet.body), 0, &sin, &len);
            if (len > 0)
            {
                // get length and timestamp the packet
                packet.head.len = len-(sizeof(packet.body)-sizeof(packet.body.data));
                packet.head.when = SockaddrInGetMisc(&sin);
                // translate seq and ack to host order
                packet.body.seq = SocketNtohl(packet.body.seq);
                packet.body.ack = SocketNtohl(packet.body.ack);
                if ((packet.body.seq == RAW_PACKET_CONN) || (packet.body.seq == RAW_PACKET_INIT) || (packet.body.seq == RAW_PACKET_POKE))
                {
                    NetPrintfCode("commudp: got %s connident=0x%08x len=%d\n", g_strConnNames[packet.body.seq], packet.body.ack, packet.head.len);
                }
                // count the packet
                ++count;
                break;
            }
        }
    }

    // walk port list and handle processing
    for (ref = g_link; ref != NULL; ref = ref->link)
    {
        // get latest tick
        currtick = NetTick();

        // identify port to handle connection request
        if ((pListen == NULL) && (pSocket == ref->socket) && (ref->state == LIST) && (packet.head.len >= 0) &&
            ((packet.body.seq == RAW_PACKET_INIT) || (packet.body.seq == RAW_PACKET_CONN)) && (ref->connident == packet.body.ack))
        {
            pListen = ref;
        }

        // if this is an INIT or POKE, make sure the connident matches
        connidentmatch = ((packet.body.seq == RAW_PACKET_INIT) || (packet.body.seq == RAW_PACKET_POKE)) ? (packet.body.ack == ref->connident) : 1;

        // see if packet belongs to someone
        if ((packet.head.len >= 0) && (ref->state != LIST) && (ref->state != CLOSE) && (pSocket == ref->socket) &&
            (SockaddrCompare(&ref->peeraddr, &sin) == 0) && (connidentmatch))
        {
            // do stats
            ref->common.datarcvd += packet.head.len;
            ref->common.packrcvd += 1;

            // transition to open state if we're getting data from peer
            if ((ref->state == CONN) && ((packet.body.seq == RAW_PACKET_UNREL) || (packet.body.seq == RAW_PACKET_DATA)))
            {
                NetPrintfCode("commudp: transitioning to OPEN state due to received data from peer\n");
                ref->state = OPEN;
            }

            // process an incoming packet
            if ((packet.body.seq == RAW_PACKET_INIT) || (packet.body.seq == RAW_PACKET_POKE) ||
                (packet.body.seq == RAW_PACKET_CONN) || (packet.body.seq == RAW_PACKET_DISC))
            {
                // handle connection setup/teardown
                _CommUDPProcessSetup(ref, &packet, &sin, currtick);
            }
            else if (ref->state != OPEN)
            {
                // ignore the packet
                continue;
            }
            else if (packet.body.seq == RAW_PACKET_NAK)
            {
                // remember we got something
                ref->recvtick = packet.head.when;
                // resend the missing data
                _CommUDPProcessFlow(ref, (RawUDPPacketHeadT *)&packet, currtick);
            }
            else if (packet.body.seq > COMMUDP_SEQ_MULTI_INC)
            {
                // multi-packet: the last data is the oldest packet, the ones before it follow with a
                // trailing length byte each, so they are taken apart from the end
                RawUDPPacketHeadT multi;
                unsigned int oldseq = ref->rcvseq;
                int count2 = packet.body.seq >> COMMUDP_SEQ_MULTI_SHIFT;

                multi.head.when = packet.head.when;
                multi.body.seq = (packet.body.seq & COMMUDP_SEQ_MASK) - count2;
                multi.body.ack = packet.body.ack;

                // remember we got something
                ref->recvtick = packet.head.when;

                // process all the packets
                for (; count2 >= 0; --count2)
                {
                    if (count2 > 0)
                    {
                        multi.head.len = packet.body.data[--packet.head.len];
                    }
                    else
                    {
                        multi.head.len = packet.head.len;
                    }
                    packet.head.len -= multi.head.len;
                    // process the ack info
                    _CommUDPProcessFlow(ref, &multi, currtick);
                    // process the input data and check for missing data (nak)
                    // (if nak, stop processing so we only send one nak packet)
                    if (_CommUDPProcessInput(ref, &multi, packet.body.data+packet.head.len, currtick) < 0)
                    {
                        count2 = 0;
                    }
                    // see if a redundant packet saved a lost one
                    if ((count2 > 0) && (oldseq != ref->rcvseq))
                    {
                        oldseq = ref->rcvseq;
                    }
                    // advance the packet sequence number
                    multi.body.seq += 1;
                }
            }
            else
            {
                // remember we got something
                ref->recvtick = packet.head.when;
                // process the ack info
                _CommUDPProcessFlow(ref, (RawUDPPacketHeadT *)&packet, currtick);
                // save the data
                _CommUDPProcessInput(ref, (RawUDPPacketHeadT *)&packet, packet.body.data, currtick);
            }

            // mark packet as processed
            packet.head.len = -1;
        }

        // see if we are trying to connect
        if ((ref->state == CONN) && (currtick-ref->sendtick > 1000))
        {
            _CommUDPProcessInit(ref, currtick);
        }

        // see if any output for this port
        if ((ref->state == OPEN) && (ref->sndnxt != ref->sndinp))
        {
            _CommUDPProcessOutput(ref, currtick);
        }

        // check for connection timeout
        if ((ref->state == OPEN) && (currtick-ref->recvtick > 120*1000) && (currtick-ref->sendtick < 2000))
        {
            NetPrintfCode("commudp: closing connection due to timeout\n");
            NetPrintfCode("commudp: tick=%d, rtick=%d, stick=%d\n", currtick, ref->recvtick, ref->sendtick);
            _CommUDPClose(ref, currtick);
        }

        // check for unreachable host
        if ((ref->snderr == SOCKERR_UNREACH) && ((ref->state == OPEN) || (ref->state == CONN) || (ref->state == LIST)))
        {
            NetPrintfCode("commudp: closing connection as host is unreachable\n");
            NetPrintfCode("commudp: tick=%d, rtick=%d, stick=%d\n", currtick, ref->recvtick, ref->sendtick);
            _CommUDPClose(ref, currtick);
            ref->snderr = 0;
        }

        // see if we should run the penetrator
        if ((ref->state == LIST) && (ref->peeraddr.sa_family == AF_INET) && (currtick > ref->sendtick+PENETRATE_RATE))
        {
            // penetrate the firewall
            _CommUDPProcessPoke(ref, currtick);
        }

        // see if callback needs an idle tick
        if ((ref->gotevent == 0) && (currtick > ref->idletick+250))
        {
            ref->idletick = currtick;
            ref->gotevent |= 4;
        }

        // do callback if needed
        if ((ref->callback == 0) && (ref->gotevent != 0))
        {
            // limit callback access
            ref->callback += 1;
            // callback the handler
            if (ref->callproc != NULL)
            {
                ref->callproc(ref, ref->gotevent);
            }
            // limit callback access
            ref->callback -= 1;
            // reset event count
            ref->gotevent = 0;
        }

        // see if we need a keepalive; do this after callback since callback often generates a packet send
        // that eliminates the need for the idle packet
        if ((ref->state == OPEN) && (ref->sndnxt == ref->sndinp))
        {
            unsigned int timeout = currtick-ref->sendtick;
            if (((timeout > BUSY_KEEPALIVE) && (ref->rcvack != ref->rcvseq)) ||
                ((timeout > BUSY_KEEPALIVE) && (ref->sndinp != ref->sndout)) ||
                (timeout > IDLE_KEEPALIVE) ||
                (ref->rcvuna >= UNACK_LIMIT))
            {
                // force reset of unack count just in case
                ref->rcvuna = 0;
                // send a keepalive
                _CommUDPProcessAlive(ref, currtick);
            }
        }
    }

    // check for unclaimed connection packet (port mangling)
    if ((packet.head.len >= 0) && (sin.sa_family == AF_INET) &&
        ((packet.body.seq == RAW_PACKET_POKE) || (packet.body.seq == RAW_PACKET_INIT) || (packet.body.seq == RAW_PACKET_CONN)))
    {
        unsigned int bIgnored = FALSE;

        NetPrintfCode("commudp: received %s packet from %s:%d\n", g_strConnNames[packet.body.seq], SocketInAddrGetText(SockaddrInGetAddr(&sin)), SockaddrInGetPort(&sin));

        // look for matching reference
        for (ref = g_link; ref != NULL; ref = ref->link)
        {
            if (((ref->state == CONN) || (ref->state == LIST)) && (ref->peeraddr.sa_family == AF_INET))
            {
                if (ref->connident == packet.body.ack)
                {
                    // see if they are trying to connect to poke source but port is mangled
                    if ((pSocket == ref->socket) && (SockaddrInGetAddr(&ref->peeraddr) == SockaddrInGetAddr(&sin)) && (SockaddrInGetPort(&ref->peeraddr) != SockaddrInGetPort(&sin)))
                    {
                        // assume poke source is masq, change port number to correspond
                        NetPrintfCode("commudp: changing peer to %s:%d ", SocketInAddrGetText(SockaddrInGetAddr(&sin)), SockaddrInGetPort(&sin));
                        NetPrintfCode("(was expecting %s:%d)\n", SocketInAddrGetText(SockaddrInGetAddr(&ref->peeraddr)), SockaddrInGetPort(&ref->peeraddr));
                        memcpy(&ref->peeraddr, &sin, sizeof(ref->peeraddr));
                    }
                    break;
                }
                else
                {
                    // remember we ignored a packet with non-matching connident
                    bIgnored = TRUE;
                }
            }
        }
        if ((ref == NULL) && (bIgnored == TRUE))
        {
            NetPrintfCode("commudp: ignoring %s packet with connident 0x%08x\n", g_strConnNames[packet.body.seq], packet.body.ack);
        }
    }

    // see if this was an initial connection request
    if ((pListen != NULL) && (packet.head.len >= 0) && ((packet.body.seq == RAW_PACKET_INIT) || (packet.body.seq == RAW_PACKET_CONN)))
    {
        int iPeerAddr = SockaddrInGetAddr(&pListen->peeraddr);
        ref = pListen;
        if ((ref->connident == packet.body.ack) && ((iPeerAddr == 0) || (iPeerAddr == SockaddrInGetAddr(&sin))))
        {
            NetPrintfCode("commudp: transitioning to CONN state after receiving %s packet\n", g_strConnNames[packet.body.seq]);
            // change to connecting state
            ref->state = CONN;
            // if we were listening without a peer address, set it now
            if (iPeerAddr == 0)
            {
                memcpy(&ref->peeraddr, &sin, sizeof(ref->peeraddr));
            }
            // process init packet
            _CommUDPProcessSetup(ref, &packet, &sin, currtick);
        }
    }
    return(count);
}

/**
  \brief Socket receive callback: process the pending packets, or count the event as missed if a
         send holds the module (CommUDPSend then processes them).
  \param sock   Socket with data.
  \param flags  Event flags.
  \param ref    Unused callback reference.
  \return       Zero.
*/
// 0x83A76E10
static int _CommUDPEvent(SocketT *sock, int flags, void *_ref)
{
    // see if we have exclusive access
    if (NetCritTry(&g_crit))
    {
        unsigned int currtick = NetTick();
        // process data as long as we get something
        while (_CommUDPThreadData(currtick) > 0)
        {
        }
        g_missed = 0;
        // free access
        NetCritLeave(&g_crit);
    }
    else
    {
        g_missed += 1;
    }
    return(0);
}

/**
  \brief Add a connection to the global list (the first one creates the critical section).
  \param ref  Connection state.
*/
// 0x83A73590
static void _CommUDPEnlistRef(CommUDPRef *ref)
{
    // if first ref, init global critical section
    if (g_link == NULL)
    {
        NetCritInit(&g_crit, "commudp-global");
        g_missed = 0;
    }

    // add to linked list of ports
    NetCritEnter(&g_crit);
    ref->link = g_link;
    g_link = ref;
    NetCritLeave(&g_crit);
}

/**
  \brief Remove a connection from the global list.
  \param ref  Connection state.
*/
// 0x83A73C80
static void _CommUDPDelistRef(CommUDPRef *ref)
{
    CommUDPRef **link;

    // remove from linked list of ports
    NetCritEnter(&g_crit);
    for (link = &g_link; *link != ref; link = &(*link)->link)
    {
    }
    *link = ref->link;
    NetCritLeave(&g_crit);
}

/*** Public Functions *************************************************************************/

/**
  \brief Construct a CommUDP connection (in the current memory group) and add it to the module list.
  \param maxwid  Largest packet the application sends or receives.
  \param maxinp  Number of packets the receive queue holds.
  \param maxout  Number of packets the send queue holds.
  \return        Connection state, or NULL if the allocation failed.
*/
// 0x83A73290
CommUDPRef *CommUDPConstruct(int maxwid, int maxinp, int maxout)
{
    CommUDPRef *ref;
    int iMemGroup;

    // query current memory group
    iMemGroup = DirtyMemGroupQuery();

    // allocate class storage
    ref = (CommUDPRef *)DirtyMemAlloc(sizeof(*ref), COMMUDP_MEMID, iMemGroup);
    if (ref == NULL)
    {
        return(NULL);
    }
    memset(ref, 0, sizeof(*ref));
    ref->common.memgroup = iMemGroup;

    // initialize the callback routines
    ref->common.Construct = (CommRef *(*)(int, int, int))CommUDPConstruct;
    ref->common.Destroy = (void (*)(CommRef *))CommUDPDestroy;
    ref->common.Resolve = (int (*)(CommRef *, const char *, char *, int, char))CommUDPResolve;
    ref->common.Unresolve = (void (*)(CommRef *))CommUDPUnresolve;
    ref->common.Listen = (int (*)(CommRef *, const char *))CommUDPListen;
    ref->common.Unlisten = (int (*)(CommRef *))CommUDPUnlisten;
    ref->common.Connect = (int (*)(CommRef *, const char *))CommUDPConnect;
    ref->common.Unconnect = (int (*)(CommRef *))CommUDPUnconnect;
    ref->common.Callback = (void (*)(CommRef *, void (*)(CommRef *, int)))CommUDPCallback;
    ref->common.Control = (int (*)(CommRef *, int, int, void *))CommUDPControl;
    ref->common.Status = (int (*)(CommRef *))CommUDPStatus;
    ref->common.Tick = (unsigned int (*)(CommRef *))CommUDPTick;
    ref->common.Send = (int (*)(CommRef *, const void *, int, unsigned int))CommUDPSend;
    ref->common.Peek = (int (*)(CommRef *, void *, int, unsigned int *))CommUDPPeek;
    ref->common.Recv = (int (*)(CommRef *, void *, int, unsigned int *))CommUDPRecv;

    // remember max packet width
    ref->common.maxwid = maxwid;
    ref->common.maxinp = maxinp;
    ref->common.maxout = maxout;

    // allocate the buffers: records of packet header plus maxwid data bytes, rounded up to 4 bytes
    ref->rcvwid = sizeof(RawUDPPacketT)-sizeof(((RawUDPPacketT *)0)->body.data)+maxwid;
    ref->rcvwid = (ref->rcvwid+3) & 0x7ffc;
    ref->rcvlen = ref->rcvwid * maxinp;
    ref->rcvbuf = (char *)DirtyMemAlloc(ref->rcvlen, COMMUDP_MEMID, ref->common.memgroup);
    ref->sndwid = sizeof(RawUDPPacketT)-sizeof(((RawUDPPacketT *)0)->body.data)+maxwid;
    ref->sndwid = (ref->sndwid+3) & 0x7ffc;
    ref->sndlen = ref->sndwid * maxout;
    ref->sndbuf = (char *)DirtyMemAlloc(ref->sndlen, COMMUDP_MEMID, ref->common.memgroup);

    // reset the socket
    _CommUDPSetSocket(ref, NULL);

    // reset peer address
    memset(&ref->peeraddr, 0, sizeof(ref->peeraddr));

    // reset the state
    ref->state = IDLE;
    ref->connident = 0;

    // add to port list
    _CommUDPEnlistRef(ref);
    return(ref);
}

/**
  \brief Destroy a connection: flush unsent data, close it, close its socket unless another
         connection shares it, and free it.
  \param ref  Connection state.
*/
// 0x83A73628
void CommUDPDestroy(CommUDPRef *ref)
{
    CommUDPRef *find;
    unsigned int currtick = NetTick();

    // flush final data
    _CommUDPFlush(ref, 200, currtick);

    // remove from port list
    _CommUDPDelistRef(ref);

    // if port is open, close it
    if (ref->state == OPEN)
    {
        _CommUDPClose(ref, currtick);
    }

    // kill the socket
    if (ref->socket != NULL)
    {
        // see if socket shared
        for (find = g_link; find != NULL; find = find->link)
        {
            if (find->socket == ref->socket)
            {
                break;
            }
        }
        // if we are only user of this socket
        if (find == NULL)
        {
            SocketClose(ref->socket);
            _CommUDPSetSocket(ref, NULL);
        }
    }

    // if last ref, destroy global critical section
    if (g_link == NULL)
    {
        NetCritKill(&g_crit);
    }

    // release resources
    DirtyMemFree(ref->rcvbuf, COMMUDP_MEMID, ref->common.memgroup);
    DirtyMemFree(ref->sndbuf, COMMUDP_MEMID, ref->common.memgroup);
    DirtyMemFree(ref, COMMUDP_MEMID, ref->common.memgroup);
}

/**
  \brief Set the upper layer event callback (called from the receive thread with the event flags:
         1 data arrived, 2 callback set, 4 idle tick).
  \param ref       Connection state.
  \param callback  Callback, or NULL.
*/
// 0x83A73D10
void CommUDPCallback(CommUDPRef *ref, void (*callback)(void *, int))
{
    NetCritEnter(&g_crit);
    ref->callproc = callback;
    ref->gotevent |= 2;
    NetCritLeave(&g_crit);
}

/**
  \brief Resolve an address (not supported).
  \param ref   Connection state.
  \param addr  Address to resolve.
  \param buf   Target buffer.
  \param len   Size of buf.
  \param div   Divider character.
  \return      -1.
*/
// 0x83A73D70
int CommUDPResolve(CommUDPRef *ref, const char *addr, char *buf, int len, char div)
{
    NetPrintfCode("commudp: resolve functionality not supported\n");
    return(-1);
}

/**
  \brief Stop the resolver (nothing to do).
  \param ref  Connection state.
*/
// 0x83A73DB8
void CommUDPUnresolve(CommUDPRef *ref)
{
}

/**
  \brief Listen for a connection (private version): share a socket already bound to the port, or bind
         the supplied one.
  \param ref       Connection state.
  \param sock      Socket to use if no other connection has one bound to the port (closed if unused).
  \param bindaddr  Local address and port.
  \return          Zero, or COMM_BADSTATE, COMM_PORTBOUND, COMM_UNEXPECTED.
*/
// 0x83A76B30
static int _CommUDPListen0(CommUDPRef *ref, SocketT *sock, struct sockaddr *bindaddr)
{
    int err;
    CommUDPRef *find;
    struct sockaddr glueaddr;

    // make sure in valid state
    if (ref->state != IDLE)
    {
        SocketClose(sock);
        return(COMM_BADSTATE);
    }

    // reset to unresolved
    _CommUDPSetSocket(ref, NULL);
    _CommUDPResetTransfer(ref);

    // setup bind points
    memset(&glueaddr, 0, sizeof(glueaddr));
    memset(&ref->peeraddr, 0, sizeof(ref->peeraddr));

    // see if there is an existing socket bound to this port
    for (find = g_link; find != NULL; find = find->link)
    {
        // dont check ourselves or unbound sockets
        if ((find == ref) || (find->socket == NULL))
        {
            continue;
        }
        // see where this endpoint is bound
        if (SocketInfo(find->socket, 'bind', 0, &glueaddr, sizeof(glueaddr)) < 0)
        {
            continue;
        }
        // see if the socket can be reused
        if (SockaddrInGetPort(bindaddr) == SockaddrInGetPort(&glueaddr))
        {
            // share the socket
            _CommUDPSetSocket(ref, find->socket);
            // dont need supplied socket
            SocketClose(sock);
            break;
        }
    }

    // use the supplied socket if no existing one
    if (find == NULL)
    {
        // bind the address to the socket
        err = SocketBind(sock, bindaddr, sizeof(*bindaddr));
        if (err < 0)
        {
            ref->state = DEAD;
            SocketClose(sock);
            // a bind to a port already in use fails with SOCKERR_INVALID
            return((err == SOCKERR_INVALID) ? COMM_PORTBOUND : COMM_UNEXPECTED);
        }
        // use the supplied socket
        _CommUDPSetSocket(ref, sock);
        // setup for socket events
        SocketCallback(sock, CALLB_RECV, 100, NULL, _CommUDPEvent);
    }

    // put into listen mode
    ref->state = LIST;
    return(0);
}

/**
  \brief Stop listening (or connecting): flush, close and go back to idle.
  \param ref  Connection state.
  \return     Zero.
*/
// 0x83A73DD8
int CommUDPUnlisten(CommUDPRef *ref)
{
    unsigned int currtick = NetTick();

    // flush final data
    _CommUDPFlush(ref, 200, currtick);

    // never close listening socket (it is shared)
    if (ref->state == LIST)
    {
        _CommUDPSetSocket(ref, NULL);
    }

    // get rid of socket if present
    if (ref->socket != NULL)
    {
        // attempt to close socket
        _CommUDPClose(ref, currtick);
        // done with socket
        SocketClose(ref->socket);
        _CommUDPSetSocket(ref, NULL);
    }

    // return to idle mode
    ref->state = IDLE;
    return(0);
}

/**
  \brief Initiate a connection to a peer (private version).
  \param ref       Connection state.
  \param sock      Bound socket to use (closed on error).
  \param peeraddr  Peer address and port.
  \return          Zero, or COMM_BADSTATE.
*/
// 0x83A77240
static int _CommUDPConnect0(CommUDPRef *ref, SocketT *sock, struct sockaddr *peeraddr)
{
    // make sure in valid state
    if (ref->state != IDLE)
    {
        SocketClose(sock);
        return(COMM_BADSTATE);
    }

    // reset to unresolved
    _CommUDPSetSocket(ref, NULL);
    _CommUDPResetTransfer(ref);

    // setup target info
    memcpy(&ref->peeraddr, peeraddr, sizeof(ref->peeraddr));

    // save the socket
    _CommUDPSetSocket(ref, sock);

    // setup for callbacks
    SocketCallback(sock, CALLB_RECV, 100, NULL, _CommUDPEvent);

    // change the state
    ref->state = CONN;
    return(0);
}

/**
  \brief Terminate a connection: flush, close and go back to idle.
  \param ref  Connection state.
  \return     Zero.
*/
// 0x83A73E88
int CommUDPUnconnect(CommUDPRef *ref)
{
    unsigned int currtick = NetTick();

    // flush final data
    _CommUDPFlush(ref, 200, currtick);

    // never close listening socket (it is shared)
    if (ref->state == LIST)
    {
        _CommUDPSetSocket(ref, NULL);
    }

    // get rid of socket if present
    if (ref->socket != NULL)
    {
        // attempt to close socket
        _CommUDPClose(ref, currtick);
        // done with socket
        SocketClose(ref->socket);
        _CommUDPSetSocket(ref, NULL);
    }

    // return to idle mode
    ref->state = IDLE;
    return(0);
}

/**
  \brief Return the connection status.
  \param ref  Connection state.
  \return     COMM_CONNECTING, COMM_OFFLINE, COMM_ONLINE or COMM_FAILURE.
*/
// 0x83A73F38
int CommUDPStatus(CommUDPRef *ref)
{
    // return state
    if ((ref->state == CONN) || (ref->state == LIST))
        return(COMM_CONNECTING);
    if ((ref->state == IDLE) || (ref->state == CLOSE))
        return(COMM_OFFLINE);
    if (ref->state == OPEN)
        return(COMM_ONLINE);
    return(COMM_FAILURE);
}

/**
  \brief Set connection behavior: 'clid' sets the client identifier sent in INIT and POKE packets.
  \param pRef      Connection state.
  \param iControl  Control selector.
  \param iValue    Selector value.
  \param pValue    Unused.
  \return          Zero, or -1 for an unknown selector.
*/
// 0x83A73FD0
int CommUDPControl(CommUDPRef *pRef, int iControl, int iValue, void *pValue)
{
    if (iControl == 'clid')
    {
        pRef->clientident = iValue;
        return(0);
    }
    return(-1);
}

/**
  \brief Return the current tick.
  \param ref  Connection state.
  \return     Milliseconds from NetTick.
*/
// 0x83A74030
unsigned int CommUDPTick(CommUDPRef *ref)
{
    return(NetTick());
}

/**
  \brief Send a packet: reliable packets are queued (and sent right away while the queue is short),
         unreliable ones (COMM_FLAGS_UNRELIABLE, optionally COMM_FLAGS_BROADCAST) are sent at once.
  \param ref     Connection state.
  \param buffer  Packet data.
  \param length  Packet size (zero queries the queue position).
  \param flags   COMM_FLAGS_*.
  \return        Queue position (1 and up), 0 if the send queue is full, COMM_BADSTATE if not open,
                 COMM_MINBUFFER if the packet is larger than the maximum width.
*/
// 0x83A74060
int CommUDPSend(CommUDPRef *ref, const void *buffer, int length, unsigned int flags)
{
    RawUDPPacketT *packet;
    unsigned int currtick = NetTick();
    int pos;

    // make sure port is open
    if (ref->state != OPEN)
    {
        return(COMM_BADSTATE);
    }

    // see if output buffer full
    if ((ref->sndinp+ref->sndwid)%ref->sndlen == ref->sndout)
    {
        return(0);
    }

    // return error for oversized packets
    if (length > ref->sndwid-(int)(sizeof(RawUDPPacketT)-sizeof(((RawUDPPacketT *)0)->body.data)))
    {
        NetPrintfCode("commudp: oversized packet send (%d bytes)\n", length);
        return(COMM_MINBUFFER);
    }

    // zero sized packets cannot be sent (they are used for acks); return the queue position instead
    if (length == 0)
    {
        pos = ((ref->sndinp+ref->sndlen-ref->sndout)%ref->sndlen)/ref->sndwid;
        return(pos+1);
    }

    // copy the packet to the buffer
    packet = (RawUDPPacketT *)&ref->sndbuf[ref->sndinp];
    packet->head.len = length;
    memcpy(packet->body.data, buffer, length);
    // set the send time
    packet->head.when = currtick;

    // handle unreliable send (the queue slot only stages the packet)
    if (flags & COMM_FLAGS_UNRELIABLE)
    {
        NetCritEnter(&g_crit);

        // set up and send an unreliable packet
        packet->body.seq = ref->usndseq;
        packet->body.ack = ref->rcvseq-1;
        if (flags & COMM_FLAGS_BROADCAST)
        {
            struct sockaddr peeraddr;
            memcpy(&peeraddr, &ref->peeraddr, sizeof(peeraddr));
            SockaddrInSetAddr(&peeraddr, 0xffffffff);
            _CommUDPWrite(ref, packet, &peeraddr, currtick);
        }
        else
        {
            _CommUDPWrite(ref, packet, &ref->peeraddr, currtick);
        }

        // calculate new sequence number
        if (++ref->usndseq >= RAW_PACKET_DATA)
        {
            ref->usndseq = RAW_PACKET_UNREL;
        }

        NetCritLeave(&g_crit);
        return(1);
    }

    // set the data fields
    packet->body.seq = ref->sndseq++;
    packet->body.ack = ref->rcvseq-1;

    // add the packet to the queue
    ref->sndinp = (ref->sndinp+ref->sndwid)%ref->sndlen;
    pos = ((ref->sndinp+ref->sndlen-ref->sndout)%ref->sndlen)/ref->sndwid;

    // try to send packet immediately while the queue is short
    if (pos < 16)
    {
        NetCritEnter(&g_crit);
        _CommUDPProcessOutput(ref, currtick);
        // process incoming if we missed event
        if (g_missed != 0)
        {
            // process data as long as we get something
            while (_CommUDPThreadData(currtick) > 0)
            {
            }
            g_missed = 0;
        }
        NetCritLeave(&g_crit);
    }

    // return buffer depth
    return((pos > 0) ? pos : 1);
}

/**
  \brief Peek at the oldest received packet.
  \param ref     Connection state.
  \param target  Buffer for the packet data (not used if length is zero or less).
  \param length  Size of target.
  \param when    Receives the tick the packet arrived at (may be NULL).
  \return        Packet size, COMM_NODATA if no packet is waiting, COMM_MINBUFFER if target is too small.
*/
// 0x83A766F0
int CommUDPPeek(CommUDPRef *ref, void *target, int length, unsigned int *when)
{
    RawUDPPacketT *packet;

    // see if a packet is available
    if (ref->rcvout == ref->rcvinp)
    {
        return(COMM_NODATA);
    }

    // point to the packet
    packet = (RawUDPPacketT *)&ref->rcvbuf[ref->rcvout];

    // copy data?
    if (length > 0)
    {
        // make sure enough space is available
        if (length < packet->head.len)
        {
            return(COMM_MINBUFFER);
        }
        // copy over the data portion
        memcpy(target, packet->body.data, packet->head.len);
    }

    // get the timestamp
    if (when != NULL)
    {
        *when = packet->head.when;
    }

    // return packet data length
    return(packet->head.len);
}

/**
  \brief Receive the oldest received packet (peek, then remove it from the queue).
  \param ref     Connection state.
  \param target  Buffer for the packet data.
  \param length  Size of target.
  \param when    Receives the tick the packet arrived at (may be NULL).
  \return        Packet size, or the CommUDPPeek error.
*/
// 0x83A767D0
int CommUDPRecv(CommUDPRef *ref, void *target, int length, unsigned int *when)
{
    // use peek to remove the data
    int len = CommUDPPeek(ref, target, length, when);
    if (len >= 0)
    {
        ref->rcvout = (ref->rcvout+ref->rcvwid)%ref->rcvlen;
    }
    // all done
    return(len);
}

/**
  \brief Listen for a connection on a local port; with a peer address the port also pokes the peer.
  \param ref   Connection state.
  \param addr  "[peeraddr:]port[:connport][#connid]" address string.
  \return      Zero, or COMM_BADADDRESS, COMM_NORESOURCE or a _CommUDPListen0 error.
*/
// 0x83A76880
int CommUDPListen(CommUDPRef *ref, const char *addr)
{
    int err;
    int iListenPort;
    int iConnPort;
    unsigned int poke;
    SocketT *sock;
    struct sockaddr bindaddr;

    // setup bind points
    SockaddrInit(&bindaddr, AF_INET);

    // parse at least port
    if ((SockaddrInParse2(&poke, &iListenPort, &iConnPort, addr) & 2) != 2)
    {
        return(COMM_BADADDRESS);
    }
    SockaddrInSetPort(&bindaddr, iListenPort);

    // create socket in case its needed
    sock = SocketOpen(AF_INET, SOCK_DGRAM, 0);
    if (sock == NULL)
    {
        return(COMM_NORESOURCE);
    }

    // let common code finish up
    err = _CommUDPListen0(ref, sock, &bindaddr);

    // set connection identifier
    _CommUDPSetConnID(ref, addr);
    NetPrintfCode("commudp: listen err=%d, bind=%d, connident=0x%08x\n", err, iListenPort, ref->connident);

    // see if we should setup peer address
    if ((err == 0) && (poke != 0))
    {
        if (iConnPort == 0)
        {
            iConnPort = iListenPort+1;
        }
        NetPrintfCode("commudp: poke address=%08x:%d\n", poke, iConnPort);
        SockaddrInit(&ref->peeraddr, AF_INET);
        SockaddrInSetAddr(&ref->peeraddr, poke);
        SockaddrInSetPort(&ref->peeraddr, iConnPort);
    }

    // clear any previous send errors
    ref->snderr = 0;
    return(err);
}

/**
  \brief Initiate a connection to a peer: share a socket already bound to the local address, or open
         and bind one (to the listen port, else any port).
  \param ref   Connection state.
  \param addr  "peeraddr:port[:connport][#connid]" address string.
  \return      Zero, or COMM_BADADDRESS, COMM_NORESOURCE, COMM_UNEXPECTED or a _CommUDPConnect0 error.
*/
// 0x83A76EC0
int CommUDPConnect(CommUDPRef *ref, const char *addr)
{
    int err;
    int iConnPort;
    int iListenPort;
    unsigned int uAddr;
    CommUDPRef *find;
    SocketT *sock;
    struct sockaddr bindaddr;
    struct sockaddr glueaddr;
    struct sockaddr peeraddr;

    // setup target info
    SockaddrInit(&peeraddr, AF_INET);
    SockaddrInit(&bindaddr, AF_INET);

    // parse addr - make sure we have at least an address and port
    err = SockaddrInParse2(&uAddr, &iListenPort, &iConnPort, addr);
    if ((err & 3) != 3)
    {
        return(COMM_BADADDRESS);
    }

    // if we don't have an alternate connect port, connect=listen
    if (iConnPort == 0)
    {
        iConnPort = iListenPort++;
    }

    // set listen port
    SockaddrInSetPort(&bindaddr, iListenPort);

    // set connection identifier
    _CommUDPSetConnID(ref, addr);
    NetPrintfCode("commudp: connect addr=%08x, bind=%d, peer=%d connident=0x%08x\n", uAddr, iListenPort, iConnPort, ref->connident);

    // see if there is an existing socket bound to this address
    for (find = g_link, sock = NULL; find != NULL; find = find->link)
    {
        // dont check ourselves or unbound sockets
        if ((find == ref) || (find->socket == NULL))
        {
            continue;
        }
        // see where this endpoint is bound
        if (SocketInfo(find->socket, 'bind', 0, &glueaddr, sizeof(glueaddr)) < 0)
        {
            continue;
        }
        // see if the socket can be reused
        if (SockaddrCompare(&bindaddr, &glueaddr) == 0)
        {
            // share the socket
            sock = find->socket;
            break;
        }
    }

    // create the actual socket
    if (sock == NULL)
    {
        sock = SocketOpen(AF_INET, SOCK_DGRAM, 0);
        if (sock == NULL)
        {
            return(COMM_NORESOURCE);
        }

        // bind socket, else to any port
        if ((err = SocketBind(sock, &bindaddr, sizeof(bindaddr))) < 0)
        {
            NetPrintfCode("commudp: bind to %d failed with %d\n", iListenPort, err);
            SockaddrInSetPort(&bindaddr, 0);
            if ((err = SocketBind(sock, &bindaddr, sizeof(bindaddr))) < 0)
            {
                NetPrintfCode("commudp: bind to 0 failed with result %d\n", err);
                SocketClose(sock);
                return(COMM_UNEXPECTED);
            }
            else
            {
                SocketInfo(sock, 'bind', 0, &bindaddr, sizeof(bindaddr));
                NetPrintfCode("commudp: bound socket to port %d\n", SockaddrInGetPort(&bindaddr));
            }
        }
    }

    // set connect sockaddr
    SockaddrInSetAddr(&peeraddr, uAddr);
    SockaddrInSetPort(&peeraddr, iConnPort);

    // clear any previous send errors
    ref->snderr = 0;

    // pass to common handler
    return(_CommUDPConnect0(ref, sock, &peeraddr));
}
