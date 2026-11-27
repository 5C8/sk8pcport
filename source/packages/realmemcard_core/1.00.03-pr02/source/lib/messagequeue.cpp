// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageQueue: the queue that passes messages to the memory card thread and responses back.
/// The library shipped without debug info: rebuilt from the binary (layout follows the assert lines; names of locals
/// are reconstructions or the Skate 2 PDB's; the order of the definitions follows the Skate 2 PDB's lines).

#include "realmemcard_core/messagequeue.h"
#include "EASTL/algorithm.h"
#include "eaassert/eaassert.h"
#include "eathread/eathread.h"

namespace RealmcCore {

/// find_if predicate over the response list: the entry whose message is mToFind (Skate 2 PDB type, members inline).
struct message_equal
{
    typedef eastl::pair<MessagePtr,ResponsePtr> first_argument_type;
    typedef MessagePtr second_argument_type;
    typedef bool result_type;

    MessagePtr mToFind;

    // 0x83A511E8
    message_equal(const MessagePtr &toFind) : mToFind(toFind)
    {
    }

    // 0x83A4F3E0
    bool operator()(eastl::pair<MessagePtr,ResponsePtr> &entry) const
    {
        return entry.first == mToFind;
    }
};

/** \brief A stopped queue: Initialize starts it. The idle timeout of SendMessage's waits defaults to 6 seconds. */
// 0x83A53F58
MessageQueue::MessageQueue()
    : mIsRunning(false), mQueQuit(false), mQueueMutex(NULL, false), mQueueCondition(NULL, false), mnIdleTimeoutMilliseconds(6000)
{
}
// 0x83A53DF8
MessageQueue::~MessageQueue()
{
}
/** \brief Start the queue (its mutex and condition); \p idleTimeoutMillisec < 0 keeps the wait step. \return ERR_SUCCESS. */
// 0x83A4F3F8
_ErrorCode MessageQueue::Initialize(int idleTimeoutMillisec)
{
    if (!mIsRunning)
    {
        if (idleTimeoutMillisec >= 0)
            mnIdleTimeoutMilliseconds = idleTimeoutMillisec;

        // Both are shared between the game and the memory card thread.
        EA::Thread::ConditionParameters mtp(true, NULL);
        mQueueCondition.Init(&mtp);
        EA::Thread::MutexParameters mnp(true, NULL);
        mQueueMutex.Init(&mnp);

        mIsRunning = true;
    }

    return ERR_SUCCESS;
}
/** \brief Stop the queue: wake the senders (mQueQuit), then wait up to 10 x 10 ms for the pending responses
           to be collected; it stops running once none is left. \return ERR_SUCCESS. */
// 0x83A50030
_ErrorCode MessageQueue::ShutDown()
{
    if (mIsRunning)
    {
        mQueueMutex.Lock();
        mQueQuit = true;
        mQueueMutex.Unlock();
        mQueueCondition.Signal(true);

        int retries = 10;
        while (mIsRunning && retries-- > 0)
        {
            mQueueMutex.Lock();
            mIsRunning = !mResponses.empty();
            mQueueMutex.Unlock();
            EA::Thread::ThreadSleep(10);
        }
    }

    return ERR_SUCCESS;
}




/**
  \brief Queue a message for the memory card thread (unless the queue is quitting) and wait for its response.
  \return The response, or the empty response when the queue quit first.
*/
// 0x83A54308
ResponsePtr MessageQueue::SendMessage(const MessagePtr &msg)
{
    EA_ASSERT_MSG(mIsRunning, "MessageQueue was not initialized or was ShutDown().");

    mQueueMutex.Lock();
    if (!mQueQuit)
        mMessageQueue.push(msg);
    mQueueMutex.Unlock();

    return _WaitForResponse(msg);
}



/** \brief Take the next queued message. \return It, or the empty message when the queue is empty. */
// 0x83A539E8
MessagePtr MessageQueue::GetMessage()
{
    EA_ASSERT_MSG(mIsRunning, "MessageQueue was not initialized or was ShutDown().");

    MessagePtr message(MessagePtr::EMPTY_MESSAGE());

    mQueueMutex.Lock();
    if (!mMessageQueue.empty())
    {
        message = mMessageQueue.front();
        mMessageQueue.pop();
    }
    mQueueMutex.Unlock();

    return message;
}

/** \brief Hand the response to \p message to its waiting sender. \return ERR_SUCCESS. */
// 0x83A53AD0
_ErrorCode MessageQueue::PostResponse(const MessagePtr &message, const ResponsePtr &response)
{
    EA_ASSERT_MSG(mIsRunning, "MessageQueue was not initialized or was ShutDown().");

    mQueueMutex.Lock();
    mResponses.push_back(eastl::pair<MessagePtr,ResponsePtr>(message, response));
    mQueueMutex.Unlock();

    mQueueCondition.Signal(true);
    return ERR_SUCCESS;
}
/**
  \brief Wait, in steps of the idle timeout, until the response to \p message is posted or the queue quits;
         other senders' responses wake them (Signal) when they are not ours.
  \return The response, or the empty response when the queue quit (or a wait failed) first.
*/
// 0x83A53FF8
ResponsePtr MessageQueue::_WaitForResponse(const MessagePtr &message)
{
    ResponsePtr response;
    bool found = false;

    mQueueMutex.Lock();
    while (!mQueQuit && !found)
    {
        if (!mResponses.empty() && !mQueQuit && _ExtractResponse(message, response))
            found = true;

        // Responses left for other senders: let them look.
        if (!mQueQuit && !mResponses.empty())
            mQueueCondition.Signal(true);

        if (!found)
        {
            if (mQueueCondition.Wait(&mQueueMutex, EA::Thread::GetThreadTime() + mnIdleTimeoutMilliseconds) == EA::Thread::Condition::kResultError)
                mQueQuit = true;
        }
    }
    mQueueMutex.Unlock();

    return response;
}















/**
  \brief Take the response to \p message out of the response list (the caller holds the queue mutex).
  \param response  Receives the response when found.
  \return Whether it was found.
*/
// 0x83A53E40
bool MessageQueue::_ExtractResponse(const MessagePtr &message, ResponsePtr &response)
{
    TResponseList::iterator it = eastl::find_if(mResponses.begin(), mResponses.end(), message_equal(message));
    if (it != mResponses.end())
    {
        response = it->second;
        mResponses.erase(it);
        return true;
    }

    return false;
}

} // namespace RealmcCore
