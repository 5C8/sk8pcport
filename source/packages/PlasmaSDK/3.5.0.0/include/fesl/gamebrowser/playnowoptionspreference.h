// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowIntegerPreference and Fesl::PlayNowStringPreference: the weighted preferences of a Play Now request.

#ifndef FESL_GAMEBROWSER_PLAYNOWOPTIONSPREFERENCE_H
#define FESL_GAMEBROWSER_PLAYNOWOPTIONSPREFERENCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playnowoptionsrule.h"
#include "fesl/gamemanager/gamemanagertypes.h"

namespace Fesl {

class PlayGroupMember;
class PlayNowThresholdPairList;

/// An integer preference of a Play Now request (PlayNowOptions::AddIntegerPreference): a value for the
/// whole play group or per group member, its weight in the overall fit score, the scale over which value
/// differences reduce the fit, how it is matched against the game attribute, and the fit thresholds (minimum
/// fit score after a number of seconds). Implemented by PlayNowIntegerPreferenceImpl.
class PlayNowIntegerPreference : public PlayNowRule
{
public:
    // Overloads in source order: the compiler puts the last-declared one first in the vtable, as the
    // binary has it (SetValue(member, value) in slot 3, GetValue(member) in slot 5).
    virtual void SetValue(int value) = 0;

    virtual void SetValue(const PlayGroupMember *member, int value) = 0;

    virtual int GetValue() const = 0;

    virtual int GetValue(const PlayGroupMember *member) const = 0;

    virtual void SetWeight(unsigned int weight) = 0;

    virtual unsigned int GetWeight() const = 0;

    virtual void SetScale(unsigned int scale) = 0;

    virtual unsigned int GetScale() const = 0;

    virtual void SetMatchingOption(PlayNowPreferenceMatchingOption option) = 0;

    virtual PlayNowPreferenceMatchingOption GetMatchingOption() const = 0;

    virtual void AddFitThreshold(unsigned int seconds, unsigned int minFitScore) = 0;

    virtual PlayNowThresholdPairList *GetFitThresholdList() = 0;

protected:
    // 0x832CB1F0
    PlayNowIntegerPreference()
    {
    }

    // 0x832CB288
    virtual ~PlayNowIntegerPreference()
    {
    }
};

/// A string preference of a Play Now request (PlayNowOptions::AddStringPreference): the set of label values
/// chosen, its weight in the overall fit score, the fit table between labels (SetFit/GetFit), how the group
/// members' values are combined (VotingMethod), how it is matched against the game attribute, and the fit
/// thresholds. RANDOM_VALUE ("RANDOM"), ABSTAIN_VALUE ("ABSTAIN") and ANY_VALUE ("ANY") are the special values.
/// Implemented by PlayNowStringPreferenceImpl.
class PlayNowStringPreference : public PlayNowRule
{
public:
    /// How the values of the play group members are combined into one.
    enum VotingMethod
    {
        VOTING_METHOD_PLURALITY = 0,
        VOTING_METHOD_LOTTERY = 1,
    };

    // Initialized here: its symbol is a COMDAT (0x8201AB80, emitted by messagedefs.obj).
    static const unsigned int MAX_LABEL_SIZE = 32;
    static const char *RANDOM_VALUE;
    static const char *ABSTAIN_VALUE;
    static const char *ANY_VALUE;

    virtual bool AddValue(const char *value) = 0;

    virtual void RemoveValue(const char *value) = 0;

    virtual void ClearValues() = 0;

    virtual bool IsValueSet(const char *value) const = 0;

    virtual void SetWeight(unsigned int weight) = 0;

    virtual unsigned int GetWeight() const = 0;

    virtual void SetFit(const char *myLabel, const char *otherLabel, float fit, bool symmetric) = 0;

    virtual float GetFit(const char *myLabel, const char *otherLabel) const = 0;

    virtual PlayNowStringPreference::VotingMethod GetVotingMethod() const = 0;

    virtual void SetVotingMethod(PlayNowStringPreference::VotingMethod votingMethod) = 0;

    virtual void SetMatchingOption(PlayNowPreferenceMatchingOption option) = 0;

    virtual PlayNowPreferenceMatchingOption GetMatchingOption() const = 0;

    virtual void AddFitThreshold(unsigned int seconds, unsigned int minFitScore) = 0;

    virtual PlayNowThresholdPairList *GetFitThresholdList() = 0;

    virtual void ResetValueIterator() = 0;

    virtual const char *GetNextValue() = 0;

    virtual void ResetLabelIterator() = 0;

    virtual const char *GetNextLabel() = 0;

protected:
    // 0x832CB5C0
    PlayNowStringPreference()
    {
    }

    // 0x832CB658
    virtual ~PlayNowStringPreference()
    {
    }
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_PLAYNOWOPTIONSPREFERENCE_H
