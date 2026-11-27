// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::SpeedControl: paces the online simulation timer from the local and remote command
/// queue sizes and the ping.

#ifndef NET_IMPL_NETSPEEDCONTROL_H
#define NET_IMPL_NETSPEEDCONTROL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debug/debuggraph.h"
#include "util/debugstringref.h"

namespace Sk8 {
namespace Net {

/// Running average and mean deviation (jitter) of the last N - 1 samples, in a ring buffer.
template <int N>
class Smoother
{
    unsigned int mBegin;
    unsigned int mEnd;
    unsigned int mAvg;
    unsigned int mJitter;
    unsigned int mData[N];

public:
    Smoother();

    unsigned int GetAvg() const;

    unsigned int GetJitter() const;

    void AddSample(unsigned int sample);
};

/// Paces the simulation of an online game: smooths the ping and the queue sizes, picks a target
/// queue size from the ping, and speeds the game timer up or slows it down to keep the local queue
/// near that target; also graphs the values on the debug graph.
class SpeedControl
{
    const unsigned int mQueueSize;
    xcore::StopWatch mExecTimer;
    float mExecTime;
    unsigned int mRemoteQueue;
    unsigned int mLocalQueue;
    unsigned int mTargetQueueSize;
    Smoother<120> mRemoteSmoother;
    Smoother<120> mPingSmoother;
    Smoother<60> mLocalSmoother;
    Sk8::DebugStringRef mDebugLocal;
    Sk8::DebugStringRef mDebugRemote;
    Sk8::DebugStringRef mDebugTarget;
    Sk8::Debug::GraphHandle mHandleLocalQueue;
    Sk8::Debug::GraphHandle mHandleRemoteQueue;
    Sk8::Debug::GraphHandle mHandleTargetSimTime;
    Sk8::Debug::GraphHandle mHandleExecTime;
    Sk8::Debug::GraphHandle mHandlePing;
    Sk8::Debug::GraphHandle mHandleJitter;

public:
    SpeedControl(SpeedControl &);

    SpeedControl(unsigned int queueSize);

    ~SpeedControl();

    void Update(unsigned int ping, unsigned int localCount, unsigned int remoteCount, unsigned int nbPeers, bool hasLocalQueue);

    // 0x82CC1828
    unsigned int GetTargetQueueSize() const
    {
        return mTargetQueueSize;
    }

    // 0x82CC1838
    unsigned int GetTargetLocalQueueSize() const
    {
        return 2 * mTargetQueueSize;
    }

    bool CanSimulate(bool visualUpdate) const;

    void OnSimulate();
};

} // namespace Net
} // namespace Sk8

namespace Sk8 {
namespace Net {

/**
  \brief Makes an empty smoother (no samples, average and jitter 0).
*/
// 0x82CC8A90: Smoother<120>
// 0x82CC8C40: Smoother<60>
template <int N>
inline Smoother<N>::Smoother()
    : mBegin(0)
    , mEnd(0)
    , mAvg(0)
    , mJitter(0)
{
}

/**
  \brief The average of the samples in the buffer.
*/
// 0x82CC8AB0: Smoother<120>
// 0x82CC8C60: Smoother<60>
template <int N>
inline unsigned int Smoother<N>::GetAvg() const
{
    return mAvg;
}

/**
  \brief The mean absolute deviation of the samples from their average.
*/
// 0x82CC8AC0: Smoother<120>
template <int N>
inline unsigned int Smoother<N>::GetJitter() const
{
    return mJitter;
}

/**
  \brief Adds a sample, dropping the oldest one when the buffer is full, and recomputes the
         average and the jitter.
  \param sample  The new sample.
*/
// 0x82CC8AD0: Smoother<120>
// 0x82CC8C70: Smoother<60>
template <int N>
inline void Smoother<N>::AddSample(unsigned int sample)
{
    mData[mEnd] = sample;
    mEnd = (mEnd + 1) % N;
    if (mEnd == mBegin)
        mBegin = (mBegin + 1) % N;

    unsigned int sum = 0;
    unsigned int count = 0;
    for (unsigned int i = mBegin; i != mEnd; i = (i + 1) % N)
    {
        ++count;
        sum += mData[i];
    }
    mAvg = sum / count;

    mJitter = 0;
    for (unsigned int i = mBegin; i != mEnd; i = (i + 1) % N)
        mJitter += (mData[i] > mAvg) ? mData[i] - mAvg : mAvg - mData[i];
    mJitter /= count;
}

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETSPEEDCONTROL_H
