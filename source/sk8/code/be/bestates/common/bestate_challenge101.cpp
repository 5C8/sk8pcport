// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BackEndState_Challenge101: the progression notification screens (new trick, spot, challenge, sponsor ...).
#include "bestate_challenge101.h"

#include "audio/audiosystem.h"
#include "be/be_tricks.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/skateshop/bestate_shopsponsers.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsghudcontinue.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"

namespace Sk8 {

/// Camera man speech event ids of the notifications that have one.
enum
{
    kChallenge101Speech_NewPersonalBest = 2300,
    kChallenge101Speech_NewSpot = 2301,
    kChallenge101Speech_NewTrick = 2302,
    kChallenge101Speech_NewChallenge = 5142,
    kChallenge101Speech_FilmMenu = 5201,
    kChallenge101Speech_GameComplete = 5202,
    kChallenge101Speech_SecurityGuards = 5203
};

/// Progression action type these notifications report as done (bestate_unlockcoverage sends 2 too).
enum { kChallenge101ProgressActionType = 2 };

/// Plays the notification's camera man speech, hides the mini map (remembering whether it was up),
/// resets the action overlay and opens the notification screen.
// 0x8389F408
void BackEndState_Challenge101::OnEnter()
{
    mChallenge101State = static_cast<eChallenge101>(mpBEStateInfo->mSubState);
    mActionDone = false;

    int eventid = 0;
    switch (mChallenge101State)
    {
    case eChallenge101_NewPersonalBest: eventid = kChallenge101Speech_NewPersonalBest; break;
    case eChallenge101_NewTrick: eventid = kChallenge101Speech_NewTrick; break;
    case eChallenge101_NewSpot: eventid = kChallenge101Speech_NewSpot; break;
    case eChallenge101_NewChallenge: eventid = kChallenge101Speech_NewChallenge; break;
    case eChallenge101_FilmMenu: eventid = kChallenge101Speech_FilmMenu; break;
    case eChallenge101_SecurityGuards: eventid = kChallenge101Speech_SecurityGuards; break;
    case eChallenge101_GameComplete: eventid = kChallenge101Speech_GameComplete;
    }

    if (eventid != 0)
    {
        SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(Audio::eSk8Character_CameraMan, eventid, 0);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mMiniMapShown = fe.GetHudManager().GetMiniMapStatus();   // 10/10 (HUD2): mMiniMapShown = fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).IsVisible();

    fe.GetHudManager().ShowMiniMap(false);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(false);
    int actionOverlay = fe.GetHudManager().GetActionOverlay();
    fe.SetScreenState(actionOverlay, 0);

    OpenScreen(FE::eSk8FEScreenState_Challenge101, NULL);
}

// 0x8389F630
void BackEndState_Challenge101::OnLeave()
{
    CloseScreen(false);
}

/// A new challenge or the film menu: refresh and show the mini map and let the tricks back end score.
// 0x8389F670
void BackEndState_Challenge101::OnIntroDone()
{
    if (mChallenge101State == eChallenge101_NewChallenge || mChallenge101State == eChallenge101_FilmMenu)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().UpdateMiniMapIcons();
        fe.GetHudManager().ShowMiniMap(true);   // 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
        BE::TricksBackEnd *tricksBackEnd = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
        tricksBackEnd->SetReadyToScore(true);
        mMiniMapShown = true;
    }
}

/// Tells the progression the action was taken (when it was) and shows the mini map again if it was shown on entry.
// 0x8389F718
void BackEndState_Challenge101::OnOutroDone()
{
    if (mActionDone)
    {
        cMsgProgressActionDone msgActionDone(kChallenge101ProgressActionType);
        TheSimulation::Get().GetBroadcaster().SendMsg(msgActionDone);
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetHudManager().ShowMiniMap(mMiniMapShown);   // f 0x82327024: the state OnEnter saved; 10/10 (HUD2): fe.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap).Show(true);
}

// 0x8389F7B8
void BackEndState_Challenge101::OnLoaded()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, mChallenge101State);
}

// 0x8389F7F8
bool BackEndState_Challenge101::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

/**
  \brief The notification's menu: the first item jumps to the related screen (log book, trick
         tutorial, spot bible, sponsor shop) or just closes, counting as the action taken; any other
         item closes it (a new spot also continues the HUD).
  \param menuId     Menu id (unused).
  \param index      Selected item.
  \param pItemText  Item text (unused).
*/
// 0x8389F810
void BackEndState_Challenge101::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    if (index == 0)
    {
        switch (mChallenge101State)
        {
        case eChallenge101_NewPersonalBest:
            TheBackEndStateManager::Instance().PopState();
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_LogBookFront);
            break;
        case eChallenge101_NewTrick:
        case eChallenge101_RepeatedTrick:
            TheBackEndStateManager::Instance().PopState();
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_TrickTutorial);
            break;
        case eChallenge101_NewSpot:
            {
                cMsgHUDContinue msg;
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                TheBackEndStateManager::Instance().PopState();
                TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_SpotBibleFront);
            }
            break;
        case eChallenge101_PickSponsor:
        case eChallenge101_ChangeSponsor:
            {
                TheBackEndStateManager::Instance().PopState();
                BackEndState_ShopSponsers *be_sponsors = (BackEndState_ShopSponsers *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_SkateShopSponsers);
                be_sponsors->SetFrom101(true);
                TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_SkateShopSponsers);
                mActionDone = true;
            }
            break;
        case eChallenge101_NewChallenge:
        case eChallenge101_SequenceScoring:
        case eChallenge101_FilmMenu:
        case eChallenge101_TrainStation:
        case eChallenge101_Coverage:
        case eChallenge101_ChallengePools:
        case eChallenge101_SponsorshipChallenge:
        case eChallenge101_SponsorPicked:
        case eChallenge101_XGamesOpportunity:
        case eChallenge101_SessionMarker:
        case eChallenge101_ThrasherFilm:
        case eChallenge101_ReplayingPastChallenges:
        case eChallenge101_SecurityGuards:
        case eChallenge101_1stBeatenOTS:
        case eChallenge101_ShoeSponsor:
        case eChallenge101_WheelSponsor:
        case eChallenge101_TruckSponsor:
        case eChallenge101_SecondBoardSponsor:
        case eChallenge101_DEMOComplete:
        case eChallenge101_MegaCompound:
        case eChallenge101_ProModelBoard:
        case eChallenge101_XGamesStreetSkate:
        case eChallenge101_XGamesMegaRamp:
        case eChallenge101_XGamesComplete:
        case eChallenge101_GameComplete:
        case eChallenge101_SkateProLadderOpen:
        case eChallenge101_SkateProLadderMoreAvailable:
        case eChallenge101_SkateProLadderNoMoreAvailable:
        case eChallenge101_SkateProLadderComplete:
            TheBackEndStateManager::Instance().PopState();
            mActionDone = true;
        }
    }
    else
    {
        if (mChallenge101State == eChallenge101_NewSpot)
        {
            cMsgHUDContinue msg;
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }

        StateManagerBackEnd &be = TheBackEndStateManager::Get();
        be.PopState();

        mActionDone = true;
    }
}

} // namespace Sk8
