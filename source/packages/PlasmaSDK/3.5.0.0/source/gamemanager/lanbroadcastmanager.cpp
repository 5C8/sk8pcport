// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::LANBroadcastManager: the UDP broadcast socket of the LAN game manager (repeated sends, per-sender
/// duplicate filtering by sequence id, reassembly of fragmented packets, delivery to the listeners).

#include "dirtydefs.h"
#include "dirtynet.h"
#include "fesl/debug.h"
#include "fesl/threads.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/gamemanager/lanbroadcastmanager.h"

#include <string.h>
#include <xtl.h>

/// Where every LAN packet goes: the broadcast address on the game manager's LAN port (set by Initialize).
static sockaddr sBROADCAST_ADDRESS;

namespace Fesl {

/// The protocol id every LAN broadcast packet carries; packets with another one are ignored.
enum { kLANBroadcastProtocol = 1 };





// 0x83323A18
LANBroadcastManager::LANBroadcastManager()
: mBroadcastSocket(NULL), mLANId(0), mSessionNonce(0), mCurrentSequenceId(0)
{
}
// 0x83323AB8
LANBroadcastManager::~LANBroadcastManager()
{
    Shutdown();
}
// 0x83323B20
bool LANBroadcastManager::Initialize()
{
    // Opens the socket (false on failure). First room for the sequence windows of 16 senders...
    mSequenceWindows.reserve(16);

    // ...and for 32 fragmented packets being reassembled.
    mReceivedFragments.reserve(32);

    // The nonce goes into the high half of every sequence id this session sends.
    mSessionNonce = (unsigned short)Threads::Instance()->GetCurMillis();

    // A random 24-bit LAN id: the sender and destination of every packet (0 is the broadcast
    // destination, so a peer never takes it in practice).



    XNetRandom((unsigned char *)&mLANId, sizeof(mLANId));
    mLANId >>= 8;

    // Packets of other titles are told apart by the first 8 characters of the client string (zero
    // padded).
    const char *gameId = ServiceHubImpl::Instance()->GetTitleParameters()->GetServerInfo()->GetClientString();
    unsigned int gameIdSize = strlen(gameId);
    memset(mClientString, 0, sizeof(mClientString));
    memcpy(mClientString, gameId, gameIdSize > sizeof(mClientString) ? sizeof(mClientString) : gameIdSize);

    // A UDP socket bound to the LAN broadcast port.
    mBroadcastSocket = SocketOpen(AF_INET, SOCK_DGRAM, 0);
    if (mBroadcastSocket == NULL)
    {
        Debug::Instance()->Logf(256, "GMLAN: Cannot open broadcast socket!");
        return false;
    }

    unsigned short port = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetLANBroadcastPort();

    // Bound to any local address on that port, so the broadcasts of every peer arrive.
    struct sockaddr bindaddr;




    SockaddrInit(&bindaddr, AF_INET);
    SockaddrInSetPort(&bindaddr, port);
    if (SocketBind(mBroadcastSocket, &bindaddr, sizeof(bindaddr)) < 0)
    {
        Debug::Instance()->Logf(256, "GMLAN: Cannot bind to broadcast port %i", port);
        Shutdown();
        return false;
    }

    // Sends go to the broadcast address (255.255.255.255) on the same port.
    SockaddrInit(&sBROADCAST_ADDRESS, AF_INET);
    SockaddrInSetPort(&sBROADCAST_ADDRESS, port);
    SockaddrInSetAddr(&sBROADCAST_ADDRESS, 0xffffffff);





    return true;
}
// 0x83323EC8
void LANBroadcastManager::Shutdown()
{
    if (mBroadcastSocket != NULL)
    {
        SocketClose(mBroadcastSocket);
        mBroadcastSocket = NULL;
    }

    while (mReceivedFragments.begin() != mReceivedFragments.end())
    {
        // Each one owns its reassembly buffer.
        AllocatorImpl::InternalInstance()->Free(mReceivedFragments.front().second.data, ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
        mReceivedFragments.erase(mReceivedFragments.begin());
    }

    mSequenceWindows.clear();
}

// 0x83323FA8
void LANBroadcastManager::Idle(unsigned long millis)
{
    if (mBroadcastSocket != NULL)
    {
        struct sockaddr fromaddr;
        // Read and deliver every waiting packet.
        int fromlen = sizeof(fromaddr);
        LANBroadcastPacket packet;
        int len;
        while ((len = SocketRecvfrom(mBroadcastSocket, (char *)&packet, sizeof(packet), 0, &fromaddr, &fromlen)) > 0)
        {
            // Only this title's packets (same client string) from other machines, addressed to this
            // machine or to everyone, with more than a header.
            // (The header fields are in host order except the sequence id, converted below.)
            // The check on len comes before the destination's, so a header-only packet is dropped.

            if (packet.protocol == kLANBroadcastProtocol && packet.sender != mLANId && len > sizeof(LANBroadcastPacketHeader) && (packet.destination == mLANId || packet.destination == 0) && memcmp(packet.clientString, mClientString, sizeof(mClientString)) == 0)
            {
                // Sequence ids: the sender's session nonce in the high half, a running count below.
                unsigned int id = packet.sequence = SocketNtohl(packet.sequence);

                bool deliver = true;

                // Each sender has a window of the last ids seen from it.
                if (mSequenceWindows.find(packet.sender) != mSequenceWindows.end())
                {
                    // A known sender. Its window holds the last ids seen from it in ascending order,
                    // the lowest first: an id seen before is a duplicate (every packet is sent
                    // several times). The window holds at most MAX_SIMULTANEOUS_MESSAGES ids, the
                    // lowest one going when it is full, so an id below a full window is too old to
                    // tell and is dropped too. A new session of the sender (another nonce in the
                    // high half) restarts its window.
                    //
                    // Ids are compared as plain numbers: a wrap of the low half inside one session
                    // is not handled.
                    //

                    SequenceWindow &window = mSequenceWindows[packet.sender];
                    unsigned int lowId = window.front();

                    // Same session as the window's ids?
                    if ((lowId >> 16) == (id >> 16))
                    {
                        unsigned int windowSize = window.size();
                        if (id != lowId && (id > lowId || windowSize < MAX_SIMULTANEOUS_MESSAGES))
                        {
                            // Find the id's place in the window; an id already in it is a duplicate.
                            SequenceWindow::iterator itr = window.begin();
                            for (SequenceWindow::iterator itrEnd = window.end(); itr != itrEnd; itr++)
                            {
                                unsigned int test = *itr;
                                if (id < test) break;
                                // Not past it yet:
                                else
                                    // a duplicate?
                                    if (id == test)
                                    {
                                        deliver = false;
                                        break;
                                    }
                            }

                            if (deliver)
                            {
                                // A full window drops its lowest id.
                                if (windowSize == MAX_SIMULTANEOUS_MESSAGES)
                                    window.pop_front();
                                window.insert(itr, id);
                            }
                        }
                        else
                        {
                            // The window's lowest id again, or an id below a full window.
                            deliver = false;
                        }
                    }
                    else
                    {
                        // A new session of the sender.
                        window.clear();
                        window.push_back(id);
                    }
                }

                // First packet from this sender.
                else
                {
                    // A window with just this id.
                    SequenceWindow &window = mSequenceWindows[packet.sender];
                    window.push_back(id);
                }

                if (deliver)
                {
                    if (packet.fragmentCount > 0)
                    {
                        // One fragment of a bigger packet: delivered once all fragments are in.
                        HandleReceivedFragment(&packet, len - sizeof(LANBroadcastPacketHeader), SockaddrInGetAddr(&fromaddr));
                    }
                    else
                    {
                        // A whole packet: the payload goes to the listeners at once.
                        mDispatcher.Dispatch(&LANBroadcastManagerListener::OnReceive, packet.sender, (unsigned int)SockaddrInGetAddr(&fromaddr),
                                             packet.data, len - sizeof(LANBroadcastPacketHeader), packet.destination == 0);
                    }
                }
            }
        }

        // Resend the packets that are due; a packet sent its maximum number of times is dropped.
        for (SendListType::iterator itr = mSendList.begin(), itrEnd = mSendList.end();
             itr != itrEnd; ++itr)
        {
            if (millis > itr->nextSendTimeMs)
            {
                // Due: send it again and schedule the next send.
                SendBroadcastPacket(&*itr);
                itr->nextSendTimeMs = millis + itr->sendFrequencyMs;
                itr->currentSendCount++;
            }

            if (itr->currentSendCount > itr->maxSendCount)
            {
                // Binary bug, kept: the loop's ++itr then skips the request after the erased one.
                itr = mSendList.erase(itr);
            }
        }
    }
}
// 0x83324448
int LANBroadcastManager::Send(unsigned int destination, const void *data, unsigned int dataSize, unsigned long sendFrequencyMs, unsigned int sendCount)
{
    // Sent at once and then by Idle, sendCount times in all, in fragments of up to 512 bytes.
    unsigned int packetCount = dataSize / LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD + 1;
    if (dataSize == LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD)
        packetCount = 1;
    unsigned int bytePos = 0;

    if (packetCount > MAX_SIMULTANEOUS_MESSAGES)
    {
        Debug::Instance()->Log("Packet is too large to send.");
        return -1;
    }

    for (unsigned int counter = 0;
         counter < packetCount; ++counter, bytePos += LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD)
    {
        if (mSendList.size() == MAX_SIMULTANEOUS_MESSAGES)
        {
            // The send list is full: the oldest request goes.
            Debug::Instance()->Log("GMLAN: Dropping oldest message due to max simultaneous messages\n.");
            mSendList.pop_front();
        }

        mSendList.push_back();
        LANSendRequest &request = mSendList.back();

        request.sendFrequencyMs = sendFrequencyMs;
        request.maxSendCount = sendCount;
        request.currentSendCount = 1;
        request.nextSendTimeMs = Threads::Instance()->GetCurMillis() + sendFrequencyMs;
        memcpy(request.sendPacket.clientString, mClientString, sizeof(mClientString));
        request.sendPacket.sender = mLANId;
        request.sendPacket.destination = destination;
        request.sendPacket.sequence = SocketHtonl((mSessionNonce << 16) + mCurrentSequenceId++);
        request.sendPacket.fragmentIndex = (unsigned char)counter;
        request.sendPacket.fragmentCount = (unsigned char)packetCount;
        request.sendPacket.protocol = kLANBroadcastProtocol;

        // This fragment's share of the data.
        unsigned int curDataSize = (dataSize - bytePos) < LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD ? (dataSize - bytePos) : LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD;
        memcpy(request.sendPacket.data, (const char *)data + bytePos, curDataSize);

        request.sendPacketSize = curDataSize + sizeof(LANBroadcastPacketHeader);

        // First send now; Idle repeats it.
        SendBroadcastPacket(&request);
    }
    return 0;
}
// 0x83324710
int LANBroadcastManager::Broadcast(const void *data, unsigned int dataSize, unsigned long sendFrequencyMs, unsigned int sendCount)
{
    return Send(0, data, dataSize, sendFrequencyMs, sendCount);
}
// 0x83324768
void LANBroadcastManager::SendBroadcastPacket(LANSendRequest *request)
{
    SocketSendto(mBroadcastSocket, (char *)&request->sendPacket, request->sendPacketSize, 0,
                 &sBROADCAST_ADDRESS, sizeof(sBROADCAST_ADDRESS));
}
// 0x833247B8
void LANBroadcastManager::HandleReceivedFragment(LANBroadcastPacket *fragment, unsigned int dataLen, unsigned int addr)
{
    AllocNamePusher tempMemPusher("LANBroadcastManager::HandleReceivedFragment");

    // Packets are keyed by the sequence id of their first fragment.
    unsigned int nonce = (fragment->sequence >> 16) << 16;
    unsigned int startId = fragment->sequence - fragment->fragmentIndex;
    if (startId < nonce)
    {
        // The count wrapped inside the packet: its first id was near the top of the count.
        // (Binary arithmetic kept as is: nonce + 0xFFFF - (index - (sequence - nonce) - 1),
        // i.e. the id fragmentIndex steps back from sequence modulo 65536 within the nonce.)
        startId = nonce + 0xFFFF - (fragment->fragmentIndex - (fragment->sequence - nonce) - 1);
    }

    FragmentedPacket &packet = mReceivedFragments[startId];
    if (packet.data == NULL)
    {
        // First fragment of the packet. (The binary copies the entry onto itself before clearing it.)
        packet = mReceivedFragments[startId];
        memset(&packet, 0, sizeof(packet));

        // A buffer for every fragment.
        unsigned int dataSize = fragment->fragmentCount * LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD;
        packet.data = (char *)AllocatorImpl::InternalInstance()->Alloc(dataSize, ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
    }

    // Each fragment goes to its own 512-byte slot.

    memcpy(packet.data + fragment->fragmentIndex * LANBroadcastPacket::MAX_LAN_BROADCAST_PAYLOAD, fragment->data, dataLen);
    packet.fragmentCount++;
    packet.dataSize += dataLen;

    if (packet.fragmentCount == fragment->fragmentCount)
    {
        // Complete: deliver and free it.
        mDispatcher.Dispatch(&LANBroadcastManagerListener::OnReceive, fragment->sender, addr,
                             packet.data, packet.dataSize,
                             fragment->destination == 0);


        AllocatorImpl::InternalInstance()->Free(packet.data, ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
        mReceivedFragments.erase(startId);
    }
}

} // namespace Fesl
