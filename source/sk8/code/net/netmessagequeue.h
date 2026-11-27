// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::InboundMessageQueue and OutboundMessageQueue: the message queues between the network and the game.

#ifndef NET_NETMESSAGEQUEUE_H
#define NET_NETMESSAGEQUEUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netlisteners.h"
#include "netmessages.h"
#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "eathread/eathread_mutex.h"

namespace Sk8 {
namespace Net {

class IEventBroadcaster;

/// Receiving side (a DefGameManagerListener): OnReceive unpacks the messages of a received data block into mData under
/// mInboundMutex, Flush takes the queue and passes each message with the user id of its sender to the event broadcaster
/// of the constructor (Message_Broadcasted wrappers are unwrapped first).
class InboundMessageQueue : public DefGameManagerListener
{
public:
    /// A received message and the player reference it came from.
    struct MessageData
    {
        Ptr<Message> message;
        int from;
    };

    typedef eastl::fixed_vector<InboundMessageQueue::MessageData,32,1,eastl::allocator> MessageDataList;
private:
    EA::Thread::Mutex mInboundMutex;
    eastl::fixed_vector<InboundMessageQueue::MessageData,32,1,eastl::allocator> mData;

public:
    InboundMessageQueue(IEventBroadcaster *broadcaster);

    virtual ~InboundMessageQueue();

    void Flush();

protected:
    virtual void OnReceive(int from, const char *dataPtr, unsigned int dataSize, bool unsafe);
};

/// Sending side: QueueMessage queues a message for one user, or for every other player when destID is -1, in the
/// reliable (mMessageMap) or unreliable (mMessageMapUnReliable) list of each peer by Message::Reliable; Flush writes
/// both sets of lists into the send buffer through FlushQueue and returns the sum of their results.
class OutboundMessageQueue
{
    typedef eastl::fixed_vector<Ptr<Message>,32,1,eastl::allocator> MessagePtrList;
    typedef eastl::fixed_map<__int64,eastl::fixed_vector<Ptr<Message>,32,1,eastl::allocator>,8,1,eastl::less<__int64>,eastl::allocator> PeerMessageMap;
    eastl::fixed_map<__int64,eastl::fixed_vector<Ptr<Message>,32,1,eastl::allocator>,8,1,eastl::less<__int64>,eastl::allocator> mMessageMap;
    eastl::fixed_map<__int64,eastl::fixed_vector<Ptr<Message>,32,1,eastl::allocator>,8,1,eastl::less<__int64>,eastl::allocator> mMessageMapUnReliable;

public:
    OutboundMessageQueue();

    ~OutboundMessageQueue();

    int Flush();

    void QueueMessage(const Ptr<Message> &message, __int64 destID);

private:
    int FlushQueue(eastl::fixed_map<__int64,eastl::fixed_vector<Ptr<Message>,32,1,eastl::allocator>,8,1,eastl::less<__int64>,eastl::allocator> &msgQueue, bool reliable);
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETMESSAGEQUEUE_H
