// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::IRunnableTask: a memory card task run on the library's worker thread (or
/// synchronously), and ThrFunction, the thread entry point that runs one.

#ifndef REALMEMCARD_CORE_RUNNABLE_TASK_H
#define REALMEMCARD_CORE_RUNNABLE_TASK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "responseptr.h"
#include "eaassert/eaassert.h"
#include "task_state.h"
namespace RealmcCore {

class MessageQueue;

// Thread entry point of a task: run the task pdata points to (a T derived from IRunnableTask), then
// release the reference the thread holds on it.
// 0x83A54CA8: RealmcCore::ThrFunction<RealmcIface::SetActiveCardTask>
template <typename T>
int ThrFunction(void *pdata)
{
    T *runnable = static_cast<T *>(pdata);

    EA_ASSERT(runnable);
    (*runnable)();
    runnable->Release();
    return 0;
}

class MessagePtr;

/// A reference-counted memory card task: Execute does the work when the task runs (operator() on
/// the worker thread, or InvokeSynchronously), SendMessage posts a message to the game through the
/// message queue and waits for the response; the task's state is shared with the library.
class IRunnableTask : public RefCount
{
    MessageQueue *mMessageQueue;
    MemcardState *mTaskState;

public:
    IRunnableTask(MessageQueue *, MemcardState *);

    virtual ~IRunnableTask();

    void Starting();

    int operator()();

    int InvokeSynchronously();

    ResponsePtr SendMessage(const MessagePtr &, unsigned int *);

    bool IsQueueRunning() const;

    const MemcardState &State() const;

    // 0x83A5AA30
    MemcardState &State()
    {
        return *mTaskState;
    }

protected:
    // 0x83A5AA38
    MessageQueue *Queue()
    {
        return mMessageQueue;
    }

    virtual void Finishing();

private:
    virtual void Execute() = 0;

    virtual int GetTaskId() const = 0;
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_RUNNABLE_TASK_H
