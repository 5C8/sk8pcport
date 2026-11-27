// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MemcardInterfaceImpl: the library's entry point (CreateInstance) and the Xbox 360 memory card
/// interface that runs each request as a task on its own worker thread.
/// The statements sit on the lines of the original source (the asserts report them; PDB line tables).

#include "memcard_interface_impl.h"

#include "gamecallbackprocessor.h"
#include "message_card_removed.h"
#include "task_bootupcheck.h"
#include "task_checkcard.h"
#include "task_delete.h"
#include "task_enum.h"
#include "task_load.h"
#include "task_save.h"
#include "task_save_check.h"
#include "task_setactivecard.h"
#include "task_setautosave.h"
#include "xenon_message_filter.h"
#include "coreallocator/icoreallocator.h"
#include "eathread/eathread.h"
#include "eathread/eathread_thread.h" // EA::Thread::Thread (the tree has no include/eathread/eathread_thread.h)
#include "realmemcard/game_interface.h"
#include "realmemcard/system.h"
#include "realmemcard_core/locale.h"

// The one memory card interface: CreateInstance creates it, Shutdown deletes it.
static RealmcIface::MemcardInterface *imemcard;

namespace RealmcIface {

static RealmcCore::Response::Value MessageChoiceToResponseValue(MessageChoices choice);

} // namespace RealmcIface

