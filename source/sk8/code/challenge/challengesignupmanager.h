// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge sign-up: offers the challenges a skater can start where he stands (overlay, poster, NIS).

#ifndef CHALLENGE_CHALLENGESIGNUPMANAGER_H
#define CHALLENGE_CHALLENGESIGNUPMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "activityocttree.h"
#include "EASTL/fixed_vector.h"
#include "eventsys/runtime/hermes.h"
#include "xcore/impl/assert.h"
#include "generated/eventsys/messages/cmsghudno.h"
#include "generated/eventsys/messages/cmsghudyes.h"
#include "generated/eventsys/messages/cmsgnischallengenotify.h"
#line 18
class cMsgHUDNo;
class cMsgHUDOverlay;
class cMsgHUDYes;
class cMsgLocationAdded;
class cMsgNISChallengeNotify;

namespace Sk8 {
class cLocationManager;

namespace Challenge {

class cChallengeEventBroadcaster;

namespace ActivityUtils {

class IActivityController;

} // namespace ActivityUtils

/// Watches the sign-up activities (their bounds in an oct tree) against the skater's position and runs the
/// sign-up flow: the D-pad overlay, the challenge poster (yes/no) and the intro NIS.
class cChallengeSignUpManager
{
public:
    cChallengeSignUpManager(ActivityUtils::IActivityController &activityController, cChallengeEventBroadcaster &challengeEventBroadcaster);
    virtual ~cChallengeSignUpManager();
    void AttachLocationManager(Sk8::cLocationManager &locationManager) { XCORE_ASSERT(this->LocationManager == 0); LocationManager = &locationManager; }   // 0x829B1680
    void ClearLocationManager() { LocationManager = NULL; }    // 0x829B16F8

    /// Sign-up flow states.
    enum SignUpState
    {
        Disabled = 0,
        Idle = 1,
        OverlayActive = 2,
        PosterActive = 3,
        NIS = 4,
    };

    /// Inputs of the sign-up state machine (UpdateState).
    enum SignUpMsg
    {
        Default = 0,
        TriggerFired = 1,
        DUPPressed = 2,
        MissionRejected = 3,
        MissionAccepted = 4,
        NISCompleted = 5,
    };

    void Init(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &signupVector, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &worldBBox);

    void DeInit();

    void GameLoad();

    void GameUnload();

private:
    void DebugDump();

public:
    void Update();

    void PerformBBoxTests();

    void PrintOpenChallenges();

private:
    void Reset();

    void UpdateState(cChallengeSignUpManager::SignUpMsg msg);

public:
    void ReceiveDPadUpMessage(const cMsgHUDOverlay &msg);

    void ReceivePosterYesMessage(const cMsgHUDYes &msg);

    void ReceivePosterNoMessage(const cMsgHUDNo &msg);

    void ReceivePosterMessage(bool YesNo);

    void ReceiveNISMessage(const cMsgNISChallengeNotify &msg);

    void ReceiveLocationAddedMessage(const cMsgLocationAdded &msg);

    void ReevaluateSignUpActivties();


    /**
      \brief Forgets which sign-up activities the skater was inside (the previous collision indices), so the
             next bounding box test reports them again.
    */
    void ResetSignUpActivties() { PreviousCollisionIndicies.clear(); }     // 0x829BEAD0

private:
    void UpdatePendingBBoxCreation();

    void StartSignUpChallenges();

    void DrawSignUpInfo();

    Sk8::cLocationManager *LocationManager;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> AllSignUpActivities;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> SignUpActivitiesPassedPrereq;
    cActivityOctTree SignUpOctTree;
    eastl::fixed_vector<unsigned int,256,1,eastl::allocator> PreviousCollisionIndicies;
    ChallengeRuntime::cActivity *SignUpChallenge;
    ActivityUtils::IActivityController &ActivityController;
    Hermes::SmartHandle HUDDPadUpHandler;
    Hermes::SmartHandle HUDPosterYesHandler;
    Hermes::SmartHandle HUDPosterNoHandler;
    Hermes::SmartHandle NISChallengeNotifyHandler;
    bool Initialized;
    bool GameLoaded;
    cChallengeSignUpManager::SignUpState mCurrentState;
};

} // namespace Challenge
} // namespace Sk8

void PrintProgressionOpenChallenges(void *ptr);

#endif // CHALLENGE_CHALLENGESIGNUPMANAGER_H
