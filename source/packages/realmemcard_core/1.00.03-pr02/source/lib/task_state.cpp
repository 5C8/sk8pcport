// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MemcardState: the shared state of the memory card tasks, guarded by the library's state mutex.
/// No debug info shipped: rebuilt from the binary (assert lines kept; names and order from the Skate 2 PDB).

#include "realmemcard_core/message.h"
#include "realmemcard_core/messagefilter.h"
#include "eaassert/eaassert.h"

namespace RealmcCore {
/** \brief No running task, autosave off, every message shown, the default message filter. */
// 0x83A53150
MemcardState::MemcardState(EA::Thread::Mutex &stateMutex)
    : mStateMutex(stateMutex), mAutosave(false), mMonitorState(0), mHiddenMessages(0), mForceMessages(0), mMessageFilter(NULL)
{
    mMessageFilter = new MessageFilter(this);
}
// 0x83A529A0
MemcardState::~MemcardState()
{
    delete mMessageFilter;
}
/** \brief The task started last (the one running now). \return Its id, 0 when none runs. */
// 0x83A503C8
int MemcardState::GetCurrentTask() const
{
    EA::Thread::AutoMutex lock(mStateMutex);

    if (mRunningTasks.empty())
        return 0;

    return mRunningTasks.back();
}
/** \brief The task started first (the one the game asked for). \return Its id, 0 when none runs. */
// 0x83A50460
int MemcardState::GetMainTask() const
{
    EA::Thread::AutoMutex lock(mStateMutex);

    if (mRunningTasks.empty())
        return 0;

    return mRunningTasks.front();
}
/** \brief Push \p task onto the running tasks. */
// 0x83A54120
void MemcardState::StartTask(int task)
{
    EA::Thread::AutoMutex lock(mStateMutex);
    mRunningTasks.push_back(task);
}

/** \brief Pop \p task, which must be the task started last. */
// 0x83A504F8
void MemcardState::StopTask(int task)
{
    EA::Thread::AutoMutex lock(mStateMutex);
    EA_ASSERT(!mRunningTasks.empty());
    EA_ASSERT(task == mRunningTasks.back());
    mRunningTasks.pop_back();
}

/** \brief Replace the task started last, \p stopTask, with \p startTask. */
// 0x83A541A0
void MemcardState::StopAndStartTask(int stopTask, int startTask)
{
    EA::Thread::AutoMutex lock(mStateMutex);
    EA_ASSERT(!mRunningTasks.empty());
    EA_ASSERT(stopTask == mRunningTasks.back());
    mRunningTasks.pop_back();
    mRunningTasks.push_back(startTask);
}


/** \brief Whether autosave is on. */
// 0x83A4F5F0
bool MemcardState::GetAutosaveState() const
{
    EA::Thread::AutoMutex lock(mStateMutex);
    return mAutosave;
}

/** \brief Turn autosave on or off. */
// 0x83A4F648
void MemcardState::SetAutosaveState(bool state)
{
    EA::Thread::AutoMutex lock(mStateMutex);
    mAutosave = state;
}
/** \brief The card monitor state (whether the card is watched for changes). */
// 0x83A4F688
int MemcardState::GetMonitorState() const
{
    EA::Thread::AutoMutex lock(mStateMutex);
    return mMonitorState;
}

/** \brief Set the card monitor state. */
// 0x83A4F6E0
void MemcardState::SetMonitorState(int state)
{
    EA::Thread::AutoMutex lock(mStateMutex);
    mMonitorState = state;
}


/** \brief Queue \p runnable to start on the library's thread after the task running there. */
// 0x83A53200
void MemcardState::PutInStartWaitingQueue(IRunnableTask *runnable)
{
    EA::Thread::AutoMutex lock(mStateMutex);
    EA_ASSERT(runnable != NULL);
    if (runnable != NULL)
        mTasksWaitingToStart.push(runnable);
}


/** \brief Take the next task waiting to start. \return It, or NULL when none waits. */
// 0x83A52A18
IRunnableTask *MemcardState::GetWaitingToStartTask()
{
    EA::Thread::AutoMutex lock(mStateMutex);

    if (mTasksWaitingToStart.empty())
        return NULL;

    IRunnableTask *task = mTasksWaitingToStart.front();
    mTasksWaitingToStart.pop();
    return task;
}
/**
  \brief Show, hide or force the messages \p message names (MessageId bits): hiding clears their forced bits,
         showing clears both, forcing sets the forced bits and clears the hidden ones.
*/
// 0x83A4F720
void MemcardState::SetMessage(MemcardState::MessageState state, unsigned int message)
{
    EA::Thread::AutoMutex lock(mStateMutex);

    if (state == MESSAGE_HIDE)
    {
        mHiddenMessages |= message;
        mForceMessages &= ~message;
    }
    else if (state == MESSAGE_FORCE)
    {
        mForceMessages |= message;
        mHiddenMessages &= ~message;
    }
    else
    {
        mHiddenMessages &= ~message;
        mForceMessages &= ~message;
    }
}
/** \brief The hidden messages (MessageId bits). */
// 0x83A4F7C0
unsigned int MemcardState::GetHiddenMessages() const
{
    EA::Thread::AutoMutex lock(mStateMutex);
    return mHiddenMessages;
}
/** \brief The forced messages (MessageId bits). */
// 0x83A4F818
unsigned int MemcardState::GetForcedMessages() const
{
    EA::Thread::AutoMutex lock(mStateMutex);
    return mForceMessages;
}

/** \brief Replace the message filter (the state owns it: the old one is deleted). */
// 0x83A4F870
void MemcardState::SetMessageFilter(MessageFilter *messageFilter)
{
    delete mMessageFilter;
    mMessageFilter = messageFilter;
}


/** \brief The message filter. */
// 0x83A4F8C8
MessageFilter &MemcardState::GetMessageFilter()
{
    EA_ASSERT(NULL != mMessageFilter);
    return *mMessageFilter;
}

} // namespace RealmcCore
