// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::IRunnableTask: a memory card task, run on the library's thread or synchronously.
/// No debug info shipped: rebuilt from the binary (assert lines kept; names and order from the Skate 2 PDB).
#include "realmemcard_core/runnable_task.h"
#include "realmemcard_core/messagefilter.h"
#include "realmemcard_core/messagequeue.h"
namespace RealmcCore {
/** \brief A task of \p taskState that talks to the game through \p messageQueue; it holds a reference to itself. */
// 0x83A50258
IRunnableTask::IRunnableTask(MessageQueue *messageQueue, MemcardState *taskState) : mMessageQueue(messageQueue), mTaskState(taskState)
{
    AddRef();
    EA_ASSERT(mMessageQueue);
    EA_ASSERT(mTaskState);
}
// 0x83A4F558
IRunnableTask::~IRunnableTask()
{
}



/** \brief Make this task the running task of its state (before it runs on the thread). */
// 0x83A543D8
void IRunnableTask::Starting()
{
    mTaskState->StartTask(GetTaskId());
}
/** \brief Run the task on the library's thread (ThrFunction), then each task queued to start meanwhile. \return 0. */
// 0x83A54420
int IRunnableTask::operator()()
{
    mTaskState->GetMessageFilter().Reset();
    Execute();
    Finishing();
    int taskId = GetTaskId();
    for (IRunnableTask *task = mTaskState->GetWaitingToStartTask(); task != NULL; task = mTaskState->GetWaitingToStartTask())
    {
        mTaskState->StopAndStartTask(taskId, task->GetTaskId());
        taskId = task->GetTaskId();

        mTaskState->GetMessageFilter().Reset();
        task->Execute();
        task->Finishing();

        task->Release(); // the reference the queue held
    }

    mTaskState->StopTask(taskId);
    return 0;
}



/** \brief Run the task on the calling thread, as the running task of its state. \return 0. */
// 0x83A545A0
int IRunnableTask::InvokeSynchronously()
{
    Starting();
    Execute();
    Finishing();
    mTaskState->StopTask(GetTaskId());
    return 0;
}
// 0x83A4F568
void IRunnableTask::Finishing()
{
}








/** \brief Filter \p msg and, unless the filter answers it, send it to the game and wait; \p timeSent (may be NULL)
           gets the time the response came, kTimeoutNone when the filter answered. \return The response. */
// 0x83A54630
ResponsePtr IRunnableTask::SendMessage(const MessagePtr &msg, unsigned int *timeSent)
{

    EA_ASSERT(mMessageQueue);
    EA_ASSERT(mTaskState);

    if (timeSent != NULL)
        *timeSent = EA::Thread::kTimeoutNone;

    ResponsePtr response = mTaskState->GetMessageFilter().FilterMessage(msg);
    if (!(MessageFilter::RESPONSE_CONTINUE() == response))
        return response; // the filter answered

    response = mMessageQueue->SendMessage(msg);
    if (timeSent != NULL)
        *timeSent = EA::Thread::GetThreadTime();
    return response;
}







/** \brief Whether the message queue runs (it stops at shutdown). */
// 0x83A4F570
bool IRunnableTask::IsQueueRunning() const
{
    EA_ASSERT(mMessageQueue);
    return mMessageQueue->IsRunning();
}

} // namespace RealmcCore
