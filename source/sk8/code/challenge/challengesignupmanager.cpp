// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeSignUpManager: the sign-up activities (challenges started from a
/// sign-up sheet in the world) and the sign-up flow: overlay, poster, intro NIS.
/// Asserts, prints and profile scopes pass __LINE__: functions and those statements sit on their
/// shipped lines (a #line directive where the shipped file had no room for the comments; laid out
/// by Rewrite\_tests\game89_layout.py).

#include "challengesignupmanager.h"

#include "activitymanagerdebugdumper.h"
#include "activityutils.h"
#include "locationmanager.h"
#include "progressionmanager.h"
#include "sk8challengesystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsghudno.h"
#include "generated/eventsys/messages/cmsghudoverlay.h"
#include "generated/eventsys/messages/cmsghudyes.h"
#include "generated/eventsys/messages/cmsgnischallengenotify.h"
#include "input/inputsk8.h"
#include "main/sk8appman.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/nismanager.h"
#include "sim/sim.h"
#include "trigger/triggervolumeutils.h"
#include "util/hashname.h"

static cVarCallbackRef __PrintProgressionOpenChallenges("Challenge_Progression", "PrintProgressionOpenChallenges", "Print Progression Open", PrintProgressionOpenChallenges, NULL);

/**
  \brief Juice callback: prints the progression's open challenges.
*/
// 0x829BF2B8
#line 35
void PrintProgressionOpenChallenges(void *ptr)
{
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().PrintOpenChallenges();
}

namespace Sk8 {
namespace Challenge {

static cVarBoolRef kShowSignUpVolumes("Challenge_ActivityManager", "kShowSignUpVolumes", "Show Signup Volumes", false, NULL);
static cVarBoolRef kShowAllSignupChallenges("Challenge_ActivityManager", "kShowAllSignupChallenges", "Show All Challenges", true, NULL);
static cVarBoolRef kShowAvailableSignUpChallenges("Challenge_ActivityManager", "kShowAvailableSignUpChallenges", "Show Available Signup Challenges", false, NULL);

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerSingleton;

/// A list of activities (the type of the sign-up activity lists and the prerequisite results).
typedef eastl::fixed_vector<ChallengeRuntime::cActivity *, 128, true> tActivityList;

enum
{
    /// SetHUDState sub-state: none (back to the plain free skate HUD).
    kHUDSubStateNone = -1,
    /// The number of pads StartSignUpChallenges reads.
    kNumSimInputs = 4,
    /// cMsgNISChallengeNotify notification ID: the NIS finished (sent by NISManager).
    kNISNotificationComplete = 1,
};

/**
  \brief Creates the manager (no sign-up challenge, idle) and starts listening to the challenge
         port's HUD overlay, poster yes/no and NIS notification messages.
  \param activityController         The activity manager, which starts the main challenge.
  \param challengeEventBroadcaster  The challenge port.
*/
// 0x829E4B80
#line 49
cChallengeSignUpManager::cChallengeSignUpManager(ActivityUtils::IActivityController &activityController, cChallengeEventBroadcaster &challengeEventBroadcaster)
    : LocationManager(NULL),
      SignUpChallenge(NULL),
      ActivityController(activityController),
      Initialized(false),
      GameLoaded(false),
      mCurrentState(Idle)
{
    HUDDPadUpHandler = challengeEventBroadcaster.AddHandler(this, &cChallengeSignUpManager::ReceiveDPadUpMessage, 0);
    HUDPosterYesHandler = challengeEventBroadcaster.AddHandler(this, &cChallengeSignUpManager::ReceivePosterYesMessage, 0);
    HUDPosterNoHandler = challengeEventBroadcaster.AddHandler(this, &cChallengeSignUpManager::ReceivePosterNoMessage, 0);
    NISChallengeNotifyHandler = challengeEventBroadcaster.AddHandler(this, &cChallengeSignUpManager::ReceiveNISMessage, 0);
}

/**
  \brief Destroys the manager (it must be deinitialized and unloaded).
*/
// 0x829CAFA0
#line 63
cChallengeSignUpManager::~cChallengeSignUpManager()
{
    XCORE_ASSERT(this->Initialized == false);
    XCORE_ASSERT(this->GameLoaded == false);
}

/**
  \brief Keeps the level's sign-up activities and sets up the sign-up oct tree over the world.
  \param signupVector  The sign-up activities of the level.
  \param worldBBox     The world's bounding box.
*/
// 0x829D7C70
#line 70
void cChallengeSignUpManager::Init(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &signupVector, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &worldBBox)
{
    XCORE_ASSERT(this->Initialized == false);
    XCORE_ASSERT(this->GameLoaded == false);
    Initialized = true;

    AllSignUpActivities.resize(signupVector.size());
    eastl::copy(signupVector.begin(), signupVector.end(), AllSignUpActivities.begin());

    SignUpOctTree.Init(worldBBox, TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge));
    Reset();
}

/**
  \brief Releases the sign-up oct tree and forgets the sign-up activities.
*/
// 0x829BF328
void cChallengeSignUpManager::DeInit()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == false);
    Initialized = false;

    SignUpOctTree.DeInit(TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge));
    AllSignUpActivities.clear();
}

