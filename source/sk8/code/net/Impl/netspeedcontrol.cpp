// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::SpeedControl: paces the online simulation timer from the command queue sizes and
/// the ping.

#include "netspeedcontrol.h"

#include "EASTL/algorithm.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "physics/phystypes.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/confman/consolevar.h"

#include <math.h>
#include <winnt.h>
#include <xtl.h>

/// Commands to keep queued per millisecond of ping (one command per 1/60 s frame).
static const float kPingToSync = 0.0599999987f;
namespace {

/**
  \brief The number of commands to keep queued for a ping: the frames the ping lasts, rounded,
         and at least 4.
  \param ping  The ping, in milliseconds.
*/
// 0x82CCEAD0
unsigned int PingToSync(float ping)
{
    return eastl::max_alt(static_cast<unsigned int>(ping * kPingToSync + 0.5f), 4u);
}

cVarFloatRef kNetTimerSpeedup("Net", "kNetTimerSpeedup", "Max Timer Speedup", 0.1f, 0.0f, 0.99f, NULL);
cVarFloatRef kNetTimerSlowdown("Net", "kNetTimerSlowdown", "Max Timer Slowdown", 0.15f, 0.0f, 0.99f, NULL);
cVarFloatRef kNetTimerExponent("Net", "kNetTimerExponent", "Timer Change Ramp", 1.1f, 1.0f, 3.0f, NULL);

}

