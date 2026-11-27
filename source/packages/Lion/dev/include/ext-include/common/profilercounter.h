// (c) Electronic Arts. All Rights Reserved.

/// \file
/// sProfilerCounter: a profiling counter of the Lion library.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.

#ifndef EXT_INCLUDE_COMMON_PROFILERCOUNTER_H
#define EXT_INCLUDE_COMMON_PROFILERCOUNTER_H

#if defined _MSC_VER
    #pragma once
#endif

/// Profiling counter: current value, total, average, high tide and budget.
struct sProfilerCounter
{
    unsigned int mAverage;
    unsigned int mBudget;
    unsigned int mHighTide;
    unsigned int mHits;
    unsigned int mStamp;
    unsigned int mPauseStamp;
    unsigned int mState;
    unsigned int mTotal;
    unsigned int mValue;

    void Reset();

    void Init();

    void Start(const unsigned int);

    void Stop(const unsigned int);

    void Pause(const unsigned int);

    void UnPause(const unsigned int);

    void Show() const;

    void Update(const unsigned int);

    sProfilerCounter operator+(const sProfilerCounter &) const;
};

#endif // EXT_INCLUDE_COMMON_PROFILERCOUNTER_H
