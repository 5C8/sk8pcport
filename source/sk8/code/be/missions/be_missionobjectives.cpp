// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ChallengeObjectiveItem: one objective of a mission (type, trick pattern, metric, values) and
/// the localized title, result and status the mission screens show for it.

#include "be_missionobjectives.h"

#include "be_missionmanager.h"
#include "be/be_profile.h"
#include "be/be_stats.h"
#include "fe/localize/languagemanager.h"
#include "score/trickdatabase.h"
#include "Localizer/localizer.hpp"

#include <string.h>

#define OBJECTIVE_MAX_TRICK_PATTERNS 3     // trick pattern items per objective (assert string)
#define MAX_SCRATCH_LENGTH 128             // size of mScratchBuffer (assert string)

enum
{
    kObjectivesLocIdDistance = 0x1F59A0F8  ///< Follow distance title around the formatted distance (label unknown).
};

namespace Sk8 {
namespace BE {

/// Localized name of each trick type and the objective titles that count it (singular, plural);
/// "NULL" where no such objective exists.
Sk8::Score::sTrickCategory gTrickCategory[12] = {
    { "ID_TRICK_CATEGORY_NONE", "NULL", "NULL" },
    { "ID_TRICK_CATEGORY_AIR", "NULL", "NULL" },
    { "ID_TRICK_CATEGORY_FLIP", "ID_OBJECTIVE_TITLE_TRICK_FLIP", "ID_OBJECTIVE_TITLE_TRICK_FLIPS" },
    { "ID_TRICK_CATEGORY_GAP", "ID_OBJECTIVE_TITLE_TRICK_GAP", "ID_OBJECTIVE_TITLE_TRICK_GAPS" },
    { "ID_TRICK_CATEGORY_GRAB", "ID_OBJECTIVE_TITLE_TRICK_GRAB", "ID_OBJECTIVE_TITLE_TRICK_GRABS" },
    { "ID_TRICK_CATEGORY_GRIND", "ID_OBJECTIVE_TITLE_TRICK_GRIND", "ID_OBJECTIVE_TITLE_TRICK_GRINDS" },
    { "ID_TRICK_CATEGORY_INVERT", "NULL", "NULL" },
    { "ID_TRICK_CATEGORY_LIP", "NULL", "NULL" },
    { "ID_TRICK_CATEGORY_MANUAL", "ID_OBJECTIVE_TITLE_TRICK_MANUAL", "ID_OBJECTIVE_TITLE_TRICK_MANUALS" },
    { "ID_TRICK_CATEGORY_SLIDE", "NULL", "NULL" },
    { "ID_TRICK_CATEGORY_SPIN", "ID_OBJECTIVE_TITLE_TRICK_SPIN", "ID_OBJECTIVE_TITLE_TRICK_SPINS" },
    { "ID_TRICK_CATEGORY_REVERT", "ID_OBJECTIVE_TITLE_TRICK_REVERT", "ID_OBJECTIVE_TITLE_TRICK_REVERTS" }
};
char ChallengeObjectiveItem::mScratchBuffer[128];

#line 23
// 0x83888B58
ChallengeObjectiveItem::ChallengeObjectiveItem()
{
    Reset();
}
/// Clears the objective (type, completion, metric and values).
// 0x83888BE0
void ChallengeObjectiveItem::Reset()
{
    mObjectiveType = eObjective_Unknown;
    mbComplete = false;
    mObjectiveMetricUnit = eObjectiveMetricUnit_None;
    mObjectiveMaxValue = 0;
    mObjectiveCurrentValue = 0;
    mObjectiveTrickMetricType = Sk8::Score::eTrickMetricTypeNone;
    mForceCheckboxObjectiveResultStyle = false;
}

// 0x83888C40
ChallengeObjectiveItem::~ChallengeObjectiveItem()
{
}

// 0x83888C90
Sk8::Score::ETrickPatterMatchType ChallengeObjectiveItem::GetTrickMatchType(int index)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    return mTrickPatternItem[index].GetTrickPatternMatchType();
}

// 0x83888D00
void ChallengeObjectiveItem::SetTrickMatchType(int index, Sk8::Score::ETrickPatterMatchType matchType)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    mTrickPatternItem[index].SetTrickPatternMatchType(matchType);
}

