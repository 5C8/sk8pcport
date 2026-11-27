// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowThresholdPair and Fesl::PlayNowThresholdPairList: the time-based thresholds of a Play Now request.

#ifndef FESL_GAMEBROWSER_PLAYNOWOPTIONSTHRESHOLD_H
#define FESL_GAMEBROWSER_PLAYNOWOPTIONSTHRESHOLD_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// One threshold of a Play Now request: the value (pool player count, minimum fit score) that applies once
/// the request has waited the given number of seconds. Implemented by PlayNowThresholdPairImpl.
class PlayNowThresholdPair
{
public:
    virtual unsigned int GetSeconds() const = 0;

    virtual void SetSeconds(unsigned int seconds) = 0;

    virtual unsigned int GetThresholdValue() const = 0;

    virtual void SetThresholdValue(unsigned int threshold) = 0;

protected:
    // 0x832CBA88
    PlayNowThresholdPair()
    {
    }

    // 0x832CBB18
    virtual ~PlayNowThresholdPair()
    {
    }
};

/// The list of thresholds of one Play Now setting (PlayNowOptions::GetPoolPlayerCountThresholdList, a
/// preference's GetFitThresholdList), iterated with Reset/GetNext. Implemented by PlayNowThresholdPairListImpl.
class PlayNowThresholdPairList
{
public:
    virtual void Reset() = 0;

    virtual PlayNowThresholdPair *GetNext() = 0;

    virtual void Clear() = 0;

    virtual void Add(unsigned int seconds, unsigned int thresholdValue) = 0;

protected:
    // 0x832CA4B0
    PlayNowThresholdPairList()
    {
    }

    // 0x832CA540
    virtual ~PlayNowThresholdPairList()
    {
    }
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_PLAYNOWOPTIONSTHRESHOLD_H
