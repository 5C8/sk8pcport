// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_EndChallengeOptions: the options menu at the end of a challenge (continue, retry, photos, replay, scores).

#include "bestate_endchallengeoptions.h"

#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/map/be_spotbible.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsghudcomplete.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsghudretry.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

enum
{
    // Camera man speech lines of the end challenge options.
    kEndChallengeSpeech_RetryWonFilm = 710,
    kEndChallengeSpeech_CoverageMoment = 5200
};

namespace Sk8 {

#line 17
// 0x838A5720
void BackEndState_EndChallengeOptions::OnEnter()
{
    // The menu's options come from the mission that just ended.
    mCurrentActiveMission = BE::MissionBackEndManager::GetActiveMission();
    XCORE_ASSERT(mCurrentActiveMission);

    OpenScreen(FE::eSk8FEScreenState_EndChallengeOptions, NULL);
}

// 0x838A5798
void BackEndState_EndChallengeOptions::OnLeave()
{
    mCurrentActiveMission = NULL;
    CloseScreen(false);
}

// 0x838A57E0
bool BackEndState_EndChallengeOptions::ReceiveInput(int screenid, int keycode, int controller)
{
    return false;
}

// 0x838A57F8
void BackEndState_EndChallengeOptions::OnPopupSelect(int popupId, int result, void *pObject)
{
    // Retry confirmed (result 1).
    if (result == 1)
    {
        cMsgHUDRetry msg;
        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();

        BE::MissionBackEndManager::GetActiveMission()->Restart();

        if (BE::MissionBackEndManager::GetActiveMission()->GetMissionType() == Challenge::eChallengeTypes_Film)
        {
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().StopSpeechByChannel(Audio::eSpeechChannel_CameraMan);
        }

    }
}
/// Applies the end mission option at \p index of the active mission's option list.
// 0x838A58A8
void BackEndState_EndChallengeOptions::OnMenuSelect(int menuId, int index, const char *pItemText)
{


    XCORE_ASSERT(mCurrentActiveMission);

    BE::eSk8BEEndMissionOptions missionOption = mCurrentActiveMission->GetEndMissionOption(index);

    switch (missionOption)
    {
        case BE::eSk8BEEndMissionOptions_Continue:
        case BE::eSk8BEEndMissionOptions_Quit:
        {

            cMsgHUDContinue msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            // Back to free skating.
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetHUDState(FE::eSk8HUDState_FreeSkate, -1);

        }
            break;

        case BE::eSk8BEEndMissionOptions_Retry:
            // A mission whose only option is retry restarts straight away; otherwise ask first
            // (OnPopupSelect).

            if (mCurrentActiveMission->GetNumEndMissionOptions() == 1)
            {
                cMsgHUDRetry msg;
                SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
                BE::MissionBackEndManager::GetActiveMission()->Restart();
            }
            else
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

                fe.OpenPopup(FE::eSk8FEPopup_RetryMissionConfirmation, BackEndState_EndChallengeOptions::OnPopupSelect, NULL);

                // The camera man comments on retrying a film challenge that was won.


                if (mCurrentActiveMission->GetMissionType() == Challenge::eChallengeTypes_Film && mCurrentActiveMission->GetWinState())
                {
                    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(Audio::eSk8Character_CameraMan, kEndChallengeSpeech_RetryWonFilm, 0);
                }
            }


            break;

        case BE::eSk8BEEndMissionOptions_ViewPhotos:
        case BE::eSk8BEEndMissionOptions_ViewDemoPhotos:
        {

            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            sBEStateInfo beinfo; // constructed but never used (the binary keeps the constructor call)
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
            be.SetHUDState(FE::eSk8HUDState_MissionPhotoChallenge, 7);


            if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCoverageMoment(BE::MissionBackEndManager::GetActiveMissionKey()))
            {
                SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(Audio::eSk8Character_CameraMan, kEndChallengeSpeech_CoverageMoment, 0);
            }
        }


            break;

        case BE::eSk8BEEndMissionOptions_ViewReplay:
        {

            BackEndState_Replay *replay = static_cast<BackEndState_Replay *>(SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
            replay->SetReplayBar(BackEndState_Replay::eReplayType_REPLAY_BUFFER);

            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Replay);

            break;
        }

            // eSk8BEEndMissionOptions_SaveReplay has no case: it does nothing here.


            break;

        case BE::eSk8BEEndMissionOptions_OnlineScores:
        {

            cMsgHUDComplete msgComplete;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetBroadcaster().SendMsg(msgComplete);

            // Refresh the spot bible, then open the online leaderboard of the challenge.
            BE::SpotBibleBackend *pSbbe = static_cast<BE::SpotBibleBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_SPOTBIBLE));
            pSbbe->MyInit();


            unsigned __int64 key = BE::MissionBackEndManager::GetActiveMissionKey();
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_FE_OpenOTSLeaderboard *ots = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FE_OpenOTSLeaderboard(key);

            manager.SendMessage(ots);
        }
            break;
    }




}

} // namespace Sk8
