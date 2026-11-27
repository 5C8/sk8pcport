// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System timers: the ITask list ExecuteCommands runs every mixer frame, and the timer clients of
/// the timer manager. (Placement of the four functions in this file is not proven; see Rewrite\stripped.tsv.)
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Adds a task to the timer list; ExecuteCommands calls its RwAudioCoreTimer every mixer frame.
  \param pTask  The task.
*/
// 0x831485C0
void System::AddTimer(ITask *pTask)
{
    mTimerList.Push(&pTask->listDNode);
}

/**
  \brief Removes a task from the timer list.
  \param pTask  The task.
*/
// 0x831485F0
void System::RemoveTimer(ITask *pTask)
{
    mTimerList.Remove(&pTask->listDNode);
}

/**
  \brief Registers a timer client with the timer manager for a stage of the mixer frame.
  \param pClient  The client.
  \param stage    When in the mixer frame it is called.
*/
// 0x8318B058
void System::AddTimerClient(TimerClient *pClient, TimerClient::TimerStage stage)
{
    mTimerManager.AddTimerClient(pClient, stage);
}

// 0x8317F0E8
void System::RemoveTimerClient(TimerClient *pClient)
{
    mTimerManager.RemoveTimerClient(pClient);
}

} // namespace core
} // namespace audio
} // namespace rw
