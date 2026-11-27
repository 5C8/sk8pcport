// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowThresholdPairImpl and Fesl::PlayNowThresholdPairListImpl: the Play Now threshold implementations.

#ifndef FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSTHRESHOLDIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSTHRESHOLDIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/string.h"
#include "eastl/vector.h"
#include "fesl/gamebrowser/playnowoptionsthreshold.h"

namespace Fesl {

/// A threshold pair: the threshold value that applies after mSeconds seconds.
class PlayNowThresholdPairImpl : public PlayNowThresholdPair
{
protected:
    unsigned int mSeconds;
    unsigned int mThresholdValue;

public:
    // 0x832CBA20
    PlayNowThresholdPairImpl(unsigned int seconds, unsigned int thresholdValue)
        : mSeconds(seconds),
          mThresholdValue(thresholdValue)
    {
    }

    // 0x832CBB48
    virtual unsigned int GetSeconds() const
    {
        return mSeconds;
    }

    // 0x832CBB78
    virtual void SetSeconds(unsigned int seconds)
    {
        mSeconds = seconds;
    }

    // 0x832CBBA8
    virtual unsigned int GetThresholdValue() const
    {
        return mThresholdValue;
    }

    // 0x832CBBD8
    virtual void SetThresholdValue(unsigned int threshold)
    {
        mThresholdValue = threshold;
    }
};

/// A list of threshold pairs held by value, with the index of the GetNext iteration; also writes the list
/// in the options text format (GetThresholdPairListString) and checks it against limits (Validate).
class PlayNowThresholdPairListImpl : public PlayNowThresholdPairList
{
    typedef plasma_eastl::vector<PlayNowThresholdPairImpl,plasma_eastl::allocator> ThresholdPairVector;
protected:
    plasma_eastl::vector<PlayNowThresholdPairImpl,plasma_eastl::allocator> mList;
    unsigned int mIterIndex;

public:
    // 0x832CA438
    PlayNowThresholdPairListImpl()
    {
        Reset();
    }

    virtual PlayNowThresholdPair *GetNext();

    // 0x832CA570
    virtual void Reset()
    {
        mIterIndex = 0;
    }

    virtual void Clear();

    virtual void Add(unsigned int seconds, unsigned int thresholdValue);

    void GetThresholdPairListString(plasma_eastl::basic_string<char,plasma_eastl::allocator> &str) const;

    // 0x8326A290
    unsigned int GetCount() const
    {
        return mList.size();
    }

    bool Validate(unsigned int maxTime, unsigned int maxThresoldValue, const char *thresholdName, const char *maxTimeLabel, const char *maxThresholdValueLabel) const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSTHRESHOLDIMPL_H
