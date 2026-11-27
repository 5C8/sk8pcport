// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Scoring settings of a trick, read from the scoring_trick attributes.

#ifndef SCORE_TRICKSCORINGSETTINGS_H
#define SCORE_TRICKSCORINGSETTINGS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"

namespace Attrib {
namespace Gen {

class scoring_trick;

} // namespace Gen
} // namespace Attrib

namespace Sk8 {
namespace Score {

/// The scoring settings of one trick (base score, difficulty, metrics, names, inputs, variant
/// IDs), looked up from its scoring_trick attributes by index or name.
class TrickScoringSettings
{
    const TrickMetricPoints *mTrickMetricPoints;
    const TrickMetricTypes *mTrickMetricTypes;
    const char *mTrickName;
    const char *mTrickNameHal;
    int mBaseScore;
    unsigned int mTrickIndex;
    EScorableID mScorableID;
    EScorableID mFakieVariantID;
    EScorableID mSwitchVariantID;
    ETrickType mTrickType;
    bool mIsValid;
    ETrickDifficulty mDifficulty;
    ETrickType mTrickTutorialType;
    ETrickInput mTrickInputs[7];
    ETrickInput mTrickInputsGoofy[7];
    const char *mTrickDescriptionHal;
    unsigned int mSubstituteTrickGroup;
    float mMinTrickTime;
    unsigned int mTrickBookSortingIndex;
    Sk8::BE::eSk8ControllerGesture mTrickGesture;

public:
    TrickScoringSettings(unsigned int trickIndex);

    TrickScoringSettings(const char *trickName);

    TrickScoringSettings(const Util::FastString<36> &trickName);

    TrickScoringSettings();

    ~TrickScoringSettings();

    void Reset();

    void Set(const Attrib::Gen::scoring_trick &trickAttributes, unsigned int trickIndex);

    void Set(const TrickScoringSettings &trickScoringSettings);

    void LookupTrick(const char *trickName);

    void LookupTrick(const Util::FastString<36> &trickName);

    void LookupTrick(unsigned int trickIndex);

    // 0x827ED958
    bool IsValid() const
    {
        return mIsValid;
    }

    // 0x82F7F570 (the assert reports line 173)
#line 171
    float GetMetricPoints(int i) const
    {
        XCORE_ASSERT(IsValid());
        return mTrickMetricPoints->mPointsPerUnit[i];
    }

    // 0x82F7F4E8 (the assert reports line 167)
#line 165
    ETrickMetricType GetMetricType(int i) const
    {
        XCORE_ASSERT(IsValid());
        return mTrickMetricTypes->mType[i];
    }

    // 0x827ED9D8 (the assert reports line 109)
#line 107
    int GetBaseScore() const
    {
        XCORE_ASSERT(IsValid());
        return mBaseScore;
    }

    // 0x82F7F478 (the assert reports line 121)
#line 119
    unsigned int GetTrickIndex() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickIndex;
    }

    // 0x827EDAB8
    int GetTrickIndexAsInt() const
    {
        if (IsValid())
            return mTrickIndex;
        return -1;
    }

    // 0x827EDAE0
    EScorableID GetScorableID() const
    {
        if (IsValid())
            return mScorableID;
        return eScorableID_INVALID;
    }

    // 0x838379E0
    EScorableID GetFakieVariantID() const
    {
        if (IsValid())
            return mFakieVariantID;
        return eScorableID_INVALID;
    }

    EScorableID GetSwitchVariantID() const;

    // 0x827ED968 (the assert reports line 103)
#line 101
    ETrickType GetTrickType() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickType;
    }

    // 0x827EDB08 (the assert reports line 179)
#line 177
    const char *GetTrickName() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickName;
    }

    // 0x82F7F5F8 (the assert reports line 185)
#line 183
    const char *GetTrickNameHal() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickNameHal;
    }

    // 0x827EDA48 (the assert reports line 115)
#line 113
    ETrickDifficulty GetDifficulty() const
    {
        XCORE_ASSERT(IsValid());
        return mDifficulty;
    }

    // 0x838E6230 (the assert reports line 191)
#line 189
    ETrickType GetTrickTutorialType() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickTutorialType;
    }

    // 0x838F0700 (the assert reports line 197)
#line 195
    const ETrickInput *GetTrickInputs() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickInputs;
    }

    // 0x838F0758 (the assert reports line 203)
#line 201
    const ETrickInput *GetTrickInputsGoofy() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickInputsGoofy;
    }

    // 0x838F07B0 (the assert reports line 209)
#line 207
    const char *GetTrickDescriptionHal() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickDescriptionHal;
    }

    // 0x83835098 (the assert reports line 233)
#line 231
    Sk8::BE::eSk8ControllerGesture GetTrickGesture() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickGesture;
    }

    // 0x827EDB78 (the assert reports line 215)
#line 213
    unsigned int GetSubstituteTrickGroup() const
    {
        XCORE_ASSERT(IsValid());
        return mSubstituteTrickGroup;
    }

    // 0x82F89480 (the assert reports line 221)
#line 219
    float GetMinTrickTime() const
    {
        XCORE_ASSERT(IsValid());
        return mMinTrickTime;
    }

    // 0x838F0808 (the assert reports line 227)
#line 225
    unsigned int GetTrickBookSortingIndex() const
    {
        XCORE_ASSERT(IsValid());
        return mTrickBookSortingIndex;
    }
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_TRICKSCORINGSETTINGS_H
