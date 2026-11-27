// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageQueue: the queue that passes messages to the memory card thread and responses back.

#ifndef REALMEMCARD_CORE_MESSAGEQUEUE_H
#define REALMEMCARD_CORE_MESSAGEQUEUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "messageerrors.h"
#include "responseptr.h"
#include "EASTL/list.h"
#include "EASTL/queue.h"
#include "eathread/eathread_condition.h"

namespace RealmcCore {

/// Thread-safe queue of memory card messages with their responses: SendMessage queues a message and waits on the queue
/// condition, in steps of the idle timeout, until its response is posted; GetMessage returns the next queued message or
/// the empty one when there is none; PostResponse delivers a response. Initialize starts and ShutDown stops the queue
/// (the others assert mIsRunning). Copying is declared private and has no definition.
class MessageQueue
{
    typedef eastl::queue<MessagePtr,eastl::list<MessagePtr,allocator> > TQueue;
    typedef eastl::list<eastl::pair<MessagePtr,ResponsePtr>,allocator> TResponseList;
    eastl::queue<MessagePtr,eastl::list<MessagePtr,allocator> > mMessageQueue;
    eastl::list<eastl::pair<MessagePtr,ResponsePtr>,allocator> mResponses;
    bool mIsRunning;
    volatile bool mQueQuit;
    EA::Thread::Mutex mQueueMutex;
    EA::Thread::Condition mQueueCondition;
    unsigned int mnIdleTimeoutMilliseconds;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    MessageQueue();

    ~MessageQueue();

    _ErrorCode Initialize(int);

    _ErrorCode ShutDown();

    ResponsePtr SendMessage(const MessagePtr &);

    MessagePtr GetMessage();

    _ErrorCode PostResponse(const MessagePtr &, const ResponsePtr &);

    // 0x83A4F3D8
    bool IsRunning() const
    {
        return mIsRunning;
    }

private:
    MessageQueue(const MessageQueue &);

    MessageQueue &operator=(const MessageQueue &);

    ResponsePtr _WaitForResponse(const MessagePtr &);

    bool _ExtractResponse(const MessagePtr &, ResponsePtr &);
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGEQUEUE_H
