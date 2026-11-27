// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's message queues: the inbound one collects the messages of received packets for the
/// main thread, the outbound one packs queued messages into one packet per peer.

#include "netmessagequeue.h"

#include "NetUtil.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "Util/ByteStream.h"

/// The send buffer of OutboundMessageQueue::FlushQueue: one packet.
static char sSendWriteBuffer[1199];

namespace Sk8 {
namespace Net {

/// Destination IDs: every other player (QueueMessage), the game host (also the sender ID of relayed messages).
enum { kDestAllPeers = -1, kDestHost = -2 };

// 0x82CE56D8

InboundMessageQueue::InboundMessageQueue(IEventBroadcaster *broadcaster)
    : DefGameManagerListener(broadcaster), mInboundMutex(NULL, true)
{
}

// 0x82CE0F78

InboundMessageQueue::~InboundMessageQueue()
{
    XCORE_ASSERT(mData.empty());
}

/**
  \brief Hands the received messages to the broadcaster (on the main thread), each with its
         sender's user ID; a message the host relayed (Message_Broadcasted) goes out as its payload
         from its original sender.
*/
// 0x82D00D90
void InboundMessageQueue::Flush()
{
    MessageDataList dataList;
    mInboundMutex.Lock();
    dataList.swap(mData);
    mInboundMutex.Unlock();

    Fesl::GameManagerGame *game = GetGame();

    if (game != NULL)
    {
        for (MessageDataList::iterator it = dataList.begin(), itEnd = dataList.end(); it != itEnd; ++it)
        {
            Fesl::GameManagerPlayer *player = game->GetPlayerByRef(it->from);
            __int64 fromID = player != NULL ? player->GetUserId() : kDestHost;
            Ptr<Message> message = it->message;
            if (message->GetType() == MT_Broadcasted)
            {
                CastPtr<Message_Broadcasted> relay(message);
                message = relay->mMessage;
                fromID = relay->mFromID;
            }

            mBroadcaster->BroadcastMessage(message, fromID);
        }
    }
}

/**
  \brief Reads the messages of a received packet and queues them for Flush.
  \param from      Player reference of the sender.
  \param dataPtr   The packet.
  \param dataSize  Its size in bytes.
  \param unsafe    Unused.
*/
// 0x82D010C8
#line 76
void InboundMessageQueue::OnReceive(int from, const char *dataPtr, unsigned int dataSize, bool unsafe)
{
    XCORE_ASSERT(dataSize != 0);

    // Decode outside the lock, then append everything at once.
    Sk8::ByteStream bs;
    bs.Attach(const_cast<char *>(dataPtr), dataSize);


    MessageDataList dataList;
    while (bs.GetPos() != bs.GetSize())
    {
        MessageData data;
        data.from = from;
        bs >> data.message;


        dataList.push_back(data);
    }

    XCORE_ASSERT(!dataList.empty());

    mInboundMutex.Lock();
    eastl::copy(dataList.begin(), dataList.end(), eastl::back_inserter(mData));
    mInboundMutex.Unlock();

    // The main thread flushes the queue.
    Sk8::SK8App->WakeUp();
}

// 0x82CFC3E8
OutboundMessageQueue::OutboundMessageQueue()
{
}

// 0x82CFB340
OutboundMessageQueue::~OutboundMessageQueue()
{
}

/**
  \brief Sends the queued messages, reliable ones first.
  \return The sum of FlushQueue's results: messages still queued for the host after a failure.
*/
// 0x82D02CE8
int OutboundMessageQueue::Flush()
{
    const int pending = FlushQueue(mMessageMap, true);
    return FlushQueue(mMessageMapUnReliable, false) + pending;
}

/**
  \brief Sends one packet per peer of msgQueue holding as many of its messages as the send buffer
         takes, and drops the sent ones; messages for players who left are dropped.
  \param msgQueue  The queued messages by destination user ID.
  \param reliable  Whether to send reliably.
  \return          0 when everything was sent (the queue is cleared), else the number of messages
                   still queued for the host.
*/
// 0x82D02480
#line 133
int OutboundMessageQueue::FlushQueue(eastl::fixed_map<__int64,eastl::fixed_vector<Ptr<Message>,32,1,eastl::allocator>,8,1,eastl::less<__int64>,eastl::allocator> &msgQueue, bool reliable)
{
    Fesl::GameManagerGame *game = GetGame();

    bool allSent = true;

    if (game != NULL)
    {
        Sk8::ByteStream bs;
        bs.Attach(sSendWriteBuffer, sizeof(sSendWriteBuffer));


        PeerMessageMap::iterator it = msgQueue.begin();
        for (; it != msgQueue.end(); ++it)
        {
            MessagePtrList &messages = it->second;
            const __int64 destID = it->first;
            Fesl::GameManagerPlayer *player = game->GetPlayerByUser(destID);
            if (player == NULL && destID != kDestHost)
            {
                messages.clear();
                continue;
            }
            XCORE_ASSERT(player != game->GetLocalPlayer());

            // As many messages as the send buffer takes.
            unsigned int bytesWritten = 0;
            bs.SetPos(0);
            bs.ClearError();
            MessagePtrList::iterator msgIt = messages.begin();
            const MessagePtrList::iterator msgEnd = messages.end();
            for (; msgIt != msgEnd; ++msgIt)
            {
                bs << *msgIt;
                if (bs.HadError())
                    break;
                bytesWritten = bs.GetPos();
            }

            if (msgIt != msgEnd)
            {
                // The rest waits for the next flush; one message alone always fits.



                XCORE_ASSERT(bytesWritten != 0);
                allSent = false;
            }

            if (bytesWritten != 0)
            {
                const int result = player != NULL ? player->SendTo(sSendWriteBuffer, bytesWritten, reliable, true)
                                                  : game->SendToHost(sSendWriteBuffer, bytesWritten, reliable, true);
                if (result < 0)
                {
                    allSent = false;
                    break;
                }

                messages.erase(messages.begin(), msgIt);
            }
        }
    }

    if (allSent)
    {
        msgQueue.clear();
        return 0;
    }

    return msgQueue[kDestHost].size();
}

/**
  \brief Queues message for the user destID, or for every other player when destID is
         kDestAllPeers: in a client-server game the host relays it (a Message_Broadcast to the
         host), else it is queued for each peer. Reliable messages go to mMessageMap, the others
         to mMessageMapUnReliable.
  \param message  The message.
  \param destID   User ID of the destination, kDestHost or kDestAllPeers.
*/
// 0x82D02740
void OutboundMessageQueue::QueueMessage(const Ptr<Message> &message, __int64 destID)
{
    Fesl::GameManagerGame *game = GetGame();

    if (game != NULL)
    {
        XCORE_ASSERT(game->GetLocalPlayer()->GetUserId() != destID);

        if (destID == kDestAllPeers)
        {
            if (game->GetNetworkType() == Fesl::GAMEMANAGER_CLIENT_SERVER)
            {
                // The host relays the message to the other players.
                AutoPtr<Message_Broadcast> broadcastMsg;
                broadcastMsg->mMessage = message;

                if (message->Reliable())
                {
                    mMessageMap[kDestHost].push_back(broadcastMsg);
                }
                else
                {
                    mMessageMapUnReliable[kDestHost].push_back(broadcastMsg);
                }
            }
            else
            {
                const int playerCount = game->GetPlayerCount();
                for (int i = 0; i < playerCount; ++i)
                {
                    Fesl::GameManagerPlayer *player = game->GetPlayerByIndex(i);
                    if (player != game->GetLocalPlayer())
                    {
                        if (message->Reliable())
                            mMessageMap[player->GetUserId()].push_back(message);
                        else
                            mMessageMapUnReliable[player->GetUserId()].push_back(message);
                    }
                }
            }
        }
        else
        {
            PeerMessageMap &queue = message->Reliable() ? mMessageMap : mMessageMapUnReliable;
            queue[destID].push_back(message);
        }
    }
}

} // namespace Net
} // namespace Sk8
