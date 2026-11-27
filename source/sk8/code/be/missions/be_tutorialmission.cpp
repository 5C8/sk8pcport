// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::TutorialMissionBackEnd: the tutorial mission back end (controller sequence and gesture of the
/// lesson, sign-up and end options, tutorial texts, the pro tutorials) and the tutorial controller tables.

#include "be_tutorialmission.h"

#include "be_missionmanager.h"
#include "be/be_profile.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"

namespace Sk8 {
namespace BE {

/// Button text of each controller sequence (eSk8ControllerSequence), Xenon then PS3.
sTutorialControllerInfo gTutorialControllerInfo[13] = {
    { "none", "none" },
    { "x", "square" },
    { "a", "ex" },
    { "ax", "square_ex" },
    { "leftanalog", "leftanalog" },
    { "leftanalogquick", "leftanalogquick" },
    { "rightanalog", "rightanalog" },
    { "triggerrightanalog", "triggerrightanalog" },
    { "rightanalogGesture", "rightanalogGesture" },
    { "christAir", "christAir" },
    { "triggerleft", "triggerleft" },
    { "triggerright", "triggerright" },
    { "triggersBoth", "triggersBoth" }
};
/// Name of each controller gesture (eSk8ControllerGesture), Xenon then PS3.
sTutorialGestureInfo gTutorialControllerGestureInfo[56] = {
    { "mcnone", "mcnone" },
    { "mc360flip", "mc360flip" },
    { "mc360popshuv", "mc360popshuv" },
    { "mcdirections", "mcdirections" },
    { "mcdpadup", "mcdpadup" },
    { "mcfsnoseslide", "mcfsnoseslide" },
    { "mcheelflip", "mcheelflip" },
    { "mckickflip2", "mckickflip2" },
    { "mclbdpadleft", "mclbdpadleft" },
    { "mclbdpadright", "mclbdpadright" },
    { "mclbhold", "mclbhold" },
    { "mcmanual", "mcmanual" },
    { "mcmanualtoflip", "mcmanualtoflip" },
    { "mcnollie", "mcnollie" },
    { "mcnollie360hardflip", "mcnollie360hardflip" },
    { "mcnollie360shuv", "mcnollie360shuv" },
    { "mcnolliekickflip", "mcnolliekickflip" },
    { "mcnosemanual2", "mcnosemanual2" },
    { "mcollie", "mcollie" },
    { "mcolliehold", "mcolliehold" },
    { "mcfspopshuvit", "mcfspopshuvit" },
    { "mcpopshuvit", "mcpopshuvit" },
    { "mc360pumpinganimated", "mcps3pumpinganimated" },
    { "mcpushahold", "mcpushahold" },
    { "mcpushlight", "mcpushlight" },
    { "mcpushxhold", "mcpushxhold" },
    { "mctriggerdirections", "mctriggerdirections" },
    { "mctriggerleft", "mctriggerleft" },
    { "mctriggerright", "mctriggerright" },
    { "mctriggersb", "mctriggersb" },
    { "mc360christair", "mcps3christair" },
    { "mc360spin", "mcps3spin" },
    { "mc360tweak", "mcps3tweak" },
    { "mc360hardflip", "mc360hardflip" },
    { "mc360heelflip", "mc360heelflip" },
    { "mc360inwardheel", "mc360inwardheel" },
    { "mcfs360popshuv", "mcfs360popshuv" },
    { "mchardflip", "mchardflip" },
    { "mcinwardheel", "mcinwardheel" },
    { "mcvarialheelflip", "mcvarialheelflip" },
    { "mcvarialkickflip", "mcvarialkickflip" },
    { "mcnolliefspopshuvit", "mcnolliefspopshuvit" },
    { "mcnollie360flip", "mcnollie360flip" },
    { "mcnollie360heelflip", "mcnollie360heelflip" },
    { "mcnollie360popshuv", "mcnollie360popshuv" },
    { "mcnolliefs360popshuv", "mcnolliefs360popshuv" },
    { "mcnolliehardflip", "mcnolliehardflip" },
    { "mcnollieheel", "mcnollieheel" },
    { "mcnollieinwardheel", "mcnollieinwardheel" },
    { "mcnolliepopshuvit", "mcnolliepopshuvit" },
    { "mcnollievarialheelflip", "mcnollievarialheelflip" },
    { "mcnollievarialkickflip", "mcnollievarialkickflip" },
    { "mcnollie360inwardheel", "mcnollie360inwardheel" },
    { "xbox_l_triggerlarge", "ps3_l_triggerlarger" },
    { "xbox_r_triggerlarge", "ps3_r_triggerlarger" },
    { "xbox_both_triggerslarge", "ps3_both_triggerslarger" }
};

#line 33
// 0x83897530
TutorialMissionBackEnd::TutorialMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Tutorial)
{
    mControllerSequence = eSk8ControllerSequence_None;
    mControllerGesture = eSk8ControllerGesture_None;
    mObjectiveCount = 0;
}

// 0x83897598
TutorialMissionBackEnd::~TutorialMissionBackEnd()
{
}

// 0x838975D0
void TutorialMissionBackEnd::Init()
{
}

// 0x838975D8
void TutorialMissionBackEnd::Purge()
{
}

// 0x838975E0
void TutorialMissionBackEnd::Reset()
{
    mControllerSequence = eSk8ControllerSequence_None;
    mControllerGesture = eSk8ControllerGesture_None;
    mObjectiveCount = 0;
    GetObjective(0).SetObjectiveCurrentValue(0);

    ResetSignUpOptions();

    if (kbEnableDownloadableDEMO)
    {
        AddSignUpOption(eSk8BESignUpMissionOptions_Accept);
    }
    else
    {
        // The lesson can be skipped until the basic tutorials are done; then it can be declined.

        if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsBasicTutorialsCompleted())
        {
            AddSignUpOption(eSk8BESignUpMissionOptions_Accept);
            AddSignUpOption(eSk8BESignUpMissionOptions_Decline);
        }
        else
        {
            AddSignUpOption(eSk8BESignUpMissionOptions_Accept);
            AddSignUpOption(eSk8BESignUpMissionOptions_SkipLesson);
        }
    }


