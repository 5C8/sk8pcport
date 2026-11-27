// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Simple fixed-size containers: Histogram (saturating signed byte counters per enum value) and
/// Quicklist (an array of up to N elements filled in order).

#ifndef UTIL_SIMPLEDATASTRUCTURES_H
#define UTIL_SIMPLEDATASTRUCTURES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "score/score2/types/scorable.h"
#include "xcore/impl/assert.h"

#include <string.h>

namespace Sk8 {

/// A list of up to N elements, added in order and cleared all at once (the elements are
/// copied in and never destroyed).
// 0x82D5B658, 0x82D57690, 0x82F8ACB0, 0x827FB618, 0x827FB628: <Score::Scorable,4>
template <typename T, int N>
class Quicklist
{
    enum
    {
        MaxEntries = N,
    };

    int mNumEntries;
    T mElements[N];

public:
#line 21
    Quicklist() { mNumEntries = 0; }
    void Reset() { mNumEntries = 0; }
    void Add(const T &t) { XCORE_ASSERT(mNumEntries < MaxEntries); mElements[mNumEntries] = t; ++mNumEntries; }
    int GetNumEntries() const { return mNumEntries; }
    int GetMaxEntries() const { return MaxEntries; }    // not in the binary
    T &GetByIndex(int i) { XCORE_ASSERT(i > -1 && i < mNumEntries); return mElements[i]; }    // not in the binary
#line 26
    const T &GetByIndex(int i) const { XCORE_ASSERT(i > -1 && i < mNumEntries); return mElements[i]; }
};

/// Counts per enum value (index 0 to N - 1) in signed bytes that saturate at -127 and 127.
// 0x82D5B6B0, 0x82D576A0, 0x82F8AD58, 0x82F8ADE0: <Score::EScorableID,139>
// 0x82D5B6F8, 0x82D576B0, 0x82F81B28, 0x82F8AE80: <Score::ETrickType,12>
template <typename T, int N>
class Histogram
{
    enum
    {
        NumIndexes = N,
    };

    typedef Histogram<T,N> tThisType;
    signed char mCounters[N];

public:
#line 54
    Histogram() { Reset(); }
    void Reset() { memset(mCounters, 0, sizeof(mCounters)); }
    int GetCount(T index) const { XCORE_ASSERT(index > -1 && index < NumIndexes); return mCounters[index]; }
    void Accumulate(T index, int howMany)
    {
        XCORE_ASSERT(index > -1 && index < NumIndexes);
        // The counter saturates at -127 and 127.
        const int count = mCounters[index] + howMany;
        mCounters[index] = static_cast<signed char>(count < -127 ? -127 : (count > 127 ? 127 : count));
    }
};

} // namespace Sk8

#endif // UTIL_SIMPLEDATASTRUCTURES_H
