// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RealTimeController: time controller of live play, which follows the simulation through the data system.

#ifndef MAIN_SIMPRES_REALTIMECONTROLLER_H
#define MAIN_SIMPRES_REALTIMECONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/interfaces/itimecontroller.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"

namespace Sk8 {

class IDataSysClient;

/// Time controller for live play (8 bytes: IgnoreInputTimeController and a pointer to its Implementation). GetTickCount
/// gives the frame and fraction the presentation draws as ITimeController::TimeInfo, Update advances it and IsInReplay
/// returns false.
class RealTimeController : public IgnoreInputTimeController
{
public:
    /// State of RealTimeController (32 bytes). Update turns the elapsed real time, at the sim rate, into whole frames and a
    /// fractional frame to restore, kept behind the last frame number the simulation wrote to the data system (it reports
    /// "Render is too far behind the sim" when it falls too far behind).
    class Implementation
    {
        const IDataSysClient &mDataSys;
        unsigned int mLastFrameNumberWritten;
        unsigned int mFrameNumberToRestore;
        float mFractionalFrameToRestore;
        unsigned int mLastFrameNumberToRestore;
        float mLastFractionalFrameToRestore;
        float mUnAccounteddT;
        float mSimRate;

    public:
        Implementation(const IDataSysClient &datasys);

        ~Implementation();

        ITimeController::TimeInfo GetTickCount() const;

        void Update(float dT);
    };

private:
    RealTimeController::Implementation *mImpl;

public:
    RealTimeController(const IDataSysClient &datasys);

    virtual ~RealTimeController();

    virtual ITimeController::TimeInfo GetTickCount() const;

    virtual void Update(float dT);

    virtual bool IsInReplay() const;
};

} // namespace Sk8

#endif // MAIN_SIMPRES_REALTIMECONTROLLER_H