namespace Realmc {

/**
  \brief Set the allocator the library takes its memory from.
  \param allocator  The allocator.
*/
// 0x83A54970
void SystemInterface::SetMemoryAllocator(EA::Allocator::ICoreAllocator *allocator)
{
    RealmcCore::GetMemAllocator(allocator);
}
} // namespace Realmc
namespace RealmcIface {

/**
  \brief The worker thread parameters used when the game passes none: a 64 KB stack named "realmemcard_xenon".
         (__forceinline: the binary inlines it into CreateInstance, which plain inline does not reproduce.)
*/
// 0x83A54978
static __forceinline const EA::Thread::ThreadParameters *GetDefaultThreadParameters()
{
    static EA::Thread::ThreadParameters parameters;
    static bool initialized = false;

    if (!initialized)
    {
        parameters.mbSuspended = false;
        parameters.mnPriority = 0;
        parameters.mnProcessor = -1;
        parameters.mnStackSize = 0x10000;
        parameters.mpName = "realmemcard_xenon";
        parameters.mpStack = NULL;
        initialized = true;
    }

    return &parameters;
}

/**
  \brief Set up the library (allocator, string callback, thread parameters) and create the interface once.
*/
// 0x83A56020
MemcardInterface *MemcardInterface::CreateInstance(Realmc::SystemInterface *iSystem, IGameInterface *iGame, const GameInfo &gameInfo)
{
    EA_ASSERT(iSystem != NULL);
    EA_ASSERT(iSystem->mAllocator != NULL);
    EA_ASSERT(iSystem->mGetStrCallback != NULL);

    RealmcCore::GetMemAllocator(iSystem->mAllocator);

    RealmcCore::Locale::SetLocaleGetStrCallback(iSystem->mGetStrCallback);

    const EA::Thread::ThreadParameters *threadParameters = iSystem->mThreadParameters == NULL ? GetDefaultThreadParameters() : iSystem->mThreadParameters;

    // The shared empty message and responses must exist before the first task or message does.


    RealmcCore::ObjectManager::Initialize();

    // Later calls return the interface the first one created.
    if (imemcard == NULL)
    {
        imemcard = new MemcardInterfaceImpl(threadParameters, iGame, gameInfo);


        EA_ASSERT(imemcard);
    }
    return imemcard;
}

/**
  \brief Set up the state mutex, message filter, message queue, game callback processor and user states.
  \param pThreadParameters  Parameters of the worker threads the tasks run on.
  \param iGame              The game's callbacks.
*/
// 0x83A55170
MemcardInterfaceImpl::MemcardInterfaceImpl(const EA::Thread::ThreadParameters *pThreadParameters, IGameInterface *iGame, const GameInfo &gameInfo)
    : MemcardInterface(), mGameInfo(gameInfo.GetGameTitle(), gameInfo.GetCorruptIcon(), gameInfo.GetDefaultDeviceSelectorFlag()),
      mStateMutex(NULL, false), mThread(NULL), mMessageQueue(), mGameCallbackProcessor(NULL), mState(mStateMutex), mThreadParameters(pThreadParameters)
{
    EA_ASSERT(pThreadParameters != NULL);
    EA_ASSERT(iGame != NULL);

    EA::Thread::MutexParameters mtp(true, NULL);
    mStateMutex.Init(&mtp);

    mState.SetMessageFilter(new XenonMessageFilter(&mState));

    // The game takes the queued task messages in Update (GetMessage) and answers them through the
    // GameCallbackProcessor (PostResponse).

    RealmcCore::_ErrorCode mqerr = mMessageQueue.Initialize(-1);

    EA_ASSERT(RealmcCore::ERR_SUCCESS == mqerr);

    mGameCallbackProcessor = new GameCallbackProcessor(iGame, &mMessageQueue);

    EA_ASSERT(mGameCallbackProcessor != NULL);

    for (int userIndex = 0; userIndex < 4; ++userIndex)
    {
        XenonUtil::InitState(mXenonState[userIndex], mGameInfo.GetDefaultDeviceSelectorFlag());
    }
}
// 0x83A56240
MemcardInterfaceImpl::~MemcardInterfaceImpl()
{
    // Stop the message queue, wait for the last task's thread, release the callback processor and user states.
    EA_ASSERT_MSG(TASK_NONE == MemcardTask(mState.GetMainTask()), "Warning. Shutting down realmemcard library. There is still asynchronous task running, you should complete realmemcard operations before releasing the library");

    // The game callback processor and the worker thread use the queue: stop it before they are
    // released.


    RealmcCore::_ErrorCode mqerr = mMessageQueue.ShutDown();
    EA_ASSERT(RealmcCore::ERR_SUCCESS == mqerr);


    CleanupThread();

    delete mGameCallbackProcessor;

    for (int userIndex = 0; userIndex < 4; ++userIndex)
    {
        XenonUtil::CloseState(mXenonState[userIndex]);
    }
}
// 0x83A54A50
void MemcardInterfaceImpl::Shutdown()
{
    // Delete the interface CreateInstance made (no task may be running) and release the library's shared objects.

    mStateMutex.Lock();

    EA_ASSERT(this == imemcard);

    // Clear the instance under the state mutex, so that no other thread sees it while it is deleted.
    MemcardInterface *instance = imemcard;
    imemcard = NULL;
    mStateMutex.Unlock();

    EA_ASSERT(TASK_NONE == mState.GetMainTask());

    delete instance;

    RealmcCore::ObjectManager::Finalize();
}
// RunAsync<T>: 0x83A556D8 SetActiveCardTask, 0x83A557E0 CheckCardTask, 0x83A558E8 BootupCheckTask, 0x83A559F0 SaveCheckTask,
// 0x83A55AF8 SaveTask, 0x83A55C00 SetAutosaveTask, 0x83A55D08 LoadTask, 0x83A55E10 DeleteTask, 0x83A55F18 EnumTask
template <class T> void MemcardInterfaceImpl::RunAsync(T *runnable)
{
    mStateMutex.Lock();
    // One task runs at a time: while one does, the next waits in the state's start queue.
    if (mState.GetCurrentTask() != TASK_NONE)
    {
        mState.PutInStartWaitingQueue(runnable);
        mStateMutex.Unlock();
        return;
    }

    // Start the task on a new worker thread (a plain EA::Thread::Thread from the library's allocator),
    // after releasing the thread of the task that ended.
    CleanupThread();

    runnable->Starting();

    mThread = new (RealmcCore::AllocateMem("RealmcCore::Thread", sizeof(EA::Thread::Thread))) EA::Thread::Thread;

    EA_ASSERT(mThread);

    mStateMutex.Unlock();

    mThread->Begin(RealmcCore::ThrFunction<T>, runnable, mThreadParameters);
}
// 0x83A553F0
void MemcardInterfaceImpl::CleanupThread()
{
    // Wait for the worker thread of the last task to end, then release it.
    if (mThread != NULL)
    {
        mThread->WaitForEnd();
        mThread->~Thread();
        RealmcCore::FreeMemSize(mThread, sizeof(EA::Thread::Thread));
        mThread = NULL;
    }
}
// 0x83A54B50
XenonMemcardState &MemcardInterfaceImpl::CurrentUserXenonState()
{
    return mXenonState[XenonMemcardState::signedUserInd];
}

// 0x83A55450
MemcardTask MemcardInterfaceImpl::Update(unsigned int elapsedTime)
{
    if (mMessageQueue.IsRunning())
    {
        mMessageQueue.GetMessage().Apply(mGameCallbackProcessor);
    }

    MemcardTask mainTask = MemcardTask(mState.GetMainTask());

    if (mainTask == TASK_NONE)
    {
        CleanupThread();

        if (mState.GetAutosaveState() || mState.GetMonitorState() == MONITOR_ON)
        {
            // With autosave or card monitoring on, watch the signed-in user's storage device while no task
            // runs: when the device the user selected is gone, forget it and, if autosave or monitoring is
            // still on, turn autosave off and tell the game (MessageCardRemoved).




            if (CurrentUserXenonState().deviceWasSelectedOnce && XenonUtil::CheckCardChanged(CurrentUserXenonState()) == CR_ERROR)
            {
                CurrentUserXenonState().activeCardData = CardData::Empty();

                if (mState.GetAutosaveState() || mState.GetMonitorState() == MONITOR_ON)
                {
                    static MessageCardRemoved cardRemoved;
                    mState.SetAutosaveState(false);
                    CurrentUserXenonState().autoSave = false;
                    mState.SetMessage(RealmcCore::MemcardState::MESSAGE_SHOW, ID_SAVE_READY);
                    mGameCallbackProcessor->ProcessMessage(&cardRemoved);
                }
            }
        }
    }

    return mainTask;
}
// 0x83A54B68
bool MemcardInterfaceImpl::IsResettable()
{
    return TASK_NONE == MemcardTask(mState.GetMainTask());
}
// 0x83A54B98
void MemcardInterfaceImpl::SetSignedUserIndex(int userInd)
{
    if (XenonMemcardState::signedUserInd != userInd)
    {
        // Switching users while a task runs would change the storage device under the task.
        EA_ASSERT(IsResettable());
    }
    XenonMemcardState::signedUserInd = userInd;
    mState.SetAutosaveState(mXenonState[userInd].autoSave);
}

// 0x83A54C38
void MemcardInterfaceImpl::SetMessageState(MessageState state, unsigned int message)
{
    mState.SetMessage(RealmcCore::MemcardState::MessageState(state), message);
}

/**
  \brief Answer the message the game is showing with the option the player chose.
  \param choice  The player's choice.
*/
// 0x83A555E0
void MemcardInterfaceImpl::MessageDone(MessageChoices choice)
{
    RealmcCore::ResponsePtr(new RealmcCore::Response(MessageChoiceToResponseValue(choice))).Apply(mGameCallbackProcessor);
}

// 0x83A563A0
void MemcardInterfaceImpl::SetActiveCard(CardId cardId, bool displaySelectorNow, DeviceSelectorFlag selectorFlag)
{
    RunAsync(new SetActiveCardTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, cardId, TITLE_DEFAULT, selectorFlag, displaySelectorNow));
}