/**
  \brief The game is loaded: puts the sign-up activities that pass their prerequisites in the tree.
*/
// 0x829E2BA8
#line 99
void cChallengeSignUpManager::GameLoad()
{
    XCORE_ASSERT(this->Initialized == true);
    XCORE_ASSERT(this->GameLoaded == false);
    GameLoaded = true;
    ReevaluateSignUpActivties();
}

/**
  \brief The game is unloading: resets the sign-up state.
*/
// 0x829CB130
#line 109
void cChallengeSignUpManager::GameUnload()
{
    XCORE_ASSERT(this->Initialized == true);
    if (GameLoaded == true)
    {
        GameLoaded = false;
        Reset();
    }
}

/**
  \brief Ends the sign-up flow (the HUD goes back to free skate when the overlay, poster or NIS
         was up) and empties the passed list, the tree and the collision indices.
*/
// 0x829C6438
#line 121
void cChallengeSignUpManager::Reset()
{
    GameLoaded = false;

    // The overlay, the poster and the NIS show on the HUD.
    switch (mCurrentState)
    {
    case OverlayActive:
    case PosterActive:
    case NIS:
        StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, kHUDSubStateNone);
        break;
    default:
        break;
    }

    SignUpChallenge = NULL;
    mCurrentState = Idle;
    SignUpActivitiesPassedPrereq.clear();
    SignUpOctTree.Reset();
    PreviousCollisionIndicies.clear();
}


/**
  \brief Tests the local skater against the sign-up volumes and, while a main challenge can be
         started, draws the sign-up information; then the debug dump.
*/
// 0x829E4E70
void cChallengeSignUpManager::Update()
{
    PROFILE_FUNCTION();
    if (GameLoaded == true)
    {
        PerformBBoxTests();
        if (ActivityController.CanStartMainChallenge())
            DrawSignUpInfo();

        DebugDump();
    }
}




/**
  \brief Debug display (kShowAvailableSignUpChallenges): the sign-up activities that passed their
         prerequisites, sorted by name.
*/
// 0x829E0D68
void cChallengeSignUpManager::DebugDump()
{
    if (kShowAvailableSignUpChallenges)
    {
        cActivityManagerDebugDumper dumper(150, 150, 0.9f);

        tActivityList alphabeticalSignupList(SignUpActivitiesPassedPrereq);
        eastl::quick_sort(alphabeticalSignupList.begin(), alphabeticalSignupList.end(), ActivityUtils::SortByChallengeName());

        dumper.DrawText(0, "Signup Activities: %d", alphabeticalSignupList.size());
        for (tActivityList::const_iterator iter = alphabeticalSignupList.begin(); iter != alphabeticalSignupList.end(); ++iter)
            (*iter)->DebugDump(1, dumper);
    }
}


