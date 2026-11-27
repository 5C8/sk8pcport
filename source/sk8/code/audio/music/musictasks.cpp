// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::MusicTask and its kinds: the steps of the music system's load, stream and fade
/// sequences, each run by the scheduler and followed by the tasks chained after it.
#include "musictasks.h"

#include "musicsystem.h"
#include "audio/audioassetmanager.h"
#include "audio/SFXObj/sfxobjbase.hpp"
#include "interfaces/ischeduler.h"
#include "path/ipathtoreal.h"
#include "path/ipathtrack.h"
#include "path/path.h"
#include "rw/audio/core/system.h"

/// PATH_volumefade fade times are milliseconds.
#define MUSICTASK_MS_PER_SECOND 1000.0
/// The fade slot MusicFadeTask uses.
#define MUSICTASK_FADE_NUM 1

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;

const int MusicTask::MAX_FOLLOW_TASKS = 4;

/**
  \brief Makes a ready task with no follow tasks.
  \param musicSystem  The music system the task works on.
*/
// 0x828DD058
MusicTask::MusicTask(MusicSystem *musicSystem)
: mpMusicSystem(musicSystem),
      mFollowTasks(),
      mStatus(TASK_READY),
      mTime(0.0f),
      mScheduler(NULL),
      mTaskHandle(0)
{
}

// 0x828DD0B8
MusicTask::~MusicTask()
{
}

/**
  \brief Starts the task: remembers the frame time, scheduler and task handle (handed on to the
         follow tasks) and makes the task busy.
*/
// 0x828C62B0
void MusicTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    mTime = dT;
    mScheduler = scheduler;
    mTaskHandle = taskhandle;
    mStatus = TASK_BUSY;
}

// 0x828C62D0
const char *MusicTask::GetTaskName() const
{
    return "MusicTask";
}

// 0x828C62E0
MusicTask::eTaskStatus MusicTask::GetStatus()
{
    return mStatus;
}

// 0x828C62F0
bool MusicTask::Failed()
{
    return mStatus > TASK_COMPLETE;
}

// 0x828C6318
bool MusicTask::IsStarted()
{
    return mStatus > TASK_READY;
}

/**
  \brief Returns whether the task and the follow tasks it started are finished; once every follow
         task is done, the task becomes complete.
*/
// 0x828D0CB8
bool MusicTask::IsDone()
{
    if (mStatus > TASK_PENDING_SUBTASKS)
        return true;
    if (mStatus < TASK_PENDING_SUBTASKS)
        return false;

    eastl::vector<MusicTask *>::iterator followTaskEnd = mFollowTasks.end();
    for (eastl::vector<MusicTask *>::iterator followTask = mFollowTasks.begin(); followTask < followTaskEnd; ++followTask)
    {
        if (*followTask != NULL && !(*followTask)->IsDone())
            return false;
    }

    SetStatus(TASK_COMPLETE);
    return true;
}

/**
  \brief Sets the task's status; completing a task that has not started its follow tasks yet starts
         them and leaves the task pending on them instead.
*/
// 0x828D0D78
void MusicTask::SetStatus(MusicTask::eTaskStatus status)
{
    if (mStatus < TASK_PENDING_SUBTASKS && status == TASK_COMPLETE)
    {
        eastl::vector<MusicTask *>::iterator followTaskEnd = mFollowTasks.end();
    for (eastl::vector<MusicTask *>::iterator followTask = mFollowTasks.begin(); followTask < followTaskEnd; ++followTask)
        {
            if (*followTask != NULL)
                (*followTask)->OnTask(mTime, mScheduler, mTaskHandle);
        }

        mStatus = TASK_PENDING_SUBTASKS;
    }
    else
    {
        mStatus = status;
    }
}

/**
  \brief Adds a task to start when this one completes.
*/
// 0x828FE9B0
void MusicTask::AddFollowTask(MusicTask *followTask)
{
    mFollowTasks.push_back(followTask);
}

/**
  \brief Makes a task that loads a music file synchronously.
  \param musicSystem  The music system, told when the file is loaded.
  \param fileName     The file.
  \param bankID       The sound bank it loads into.
  \param sfxID        Its slot in the bank (and the music system's load ID).
*/
// 0x828DD120
MusicSyncLoadTask::MusicSyncLoadTask(MusicSystem *musicSystem, const char *fileName, eBankID bankID, int sfxID)
: MusicTask(musicSystem),
      mFileName(fileName),
      mBankID(bankID),
      mSfxID(sfxID)
{
}