    ResetMissionOptions();
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
}

// 0x838976D8
void TutorialMissionBackEnd::Restart()
{
    GrabDataFromDatabase();
}
/// The Xenon button text of the current controller sequence.
// 0x83897710
const char *TutorialMissionBackEnd::GetControllerSequenceString()
{
    XCORE_ASSERT(mControllerSequence<eSk8ControllerSequence_Max);

    return gTutorialControllerInfo[mControllerSequence].mpXenon;



}
/// The Xenon text of the current controller gesture.
// 0x83897778
const char *TutorialMissionBackEnd::GetControllerGestureString()
{
    XCORE_ASSERT(mControllerGesture<eSk8ControllerGesture_Max);

    return gTutorialControllerGestureInfo[mControllerGesture].mpXenon;



}

// 0x838977E0
void TutorialMissionBackEnd::SetControllerSequence(eSk8ControllerSequence controllersequence)
{
    mControllerSequence = controllersequence;
}

// 0x838977F8
void TutorialMissionBackEnd::SetControllerGesture(eSk8ControllerGesture controllergesture)
{
    mControllerGesture = controllergesture;
}

// 0x83897810
void TutorialMissionBackEnd::GrabDataFromDatabase()
{

}

// 0x83897818
const char *TutorialMissionBackEnd::GetDescription()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();


    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    if (pActivity)
        return pActivity->Description();
    else
        return "#Bad Description";
}

// 0x838978A0
const char *TutorialMissionBackEnd::GetFailedDescription()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();


    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    if (pActivity)
        return pActivity->TutorialFailText();
    else
        return "#Fail";
}
/// The win text of the tutorial; the demo's Nollie pro tutorial has its own text.
// 0x83897928
const char *TutorialMissionBackEnd::GetSuccessDescription()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();


    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    unsigned __int64 challengeKey = Attrib::StringToKey("fp_u3_tutorial02");
    if (kbEnableDownloadableDEMO && challengeKey == key)
    {
        return "ID_DEMO_PRO_TUTORIAL_NOLLIE_COMPLETEDESC";
    }
    else
    {
        if (pActivity)
            return pActivity->TutorialWinText();
        else
            return "#Fail";
    }
}
/// Sets the Nollie objective's text and distance in the player's units (feet are three times the metres).
// 0x838979F8
void TutorialMissionBackEnd::SetProTutorialNollieObjective1(int idx, int distance)
{
    ProfileBackEnd *pProfileBE = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));

    if (pProfileBE->GetUnits() == eUnitsType_Metric)
    {
        MissionBackEndManager::GetTutorialMission()->SetObjectiveHALString(idx - 1, "ID_PRO_TUTORIAL_NOLLIE_OBJ1", distance, true);
    }
    else
    {
        MissionBackEndManager::GetTutorialMission()->SetObjectiveHALString(idx - 1, "ID_PRO_TUTORIAL_NOLLIE_OBJ1_FEET", distance * 3, true);
    }
}
/// A pro tutorial is one with global living world entities (the pro).
// 0x83897A98
bool TutorialMissionBackEnd::IsProTutorial()
{
    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();


    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    if (pActivity)
    {
        if (pActivity->Num_GlobalLivingWorldEntity() != 0)
            return true;
    }


    return false;
}
/// The Danny Way pro tutorial (fp_u3_tutorial03).
// 0x83897B20
bool TutorialMissionBackEnd::IsDannyWayProTutorial()
{
    if (IsProTutorial() == true)
    {
        unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();
        ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
        XCORE_ASSERT(pActivity);


        if (rw::core::stdc::StringCompare(pActivity->Name(), "fp_u3_tutorial03") == 0)
        {
            return true;
        }
    }


    return false;
}

} // namespace BE
} // namespace Sk8