/**
  \brief Draws the sign-up information: a capsule at the location of each sign-up activity (all of
         them or those that passed their prerequisites, kShowAllSignupChallenges) labelled with its
         debug name, the "Press Y" prompt for the current sign-up challenge, and the sign-up
         volumes (kShowSignUpVolumes).
*/
// 0x829CEF98
void cChallengeSignUpManager::DrawSignUpInfo()
{
    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlaySingleton::Get();

    const unsigned int numActivities = kShowAllSignupChallenges ? AllSignUpActivities.size() : SignUpActivitiesPassedPrereq.size();
    for (unsigned int i = 0; i < numActivities; ++i)
    {
        const ChallengeRuntime::cActivity *activity = kShowAllSignupChallenges ? AllSignUpActivities[i] : SignUpActivitiesPassedPrereq[i];
        if (activity == NULL)
            continue;

        const tLocationID &locationID = activity->Location();
        if (locationID.LocationName != NULL && LocationManager->IsValidLocation(locationID.LocationName))
        {
            const rw::math::vpu::Vector3 position = LocationManager->GetLocationPosition(locationID.LocationName);

            rw::math::vpu::Matrix44Affine mtx = rw::math::vpu::GetMatrix44Affine_Identity();
            mtx.Pos() = position;
            debugOverlay.DrawCapsule(mtx, 0.1f, 0.3f, xcore::tRGBA::kPurple, xcore::tRGBA::kPurple, 1);

            const char *debugName = activity->DebugName();
            if (debugName != NULL)
            {
                // The label floats just above the capsule.
                rw::math::vpu::Vector3 textPosition = position + rw::math::vpu::GetVector3_YAxis() * 0.1f;
                debugOverlay.DrawText3D(textPosition, 200.0f, xcore::tRGBA::kOrange, debugName);
            }
        }
    }

    if (SignUpChallenge != NULL)
    {
        const char *debugName = SignUpChallenge->DebugName();
        debugOverlay.DrawText2D(450, 240, xcore::tRGBA::kOrange, true, "Press Y to start %s", debugName != NULL ? debugName : "Challenge");
    }

    if (kShowSignUpVolumes)
    {
        xcore::tRGBA colour = xcore::tRGBA::kYellow;
        colour.Alpha() = 0.5f;

        SignUpOctTree.DebugDraw(DebugOverlaySingleton::Get(), colour);
    }
}































/**
  \brief Tests the local skater's bounding box against the sign-up oct tree: entering a sign-up
         volume makes its activity the sign-up challenge, leaving the sign-up challenge's volume
         ends the sign-up flow.
*/
// 0x829E44E0
void cChallengeSignUpManager::PerformBBoxTests()
{
    PROFILE_FUNCTION();

    SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    const Actor *localSkater = skaterManager.GetLocal();

    if (localSkater != NULL && (localSkater->GetFlags() & FLAG_Simulation) != 0)
    {
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        TriggerVolumeUtils::GenerateActorBBox(localSkater, bbox);

        cActivityOctTree::tManagedOctTreeCollisionInfo enteredData;
        cActivityOctTree::tManagedOctTreeCollisionInfo collidingData;
        cActivityOctTree::tManagedOctTreeCollisionInfo exitedData;
        SignUpOctTree.GetCollisions(bbox, PreviousCollisionIndicies, collidingData, enteredData, exitedData);

        if (!enteredData.Data.empty())
        {
            SignUpChallenge = enteredData.Data[0];
            UpdateState(TriggerFired);
        }

        // Leaving the sign-up challenge's volume: TriggerFired with no sign-up challenge ends the flow.
        if (eastl::find(exitedData.Data.begin(), exitedData.Data.end(), SignUpChallenge) != exitedData.Data.end())
        {
            SignUpChallenge = NULL;
            UpdateState(TriggerFired);
        }

        PreviousCollisionIndicies.resize(collidingData.Indices.size());
        eastl::copy(collidingData.Indices.begin(), collidingData.Indices.end(), PreviousCollisionIndicies.begin());
    }
}











/**
  \brief Reevaluates the sign-up activities' prerequisites: activities that newly fail them lose
         their indicator and leave the oct tree, newly passed ones at a streamer location enter it,
         and every passed one at a streamer location gets its sign-up indicator.
*/
// 0x829E0EF8
void cChallengeSignUpManager::ReevaluateSignUpActivties()
{
    XCORE_ASSERT(this->LocationManager != 0);

    if (GameLoaded)
    {
        tActivityList passedPrereqs;
        tActivityList newlyFailedPrereqs;
        tActivityList newlyPassedPrereqs;
        ActivityUtils::EvaluateActivitiesForPrereqs(AllSignUpActivities, SignUpActivitiesPassedPrereq, passedPrereqs, newlyPassedPrereqs, newlyFailedPrereqs, NULL);

        cVisualIndicatorManager &visualIndicatorManager = SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager();

        for (tActivityList::iterator iter = newlyFailedPrereqs.begin(); iter != newlyFailedPrereqs.end(); ++iter)
        {
            ChallengeRuntime::cActivity *activity = *iter;










            XCORE_PRINT("Challenge", "Removing SignUp Mission %s\n", activity->Name());

            visualIndicatorManager.RemoveIndicator(&activity->Location());
            SignUpOctTree.Remove(activity, &PreviousCollisionIndicies, 1, NULL);
        }

        for (tActivityList::iterator iter = newlyPassedPrereqs.begin(); iter != newlyPassedPrereqs.end(); ++iter)
        {
            ChallengeRuntime::cActivity *activity = *iter;





            XCORE_PRINT("Challenge", "Adding SignUp Mission %s\n", activity->Name());


            XCORE_ASSERT(this->SignUpOctTree.HasEntry( activity ) == false);

            // The activity's bounding box is built around its streamer location.
            const tLocationID &locationID = activity->Location();
            if (locationID.LocationName != NULL)
            {
                if (LocationManager->IsValidStreamerLocation(locationID.LocationName))
                {
                    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> globalBBox;
                    ActivityUtils::GenerateLocationActivityBBox(activity, locationID, globalBBox, *LocationManager, true);
                    SignUpOctTree.Insert(activity, globalBBox);
                }
            }
        }

        for (tActivityList::iterator iter = passedPrereqs.begin(); iter != passedPrereqs.end(); ++iter)
        {
            const ChallengeRuntime::cActivity *activity = *iter;
            const tLocationID &locationID = activity->Location();
            if (locationID.LocationName != NULL)
            {
                if (LocationManager->IsValidStreamerLocation(locationID.LocationName))
                    visualIndicatorManager.AddIndicator(&locationID, visualIndicatorManager.GetSignUpIndicator(activity));
            }
        }

        SignUpActivitiesPassedPrereq.resize(passedPrereqs.size());
        eastl::copy(passedPrereqs.begin(), passedPrereqs.end(), SignUpActivitiesPassedPrereq.begin());

        PrintOpenChallenges();
    }
}