/**
  \brief Starts the task: loads the file unless it is already there.
*/
// 0x828F9F80
void MusicSyncLoadTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    MusicTask::OnTask(dT, scheduler, taskhandle);

    if (!IsDone())
        AudioAssetManagerSingleton::Get().SyncLoad(mFileName, mBankID, mSfxID, eAssetType_Data, 0);
}

/**
  \brief Returns whether the file has been loaded (and handed to the music system, which may fail
         the task) and the follow tasks are done.
*/
// 0x828DD1F8
bool MusicSyncLoadTask::IsDone()
{
    bool isDone = MusicTask::IsDone();
    if (!isDone)
    {
        char *fileData = AudioAssetManagerSingleton::Get().GetData(mBankID, mSfxID);
        if (fileData != NULL)
        {
            if (mpMusicSystem->FileLoadComplete(fileData, mSfxID) < 0)
                MusicTask::SetStatus(TASK_FAILED);
            else
                isDone = true;
        }
    }

    if (isDone)
        MusicTask::SetStatus(TASK_COMPLETE);
    return MusicTask::IsDone();
}

/**
  \brief Makes a task that loads a music file asynchronously for an SFX object.
  \param musicSystem  The music system, told when the file is loaded.
  \param fileName     The file.
  \param bankID       The sound bank it loads into.
  \param sfxID        Its slot in the bank (and the music system's load ID).
  \param sfxObj       The SFX object the load is for.
*/
// 0x828DD318
MusicAsyncLoadTask::MusicAsyncLoadTask(MusicSystem *musicSystem, const char *fileName, eBankID bankID, int sfxID, SFXObjBase *sfxObj)
: MusicSyncLoadTask(musicSystem, fileName, bankID, sfxID),
      mSfxObj(sfxObj)
{
}

/**
  \brief Starts the task: starts loading the file unless it is already there.
*/
// 0x828FC730
void MusicAsyncLoadTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    MusicTask::OnTask(dT, scheduler, taskhandle);

    if (!IsDone())
        AudioAssetManagerSingleton::Get().AsyncLoad(mFileName, mBankID, mSfxID, eAssetType_Data, 0, mSfxObj);
}

/**
  \brief Returns whether the file has been loaded (and handed to the music system, which may fail
         the task) and the follow tasks are done.
*/
// 0x828DD3F0
bool MusicAsyncLoadTask::IsDone()
{
    bool isDone = MusicTask::IsDone();
    if (!isDone)
    {
        char *fileData = AudioAssetManagerSingleton::Get().GetData(mBankID, mSfxID);
        if (fileData != NULL)
        {
            if (mpMusicSystem->FileLoadComplete(fileData, mSfxID) < 0)
                MusicTask::SetStatus(TASK_FAILED);
            else
                isDone = true;
        }
    }

    if (isDone)
        MusicTask::SetStatus(TASK_COMPLETE);
    return MusicTask::IsDone();
}

/**
  \brief Makes a task that creates a stream track.
*/
// 0x828DD510
MusicCreateStreamTask::MusicCreateStreamTask(MusicSystem *musicSystem, int trackID)
: MusicTask(musicSystem),
      mTrackID(trackID)
{
}

/**
  \brief Creates the stream track; the task completes, or fails when no track is made.
*/
// 0x828C6340
void MusicCreateStreamTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    MusicTask::OnTask(dT, scheduler, taskhandle);
    MusicTask::eTaskStatus status = TASK_COMPLETE;
    if (mpMusicSystem->CreateStreamTrack(mTrackID) < 0)
        status = TASK_FAILED;
    SetStatus(status);
}

/**
  \brief Makes a task that switches the music to a stream track.
*/
// 0x828DD5D8
MusicAcquireStreamTask::MusicAcquireStreamTask(MusicSystem *musicSystem, int trackID)
: MusicTask(musicSystem),
      mTrackID(trackID)
{
}

/**
  \brief Returns whether the switch to the stream track succeeded and the follow tasks are done.
*/
// 0x828D0E20
bool MusicAcquireStreamTask::IsDone()
{
    bool isDone = MusicTask::IsDone();
    if (!isDone)
        isDone = mpMusicSystem->SwitchStreamTrack(mTrackID, false) >= 0;
    if (isDone)
        MusicTask::SetStatus(TASK_COMPLETE);
    return MusicTask::IsDone();
}

/**
  \brief Makes a task that caches a stream track's data.
  \param musicSystem  The music system.
  \param fileName     The stream file.
  \param trackID      The track.
  \param subbank      The track's sub bank.
  \param synchronous  Whether the data is read synchronously.
*/
// 0x828DD6A0
MusicCacheStreamDataTask::MusicCacheStreamDataTask(MusicSystem *musicSystem, const char *fileName, int trackID, int subbank, bool synchronous)
: MusicTask(musicSystem),
      mFileName(fileName),
      mTrackID(trackID),
      mSubBank(subbank),
      mSynchronous(synchronous)
{
}

