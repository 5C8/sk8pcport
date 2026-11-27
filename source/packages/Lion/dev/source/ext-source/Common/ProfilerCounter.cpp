// (c) Electronic Arts. All Rights Reserved.

/// \file
/// sProfilerCounter: start/stop timing, pause, totals, average and high tide of a profiling counter.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "ext-include/common/profilercounter.h"

/**
  \brief Clears the counter (everything but the budget and the pause stamp).
*/
// 0x831F3598
void sProfilerCounter::Init()
{
    mHighTide = 0;
    mStamp = 0;
    mValue = 0;
    mAverage = 0;
    mTotal = 0;
    mHits = 0;
    mState = 0;
}

/**
  \brief Starts timing a sample.
  \param aTime  The current time.
*/
// 0x831F35C0
void sProfilerCounter::Start(const unsigned int aTime)
{
    mStamp = aTime;
    mState = 1;
}

/**
  \brief Ends the running sample and adds it to the statistics.
  \param aTime  The current time.
*/
// 0x831F35D0
void sProfilerCounter::Stop(const unsigned int aTime)
{
    if (mState)
    {
        const unsigned int elapsed = aTime - mStamp;
        mValue = elapsed;

        if (mTotal + elapsed < mTotal)
        {
            // The total wrapped: restart the statistics from this sample.
            if (mHits)
            {
                mAverage = mTotal / mHits;
            }
            else
            {
                mAverage = elapsed;
            }
            mTotal = elapsed;
            mHits = 1;
        }
        else
        {
            mTotal += elapsed;
            ++mHits;
        }

        if (mHits)
        {
            mAverage = mTotal / mHits;
        }

        if (elapsed > mHighTide)
        {
            mHighTide = elapsed;
        }

        mState = 0;
    }
}

/**
  \brief Prints the counter (empty in this build).
*/
// 0x831F3678
void sProfilerCounter::Show() const
{
}

/**
  \brief Sums two counters (the stamp is cleared; budget, pause stamp and state are left unset).
  \param aOther  The counter to add.
  \return        The sum.
*/
// 0x831F3680
sProfilerCounter sProfilerCounter::operator+(const sProfilerCounter &aOther) const
{
    sProfilerCounter sum;
    sum.mAverage = mAverage + aOther.mAverage;
    sum.mHighTide = mHighTide + aOther.mHighTide;
    sum.mHits = mHits + aOther.mHits;
    sum.mStamp = 0;
    sum.mTotal = mTotal + aOther.mTotal;
    sum.mValue = mValue + aOther.mValue;
    return sum;
}

/**
  \brief Adds a sample measured from time 0.
  \param aTime  The sample's length.
*/
// 0x831F36F0
void sProfilerCounter::Update(const unsigned int aTime)
{
    mStamp = 0;
    mState = 1;
    Stop(aTime);
}

/**
  \brief Pauses the running sample.
  \param aTime  The current time.
*/
// 0x831F3708
void sProfilerCounter::Pause(const unsigned int aTime)
{
    mPauseStamp = aTime;
}

/**
  \brief Resumes the running sample: moves its start by the time spent paused.
  \param aTime  The current time.
*/
// 0x831F3710
void sProfilerCounter::UnPause(const unsigned int aTime)
{
    mStamp = mStamp - mPauseStamp + aTime;
}

/**
  \brief Clears the counter (same as Init).
*/
// 0x831F3728
void sProfilerCounter::Reset()
{
    mHighTide = 0;
    mStamp = 0;
    mValue = 0;
    mAverage = 0;
    mTotal = 0;
    mHits = 0;
    mState = 0;
}
