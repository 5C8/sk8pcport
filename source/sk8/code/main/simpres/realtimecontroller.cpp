// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RealTimeController: time controller of live play, which follows the simulation through the
/// data system a few frames behind the last frame it wrote. The #line directives put each assert on
/// the line the binary passes.

#include "realtimecontroller.h"

#include "main/simpres/interfaces/idatasysclient.h"
#include "physics/phystypes.h"
#include "presentation/presentation.h"

#include <math.h>

#if defined(SK8_PC)
#include "sk8pc/pace.h"
#endif

namespace Sk8 {

enum
{
    /// No frame (the data system's frame numbers are 25-bit; all ones is none).
    kInvalidFrameNumber = 0x1FFFFFF,
};

// 0x82CAD748
RealTimeController::Implementation::Implementation(const IDataSysClient &datasys)
    : mDataSys(datasys)
    , mLastFrameNumberWritten(kInvalidFrameNumber)
    , mFrameNumberToRestore(kInvalidFrameNumber)
    , mFractionalFrameToRestore(1.0f)
    , mLastFrameNumberToRestore(0)
    , mLastFractionalFrameToRestore(0.0f)
    , mUnAccounteddT(0.0f)
    , mSimRate(kUpdateTime)
{
}

// 0x82CAD7B0
RealTimeController::Implementation::~Implementation()
{
}

/**
  \brief The frame to restore and the fraction of it, always advancing; the rate is the simulation
         speed (1 at full speed, 0 while the sim rate is not positive).
*/
// 0x82CAD7B8
ITimeController::TimeInfo RealTimeController::Implementation::GetTickCount() const
{
    float rate;
    if (mSimRate > 0.0f)
    {
        rate = kUpdateTime / mSimRate;
    }
    else
    {
        rate = 0.0f;
    }

    return ITimeController::TimeInfo(mFrameNumberToRestore, mFractionalFrameToRestore, rate, ITimeController::kTimeControllerTimeDirection_Advancing);
}

/**
  \brief Advances the frame to restore by the real time elapsed, scaled to the simulation's rate,
         and by as many more frames as it lags behind the last frame written (beyond the frames the
         sim rate needs plus lagbase); keeps the fraction of the next frame. Nothing happens until
         the simulation has written a frame.
  \param dT  Real time since the last update.
*/
// 0x82CAF9E0
void RealTimeController::Implementation::Update(float dT)
{
    const unsigned int lastWritten = mDataSys.GetLastFrameNumberWritten();
    if (lastWritten != kInvalidFrameNumber)
    {
        const float simRate = Presentation::Get()->GetSimPresentation().GetLastKnownSimulationRate();
        mSimRate = simRate;
        mUnAccounteddT += dT / simRate * kUpdateTime;

        int framesToSkip = 0;
        while (mUnAccounteddT > mSimRate)
        {
            ++framesToSkip;
            mUnAccounteddT -= simRate;
        }

        const float fraction = mUnAccounteddT / mSimRate;

        /// Frames the presentation stays behind the last frame the simulation wrote.
        static int lagbase = 3;

        // Frames the simulation needs at its rate, and how far the restore falls behind beyond them.
        const int simFrames = rw::math::vpu::IntCeil(rw::math::vpu::VecFloat(mSimRate * (1.0f / kUpdateTime)));
        const int framesBehind = lastWritten - mLastFrameNumberToRestore;
        const int lagFrames = framesBehind - (simFrames - lagbase);
#line 56
        XCORE_ASSERT_MSG(mUnAccounteddT >= 0.0f, "That shouldn't happen (%f)", mUnAccounteddT);

        mFrameNumberToRestore = mDataSys.SkipForward(mLastFrameNumberToRestore, framesToSkip > lagFrames ? framesToSkip : lagFrames);

        if (mFrameNumberToRestore != mLastFrameNumberToRestore)
        {
            mFractionalFrameToRestore = fraction;
        }
        else if (framesToSkip == 0)
        {
            // Still in the same frame: the fraction keeps growing, up to the whole frame.
            mFractionalFrameToRestore = rw::math::fpu::Min(1.0f, mLastFractionalFrameToRestore + fraction);
        }
        else
        {
            mFractionalFrameToRestore = 1.0f;
        }

#if defined(SK8_PC)
        // PC: content time on the host clock (sk8pc/pace.h). The console's result above stays the fallback (no
        // arrivals yet, the data system reset) and keeps its own bookkeeping running.
        {
            const bool pcClock = sk8pc::PaceClockEnabled();
            unsigned int pcFrame;
            float pcAlpha;
            const bool usePc = pcClock && sk8pc::PaceClock(lastWritten, &pcFrame, &pcAlpha);
            if (usePc)
            {
                mFrameNumberToRestore = pcFrame;
                mFractionalFrameToRestore = pcAlpha;
                if (mFrameNumberToRestore == mLastFrameNumberToRestore && mFractionalFrameToRestore < mLastFractionalFrameToRestore)
                {
                    mFractionalFrameToRestore = mLastFractionalFrameToRestore;   // the clock never runs back
                }
            }
            sk8pc::PaceRecordRestore(dT, lastWritten, mFrameNumberToRestore, mFractionalFrameToRestore, usePc);
        }
#endif

        if (mFrameNumberToRestore != kInvalidFrameNumber)
        {
            const unsigned int lastWrittenNow = mDataSys.GetLastFrameNumberWritten();
            if (lastWrittenNow - mFrameNumberToRestore >= static_cast<unsigned int>(lagbase + 1))
            {
#line 88
                XCORE_SPAM("Render is too far behind the sim (last written = %d (%d), restore = %d)!", lastWritten, lastWrittenNow, mFrameNumberToRestore);
            }

            if (mLastFrameNumberToRestore != kInvalidFrameNumber && mFrameNumberToRestore == mLastFrameNumberToRestore)
            {
                // Note: the message prints mLastFractionalFrameToRestore twice, as the binary does.
#line 96
                XCORE_ASSERT_MSG(mFractionalFrameToRestore >= mLastFractionalFrameToRestore, "Must always restore fractional frames moving foward in the same frame, never backwards! ((mLastFractionalFrameToRestore(%d) >= mLastFractionalFrameToRestore(%d)", mLastFractionalFrameToRestore, mLastFractionalFrameToRestore);
            }
        }

        mLastFractionalFrameToRestore = mFractionalFrameToRestore;
        mLastFrameNumberWritten = lastWritten;
        mLastFrameNumberToRestore = mFrameNumberToRestore;
    }
}

// 0x82CB32D0
RealTimeController::RealTimeController(const IDataSysClient &datasys)
{
    mImpl = new RealTimeController::Implementation(datasys);
}

// 0x82CAFD00
RealTimeController::~RealTimeController()
{
    delete mImpl;
}

// 0x82CAD868
ITimeController::TimeInfo RealTimeController::GetTickCount() const
{
    return mImpl->GetTickCount();
}

// 0x82CAFD68
void RealTimeController::Update(float dT)
{
    mImpl->Update(dT);
}

// 0x82CAD8C8
bool RealTimeController::IsInReplay() const
{
    return false;
}

} // namespace Sk8
