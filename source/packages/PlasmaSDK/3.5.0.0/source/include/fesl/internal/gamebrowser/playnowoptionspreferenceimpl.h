// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowIntegerPreferenceImpl and Fesl::PlayNowStringPreferenceImpl: the Play Now preference implementations.

#ifndef FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSPREFERENCEIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSPREFERENCEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playnowoptionsthresholdimpl.h"
#include "eastl/vector_map.h"
#include "eastl/vector_set.h"
#include "fesl/gamebrowser/playnowoptionspreference.h"
#include "fesl/internal/gamebrowser/playnowoptionsruleimpl.h"
#include "fesl/internal/heapstore.h"

namespace Fesl {

class PlayGroupMember;
class PlayNowThresholdPairList;

/// An integer preference: the play group owner's value (mValue) and, for a group preference, the other
/// members' values keyed by their user id (mGroupValueMap), with the weight and scale of its fit score, the
/// matching option and the fit thresholds. Created by PlayNowOptionsImpl::AddIntegerPreference.
class PlayNowIntegerPreferenceImpl : public PlayNowRuleImpl, public PlayNowIntegerPreference, public HeapStore
{
    typedef plasma_eastl::vector_map<__int64,int,plasma_eastl::less<__int64>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<__int64,int>,plasma_eastl::allocator> > GroupValueMap;
protected:
    bool mInitialized;
    unsigned int mWeight;
    unsigned int mScale;
    int mValue;
    plasma_eastl::vector_map<__int64,int,plasma_eastl::less<__int64>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<__int64,int>,plasma_eastl::allocator> > mGroupValueMap;
    PlayNowPreferenceMatchingOption mOption;
    PlayNowThresholdPairListImpl mFitThresholdList;

public:
    PlayNowIntegerPreferenceImpl(const char *name, unsigned int weight, unsigned int scale, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option);

    // 0x832CB2C0
    virtual const char *GetName() const
    {
        return PlayNowRuleImpl::GetName();
    }

    // 0x832CB2F0
    virtual const char *GetMatchingGameAttrib() const
    {
        return PlayNowRuleImpl::GetMatchingGameAttrib();
    }

    virtual int GetValue(const PlayGroupMember *member) const;

    // 0x832CB320
    virtual int GetValue() const
    {
        return mValue;
    }

    // 0x832CB350
    virtual void SetValue(int value)
    {
        mValue = value;
    }

    virtual void SetValue(const PlayGroupMember *member, int value);

    virtual void SetWeight(unsigned int weight);

    // 0x832CB380
    virtual unsigned int GetWeight() const
    {
        return mWeight;
    }

    virtual void SetScale(unsigned int scale);

    // 0x832CB3B0
    virtual unsigned int GetScale() const
    {
        return mScale;
    }

    // 0x832CB3E0
    virtual void SetMatchingOption(PlayNowPreferenceMatchingOption option)
    {
        mOption = option;
    }

    // 0x832CB410
    virtual PlayNowPreferenceMatchingOption GetMatchingOption() const
    {
        return mOption;
    }

    // 0x832CB440
    virtual void AddFitThreshold(unsigned int seconds, unsigned int minFitScore)
    {
        mFitThresholdList.Add(seconds, minFitScore);
    }

    // 0x832CB490
    virtual PlayNowThresholdPairList *GetFitThresholdList()
    {
        return &mFitThresholdList;
    }

    // 0x832CAE38
    bool IsInitialized() const
    {
        return mInitialized;
    }

    // 0x8326A2C8
    bool IsGroupPreference() const
    {
        return mGroupValueMap.size() > 0;
    }

