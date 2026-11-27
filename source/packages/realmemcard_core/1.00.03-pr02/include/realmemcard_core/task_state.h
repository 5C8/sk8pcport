// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MemcardState: the state the memory-card tasks share (running and waiting tasks, autosave,
/// monitor state, hidden and forced messages, the message filter).
///
/// Recreated: the PDB module file lists name this header, but the tree had no copy; the class moved here from
/// message.h (its functions are in task_state.cpp).

#ifndef REALMEMCARD_CORE_TASK_STATE_H
#define REALMEMCARD_CORE_TASK_STATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "memalloc.h"
#include "EASTL/queue.h"
#include "EASTL/vector.h"
#include "eathread/eathread_mutex.h"

namespace RealmcCore {

class IRunnableTask;
class MessageFilter;

/// State of the memory-card manager: running tasks, tasks waiting to start, autosave and monitor
/// state, hidden and forced messages and the message filter.
class MemcardState
{
public:
    /// How a message is presented: shown, hidden or forced.
    enum MessageState
    {
        MESSAGE_SHOW = 0,
        MESSAGE_HIDE = 1,
        MESSAGE_FORCE = 2,
    };

    typedef eastl::vector<int,allocator> TaskIdList;
    typedef eastl::queue<IRunnableTask *,eastl::deque<IRunnableTask *,allocator,64> > TaskQueue;
private:
    EA::Thread::Mutex &mStateMutex;
    bool mAutosave;
    int mMonitorState;
    eastl::vector<int,allocator> mRunningTasks;
    eastl::queue<IRunnableTask *,eastl::deque<IRunnableTask *,allocator,64> > mTasksWaitingToStart;
    unsigned int mHiddenMessages;
    unsigned int mForceMessages;
    MessageFilter *mMessageFilter;

public:
    MemcardState(EA::Thread::Mutex &);

    ~MemcardState();

    int GetCurrentTask() const;

    int GetMainTask() const;

    void StartTask(int);

    void StopTask(int);

    void StopAndStartTask(int, int);

    bool GetAutosaveState() const;

    void SetAutosaveState(bool);

    int GetMonitorState() const;

    void SetMonitorState(int);

    void PutInStartWaitingQueue(IRunnableTask *);

    IRunnableTask *GetWaitingToStartTask();

    void SetMessage(MemcardState::MessageState, unsigned int);

    void SetMessageFilter(MessageFilter *);

    MessageFilter &GetMessageFilter();

    unsigned int GetHiddenMessages() const;

    unsigned int GetForcedMessages() const;

private:
    MemcardState &operator=(MemcardState &);
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_TASK_STATE_H