// 0x83888D78
Sk8::Score::TrickPatternItemValue ChallengeObjectiveItem::GetTrickPatternItemValue(int index)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    return mTrickPatternItem[index].GetTrickPatternItemValue();
}

// 0x83888DF0
void ChallengeObjectiveItem::SetTrickPatternItemValue(int index, Sk8::Score::TrickPatternItemValue itemValue)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    mTrickPatternItem[index].SetTrickPatternItemValue(itemValue);
}

// 0x83888E68
ObjectiveType ChallengeObjectiveItem::GetObjectiveType()
{
    return mObjectiveType;
}

// 0x83888E78
void ChallengeObjectiveItem::SetObjectiveType(ObjectiveType objtype)
{
    mObjectiveType = objtype;
}

// 0x83888E90
bool ChallengeObjectiveItem::IsObjectiveComplete()
{
    return mbComplete;
}

// 0x83888EA0
void ChallengeObjectiveItem::SetObjectiveComplete(bool bState)
{
    mbComplete = bState;
}

// 0x83888EB8
ObjectiveMetricUnit ChallengeObjectiveItem::GetObjectiveMetric()
{
    return mObjectiveMetricUnit;
}

// 0x83888EC8
void ChallengeObjectiveItem::SetObjectiveMetric(ObjectiveMetricUnit objUnit)
{
    mObjectiveMetricUnit = objUnit;
}

// 0x83888EE0
int ChallengeObjectiveItem::GetObjectiveMaxValue()
{
    return mObjectiveMaxValue;
}

// 0x83888EF0
void ChallengeObjectiveItem::SetObjectiveMaxValue(int value)
{
    mObjectiveMaxValue = value;
}

// 0x83888F08
int ChallengeObjectiveItem::GetObjectiveCurrentValue()
{
    return mObjectiveCurrentValue;
}

// 0x83888F18
void ChallengeObjectiveItem::SetObjectiveCurrentValue(int value)
{
    mObjectiveCurrentValue = value;
}

// 0x83888F30
void ChallengeObjectiveItem::AddObjectiveCurrentValue(int value)
{
    mObjectiveCurrentValue += value;
}

// 0x83888F58
int ChallengeObjectiveItem::GetObjectiveTargetValue()
{
    return mObjectiveTargetValue;
}

// 0x83888F68
void ChallengeObjectiveItem::SetObjectiveTargetValue(int value)
{
    mObjectiveTargetValue = value;
}

// 0x83888F80
void ChallengeObjectiveItem::SetObjectiveTrickMetricType(Sk8::Score::ETrickMetricType trick)
{
    mObjectiveTrickMetricType = trick;
}

// 0x83888F98
Sk8::Score::ETrickMetricType ChallengeObjectiveItem::GetObjectiveTrickMetricType()
{
    return mObjectiveTrickMetricType;
}

// 0x83888FA8
Sk8::Score::ETrickType ChallengeObjectiveItem::GetObjectiveTrickType(int index)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    return mTrickPatternItem[index].GetTrickType();
}
/// Makes trick pattern item index match any trick of tricktype.
// 0x83889018
void ChallengeObjectiveItem::SetObjectiveTrickType(int index, Sk8::Score::ETrickType tricktype)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    mTrickPatternItem[index].SetTrickPatternMatchType(Sk8::Score::eTrickPatterMatchTypeTrickType);
    mTrickPatternItem[index].SetTrickType(tricktype);
}

