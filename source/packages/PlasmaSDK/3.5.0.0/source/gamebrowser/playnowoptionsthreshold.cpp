// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowThresholdPairListImpl: a Play Now threshold list (seconds:value pairs), its text form and checks.

#include "fesl/debug.h"
#include "fesl/internal/gamebrowser/playnowoptionsthresholdimpl.h"

#include <stdio.h>

namespace Fesl {

/**
  \brief Steps the list's iteration (see Reset).
  \return  The next pair, or NULL after the last one.
*/
// 0x832C7378
PlayNowThresholdPair *PlayNowThresholdPairListImpl::GetNext()
{
    if (mIterIndex >= mList.size())
        return NULL;
    PlayNowThresholdPair *pair = &mList[mIterIndex++];
    return pair;
}

/**
  \brief Removes every pair and restarts the iteration.
*/
// 0x832C7418
void PlayNowThresholdPairListImpl::Clear()
{
    mList.clear();
    Reset();
}

/**
  \brief Sets the threshold value at a time: replaces the value of the pair with these seconds, or
         appends a new pair.
  \param seconds         The time the threshold starts at.
  \param thresholdValue  The threshold value from then on.
*/
// 0x832C7460
void PlayNowThresholdPairListImpl::Add(unsigned int seconds, unsigned int thresholdValue)
{
    PlayNowThresholdPairImpl *iter = mList.begin();
    while (iter != mList.end())
    {
        if (iter->GetSeconds() == seconds)
        {
            iter->SetThresholdValue(thresholdValue);
            Reset();
            return;
        }
        ++iter;
    }

    mList.push_back(PlayNowThresholdPairImpl(seconds, thresholdValue));
    Reset();
}

/**
  \brief Writes the list as text: "seconds:value" pairs separated by '|'.
  \param str  Receives the text (cleared first).
*/
// 0x832C7578
void PlayNowThresholdPairListImpl::GetThresholdPairListString(plasma_eastl::basic_string<char,plasma_eastl::allocator> &str) const
{
    char pairBuf[32];

    str.clear();
    const PlayNowThresholdPairImpl *iter = mList.begin();
    const PlayNowThresholdPairImpl *end = mList.end();
    while (iter != end)
    {
        const PlayNowThresholdPairImpl *pair = iter;
        sprintf(pairBuf, "%d:%d", pair->GetSeconds(), pair->GetThresholdValue());
        str.append(pairBuf);
        if (++iter != end)
            str.append("|");
    }
}

/**
  \brief Checks the list: every pair within maxTime and maxThresoldValue, and a pair at time 0.
         Each problem is logged as a warning.
  \param maxTime                 The largest time a pair may have.
  \param maxThresoldValue        The largest threshold value a pair may have.
  \param thresholdName           The list's name, for the log.
  \param maxTimeLabel            The name of maxTime, for the log.
  \param maxThresholdValueLabel  The name of maxThresoldValue, for the log.
  \return                        true when the list passed every check.
*/
// 0x832C7698
bool PlayNowThresholdPairListImpl::Validate(unsigned int maxTime, unsigned int maxThresoldValue, const char *thresholdName, const char *maxTimeLabel, const char *maxThresholdValueLabel) const
{
    bool passedValidation = true;
    const PlayNowThresholdPair *thresholdPair;
    bool foundEntryAtTimeZero = false;

    const PlayNowThresholdPairImpl *iter = mList.begin();
    while (iter != mList.end())
    {
        thresholdPair = iter;
        if (thresholdPair->GetSeconds() == 0)
            foundEntryAtTimeZero = true;

        if (thresholdPair->GetThresholdValue() > maxThresoldValue)
        {
            Debug::Instance()->Logf(256, "Warning: PlayNowOptions %s found threshold pair (%d:%d) with value > maxValue (%s: %d)\n",
                                    thresholdName, thresholdPair->GetSeconds(), thresholdPair->GetThresholdValue(),
                                    maxThresholdValueLabel, maxThresoldValue);
            passedValidation = false;
        }

        // The time check logs the same text as the value check (the binary has two identical strings).
        if (thresholdPair->GetSeconds() > maxTime)
        {
            Debug::Instance()->Logf(256, "Warning: PlayNowOptions %s found threshold pair (%d:%d) with value > maxValue (%s: %d)\n",
                                    thresholdName, thresholdPair->GetSeconds(), thresholdPair->GetThresholdValue(),
                                    maxTimeLabel, maxTime);
            passedValidation = false;
        }
        ++iter;
    }

    if (!foundEntryAtTimeZero)
    {
        Debug::Instance()->Logf(256, "Warning: PlayNowOptions %s couldn't find a threshold defined for time 0.\n", thresholdName);
        passedValidation = false;
    }

    return passedValidation;
}

} // namespace Fesl
