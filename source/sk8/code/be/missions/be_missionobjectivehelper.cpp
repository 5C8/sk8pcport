// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MissionObjectiveHelper: fills a mission's objective list (ChallengeObjectiveItem array) from
/// the attributes of its challenge activity.

#include "be_missionobjectivehelper.h"

#include "be_mission_constants.h"
#include "be_missionobjectives.h"
#include "challenge/stategraph/activity.h"

#include <string.h>

#define MAX_OBJECTIVES 3    // the mission screens show at most three objectives (assert string)

namespace Sk8 {
namespace BE {

#line 13
// 0x8388B980
MissionObjectiveHelper::MissionObjectiveHelper()
{
}

// 0x8388B990
MissionObjectiveHelper::~MissionObjectiveHelper()
{
}

// 0x8388B998
int MissionObjectiveHelper::FillInObjectives(ChallengeRuntime::cActivity *pActivity, ChallengeObjectiveItem *pObjectiveItems)
{
    int objectivecount = 0;

    for (int i = 0; i < MAX_OBJECTIVES; i++)
    {
        pObjectiveItems[i].Reset();
    }

    // Pro challenges: the objectives depend on the pro challenge's goal.

    if (pActivity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
    {
        if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal05_BeatABDSecurity)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_SecurityChase);
            pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_TITLE_DO_CHASE");
            pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
            objectivecount++;
        }