// 0x838890A8
int ChallengeObjectiveItem::GetObjectiveTrickIndex(int index)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);
    return mTrickPatternItem[index].GetTrickIndex();
}
/// Makes trick pattern item index match exactly the trick trickindex.
// 0x83889118
void ChallengeObjectiveItem::SetObjectiveTrickIndex(int index, int trickindex)
{
    XCORE_ASSERT(index>=0 && index<OBJECTIVE_MAX_TRICK_PATTERNS);

    mTrickPatternItem[index].SetTrickPatternMatchType(Sk8::Score::eTrickPatterMatchTypeExactTrick);
    mTrickPatternItem[index].SetTrickIndex(trickindex);
}
/// Localized title of the objective, built in mScratchBuffer (or the HAL string set for it).
// 0x838891A8
const char *ChallengeObjectiveItem::GetObjectiveTitle()
{
    const char *pText = "#UNKNOWN";

    switch (mObjectiveType)
    {
        case eObjective_Unknown:
            break;

        case eObjective_JumpDistance:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_TRICK_JUMP");

            ProfileBackEnd *pProfileBE = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));

            if (pProfileBE->GetUnits() == eUnitsType_Imperial)
            {
                testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_TRICK_JUMP_FEET");
            }

            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, UpdateUnitValue(mObjectiveMaxValue));
            pText = mScratchBuffer;

            break;
        }

        case eObjective_LineTimerXofYPoints:
        {
            unsigned int testHash1 = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_OFBENCHES");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash1, mObjectiveCurrentValue, mObjectiveMaxValue);
            pText = mScratchBuffer;
            break;
        }

        // Objectives titled by the HAL string they were set up with.
        case eObjective_Tutorial:
        case eObjective_SecurityChase:
        case eObjective_EnterObstacle:
        case eObjective_EnterGap:
        case eObjective_JumpGap:
        case eObjective_GrindRail:
        case eObjective_HitEachSpot:
        case eObjective_LineTimerPoints:
        case eObjective_FilmTime:
        case eObjective_GetIntoALine:
        case eObjective_InANoSkateZone:
        case eObjective_InAChase:
        case eObjective_PhotoCustom:
            pText = mHALString.c_str();
            break;

        case eObjective_Points:
        {

            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_GET_POINTS");
            if (!MissionBackEndManager::IsMissionInactive())
            {
                // Own the spot: beat the points of the spot's owner.
                if (MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
                {
                    testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_BEATPOINTS");
                }
            }
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveMaxValue);
            pText = mScratchBuffer;

            break;
        }

        case eObjective_LinePoints:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("HAL_OBJECTIVE_DOAXLINE");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveMaxValue);
            pText = mScratchBuffer;

            break;
        }

        case eObjective_BreakBones:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_BREAKBONES");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveMaxValue);
            pText = mScratchBuffer;

            break;
        }

        // A number of tricks of one type: the trick type's singular or plural title.
        case eObjective_TrickType:
        {
            const char *pTrickText = "ID_COMMON_NUMBER";

            int NumTricks = mObjectiveMaxValue;

            if (NumTricks > 1)
            {
                pTrickText = gTrickCategory[mTrickPatternItem[0].GetTrickType()].mTrickTypeHALPlural;
            }
            else
            {
                pTrickText = gTrickCategory[mTrickPatternItem[0].GetTrickType()].mTrickTypeHALSingle;
            }

            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash(pTrickText);
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, NumTricks);
            pText = mScratchBuffer;

            break;
        }

        // A measurement (distance, height, rotation, time) of one trick type; flips are measured
        // as air, slides by the slide category, rotations as spins.
        case eObjective_MeasurementSpecificTrickType:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_DO_METRIC");
            if (mObjectiveMetricUnit == eObjectiveMetricUnit_Degrees)
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                              mObjectiveMaxValue,
                                                              GetObjectiveMetricText(),


                                                              "ID_TRICK_CATEGORY_SPIN");
            }
            else if (GetObjectiveTrickType(0) == Sk8::Score::eTrickTypeFlip)
            {
                if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  UpdateUnitValue(mObjectiveMaxValue),
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_AIR");
                }
                else
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  mObjectiveMaxValue,
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_AIR");
                }
            }
            else if (GetObjectiveTrickType(0) == Sk8::Score::eTrickTypeSlide)
            {
                if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  UpdateUnitValue(mObjectiveMaxValue),
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_SLIDE");
                }
                else
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  mObjectiveMaxValue,
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_SLIDE");
                }
            }


            else if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                              UpdateUnitValue(mObjectiveMaxValue),
                                                              GetObjectiveMetricText(),


                                                              gTrickCategory[GetObjectiveTrickType(0)].mTrickName);
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                              mObjectiveMaxValue,
                                                              GetObjectiveMetricText(),


                                                              gTrickCategory[GetObjectiveTrickType(0)].mTrickName);
            }

            pText = mScratchBuffer;

            break;
        }

        // A measurement of one exact trick.
        case eObjective_MeasurementSpecificTrick:
        {
            Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();
            const char *pTrickText = trickDatabase.GetTrickHALName(GetObjectiveTrickIndex(0));
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_DO_METRIC");





            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, UpdateUnitValue(mObjectiveMaxValue), GetObjectiveMetricText(), pTrickText);
            pText = mScratchBuffer;

            break;
        }

        // A total measurement over the tricks of one type.
        case eObjective_MeasurementCumulativeTrickType:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_TOTAL_METRIC");


            if (mObjectiveMetricUnit == eObjectiveMetricUnit_Degrees)
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                              mObjectiveMaxValue,
                                                              GetObjectiveMetricText(),


                                                              "ID_TRICK_CATEGORY_SPIN");
            }
            else if (GetObjectiveTrickType(0) == Sk8::Score::eTrickTypeFlip)
            {
                if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  UpdateUnitValue(mObjectiveMaxValue),
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_AIR");
                }
                else
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  mObjectiveMaxValue,
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_AIR");
                }
            }
            else if (GetObjectiveTrickType(0) == Sk8::Score::eTrickTypeSlide)
            {
                if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  UpdateUnitValue(mObjectiveMaxValue),
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_SLIDE");
                }
                else
                {
                    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                                  mObjectiveMaxValue,
                                                                  GetObjectiveMetricText(),


                                                                  "ID_TRICK_CATEGORY_SLIDE");
                }
            }


            else if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                              UpdateUnitValue(mObjectiveMaxValue),
                                                              GetObjectiveMetricText(),


                                                              gTrickCategory[GetObjectiveTrickType(0)].mTrickName);
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash,
                                                              mObjectiveMaxValue,
                                                              GetObjectiveMetricText(),


                                                              gTrickCategory[GetObjectiveTrickType(0)].mTrickName);
            }

            pText = mScratchBuffer;

            break;
        }

        // A total measurement over one exact trick.
        case eObjective_MeasurementCumulativeTrick:
        {
            Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();
            const char *pTrickText = trickDatabase.GetTrickHALName(GetObjectiveTrickIndex(0));

            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_TOTAL_METRIC");





            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, UpdateUnitValue(mObjectiveMaxValue), GetObjectiveMetricText(), pTrickText);

            pText = mScratchBuffer;


            break;
        }

        // One trick: "do a <trick>", the trick named by its type or by the trick database.
        case eObjective_GeneralTrickObjectiveSingle:
        {



            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_DO1VAGUE");
            const char *pTrick1 = "#UNKNOWN";

            Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();

            if (mTrickPatternItem[0].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeTrickType)
            {
                char pScratch2[32];
                unsigned int testHash2 = EA::Localizer::LocalizerManager::StringHash(gTrickCategory[GetObjectiveTrickType(0)].mTrickName);
                // The binary passes pTrick1 + 1 ("UNKNOWN") here; kept.
                EA::Localizer::LocalizerManager::FormatString(pScratch2, testHash2, pTrick1 + 1);
                pTrick1 = &pScratch2[1];
            }
            else
            {
                pTrick1 = trickDatabase.GetTrickHALName(GetObjectiveTrickIndex(0));
            }



            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, pTrick1);

            pText = mScratchBuffer;
            break;
        }

        // Two or three tricks: "<trick> to <trick> [to <trick>]".
        case eObjective_GeneralTrickObjective:
        {





            const char *pTrick1 = "#UNKNOWN";
            const char *pTrick2 = "#UNKNOWN";
            const char *pTrick3 = "#UNKNOWN";

            bool useThirdItem = false;

            Sk8::Score::TrickDatabase &trickDatabase = SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> >::Get();

            if (mTrickPatternItem[0].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeTrickType)

                pTrick1 = gTrickCategory[GetObjectiveTrickType(0)].mTrickName;

            else if (mTrickPatternItem[0].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeExactTrick)

                pTrick1 = trickDatabase.GetTrickHALName(GetObjectiveTrickIndex(0));


            if (mTrickPatternItem[1].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeTrickType)

                pTrick2 = gTrickCategory[GetObjectiveTrickType(1)].mTrickName;

            else if (mTrickPatternItem[1].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeExactTrick)

                pTrick2 = trickDatabase.GetTrickHALName(GetObjectiveTrickIndex(1));


            if (mTrickPatternItem[2].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeTrickType)
            {
                pTrick3 = gTrickCategory[GetObjectiveTrickType(2)].mTrickName;
                if (rw::core::stdc::StringCompare(pTrick3, "") != 0)

                    useThirdItem = true;
            }

            else if (mTrickPatternItem[2].GetTrickPatternMatchType() == Sk8::Score::eTrickPatterMatchTypeExactTrick)
            {
                pTrick3 = trickDatabase.GetTrickHALName(GetObjectiveTrickIndex(2));
                if (rw::core::stdc::StringCompare(pTrick3, "") != 0)

                    useThirdItem = true;
            }


            if (useThirdItem)
            {
                unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_TRICK_TO_TRICK_TO_TRICK");






                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, pTrick1, pTrick2, pTrick3);
            }

            else
            {
                unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_TRICK_TO_TRICK");





                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, pTrick1, pTrick2);
            }




            pText = mScratchBuffer;
            break;
        }

        // A number of any tricks.
        case eObjective_SpecificNumberOfAnyTricks:
        {

            int NumTricks = mObjectiveMaxValue;

            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("#TRICKS");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, NumTricks);
            pText = mScratchBuffer;

            break;
        }

        // Follow the leader: stay within the distance (formatted in the profile's units).
        case eObjective_FollowDistance:
        {
            int distance = mObjectiveMaxValue;



            char distBuf[16];
            Sk8::FE::LanguageManager::FormatDistance(distBuf, (float)distance);




            unsigned int locId = kObjectivesLocIdDistance;
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, locId, &distBuf[1]);
            pText = mScratchBuffer;

            break;
        }

        case eObjective_FollowDestination:
        {
            pText = mHALString.c_str();
            break;
        }
    }

    // Localized strings start with a marker character; the HAL strings are passed on as they are.

    XCORE_ASSERT(strlen(pText)<MAX_SCRATCH_LENGTH);
    return pText;
}

