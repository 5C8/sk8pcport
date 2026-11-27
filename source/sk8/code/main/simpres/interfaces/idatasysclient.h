// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IDataSysClient: the game's interface to the simulation data system (frame recording and restore).

#ifndef MAIN_SIMPRES_INTERFACES_IDATASYSCLIENT_H
#define MAIN_SIMPRES_INTERFACES_IDATASYSCLIENT_H

#if defined _MSC_VER
    #pragma once
#endif
#include "animcmd/batchedmemcpy.h"
#include "dataman/dataman.h"
namespace DataSystem {

class DataProvider;
class IProvideable;
class IRestoreable;

} // namespace DataSystem

namespace Sk8 {

class IStreamerController;
class ITimeController;

/// Interface of the data system that records the simulation frame by frame and restores recorded
/// frames; DataSysMan implements it. Systems register as data providers (RequestProvider).
class IDataSysClient
{
public:
    // 0x82CACD50
    virtual ~IDataSysClient()
    {
    }

    virtual void ResetSystem() = 0;

    virtual void SetTimeController(ITimeController *itimecontroller) = 0;

    virtual ITimeController *GetTimeController() = 0;

    virtual void SetStreamerController(IStreamerController *controller) = 0;

    virtual IStreamerController *GetStreamerController() = 0;

    virtual unsigned int GetPreviousFrameNumber(unsigned int FrameNumber) const = 0;

    virtual unsigned int GetNextFrameNumber(unsigned int FrameNumber) const = 0;

    virtual unsigned int SkipForward(unsigned int StartingFrameNumber, unsigned int NumFrames) const = 0;

    virtual unsigned int SkipBackward(unsigned int StartingFrameNumber, unsigned int NumFrames) const = 0;

    virtual unsigned int GetLastFrameNumberWritten() const = 0;

    virtual unsigned int GetOldestFrameNumberWritten() const = 0;

    virtual unsigned int GetCurrentRestoredFrame() const = 0;

    virtual DataSystem::DataProvider *RequestProvider(unsigned int id, DataSystem::IRestoreable *irestoreable, DataSystem::IProvideable *iprovideable, unsigned int required_buffer_size) = 0;

    virtual void DeleteProvider(DataSystem::DataProvider *pdataprovider) = 0;

    virtual void IgnoreSubmissions() = 0;

    virtual void AllowSubmissions() = 0;

    virtual void EnableCompression() = 0;

    virtual void DisableCompression() = 0;

    virtual bool IsRestoreAllowed() = 0;

    virtual void EraseAllButLastNFrames(int numframesfromlasttokeep) = 0;
};

} // namespace Sk8

#endif // MAIN_SIMPRES_INTERFACES_IDATASYSCLIENT_H
