// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::DataSysMan: the game's data system client, which records and restores simulation frames.

#include "datasysman.h"

#include "streamercontroller.h"
#include "dataman/dataman.h"
#include "dataman/dataprovider.h"
#include "dataman/datatracking/util/datatracking_memory.h"
#include "dataman/iprovideable.h"
#include "dataman/irestoreable.h"
#include "generated/eventsys/messages/cmsgpresisinreplay.h"
#include "job_manager/job_scheduler.h"
#include "presentation/interfaces/itimecontroller.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"

#if defined(SK8_PC)
#include "sk8pc/pace.h"
#endif

namespace Sk8 {

/**
  \brief Points the data system at the DataMan memory category and creates the frame store
         (16 providers, 5400 frames, 5 MB of frame data, a 256 KB temporary buffer) and the
         game's streamer controller.
  \param jobscheduler  The job scheduler the data system runs its jobs on.
*/
// 0x82CB4E70
DataSysMan::DataSysMan(EA::Jobs::JobScheduler &jobscheduler)
{
    DataSystem::DataSys_SetCoreAllocator(&TheXAllocator::Get().GetCoreAllocator(kMemCategory_DataMan));
    DataSystem::DataSys_SetIResourceAllocator(&TheXAllocator::Get().GetResourceAllocator(kMemCategory_DataMan));

    // No memory-copy job code is loaded: the frame store gets a local entry point without code.
    mMemCopyJobCodeHandle = NULL;
    EA::Jobs::EntryPoint unusedEntryPoint(EA::Jobs::JOB_ENVIRONMENT_LOCAL, NULL, 0);

    mDataMan = new (kMemCategory_DataMan, "DataSystem::DataMan", EA::Allocator::MEM_PERM) DataSystem::DataMan(jobscheduler, unusedEntryPoint, 16, -1, 5400, 0x500000, 0x40000, 0.6f);
    mWasLastInReplay = false;
    mIsInReplay = false;
    mRestoredFrame = 0;
    mStreamerController.reset(CreateGameStreamerController());
}

/**
  \brief Purges and deletes the frame store; the controllers are deleted with their scoped
         pointers.
*/
// 0x82CB2A78
DataSysMan::~DataSysMan()
{
    delete mDataMan;
    mDataMan = NULL;
}

/**
  \brief Replaces (and deletes) the time controller and takes over its replay state.
  \param itimecontroller  The new time controller; the data system owns it.
*/
// 0x82CB2B70
void DataSysMan::SetTimeController(ITimeController *itimecontroller)
{
    mTimeController.reset(itimecontroller);
    mIsInReplay = mTimeController->IsInReplay();
}

// 0x82CAF340
ITimeController *DataSysMan::GetTimeController()
{
    return mTimeController.get();
}

/**
  \brief Replaces (and deletes) the streamer controller.
  \param controller  The new streamer controller; the data system owns it.
*/
// 0x82CB2C08
void DataSysMan::SetStreamerController(IStreamerController *controller)
{
    mStreamerController.reset(controller);
}

// 0x82CAF350
IStreamerController *DataSysMan::GetStreamerController()
{
    return mStreamerController.get();
}

// 0x82CAD028
unsigned int DataSysMan::GetPreviousFrameNumber(unsigned int FrameNumber) const
{
    return mDataMan->GetPreviousFrameNumber(FrameNumber);
}

// 0x82CAD038
unsigned int DataSysMan::GetNextFrameNumber(unsigned int FrameNumber) const
{
    return mDataMan->GetNextFrameNumber(FrameNumber);
}

/**
  \brief Steps forward through the recorded frames.
  \param StartingFrameNumber  The frame to start from.
  \param NumFrames            How many recorded frames to skip.
  \return                     The frame reached.
*/
// 0x82CAD048
unsigned int DataSysMan::SkipForward(unsigned int StartingFrameNumber, unsigned int NumFrames) const
{
    return mDataMan->SkipForward(StartingFrameNumber, NumFrames);
}

// 0x82CAD058
unsigned int DataSysMan::SkipBackward(unsigned int StartingFrameNumber, unsigned int NumFrames) const
{
    return mDataMan->SkipBackward(StartingFrameNumber, NumFrames);
}

// 0x82CAD068
unsigned int DataSysMan::GetLastFrameNumberWritten() const
{
    return mDataMan->GetLastFrameNumberWritten();
}

// 0x82CAD078
unsigned int DataSysMan::GetOldestFrameNumberWritten() const
{
    return mDataMan->GetOldestFrameNumberWritten();
}

/**
  \brief Drops every recorded frame except the newest ones.
  \param numframesfromlasttokeep  How many of the newest frames to keep.
*/
// 0x82CAD088
void DataSysMan::EraseAllButLastNFrames(int numframesfromlasttokeep)
{
    mDataMan->EraseAllButLastNFrames(numframesfromlasttokeep);
}

/**
  \brief Registers a data provider: an object whose state is recorded every frame and
         restored for replay.
  \param id                    The provider's id.
  \param irestoreable          Restores the object from recorded data.
  \param iprovideable          Writes the object's data into a frame.
  \param required_buffer_size  The provider's per-frame data size.
  \return                      The new provider.
*/
// 0x82CAD098
DataSystem::DataProvider *DataSysMan::RequestProvider(unsigned int id, DataSystem::IRestoreable *irestoreable, DataSystem::IProvideable *iprovideable, unsigned int required_buffer_size)
{
    return mDataMan->RequestProvider(id, irestoreable, iprovideable, required_buffer_size);
}

// 0x82CAD0A8
void DataSysMan::DeleteProvider(DataSystem::DataProvider *pdataprovider)
{
    mDataMan->DeleteProvider(pdataprovider);
}

// 0x82CAD0B8
bool DataSysMan::IsRestoreAllowed()
{
    return mDataMan->IsRestoreAllowed();
}

/**
  \brief Records the current simulation frame: gathers the data of every provider.
*/
// 0x82CB8930
void DataSysMan::SubmitFrame()
{
    PROFILE_FUNCTION();
    mDataMan->GatherAllData();
#if defined(SK8_PC)
    sk8pc::PaceFrameStored(mDataMan->GetLastFrameNumberWritten());   // arrival time for the PC clock
#endif
}

// 0x82CAF360
void DataSysMan::StepTime(float dT)
{
    mTimeController->Update(dT);
}

/**
  \brief Restores the frame the time controller is at (rewinding plays the data back at a
         negative rate) and tells the simulation when the replay state changed.
*/
// 0x82CB5090
void DataSysMan::RestoreFrame()
{
    ITimeController::TimeInfo curtime = mTimeController->GetTickCount();
    const bool isRewinding = curtime._TimeDirection == ITimeController::kTimeControllerTimeDirection_Rewinding;

    mDataMan->RestoreData(curtime._frame, curtime._delta, isRewinding ? curtime._rate * -1.0f : curtime._rate, isRewinding);
    mRestoredFrame = curtime._frame;

    if (mWasLastInReplay != mIsInReplay)
    {
        cMsgPresIsInReplay msg(mIsInReplay);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    mWasLastInReplay = mIsInReplay;
}

/**
  \brief Leaves any replay (telling the simulation) and empties the frame store.
*/
// 0x82CB51E8
void DataSysMan::ResetSystem()
{
    mWasLastInReplay = false;
    mIsInReplay = false;

    cMsgPresIsInReplay msg(false);
    TheSimulation::Get().GetBroadcaster().SendMsg(msg);

    mRestoredFrame = 0;
    mDataMan->Reset();
}

// 0x82CAD0C8
void DataSysMan::Ready()
{
    mDataMan->Ready();
}

// 0x82CAD0D8
void DataSysMan::IgnoreSubmissions()
{
    mDataMan->IgnoreSubmissions();
}

// 0x82CAD0E8
void DataSysMan::AllowSubmissions()
{
    mDataMan->AllowSubmissions();
}

// 0x82CAD0F8
void DataSysMan::EnableCompression()
{
    mDataMan->EnableCompression();
}

// 0x82CAD108
void DataSysMan::DisableCompression()
{
    mDataMan->DisableCompression();
}

} // namespace Sk8