        if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal01_BeatABD ||
            pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal02_GrindDist ||
            pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal04_TrickInSpot ||
            pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal05_BeatABDSecurity)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_EnterObstacle);
            SetupCustomProObjectives(pActivity, pObjectiveItems, objectivecount);
            pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
            objectivecount++;
        }

        if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal02_GrindDist)
        {
            // Grind a distance with any grind.
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_MeasurementSpecificTrickType);
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
            pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, Sk8::Score::eTrickTypeGrind);
            int intGrindValue = (int)pActivity->ProGrindMeasurement();
            pObjectiveItems[objectivecount].SetObjectiveMaxValue(intGrindValue);
            pObjectiveItems[objectivecount].SetObjectiveTrickMetricType(Sk8::Score::eTrickMetricTypeDistanceOverall);
            pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Meters);
            objectivecount++;
        }

        if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal03_JumpGap)
        {
            if (strcmp(pActivity->Name(), "fp_a2_prochallenge03") == 0)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_EnterGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_RIDEWALL");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_JUMPGAP");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_LANDIT");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;
            }
            else if (strcmp(pActivity->Name(), "fp_a2_prochallenge04") == 0)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_EnterGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_RIDEBLOCK");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_JUMPTHEGAP");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_GRINDLEFTRAIL");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;
            }
            else
            {

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_EnterGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_TITLE_DO_ENTERGAP");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_TITLE_TRICK_JUMPGAP");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;

                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpGap);
                pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_TITLE_TRICK_JUMPGAP");
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;
            }
        }

        if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal06_LineTimerSpots ||
            pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal08_LineTimerXSpots)
        {
            if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal06_LineTimerSpots)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_HitEachSpot);
                SetupCustomProObjectives(pActivity, pObjectiveItems, objectivecount);
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;
            }

            if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal08_LineTimerXSpots)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_LineTimerXofYPoints);

                // The "do Y" text is the plural form, the "do X of Y" text the singular one.


                const char *allNoneHALID = "";
                pActivity->ProObjectiveGoal8DoYHALID(allNoneHALID);
                const char *charAllNoneHALID = allNoneHALID;

                const char *someHALID = "";
                pActivity->ProObjectiveGoal8DoXofYHALID(someHALID);
                const char *charSomeHALID = someHALID;

                pObjectiveItems[objectivecount].SetHALString(charSomeHALID);
                pObjectiveItems[objectivecount].SetHALPluralString(charAllNoneHALID);
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(pActivity->ProTrickLineSpotRequirement());
                pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->Num_OTSSpotVolumes());
                objectivecount++;
            }

            if (pActivity->PointRequirement() > 0)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_LinePoints);
                pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->PointRequirement());
                pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
                objectivecount++;
            }
        }

        if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal07_TrickPattern ||
            pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal04_TrickInSpot)
        {
            // A trick pattern of one to three tricks; each trick is matched either exactly or by its type.









            Sk8::Challenge::tTrickSequenceInfo proTrickPattern = pActivity->ProTrickPattern();

            int intCheck = proTrickPattern.intTrickNum;
            intCheck++; // unused (kept as the binary has it)

            if (proTrickPattern.intTrickNum == 1)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_GeneralTrickObjectiveSingle);
                if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType1) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeExactTrick);
                }
                else if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType1) == Sk8::Score::eTrickPatterMatchTypeTrickType)
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
                }
                pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, Sk8::Score::GetTrickPatternItemValue(proTrickPattern.intIsType1, proTrickPattern.TrickName1));

                objectivecount++;
            }

            if (proTrickPattern.intTrickNum > 1)
            {
                pObjectiveItems[objectivecount].SetObjectiveType(eObjective_GeneralTrickObjective);
                if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType1) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeExactTrick);
                }
                else if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType1) == Sk8::Score::eTrickPatterMatchTypeTrickType)
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
                }
                pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, Sk8::Score::GetTrickPatternItemValue(proTrickPattern.intIsType1, proTrickPattern.TrickName1));

                if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType2) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(1, Sk8::Score::eTrickPatterMatchTypeExactTrick);
                }
                else if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType2) == Sk8::Score::eTrickPatterMatchTypeTrickType)
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(1, Sk8::Score::eTrickPatterMatchTypeTrickType);
                }
                pObjectiveItems[objectivecount].SetTrickPatternItemValue(1, Sk8::Score::GetTrickPatternItemValue(proTrickPattern.intIsType2, proTrickPattern.TrickName2));

                if (proTrickPattern.intTrickNum > 2)
                {
                    if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType3) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
                    {
                        pObjectiveItems[objectivecount].SetTrickMatchType(2, Sk8::Score::eTrickPatterMatchTypeExactTrick);
                    }
                    else if (Sk8::Score::GetMatchTypeEnum(proTrickPattern.intIsType3) == Sk8::Score::eTrickPatterMatchTypeTrickType)
                    {
                        pObjectiveItems[objectivecount].SetTrickMatchType(2, Sk8::Score::eTrickPatterMatchTypeTrickType);
                    }
                    pObjectiveItems[objectivecount].SetTrickPatternItemValue(2, Sk8::Score::GetTrickPatternItemValue(proTrickPattern.intIsType3, proTrickPattern.TrickName3));
                }
                else
                {
                    pObjectiveItems[objectivecount].SetTrickMatchType(2, Sk8::Score::eTrickPatterMatchTypeInvalid);
                }

                objectivecount++;
            }
        }
    }

    // Photo challenges: bones to break, or a custom objective text.
    if (pActivity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Photo)
    {
        if (pActivity->BreakBonesCount() > 0)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_BreakBones);
            pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->BreakBonesCount());
            pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
            objectivecount++;
            return objectivecount;
        }

        if (strlen(pActivity->PhotoCustomObjective()) != 0)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_PhotoCustom);
            pObjectiveItems[objectivecount].SetHALString(pActivity->PhotoCustomObjective());
            objectivecount++;
        }
    }

    // Film challenges: film in a no-skate zone, and get into a line.
    if (pActivity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Film)
    {
        if (pActivity->InANoSkateZoneObjective() == true)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_InANoSkateZone);
            pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_NOSKATEZONE");
            objectivecount++;
        }








        if (pActivity->FilmChallengeType() != Sk8::Challenge::eFilmChallengeType_NoLine)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_GetIntoALine);
            pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_GETLINE");
            objectivecount++;
        }
    }

    if (pActivity->PointRequirement() > 0)
    {
        bool boolValid = true;

        // The line timer pro goals already list their points as a line objective.
        if (pActivity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
        {
            if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal06_LineTimerSpots ||
                pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal08_LineTimerXSpots)
                boolValid = false;
        }

        if (boolValid)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_Points);

            if (pActivity->ChallengeType() != Sk8::Challenge::eChallengeTypes_OwnTheSpot)
            {
                pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->PointRequirement());
            }

            pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);
            objectivecount++;
        }
    }

    // Trick types required (a count each, or once).


    for (unsigned int i = 0; i < pActivity->Num_RequiredTrickType(); i++)
    {
        if (pActivity->RequiredTrickType(i) != Sk8::Score::eTrickTypeNone)
        {
            // Photo challenges show a checkbox instead of a count.

            if (pActivity->NumRequiredTrickType(i) == 0)
            {
                pObjectiveItems[objectivecount].SetObjectiveMaxValue(1);
            }
            else
            {
                pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->NumRequiredTrickType(i));
            }


            if (pActivity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Photo)
            {
                pObjectiveItems[objectivecount].SetForceCheckboxObjectiveResultStyle(true);
            }

            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_TrickType);
            pObjectiveItems[objectivecount].SetObjectiveTrickType(0, pActivity->RequiredTrickType(i));
            objectivecount++;
        }
    }

    // Jump distance.


    if (pActivity->JumpObjective() > 0)
    {
        pObjectiveItems[objectivecount].SetObjectiveType(eObjective_JumpDistance);
        pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->JumpObjective());
        objectivecount++;
    }

    // Measurements of a single trick (or of a trick type): distance, height, rotation or time.


    for (unsigned int i = 0; i < pActivity->Num_SpecificMeasurementObjective(); i++)
    {

        if (Sk8::Score::GetMatchTypeEnum(pActivity->SpecificMeasurementObjective(i).trickSequenceInfo.intIsType1) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_MeasurementSpecificTrick);
            Sk8::Score::TrickPatternItemValue trickPatternItemValue = Sk8::Score::GetTrickPatternItemValue(pActivity->SpecificMeasurementObjective(i).trickSequenceInfo.intIsType1, pActivity->SpecificMeasurementObjective(i).trickSequenceInfo.TrickName1);
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeExactTrick);
            pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, trickPatternItemValue);
        }
        else if (Sk8::Score::GetMatchTypeEnum(pActivity->SpecificMeasurementObjective(i).trickSequenceInfo.intIsType1) == Sk8::Score::eTrickPatterMatchTypeTrickType)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_MeasurementSpecificTrickType);
            Sk8::Score::TrickPatternItemValue trickPatternItemValue = Sk8::Score::GetTrickPatternItemValue(pActivity->SpecificMeasurementObjective(i).trickSequenceInfo.intIsType1, pActivity->SpecificMeasurementObjective(i).trickSequenceInfo.TrickName1);
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
            pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, trickPatternItemValue);
        }


        pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->SpecificMeasurementObjective(i).intMeasurementNum);


        pObjectiveItems[objectivecount].SetObjectiveTrickMetricType(pActivity->SpecificMeasurementObjective(i).metricType);


        switch (pActivity->SpecificMeasurementObjective(i).metricType)
        {
            case Sk8::Score::eTrickMetricTypeBoardRoll:
            case Sk8::Score::eTrickMetricTypePlayerYaw:
            case Sk8::Score::eTrickMetricTypePlayerPitch:
            {
                // Rotations.

                pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Degrees);
                break;
            }

            case Sk8::Score::eTrickMetricTypeDistanceAccumulated:
            case Sk8::Score::eTrickMetricTypeDistanceOverall:
            case Sk8::Score::eTrickMetricTypeHeight:
            case Sk8::Score::eTrickMetricTypeStepUp:
            {
                // Distances.

                pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Meters);
                break;
            }

            case Sk8::Score::eTrickMetricTypeTime:
            {
                // Time.

                pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Seconds);
                break;
            }

            case Sk8::Score::eTrickMetricTypeNone:
            case Sk8::Score::eTrickMetricTypeMax:
            {


                XCORE_ASSERT_MSG(false, "This is not a valid metric to be looking for");
                break;
            }
        }



        objectivecount++;
    }

    // Cumulative measurements over all tricks (or over a trick type).

    for (unsigned int i = 0; i < pActivity->Num_TotalMeasurementObjective(); i++)
    {

        if (Sk8::Score::GetMatchTypeEnum(pActivity->TotalMeasurementObjective(i).trickSequenceInfo.intIsType1) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_MeasurementCumulativeTrick);
            Sk8::Score::TrickPatternItemValue trickPatternItemValue = Sk8::Score::GetTrickPatternItemValue(pActivity->TotalMeasurementObjective(i).trickSequenceInfo.intIsType1, pActivity->TotalMeasurementObjective(i).trickSequenceInfo.TrickName1);
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeExactTrick);
            pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, trickPatternItemValue);
        }
        else if (Sk8::Score::GetMatchTypeEnum(pActivity->TotalMeasurementObjective(i).trickSequenceInfo.intIsType1) == Sk8::Score::eTrickPatterMatchTypeTrickType)
        {
            pObjectiveItems[objectivecount].SetObjectiveType(eObjective_MeasurementCumulativeTrickType);
            Sk8::Score::TrickPatternItemValue trickPatternItemValue = Sk8::Score::GetTrickPatternItemValue(pActivity->TotalMeasurementObjective(i).trickSequenceInfo.intIsType1, pActivity->TotalMeasurementObjective(i).trickSequenceInfo.TrickName1);
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
            pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, trickPatternItemValue);
        }


        pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->TotalMeasurementObjective(i).intMeasurementNum);


        pObjectiveItems[objectivecount].SetObjectiveTrickMetricType(pActivity->TotalMeasurementObjective(i).metricType);


        pObjectiveItems[objectivecount].SetObjectiveCurrentValue(0);


        switch (pActivity->TotalMeasurementObjective(i).metricType)
        {
            case Sk8::Score::eTrickMetricTypeBoardRoll:
            case Sk8::Score::eTrickMetricTypePlayerYaw:
            case Sk8::Score::eTrickMetricTypePlayerPitch:
            {

                pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Degrees);
                break;
            }

            case Sk8::Score::eTrickMetricTypeDistanceAccumulated:
            case Sk8::Score::eTrickMetricTypeDistanceOverall:
            case Sk8::Score::eTrickMetricTypeHeight:
            case Sk8::Score::eTrickMetricTypeStepUp:
            {

                pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Meters);
                break;
            }

            case Sk8::Score::eTrickMetricTypeTime:
            {

                pObjectiveItems[objectivecount].SetObjectiveMetric(eObjectiveMetricUnit_Seconds);
                break;
            }

            case Sk8::Score::eTrickMetricTypeNone:
            case Sk8::Score::eTrickMetricTypeMax:
            {

                XCORE_ASSERT_MSG(false, "This is not a valid metric to be looking for");
                break;
            }
        }



        objectivecount++;
    }

    // Trick sequences of up to three tricks.

    for (unsigned int i = 0; i < pActivity->Num_GeneralTrickObjective(); i++)
    {
        for (int j = 0; j < kMaxTricksPerSequence; j++)
        {
            pObjectiveItems[objectivecount].SetTrickMatchType(j, Sk8::Score::eTrickPatterMatchTypeInvalid);
        }

        pObjectiveItems[objectivecount].SetObjectiveType(eObjective_GeneralTrickObjective);

        if (Sk8::Score::GetMatchTypeEnum(pActivity->GeneralTrickObjective(i).intIsType1) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
        {
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeExactTrick);
        }
        else if (Sk8::Score::GetMatchTypeEnum(pActivity->GeneralTrickObjective(i).intIsType1) == Sk8::Score::eTrickPatterMatchTypeTrickType)
        {
            pObjectiveItems[objectivecount].SetTrickMatchType(0, Sk8::Score::eTrickPatterMatchTypeTrickType);
        }


        pObjectiveItems[objectivecount].SetTrickPatternItemValue(0, Sk8::Score::GetTrickPatternItemValue(pActivity->GeneralTrickObjective(i).intIsType1, pActivity->GeneralTrickObjective(i).TrickName1));


        if (Sk8::Score::GetMatchTypeEnum(pActivity->GeneralTrickObjective(i).intIsType2) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
        {
            pObjectiveItems[objectivecount].SetTrickMatchType(1, Sk8::Score::eTrickPatterMatchTypeExactTrick);
        }
        else if (Sk8::Score::GetMatchTypeEnum(pActivity->GeneralTrickObjective(i).intIsType2) == Sk8::Score::eTrickPatterMatchTypeTrickType)
        {
            pObjectiveItems[objectivecount].SetTrickMatchType(1, Sk8::Score::eTrickPatterMatchTypeTrickType);
        }

        pObjectiveItems[objectivecount].SetTrickPatternItemValue(1, Sk8::Score::GetTrickPatternItemValue(pActivity->GeneralTrickObjective(i).intIsType2, pActivity->GeneralTrickObjective(i).TrickName2));

        if (rw::core::stdc::StringCompare(pActivity->GeneralTrickObjective(i).TrickName3, "") != 0)
        {

            if (Sk8::Score::GetMatchTypeEnum(pActivity->GeneralTrickObjective(i).intIsType3) == Sk8::Score::eTrickPatterMatchTypeExactTrick)
            {
                pObjectiveItems[objectivecount].SetTrickMatchType(2, Sk8::Score::eTrickPatterMatchTypeExactTrick);
            }
            else if (Sk8::Score::GetMatchTypeEnum(pActivity->GeneralTrickObjective(i).intIsType3) == Sk8::Score::eTrickPatterMatchTypeTrickType)
            {
                pObjectiveItems[objectivecount].SetTrickMatchType(2, Sk8::Score::eTrickPatterMatchTypeTrickType);
            }

            pObjectiveItems[objectivecount].SetTrickPatternItemValue(2, Sk8::Score::GetTrickPatternItemValue(pActivity->GeneralTrickObjective(i).intIsType3, pActivity->GeneralTrickObjective(i).TrickName3));
        }


        objectivecount++;
    }

    // A number of any tricks.


    if (pActivity->SpecificNumTricksObjective() > 0)
    {
        pObjectiveItems[objectivecount].SetObjectiveType(eObjective_SpecificNumberOfAnyTricks);
        pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->SpecificNumTricksObjective());
        objectivecount++;
    }

    // Film for a time.


    if (pActivity->FilmTimeObjective() == true)
    {
        pObjectiveItems[objectivecount].SetObjectiveType(eObjective_FilmTime);
        pObjectiveItems[objectivecount].SetHALString("ID_CHALLENGE_FILM_HE_U1_FILM01_OBJ");
        objectivecount++;
    }

    // Follow the leader: stay close to the leader, and reach the destination.


    if (pActivity->FollowTheLeaderFailureDistance() > 0)
    {
        pObjectiveItems[objectivecount].SetObjectiveType(eObjective_FollowDistance);
        pObjectiveItems[objectivecount].SetObjectiveMaxValue(pActivity->FollowTheLeaderFailureDistance());
        pObjectiveItems[objectivecount].SetHALString(pActivity->FollowLeaderIDString());
        objectivecount++;

        XCORE_ASSERT(objectivecount <= MAX_OBJECTIVES);

        pObjectiveItems[objectivecount].SetObjectiveType(eObjective_FollowDestination);
        pObjectiveItems[objectivecount].SetHALString(pActivity->FollowDestinationIDString());
        objectivecount++;
    }

    XCORE_ASSERT(objectivecount <= MAX_OBJECTIVES);

    return objectivecount;
}
// 0x8388D6E0
void MissionObjectiveHelper::SetupCustomProObjectives(ChallengeRuntime::cActivity *pActivity, ChallengeObjectiveItem *pObjectiveItems, const int objectivecount)
{
    if (strcmp(pActivity->Name(), "ah_a4_prochallenge01") == 0) // obstacle texts by challenge name
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_DIVINGBOARD");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge05") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_MAKEIT");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge02") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_RIDEHUBBA");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge09") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_SKATEKINK");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge10") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_BUMPBAR");
    }
    else if (strcmp(pActivity->Name(), "ah_p3_prochallenge01") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_WINDOW");
    }
    else if (strcmp(pActivity->Name(), "he_a4_prochallenge02") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_STEPITUP");
    }
    else if (strcmp(pActivity->Name(), "he_a4_prochallenge01") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_BOWCOPING");
    }
    else if (strcmp(pActivity->Name(), "ah_p5_prochallenge01") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_GRINDTHERAIL");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge01") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_GRINDTHERAIL");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge08") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_ONTHEBOOK");
    }
    else if (strcmp(pActivity->Name(), "he_p3_prochallenge01") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_ONBENCH");
    }
    else if (strcmp(pActivity->Name(), "ah_p5_prochallenge02") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_ONBENCH");
    }
    else if (strcmp(pActivity->Name(), "fp_a2_prochallenge06") == 0)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_GRINDTHERAIL");
    }
    else if (pActivity->ProChallengeType() == Sk8::Challenge::eProChallengeType_Goal06_LineTimerSpots)
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_TITLE_DO_SPOTS");
    }
    else
    {
        pObjectiveItems[objectivecount].SetHALString("ID_OBJECTIVE_TITLE_DO_ENTEROBSTACLE");
    }
}

} // namespace BE
} // namespace Sk8