/**
  \brief D-pad up on any active pad: the sign-up flow goes on (DUPPressed).
*/
// 0x829E4A70
void cChallengeSignUpManager::StartSignUpChallenges()
{
    bool dUpPressed = false;
    for (int i = 0; i < kNumSimInputs; ++i)
    {
        Input::InputSK8 *simInput = SK8App->GetSimInput(i);
        if (simInput->IsActive() && simInput->getAptDUpState())
        {
            dUpPressed = true;
            break;
        }
    }

    if (dUpPressed)
        UpdateState(DUPPressed);
}

/**
  \brief The sign-up state machine. Only runs while a main challenge can be started, outside
         network games.
           Idle:          TriggerFired with a sign-up challenge shows the sign-up request overlay.
           OverlayActive: TriggerFired without one hides it; DUPPressed opens the poster (pausing
                          the game and playing the sign-up sheet speech) for the general sign-up
                          flow, otherwise starts the challenge.
           PosterActive:  MissionRejected (with the challenge cheat: wins the challenge) goes back to
                          the overlay or plays the decline NIS; MissionAccepted starts the challenge;
                          TriggerFired without a sign-up challenge closes the poster.
           NIS:           NISCompleted goes back to the overlay.
  \param msg  What happened.
*/
// 0x829E3790
#line 438
void cChallengeSignUpManager::UpdateState(cChallengeSignUpManager::SignUpMsg msg)
{
    if (!ActivityController.CanStartMainChallenge() || SimulationSingleton::Get().IsNetworkGame())
        return;

    switch (mCurrentState)
    {
    case Idle:
        if (msg == TriggerFired && SignUpChallenge != NULL)
        {
            Sk8::BE::MissionBackEndManager::SetSignupMissionKey(SignUpChallenge->GetBase().GetCollection());
            StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, FE::eSk8HUDGeneralState_SignupRequest);
            mCurrentState = OverlayActive;
        }
        break;

    case OverlayActive:
        if (msg == TriggerFired)
        {
            if (SignUpChallenge == NULL)
            {
                StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, kHUDSubStateNone);
                mCurrentState = Idle;
            }
        }
        else if (msg == DUPPressed)
        {
            if (SignUpChallenge != NULL)
            {
                if (SignUpChallenge->GeneralSignupFlow())
                {
                    Sk8::BE::MissionBackEndManager::SetActiveMissionType(SignUpChallenge->ChallengeType());
                    Sk8::BE::MissionBackEndManager::SetActiveMissionKey(SignUpChallenge->GetBase().GetCollection());
                    StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, FE::eSk8HUDGeneralState_SignupPoster);
                    SimulationSingleton::Get().GetChallengeSys().GetPauseManager().PauseSimulation();

                    const tContextSpeechInfo &speech = SignUpChallenge->SignUpSheetAccessSpeech();
                    SimulationSingleton::Get().GetChallengeSys().GetAudioManager().PlaySpeech(speech.speakingCharacter, speech.speechID, speech.context);
                    mCurrentState = PosterActive;
                }
                else
                {
                    ActivityController.StartMainChallenge(SignUpChallenge->GetBase().GetCollection());
                    mCurrentState = Idle;
                }
            }
        }
        break;

    case PosterActive:
    {
        ChallengePauseManager &pauseManager = SimulationSingleton::Get().GetChallengeSys().GetPauseManager();
        if (msg == MissionRejected)
        {


















            XCORE_ASSERT(this->SignUpChallenge != 0);

            if (ActivityUtils::IsChallengeCheatEnabled())
            {
                // The cheat wins a rejected challenge.
                ProgressionManagerSingleton::Get().WinChallenge(SignUpChallenge->Name());
                ProgressionManagerSingleton::Get().CloseChallenge();
                SimulationSingleton::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
            }
            else
            {
                pauseManager.UnpauseSimulation();

                const char *declineScene = SignUpChallenge->NISIntroDeclineScene();
                if (declineScene != NULL && *declineScene != '\0')
                {
                    SimulationSingleton::Get().GetNISManager().RunBasicNIS(declineScene, TRANSITION_TYPE_NONE);
                    mCurrentState = NIS;
                    Sk8::BE::MissionBackEndManager::SetActiveMissionType(eChallengeTypes_Unknown);
                }
                else
                {
                    StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, FE::eSk8HUDGeneralState_SignupRequest);
                    mCurrentState = OverlayActive;
                    Sk8::BE::MissionBackEndManager::SetActiveMissionType(eChallengeTypes_Unknown);
                }
            }
        }
        else if (msg == MissionAccepted)
        {
            pauseManager.UnpauseSimulation();
            if (SignUpChallenge != NULL)
                ActivityController.StartMainChallenge(SignUpChallenge->GetBase().GetCollection());

            mCurrentState = Idle;
        }
        else if (msg == TriggerFired && SignUpChallenge == NULL)
        {
            pauseManager.UnpauseSimulation();
            StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, kHUDSubStateNone);
            mCurrentState = Idle;
        }
        break;
    }

    case NIS:
        if (msg == NISCompleted)
        {
            StateManagerSingleton::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, FE::eSk8HUDGeneralState_SignupRequest);
            mCurrentState = OverlayActive;
        }
        break;
    }
}








