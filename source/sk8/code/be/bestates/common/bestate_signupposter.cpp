// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SignUpPoster: the sign up poster of a challenge (accept, decline, skip or watch the lesson).

#include "bestate_signupposter.h"

#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_tutorialmission.h"
#include "challenge/sk8challengesystem.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsghudno.h"
#include "generated/eventsys/messages/cmsghudoverlay.h"
#include "generated/eventsys/messages/cmsghudyes.h"

namespace Sk8 {

#line 14
// 0x838A07B8
void BackEndState_SignUpPoster::OnEnter()
{
    mSignUpSelection = BE::eSk8BESignUpMissionOptions_Max;
    // Nothing chosen yet. A tutorial lesson that is running starts again from the beginning.
    if (BE::MissionBackEndManager::GetTutorialMission() == BE::MissionBackEndManager::GetActiveMission())
    {
        BE::MissionBackEndManager::GetTutorialMission()->Reset();
    }

    OpenScreen(FE::eSk8FEScreenState_SignUp_Poster, NULL);
}

// 0x838A0828
void BackEndState_SignUpPoster::OnLeave()
{
    CloseScreen(false);
}
// 0x838A0868
void BackEndState_SignUpPoster::OnOutroDone()
{
    switch (mSignUpSelection)
    {
    case BE::eSk8BESignUpMissionOptions_Accept:
        {
            cMsgHUDYes msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().StopSpeechByChannel(Audio::eSpeechChannel_Announcer);

        }
        break;

    case BE::eSk8BESignUpMissionOptions_Decline:
        {
            cMsgHUDNo msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);

            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().StopSpeechByChannel(Audio::eSpeechChannel_Announcer);

        }
        break;

    case BE::eSk8BESignUpMissionOptions_TutorialWatch:
        {
            cMsgHUDOverlay msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
        break;

    case BE::eSk8BESignUpMissionOptions_SkipLesson:
        {
            cMsgHUDContinue msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
        break;

    case BE::eSk8BESignUpMissionOptions_ExitTutorial:
        {
            cMsgAbandonChallenge msg(false);
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }
        break;

    default:
        break;
    }
}



// 0x838A09F8
void BackEndState_SignUpPoster::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    mSignUpSelection = BE::MissionBackEndManager::GetActiveMission()->GetSignUpOption(index);
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
}

} // namespace Sk8
