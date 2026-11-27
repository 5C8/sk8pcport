// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AriesUdpImpl: the UDP transport of the Aries protocol (Aries packets in datagrams sent through a
/// PacketSender and received as a PacketReceiver), and the out-of-line destructors of its interfaces.

#include "fesl/debug.h"
#include "fesl/transaction.h"
#include "fesl/internal/ariesudp.h"
#include "fesl/internal/heapstore.h"

#include <string.h>

namespace Fesl {

static const unsigned int MAX_UDP_PACKET_LEN = 512;    // Largest datagram, Aries header included.
static const int ARIES_HEADER_SIZE = 12;               // Kind, code and size, 32 bits each, big-endian.

/// Implementation of the Aries UDP transport (24 bytes; every member is private, it is reached through AriesUdp and
/// PacketReceiver). Datagrams are sent through the PacketSender set with SetSender. Received parses the Aries packet
/// header (kind, code and size, big-endian) and the TYPE field of the body and hands the AriesPacket to the listener of
/// that type (mListeners holds two); IsIncomingRaw tells whether a datagram comes from the raw send address.
/// SendPacket puts the header and the body in one datagram to the packet's address (a packet in raw mode also makes
/// that the raw send address); a packet without an address goes straight back to Received.
class AriesUdpImpl : private AriesUdp, private HeapStore, public PacketReceiver
{
    friend class AriesUdp;  // AriesUdp::Create makes it.

    AriesTransportListener *mListeners[2];
    PacketSender *mSender;
    unsigned int mRawSendAddr;





















    // 0x83258178
    AriesUdpImpl()
    {
        Clear();
    }
    // 0x83258B60
    virtual ~AriesUdpImpl()
    {
        Clear();
    }
    // 0x832581E0
    void Clear()
    {
        for (int i = 0; i < 2; ++i)
            mListeners[i] = NULL;
        mSender = NULL;
        mRawSendAddr = 0;
    }
    // 0x83258AA8
    AriesTransportListener *GetListener(int type)
    {
        if (type < 0 || type >= 2)
            return NULL;
        return mListeners[type];
    }
    // 0x83258268
    virtual void SetListener(AriesTransportListener *facl, int type)
    {
        if (type < 0 || type >= 2)
        {
            FESL_VERIFY(false && "Bad value for types.");
            return;
        }
        mListeners[type] = facl;
    }
    // 0x83258320
    virtual void SetListener(AriesTransportListener *facl)
    {
        SetListener(facl, 0);
    }
    // 0x83258368
    virtual int Idle(unsigned long)
    {
        return 0;
    }
    // 0x83258398
    virtual int SendPacket(AriesPacket *fap)
    {
        unsigned char buf[MAX_UDP_PACKET_LEN];

        unsigned int ariesSize = fap->mSize + ARIES_HEADER_SIZE;
        if (ariesSize >= MAX_UDP_PACKET_LEN)
        {
            return -1;
        }

        unsigned int pos = 0;

        buf[pos++] = (unsigned char)(fap->mKind >> 24);
        buf[pos++] = (unsigned char)(fap->mKind >> 16);
        buf[pos++] = (unsigned char)(fap->mKind >> 8);
        buf[pos++] = (unsigned char)(fap->mKind);

        buf[pos++] = (unsigned char)(fap->mCode >> 24);
        buf[pos++] = (unsigned char)(fap->mCode >> 16);
        buf[pos++] = (unsigned char)(fap->mCode >> 8);
        buf[pos++] = (unsigned char)(fap->mCode);

        buf[pos++] = (unsigned char)(ariesSize >> 24);
        buf[pos++] = (unsigned char)(ariesSize >> 16);
        buf[pos++] = (unsigned char)(ariesSize >> 8);
        buf[pos++] = (unsigned char)(ariesSize);

        memcpy(buf + pos, fap->mBody, fap->mSize);
        pos += fap->mSize;
        FESL_VERIFY(pos < MAX_UDP_PACKET_LEN);

        // No address: the packet is for this end (a loopback).
        if (fap->mAddress.GetAddress() == 0)
        {
            Received(&fap->mAddress, buf, pos);
            return 0;
        }

        if (mSender == NULL)
        {
            Debug::Instance()->Log("Error: no shared socket registered.");
            return -1;
        }
        if (fap->mMode)
        {
            mRawSendAddr = fap->mAddress.GetAddress();
        }
        mSender->Send(&fap->mAddress, buf, pos);
        return 0;
    }

    // 0x83258750
    virtual void SetSender(PacketSender *fps)
    {
        mSender = fps;
    }

    // 0x83258780
    virtual PacketReceiver *GetReceiver()
    {
        return this;
    }
    /// Whether a datagram is raw traffic: it comes from the address raw-mode packets were last sent to.
    // 0x832587E0
    virtual bool IsIncomingRaw(const InternetAddress *from, const void *buffer, int length)
    {



        return from->GetAddress() == mRawSendAddr;

    }
    /// Parses a datagram as an Aries packet for the listener of its body's TYPE (always true: handled).
    // 0x83258838
    virtual bool Received(const InternetAddress *from, const void *buffer, int length)
    {
        AriesPacket fap;
        const unsigned char *buf = (const unsigned char *)buffer;

        fap.mAddress = *from;
        fap.mKind = (buf[0] << 24) | (buf[1] << 16) | (buf[2] << 8) | buf[3];
        fap.mCode = (buf[4] << 24) | (buf[5] << 16) | (buf[6] << 8) | buf[7];
        fap.mSize = (buf[8] << 24) | (buf[9] << 16) | (buf[10] << 8) | buf[11];
        fap.mBody = (char *)buf + ARIES_HEADER_SIZE;
        FESL_VERIFY(length >= (int)fap.mSize);

        // The size in the header includes the header.
        fap.mSize -= ARIES_HEADER_SIZE;


        Transaction t;
        t.SetBuffer(fap.mBody);
        int type = t.GetInt("TYPE", 0);


        AriesTransportListener *atl = GetListener(type);
        if (atl != NULL)
            atl->PacketArrived(fap);

        return true;
    }
};




/// Makes the Aries UDP transport.
// 0x8321EF28
AriesUdp *AriesUdp::Create()
{
    return new AriesUdpImpl;
}
// 0x8321EF90
AriesUdp::~AriesUdp()
{
}
// 0x8321EFC8
PacketReceiver::~PacketReceiver()
{
}
// 0x8321EFF8
PacketSender::~PacketSender()
{
}

} // namespace Fesl