/**
  \brief D-pad up on the sign-up overlay: removes the sign-up indicators and goes on (DUPPressed).
  \param msg  The message (no data used).
*/
// 0x829E3C70
void cChallengeSignUpManager::ReceiveDPadUpMessage(const cMsgHUDOverlay &msg)
{
    cVisualIndicatorManager &visualIndicatorManager = SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager();
    visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_Signup_SBM);
    visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_Signup_Thrasher);
    visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_Signup_Tutorial);

    UpdateState(DUPPressed);
}

/**
  \brief Yes on the challenge poster.
  \param msg  The message (no data used).
*/
// 0x829E4B50
#line 588
void cChallengeSignUpManager::ReceivePosterYesMessage(const cMsgHUDYes &msg)
{
    ReceivePosterMessage(true);
}

/**
  \brief No on the challenge poster.
  \param msg  The message (no data used).
*/
// 0x829E4B60
#line 593
void cChallengeSignUpManager::ReceivePosterNoMessage(const cMsgHUDNo &msg)
{
    ReceivePosterMessage(false);
}

/**
  \brief The poster was answered.
  \param YesNo  True: the challenge was accepted (MissionAccepted), false: rejected.
*/
// 0x829E3D78
#line 598
void cChallengeSignUpManager::ReceivePosterMessage(bool YesNo)
{
    if (YesNo)
        UpdateState(MissionAccepted);
    else
        UpdateState(MissionRejected);
}

/**
  \brief A challenge NIS notification: a finished NIS ends the NIS state (NISCompleted).
  \param msg  The message, with the notification ID.
*/
// 0x829E3F00
#line 606
void cChallengeSignUpManager::ReceiveNISMessage(const cMsgNISChallengeNotify &msg)
{
    if (msg.GetNotificationID() == kNISNotificationComplete)
        UpdateState(NISCompleted);
}

/**
  \brief Prints the sign-up activities that passed their prerequisites.
*/
// 0x829B98B8
#line 614
void cChallengeSignUpManager::PrintOpenChallenges()
{
    for (unsigned int i = 0; i < SignUpActivitiesPassedPrereq.size(); ++i)
    {

        XCORE_PRINT("ChallengePrereq", "CSUM::OPEN CHALLENGE: %s \n", SignUpActivitiesPassedPrereq[i]->Name());
    }
}

} // namespace Challenge
} // namespace Sk8