// 0x83A56430
void MemcardInterfaceImpl::CheckCard(CardId cardId)
{
    RunAsync(new CheckCardTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, cardId, TITLE_DEFAULT));
}

// 0x83A564C0
void MemcardInterfaceImpl::BootupCheck(const BootupCheckParams &parameters)
{
    RunAsync(new BootupCheckTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, parameters));
}

// 0x83A56548
void MemcardInterfaceImpl::SaveCheck(const SaveCheckParams &saveCheckData)
{
    RunAsync(new SaveCheckTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, saveCheckData));
}

// 0x83A56820
void MemcardInterfaceImpl::Save(const char *entryName, const DataBuffer &header, const DataBuffer &body, const SaveInfo &saveInfo, const TitleInfo &titleInfo)
{
    // The header and body are saved as given: no total size (ChunkSave passes one).
    RunAsync(new SaveTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, entryName, header, body, saveInfo, titleInfo, SaveTask::TOTAL_DATA_SIZE_INVALID));
}

// 0x83A56938
void MemcardInterfaceImpl::ChunkSave(const char *entryName, unsigned int totalDataSize, const SaveInfo &saveInfo, const TitleInfo &titleInfo)
{
    // A save of totalDataSize bytes with an empty header and body: the data is not passed here.
    RunAsync(new SaveTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, entryName, DataBuffer(0, NULL), DataBuffer(0, NULL), saveInfo, titleInfo, totalDataSize));
}

// 0x83A565D0
void MemcardInterfaceImpl::SetAutosave(AutosaveState autosave, const SaveCheckParams &saveCheckData)
{
    RunAsync(new SetAutosaveTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, autosave, saveCheckData));
}

// 0x83A54C40
void MemcardInterfaceImpl::SetMonitor(MonitorState state)
{
    mState.SetMonitorState(state);
}

// 0x83A56658
void MemcardInterfaceImpl::Load(LoadEntryInfo &loadInfo, unsigned int loadFlags, const TitleInfo &titleInfo)
{
    RunAsync(new LoadTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, loadInfo, loadFlags, titleInfo));
}

// 0x83A56A58
void MemcardInterfaceImpl::Delete(const char *entryName, const EntryContentName &contentName, const TitleInfo &titleInfo)
{
    RunAsync(new DeleteTask(&mMessageQueue, &mState, CurrentUserXenonState(), entryName, contentName, titleInfo));
}

// 0x83A56B50
void MemcardInterfaceImpl::FindEntries(const char *entryName, bool fast, const TitleInfo &titleInfo, ContentStringFilter *contentFilter)
{
    RunAsync(new EnumTask(&mMessageQueue, &mState, CurrentUserXenonState(), mGameInfo, entryName, titleInfo, contentFilter, fast));
}

/**
  \brief The response value of a message choice (option 1 to 4; anything else is no response).
*/
// 0x83A54C48
static RealmcCore::Response::Value MessageChoiceToResponseValue(MessageChoices choice)
{
    switch (choice)
    {
        case CHOICE_OPTION1:
            return RealmcCore::Response::OPTION1;
        case CHOICE_OPTION2:
            return RealmcCore::Response::OPTION2;
        case CHOICE_OPTION3:
            return RealmcCore::Response::OPTION3;
        case CHOICE_OPTION4:
            return RealmcCore::Response::OPTION4;
        default:
            return RealmcCore::Response::NONE;
    }
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83A54A18: RealmcIface::XenonMemcardState::XenonMemcardState (compiler-generated)
// The unit's other compiler output: the scalar deleting destructors of MessageCardRemoved
// (0x83A54910) and MemcardInterfaceImpl (0x83A566E8), and the atexit destructor of the
// function-local static cardRemoved in MemcardInterfaceImpl::Update (0x84335430).
