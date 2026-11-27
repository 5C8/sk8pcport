// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MissionObjectiveHelper: builds the objective list of a mission screen from a challenge activity.

#ifndef BE_MISSIONS_BE_MISSIONOBJECTIVEHELPER_H
#define BE_MISSIONS_BE_MISSIONOBJECTIVEHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace BE {

class ChallengeObjectiveItem;

/// Builds the objective list of a mission: FillInObjectives fills the ChallengeObjectiveItem array from the objectives
/// of a challenge activity (ID_OBJECTIVE_ text ids) and returns how many there are; SetupCustomProObjectives fills in
/// the custom objectives of the pro challenges.
class MissionObjectiveHelper
{
public:
    MissionObjectiveHelper();

    ~MissionObjectiveHelper();

    int FillInObjectives(ChallengeRuntime::cActivity *pActivity, ChallengeObjectiveItem *pObjectiveItems);

private:
    void SetupCustomProObjectives(ChallengeRuntime::cActivity *pActivity, ChallengeObjectiveItem *pObjectiveItems, const int objectivecount);
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_MISSIONOBJECTIVEHELPER_H