    bool Validate(unsigned int playNowOptionsVersion, unsigned int maxFitThresholdTime) const;
};

/// A string preference: the labels it may take, the values set (a subset of the labels), the fit table
/// (the fit of each label against each other label, labelCount x labelCount), the weight, the voting
/// method that combines the play group's values, the matching option and the fit thresholds, with the
/// iterators of GetNextLabel/GetNextValue. Created by PlayNowOptionsImpl::AddStringPreference.
class PlayNowStringPreferenceImpl : public PlayNowRuleImpl, public PlayNowStringPreference, public HeapStore
{
    typedef plasma_eastl::vector<plasma_eastl::fixed_string<char,32,1>,plasma_eastl::allocator> LabelContainer;
    typedef plasma_eastl::vector_set<char const *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> > ValueContainer;
protected:
    bool mInitialized;
    PlayNowStringPreference::VotingMethod mVotingMethod;
    unsigned int mWeight;
    PlayNowPreferenceMatchingOption mOption;
    plasma_eastl::vector<plasma_eastl::fixed_string<char,32,1>,plasma_eastl::allocator> mLabels;
    plasma_eastl::fixed_string<char,32,1> *mLabelIter;
    plasma_eastl::vector_set<char const *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> > mValues;
    const char **mValueIter;
    plasma_eastl::vector<float,plasma_eastl::allocator> mFits;
    PlayNowThresholdPairListImpl mFitThresholdList;

public:
    PlayNowStringPreferenceImpl(const char *name, unsigned int weight, const char *labels[], unsigned int labelCount, const float fitTable[], unsigned int fitTableCount, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option, PlayNowStringPreference::VotingMethod votingMethod);

    virtual ~PlayNowStringPreferenceImpl();

    // 0x832CB690
    virtual const char *GetName() const
    {
        return PlayNowRuleImpl::GetName();
    }

    // 0x832CB6C0
    virtual const char *GetMatchingGameAttrib() const
    {
        return PlayNowRuleImpl::GetMatchingGameAttrib();
    }

    virtual bool AddValue(const char *value);

    virtual void RemoveValue(const char *value);

    virtual bool IsValueSet(const char *value) const;

    virtual void ClearValues();

    virtual void SetWeight(unsigned int weight);

    // 0x832CB6F0
    virtual unsigned int GetWeight() const
    {
        return mWeight;
    }

    virtual void SetFit(const char *myLabel, const char *otherLabel, float fit, bool symmetric);

    virtual float GetFit(const char *myLabel, const char *otherLabel) const;

    // 0x832CB720
    virtual void SetVotingMethod(PlayNowStringPreference::VotingMethod votingMethod)
    {
        mVotingMethod = votingMethod;
    }

    // 0x832CB750
    virtual PlayNowStringPreference::VotingMethod GetVotingMethod() const
    {
        return mVotingMethod;
    }

    // 0x832CB780
    virtual void SetMatchingOption(PlayNowPreferenceMatchingOption option)
    {
        mOption = option;
    }

    // 0x832CB7B0
    virtual PlayNowPreferenceMatchingOption GetMatchingOption() const
    {
        return mOption;
    }

    // 0x832CB7E0
    virtual void AddFitThreshold(unsigned int seconds, unsigned int minFitScore)
    {
        mFitThresholdList.Add(seconds, minFitScore);
    }

    // 0x832CB830
    virtual PlayNowThresholdPairList *GetFitThresholdList()
    {
        return &mFitThresholdList;
    }

    // 0x832CB868
    virtual void ResetLabelIterator()
    {
        mLabelIter = mLabels.begin();
    }

    virtual const char *GetNextLabel();

    // 0x832CB8A0
    virtual void ResetValueIterator()
    {
        mValueIter = mValues.begin();
    }

    virtual const char *GetNextValue();

    void GetLabelString(plasma_eastl::basic_string<char,plasma_eastl::allocator> &labelString);

    void GetTableString(plasma_eastl::basic_string<char,plasma_eastl::allocator> &tableString);

    // 0x832CAE08
    bool IsInitialized() const
    {
        return mInitialized;
    }

    bool Validate(unsigned int playNowOptionsVersion, unsigned int maxFitThresholdTime) const;

    void GetValueString(plasma_eastl::basic_string<char,plasma_eastl::allocator> &valueString) const;

protected:
    bool ValidateLabel(const char *label, unsigned int labelIndex) const;

    bool ValidateValue(const char *value) const;

    bool GetLabelIndices(const char *myLabel, const char *otherLabel, int &myLabelIndex, int &otherLabelIndex) const;

    int GetFitIndex(int myLabelIndex, int otherLabelIndex) const;

    int GetFitIndex(const char *myLabel, const char *otherLabel) const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSPREFERENCEIMPL_H
