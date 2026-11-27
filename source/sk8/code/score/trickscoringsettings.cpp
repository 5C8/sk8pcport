// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TrickScoringSettings: a trick's scoring settings, looked up in the trick database and copied from
/// its scoring_trick attributes.

#include "trickscoringsettings.h"

#include "trickdatabase.h"
#include "generated/attribsys/classes/scoring_trick.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> > TrickDatabaseSingleton;

// A scoring warning prints the failed condition and a message on the Scoring channel; no assert.
#define SCORING_WARNING(expr, ...) \
    if (!(expr)) { XCORE_PRINT("Scoring", "[Scoring][WARNING] (%s): ", #expr); XCORE_PRINT("Scoring", __VA_ARGS__); }


namespace Sk8 {
namespace Score {

/// Invalid settings: no trick, no metrics, no inputs. (mSwitchVariantID is left uninitialized.)
// 0x82F81928
TrickScoringSettings::TrickScoringSettings()
    : mTrickMetricPoints(NULL)
    , mTrickMetricTypes(NULL)
    , mTrickName(NULL)
    , mTrickNameHal(NULL)
    , mBaseScore(0)
    , mTrickIndex(0)
    , mScorableID(eScorableID_INVALID), mFakieVariantID(eScorableID_INVALID)
    , mTrickType(eTrickTypeNone)
    , mIsValid(false)
    , mDifficulty(eTrickDifficultyNone), mTrickTutorialType(eTrickTypeNone)
    , mTrickDescriptionHal(NULL), mSubstituteTrickGroup(0), mMinTrickTime(0.0f)
    , mTrickBookSortingIndex(1), mTrickGesture(Sk8::BE::eSk8ControllerGesture_None)
{
    for (int i = 0; i < 7; ++i)
    {
        mTrickInputs[i] = eTrickInput_NONE;
        mTrickInputsGoofy[i] = eTrickInput_NONE;
    }
}

// 0x82F88E08
TrickScoringSettings::TrickScoringSettings(const Util::FastString<36> &trickName)
{
    LookupTrick(trickName);
}

// 0x82F86E88
TrickScoringSettings::TrickScoringSettings(const char *trickName)
{
    LookupTrick(trickName);
}

// 0x82F85620
TrickScoringSettings::TrickScoringSettings(unsigned int trickIndex)
{
    LookupTrick(trickIndex);
}

// 0x82F819C8
TrickScoringSettings::~TrickScoringSettings()
{
}

// 0x82F819D0
void TrickScoringSettings::Reset()
{
    mIsValid = false;
}

// 0x82F819E0
void TrickScoringSettings::Set(const TrickScoringSettings &trickScoringSettings)
{
    // Only the validity of invalid settings is copied; mSwitchVariantID is never copied.
    mIsValid = trickScoringSettings.mIsValid;
    if (mIsValid)
    {
        mTrickIndex = trickScoringSettings.mTrickIndex;
        mScorableID = trickScoringSettings.mScorableID;
        mFakieVariantID = trickScoringSettings.mFakieVariantID;
        mBaseScore = trickScoringSettings.mBaseScore;
        mTrickType = trickScoringSettings.mTrickType;
        mTrickMetricPoints = trickScoringSettings.mTrickMetricPoints;
        mTrickMetricTypes = trickScoringSettings.mTrickMetricTypes;
        mTrickName = trickScoringSettings.mTrickName;
        mTrickNameHal = trickScoringSettings.mTrickNameHal;
        mDifficulty = trickScoringSettings.mDifficulty;
        mTrickTutorialType = trickScoringSettings.mTrickTutorialType;
        mTrickDescriptionHal = trickScoringSettings.mTrickDescriptionHal;
        mSubstituteTrickGroup = trickScoringSettings.mSubstituteTrickGroup;
        mMinTrickTime = trickScoringSettings.mMinTrickTime;
        mTrickBookSortingIndex = trickScoringSettings.mTrickBookSortingIndex;
        mTrickGesture = trickScoringSettings.mTrickGesture;

        for (int i = 0; i < 7; ++i)
        {
            mTrickInputs[i] = trickScoringSettings.mTrickInputs[i];
            mTrickInputsGoofy[i] = trickScoringSettings.mTrickInputsGoofy[i];
        }
    }
}


// 0x82F83F00
void TrickScoringSettings::Set(const Attrib::Gen::scoring_trick &trickAttributes, unsigned int trickIndex)
{
    // The metric points and types, and the names, stay pointers into the attribute data.
    mTrickIndex = trickIndex;
    mIsValid = true;
    mScorableID = trickAttributes.ScorableID();
    mBaseScore = trickAttributes.BaseScore();
    mTrickType = trickAttributes.TrickType();
    mFakieVariantID = trickAttributes.FakieVariant();
    XCORE_ASSERT((mTrickType >= 0) && (mTrickType < eTrickTypeMax));

    mTrickMetricPoints = &trickAttributes.mTrickMetricPoints();
    mTrickMetricTypes = &trickAttributes.mTrickMetricTypes();
    mTrickName = trickAttributes.TrickName();
    mTrickNameHal = trickAttributes.TrickName_HAL();
    mDifficulty = trickAttributes.TrickDifficulty();
    mTrickTutorialType = trickAttributes.TrickTutorialType();
    mTrickDescriptionHal = trickAttributes.TrickDescription_HAL();
    mSubstituteTrickGroup = trickAttributes.SubstituteTrickGroup();
    mMinTrickTime = trickAttributes.MinTrickTime();
    mTrickBookSortingIndex = trickAttributes.SortingIndex();
    mTrickGesture = trickAttributes.ControllerGesture();

    for (int i = 0; i < 7; ++i)
    {
        mTrickInputs[i] = trickAttributes.TrickButtonInputs(i);
        mTrickInputsGoofy[i] = trickAttributes.TrickButtonInputsGoofy(i);
    }
}



// 0x82F84F80
void TrickScoringSettings::LookupTrick(unsigned int trickIndex)
{
    mIsValid = false;

    TrickDatabase &trickDatabase = TrickDatabaseSingleton::Get();

    if (trickIndex < trickDatabase.GetNumTricksInAttribulator())
    {
        Attrib::Gen::scoring_trick trickAttributes(trickDatabase.FindKeyFromTrickIndex(trickIndex), 0);
        Set(trickAttributes, trickIndex);
    }
    else
    {
        // An index past the trick database's tricks: the settings stay invalid.

        SCORING_WARNING(0, "Trick %u is out of range (0 <= trickIndex < %u)!\n", trickIndex, trickDatabase.GetNumTricksInAttribulator());
    }
}

// 0x82F88078
void TrickScoringSettings::LookupTrick(const Util::FastString<36> &trickName)
{
    char trickNameString[Util::FastString<36>::MAX_SIZE];

    trickName.ToUpperString(trickNameString);
    LookupTrick(trickNameString);
}

// 0x82F86518
void TrickScoringSettings::LookupTrick(const char *trickName)
{
    const Attrib::Collection *collection = Attrib::FindCollection(Attrib::Gen::scoring_trick::ClassKey(), Attrib::StringToLowerCaseKey(trickName));
    SCORING_WARNING(collection, "Can't find collection for trick '%s'!\n", trickName);

    mIsValid = false;

    if (collection)
    {
        Attrib::Gen::scoring_trick trickAttributes(collection, 0);
        SCORING_WARNING(trickAttributes.IsValid(), "Invalid attrib data for trick '%s'!\n", trickName);

        if (trickAttributes.IsValid())
        {
            unsigned __int64 collectionKey = Attrib::GetCollectionKey(collection);
            unsigned int trickIndex = TrickDatabaseSingleton::Get().FindTrickIndexFromKey(collectionKey);
            // Every index but kInvalidTrickIndex is a trick's (the binary tests trickIndex < 0xFFFFFFFF).
            if (trickIndex < static_cast<unsigned int>(kInvalidTrickIndex))
            {
                Set(trickAttributes, trickIndex);
            }
            else
            {
                SCORING_WARNING(0, "Trick found, but key lookup failed for '%s'!\n", trickName);
            }
        }
    }
}

} // namespace Score
} // namespace Sk8
