// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::NISManager: starts and controls non-interactive sequences (NIS) through the presentation's
/// messages and ends them when the NIS manager reports completion.

#include "nismanager.h"

#include "transitionmanager.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgnischallengenotify.h"
#include "generated/eventsys/messages/cmsgniscomplete.h"
#include "generated/eventsys/messages/cmsgnisenterbasic.h"
#include "generated/eventsys/messages/cmsgnisenterreplay.h"
#include "generated/eventsys/messages/cmsgnisfego.h"
#include "generated/eventsys/messages/cmsgnisfepreloaded.h"
#include "generated/eventsys/messages/cmsgniskill.h"
#include "generated/eventsys/messages/cmsgnismgrcomplete.h"
#include "generated/eventsys/messages/cmsgnismgricemode.h"
#include "generated/eventsys/messages/cmsgnisphotoselect.h"
#include "generated/eventsys/messages/cmsgnissetup.h"
#include "generated/eventsys/messages/cmsgnisskip.h"
#include "generated/eventsys/messages/cmsgnistimeselect.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "main/pauseman.h"
#include "net/NetUtil.h"
#include "presentation/presentation.h"

namespace Sk8 {

/// The scene type of the NIS messages (always 0 here). cMsgNISChallengeNotify's ID for "the NIS finished".
enum { kNISSceneTypeDefault = 0, kNISNotificationComplete = 1 };

/// The front end manager singleton.
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > FrontEndManagerSingleton;

/**
  \brief Creates the manager, not in a sequence.
*/
// 0x82FC49A8
#line 36
NISManager::NISManager()
    : mIsInNIS(false), mExitNISTransition(TRANSITION_TYPE_NONE), mIsInICE(false), mAddedReplayPauseState(false)
{

}

/**
  \brief Destroys the manager (its handler registrations go with the handles).
*/
// 0x82FC49D0
#line 42
NISManager::~NISManager()
{

}

/**
  \brief Registers the handlers of the NIS manager's completion and ICE mode messages.
*/
// 0x82FCED78
#line 47
void NISManager::Init()
{
    mHandleNISMgrComplete = TheSimulation::Get().GetBroadcaster().AddHandler(this, &NISManager::ReceiveNISMgrCompleteMsg, 0);
    mHandleNISMgrICEMode = TheSimulation::Get().GetBroadcaster().AddHandler(this, &NISManager::ReceiveNISMgrICEModeMsg, 0);
}

// 0x82FC2EC0
#line 53
void NISManager::Purge()
{
}

// 0x82FC2EC8
#line 58
void NISManager::Reset()
{
}

// 0x82FC2ED0
#line 63
void NISManager::Update()
{
}

// 0x82FC2ED8
#line 67
bool NISManager::IsInNIS() const
{
    return mIsInNIS;
}

// 0x82FC2EE8
#line 72
bool NISManager::IsInICE() const
{
    return mIsInICE;
}

/**
  \brief Plays a scene: pauses the sim and asks the presentation to enter the NIS.
  \param sceneName                 The scene.
  \param completionTransitionType  The transition to run when the sequence ends.
*/
// 0x82FC97C0
#line 77
void NISManager::RunBasicNIS(const char *sceneName, eTransitionType completionTransitionType)
{
    mExitNISTransition = completionTransitionType;
    mIsInNIS = true;
    PauseSim();

    mAddedReplayPauseState = false;

    cMsgNISEnterBasic msg(kNISSceneTypeDefault, sceneName);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

/**
  \brief Plays a scene over a stretch of the replay: pauses the sim and the replay and asks the
         presentation to enter the NIS.
  \param sceneName                 The scene.
  \param startFrameNumber          First replay frame.
  \param endFrameNumber            Last replay frame.
  \param completionTransitionType  The transition to run when the sequence ends.
*/
// 0x82FC98B8
#line 92
void NISManager::RunReplayNIS(const char *sceneName, unsigned int startFrameNumber, unsigned int endFrameNumber, eTransitionType completionTransitionType)
{
    mExitNISTransition = completionTransitionType;
    mIsInNIS = true;
    PauseSim();

    ThePauseMan::Get().Push(kPAUSE_STATE_REPLAY);
    XCORE_ASSERT(mAddedReplayPauseState == false);
    mAddedReplayPauseState = true;

    cMsgNISEnterReplay msg(kNISSceneTypeDefault, sceneName, startFrameNumber, endFrameNumber);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

/**
  \brief Skips the playing sequence.
*/
// 0x82FC9A30
#line 106
void NISManager::SkipNIS()
{
    if (mIsInNIS)
    {
        cMsgNISSkip msg;
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Stops the playing sequence.
*/
// 0x82FC9AE0
#line 115
void NISManager::KillNIS()
{
    if (mIsInNIS)
    {
        cMsgNISKill msg;
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Tells the sequence (or ICE) that the front end is ready to go on.
*/
// 0x82FC9B90
#line 124
void NISManager::FEGo()
{
    if (mIsInNIS || mIsInICE)
    {
        cMsgNISFEGo msg;
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Tells the sequence (or ICE) that the front end has preloaded.
*/
// 0x82FC9C50
#line 133
void NISManager::FEPreloaded()
{
    if (mIsInNIS || mIsInICE)
    {
        cMsgNISFEPreloaded msg;
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Selects a photo in the playing sequence.
  \param photoIndex  The photo.
*/
// 0x82FC9D10
#line 142
void NISManager::PhotoSelect(int photoIndex)
{
    if (mIsInNIS)
    {
        cMsgNISPhotoSelect msg(photoIndex);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Moves the playing sequence to a time.
  \param seconds  The time.
*/
// 0x82FC9DD0
#line 151
void NISManager::TimeSelect(float seconds)
{
    if (mIsInNIS)
    {
        cMsgNISTimeSelect msg(seconds);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Asks the presentation to set up a scene's camera information.
  \param sceneName  The scene.
*/
// 0x82FC9E88
#line 160
void NISManager::CameraInfoRequest(const char *sceneName)
{
    cMsgNISSetup msg(kNISSceneTypeDefault, sceneName);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}

/**
  \brief Ends the sequence: the front end pops it, the challenges and progression hear of it, the
         replay pause (if any) is lifted, the exit transition runs and the sim resumes.
  \param msg  The completion message.
*/
// 0x82FCE478
#line 166
void NISManager::ReceiveNISMgrCompleteMsg(const cMsgNISMgrComplete &msg)
{
    mIsInNIS = false;
    FrontEndManagerSingleton::Instance().PopNIS();
    cMsgNISChallengeNotify msgNotify(kNISNotificationComplete);

    // The challenges hear that the sequence is over, then the progression that its action is
    // done.


    TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgNotify);
    cMsgNISComplete msgComplete;
    TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgComplete);
    cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_ROP);
    TheSimulation::Get().GetBroadcaster().SendMsg(msgActionDone);

    if (mAddedReplayPauseState)
    {
        ThePauseMan::Get().Pull(kPAUSE_STATE_REPLAY);
        mAddedReplayPauseState = false;
    }

    TheSimulation::Get().GetTransitionManager().EndTransition();
    TheSimulation::Get().GetTransitionManager().BeginTransition(mExitNISTransition, TRANSITION_END_PARAM_ACTIVATEONLY);

    ResumeSim();
}

/**
  \brief Enters or leaves ICE mode: the sim and the replay stay paused while in it.
  \param msg  The ICE mode message (its state: entering).
*/
// 0x82FC9F38
#line 194
void NISManager::ReceiveNISMgrICEModeMsg(const cMsgNISMgrICEMode &msg)
{
    if (msg.GetState())
    {
        mIsInICE = true;
        PauseSim();
        ThePauseMan::Get().Push(kPAUSE_STATE_REPLAY);
    }
    else
    {
        ThePauseMan::Get().Pull(kPAUSE_STATE_REPLAY);
        ResumeSim();
        mIsInICE = false;
    }
}

/**
  \brief Pauses the sim for a sequence (and the network game).
*/
// 0x82FC7138
#line 210
void NISManager::PauseSim()
{
    ThePauseMan::Get().Push(kPAUSE_STATE_NIS);
    Net::PauseGame();
}

/**
  \brief Resumes the sim after a sequence (and the network game).
*/
// 0x82FC71B0
#line 216
void NISManager::ResumeSim()
{
    ThePauseMan::Get().Pull(kPAUSE_STATE_NIS);
    Net::ResumeGame();
}

} // namespace Sk8