namespace Sk8 {
namespace Net {

/**
  \brief Makes the speed control and creates its debug graph channels.
  \param queueSize  The capacity of the command queues (the target stays below it).
*/
// 0x82CE5870
SpeedControl::SpeedControl(unsigned int queueSize)
    : mQueueSize(queueSize)
    , mExecTimer(rw::core::timer::Stopwatch::UnitsSeconds)
    , mExecTime(kUpdateTime)
    , mRemoteQueue(0)
    , mLocalQueue(0)
    , mTargetQueueSize(0)
    , mDebugLocal("Local Queue Size:")
    , mDebugRemote("Remote Queue Size:")
    , mDebugTarget("Target Queue Size:")
    , mHandleLocalQueue(Sk8::Debug::Graph::INVALID_HANDLE)
    , mHandleRemoteQueue(Sk8::Debug::Graph::INVALID_HANDLE)
    , mHandleTargetSimTime(Sk8::Debug::Graph::INVALID_HANDLE)
    , mHandleExecTime(Sk8::Debug::Graph::INVALID_HANDLE)
    , mHandlePing(Sk8::Debug::Graph::INVALID_HANDLE)
    , mHandleJitter(Sk8::Debug::Graph::INVALID_HANDLE)
{
    typedef SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> > TheGraph;

    mExecTimer.Restart();
    mHandleLocalQueue = TheGraph::Instance().CreateChannel("Net Local Queue Size", xcore::tRGBA::kGreen);
    mHandleRemoteQueue = TheGraph::Instance().CreateChannel("Net Remote Queue Size", xcore::tRGBA::kOrange);
    mHandleTargetSimTime = TheGraph::Instance().CreateChannel("Net Target Queue Size", xcore::tRGBA::kPurple);
    mHandleExecTime = TheGraph::Instance().CreateChannel("Net Timer Interval", xcore::tRGBA::kWhite);
    mHandlePing = TheGraph::Instance().CreateChannel("Net Avg Ping", xcore::tRGBA::kGreen);
    mHandleJitter = TheGraph::Instance().CreateChannel("Net Avg Ping Jitter", xcore::tRGBA::kRed);
}

/**
  \brief Puts the game timer back to 60 Hz; the members release the graph channels.
*/
// 0x82CE13A0
SpeedControl::~SpeedControl()
{
    Sk8::SK8App->SetTimerHz(60);
}

/**
  \brief Adds this frame's samples, picks the target queue size from the ping and sets the game
         timer's rate: while there are peers and a local queue, the timer slows down when the
         smoothed local queue is longer than twice the target and speeds up when it is shorter.
  \param ping           The ping, in milliseconds.
  \param localCount     The number of commands in the local queue.
  \param remoteCount    The number of commands in the remote queue.
  \param nbPeers        The number of machines in the game.
  \param hasLocalQueue  Whether there is a local queue to pace.
*/
// 0x82CD8038
void SpeedControl::Update(unsigned int ping, unsigned int localCount, unsigned int remoteCount, unsigned int nbPeers, bool hasLocalQueue)
{
    mRemoteSmoother.AddSample(remoteCount);
    mPingSmoother.AddSample(ping);
    mLocalSmoother.AddSample(localCount);

    mRemoteQueue = eastl::min_alt(mRemoteSmoother.GetAvg(), mQueueSize);
    mTargetQueueSize = eastl::min_alt(mQueueSize - 1, PingToSync(static_cast<float>(mPingSmoother.GetAvg() + mPingSmoother.GetJitter())));
    mLocalQueue = eastl::min_alt(localCount, mQueueSize);

    mHandleLocalQueue.Submit(static_cast<float>(mLocalQueue));
    mHandleRemoteQueue.Submit(static_cast<float>(mRemoteQueue));
    mHandleTargetSimTime.Submit(static_cast<float>(mTargetQueueSize));
    mHandlePing.Submit(static_cast<float>(mPingSmoother.GetAvg()));
    mHandleJitter.Submit(static_cast<float>(mPingSmoother.GetJitter()));

    float speed = 1.0f;
    if (nbPeers >= 2 && hasLocalQueue)
    {
        const float queueSize = static_cast<float>(mQueueSize);
        const float error = static_cast<float>(mLocalSmoother.GetAvg()) - static_cast<float>(GetTargetLocalQueueSize());

        if (error == 0.0f)
        {
            speed = 1.0f;
        }
        else
        {
            const float exponent = kNetTimerExponent;
            if (error > 0.0f)
            {
                const float change = rw::math::fpu::Pow(rw::math::fpu::Clamp((error - queueSize) / queueSize, 0.0f, 1.0f), exponent);
                speed = rw::math::fpu::Clamp(change, -1.0f, 1.0f) * kNetTimerSlowdown + 1.0f;
            }
            else
            {
                const float change = rw::math::fpu::Pow(rw::math::fpu::Clamp((queueSize - error) / queueSize, 0.0f, 1.0f), exponent) * -1.0f;
                speed = rw::math::fpu::Clamp(change, -1.0f, 1.0f) * kNetTimerSpeedup + 1.0f;
            }
        }
    }

    mExecTime = speed * kUpdateTime;
    mHandleExecTime.Submit(mExecTime * 1000.0f);
    Sk8::SK8App->SetTimerHz(static_cast<int>(1.0f / mExecTime));

    mDebugLocal.SetValue(mLocalQueue, "");
    mDebugRemote.SetValue(mRemoteQueue, "");
    mDebugTarget.SetValue(mTargetQueueSize, "");
}

/**
  \brief Whether the next simulation step may run.
  \param visualUpdate  Whether the caller is the visual update (otherwise the timer update).
  \return              For a visual update: whether the remote queue holds the target (the second
                       test is an unsigned difference, which only passes when the remote queue
                       is not below the target). Otherwise also when two frame intervals have
                       passed since the last step.
*/
// 0x82CC1E00
bool SpeedControl::CanSimulate(bool visualUpdate) const
{
    if (visualUpdate)
    {
        if (mRemoteQueue >= mTargetQueueSize || mRemoteQueue - mTargetQueueSize <= 2)
            return true;
    }
    else if (mExecTimer.GetElapsedTimeFloat() >= mExecTime * 2.0f)
    {
        return true;
    }

    return mRemoteQueue >= mTargetQueueSize;
}

/**
  \brief Restarts the step timer after a simulation step.
*/
// 0x82CCEB28
void SpeedControl::OnSimulate()
{
    mExecTimer.Restart();
}

} // namespace Net
} // namespace Sk8