// 0x83889E20
int ChallengeObjectiveItem::UpdateUnitValue(int value)
{
    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
    return statsBackEnd->ConvertUnits(value);
}
/// HAL id of the objective's unit: distance (metres or feet by the profile), degrees, time, or a plain number.
// 0x83889E60
const char *ChallengeObjectiveItem::GetObjectiveMetricText()
{
    const char *pMetric = "ID_COMMON_NUMBER";

    switch (mObjectiveMetricUnit)
    {
        case eObjectiveMetricUnit_Meters:
        {
            ProfileBackEnd *pProfileBE = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));

            if (pProfileBE->GetUnits() == eUnitsType_Metric)

                pMetric = "ID_COMMON_METRIC_DISTANCE";

            else

                pMetric = "ID_COMMON_METRIC_NEW_FEET";


            break;
        }

        case eObjectiveMetricUnit_Degrees:
            pMetric = "ID_COMMON_METRIC_DEGREES";

            break;

        case eObjectiveMetricUnit_Seconds:

            pMetric = "ID_COMMON_METRIC_TIME";

            break;

        case eObjectiveMetricUnit_None:

            pMetric = "ID_COMMON_NUMBER";
            break;
    }


    return pMetric;
}
/// Whether the objective is met: values compared with the maximum, or the completion flag.
// 0x83889F40
bool ChallengeObjectiveItem::GetObjectiveStatus()
{
    switch (mObjectiveType)
    {
        case eObjective_Unknown:
            break;

        case eObjective_Points:
        case eObjective_LinePoints:

            if (!MissionBackEndManager::IsMissionInactive())
            {
                // Own the spot: the owner's score has to be beaten, not matched.
                if (MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
                {
                    if (mObjectiveCurrentValue > mObjectiveMaxValue)
                        return true;
                    else
                        return false;
                }
            }
            if (mObjectiveCurrentValue >= mObjectiveMaxValue)
            {
                return true;
            }

            break;

        case eObjective_BreakBones:
        {
            if (mObjectiveCurrentValue >= mObjectiveMaxValue)
            {
                return true;
            }

            break;
        }
        case eObjective_TrickType:
        {
            if (mObjectiveCurrentValue >= mObjectiveMaxValue)
            {
                return true;
            }

            break;
        }

        case eObjective_Tutorial:
        case eObjective_JumpDistance:
        case eObjective_MeasurementSpecificTrickType:
        case eObjective_MeasurementSpecificTrick:
        case eObjective_MeasurementCumulativeTrickType:
        case eObjective_MeasurementCumulativeTrick:
        case eObjective_GeneralTrickObjective:
        case eObjective_SecurityChase:
        case eObjective_EnterObstacle:
        case eObjective_EnterGap:
        case eObjective_JumpGap:
        case eObjective_GrindRail:
        case eObjective_HitEachSpot:
        case eObjective_LineTimerPoints:
        case eObjective_LineTimerXofYPoints:
        case eObjective_SpecificNumberOfAnyTricks:
        case eObjective_FilmTime:
        case eObjective_FollowDistance:
        case eObjective_FollowDestination:
        case eObjective_GeneralTrickObjectiveSingle:
        case eObjective_GetIntoALine:
        case eObjective_InANoSkateZone:
        case eObjective_InAChase:
        case eObjective_PhotoCustom:
        {











            return mbComplete;
        }
    }

    return false;
}
/// Whether the result column shows a checkbox (true) rather than a value.
// 0x8388A0D8
bool ChallengeObjectiveItem::GetObjectiveResultStyle()
{
    switch (mObjectiveType)
    {
        case eObjective_Unknown:
            break;

        case eObjective_Points:
        case eObjective_Tutorial:
        case eObjective_SecurityChase:
        case eObjective_EnterObstacle:
        case eObjective_EnterGap:
        case eObjective_JumpGap:
        case eObjective_GrindRail:
        case eObjective_HitEachSpot:
        case eObjective_LineTimerPoints:
        case eObjective_LineTimerXofYPoints:
        case eObjective_BreakBones:
        case eObjective_LinePoints:

            return true;

            break;

        case eObjective_TrickType:
            // One trick, or a photo challenge's trick type, is a checkbox.
            if (mObjectiveMaxValue == 1 || mForceCheckboxObjectiveResultStyle)
                return true;

            break;

        case eObjective_JumpDistance:

            return true;

            break;

        case eObjective_MeasurementSpecificTrickType:
        case eObjective_MeasurementSpecificTrick:

            return true;

            break;

        case eObjective_GeneralTrickObjective:
        case eObjective_GeneralTrickObjectiveSingle:

            return true;

            break;

        case eObjective_FilmTime:

            return true;

            break;

        case eObjective_SpecificNumberOfAnyTricks:

            if (mObjectiveMaxValue == 1)
                return true;

            // No break here in the binary: falls through to the next case (so always true).


        case eObjective_FollowDistance:
            return true;
            break;

        case eObjective_FollowDestination:

            return true;

            break;

        case eObjective_GetIntoALine:

            return true;

            break;

        case eObjective_InANoSkateZone:

            return true;

            break;

        case eObjective_InAChase:

            return true;

            break;

        case eObjective_PhotoCustom:

            return true;
    }









    return false;
}

/// Localized result of the objective (current value, points, count), built in mScratchBuffer.
// 0x8388A260
const char *ChallengeObjectiveItem::GetObjectiveResult()
{
    const char *pText = "#UNKNOWN";

    switch (mObjectiveType)
    {
        case eObjective_Unknown:
            break;

        case eObjective_MeasurementSpecificTrickType:
        case eObjective_MeasurementSpecificTrick:
        case eObjective_GeneralTrickObjective:
        case eObjective_GeneralTrickObjectiveSingle:
            break;

        case eObjective_MeasurementCumulativeTrickType:
        case eObjective_MeasurementCumulativeTrick:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_METRIC_VALUE");

            if (mObjectiveMetricUnit == eObjectiveMetricUnit_Meters)
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, UpdateUnitValue(mObjectiveCurrentValue), GetObjectiveMetricText());
            }
            else
            {
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveCurrentValue, GetObjectiveMetricText());
            }
            pText = mScratchBuffer;

            break;
        }

        case eObjective_Points:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_GET_POINTS");
            if (!MissionBackEndManager::IsMissionInactive())
            {
                if (MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
                {
                    testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_BEATPOINTS");
                }
            }
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveMaxValue);
            pText = mScratchBuffer;

            break;
        }

        case eObjective_LinePoints:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("HAL_OBJECTIVE_DOAXLINE");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveMaxValue);
            pText = mScratchBuffer;
            break;
        }

        case eObjective_BreakBones:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_BREAKBONES");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveMaxValue);
            pText = mScratchBuffer;
            break;
        }

        case eObjective_JumpDistance:
        {
            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_TRICK_JUMP");

            ProfileBackEnd *pProfileBE = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));

            if (pProfileBE->GetUnits() == eUnitsType_Imperial)
            {
                testHash = EA::Localizer::LocalizerManager::StringHash("ID_OBJECTIVE_TITLE_TRICK_JUMP_FEET");
            }

            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, UpdateUnitValue(mObjectiveMaxValue));
            pText = mScratchBuffer;

            break;
        }

        case eObjective_TrickType:
        {
            if (!mForceCheckboxObjectiveResultStyle)
            {
                unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_NUMBER_OVER_NUMBER");
                EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveCurrentValue, mObjectiveMaxValue);
                pText = mScratchBuffer;
            }
            break;
        }

        case eObjective_SpecificNumberOfAnyTricks:
        {
















            unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_NUMBER_OVER_NUMBER");
            EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, mObjectiveCurrentValue, mObjectiveMaxValue);
            pText = mScratchBuffer;

            break;
        }

        // Checkbox objectives show no result text.
        case eObjective_Tutorial:
        case eObjective_SecurityChase:
        case eObjective_EnterObstacle:
        case eObjective_EnterGap:
        case eObjective_JumpGap:
        case eObjective_GrindRail:
        case eObjective_HitEachSpot:
        case eObjective_LineTimerPoints:
        case eObjective_LineTimerXofYPoints:
        case eObjective_FilmTime:
        case eObjective_FollowDistance:
        case eObjective_FollowDestination:
        case eObjective_GetIntoALine:
        case eObjective_InANoSkateZone:
        case eObjective_InAChase:
        case eObjective_PhotoCustom:
            pText = "";
            break;
    }

    XCORE_ASSERT(strlen(pText)<MAX_SCRATCH_LENGTH);
    return pText;
}

// 0x8388A5E8
void ChallengeObjectiveItem::SetHALString(eastl::basic_string<char,eastl::allocator> halstring)
{
    mHALString = halstring;
}
// 0x8388A628
void ChallengeObjectiveItem::SetHALPluralString(eastl::basic_string<char,eastl::allocator> halstring)
{
    mHALPluralString = halstring;
}

} // namespace BE
} // namespace Sk8
