// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::DataSysMan: the game's owner of the DataSystem frame store used for replays.

#ifndef MAIN_SIMPRES_DATASYSMAN_H
#define MAIN_SIMPRES_DATASYSMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/scoped_ptr.h"
#include "main/simpres/interfaces/idatasysclient.h"

namespace DataSystem {

class DataMan;
class DataProvider;
class IProvideable;
class IRestoreable;

} // namespace DataSystem

namespace EA {
namespace Jobs {

class JobScheduler;

} // namespace Jobs
} // namespace EA

namespace Sk8 {
namespace Job {

class cJobCodeHandle;

} // namespace Job

/// IDataSysClient implementation: owns the DataSystem::DataMan that records the simulation frame by
/// frame through its providers and restores frames for replay, with the time and streamer controllers.
class DataSysMan : public IDataSysClient
{
    DataSystem::DataMan *mDataMan;
    Job::cJobCodeHandle *mMemCopyJobCodeHandle;
    eastl::scoped_ptr<ITimeController,eastl::smart_ptr_deleter<ITimeController> > mTimeController;
    eastl::scoped_ptr<IStreamerController,eastl::smart_ptr_deleter<IStreamerController> > mStreamerController;
    unsigned int mRestoredFrame;
    bool mWasLastInReplay;
    bool mIsInReplay;

public:
    DataSysMan(EA::Jobs::JobScheduler &jobscheduler);

    virtual ~DataSysMan();

    virtual void SetTimeController(ITimeController *itimecontroller);

    virtual ITimeController *GetTimeController();

    virtual void SetStreamerController(IStreamerController *controller);

    virtual IStreamerController *GetStreamerController();

    virtual unsigned int GetPreviousFrameNumber(unsigned int FrameNumber) const;

    virtual unsigned int GetNextFrameNumber(unsigned int FrameNumber) const;

    virtual unsigned int SkipForward(unsigned int StartingFrameNumber, unsigned int NumFrames) const;

    virtual unsigned int SkipBackward(unsigned int StartingFrameNumber, unsigned int NumFrames) const;

    virtual unsigned int GetLastFrameNumberWritten() const;

    virtual unsigned int GetOldestFrameNumberWritten() const;

    // 0x82CB2B60
    virtual unsigned int GetCurrentRestoredFrame() const
    {
        return mRestoredFrame;
    }

    virtual void EraseAllButLastNFrames(int numframesfromlasttokeep);

    virtual DataSystem::DataProvider *RequestProvider(unsigned int id, DataSystem::IRestoreable *irestoreable, DataSystem::IProvideable *iprovideable, unsigned int required_buffer_size);

    virtual void DeleteProvider(DataSystem::DataProvider *pdataprovider);

    virtual void IgnoreSubmissions();

    virtual void AllowSubmissions();

    virtual void EnableCompression();

    virtual void DisableCompression();

    void SubmitFrame();

    void StepTime(float dT);

    void RestoreFrame();

    virtual void ResetSystem();

    void Ready();

    // 0x82BE9FC8
    DataSystem::DataMan &GetDataMan() const
    {
        return *mDataMan;
    }

    virtual bool IsRestoreAllowed();
};

} // namespace Sk8

#endif // MAIN_SIMPRES_DATASYSMAN_H
