// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterProfile: an AI skater's trick and behaviour profile (ai_skater_profiles attributes).
#include "skaterprofile.h"
#include "score/score2/types/publictypes.h"
#include "score/trickscoringsettings.h"
#include "scaffold/core/memory/memcategories.h"
#include "sk8extern/challenge/profiletrickentry.h"
#include <stdlib.h>

namespace Sk8 {
namespace AI {

/// Creates an empty group.
// 0x827F7C40
#line 7
WeightGroup::WeightGroup()
: mWeights(NULL),
  mNumWeights(0)
{
}

/**
  \brief Frees the weights.

  Binary bug, kept: the weights come from new[] but are freed with scalar delete (harmless for this POD array).
*/
// 0x827F7C58
#line 11
WeightGroup::~WeightGroup()
{
    delete mWeights;
    mNumWeights = 0;
}

/**
  \brief Fills the group from an attribute array and normalizes the weights so that they sum to 1.
  \param numWeights  Number of entries.
  \param attribs     The profile attributes.
  \param func        Reads entry i of the attribute array.
*/
// 0x82805718
#line 17
void WeightGroup::Init(unsigned int numWeights, const Attrib::Gen::ai_skater_profiles &attribs, const ProfileTrickEntry &(*func)(const Attrib::Gen::ai_skater_profiles &, int))
{
    SetWeightCount(numWeights);

    float totalWeight = 0.0f;
    for (unsigned int i = 0; i < mNumWeights; ++i)
    {
        const ProfileTrickEntry &entry = func(attribs, i);
        totalWeight += entry.Weight;
        mWeights[i].mValue = entry.Weight;
        mWeights[i].mID = entry.ID;
    }

    if (totalWeight > 0.0f)
    {
        const float normalize = 1.0f / totalWeight;
        for (unsigned int i = 0; i < numWeights; ++i)
            mWeights[i].mValue *= normalize;
    }
}

/**
  \brief Reallocates the group for count weights (the old ones are lost).

  Binary bug, kept: the old weights are freed with scalar delete although they came from new[].
  \param count  Number of weights.
*/
// 0x827F7CA0
#line 45
void WeightGroup::SetWeightCount(unsigned int count)
{
    if (mWeights != NULL)
        delete mWeights;

    mWeights = new (kMemCategory_AI, "WeightGroup::mWeights", EA::Allocator::MEM_PERM) WeightGroup::Weight[count];
    mNumWeights = count;
}

/// Number of weights.
// 0x827F7D40
#line 56
unsigned int WeightGroup::GetWeightCount() const
{
    return mNumWeights;
}

/**
  \brief Looks up the weight of a trick.
  \param id     The trick's scorable id.
  \param value  Receives its weight when the trick is in the group.
  \return       Whether the trick is in the group.
*/
// 0x827F7D50
#line 61
bool WeightGroup::GetWeight(Sk8::Score::EScorableID id, float &value) const
{
    XCORE_ASSERT(mWeights);

    for (unsigned int i = 0; i < mNumWeights; ++i)
    {
        if (mWeights[i].mID == id)
        {
            value = mWeights[i].mValue;
            return true;
        }
    }

    return false;
}

/// Sets weight index.
// 0x827F7E10
#line 79
void WeightGroup::SetWeight(unsigned int index, float weight)
{
    XCORE_ASSERT(index < mNumWeights);
    XCORE_ASSERT(mWeights);
    mWeights[index].mValue = weight;
}

/// Weight index.
// 0x827F7EB0
#line 86
float WeightGroup::GetWeight(unsigned int index) const
{
    XCORE_ASSERT(index < mNumWeights);
    XCORE_ASSERT(mWeights);
    return mWeights[index].mValue;
}

/// Sets the trick of weight index.
// 0x827F7F40
#line 93
void WeightGroup::SetID(unsigned int index, Sk8::Score::EScorableID id)
{
    XCORE_ASSERT(index < mNumWeights);
    XCORE_ASSERT(mWeights);
    mWeights[index].mID = id;
}

/// The trick of weight index.
// 0x827F7FD8
#line 101
Sk8::Score::EScorableID WeightGroup::GetID(unsigned int index) const
{
    return mWeights[index].mID;
}

/**
  \brief Picks a trick at random, each with probability equal to its (normalized) weight.
  \return  The trick; the first one when the weights do not reach the random value.
*/
// 0x828058D0
#line 106
Sk8::Score::EScorableID WeightGroup::GetRandomTrick() const
{
    XCORE_ASSERT(mWeights);

    const float randomValue = static_cast<float>(rand()) / RAND_MAX;
    float cumulativeWeight = 0.0f;
    for (unsigned int i = 0; i < mNumWeights; ++i)
    {
        cumulativeWeight += mWeights[i].mValue;
        if (randomValue < cumulativeWeight)
            return mWeights[i].mID;
    }

    return mWeights[0].mID;
}

/**
  \brief Loads the ai_skater_profiles collection named profileName (the "default" one when there is none) and
         builds the ollie and nollie flip trick weights from it.
  \param profileName  The profile's collection name.
*/
// 0x82815478
#line 129
SkaterProfile::SkaterProfile(const char *profileName)
: mAttribs(Attrib::StringToKey(profileName), 0)
{
    if (!mAttribs.IsValid())
    {
        XCORE_SPAM("AI Skater - Could not find skater profile \"%s\"\n", profileName);
        mAttribs = Attrib::Gen::ai_skater_profiles(Attrib::StringToKey("default"), 0);
    }

    // Lines 140-141 in the binary.
#line 140
    XCORE_PRINT("AiPath", "Skater profile: %s\n", profileName);
    XCORE_PRINT("AiPath", "Speed adjustment %f\n", mAttribs.speedAdjustment());

    mOllieWeights.Init(mAttribs.Num_ollieTrickWeights(), mAttribs, GetOllieTrickWeight);
    mNollieWeights.Init(mAttribs.Num_nollieTrickWeights(), mAttribs, GetNollieTrickWeight);
}

/// Entry index of the profile's ollie flip trick weights (WeightGroup::Init reader).
// 0x828059C8
#line 148
const ProfileTrickEntry &SkaterProfile::GetOllieTrickWeight(const Attrib::Gen::ai_skater_profiles &attribs, int index)
{
    XCORE_ASSERT((unsigned int) index < attribs.Num_ollieTrickWeights());
    return attribs.ollieTrickWeights(index);
}

/// Entry index of the profile's nollie flip trick weights (WeightGroup::Init reader).
// 0x82805A78
#line 154
const ProfileTrickEntry &SkaterProfile::GetNollieTrickWeight(const Attrib::Gen::ai_skater_profiles &attribs, int index)
{
    XCORE_ASSERT((unsigned int) index < attribs.Num_nollieTrickWeights());
    return attribs.nollieTrickWeights(index);
}

/// How much faster or slower than normal the skater rides (-1 to 1).
// 0x82805B28
#line 160
float SkaterProfile::GetSpeedAdjustment() const
{
    return mAttribs.speedAdjustment();
}

/**
  \brief Whether the skater may do tricks of a type: grabs only when the profile allows them, everything else.
  \param trickType  The trick type.
  \return           Whether the skater may do it.
*/
// 0x82805B38
#line 165
bool SkaterProfile::CanExecuteTrickType(Sk8::Score::ETrickType trickType) const
{
    if (trickType != Sk8::Score::eTrickTypeGrab)
        return true;

    return mAttribs.canGrab();
}

/**
  \brief Whether the skater may do a flip trick: it is in the ollie or nollie weights with a weight above 0.
  \param scorableID  The trick.
  \return            Whether the skater may do it.
*/
// 0x827F7FF8
#line 176
bool SkaterProfile::CanExecuteTrick(Sk8::Score::EScorableID scorableID) const
{
    float weight;

    if (mOllieWeights.GetWeight(scorableID, weight) || mNollieWeights.GetWeight(scorableID, weight))
        return weight > 0.0f;

    return false;
}

/**
  \brief Picks a flip trick: ollie or nollie at random by the profile's ollie/nollie ratio, then a trick of that
         group by its weights.
  \return  The trick.
*/
// 0x82805B60
#line 193
Sk8::Score::EScorableID SkaterProfile::GetRandomFlipTrickWeighted() const
{
    const float ollie = mAttribs.ollie();
    const float nollie = mAttribs.nollie();

    if (GetRandomFloatInRange(0.0f, nollie + ollie) < ollie)
        return mOllieWeights.GetRandomTrick();

    return mNollieWeights.GetRandomTrick();
}

/// Whether the skater celebrates (chance: the profile's celebration percentage).
// 0x82805C08
#line 212
bool SkaterProfile::GetRandomShouldCelebrate() const
{
    return GetRandomFloatInRange(0.0f, 100.0f) < mAttribs.celebrationPercentage();
}

/**
  \brief The landing chance scale of a trick with spins: the profile's per-180 scalar to the power of the spins.
  \param spin180Count  Number of half spins.
  \return              The scale.
*/
// 0x82805CA0
#line 222
float SkaterProfile::GetSpinPercentageScalar(unsigned int spin180Count) const
{
    float scalar = 1.0f;
    for (; spin180Count != 0; --spin180Count)
        scalar *= mAttribs.landingPercentagePer180SpinScalar();

    return scalar;
}

/**
  \brief Decides at random whether the skater wipes out on a trick: the landing percentage of the trick's
         difficulty (medium for an unknown difficulty), scaled for its spins, against a random percentage.
  \param scorableID    The trick.
  \param spin180Count  Number of half spins.
  \return              Whether the skater wipes out.
*/
// 0x82805CD8
#line 238
bool SkaterProfile::GetRandomShouldWipeout(Sk8::Score::EScorableID scorableID, unsigned int spin180Count) const
{
    Sk8::Score::TrickScoringSettings trickInfo(Sk8::Score::GetScorableIDString(scorableID));
    const float randomPercentage = GetRandomFloatInRange(0.0f, 100.0f);
    const float spinScalar = GetSpinPercentageScalar(spin180Count);

    // The prints sit on the binary's lines (249, 254, 259, 264, 269, 274).
#line 249
    XCORE_PRINT("AiPath", "[AI] GetRandomShouldWipeout %2.2f (%2.2f spin scalar (%u spin))- ", randomPercentage, spinScalar, spin180Count * 180);
    float landingPercentage;
    switch (trickInfo.GetDifficulty())
    {
    case Sk8::Score::eTrickDifficultyBasic:
        XCORE_PRINT("AiPath", "Basic trick");
        landingPercentage = mAttribs.landingPercentageBasic();
        break;

    case Sk8::Score::eTrickDifficultyMedium:
        XCORE_PRINT("AiPath", "Medium trick");
        landingPercentage = mAttribs.landingPercentageMedium();
        break;

    case Sk8::Score::eTrickDifficultyHard:
        XCORE_PRINT("AiPath", "Hard trick");
        landingPercentage = mAttribs.landingPercentageHard();
        break;

    default:
        XCORE_PRINT("AiPath", "DEFAULT trick (use medium)");
        landingPercentage = mAttribs.landingPercentageMedium();
        break;
    }
    const bool shouldWipeout = randomPercentage > landingPercentage * spinScalar;
    XCORE_PRINT("AiPath", " - %s\n", shouldWipeout ? "wipeout" : "success");
    return shouldWipeout;
}

/// A random float in [min, max].
// 0x827F80B0
#line 279
float SkaterProfile::GetRandomFloatInRange(float min, float max)
{
    return (static_cast<float>(rand()) / RAND_MAX) * (max - min) + min;
}

} // namespace AI
} // namespace Sk8
