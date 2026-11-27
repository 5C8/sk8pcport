// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterProfile: an AI skater's trick and behaviour profile (ai_skater_profiles attributes).

#ifndef AI_SKATER_SKATERPROFILE_H
#define AI_SKATER_SKATERPROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/ai_skater_profiles.h"

namespace Sk8 {
namespace AI {

struct ProfileTrickEntry;

/// A weighted list of tricks (scorable ids): GetRandomTrick picks one with probability proportional to its weight.
class WeightGroup
{
public:
    /// One trick and its weight.
    struct Weight
    {
        float mValue;
        Sk8::Score::EScorableID mID;
    };

private:
    WeightGroup::Weight *mWeights;
    unsigned int mNumWeights;

public:
    WeightGroup();

    ~WeightGroup();

    void Init(unsigned int numWeights, const Attrib::Gen::ai_skater_profiles &attribs, const ProfileTrickEntry &(*func)(const Attrib::Gen::ai_skater_profiles &, int));

    void SetWeightCount(unsigned int count);

    unsigned int GetWeightCount() const;

    void SetWeight(unsigned int index, float weight);

    bool GetWeight(Sk8::Score::EScorableID id, float &value) const;

    float GetWeight(unsigned int index) const;

    void SetID(unsigned int index, Sk8::Score::EScorableID id);

    Sk8::Score::EScorableID GetID(unsigned int index) const;

    Sk8::Score::EScorableID GetRandomTrick() const;
};

/// An AI skater's profile: the ai_skater_profiles attributes (speed adjustment, allowed tricks and trick types,
/// celebrate and wipeout chances) and the weighted ollie and nollie flip tricks it picks from.
class SkaterProfile
{
    Attrib::Gen::ai_skater_profiles mAttribs;
    WeightGroup mOllieWeights;
    WeightGroup mNollieWeights;

public:
    SkaterProfile(const char *profileName);

    float GetSpeedAdjustment() const;

    bool CanExecuteTrick(Sk8::Score::EScorableID scorableID) const;

    bool CanExecuteTrickType(Sk8::Score::ETrickType trickType) const;

    Sk8::Score::EScorableID GetRandomFlipTrickWeighted() const;

    bool GetRandomShouldCelebrate() const;

    float GetSpinPercentageScalar(unsigned int spin180Count) const;

    bool GetRandomShouldWipeout(Sk8::Score::EScorableID scorableID, unsigned int spin180Count) const;

    static const char *GetDefaultSkaterProfileName()
    {
        return "default";
    }

private:
    static const ProfileTrickEntry &GetOllieTrickWeight(const Attrib::Gen::ai_skater_profiles &attribs, int index);

    static const ProfileTrickEntry &GetNollieTrickWeight(const Attrib::Gen::ai_skater_profiles &attribs, int index);

    static float GetRandomFloatInRange(float min, float max);
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_SKATERPROFILE_H