/**
  \brief Caches the track's stream data (in the synchronous file mode when asked); the task
         completes, or fails when the track has no cache.
*/
// 0x828C63C8
void MusicCacheStreamDataTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    Path::SynchMode synchMode = Path::IPathToReal::realimp->GetSynchMode();
    if (mSynchronous)
        Path::IPathToReal::realimp->SetSynchMode(Path::FILELOAD_SYNC);
    PATH_cachestreamdata(mTrackID, NULL, 0);
    Path::IPathToReal::realimp->SetSynchMode(synchMode);

    char *filemem = NULL;
    int filebytes = 0;
    int relinquish = 0;
    PATH_gettrackimp(mTrackID)->GetStreamCache(filemem, filebytes, relinquish);

    MusicTask::OnTask(dT, scheduler, taskhandle);
    MusicTask::eTaskStatus status = TASK_COMPLETE;
    if (filemem == NULL)
        status = TASK_FAILED;
    SetStatus(status);
}

/**
  \brief Makes a task that is done once a time has passed (on the audio core's clock).
  \param musicSystem  The music system.
  \param waitTime     The time in seconds.
*/
// 0x828DD778
MusicWaitTask::MusicWaitTask(MusicSystem *musicSystem, double waitTime)
: MusicTask(musicSystem),
      mWaitTime(waitTime),
      mStartTime(0.0)
{
    mStartTime = rw::audio::core::System::GetInstance()->GetTime();
}

/**
  \brief Returns whether the wait time has passed and the follow tasks are done.
*/
// 0x828D0EC0
bool MusicWaitTask::IsDone()
{
    bool isDone = MusicTask::IsDone();
    if (!isDone)
        isDone = rw::audio::core::System::GetInstance()->GetTime() > mStartTime + mWaitTime;
    if (isDone)
        MusicTask::SetStatus(TASK_COMPLETE);
    return MusicTask::IsDone();
}

/**
  \brief Makes a task that sends an event to a stream track.
*/
// 0x828DD898
MusicEventTask::MusicEventTask(MusicSystem *musicSystem, int trackID, int eventID)
: MusicTask(musicSystem),
      mTrackID(trackID),
      mEventID(eventID)
{
}

/**
  \brief Sends the event; the task completes, or fails when PATH_event fails.
*/
// 0x828C6510
void MusicEventTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    MusicTask::OnTask(dT, scheduler, taskhandle);
    MusicTask::eTaskStatus status = TASK_COMPLETE;
    if (PATH_event(mTrackID, mEventID) < 0)
        status = TASK_FAILED;
    SetStatus(status);
}

/**
  \brief Makes a task that fades a stream track to a volume.
  \param musicSystem  The music system.
  \param trackID      The track.
  \param fadeTo       The volume to fade to.
  \param fadeTime     The fade time in seconds (the task waits for it).
*/
// 0x828DD968
MusicFadeTask::MusicFadeTask(MusicSystem *musicSystem, int trackID, int fadeTo, double fadeTime)
: MusicWaitTask(musicSystem, fadeTime),
      mTrackID(trackID),
      mFadeTo(fadeTo)
{
}

/**
  \brief Starts the fade; the task fails when PATH_volumefade fails, else it is done once the fade
         time has passed.
*/
// 0x828C6598
void MusicFadeTask::OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle)
{
    MusicTask::OnTask(dT, scheduler, taskhandle);
    if (PATH_volumefade(mTrackID, mFadeTo, (int)(mWaitTime * MUSICTASK_MS_PER_SECOND), MUSICTASK_FADE_NUM) < 0)
        SetStatus(TASK_FAILED);
}

// 0x828C6650
MusicTaskBuilder::MusicTaskBuilder()
: mHeadTask(NULL),
      mTailTask(NULL)
{
}

/**
  \brief Adds a task to the chain. The first task becomes the head (and tail); every later task
         follows the tail task, which is not moved on, so all of them start when the first completes.
*/
// 0x828C6668
void MusicTaskBuilder::AddTask(MusicTask *task)
{
    if (task != NULL)
    {
        if (mHeadTask == NULL)
        {
            mTailTask = task;
            mHeadTask = task;
        }
        else
        {
            mTailTask->AddFollowTask(task);
        }
    }
}

// 0x828C66B0
MusicTask *MusicTaskBuilder::HeadTask()
{
    return mHeadTask;
}

} // namespace Audio
} // namespace Sk8
