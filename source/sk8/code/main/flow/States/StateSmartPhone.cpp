// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateSmartPhone: the flow state behind the in-game smartphone (sidekick) menu: music, media (local photos and
/// footage, render/photo to web, memory card operations) and the online pages (home page news, quick/custom match
/// setup, community media, leaderboards, Skate TV, profiles, incoming calls). Each page is a state function that
/// loads its sidekick screen, reacts to the selection, back and option flags the FE messages set, and hands the
/// online work to the other online flow states as sub states.
#include "statesmartphone.h"
#include "statecac.h"
#include "statemessenger.h"
#include "StateOnlineAdidas.h"
#include "StateOnlineDownload.h"
#include "StateOnlineGame.h"
#include "stateonlineleaderboard.h"
#include "StateOnlineMovie.h"
#include "StateOnlinePlayNow.h"
#include "stateonlineprofile.h"
#include "StateOnlineSignIn.h"
#include "StateOnlineSkateTV.h"
#include "StateOnlineUpload.h"
#include "stateplayhistory.h"
#include "stateviewtos.h"
#include "memcard/statememcard.hpp"
#include "statemaingame.h"
#include "be/be_game.h"
#include "be/be_fe.h"
#include "be/be_players.h"
#include "be/be_replay.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/online/bestate_tos.h"
#include "be/bestates/options/bestate_optionsbase.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/bestates/sidekick/bestate_sidekickvideo.h"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "fesl/attributemap.h"
#include "fesl/error.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "main/flow/FlowFactory.h"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/netranking.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include "rw/core/filesys/directory.h"
#include "sim/sim.h"
#include "util/menu/enumtagparser.h"
#include <string.h>

namespace Sk8 {
namespace Flow {

#line 52
static StateRegObject sRegStateSmartPhone(STATE_SmartPhone, CreateHelper<StateSmartPhone>);

typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;

const int StateSmartPhone::NUM_MEDIA_TO_GET = 21;       ///< Slots of the online photo and replay slot lists.
const int StateSmartPhone::MAX_ONLINE_SLOT_SIZE = 6;    ///< Media a player may have shared online, per kind.

enum
{
    kNumReelMedia = 5   ///< Media of each browse selection reel (top rated, most downloaded, newest).
};

/// PC: the Online page's item as the Xbox 360 page numbers it. With the PS3 screens (platform 1, which the PlayStation
/// button art selects, fe/pc_prompts.cpp) the page lists Play Now, Custom Match, Online Name and Homepage: no ranked
/// quick match, and Play Now is the unranked one.
static int OnlineHomeOption(int selectedIndex)
{
    if (TheFrontEndManager::Get().GetPlatform() != 1)
        return selectedIndex;
    return selectedIndex == 0 ? StateSmartPhone::eOHPO_UNRANKED_QUICK_MATCH : selectedIndex + 1;
}

/// Sidekick screen (Apt movie) of each eSmartphoneScreens value.
const char *StateSmartPhone::gSmartphoneScreens[27] = {
    "source/screens/sidekick/music/musicmenu.swf",
    "source/screens/sidekick/music/playlistedit.swf",
    "source/screens/sidekick/mediabrowser/mediabrowsermenu.swf",
    "source/screens/sidekick/calls/incomingcalls.swf",
    "source/screens/sidekick/online/onlinemenu.swf",
    "source/screens/sidekick/online/onlinematchtype.swf",
    "source/screens/sidekick/online/onlinechallengetype.swf",
    "source/screens/sidekick/online/onlineeventtype.swf",
    "source/screens/sidekick/online/onlinelocation.swf",
    "source/screens/sidekick/online/playhistory.swf",
    "source/screens/sidekick/online/community.swf",
    "source/screens/sidekick/mediabrowser/bc/bcmedia.swf",
    "source/screens/sidekick/online/leaderboardhome.swf",
    "source/screens/sidekick/online/onlineplayerprofile.swf",
    "source/screens/sidekick/mediabrowser/bc/bcphotos.swf",
    "source/screens/sidekick/mediabrowser/bc/bcvideos.swf",
    "source/screens/sidekick/online/skatetv.swf",
    "source/screens/sidekick/online/onlineleaderboards.swf",
    "source/screens/sidekick/online/onlineprofilephotos.swf",
    "source/screens/sidekick/online/onlineprofilevideos.swf",
    "source/screens/sidekick/online/onlineplayerstats.swf",
    "source/screens/sidekick/mediabrowser/mediabrowseronline.swf",
    "source/screens/sidekick/online/onlinegame.swf",
    "source/screens/sidekick/mediabrowser/mymediasub/mymediaphoto.swf",
    "source/screens/sidekick/mediabrowser/mymediasub/mymediafootage.swf",
    "source/screens/sidekick/mediabrowser/mymediasub/replacephotos.swf",
    "source/screens/sidekick/ownthespot/otsleaderboard.swf"
};

/**
  \brief Builds the state with NUM_MEDIA_TO_GET empty online photo and replay slots, then resets it.
  \param manager  The flow manager.
*/
// 0x82C73F78
#line 65
StateSmartPhone::StateSmartPhone(Manager *manager)
    : StateOnlineBase(manager), mCurrentScreen(eSMARTPHONE_SCREEN_Count), mIsIdle(false), mIsExitSubStateAndTransitToIdle(false)
{

    mPhotoSlots.reserve(NUM_MEDIA_TO_GET);


    for (int i = 0; i < NUM_MEDIA_TO_GET; ++i) mPhotoSlots.push_back(sSlotStatus());



    mReplaySlots.reserve(NUM_MEDIA_TO_GET);


    for (int i = 0; i < NUM_MEDIA_TO_GET; ++i) mReplaySlots.push_back(sSlotStatus());


    Reset();
}

/** \brief Clears every page flag, transaction, slot and pending message: the smartphone starts over. */
// 0x82C588D0
#line 85
void StateSmartPhone::Reset()
{
    StatePrintHelper(this).Print("Reseting flow state\n");
    mMessengerOpen = false;
    mSelectionPending = false;
    mSelectedIndex = 0;
    mGoBack = false;
    mScreenLoaded = false;
    mCloseBackpack = false;
    mSignInErrorCode = 0;
    mSignInErrorType = eSET_NoError;
    mAnnouncementsOpen = false;
    mStartPrivateGame = false;
    mNumPictures = 0;
    mIsKicked = false;
    mCurrentContentType = Net::CT_ScreenShot;



    for (int i = 0; i < eOHPNO_MAX; ++i)
    {
        mHomepageComponentReady[i] = false;
    }
    mDestructiveActionConfirmed = false;
    mSkateTVFilter = Net::SMF_Invalid;
    mTopPhotoTransactionId = 0;
    mTopReplayTransactionId = 0;
    mReelTRPhotoTransactionId = 0;
    mPopupId = -1;
    mReelTRReplayTransactionId = 0;
    mReelTDPhotoTransactionId = 0;
    mReelTDReplayTransactionId = 0;
    mReelMRPhotoTransactionId = 0;
    mReelMRReplayTransactionId = 0;
    mGetVideoThumbnailBlobTransactionId = 0;
    mViewTOS = false;
    mSwitchingSmartPhoneStates = false;
    mDoSignIn = false;
    mAllowCancelSignIn = true;
    mConnectingPopupId = -1;
    mGameInvite.Reset();








    for (unsigned int i = 0; i < mPhotoSlots.size(); ++i)

    {
        mPhotoSlots[i].isUsed = false;
    }
    for (unsigned int i = 0; i < mReplaySlots.size(); ++i)

    {
        mReplaySlots[i].isUsed = false;
    }

    mTriggerRenderToWeb = false;
    mTriggerPhotoToWeb = false;
    mRenderWebWaitVideo = false;
    mWaitForRenderToWeb = false;
    mBrowseCommunitySelectionScreen = false;
    mBrowsingCommunityMedia = false;
    mStartPhotoDownload = false;
    mShowMaxDownloadedPhotoPopup = false;
    mShowMaxDownloadedFootagePopup = false;
    mStartThumbnailDownload = false;
    mStartVideoDownload = false;
    mOpenReplay = false;
    mStartMemCardFlow = false;
    mRating = false;
    mViewProfile = false;
    mUserId = -1;
    mProfileName[0] = '\0';
    mOTSChallengeKey = -1;
    mTosRejected = false;
    mCreateAccountFailed = false;
    mGotoCACCommand = -1;
    mPreviousState = EPS_Invalid;
    mViewGamerCard = false;
    mViewMedia = false;
    mIsEnteringOnlineGame = false;
    mIsEnteringReplayGame = false;
    mViewProfileFromGuide = false;
    mFreeSkateType = eFTS_NONE;
    mErrorJoiningGame = false;
    mAutoSaveComplete = false;
    mOpenUploadedPhotos = false;
    mWaitingToOpenUploadedPhotos = false;
    mOpenMyMediaUploadedPhotos = false;
    mOpenMyMediaUploadedFootage = false;
    mOnlineDiscReadError = false;
    mFromProgression = false;
    mDoUpload = false;





    mpUploadFileMsg = NULL;
    mOptionPressed = false;
}

/** \brief Starts the smartphone over at its idle page (StateGameRootFlow, when the game is entered). */
// 0x82CAB678
#line 191
void StateSmartPhone::DoActivateSmartPhone()
{
    Reset();
    TransitionTo(&StateSmartPhone::SmartPhoneIdle);
}

/** \brief Runs the memory card flow the pending MESSAGE_Memcard_Start_Flow asked for, as a sub state. */
// 0x82CA6DE0
#line 199
void StateSmartPhone::TransitionToMemcardState()
{
    StateMemcard *memcard = GetState<StateMemcard>();
    XCORE_ASSERT(memcard);
    if (mpMemcardMsg->mEntryState == EA::Memcard::MEMCARD_LOAD_ALL_HEADERS)
    {
        mpMemcardMsg->mMemcardFile->InitFilename("*");
    }
    memcard->DoMemcardFlow(mpMemcardMsg->mEntryState, mpMemcardMsg->mMemcardFile);

    TransitionToSubState(&StateSmartPhone::MemcardState, memcard);

    mpMemcardMsg = NULL;
    mStartMemCardFlow = false;
}

/** \brief The smartphone is never entered through a message. */
// 0x82C24328
#line 218
bool StateSmartPhone::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{















    return false;
}

/**
  \brief Takes the FE and flow messages meant for the smartphone: most set a flag the current page acts on in its
         next update; online sub states (Adidas key, download, Skate TV) start right away.
  \param msg  The message.
  \return     FR_Filtered when handled, FR_Queue to keep it until the smartphone is idle, FR_NotFiltered to let
              it through (game entry messages, which only note that a game is being entered).
*/
// 0x82CAB6D8
#line 240
FilterResult StateSmartPhone::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_EnterOnline:
        {
            const StateMessage_EnterOnline *enterOnline = static_cast<const StateMessage_EnterOnline *>(msg.get());
            mDoSignIn = true;

            mAllowCancelSignIn = enterOnline->mAllowCancel; return FR_Filtered;
        }

        case MESSAGE_Adidas:
        {

            StateOnlineAdidas *adidas = GetState<StateOnlineAdidas>();
            XCORE_ASSERT(adidas);


            adidas->GetAdidasKey(static_cast<const StateMessage_AdidasOffer *>(msg.get())->mSlot);
            TransitionToSubState(&StateSmartPhone::AdidasState, adidas);

            return FR_Filtered;
        }

        case MESSAGE_Memcard_Start_Flow:

            StatePrintHelper(this).Print("MESSAGE_Memcard_Start_Flow flowType:%d\n", static_cast<const StateMessage_Memcard_Start_Flow *>(msg.get())->mEntryState);
            mStartMemCardFlow = true;
            mpMemcardMsg = static_cast<StateMessage_Memcard_Start_Flow *>(msg.get());
            return FR_Filtered;

        case MESSAGE_FE_ErrorFromGuide:
        {
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));


            switch (static_cast<const StateMessage_FE_ErrorFromGuide *>(msg.get())->mError)
            {
                case StateMessage_FE_ErrorFromGuide::GE_LOAD_PROFILE:

                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_LOAD_PROFILE_FROM_GUIDE);
                    break;
                case StateMessage_FE_ErrorFromGuide::GE_LOAD_VIDEO:


                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_LOAD_VIDEO_FROM_GUIDE);
                    break;
                case StateMessage_FE_ErrorFromGuide::GE_LOAD_SKATE_TV:


                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_LOAD_SKATE_TV_FROM_GUIDE);
                    break;
            }



            return FR_Filtered;
        }

        case MESSAGE_Memcard_Operation_Complete:
        {
            if (Net::IsInMainMenu())
            {
                // The main menu handles the memory card itself.
                return FR_NotFiltered;
            }

            // An auto save that ran while the unlock overlay showed: close the overlay.

            if (static_cast<const StateMessage_Memcard_Operation_Complete *>(msg.get())->mFlowType == EA::Memcard::MEMCARD_AUTO_SAVE)
            {
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                if (beManager.GetState() == FE::eSk8HUDState_UnlockOverlay)
                {
                    beManager.PopState();
                }
            }







            return FR_Filtered;
        }

        case MESSAGE_UploadFile:


            mDoUpload = true;
            mpUploadFileMsg = static_cast<StateMessage_UploadFile *>(msg.get());
            return FR_Filtered;

        case MESSAGE_DownloadContent:
        {
            const StateMessage_DownloadContent *downloadContent = static_cast<const StateMessage_DownloadContent *>(msg.get());

            StateOnlineDownload *download = GetState<StateOnlineDownload>();
            XCORE_ASSERT(download);
            download->DoFileDownload(downloadContent->mContentType, downloadContent->mContentSlot, downloadContent->mDownloadable);
            TransitionToSubState(&StateSmartPhone::DownloadContentState, download);


            return FR_Filtered;
        }

        case MESSAGE_FindAndWatchNextGame:
        {
            if (mIsIdle)
            {
                StatePrintHelper(this).Print("INFO:: StateSmartPhone::MESSAGE_FindAndWatchNextGame \n");

                SkateOnlineSkateTV *skateTV = GetState<SkateOnlineSkateTV>();
                XCORE_ASSERT(skateTV);
                skateTV->DoFindAndWatchGame(static_cast<const StateMessage_FindAndWatchNextGame *>(msg.get())->mFilter);
                TransitionToSubState(&StateSmartPhone::FindGameForSkateTV, skateTV);

                return FR_Filtered;
            }

            // Back to idle first; the message waits until then.
            ExitSubStateAndTransitionToIdle();
            return FR_Queue;
        }

        case MESSAGE_OpenSmartPhone:
        {

            if (mIsIdle)
            {
                const StateMessage_OpenSmartPhone *openSmartPhone = static_cast<const StateMessage_OpenSmartPhone *>(msg.get());
                mSmartPhoneState = openSmartPhone->mSmartPhoneState;
                mFromProgression = openSmartPhone->mFromProgression;
                OnOpenSmartPhone();

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->SetIsIncomingCallFromProgression(mFromProgression);

                if (openSmartPhone->mGoToOnlineMatchSetup)
                {
                    be_sk->SetGoToChallengeSelectScreen(true);

                    // Free skate has no challenge to pick: straight to the location.
                    if (static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetOnlineGameType() == BE::eONLINE_FREESKATE)
                    {
                        TransitionTo(&StateSmartPhone::LocationSelectFreeskate);
                    }
                    else
                    {

                        TransitionTo(&StateSmartPhone::ChallengeTypeSelect);
                    }
                }
                else if (openSmartPhone->mGoToMyMedia)
                {
                    be_sk->SetGoToMyMediaScreen(true);
                }
                else
                {
                    TransitionToRootScreen();
                }
                return FR_Filtered;
            }

            ExitSubStateAndTransitionToIdle();
            return FR_Queue;
        }

        case MESSAGE_ToggleMessenger:



            mMessengerOpen = true;
            return FR_Filtered;

        case MESSAGE_CloseSmartPhone:


            OnCloseSmartPhone();
            ExitSubStateAndTransitionToIdle();
            return FR_Filtered;

        case MESSAGE_OpenPopup:
        {


            FE::FrontEndManager &frontEnd = TheFrontEndManager::Get();
            mConnectingPopupId = frontEnd.OpenPopup(static_cast<const StateMessage_OpenPopup *>(msg.get())->mPopup);
            return FR_Filtered;
        }

        case MESSAGE_ClosePopup:
        {
            if (mConnectingPopupId >= 0)
            {
                FE::FrontEndManager &frontEnd = TheFrontEndManager::Get();
                frontEnd.ClosePopup(mConnectingPopupId);
                mConnectingPopupId = -1;
            }
            return FR_Filtered;
        }

        case MESSAGE_OpenUploadedPhotos:

            mOpenUploadedPhotos = true;
            return FR_Filtered;

        case MESSAGE_OpenBrowseSelection:


            mBrowseCommunitySelectionScreen = true;
            return FR_Filtered;

        case MESSAGE_OpenMediaBrowsing:
        {
            if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Media)
            {
                mBrowsingCommunityMedia = true;
            }
            return FR_Filtered;
        }

        case MESSAGE_RateCommunityMedia:
            mRating = true;
            return FR_Filtered;

        case MESSAGE_SetSmartPhoneState:
        {
            // No switching pages during party play or a progression call.

            if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_PartyPlay)
            {
                return FR_Filtered;
            }


            if (mFromProgression)
            {
                return FR_Filtered;
            }


            mSwitchingSmartPhoneStates = true;
            if (mIsIdle)
            {
                const StateMessage_SetSmartPhoneState *setState = static_cast<const StateMessage_SetSmartPhoneState *>(msg.get());
                mSwitchingSmartPhoneStates = false; mSmartPhoneState = setState->mSmartPhoneState;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                switch (setState->mKeycode)
                {
                    case FE::eAptInput_AptRShift2:
                        if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_IncomingCall && be_sk->ShouldIgnoreIncomingCalls())
                        {
                            mSmartPhoneState = BackEndState_Sidekick::eSidekick_Music;
                        }
                        be_sk->GoRight(mSmartPhoneState);
                        break;

                    case FE::eAptInput_AptLShift2:
                        if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_IncomingCall && be_sk->ShouldIgnoreIncomingCalls())
                        {
                            mSmartPhoneState = BackEndState_Sidekick::eSidekick_Media;
                        }
                        be_sk->GoLeft(mSmartPhoneState);
                        break;
                }



                TransitionToRootScreen();
                return FR_Filtered;
            }

            ExitSubStateAndTransitionToIdle();
            return FR_Queue;
        }

        case MESSAGE_SmartPhoneSelection:





            mSelectionPending = true;


            mSelectedIndex = static_cast<const StateMessage_SmartPhoneSelection *>(msg.get())->mSelectedIndex; return FR_Filtered;

        case MESSAGE_FE_GoBack:


            mGoBack = true; return FR_Filtered;

        case MESSAGE_FE_OptionPressed:
            mOptionPressed = true;
            return FR_Filtered;

        case MESSAGE_ViewTOS:

            mViewTOS = true;

            return FR_Filtered;

        case MESSAGE_FE_TOS_Response:
            mAnnouncementsOpen = false;
            return FR_Filtered;

        case MESSAGE_DestructiveActionConfirmed:















            StatePrintHelper(this).Print("Destructive Action confirmation received\n");

            mDestructiveActionConfirmed = true;

            return FR_Filtered;

        case MESSAGE_FreeSkateTypeChosen:
        {

            StatePrintHelper(this).Print("Freeskate Type chosen\n");

            mStartPrivateGame = static_cast<const StateMessage_FreeSkateTypeChosen *>(msg.get())->mIsPrivate;
            if (mStartPrivateGame)
            {
                mFreeSkateType = eFTS_PRIVATE;
            }
            else
            {
                mFreeSkateType = eFTS_PUBLIC;
            }
            return FR_Filtered;
        }

        case MESSAGE_SetupRenderToWeb:

            mTriggerRenderToWeb = true;
            return FR_Filtered;

        case MESSAGE_SetupPhotoToWeb:


            mTriggerPhotoToWeb = true;
            return FR_Filtered;

        case MESSAGE_FE_TriggerPhotoDownload:


            mStartPhotoDownload = true;
            return FR_Filtered;

        case MESSAGE_FE_OpenMaxDownloadedPhotoPopup:


            mShowMaxDownloadedPhotoPopup = true;
            return FR_Filtered;

        case MESSAGE_FE_OpenMaxDownloadedFootagePopup:


            mShowMaxDownloadedFootagePopup = true;
            return FR_Filtered;

        case MESSAGE_FE_TriggerThumbnailDownload:


            mStartThumbnailDownload = true;
            return FR_Filtered;

        case MESSAGE_FE_TriggerVideoDownload:


            mStartVideoDownload = true;
            return FR_Filtered;

        case MESSAGE_FE_OpenReplay:


            mOpenReplay = true;
            return FR_Filtered;

        case MESSAGE_FE_CloseReplay:
        {
            mOpenReplay = false;
            BackEndState_Replay *be_replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
            // Back to browsing the community media the replay was opened from.
            if (be_replay->GetReplayBar() != BackEndState_Replay::eReplayType_SAVED_ONLINE_PHOTO)
            {
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Media

                    ||

                    be_replay->GetReplayBar() == BackEndState_Replay::eReplayType_TOP_PHOTO)
                {
                    mBrowsingCommunityMedia = true;
                }
            }



            return FR_Filtered;
        }
        case MESSAGE_FE_ViewProfile:
        {
            mViewProfile = true;
            const StateMessage_FE_ViewProfile *viewProfile = static_cast<const StateMessage_FE_ViewProfile *>(msg.get());
            mUserId = viewProfile->mUserId;
            strncpy(mProfileName, viewProfile->mProfileName, sizeof(mProfileName));
            mViewMedia = false;
            return FR_Filtered;
        }

        case MESSAGE_FE_ViewProfileFromGuide:
        {
            mViewProfileFromGuide = true;
            const StateMessage_FE_ViewProfileFromGuide *viewProfile = static_cast<const StateMessage_FE_ViewProfileFromGuide *>(msg.get());
            mUserId = viewProfile->mUserId;
            strncpy(mProfileName, viewProfile->mProfileName, sizeof(mProfileName));
            mViewMedia = false;
            mGotoProfileFootage = viewProfile->mGoToFootage;
            return FR_Filtered;
        }

        case MESSAGE_FE_ConfirmGameInvite:
        {

            if (mGameInvite.mUserIndex != -1)
            {
                // An invite is already cached: replace it.
                mGameInvite = static_cast<const StateMessage_FE_ConfirmGameInvite *>(msg.get())->mGameInvite;
                Net::ClearPendingGameInvite();

                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                if (mGameInvite.mUserIndex != XenonSystemHudMonitor::GetUserIndex())
                {
                    // Another controller's user was invited.
                    onlineBackEnd->OpenGameInviteNonActiveControllerPopup(mGameInvite);
                }
            }
            else if (!TheBackEndStateManager::Instance().IsPopupActive())
            {
                mGameInvite = static_cast<const StateMessage_FE_ConfirmGameInvite *>(msg.get())->mGameInvite;
                Net::ClearPendingGameInvite();

                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));

                if (mGameInvite.mUserIndex == XenonSystemHudMonitor::GetUserIndex())
                {
                    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                    {
                        if (Net::CanUserPlayOnline(XenonSystemHudMonitor::GetUserIndex()))
                        {
                            onlineBackEnd->OpenGameInviteConfirmPopup(mGameInvite);
                        }
                        else
                        {
                            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                            be_sk->OpenUserCannotPlayOnlinePopup();
                        }
                    }
                    else
                    {
                        onlineBackEnd->OpenSigninConfirmPopup();
                    }
                }
                else
                {

                    onlineBackEnd->OpenGameInviteNonActiveControllerPopup(mGameInvite);
                }
            }
            return FR_Filtered;
        }

        case MESSAGE_FE_ClearGameInvite:



            mGameInvite.Reset(); static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ClearCachedGameInvite(); return FR_Filtered;

        case MESSAGE_ViewGamercard:


            mViewGamerCard = true;

            return FR_Filtered;

        case MESSAGE_FE_OpenOTSLeaderboard:

            mOTSChallengeKey = static_cast<const StateMessage_FE_OpenOTSLeaderboard *>(msg.get())->mChallengeKey;

            return FR_Filtered;

        case MESSAGE_FE_ConfirmTOSResponse:
        {
            if (static_cast<const StateMessage_FE_ConfirmTOSResponse *>(msg.get())->mTOSRejected)
            {
                mTosRejected = true;
            }
            return FR_Filtered;
        }

        case MESSAGE_CAC_OpenCAC:












            mGotoCACCommand = static_cast<const StateMessage_OpenCAC *>(msg.get())->mCommand;

            return FR_Filtered;

        case MESSAGE_ViewMedia:







            mViewMedia = true;
            return FR_Filtered;

        case MESSAGE_OpenMyMediaUploadedPhotos:

            mOpenMyMediaUploadedPhotos = true;
            return FR_Filtered;

        case MESSAGE_OpenMyMediaUploadedFootage:

            mOpenMyMediaUploadedFootage = true;
            return FR_Filtered;

        case MESSAGE_JoinGameByUserId:
        case MESSAGE_JoinGameInvite:
        case MESSAGE_JoinGame:
        {

            mIsEnteringOnlineGame = true;
            // In the main menu: close its overlays and make sure the menu itself is up.
            if (Net::IsInMainMenu())
            {
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                if (beManager.GetState() == FE::eSk8HUDState_MoviePlayer || beManager.GetState() == FE::eSk8HUDState_Credits || beManager.GetState() == FE::eSk8HUDState_VirtualKeyboard)
                {
                    beManager.PopState();
                }
                if (beManager.GetState() == FE::eSk8HUDState_RatingMenu)
                {
                    beManager.PopState();
                }
                if (beManager.IsStateInStack(FE::eSk8HUDState_Replay))
                {
                    beManager.PopState();
                }
                if (beManager.GetState() != FE::eSk8HUDState_MainMenu && beManager.GetState() != FE::eSk8HUDState_Sidekick
                    && beManager.GetState() != FE::eSk8HUDState_SidekickVideo)
                {
                    beManager.SetState(FE::eSk8HUDState_MainMenu, -1);
                }
            }
            break;
        }

        case MESSAGE_EnterReplay:
            mIsEnteringReplayGame = true;
            break;

        case MESSAGE_EnterMainFE_OpenSmartPhone:



            mIsEnteringOnlineGame = true;
            break;

        case MESSAGE_OnlineDiscEjected:

            mOnlineDiscReadError = true;
            return FR_Filtered;

        case MESSAGE_FE_GetNextLeaderboard: case MESSAGE_FE_GetPreviousLeaderboard: case MESSAGE_MessengerClosed:
        case MESSAGE_MoviePlay: case MESSAGE_MovieStop: case MESSAGE_MovieExit: return FR_Filtered;   // taken and dropped
    }





    return FR_NotFiltered;
}

/** \brief Never entered through a message: asserts and fails. */
// 0x82C58CA0
#line 857
void StateSmartPhone::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    // The smartphone runs as a part of the game flow (DoActivateSmartPhone), never on its own.

















    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/**
  \brief Listens to the network; asks for the friend list when already signed in to Plasma, and notes that an online
         game is being entered when the sidekick is up as the state starts.
*/
// 0x82C58D10
#line 883
void StateSmartPhone::OnEnterState()
{
    StateOnlineBase::OnEnterState();


    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
    {
        TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
    }






    if (TheBackEndStateManager::Instance().IsStateInStack(FE::eSk8HUDState_Sidekick))
    {
        mIsEnteringOnlineGame = true;
    }
}

/**
  \brief Clears the messenger lists, closes the state's popups and its presence handle, takes the backpack or the
         sidekick off the HUD stack (unless an online game or a replay is being entered) and stops listening.
*/
// 0x82C58E10
#line 906
void StateSmartPhone::OnLeaveState()
{




    StatePrintHelper(this).Print("StateSmartPhone::OnLeaveState\n");
    FE::FrontEndManager &frontEnd = TheFrontEndManager::Get();



    StatePrintHelper(this).Print("Clearing messenger lists\n");
    FE::MessengerManager &messengerManager = frontEnd.GetMessengerManager();
    messengerManager.ClearMessengerLists();
    if (mConnectingPopupId >= 0)
    {
        TheFrontEndManager::Get().ClosePopup(mConnectingPopupId);

        mConnectingPopupId = -1;
    }
    if (mPopupId >= 0)
    {
        TheFrontEndManager::Get().ClosePopup(mPopupId);

        mPopupId = -1;
    }

    StatePrintHelper(this).Print("Closing SmartPhone\n");
    mPresenceHandler = NULL;

    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    if (!mIsEnteringOnlineGame && !mIsEnteringReplayGame)
    {
        // Leaving the smartphone for the game: close what it opened.
        if (mCloseBackpack && beManager.IsStateInStack(FE::eSk8HUDState_Backpack))
        {
            beManager.PopState(FE::eSk8HUDState_Backpack);
        }


        else if (beManager.IsStateInStack(FE::eSk8HUDState_Sidekick))
        {
            if (Net::IsInMainMenu())
            {
                // The main menu replaces the sidekick.
                TheBackEndStateManager::Get().SetState(FE::eSk8HUDState_MainMenu, -1);
            }
            else
            {
                TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);   // unused; both cases below pop the sidekick
                if (TheBackEndStateManager::Instance().GetState() == FE::eSk8HUDState_Replay)
                {





                    beManager.PopState(FE::eSk8HUDState_Sidekick);
                }
                else
                {


                    beManager.PopState(FE::eSk8HUDState_Sidekick);
                }
            }
        }
    }


    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    be_sk->SetIsIncomingCallFromProgression(false);

    StateOnlineBase::OnLeaveState();
}

/**
  \brief The idle page (the smartphone closed or on a root screen): starts what the messages asked for: terms of
         service, render/photo to web, a memory card flow, sign-in, character creation, the OTS leaderboard, a
         sign-in error, a profile opened from the guide, the online menu after a failed join, an upload.
  \param event  The flow event.
*/
// 0x82CAAC50
#line 984
void StateSmartPhone::SmartPhoneIdle(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter SmartPhoneIdle\n");
            mIsIdle = true;
            mIsExitSubStateAndTransitToIdle = false;
            break;

        case Event_SubstateExit:

            OnCloseSmartPhone();
            break;

        case Event_Update:
        {
            if (mViewTOS)
            {
                mViewTOS = false;
                StateViewTOS *tos = GetState<StateViewTOS>();
                XCORE_ASSERT(tos);
                mIsExitSubStateAndTransitToIdle = true;
                tos->DoViewTOS();
                TransitionToSubState(&StateSmartPhone::SignInSubState, tos);
            }






            else if (mTriggerRenderToWeb)
            {
                mTriggerRenderToWeb = false;
                TransitionTo(&StateSmartPhone::RenderToWebSignIn);
            }
            else if (mTriggerPhotoToWeb)
            {
                mTriggerPhotoToWeb = false;
                TransitionTo(&StateSmartPhone::PhotoToWebSignIn);
            }
            else if (mStartMemCardFlow)
            {
                StateMainGameFlow *game = GetState<StateMainGameFlow>();
                XCORE_ASSERT(game);

                Manager &flowMan = SK8App->GetFlowMan();   // memory card operations wait while a game is loaded, played or replayed
                if (!flowMan.IsActive(STATE_MainGameFlow) || game->GetIsInOnlineGame() || game->GetIsInSinglePlayerGame()
                    || game->GetIsInReplay() || game->GetIsLoadingReplay())
                {
                    mStartMemCardFlow = false;



                    mPreviousState = EPS_Idle;
                    TransitionToMemcardState();
                }
            }
            else if (mDoSignIn)
            {
                mDoSignIn = false;
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    StatePrintHelper(this).Print("Already online\n");
                }
                else
                {
                    mIsExitSubStateAndTransitToIdle = true;
                    StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                    XCORE_ASSERT(signIn);
                    signIn->DoSignIn(false, mAllowCancelSignIn);


                    TransitionToSubState(&StateSmartPhone::SignInSubState, signIn);
                }
            }
            else if (mGotoCACCommand != -1)
            {
                StateCAC *state = GetState<StateCAC>();
                XCORE_ASSERT(state);
                state->DoCAC(mGotoCACCommand);


                mGotoCACCommand = -1; TransitionToSubState(&StateSmartPhone::InCAC, state);
            }
            else if (mOTSChallengeKey != (unsigned __int64)-1)
            {
                LoadScreen(eSMARTPHONE_SCREEN_OTSLeaderboard, false);
                TransitionTo(&StateSmartPhone::OTSLeaderboardSignIn);
            }
            else if (mSignInErrorCode != 0)
            {
                HandleSigninError();
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false;
                mSmartPhoneState = BackEndState_Sidekick::eSidekick_Online; OnOpenSmartPhone();
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    LoadScreen(eSMARTPHONE_SCREEN_OnlineHome, false);
                    TransitionToSubState(&StateSmartPhone::SmartPhoneIdle, profile);
                }
            }
            else if (mErrorJoiningGame)
            {
                mErrorJoiningGame = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                if (beManager.GetState() == FE::eSk8HUDState_Sidekick)
                {
                    // Back to the online menu the join was started from.

                    TransitionTo(&StateSmartPhone::SmartPhoneOnline);
                }
            }
            else if (mDoUpload)
            {

                mDoUpload = false; StateOnlineUpload *upload = GetState<StateOnlineUpload>();
                XCORE_ASSERT(upload);


                mPreviousState = EPS_Idle; upload->DoFileUpload(mpUploadFileMsg->mUploadable);
                TransitionToSubState(&StateSmartPhone::FileUploadState, upload);

                mpUploadFileMsg = NULL;
            }

            // The sidekick closed: no online game is being entered from it any more.

            if (mIsEnteringOnlineGame)
            {
                if (!TheBackEndStateManager::Instance().IsStateInStack(FE::eSk8HUDState_Sidekick))
                {
                    mIsEnteringOnlineGame = false;
                }
            }
            if (mMessengerOpen)
            {
                mMessengerOpen = false;
            }
            if (mGoBack)
            {
                mGoBack = false;
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit SmartPhoneIdle\n");
            mIsIdle = false;
            break;
    }

}

/**
  \brief Waits for the Adidas key sub state, then goes back to idle.
  \param event  The flow event.
*/
// 0x82CAB3B0
#line 1153
void StateSmartPhone::AdidasState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter AdidasState\n");
            break;

        case Event_SubstateExit:

            TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit AdidasState\n");
            break;
    }

}

/**
  \brief Shows the OTS leaderboard screen while the leaderboard sub state runs; closes the smartphone after it.
  \param event  The flow event.
*/
// 0x82C65AE8
#line 1186
void StateSmartPhone::OTSLeaderboardsSubState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter OTSLeaderboardsSubState\n");
            mOTSChallengeKey = -1;


            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

            be_sk->SetIsRoot(false);


            LoadScreen(eSMARTPHONE_SCREEN_OTSLeaderboard, false);
            break;
        }

        case Event_SubstateExit:
            OnCloseSmartPhone();
            TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit OTSLeaderboardsSubState\n");
            break;
    }

}

/**
  \brief Render to web (replay): lists the player's shared videos so the slot selector can show which slots are
         used, then waits for the upload choice; back to idle when the connection is lost.
  \param event  The flow event.
*/
// 0x82C65C60
#line 1231
void StateSmartPhone::RenderToWebWait(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter RenderToWebWait\n");

            Sk8::Net::Ptr<Sk8::Net::Transaction_ListContentBlobs> ptr = new ("ListContentBlob") Sk8::Net::Transaction_ListContentBlobs(Sk8::Net::CT_Video, -1, -1);
            TheNetwork::Get().StartTransaction(ptr, this);

            mWaitForRenderToWeb = true; mRenderWebWaitVideo = true;
            BackEndState_Replay *be_replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
            be_replay->SetLastUploadWasReplay(mRenderWebWaitVideo);

            be_replay->SetWaitingForRenderSlotSelect();
            break;
        }

        case Event_Update:
        {


            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                if (!mWaitForRenderToWeb)
                {
                    TransitionTo(&StateSmartPhone::SmartPhoneIdle);
                }
            }
            else    // signed out: close the slot selector and go back to idle
            {
                BackEndState_Replay *be_replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
                be_replay->CloseRTWSlotSelector();

                ExitSubStateAndTransitionToIdle();
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit RenderToWebWait\n");
            break;
    }

}

/**
  \brief Photo to web: lists the player's shared photos for the slot selector, then waits for the upload choice;
         back to idle when the connection is lost.
  \param event  The flow event.
*/
// 0x82C65EC0
#line 1286
void StateSmartPhone::PhotoToWebWait(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter PhotoToWebWait\n");

            Sk8::Net::Ptr<Sk8::Net::Transaction_ListContentBlobs> ptr = new ("ListContentBlob") Sk8::Net::Transaction_ListContentBlobs(Sk8::Net::CT_ScreenShot, -1, -1);
            TheNetwork::Get().StartTransaction(ptr, this);

            mWaitForRenderToWeb = true; mRenderWebWaitVideo = false;
            BackEndState_Replay *be_replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));

            be_replay->SetLastUploadWasReplay(mRenderWebWaitVideo);
            break;
        }

        case Event_Update:
        {


            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                if (!mWaitForRenderToWeb)
                {
                    TransitionTo(&StateSmartPhone::SmartPhoneIdle);
                }
            }
            else
            {
                ExitSubStateAndTransitionToIdle();
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit PhotoToWebWait\n");
            break;
    }

}

/**
  \brief Render to web: signs in first when not online, else goes straight to RenderToWebWait.
  \param event  The flow event.
*/
// 0x82C983D8
#line 1337
void StateSmartPhone::RenderToWebSignIn(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter RenderToWebSignIn\n");

            break;

        case Event_Update:





            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                XCORE_ASSERT(signIn);
                signIn->DoSignIn(false, true);

                TransitionToSubState(&StateSmartPhone::RenderToWebSignInWait, signIn);
            }
            else
            {
                TransitionTo(&StateSmartPhone::RenderToWebWait);
            }

            break;

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit RenderToWebSignIn\n");
            break;
    }

}

/**
  \brief Photo to web: signs in first when not online, else goes straight to PhotoToWebWait.
  \param event  The flow event.
*/
// 0x82C98560
#line 1382
void StateSmartPhone::PhotoToWebSignIn(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter PhotoToWebSignIn\n");

            break;

        case Event_Update:





            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                XCORE_ASSERT(signIn);
                signIn->DoSignIn(false, true);

                TransitionToSubState(&StateSmartPhone::PhotoToWebSignInWait, signIn);
            }
            else
            {
                TransitionTo(&StateSmartPhone::PhotoToWebWait);
            }

            break;

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit PhotoToWebSignIn\n");
            break;
    }

}

/**
  \brief OTS leaderboard: signs in first when not online, else opens the leaderboard of mOTSChallengeKey.
  \param event  The flow event.
*/
// 0x82CA3E60
#line 1427
void StateSmartPhone::OTSLeaderboardSignIn(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter OTSLeaderboardSignIn\n");

            break;

        case Event_Update:





            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                XCORE_ASSERT(signIn);
                signIn->DoSignIn(false, true);

                TransitionToSubState(&StateSmartPhone::OTSLeaderboardSignInWait, signIn);
            }
            else
            {
                OnOpenSmartPhone();
                StateOnlineLeaderboard *ots = GetState<StateOnlineLeaderboard>();
                XCORE_ASSERT(ots);
                ots->DoOTS(mOTSChallengeKey);
                TransitionToSubState(&StateSmartPhone::OTSLeaderboardsSubState, ots);
            }

            break;

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit OTSLeaderboardSignIn\n");
            break;
    }

}

/**
  \brief After the render-to-web sign-in: on to RenderToWebWait when signed in, else closes the slot selector and
         goes back to idle.
  \param event  The flow event.
*/
// 0x82C66110
#line 1476
void StateSmartPhone::RenderToWebSignInWait(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter RenderToWebSignInWait\n");

            break;

        case Event_SubstateExit:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TransitionTo(&StateSmartPhone::RenderToWebWait);
            }
            else
            {
                BackEndState_Replay *be_replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
                be_replay->CloseRTWSlotSelector();
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit RenderToWebSignInWait\n");
            break;
    }

}

/**
  \brief After the photo-to-web sign-in: on to PhotoToWebWait when signed in, else back to idle.
  \param event  The flow event.
*/
// 0x82C66290
#line 1518
void StateSmartPhone::PhotoToWebSignInWait(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter PhotoToWebSignInWait\n");

            break;

        case Event_SubstateExit:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TransitionTo(&StateSmartPhone::PhotoToWebWait);
            }
            else
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit PhotoToWebSignInWait\n");
            break;
    }

}

/**
  \brief After the OTS leaderboard sign-in: opens the leaderboard when signed in, else drops the request and goes
         back to idle.
  \param event  The flow event.
*/
// 0x82CA2F90
#line 1558
void StateSmartPhone::OTSLeaderboardSignInWait(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter OTSLeaderboardSignInWait\n");

            break;

        case Event_SubstateExit:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                OnOpenSmartPhone();
                StateOnlineLeaderboard *ots = GetState<StateOnlineLeaderboard>();
                XCORE_ASSERT(ots);
                ots->DoOTS(mOTSChallengeKey);
                TransitionToSubState(&StateSmartPhone::OTSLeaderboardsSubState, ots);
            }
            else
            {

                mOTSChallengeKey = -1; TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }

            break;

        case Event_RequestExit:




            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit OTSLeaderboardSignInWait\n");
            break;
    }

}

/**
  \brief Waits for the memory card flow sub state, then returns to the page it was started from (mPreviousState);
         an auto save done for an online page sets mAutoSaveComplete.
  \param event  The flow event.
*/
// 0x82CA6B70
#line 1603
void StateSmartPhone::MemcardState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter MemcardState\n");

            break;
        case Event_SubstateExit:
        {
            StatePrintHelper(this).Print("MemcardState\n");
            void (StateSmartPhone::*nextState)(EventType);
            switch (mPreviousState)
            {
                case EPS_CommunityPhoto:

                    nextState = &StateSmartPhone::CommunityPhotos;

                    break;
                case EPS_MusicHome:

                    nextState = &StateSmartPhone::MusicHome;

                    break;
                case EPS_MediaHome:

                    nextState = &StateSmartPhone::MediaHome;

                    break;

                // Online pages: the auto save they started is done.
                case EPS_OnlineMenu:




                    nextState = &StateSmartPhone::SmartPhoneOnline;
                    mAutoSaveComplete = true;
                    break;

                case EPS_PublicChallengeSelect:

                    nextState = &StateSmartPhone::EventTypeSelect;
                    mAutoSaveComplete = true;
                    break;

                case EPS_PrivateChallengeSelect:

                    nextState = &StateSmartPhone::LocationSelectUnranked;
                    mAutoSaveComplete = true;
                    break;

                case EPS_FreeSkateSelect:

                    nextState = &StateSmartPhone::LocationSelectFreeskate;
                    mAutoSaveComplete = true;
                    break;

                case EPS_SkateTV:

                    nextState = &StateSmartPhone::SkateTV;
                    mAutoSaveComplete = true;
                    break;
                SK8_ONLINE(case EPS_LobbyBrowser: nextState = &StateSmartPhone::LobbyBrowser; mAutoSaveComplete = true; break;)
                default:

                    StatePrintHelper(this).Print("ERROR: WRONG PREVIOUS STATE\n");   // falls through: back to idle
                case EPS_Idle: nextState = &StateSmartPhone::SmartPhoneIdle;
                    break;
            }
            TransitionTo(nextState);
            mPreviousState = EPS_Invalid;
            break;
        }

        case Event_Update:
            EA::Thread::ThreadSleep(1);
            if (mGoBack)
            {
                mGoBack = false;
            }

            break;

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit MemcardState\n");
            break;
    }

}

/**
  \brief Waits for the upload sub state, then returns to the media page it was started from, or to idle; a
         sign-in error during the upload is shown.
  \param event  The flow event.
*/
// 0x82CAAAF0
#line 1746
void StateSmartPhone::FileUploadState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter FileUploadState\n");

            break;

        case Event_SubstateExit:
            if (mPreviousState == EPS_MediaHome)
            {
                TransitionTo(&StateSmartPhone::MediaHome);
            }
            else
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (mSignInErrorCode != 0)
            {
                HandleSigninError();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit FileUploadState\n");
            break;
    }

}

/**
  \brief Waits for the download sub state, then goes back to idle.
  \param event  The flow event.
*/
// 0x82CAB4A0
#line 1790
void StateSmartPhone::DownloadContentState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
            // "Conetent": the binary's spelling.
            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter DownloadConetentState\n");
            break;

        case Event_SubstateExit:

            TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit DownloadConetentState\n");
            break;
    }

}

/**
  \brief Shows the creating-session or matching-skaters popup while the play-now sub state finds a game; back to
         the root screen after it.
  \param event  The flow event.
*/
// 0x82C59100
#line 1823
void StateSmartPhone::PlayNowState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter PlayNowState\n");
            FE::FrontEndManager &frontEnd = TheFrontEndManager::Instance();
            if (mStartPrivateGame)
            {
                mPopupId = frontEnd.OpenPopup(FE::eSk8FEPopup_Online_CreatingSession);
            }
            else
            {
                mPopupId = frontEnd.OpenPopup(FE::eSk8FEPopup_Online_MatchingSkaters);
            }
            break;
        }

        case Event_SubstateExit:
            TransitionToRootScreen();
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit PlayNowState\n");
            if (mPopupId >= 0)
            {
                TheFrontEndManager::Get().ClosePopup(mPopupId);

                mPopupId = -1;
            }
            break;
    }

}

/**
  \brief The online page while not signed in: shows the online home screen with the messenger bar offline; a
         selection asks to sign in, the messenger signs in through ConnectOnline, a sign-in request runs it.
  \param event  The flow event.
*/
// 0x82C986E8
#line 1871
void StateSmartPhone::SmartPhoneOffline(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {

            if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
            {
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                LoadScreen(eSMARTPHONE_SCREEN_OnlineHome, false);
                be_sk->SetIsRoot(true);
                be_sk->UpdateMessengerBar(BE::eONLINE_DISCONNECTED);

                TheFrontEndManager::Get().GetPicture()->Reset();
            }
            break;
        }

        case Event_Update:
        {




            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Signing in\n");

                mMessengerOpen = false; TransitionTo(&StateSmartPhone::ConnectOnline);
            }

            if (mSelectionPending)
            {
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    // Online features need a sign-in first.
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    be_sk->OpenSignInPromptPopup();
                }
                mSelectionPending = false;
            }

            if (mGoBack)
            {

                mGoBack = false; OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            if (mDoSignIn)
            {

                mDoSignIn = false;
                mSelectionPending = true;
                StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                XCORE_ASSERT(signIn);
                signIn->DoSignIn(false, false);

                TransitionToSubState(&StateSmartPhone::SignInSubState, signIn);
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;
    }







}

/**
  \brief The online home page: refreshes the home page and the online progression on entry; opens the messenger,
         quick match (after an auto save), unranked match, custom match, news or community, a profile from the
         guide; falls back to SmartPhoneOffline when the connection is lost.
  \param event  The flow event.
*/
// 0x82CA8460
#line 1951
void StateSmartPhone::SmartPhoneOnline(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("SmartPhone Online mode\n");
            LoadScreen(eSMARTPHONE_SCREEN_OnlineHome, false);

            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());




                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


                be_sk->ResetCurrentBrowsingState();

                if (GetSubState() == NULL)
                {
                    RefreshHomepage();

                    GetOnlineProgressionData();
                }
            }



            if (mIsEnteringOnlineGame)
            {
                mIsEnteringOnlineGame = false;
            }
            break;

        case Event_SubstateExit:

            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->GetThumbnails();
            }
            break;

        case Event_Update:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: the offline page, once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }

            else if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::MessengerOpen, messenger);


                mMessengerOpen = false;
            }
            else if (mGoBack)
            {
                mGoBack = false;
                OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            else if (mStartMemCardFlow)
            {
                mStartMemCardFlow = false;
                mPreviousState = EPS_OnlineMenu;
                TransitionToMemcardState();
            }
            else if (mDestructiveActionConfirmed)
            {
                // Matchmaking replaces the game in progress: save first.
                mDestructiveActionConfirmed = false; TriggerAutoSave();
            }
            else if (mAutoSaveComplete)
            {
                // The auto save before matchmaking is done: quick match, ranked for the first option.




                mAutoSaveComplete = false; StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
                XCORE_ASSERT(playNow);






                const bool isRanked = OnlineHomeOption(mSelectedIndex) == eOHPO_QUICK_MATCH;










                playNow->DoQuickMatch(NULL, false, isRanked);
                TransitionToSubState(&StateSmartPhone::PlayNowState, playNow);
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    switch (OnlineHomeOption(mSelectedIndex))
                    {
                        case eOHPO_QUICK_MATCH:
                        {
                            // Leaving the current game: confirm first.
                            if (!Net::CanUserPlayOnline(Net::Xbox2_GetUserIndex()))
                            {
                                // The player's privileges forbid online play.


                                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                                be_sk->OpenUserCannotPlayOnlinePopup();
                            }
                            else
                            {
                                static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick))->OpenConfirmDestructiveActionPopup();
                            }
                            break;
                        }

                        case eOHPO_UNRANKED_QUICK_MATCH:
                        {

                            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));

                            if (!Net::CanUserPlayOnline(Net::Xbox2_GetUserIndex()))
                            {
                                be_sk->OpenUserCannotPlayOnlinePopup();
                            }
                            else
                            {
                                be_sk->OpenConfirmDestructiveActionPopup();
                            }
                            break;
                        }

                        case eOHPO_CUSTOM_MATCH:
                        {

                            if (!Net::CanUserPlayOnline(Net::Xbox2_GetUserIndex()))
                            {
                                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                                be_sk->OpenUserCannotPlayOnlinePopup();
                            }
                            else
                            {


                                TransitionTo(&StateSmartPhone::MatchTypeSelect);
                            }
                            break;
                        }

                        case eOHPO_NEWS:
                            SK8_ONLINE(if (Sk8Online::Enabled()) { TransitionTo(&StateSmartPhone::LobbyBrowser); break; }) TransitionTo(&StateSmartPhone::HomepageNews);
                            break;

                        case eOHPO_COMMUNITY:
                            SK8_ONLINE(if (Sk8Online::EditName()) break;)   // PC: Community is Online Name

                            TransitionTo(&StateSmartPhone::CommunityHome);
                            break;

                        default:
                            XCORE_ASSERT_MSG(false, "Unknown Online Home Page Option selected");
                            break;
                    }
                }
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::SmartPhoneOnline, profile);
                }
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:
        {
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->RemoveOnlineLoadingIcon();
            break;
        }
    }

}

/**
  \brief The music root page: opens the messenger (signing in first when offline), a memory card flow or a profile
         from the guide.
  \param event  The flow event.
*/
// 0x82C9EDA0
#line 2180
void StateSmartPhone::MusicHome(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering Music root screen\n");


            LoadScreen(eSMARTPHONE_SCREEN_MusicHome, false);
            break;

        case Event_SubstateExit:

            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (mMessengerOpen)
            {
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessenger();
                    TransitionToSubState(&StateSmartPhone::MusicHome, messenger);
                }
                else
                {
                    StatePrintHelper(this).Print("Signing in\n");
                    TransitionTo(&StateSmartPhone::ConnectOnline);
                }


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            if (mGoBack)
            {
                mGoBack = false;
            }
            if (mStartMemCardFlow)
            {

                mPreviousState = EPS_MusicHome;
                mStartMemCardFlow = false; TransitionToMemcardState();
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::MusicHome, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief The media root page: messenger, browsing the community media (reels and the chosen browse list),
         downloading a photo, a thumbnail or a video of it (or viewing the video), memory card flows, profiles, the
         player's uploaded photos and footage, and uploads.
  \param event  The flow event.
*/
// 0x82CA94D8
#line 2264
void StateSmartPhone::MediaHome(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering Media root screen\n");


            LoadScreen(eSMARTPHONE_SCREEN_MediaHome, false);
            break;

        case Event_SubstateExit:

            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (mMessengerOpen)
            {
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessenger();
                    TransitionToSubState(&StateSmartPhone::MediaHome, messenger);
                }
                else
                {

                    StatePrintHelper(this).Print("Signing in\n");
                    TransitionTo(&StateSmartPhone::ConnectOnline);
                }

                mMessengerOpen = false;
            }
            else if (mDoSignIn)
            {
                mDoSignIn = false;
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));

                    if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), false))
                    {
                        // The player's privileges forbid other players' content.


                        be_sk->OpenCannotViewContentPopup();
                    }
                    else
                    {
                        be_sk->OpenBrowseCommunityMedia();
                    }
                }
                else
                {
                    StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                    XCORE_ASSERT(signIn);
                    signIn->DoSignIn(false, mAllowCancelSignIn);
                    TransitionToSubState(&StateSmartPhone::MediaSignInSubState, signIn);
                }
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            else if (mGoBack)
            {
                mGoBack = false;
            }
            else if (mBrowseCommunitySelectionScreen)
            {
                // The browse selection screen shows the top rated, most downloaded and newest videos and photos.
                mBrowseCommunitySelectionScreen = false; Sk8::Net::Ptr<Sk8::Net::ITransaction> topRatedVideos = new ("Transaction_GetTopNRatedBlobs") Sk8::Net::Transaction_GetTopNRatedBlobs(Sk8::Net::CT_Video, kNumReelMedia);
                mReelTRReplayTransactionId = TheNetwork::Get().StartTransaction(topRatedVideos, this);
                Sk8::Net::Ptr<Sk8::Net::ITransaction> topRatedPhotos = new ("Transaction_GetTopNRatedBlobs") Sk8::Net::Transaction_GetTopNRatedBlobs(Sk8::Net::CT_ScreenShot, kNumReelMedia);
                mReelTRPhotoTransactionId = TheNetwork::Get().StartTransaction(topRatedPhotos, this);
                Sk8::Net::Ptr<Sk8::Net::ITransaction> topDownloadedVideos = new ("Transaction_GetMostPopularNBlobs") Sk8::Net::Transaction_GetTopNDownloadedBlobs(Sk8::Net::CT_Video, kNumReelMedia);
                mReelTDReplayTransactionId = TheNetwork::Get().StartTransaction(topDownloadedVideos, this);
                Sk8::Net::Ptr<Sk8::Net::ITransaction> topDownloadedPhotos = new ("Transaction_GetMostPopularNBlobs") Sk8::Net::Transaction_GetTopNDownloadedBlobs(Sk8::Net::CT_ScreenShot, kNumReelMedia);
                mReelTDPhotoTransactionId = TheNetwork::Get().StartTransaction(topDownloadedPhotos, this);
                Sk8::Net::Ptr<Sk8::Net::ITransaction> newestVideos = new ("Transaction_ListNewestContentBlobs") Sk8::Net::Transaction_ListNewestContentBlobs(Sk8::Net::CT_Video, kNumReelMedia);
                mReelMRReplayTransactionId = TheNetwork::Get().StartTransaction(newestVideos, this);
                Sk8::Net::Ptr<Sk8::Net::ITransaction> newestPhotos = new ("Transaction_ListNewestContentBlobs") Sk8::Net::Transaction_ListNewestContentBlobs(Sk8::Net::CT_ScreenShot, kNumReelMedia);
                mReelMRPhotoTransactionId = TheNetwork::Get().StartTransaction(newestPhotos, this);
            }
            else if (mBrowsingCommunityMedia)
            {
                // Lists NUM_MEDIA_TO_GET media of the browse list chosen on the selection screen.
                mBrowsingCommunityMedia = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));

                if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_HIGHEST_RATED_VIDEOS)
                {
                    mCurrentContentType = Net::CT_Video;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_GetTopNRatedBlobs") Sk8::Net::Transaction_GetTopNRatedBlobs(Sk8::Net::CT_Video, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(query, this);
                }
                else if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS)
                {
                    mCurrentContentType = Net::CT_ScreenShot;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_GetTopNRatedBlobs") Sk8::Net::Transaction_GetTopNRatedBlobs(Sk8::Net::CT_ScreenShot, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(query, this);
                }
                else if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_MOST_POPULAR_VIDEOS)
                {
                    mCurrentContentType = Net::CT_Video;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_GetMostPopularNBlobs") Sk8::Net::Transaction_GetTopNDownloadedBlobs(Sk8::Net::CT_Video, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(query, this);
                }
                else if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS)
                {
                    mCurrentContentType = Net::CT_ScreenShot;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_GetMostPopularNBlobs") Sk8::Net::Transaction_GetTopNDownloadedBlobs(Sk8::Net::CT_ScreenShot, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(query, this);
                }
                else if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_MOST_RECENT_VIDEOS)
                {
                    mCurrentContentType = Net::CT_Video;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_ListNewestContentBlobs") Sk8::Net::Transaction_ListNewestContentBlobs(Sk8::Net::CT_Video, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(query, this);
                }
                else if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_MOST_RECENT_PHOTOS)
                {
                    mCurrentContentType = Net::CT_ScreenShot;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_ListNewestContentBlobs") Sk8::Net::Transaction_ListNewestContentBlobs(Sk8::Net::CT_ScreenShot, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(query, this);
                }
            }
            else if (mStartPhotoDownload)
            {
                // Downloads the selected photo into its slot.




                mStartPhotoDownload = false; mFromOnline = false;
                StateOnlineDownload *download = GetState<StateOnlineDownload>();
                XCORE_ASSERT(download);

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                const int index = be_sk->GetMediaSelectedIndex();
                // %d with a 64-bit blob id: shipped that way.
                XCORE_PRINT("FE", "Downloading Photo with Blob ID %d:", mPhotoSlots[index].blobId);
                download->DoFileDownload(mPhotoSlots[index].blobId, static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetDownloadedPhoto());
                TransitionToSubState(&StateSmartPhone::DownloadingMediaState, download);
            }
            else if (mShowMaxDownloadedPhotoPopup)
            {

                mShowMaxDownloadedPhotoPopup = false; TheFrontEndManager::Get().OpenPopup(FE::eSk8FEPopup_Media_DLPhotoMediaAtMax);
            }
            else if (mShowMaxDownloadedFootagePopup)
            {

                mShowMaxDownloadedFootagePopup = false; TheFrontEndManager::Get().OpenPopup(FE::eSk8FEPopup_Media_DLVideoMediaAtMax);
            }
            else if (mStartThumbnailDownload)
            {

                mFromOnline = false; mStartThumbnailDownload = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


                Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_GetContentBlob") Sk8::Net::Transaction_GetContentBlob(be_sk->GetServerMediaThumbnailBlobID(be_sk->GetMediaSelectedIndex()));
                mGetVideoThumbnailBlobTransactionId = TheNetwork::Get().StartTransaction(query, this);

            }
            else if (mStartVideoDownload)
            {
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


                const int index = be_sk->GetMediaSelectedIndex(); mPreviousState = EPS_MediaHome;


                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                // View the video, or save it.
                if (onlineBackEnd->GetDownloadedVideoMode() == BE::eOVM_VIEW)
                {
                    StateOnlineMovie *movie = GetState<StateOnlineMovie>(); movie->DoMovieView(be_sk->GetServerMediaBlobID(index));
                    TransitionToSubState(&StateSmartPhone::ViewVideos, movie);
                }
                else
                {
                    XCORE_PRINT("FE", "Downloading Video with Blob ID %d:", mReplaySlots[index].blobId);   // %d with a 64-bit id, as shipped
                    StateOnlineDownload *download = GetState<StateOnlineDownload>();
                    download->DoFileDownload(be_sk->GetServerMediaBlobID(index), onlineBackEnd->GetDownloadedVideo());
                    TransitionToSubState(&StateSmartPhone::DownloadingMediaState, download);
                }
            }
            else if (mStartMemCardFlow)
            {


                mStartMemCardFlow = false; mPreviousState = EPS_MediaHome; TransitionToMemcardState();
            }
            else if (mViewProfile)
            {

                mViewProfile = false; BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfile(mUserId, mProfileName, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::ProfileOpenFromMedia, profile);
                }
            }

            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::MediaHome, profile);
                }
            }
            else if (mOpenUploadedPhotos)
            {
                mOpenUploadedPhotos = false;
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    // Lists the player's shared photos (the online slots).
                    mNumPictures = MAX_ONLINE_SLOT_SIZE;
                    mCurrentContentType = Net::CT_ScreenShot;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_ListContentBlobs") Sk8::Net::Transaction_ListContentBlobs(Sk8::Net::CT_ScreenShot, -1, Net::GetLocalPeerID());
                    TheNetwork::Get().StartTransaction(query, this);
                }
                else
                {
                    // Sign in first; the list follows in mWaitingToOpenUploadedPhotos.

                    mWaitingToOpenUploadedPhotos = true; StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                    XCORE_ASSERT(signIn);
                    signIn->DoSignIn(false, mAllowCancelSignIn);
                    TransitionToSubState(&StateSmartPhone::MediaSignInSubState, signIn);
                }
            }
            else if (mWaitingToOpenUploadedPhotos)
            {

                mWaitingToOpenUploadedPhotos = false;
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {

                    mNumPictures = MAX_ONLINE_SLOT_SIZE;
                    mCurrentContentType = Net::CT_ScreenShot;
                    Sk8::Net::Ptr<Sk8::Net::ITransaction> query = new ("Transaction_ListContentBlobs") Sk8::Net::Transaction_ListContentBlobs(Sk8::Net::CT_ScreenShot, -1, Net::GetLocalPeerID());
                    TheNetwork::Get().StartTransaction(query, this);
                }
                else
                {
                    // The sign-in failed: back from the slots.
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    be_sk->EnterTransitionFromSlotsToPhoto();
                }
            }
            else if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->EnterTransitionFromSlotsToPhoto();
            }
            else if (mOpenMyMediaUploadedPhotos)
            {

                mOpenMyMediaUploadedPhotos = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                profile->DoProfileFromMedia(Net::GetLocalPeerID(), Net::GetLocalUserName(), false, false, true);
                TransitionToSubState(&StateSmartPhone::MediaHome, profile);
            }
            else if (mOpenMyMediaUploadedFootage)
            {

                mOpenMyMediaUploadedFootage = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                profile->DoProfileFromMedia(Net::GetLocalPeerID(), Net::GetLocalUserName(), true, false, false);
                TransitionToSubState(&StateSmartPhone::MediaHome, profile);
            }
            else if (mDoUpload)
            {

                mDoUpload = false; StateOnlineUpload *upload = GetState<StateOnlineUpload>();
                XCORE_ASSERT(upload);


                mPreviousState = EPS_MediaHome; upload->DoFileUpload(mpUploadFileMsg->mUploadable);
                TransitionToSubState(&StateSmartPhone::FileUploadState, upload);

                mpUploadFileMsg = NULL;
            }
            break;

        case Event_RequestExit:



            TransitionToExit();
            break;
    }






}

/**
  \brief While a profile opened from the media page runs: back to browsing the media when it closes.
  \param event  The flow event.
*/
// 0x82C37388
#line 2594
void StateSmartPhone::ProfileOpenFromMedia(EventType event)
{
    if (event == Event_SubstateExit)
    {







        mBrowsingCommunityMedia = true;
        TransitionTo(&StateSmartPhone::MediaHome);
    }
}

/**
  \brief While a profile opened from the community media runs: back to the community photos or videos list it was
         opened from when it closes.
  \param event  The flow event.
*/
// 0x82C59288
#line 2625
void StateSmartPhone::ProfileOpenFromOnline(EventType event)
{
    if (event == Event_SubstateExit)
    {






        StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
        XCORE_ASSERT(be_sk);

        // The browse lists of odd states are photo lists.

        if (be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS || be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS || be_sk->GetCurrentBrowsingState() == BackEndState_Sidekick::eBrowse_MOST_RECENT_PHOTOS)
        {
            TransitionTo(&StateSmartPhone::CommunityPhotos);
        }
        else
        {
            TransitionTo(&StateSmartPhone::CommunityVideos);
        }
    }
}

/**
  \brief Shows the download popup while the download sub state runs, then goes back to the page the download was
         started from (a downloaded photo opens in the viewer or waits for its local save); back offline or to
         the media page when the connection is lost.
  \param event  The flow event.
*/
// 0x82CA4040
#line 2669
void StateSmartPhone::DownloadingMediaState(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter DownloadingMediaState\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenDownloadPopup();

            break;
        case Event_SubstateExit:
        {
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            onlineBackEnd->ClosePopup();

            if (mPreviousState == EPS_ViewPhoto)
            {
                TransitionTo(&StateSmartPhone::ViewPhotos);
            }
            else if (mFromOnline)
            {
                // Community media: a video goes back to the videos list, a photo to view opens in the viewer, a photo to save waits for its save.
                if (mStartVideoDownload)
                {
                    mStartVideoDownload = false; TransitionTo(&StateSmartPhone::CommunityVideos);
                }
                else if (onlineBackEnd->GetDownloadedPhotoMode() == BE::eOPM_VIEW)
                {

                    mOpenReplay = true; TransitionTo(&StateSmartPhone::ViewPhotos);
                }
                else
                {
                    TransitionTo(&StateSmartPhone::WaitForLocalSave);
                }
            }
            else if (mPreviousState == EPS_OnlineHomepage)
            {
                TransitionTo(&StateSmartPhone::HomepageNews);
            }
            else
            {

                if (mStartVideoDownload)
                {
                    mStartVideoDownload = false;
                }
                TransitionTo(&StateSmartPhone::MediaHome);
            }

            break;
        }
        case Event_Update:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                if (GetSubState() != NULL)
                {
                    GetSubState()->RequestExit();
                }


                if (mFromOnline)
                {
                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
                else
                {
                    TransitionTo(&StateSmartPhone::MediaHome);
                }
            }
            break;
        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit DownloadingMediaState\n");
            break;
    }

}

/**
  \brief The photo viewer (community or home page photo): render to web, back to the page it was opened from once
         the replay closes, rating, downloading the photo.
  \param event  The flow event.
*/
// 0x82CA3120
#line 2753
void StateSmartPhone::ViewPhotos(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Viewing Photos\n");
            TheFrontEndManager::Get().EnableBackground(false);
            break;

        case Event_Update:







            if (mTriggerPhotoToWeb)
            {

                mTriggerPhotoToWeb = false; TransitionTo(&StateSmartPhone::PhotoToWebSignIn);
            }
            else if (!mOpenReplay)
            {   // the viewer closed: back to the page it was opened from
                if (mPreviousState == EPS_OnlineHomepage)
                {


                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    FE::HomepageManager *homepageman = be_sk->GetHomepageManager();


                    homepageman->GetThumbnails();
                    TransitionTo(&StateSmartPhone::HomepageNews);
                }
                else
                {


                    TransitionTo(&StateSmartPhone::CommunityPhotos);
                }
            }

            if (mSelectionPending)
            {
                mSelectionPending = false;
            }

            if (mMessengerOpen)
            {
                mMessengerOpen = false;
            }
            if (mRating)
            {
                mRating = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


                Sk8::Net::Ptr<Sk8::Net::ITransaction> sendTrans = new ("Transaction_RateBlob") Sk8::Net::Transaction_RateBlob(mPhotoSlots[be_sk->GetMediaSelectedIndex()].blobId, be_sk->GetMediaSelectedRating());
                mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(sendTrans, this);
            }
            else if (mStartPhotoDownload)
            {


                mStartPhotoDownload = false;
                mPreviousState = EPS_ViewPhoto;
                mFromOnline = true;
                StateOnlineDownload *download = GetState<StateOnlineDownload>();

                XCORE_ASSERT(download);

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                const int index = be_sk->GetMediaSelectedIndex();
                // %d with a 64-bit blob id: shipped that way.

                XCORE_PRINT("FE", "Downloading Photo with Blob ID %d:", mPhotoSlots[index].blobId);
                download->DoFileDownload(mPhotoSlots[index].blobId, static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetDownloadedPhoto());
                TransitionToSubState(&StateSmartPhone::DownloadingMediaState, download);
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            TheFrontEndManager::Get().EnableBackground(true);
            break;
    }


}

/**
  \brief The video player (media page, home page or community video): shows the video's creator, rates it, closes
         with the smartphone when an online game is entered or the connection is lost, reopens the player when it
         was closed, and goes back to the page it was opened from.
  \param event  The flow event.
*/
// 0x82C663F0
#line 2854
void StateSmartPhone::ViewVideos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Opening Video Player");
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            BackEndState_SidekickVideo *be_video = static_cast<BackEndState_SidekickVideo *>(beManager.GetBackEndState(FE::eSk8HUDState_SidekickVideo));

            if (mPreviousState == EPS_OnlineHomepage)
            {
                // The home page's top rated video.

                FE::HomepageManager *homepageman = be_sk->GetHomepageManager(); be_video->SetBlobId(homepageman->GetVideoID()); be_video->SetCreatorName(homepageman->GetTopRatedVideoOwner().mSkaterName.c_str());
            }
            else
            {
                be_video->SetBlobId(be_sk->GetServerMediaBlobID(be_sk->GetMediaSelectedIndex()));
                be_video->SetCreatorName(be_sk->GetServerMediaCreator(be_sk->GetMediaSelectedIndex()));
            }
            break;
        }

        case Event_SubstateExit:
            switch (mPreviousState)
            {
                case EPS_MediaHome:
                    TransitionTo(&StateSmartPhone::MediaHome);
                    break;
                case EPS_OnlineHomepage:
                    TransitionTo(&StateSmartPhone::HomepageNews);
                    break;
                case EPS_CommunityVideo:
                    TransitionTo(&StateSmartPhone::CommunityVideos);
                    break;
                default:
                    XCORE_ASSERT_MSG(false, "Where are we supposed to transition to?!?\n");
                    break;
            }
            break;
        case Event_Update:
        {
            if (mRating)
            {
                mRating = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();

                BackEndState_SidekickVideo *be_video = static_cast<BackEndState_SidekickVideo *>(beManager.GetBackEndState(FE::eSk8HUDState_SidekickVideo));
                Sk8::Net::Ptr<Sk8::Net::ITransaction> sendTrans = new ("Transaction_RateBlob") Sk8::Net::Transaction_RateBlob(be_video->GetBlobId(), be_video->GetVideoRating());

                mTopReplayTransactionId = TheNetwork::Get().StartTransaction(sendTrans, this);
            }
            if (GetSubState() == NULL)
            {
                if (mIsEnteringOnlineGame)
                {
                    TransitionToExit();
                }
                else if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
                {
                    TransitionToRootScreen();
                }
            }

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();   // the player was closed: open it again
            BackEndState_SidekickVideo *be_video = static_cast<BackEndState_SidekickVideo *>(beManager.GetBackEndState(FE::eSk8HUDState_SidekickVideo));
            if (be_video->GetPlayerClosed())
            {
                sBEStateInfo beInfo;

                beInfo.mbKeepPrevious = true;
                beManager.PushState(FE::eSk8HUDState_SidekickVideo, beInfo);
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("Closing Video Player");
            mStartVideoDownload = false;

            TheBackEndStateManager::Instance().PopState();
            break;
    }


}

/**
  \brief A downloaded community photo waits for its save to the memory card; back to the community photos after it
         or on back.
  \param event  The flow event.
*/
// 0x82C44C00
#line 2951
void StateSmartPhone::WaitForLocalSave(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering WaitForLocalSave\n");

            break;

        case Event_Update:




            if (mStartMemCardFlow)
            {

                mStartMemCardFlow = false; mPreviousState = EPS_CommunityPhoto; TransitionToMemcardState();
            }

            else if (mBrowsingCommunityMedia)
            {

                mBrowsingCommunityMedia = false; TransitionTo(&StateSmartPhone::CommunityPhotos);
            }
            else if (mGoBack)
            {

                mGoBack = false; TransitionTo(&StateSmartPhone::CommunityPhotos);
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("Leaving WaitForLocalSave\n");
            break;
    }

}

/**
  \brief Signs in from the smartphone (the messenger asked for it): back to the root screen when already online,
         else runs the sign-in as a sub state.
  \param event  The flow event.
*/
// 0x82CA9388
#line 3000
void StateSmartPhone::ConnectOnline(EventType event)
{
    switch (event)
    {
        case Event_Update:









            StatePrintHelper(this).Print("Checking online state\n");
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                StatePrintHelper(this).Print("Already online\n");
                TransitionToRootScreen();
            }
            else
            {
                StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                XCORE_ASSERT(signIn);
                signIn->DoSignIn(false, true);

                TransitionToSubState(&StateSmartPhone::SignInSubState, signIn);
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;
    }





}

/** \brief Shows the error dialog of the last sign-in or connection error (mSignInErrorType/Code), then clears it. */
// 0x82C24338
#line 3045
void StateSmartPhone::HandleSigninError()
{
    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    if (mSignInErrorType == eSET_SignInError)
    {
        switch (mSignInErrorCode)
        {
            case Net::SIE_PS3_CONTNET_RESTRICTED:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_PS3AGE_RESTRICTION);

                break;
            case Net::SIE_CREATE_ACCOUNT_INVALID_BIRTHDATE:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_INVALID_BIRTHDATE);

                break;
            case Net::SIE_CREATE_ACCOUNT_GENERIC_ERROR:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_GENERIC_CREATE_ACCOUNT);

                break;
            case Net::SIE_AUTH_FAIL:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_ACCT_AUTH_FAIL);

                break;






            case Net::SIE_ACCT_DISABLED:
                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_ACCT_DISABLED);

                break;
            case Net::SIE_ACCT_BANNED:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_ACCT_BANNED);

                break;
            case Net::SIE_ACCT_DEACTIVATED:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_ACCT_DEACTIVATED);

                break;
            default:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_UNABLE_TO_SIGNIN);

                break;
        }
    }





    else if (mSignInErrorType == eSET_ConnectionError)
    {
        switch (mSignInErrorCode)
        {
            case Net::CE_ConectionFailed:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_CONN_CAN_NOT_CONNECT);

                break;
            case Net::CE_ServiceProvider_NotAvailable:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_CONN_SERVICE_NOT_AVAILABLE);

                break;











            case Net::CE_ServiceProvider_NotValidProfile:
                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_CONN_NOT_VALID_PROFILE);

                break;
            case Net::CE_NoNetworkCable:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_NO_NETWORK_CABLE);

                break;
            default:

                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_CONN_Unknown);
                break;
        }
    }

    mSignInErrorCode = 0;
    mSignInErrorType = eSET_NoError;
}

/**
  \brief The sign-in sub state of the smartphone pages: shows the messenger bar connecting, then handles the
         result: an error dialog, a cached game invite (joined now), the rejected terms of service; back to idle or
         to the root screen with the messenger bar connected (asking for the friend list) or offline.
  \param event  The flow event.
*/
// 0x82CA8DC8
#line 3151
void StateSmartPhone::SignInSubState(EventType event)
{
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    switch (event)
    {
        case Event_Enter:


            be_sk->UpdateMessengerBar(BE::eONLINE_CONNECTING);
            break;

        case Event_SubstateExit:
        {
            if (!Net::IsNetworkCableConnected())
            {
                mSelectionPending = false;
            }

            if (mSignInErrorCode != 0)
            {
                // The sign-in failed.





                HandleSigninError();
                mSelectionPending = false;

            }


            else if (mGameInvite.mUserIndex != -1)
            {
                // An invite was accepted while signing in: join that game now.
                Manager &flowMan = SK8App->GetFlowMan();
                flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", 1) StateMessage_JoinGameInvite(mGameInvite));
            }



            if (mTosRejected)
            {

                mSelectionPending = false;
            }

            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    be_sk->UpdateMessengerBar(BE::eONLINE_CONNECTED);


                    TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                }
                else
                {



                    be_sk->UpdateMessengerBar(BE::eONLINE_DISCONNECTED);
                    mSelectionPending = false;
                }

                TransitionToRootScreen();
            }
            break;
        }

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:
            // A cached invite is dropped with the sub state.


            mGameInvite.Reset();
            break;
    }


}

/**
  \brief The sign-in sub state of the media page: as SignInSubState; a rejected terms of service is cleared here.
  \param event  The flow event.
*/
// 0x82CA90D0
#line 3249
void StateSmartPhone::MediaSignInSubState(EventType event)
{
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    switch (event)
    {
        case Event_Enter:


            be_sk->UpdateMessengerBar(BE::eONLINE_CONNECTING);
            break;

        case Event_SubstateExit:
        {
            if (!Net::IsNetworkCableConnected())
            {
                mSelectionPending = false;
            }

            if (mSignInErrorCode != 0)
            {
                // The sign-in failed.





                HandleSigninError();
                mSelectionPending = false;

            }


            else if (mGameInvite.mUserIndex != -1)
            {
                // An invite was accepted while signing in: join that game now.
                Manager &flowMan = SK8App->GetFlowMan();
                flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", 1) StateMessage_JoinGameInvite(mGameInvite));
            }



            if (mTosRejected)
            {

                mTosRejected = false; mSelectionPending = false;
            }

            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                {
                    be_sk->UpdateMessengerBar(BE::eONLINE_CONNECTED);


                    TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
                }
                else
                {



                    be_sk->UpdateMessengerBar(BE::eONLINE_DISCONNECTED);
                }

                TransitionToRootScreen();
            }
            break;
        }

        case Event_RequestExit:





            TransitionToExit();
            break;
    }





}

/**
  \brief The online news page (home page): announcements, the featured skaters (profile choice popups, gamer cards,
         profiles), the top rated photo and video (view or download), the messenger; back to the online page.
  \param event  The flow event.
*/
// 0x82C9F098
#line 3342
void StateSmartPhone::HomepageNews(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Switching screen focus to Online content\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

            FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
            XCORE_ASSERT(homepageman);
            homepageman->SetFocusOnMenu(false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->GetThumbnails();
            }
            break;
        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY && GetSubState() == NULL)
            {
                // Signed out: the menu gets the focus back, and the offline page.




                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->SetFocusOnMenu(true);

                TransitionTo(&StateSmartPhone::SmartPhoneOffline);
            }

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);
            // The home page was closed: back to the online page.
            if (!be_sk->GetHomepageManager()->GetIsShown())
            {

                TransitionTo(&StateSmartPhone::SmartPhoneOnline);
            }
            if (mBrowsingCommunityMedia)
            {

                mBrowsingCommunityMedia = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->GetThumbnails();
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::HomepageNews, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);
                    FE::HomepageManager *homepageman = be_sk->GetHomepageManager();

                    switch (mSelectedIndex)
                    {
                        case eOHPNO_ANNOUNCEMENTS:
                        {


                            mAnnouncementsOpen = true; Sk8::Net::Ptr<Sk8::Net::ITransaction> transaction1 = new ("Transaction_GetAnnouncements") Sk8::Net::Transaction_GetAnnouncements();
                            TheNetwork::Get().StartTransaction(transaction1, this);

                            break;
                        }
                        // A featured skater: the profile choice popup (gamer card or profile).
                        case eOHPNO_TV:
                            if (mHomepageComponentReady[eOHPNO_TV])
                            {


                                be_sk->OpenXboxProfileChoicePopup(homepageman->GetTVFeaturedSkater().mSkaterName.c_str());
                            }
                            break;














                        case eOHPNO_OVERALL_PROFILE:
                            if (mHomepageComponentReady[eOHPNO_OVERALL_PROFILE])
                            {


                                be_sk->OpenXboxProfileChoicePopup(homepageman->GetBestOverallSkater().mSkaterName.c_str());
                            }
                            break;















                        case eOHPNO_TRICK_PROFILE:
                            if (mHomepageComponentReady[eOHPNO_TRICK_PROFILE])
                            {


                                be_sk->OpenXboxProfileChoicePopup(homepageman->GetBestTrickSkater().mSkaterName.c_str());
                            }
                            break;















                        case eOHPNO_RACE_PROFILE:
                            if (mHomepageComponentReady[eOHPNO_RACE_PROFILE])
                            {


                                be_sk->OpenXboxProfileChoicePopup(homepageman->GetBestRaceSkater().mSkaterName.c_str());
                            }
                            break;














                        // The top rated photo or video: the view/download choice, if the player may see others' content.
                        case eOHPNO_PHOTO:
                            if (mHomepageComponentReady[eOHPNO_PHOTO])
                            {

                                if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), homepageman->GetTopRatedPhotoOwner().mUserId))
                                {




                                    be_sk->OpenCannotViewContentPopup();
                                }
                                else
                                {
                                    be_sk->OpenHomepagePhotoChoicePopup(homepageman->GetTopRatedPhotoOwner().mSkaterName.c_str());
                                }
                            }
                            break;



                        case eOHPNO_REPLAY:
                            if (mHomepageComponentReady[eOHPNO_REPLAY])
                            {

                                if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), homepageman->GetTopRatedVideoOwner().mUserId))
                                {




                                    be_sk->OpenCannotViewContentPopup();
                                }
                                else
                                {
                                    be_sk->OpenHomepageVideoChoicePopup(homepageman->GetTopRatedVideoOwner().mSkaterName.c_str());
                                }
                            }
                            break;

                        default:
                            break;
                    }
                }
            }

            if (mAnnouncementsOpen)
            {
                TransitionTo(&StateSmartPhone::AnnouncementsOpen);
            }
            if (mGoBack)
            {
                mGoBack = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->SetFocusOnMenu(true);
                TransitionTo(&StateSmartPhone::SmartPhoneOnline);
            }
            if (mViewGamerCard)
            {
                mViewGamerCard = false;



                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();


                switch (mSelectedIndex)
                {
                    case eOHPNO_TV:


                        HandleHomepageViewGamerCard(homepageman->GetTVFeaturedSkater().mUserId);
                        break;
                    case eOHPNO_OVERALL_PROFILE:
                        HandleHomepageViewGamerCard(homepageman->GetBestOverallSkater().mUserId);
                        break;
                    case eOHPNO_TRICK_PROFILE:
                        HandleHomepageViewGamerCard(homepageman->GetBestTrickSkater().mUserId);
                        break;
                    case eOHPNO_RACE_PROFILE:
                        HandleHomepageViewGamerCard(homepageman->GetBestRaceSkater().mUserId);
                        break;
                    case eOHPNO_REPLAY:
                        HandleHomepageViewGamerCard(homepageman->GetTopRatedVideoOwner().mUserId);
                        break;
                    case eOHPNO_PHOTO:
                        HandleHomepageViewGamerCard(homepageman->GetTopRatedPhotoOwner().mUserId);
                        break;
                    default:
                        break;
                }
            }

            else if (mViewProfile)
            {


                mViewProfile = false; BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();


                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                bool profileOpened = false;
                switch (mSelectedIndex)
                {
                    case eOHPNO_TV:


                        profileOpened = profile->DoProfile(homepageman->GetTVFeaturedSkater().mUserId,
                                                           homepageman->GetTVFeaturedSkater().mSkaterName.c_str(), false, false); break;
                    case eOHPNO_OVERALL_PROFILE:
                        profileOpened = profile->DoProfile(homepageman->GetBestOverallSkater().mUserId,
                                                           homepageman->GetBestOverallSkater().mSkaterName.c_str(), false, false); break;
                    case eOHPNO_TRICK_PROFILE:
                        profileOpened = profile->DoProfile(homepageman->GetBestTrickSkater().mUserId,
                                                           homepageman->GetBestTrickSkater().mSkaterName.c_str(), false, false); break;
                    case eOHPNO_RACE_PROFILE:
                        profileOpened = profile->DoProfile(homepageman->GetBestRaceSkater().mUserId,
                                                           homepageman->GetBestRaceSkater().mSkaterName.c_str(), false, false); break;
                    case eOHPNO_REPLAY:
                        profileOpened = profile->DoProfile(homepageman->GetTopRatedVideoOwner().mUserId,
                                                           homepageman->GetTopRatedVideoOwner().mSkaterName.c_str(), false, false); break;
                    case eOHPNO_PHOTO:
                        profileOpened = profile->DoProfile(homepageman->GetTopRatedPhotoOwner().mUserId, homepageman->GetTopRatedPhotoOwner().mSkaterName.c_str(), false, false);
                        break;
                    default:
                        break;
                }
                if (profileOpened)
                {
                    TransitionToSubState(&StateSmartPhone::HomepageNewsProfile, profile);
                }
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::HomepageNews, profile);
                }
            }
            else if (mViewMedia)
            {
                mViewMedia = false;
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();


                mPreviousState = EPS_OnlineHomepage;
                switch (mSelectedIndex)
                {
                    case eOHPNO_REPLAY:
                    {
                        StateOnlineMovie *movie = GetState<StateOnlineMovie>();
                        movie->DoMovieView(homepageman->GetVideoID());
                        TransitionToSubState(&StateSmartPhone::ViewVideos, movie);
                        break;
                    }
                    case eOHPNO_PHOTO:
                    {
                        StateOnlineDownload *download = GetState<StateOnlineDownload>();
                        XCORE_ASSERT(download);

                        BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                        onlineBackEnd->SetDownloadedPhotoMode(BE::eOPM_VIEW);
                        // %d with a 64-bit blob id: shipped that way.
                        XCORE_PRINT("FE", "Downloading Photo with Blob ID %d:", homepageman->GetPhotoID());
                        download->DoFileDownload(homepageman->GetPhotoID(), onlineBackEnd->GetSingleDownloadedPhoto());
                        TransitionToSubState(&StateSmartPhone::DownloadingMediaState, download);
                        break;
                    }
                }
            }
            break;
        }

        case Event_RequestExit:



            TransitionToExit();
            break;
    }






}

/**
  \brief Custom match, first page: ranked, unranked (on to the challenge type) or free skate (on to the location).
  \param event  The flow event.
*/
// 0x82CA8048
#line 3752
void StateSmartPhone::MatchTypeSelect(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Match type selection screen\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_MatchSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY && GetSubState() == NULL)
            {




                TransitionTo(&StateSmartPhone::SmartPhoneOffline);
            }

            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::MatchTypeSelect, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    switch (mSelectedIndex)
                    {
                        case eOMSO_RANKED:





                            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetOnlineGameType(BE::eONLINE_RANKED);
                            TransitionTo(&StateSmartPhone::ChallengeTypeSelect);
                            break;

                        case eOMSO_UNRANKED:




                            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetOnlineGameType(BE::eONLINE_UNRANKED);
                            TransitionTo(&StateSmartPhone::ChallengeTypeSelect);
                            break;

                        case eOMSO_FREESKATE:
                        {
                            // Free skate has no challenge: on to the location.
                            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                            onlineBackEnd->SetOnlineGameType(BE::eONLINE_FREESKATE); onlineBackEnd->SetEventType(Challenge::eChallengeTypes_OnlineFreeSkate);
                            TransitionTo(&StateSmartPhone::LocationSelectFreeskate);
                            break;
                        }
                        default:
                            XCORE_ASSERT_MSG(false, "Unknown Online Match Select Option selected");
                            break;
                    }
                }
            }
            if (mGoBack)
            {
                // Back to the online page.



                mGoBack = false; TransitionTo(&StateSmartPhone::SmartPhoneOnline);
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::MatchTypeSelect, profile);
                }
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;
    }






}

/**
  \brief Custom match, second page: the challenge type (trick or race; public or private for unranked) or the play
         history of ranked/unranked games.
  \param event  The flow event.
*/
// 0x82CA79F0
#line 3877
void StateSmartPhone::ChallengeTypeSelect(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Challenge type selection screen\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_ChallengeSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY && GetSubState() == NULL)
            {




                TransitionTo(&StateSmartPhone::SmartPhoneOffline);
            }

            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::ChallengeTypeSelect, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                mSelectionPending = false;
                if (onlineBackEnd->GetOnlineGameType() == BE::eONLINE_RANKED)
                {
                    switch (mSelectedIndex)
                    {
                        case eORCSO_TRICK:





                            onlineBackEnd->SetOnlineChallengeType(BE::eONLINE_TRICK);
                            TransitionTo(&StateSmartPhone::EventTypeSelect);
                            break;

                        case eORCSO_RACE:




                            onlineBackEnd->SetOnlineChallengeType(BE::eONLINE_RACE);
                            TransitionTo(&StateSmartPhone::EventTypeSelect);
                            break;

                        case eORCSO_RANKED_HISTORY:
                        {
                            StatePrintHelper(this).Print("Opening PlayHistory\n");
                            StatePlayHistory *playhistory = GetState<StatePlayHistory>();
                            XCORE_ASSERT(playhistory);
                            playhistory->DoPlayHistory();
                            TransitionToSubState(&StateSmartPhone::PlayHistory, playhistory);
                            break;
                        }
                        default:
                            XCORE_ASSERT_MSG(false, "Unknown Online Ranked Match Select Option selected");
                            break;
                    }
                }
                else if (onlineBackEnd->GetOnlineGameType() == BE::eONLINE_UNRANKED)
                {
                    switch (mSelectedIndex)
                    {
                        case eOUCSO_PUBLIC_TRICK:






                            onlineBackEnd->SetOnlineChallengeType(BE::eONLINE_TRICK);
                            mStartPrivateGame = false;
                            TransitionTo(&StateSmartPhone::EventTypeSelect);
                            break;

                        case eOUCSO_PUBLIC_RACE:




                            onlineBackEnd->SetOnlineChallengeType(BE::eONLINE_RACE);
                            mStartPrivateGame = false;
                            TransitionTo(&StateSmartPhone::EventTypeSelect);
                            break;

                        case eOUCSO_PRIVATE_TRICK:




                            onlineBackEnd->SetOnlineChallengeType(BE::eONLINE_TRICK);
                            mStartPrivateGame = true;
                            TransitionTo(&StateSmartPhone::EventTypeSelect);
                            break;

                        case eOUCSO_PRIVATE_RACE:




                            onlineBackEnd->SetOnlineChallengeType(BE::eONLINE_RACE);
                            mStartPrivateGame = true;
                            TransitionTo(&StateSmartPhone::EventTypeSelect);
                            break;
                        case eOUCSO_UNRANKED_HISTORY:
                        {
                            StatePrintHelper(this).Print("Opening PlayHistory\n");
                            StatePlayHistory *playhistory = GetState<StatePlayHistory>();
                            XCORE_ASSERT(playhistory);
                            playhistory->DoPlayHistory();
                            TransitionToSubState(&StateSmartPhone::PlayHistory, playhistory);
                            break;
                        }
                        default:
                            XCORE_ASSERT_MSG(false, "Unknown Online Ranked Match Select Option selected");   // the ranked text, as shipped
                            break;
                    }
                }
            }
            if (mGoBack)
            {
                // Back to the match type.



                mGoBack = false; TransitionTo(&StateSmartPhone::MatchTypeSelect);
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::ChallengeTypeSelect, profile);
                }
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;
    }






}

/**
  \brief Custom match, third page: the event; selecting asks to confirm leaving the current game (or goes on to
         the location for a private unranked game); after the auto save, finds a game for the event.
  \param event  The flow event.
*/
// 0x82CA74E0
#line 4063
void StateSmartPhone::EventTypeSelect(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Event type selection screen\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_EventSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            else if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::EventTypeSelect, messenger);


                mMessengerOpen = false;
            }
            else if (mStartMemCardFlow)
            {


                mStartMemCardFlow = false; mPreviousState = EPS_PublicChallengeSelect; TransitionToMemcardState();
            }
            else if (mDestructiveActionConfirmed)
            {

                mDestructiveActionConfirmed = false; TriggerAutoSave();
            }
            else if (mAutoSaveComplete)
            {
                // Saved: find a game of the chosen event.





                mAutoSaveComplete = false; StatePrintHelper(this).Print("Challenge %d selected\n", static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetEventType());
                const Net::ChallengeType type = Net::GetNetChallengeType(static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetEventType());
                const Challenge::eChallengeTypes sk8Type = Net::GetSk8ChallengeType(type);
                XCORE_ASSERT(sk8Type != Challenge::eChallengeTypes_Unknown);







                StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
                XCORE_ASSERT(playNow);



                const bool isRanked = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetOnlineGameType() == BE::eONLINE_RANKED;









                mStartPrivateGame = false; playNow->DoPlayNow(type, (unsigned __int64)-1, false, isRanked, NULL, false);
                TransitionToSubState(&StateSmartPhone::PlayNowState, playNow);
            }
            else if (mSelectionPending)
            {

                mSelectionPending = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    // A private unranked game picks its location first.
                    if (static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->GetOnlineGameType() == BE::eONLINE_UNRANKED && mStartPrivateGame)
                    {
                        TransitionTo(&StateSmartPhone::LocationSelectUnranked);
                    }
                    else
                    {
                        static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick))->OpenConfirmDestructiveActionPopup();
                    }
                }
            }
            else if (mGoBack)
            {
                // Back to the challenge type.



                mGoBack = false; TransitionTo(&StateSmartPhone::ChallengeTypeSelect);
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::EventTypeSelect, profile);
                }
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;
    }






}

/**
  \brief Private unranked game: the location; selecting asks to confirm leaving the current game; after the auto
         save, creates the private game of the event at the chosen location.
  \param event  The flow event.
*/
// 0x82CA6FF8
#line 4213
void StateSmartPhone::LocationSelectUnranked(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Location selection screen\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_LocationSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            else if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::LocationSelectUnranked, messenger);


                mMessengerOpen = false;
            }
            else if (mStartMemCardFlow)
            {


                mStartMemCardFlow = false; mPreviousState = EPS_PrivateChallengeSelect; TransitionToMemcardState();
            }
            else if (mDestructiveActionConfirmed)
            {

                mDestructiveActionConfirmed = false; TriggerAutoSave();
            }
            else if (mAutoSaveComplete)
            {
                // Saved: create the private game at the selected location (challenge key).








                mAutoSaveComplete = false; BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE)); mStartPrivateGame = true; StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
                XCORE_ASSERT(playNow);
                playNow->DoPlayNow(Net::GetNetChallengeType(onlineBackEnd->GetEventType()), onlineBackEnd->GetChallengeKey(mSelectedIndex), true, false, NULL, false);
                TransitionToSubState(&StateSmartPhone::PlayNowState, playNow);
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;
                // Leaving the current game: confirm first.
                static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick))->OpenConfirmDestructiveActionPopup();
            }
            else if (mGoBack)
            {
                // Back to the event.



                mGoBack = false; TransitionTo(&StateSmartPhone::EventTypeSelect);
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::LocationSelectUnranked, profile);
                }
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;
    }





}

/**
  \brief Free skate: the location; selecting opens the public/private choice popup, the choice asks to confirm
         leaving the current game; after the auto save, finds or creates a free skate game at the location.
  \param event  The flow event.
*/
// 0x82C9FF80
#line 4328
void StateSmartPhone::LocationSelectFreeskate(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Location selection screen\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_LocationSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            else if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::LocationSelectFreeskate, messenger);


                mMessengerOpen = false;
            }
            else if (mStartMemCardFlow)
            {


                mStartMemCardFlow = false; mPreviousState = EPS_FreeSkateSelect; TransitionToMemcardState();
            }
            else if (mFreeSkateType != eFTS_NONE)
            {
                // Public or private chosen: confirm leaving the current game.
                mFreeSkateType = eFTS_NONE; static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick))->OpenConfirmDestructiveActionPopup();
            }
            else if (mDestructiveActionConfirmed)
            {

                mDestructiveActionConfirmed = false; TriggerAutoSave();
            }
            else if (mAutoSaveComplete)
            {
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));

                mAutoSaveComplete = false; XCORE_ASSERT(mSelectedIndex < onlineBackEnd->GetNumChallengeKeys());



                StateOnlinePlayNow *playNow = GetState<StateOnlinePlayNow>();
                XCORE_ASSERT(playNow);
                playNow->DoPlayNow(Net::GetNetChallengeType(Challenge::eChallengeTypes_OnlineFreeSkate), onlineBackEnd->GetChallengeKey(mSelectedIndex), mStartPrivateGame, false, NULL, false);
                TransitionToSubState(&StateSmartPhone::PlayNowState, playNow);
            }
            else if (mSelectionPending)
            {
                // A location: public or private?


                mSelectionPending = false; StatePrintHelper(this).Print("Freeskate selected\n");
                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                be_sk->OpenStartFreeskatePopup();
            }
            else if (mGoBack)
            {
                // Back to the match type.



                mGoBack = false; TransitionTo(&StateSmartPhone::MatchTypeSelect);
            }
            else if (mViewProfileFromGuide)
            {

                mViewProfileFromGuide = false; StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::LocationSelectFreeskate, profile);
                }
            }
            break;

        case Event_RequestExit:


            TransitionToExit();
            break;
    }






}


/**
  \brief Custom match page of an online game: picks the event type (trick, race, ...) of a new challenge; the
         choice opens OnlineGameChallengeLocationSelect.
  \param event  The state event.
*/
// 0x82CA3508
#line 4453
void StateSmartPhone::OnlineGameNewChallengeSelect(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Event type selection screen from online game\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetOnlineChallengeType(BE::eONLINE_ALL);


            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_EventSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            else if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::OnlineGameNewChallengeSelect, messenger);


                mMessengerOpen = false;
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;
                TransitionTo(&StateSmartPhone::OnlineGameChallengeLocationSelect);
            }
            if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::OnlineGame);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::OnlineGameNewChallengeSelect, profile);
                }
            }
            break;
        }

        case Event_RequestExit:


            TransitionToExit();
            break;

        default:
            break;
    }


}

/**
  \brief Custom match page of an online game: picks the location of the new challenge; the choice asks to
         change the game (OpenChangeUnrankedGamePopup) and, confirmed, sends MESSAGE_ChangeChallenge and
         closes the smartphone.
  \param event  The state event.
*/
// 0x82CA0518
#line 4541
void StateSmartPhone::OnlineGameChallengeLocationSelect(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Location selection screen from online game event selection screen\n");









            LoadScreen(eSMARTPHONE_SCREEN_LocationSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::OnlineGameChallengeLocationSelect, messenger);


                mMessengerOpen = false;
            }
            if (mDestructiveActionConfirmed)
            {
                // The change was confirmed: the online game switches to the chosen challenge (the key of the
                // selected location).
                mDestructiveActionConfirmed = false;

                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                Net::ChallengeType netType = Net::GetNetChallengeType(onlineBackEnd->GetEventType());
                unsigned __int64 challengeKey = onlineBackEnd->GetChallengeKey(mSelectedIndex);
                StatePrintHelper(this).Print("New Challenge Selected. NetType: %d, Key: %d", netType, challengeKey);

                mStartPrivateGame = true;

                GetManager().SendMessage(new (kMemCategory_System, "FlowMessage", 0) StateMessage_ChangeChallenge(netType, challengeKey));
                OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;

                StatePrintHelper(this).Print("New online game location selected\n");

                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                be_sk->OpenChangeUnrankedGamePopup();
            }
            if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::OnlineGameNewChallengeSelect);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::OnlineGameChallengeLocationSelect, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Custom match page of an online game: picks a location for the game's current challenge type (from the
         game's challenge type attribute); the choice asks to change the game and, confirmed, sends
         MESSAGE_ChangeChallenge and closes the smartphone.
  \param event  The state event.
*/
// 0x82CA09C8
#line 4649
void StateSmartPhone::OnlineGameLocationSelect(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Location selection screen from online game\n");

                // The page lists the locations of the game's current challenge type.
            Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
            Challenge::eChallengeTypes eventType = Net::GetSk8ChallengeType(challengeType);
            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetEventType(eventType);









            LoadScreen(eSMARTPHONE_SCREEN_LocationSelect, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::OnlineGameLocationSelect, messenger);


                mMessengerOpen = false;
            }
            if (mDestructiveActionConfirmed)
            {
                // The change was confirmed: the online game switches to the chosen challenge (the key of the
                // selected location).
                mDestructiveActionConfirmed = false;

                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                Net::ChallengeType netType = Net::GetNetChallengeType(onlineBackEnd->GetEventType());
                unsigned __int64 challengeKey = onlineBackEnd->GetChallengeKey(mSelectedIndex);
                StatePrintHelper(this).Print("New Challenge Selected. NetType: %d, Key: %d", netType, challengeKey);

                mStartPrivateGame = true;

                GetManager().SendMessage(new (kMemCategory_System, "FlowMessage", 0) StateMessage_ChangeChallenge(netType, challengeKey));
                OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;

                StatePrintHelper(this).Print("New online game location selected\n");

                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                be_sk->OpenChangeUnrankedGamePopup();
            }
            if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::OnlineGame);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::OnlineGameLocationSelect, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Play history page (ranked or unranked games): StatePlayHistory fills it; leaving it goes back to the
         challenge type page.
  \param event  The state event.
*/
// 0x82C66800
#line 4765
void StateSmartPhone::PlayHistory(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering play history screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_PlayHistory, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                TransitionTo(&StateSmartPhone::ChallengeTypeSelect);
            }
            break;

        case Event_RequestExit:






            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Community page of the smartphone's online menu: footage (browse community media, if the user may view
         player-created content), Skate TV, leaderboards or the player's own profile.
  \param event  The state event.
*/
// 0x82CA5550
#line 4815
void StateSmartPhone::CommunityHome(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Community screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_CommunityHome, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::CommunityHome, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    switch (mSelectedIndex)
                    {
                        case eCHPO_FOOTAGE:
                        {
                            // Player-created content may be blocked for this user (Xbox Live settings).
                            if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), false))
                            {



                                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                                be_sk->OpenCannotViewContentPopup();
                            }
                            else
                            {
                                TransitionTo(&StateSmartPhone::BrowseCommunityMedia);
                            }


                            break;
                        }
                        case eCHPO_TV:
                            TransitionTo(&StateSmartPhone::SkateTV);

                            break;

                        case eCHPO_LEADERBOARD:
                            TransitionTo(&StateSmartPhone::LeaderboardHome);

                            break;
                        case eCHPO_MY_PROFILE:
                        {
                            StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                            XCORE_ASSERT(profile);
                            if (profile->DoProfile(Net::GetLocalPeerID(), Net::GetLocalUserName(), false, false))
                            {
                                TransitionToSubState(&StateSmartPhone::MyProfile, profile);
                            }


                            break;
                        }
                        default: XCORE_ASSERT_MSG(false, "Unknown Community Homepage Option selected");
                            break;
                    }
                }
            }
            if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::SmartPhoneOnline);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::CommunityHome, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Community footage page: offers the highest rated, most popular and most recent videos and photos, each
         with the top entry's thumbnail (six transactions started on the first update), and opens the chosen
         list (CommunityVideos or CommunityPhotos).
  \param event  The state event.
*/
// 0x82CA5A48
#line 4950
void StateSmartPhone::BrowseCommunityMedia(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

            be_sk->GetSkateReelManager()->Reset();
            be_sk->GetSkateReelManager()->SetBCMediaOpen(true);

            // The next update requests the thumbnails of the six lists.
            mBrowseCommunitySelectionScreen = true;
            StatePrintHelper(this).Print("Entering Browse Community Media screen\n");



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_BrowseCommunityMedia, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {

                TransitionTo(&StateSmartPhone::BrowseCommunityMedia);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::BrowseCommunityMedia, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
                mBrowsingCommunityMedia = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    switch (mSelectedIndex)
                    {
                        case eCFSO_VIDEOS1:
                        case eCFSO_VIDEOS2:
                        case eCFSO_VIDEOS3:

                            TransitionTo(&StateSmartPhone::CommunityVideos);
                            break;

                        case eCFSO_PHOTOS1:
                        case eCFSO_PHOTOS2:
                        case eCFSO_PHOTOS3:

                            TransitionTo(&StateSmartPhone::CommunityPhotos);
                            break;

                        default:
                            XCORE_ASSERT_MSG(false, "Unknown Community Media Option selected");
                            break;
                    }
                }
            }
            if (mBrowseCommunitySelectionScreen)
            {
                mBrowseCommunitySelectionScreen = false;
                Net::Ptr<Net::ITransaction> topRatedVideos = new ("Transaction_GetTopNRatedBlobs") Net::Transaction_GetTopNRatedBlobs(Net::CT_Video, 5);
                mReelTRReplayTransactionId = TheNetwork::Get().StartTransaction(topRatedVideos, this);
                Net::Ptr<Net::ITransaction> topRatedPhotos = new ("Transaction_GetTopNRatedBlobs") Net::Transaction_GetTopNRatedBlobs(Net::CT_ScreenShot, 5);
                mReelTRPhotoTransactionId = TheNetwork::Get().StartTransaction(topRatedPhotos, this);
                Net::Ptr<Net::ITransaction> mostPopularVideos = new ("Transaction_GetMostPopularNBlobs") Net::Transaction_GetTopNDownloadedBlobs(Net::CT_Video, 5);
                mReelTDReplayTransactionId = TheNetwork::Get().StartTransaction(mostPopularVideos, this);
                Net::Ptr<Net::ITransaction> mostPopularPhotos = new ("Transaction_GetMostPopularNBlobs") Net::Transaction_GetTopNDownloadedBlobs(Net::CT_ScreenShot, 5);
                mReelTDPhotoTransactionId = TheNetwork::Get().StartTransaction(mostPopularPhotos, this);
                Net::Ptr<Net::ITransaction> newestVideos = new ("Transaction_ListNewestContentBlobs") Net::Transaction_ListNewestContentBlobs(Net::CT_Video, 5);
                mReelMRReplayTransactionId = TheNetwork::Get().StartTransaction(newestVideos, this);
                Net::Ptr<Net::ITransaction> newestPhotos = new ("Transaction_ListNewestContentBlobs") Net::Transaction_ListNewestContentBlobs(Net::CT_ScreenShot, 5);
                mReelMRPhotoTransactionId = TheNetwork::Get().StartTransaction(newestPhotos, this);
            }
            if (mGoBack)
            {
                mGoBack = false;

                TransitionTo(&StateSmartPhone::CommunityHome);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::BrowseCommunityMedia, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Community videos page: lists the videos of the browsing state chosen on the footage page (highest
         rated, most popular or most recent); a video can be played (StateOnlineMovie) or downloaded
         (StateOnlineDownload), rated, or its uploader's profile opened. The option button switches to the
         photos of the same list.
  \param event  The state event.
*/
// 0x82CA4338
#line 5088
void StateSmartPhone::CommunityVideos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Community Videos screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_CommunityVideos, false);

            // Request the list (the video variant of the browsing state; a photo state switches to it).

            mCurrentContentType = Net::CT_Video;
            switch (be_sk->GetCurrentBrowsingState())
            {
                case BackEndState_Sidekick::eBrowse_HIGHEST_RATED_VIDEOS:
                case BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS:
                {
                    StatePrintHelper(this).Print("Requesting Top Rated Videos\n");
                    Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetTopNRatedBlobs") Net::Transaction_GetTopNRatedBlobs(Net::CT_Video, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(transaction, this);
                    be_sk->SetSidekickCategoryText("ID_SIDEKICK_MEDIABROWSER_HIGHEST_RATED_FOOTAGE");
                    be_sk->SetCurrentBrowsingState(BackEndState_Sidekick::eBrowse_HIGHEST_RATED_VIDEOS);
                    break;
                }
                case BackEndState_Sidekick::eBrowse_MOST_POPULAR_VIDEOS:
                case BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS:
                {
                    StatePrintHelper(this).Print("Requesting Top Downloaded Videos\n");
                    Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetMostPopularNBlobs") Net::Transaction_GetTopNDownloadedBlobs(Net::CT_Video, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(transaction, this);
                    be_sk->SetSidekickCategoryText("ID_SIDEKICK_MEDIABROWSER_MOST_POPULAR_FOOTAGE");
                    be_sk->SetCurrentBrowsingState(BackEndState_Sidekick::eBrowse_MOST_POPULAR_VIDEOS);
                    break;
                }
                case BackEndState_Sidekick::eBrowse_MOST_RECENT_VIDEOS:
                case BackEndState_Sidekick::eBrowse_MOST_RECENT_PHOTOS:
                {
                    StatePrintHelper(this).Print("Requesting Top Recent Videos\n");
                    Net::Ptr<Net::ITransaction> transaction = new ("Transaction_ListNewestContentBlobs") Net::Transaction_ListNewestContentBlobs(Net::CT_Video, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(transaction, this);
                    be_sk->SetSidekickCategoryText("ID_SIDEKICK_MEDIABROWSER_MOST_RECENT_FOOTAGE");
                    be_sk->SetCurrentBrowsingState(BackEndState_Sidekick::eBrowse_MOST_RECENT_VIDEOS);
                    break;
                }
                default:
                    XCORE_ASSERT_MSG(false, "Invalid browsing state %d\n", be_sk->GetCurrentBrowsingState());
                    break;
            }

            mOptionPressed = false;
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {

                TransitionTo(&StateSmartPhone::CommunityVideos);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::CommunityVideos, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }

            // A selected video is handled through mStartThumbnailDownload / mStartVideoDownload (OnEvent).





            if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::BrowseCommunityMedia);
            }
            if (mViewProfile)
            {
                mViewProfile = false;
                BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);
                if (profile->DoProfile(mUserId, mProfileName, true, false))
                {
                    TransitionToSubState(&StateSmartPhone::ProfileOpenFromOnline, profile);
                }
            }

            if (mOptionPressed)
            {
                mOptionPressed = false;
                TransitionTo(&StateSmartPhone::CommunityPhotos);
            }
            if (mStartThumbnailDownload)
            {
                mFromOnline = false;
                mStartThumbnailDownload = false;
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                int selectedIndex = be_sk->GetMediaSelectedIndex();

                Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetContentBlob") Net::Transaction_GetContentBlob(be_sk->GetServerMediaThumbnailBlobID(selectedIndex));
                mGetVideoThumbnailBlobTransactionId = TheNetwork::Get().StartTransaction(transaction, this);
            }
            if (mStartVideoDownload)     // cleared by ViewVideos / DownloadingMediaState
            {
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));

                // Play the video (StateOnlineMovie streams it) or download it to save it.
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                if (onlineBackEnd->GetDownloadedVideoMode() == BE::eOVM_VIEW)
                {

                    mPreviousState = EPS_CommunityVideo;
                    StateOnlineMovie *movie = GetState<StateOnlineMovie>();
                    if (be_sk->GetServerMediaBlobID(be_sk->GetMediaSelectedIndex()) != Net::INVALID_BLOBID)
                    {
                        movie->DoMovieView(be_sk->GetServerMediaBlobID(be_sk->GetMediaSelectedIndex()));
                        TransitionToSubState(&StateSmartPhone::ViewVideos, movie);
                    }
                }
                else
                {
                    XCORE_PRINT("FE", "Downloading Video with Blob ID %d:", be_sk->GetServerMediaBlobID(be_sk->GetMediaSelectedIndex()));
                    StateOnlineDownload *download = GetState<StateOnlineDownload>();
                    download->DoFileDownload(be_sk->GetServerMediaBlobID(be_sk->GetMediaSelectedIndex()), onlineBackEnd->GetDownloadedVideo());
                    TransitionToSubState(&StateSmartPhone::DownloadingMediaState, download);
                }
            }

            if (mRating)
            {
                mRating = false;
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                int selectedIndex = be_sk->GetMediaSelectedIndex();

                BackEndState_SidekickVideo *be_skv = static_cast<BackEndState_SidekickVideo *>(be.GetBackEndState(FE::eSk8HUDState_SidekickVideo));
                Net::Ptr<Net::ITransaction> transaction = new ("Transaction_RateBlob") Net::Transaction_RateBlob(be_sk->GetServerMediaBlobID(selectedIndex), be_skv->GetVideoRating());
                mTopReplayTransactionId = TheNetwork::Get().StartTransaction(transaction, this);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::CommunityVideos, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:
            // The list request is no longer wanted.
            TheNetwork::Get().CancelTransaction(mTopPhotoTransactionId);
            break;
        default:
            break;
    }
}

/**
  \brief Community photos page: lists the photos of the browsing state chosen on the footage page (highest
         rated, most popular or most recent); a photo can be downloaded (StateOnlineDownload, then saved on
         the memory card), or its uploader's profile opened. The option button switches to the videos of the
         same list.
  \param event  The state event.
*/
// 0x82CA6250
#line 5296
void StateSmartPhone::CommunityPhotos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Community Photos screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);




            be_sk->SetIsRoot(false);
            mCurrentContentType = Net::CT_ScreenShot;
            LoadScreen(eSMARTPHONE_SCREEN_CommunityPhotos, false);

            // Request the list (the photo variant of the browsing state; a video state switches to it).
            switch (be_sk->GetCurrentBrowsingState())
            {
                case BackEndState_Sidekick::eBrowse_HIGHEST_RATED_VIDEOS:
                case BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS:
                {
                    StatePrintHelper(this).Print("Requesting Top Rated Photos\n");
                    Net::Ptr<Net::ITransaction> queryTrans = new ("Transaction_GetTopNRatedBlobs") Net::Transaction_GetTopNRatedBlobs(Net::CT_ScreenShot, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(queryTrans, this);
                    be_sk->SetCurrentBrowsingState(BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS);
                    be_sk->SetSidekickCategoryText("ID_SIDEKICK_MEDIABROWSER_HIGHEST_RATED_PHOTOS");
                    break;
                }
                case BackEndState_Sidekick::eBrowse_MOST_POPULAR_VIDEOS:
                case BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS:
                {
                    StatePrintHelper(this).Print("Requesting Top Downloaded Photos\n");
                    Net::Ptr<Net::ITransaction> queryTrans = new ("Transaction_GetMostPopularNBlobs") Net::Transaction_GetTopNDownloadedBlobs(Net::CT_ScreenShot, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(queryTrans, this);
                    be_sk->SetCurrentBrowsingState(BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS);
                    be_sk->SetSidekickCategoryText("ID_SIDEKICK_MEDIABROWSER_MOST_POPULAR_PHOTOS");
                    break;
                }
                case BackEndState_Sidekick::eBrowse_MOST_RECENT_VIDEOS:
                case BackEndState_Sidekick::eBrowse_MOST_RECENT_PHOTOS:
                {
                    StatePrintHelper(this).Print("Requesting Top Recent Photos\n");
                    Net::Ptr<Net::ITransaction> queryTrans = new ("Transaction_ListNewestContentBlobs") Net::Transaction_ListNewestContentBlobs(Net::CT_ScreenShot, NUM_MEDIA_TO_GET);
                    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(queryTrans, this);
                    be_sk->SetCurrentBrowsingState(BackEndState_Sidekick::eBrowse_MOST_RECENT_PHOTOS);
                    be_sk->SetSidekickCategoryText("ID_SIDEKICK_MEDIABROWSER_MOST_RECENT_PHOTOS");
                    break;
                }
                default:
                    XCORE_ASSERT_MSG(false, "Invalid browsing state %d\n", be_sk->GetCurrentBrowsingState());
                    break;
            }
            mOptionPressed = false;
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {

                TransitionTo(&StateSmartPhone::CommunityPhotos);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::CommunityPhotos, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }

            // A selected photo is handled through mStartPhotoDownload (OnEvent).


            if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::BrowseCommunityMedia);
            }
            if (mStartPhotoDownload)
            {
                // Download the selected photo (LoadCommunityMedia put the list's blobs in mPhotoSlots); the
                // memory card save follows.
                mStartPhotoDownload = false;
                mPreviousState = EPS_CommunityPhoto;
                mFromOnline = true;
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                StateOnlineDownload *download = GetState<StateOnlineDownload>();
                XCORE_ASSERT(download);

                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                int selectedIndex = be_sk->GetMediaSelectedIndex();


                XCORE_PRINT("FE", "Downloading Photo with Blob ID %d:", mPhotoSlots[selectedIndex].blobId);
                download->DoFileDownload(mPhotoSlots[selectedIndex].blobId, onlineBackEnd->GetDownloadedPhoto());
                TransitionToSubState(&StateSmartPhone::DownloadingMediaState, download);
            }
            if (mShowMaxDownloadedPhotoPopup)
            {
                mShowMaxDownloadedPhotoPopup = false;
                TheFrontEndManager::Get().OpenPopup(FE::eSk8FEPopup_Media_DLPhotoMediaAtMax);
            }
            if (mShowMaxDownloadedFootagePopup)
            {
                mShowMaxDownloadedFootagePopup = false;
                TheFrontEndManager::Get().OpenPopup(FE::eSk8FEPopup_Media_DLVideoMediaAtMax);
            }
            if (mStartMemCardFlow)
            {
                mStartMemCardFlow = false;
                mPreviousState = EPS_CommunityPhoto;
                TransitionToMemcardState();
            }
            if (mViewProfile)
            {
                mViewProfile = false;
                BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);
                if (profile->DoProfile(mUserId, mProfileName, true, false))
                {
                    TransitionToSubState(&StateSmartPhone::ProfileOpenFromOnline, profile);
                }
            }

            if (mOptionPressed)
            {
                mOptionPressed = false;
                TransitionTo(&StateSmartPhone::CommunityVideos);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::CommunityPhotos, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:
            // The list request is no longer wanted.
            TheNetwork::Get().CancelTransaction(mTopPhotoTransactionId);
            break;
        default:
            break;
    }
}

/**
  \brief Leaderboards page of the community menu: the overall, trick and race leaderboards (top 50 first) run
         in StateOnlineLeaderboard, the own-the-spot leaderboards in its OTS mode.
  \param event  The state event.
*/
// 0x82CA4EB0
#line 5487
void StateSmartPhone::LeaderboardHome(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Leaderboard Home screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_LeaderboardHome, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::LeaderboardHome, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
                if (mSmartPhoneState == BackEndState_Sidekick::eSidekick_Online)
                {
                    switch (mSelectedIndex)
                    {
                        case eCLSO_OVERALL:
                        {
                            StatePrintHelper(this).Print("Setting leaderboard state\n");
                            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                            XCORE_ASSERT(be_sk);

                            FE::LeaderboardManager &leaderboardMan = be_sk->GetLeaderboardManager();
                            leaderboardMan.SetMode(FE::eLBFILTER_TOP50);
                            leaderboardMan.SetType(FE::eLBTYPE_OVERALL);

                            StatePrintHelper(this).Print("Opening Leaderboard\n");
                            StateOnlineLeaderboard *leaderboard = GetState<StateOnlineLeaderboard>();
                            XCORE_ASSERT(leaderboard);
                            leaderboard->DoLeaderboard();
                            TransitionToSubState(&StateSmartPhone::Leaderboard, leaderboard);
                            break;
                        }
                        case eCLSO_TRICK:
                        {
                            StatePrintHelper(this).Print("Setting leaderboard state\n");
                            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                            XCORE_ASSERT(be_sk);

                            FE::LeaderboardManager &leaderboardMan = be_sk->GetLeaderboardManager();
                            leaderboardMan.SetMode(FE::eLBFILTER_TOP50);
                            leaderboardMan.SetType(FE::eLBTYPE_OVERALL_TRICK);

                            StatePrintHelper(this).Print("Opening Leaderboard\n");
                            StateOnlineLeaderboard *leaderboard = GetState<StateOnlineLeaderboard>();
                            XCORE_ASSERT(leaderboard);
                            leaderboard->DoLeaderboard();
                            TransitionToSubState(&StateSmartPhone::Leaderboard, leaderboard);
                            break;
                        }
                        case eCLSO_RACE:
                        {
                            StatePrintHelper(this).Print("Setting leaderboard state\n");
                            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                            XCORE_ASSERT(be_sk);

                            FE::LeaderboardManager &leaderboardMan = be_sk->GetLeaderboardManager();
                            leaderboardMan.SetMode(FE::eLBFILTER_TOP50);
                            leaderboardMan.SetType(FE::eLBTYPE_OVERALL_RACE);

                            StatePrintHelper(this).Print("Opening Leaderboard\n");
                            StateOnlineLeaderboard *leaderboard = GetState<StateOnlineLeaderboard>();
                            XCORE_ASSERT(leaderboard);
                            leaderboard->DoLeaderboard();
                            TransitionToSubState(&StateSmartPhone::Leaderboard, leaderboard);
                            break;
                        }
                        case eCLSO_OTS:
                        {
                            StateOnlineLeaderboard *ots = GetState<StateOnlineLeaderboard>();
                            XCORE_ASSERT(ots);
                            ots->DoOTS();
                            TransitionToSubState(&StateSmartPhone::OTSLeaderboard, ots);
                            break;
                        }
                        default:
                            XCORE_ASSERT_MSG(false, "Unknown Leaderboard Option selected");
                            break;
                    }
                }
            }
            if (mGoBack)
            {

                mGoBack = false;
                TransitionTo(&StateSmartPhone::CommunityHome);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::LeaderboardHome, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Waits while StateOnlineLeaderboard shows an overall, trick or race leaderboard; back to the leaderboards
         page afterwards.
  \param event  The state event.
*/
// 0x82C66950
#line 5645
void StateSmartPhone::Leaderboard(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Leaderboard screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_Leaderboard, false);
            break;
        }

        case Event_SubstateExit:
            StatePrintHelper(this).Print("INFO: Leaderboard Event_SubstateExit\n");
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                TransitionTo(&StateSmartPhone::LeaderboardHome);
            }
            break;

        case Event_RequestExit:






            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Waits while StateOnlineLeaderboard shows the own-the-spot leaderboards (no challenge chosen yet); back
         to the leaderboards page afterwards.
  \param event  The state event.
*/
// 0x82C66AB8
#line 5696
void StateSmartPhone::OTSLeaderboard(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter OTSLeaderboard\n");
            mOTSChallengeKey = (unsigned __int64)-1;   // no spot chosen


            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_OTSLeaderboard, false);
            break;
        }

        case Event_SubstateExit:
            TransitionTo(&StateSmartPhone::LeaderboardHome);
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit OTSLeaderboard\n");
            break;
    }

}

/**
  \brief Waits while StateOnlineProfile shows the player's own profile; back to the community page (menu
         reset) afterwards.
  \param event  The state event.
*/
// 0x82C59368
#line 5740
void StateSmartPhone::MyProfile(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering My Profile\n");

            BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_PERSONAL);



            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);

            be_sk->SetIsRoot(false);
            break;
        }

        case Event_SubstateExit:
        {



            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);

                be_sk->ResetCommunityMenu();
                TransitionTo(&StateSmartPhone::CommunityHome);
            }
            break;
        }

        case Event_RequestExit:





            TransitionToExit();
    }
}

/**
  \brief Waits while StateOnlineProfile shows the profile of a player picked on the home page news; back to the
         news page (thumbnails reloaded) afterwards.
  \param event  The state event.
*/
// 0x82C594F0
#line 5800
void StateSmartPhone::HomepageNewsProfile(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering Homepage News Profile\n");

            BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);
            break;

        case Event_SubstateExit:
        {
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            else
            {
                StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                XCORE_ASSERT(be_sk);
                FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->GetThumbnails();
                TransitionTo(&StateSmartPhone::HomepageNews);
            }
            break;
        }

        case Event_RequestExit:





            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Shows the online announcements in the terms of service screen (pushed again whenever it was closed);
         back to the news page once mAnnouncementsOpen is cleared (or the connection is lost).
  \param event  The state event.
*/
// 0x82C59650
#line 5849
void StateSmartPhone::AnnouncementsOpen(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Entering Announcements screen\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetTOSState(BE::eTOS_ANNOUNCEMENTS);
            break;

        case Event_Update:
        {




            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(be.GetBackEndState(FE::eSk8HUDState_TermsOfService));
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                mAnnouncementsOpen = false;
            }
            if (!mAnnouncementsOpen)
            {
                TransitionTo(&StateSmartPhone::HomepageNews);
            }
            else if (be_tos->GetTOSClosed())
            {
                sBEStateInfo beInfo;
                beInfo.mbKeepPrevious = true;
                beInfo.mbKeepPreviousVisible = true;
                be.PushState(FE::eSk8HUDState_TermsOfService, beInfo);    // show the announcements again
            }
            if (mGoBack)
            {
                mGoBack = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            if (be.GetState() == FE::eSk8HUDState_TermsOfService)
            {
                be.PopState();
            }
            break;
        }
    }

}

/**
  \brief Waits while SkateOnlineSkateTV finds a game to watch; back to the Skate TV page afterwards (the root
         screen when the connection is gone). Choices made meanwhile are dropped.
  \param event  The state event.
*/
// 0x82C7A500
#line 5915
void StateSmartPhone::FindGameForSkateTV(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: enter FindGameForSkateTV\n");
            break;

        case Event_SubstateExit:

            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                TransitionTo(&StateSmartPhone::SkateTV);
            }
            else
            {
                TransitionToRootScreen();
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            if (mMessengerOpen)
            {
                mMessengerOpen = false;
            }
            if (mDestructiveActionConfirmed)
            {
                mDestructiveActionConfirmed = false;
                TriggerAutoSave();
            }
            if (mGoBack)
            {
                mGoBack = false;
            }
            break;

        case Event_RequestExit:





            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone:: exit FindGameForSkateTV\n");
            break;
        default:
            break;
    }
}

/**
  \brief Skate TV page: picks a channel (top ranked, most popular, ranked, unranked or freeskate games); once the
         destructive action popup is confirmed the game is auto-saved, then SkateOnlineSkateTV finds a game of
         that channel to watch (FindGameForSkateTV waits for it).
  \param event  The state event.
*/
// 0x82CA0EB0
#line 5972
void StateSmartPhone::SkateTV(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Skate TV\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(false);
            LoadScreen(eSMARTPHONE_SCREEN_SkateTV, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the offline page once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::SkateTV, messenger);


                mMessengerOpen = false;
            }
            else if (mStartMemCardFlow)
            {
                mStartMemCardFlow = false;
                mPreviousState = EPS_SkateTV;
                TransitionToMemcardState();
            }
            if (mDestructiveActionConfirmed)
            {
                mDestructiveActionConfirmed = false;
                TriggerAutoSave();     // the watch starts once the save is done
            }
            else if (mAutoSaveComplete)
            {
                mAutoSaveComplete = false;
                SkateOnlineSkateTV *skateTV = GetState<SkateOnlineSkateTV>();
                XCORE_ASSERT(skateTV);
                skateTV->DoFindAndWatchGame(mSkateTVFilter);

                TransitionToSubState(&StateSmartPhone::FindGameForSkateTV, skateTV);
            }
            if (mSelectionPending)
            {
                // The chosen channel; watching it ends the current game, so the player confirms first
                // (ProcessDestructiveAction).







                mSelectionPending = false;
                switch (mSelectedIndex)
                {
                    case 0:
                        // Top ranked games.


                        mSkateTVFilter = Net::SMF_TOPRANK;

                        break;
                    case 1:
                        // Most popular games.



                        mSkateTVFilter = Net::SMF_MOST_POPULAR;

                        break;
                    case 2:
                        // Ranked games.



                        mSkateTVFilter = Net::SMF_RANKED;

                        break;
                    case 3:
                        // Unranked games.



                        mSkateTVFilter = Net::SMF_UNRANKED;

                        break;
                    case 4:
                        // Freeskate games.
                        mSkateTVFilter = Net::SMF_FREESKATE;

                        break;
                    default:
                        XCORE_ASSERT_MSG(false, "Invalid channel selected for Skate TV!\n");
                        break;
                }
                ProcessDestructiveAction();
            }
            if (mGoBack)
            {
                mGoBack = false;

                TransitionTo(&StateSmartPhone::CommunityHome);
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::SkateTV, profile);
                }
            }
            break;
        }

        case Event_RequestExit:


            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Smartphone page during an online game: the host of a private unranked or freeskate game can start a
         challenge (enough players), convert the private session, or change the location or the challenge;
         back closes the smartphone.
  \param event  The state event.
*/
// 0x82CA3868
#line 6132
void StateSmartPhone::OnlineGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering In-Online-Game Sidekick\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(true);
            LoadScreen(eSMARTPHONE_SCREEN_OnlineGame, false);

            // The page lists the friends in the game.
            TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
            break;
        }

        case Event_SubstateExit:




            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                // Signed out: back to the idle smartphone once no sub state runs.
                if (GetSubState() == NULL)
                {

                    TransitionTo(&StateSmartPhone::SmartPhoneIdle);
                }
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::OnlineGame, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
                bool isHost = Net::IsHost();
                bool isPrivateGame = Net::IsLocalPlayerInPrivateGame();

                // Only the host of a private lobby game gets the host options.
                if (isHost && isPrivateGame && BE::OnlineBackEnd::GetIsLobbySkate())
                {
                    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                    BE::eOnlineGameType gameType = onlineBackEnd->GetOnlineGameType();

                    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);

                    if (gameType == BE::eONLINE_UNRANKED)
                    {


                        switch (mSelectedIndex)
                        {
                            case 0:
                            {
                                BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                                int numPlayers = players->GetNumPlayers();
                                if (numPlayers > 1 SK8_ONLINE(|| Sk8Online::HostStartsAlone()))   // PC: the host may start alone
                                {
                                    SK8_ONLINE(if (!Sk8Online::PhoneStartEvent()))   // PC: a Spot Battle's start has Infinite Rounds
                                    be_sk->OpenStartOnlineChallengePopup();
                                }
                                else
                                {
                                    be_sk->OpenNeedMorePlayersPopup();
                                }

                                break;
                            }
                            case 1:

                                be_sk->OpenConvertPrivateSessionPopup();

                                break;
                            case 2:


                                TransitionTo(&StateSmartPhone::OnlineGameLocationSelect);

                                break;
                            case 3:


                                TransitionTo(&StateSmartPhone::OnlineGameNewChallengeSelect);

                                break;
                            default:
                                XCORE_ASSERT_MSG(false, "Invalid host option selected for unranked private challenge!\n");
                                break;
                        }
                    }
                    else if (gameType == BE::eONLINE_FREESKATE)
                    {
                        // The freeskate host options are the unranked ones without the challenge start.
                        switch (mSelectedIndex)
                        {
                            case 0:

                                be_sk->OpenConvertPrivateSessionPopup();

                                break;
                            case 1:


                                TransitionTo(&StateSmartPhone::OnlineGameLocationSelect);

                                break;
                            case 2:


                                TransitionTo(&StateSmartPhone::OnlineGameNewChallengeSelect);

                                break;
                            default:

                                XCORE_ASSERT_MSG(false, "Invalid host option selected for unranked private challenge!\n");
                        }
                    }
                    else
                        XCORE_ASSERT_MSG(false, "Host option selected for non-freeskate, non-unranked game type!\n");
                } SK8_ONLINE(else Sk8Online::PhoneEndChallenge();)   // PC: while the host's Spot Battle plays: End Challenge
            }

            if (mGoBack)
            {
                mGoBack = false;
                OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::OnlineGame, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Media page of the smartphone during an online game (nothing to choose there); back closes the
         smartphone. Losing the connection exits the state.
  \param event  The state event.
*/
// 0x82CA1380
#line 6314
void StateSmartPhone::MediaOnline(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering In-Online-Game Sidekick Media\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);



            be_sk->SetIsRoot(true);
            LoadScreen(eSMARTPHONE_SCREEN_MediaOnline, false);
            break;
        }

        case Event_Update:
        {




            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }
            if (mMessengerOpen)
            {
                StatePrintHelper(this).Print("Opening Messenger\n");
                StateMessenger *messenger = GetState<StateMessenger>();
                XCORE_ASSERT(messenger);
                messenger->DoMessenger();
                TransitionToSubState(&StateSmartPhone::MediaOnline, messenger);


                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            if (mGoBack)
            {
                mGoBack = false;
                OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::MediaOnline, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Incoming calls page (friend requests, game invites): the messenger opens it, or signs in first when
         offline (not when the page was opened from a progression call); back closes the smartphone.
  \param event  The state event.
*/
// 0x82CA1620
#line 6394
void StateSmartPhone::IncomingCalls(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Incoming Calls root screen\n");

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);


            be_sk->SetIsRoot(true);
            LoadScreen(eSMARTPHONE_SCREEN_IncomingCalls, false);
            break;
        }

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
            {
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            }
            break;

        case Event_Update:
        {
            if (mMessengerOpen)
            {
                if (!mFromProgression)
                {
                    // The messenger needs the connection: sign in first when offline.

                    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
                    {
                        StatePrintHelper(this).Print("Opening Messenger\n");
                        StateMessenger *messenger = GetState<StateMessenger>();
                        XCORE_ASSERT(messenger);
                        messenger->DoMessenger();
                        TransitionToSubState(&StateSmartPhone::IncomingCalls, messenger);
                    }
                    else
                    {
                        StatePrintHelper(this).Print("Signing in\n");
                        TransitionTo(&StateSmartPhone::ConnectOnline);
                    }
                }

                mMessengerOpen = false;
            }
            if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            if (mGoBack)
            {
                mGoBack = false;
                OnCloseSmartPhone();
                ExitSubStateAndTransitionToIdle();
            }
            else if (mViewProfileFromGuide)
            {
                mViewProfileFromGuide = false;
                StateOnlineProfile *profile = GetState<StateOnlineProfile>();
                XCORE_ASSERT(profile);

                if (profile->DoProfileFromGuide(mUserId, mProfileName, mGotoProfileFootage, false, false))
                {
                    TransitionToSubState(&StateSmartPhone::IncomingCalls, profile);
                }
            }
            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        default:
            break;
    }



}

/**
  \brief Shows a smartphone screen (gSmartphoneScreens) unless it is already the current one.
  \param screen       The screen.
  \param ignoreCheck  Load the screen even when it is the current one.
*/
// 0x82C59818
#line 6483
void StateSmartPhone::LoadScreen(eSmartphoneScreens screen, bool ignoreCheck)
{
    XCORE_ASSERT_MSG(screen < eSMARTPHONE_SCREEN_Count, "Screen out of range");

    if (mCurrentScreen != screen || ignoreCheck)
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
        be_sk->SwitchSidekickSubScreen(gSmartphoneScreens[screen]);

        mCurrentScreen = screen;
    }
}

/** \brief Goes back to the idle smartphone: a running sub state is asked to exit first (its exit then goes to
           SmartPhoneIdle, mIsExitSubStateAndTransitToIdle). */
// 0x82C373E8
#line 6497
void StateSmartPhone::ExitSubStateAndTransitionToIdle()
{
    if (GetSubState() != NULL)
    {
        mIsExitSubStateAndTransitToIdle = true;
        GetSubState()->RequestExit();
    }
    else
    {
        TransitionTo(&StateSmartPhone::SmartPhoneIdle);
    }
}

/** \brief Goes to the root page of the current smartphone mode (music, online, media or incoming calls); in an
           online game the online and media pages are the in-game ones. */
// 0x82CA8B88
#line 6510
void StateSmartPhone::TransitionToRootScreen()
{
    if (Net::IsInOnlineGame())
    {
        switch (mSmartPhoneState)
        {
            case BackEndState_Sidekick::eSidekick_Online:
                TransitionTo(&StateSmartPhone::OnlineGame);
                break;
            case BackEndState_Sidekick::eSidekick_Media:
                TransitionTo(&StateSmartPhone::MediaOnline);
                break;
            case BackEndState_Sidekick::eSidekick_Music:
                TransitionTo(&StateSmartPhone::MusicHome);
                break;
            case BackEndState_Sidekick::eSidekick_IncomingCall:
                TransitionTo(&StateSmartPhone::IncomingCalls);
                break;
            default:
                XCORE_ASSERT_MSG(false, "Unknown Smart phone state!");
                break;
        }
    }
    else
        switch (mSmartPhoneState)
        {
            case BackEndState_Sidekick::eSidekick_Music:
                TransitionTo(&StateSmartPhone::MusicHome);
                break;
            case BackEndState_Sidekick::eSidekick_Online:
                TransitionTo(&StateSmartPhone::SmartPhoneOnline);
                break;
            case BackEndState_Sidekick::eSidekick_Media:
                TransitionTo(&StateSmartPhone::MediaHome);
                break;
            case BackEndState_Sidekick::eSidekick_IncomingCall:
                TransitionTo(&StateSmartPhone::IncomingCalls);
                break;
            default:
                XCORE_ASSERT_MSG(false, "Unknown Smart phone state!");
                break;
        }
}

/** \brief Asks the player to confirm an action that ends the current game (the sidekick's confirm popup sets
           mDestructiveActionConfirmed). */
// 0x82C598C0
#line 6556
void StateSmartPhone::ProcessDestructiveAction()
{
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
    be_sk->OpenConfirmDestructiveActionPopup();
}

/** \brief Saves the single player game (profile auto save flow) before an online action; without a save to do,
           mAutoSaveComplete is set at once. */
// 0x82C74418
#line 6563
void StateSmartPhone::TriggerAutoSave()
{



    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer && static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->GetAutoSave())
    {
        Manager &flowMan = SK8App->GetFlowMan();
        StateMessage_Memcard_Start_Flow *startFlow = new (kMemCategory_BE, "FlowMessage", 0) StateMessage_Memcard_Start_Flow();
        startFlow->mEntryState = EA::Memcard::MEMCARD_AUTO_SAVE;
        startFlow->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
        flowMan.SendMessage(startFlow);
    }
    else
    {
        mAutoSaveComplete = true;
    }
}

/** \brief Opens the smartphone in online mode: pushes (or sets) the sidekick back-end state, shows the
           connection in the messenger bar, requests the friend list and sets the "in sidekick" presence. */
// 0x82C598F8
#line 6584
void StateSmartPhone::OnOpenSmartPhone()
{
    StatePrintHelper(this).Print("OnOpenSmartPhone, enter SmartPhone BE State in Online mode\n");


    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    be_sk->SetSidekickState(mSmartPhoneState);
    if (!TheBackEndStateManager::Instance().IsStateInStack(FE::eSk8HUDState_Sidekick))
    {
        if ((Net::IsInMainMenu() || Net::IsInOnlineGame()) && be.GetState() != FE::eSk8HUDState_Idle)
        {
            TheBackEndStateManager::Instance().SetState(FE::eSk8HUDState_Sidekick, -1);
        }
        else
        {
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Sidekick);
        }
    }

    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
    {

        be_sk->UpdateMessengerBar(BE::eONLINE_CONNECTED);

        // The messenger lists the friends.
        TheNetwork::Get().PostEvent(Net::InputEvent_GetFriendList());
    }





    else
    {
        be_sk->UpdateMessengerBar(BE::eONLINE_DISCONNECTED);
    }

    mPresenceHandler = Net::PushPresence("StateSmartPhone");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InSideKick);
    }
}

/** \brief Closes the smartphone: drops the presence, clears the messenger lists, pops (or replaces) the sidekick
           back-end state unless an online game is being entered, sends the progression "action done" message
           and resets the state. */
// 0x82C59B80
#line 6632
void StateSmartPhone::OnCloseSmartPhone()
{
    StatePrintHelper(this).Print("OnCloseSmartPhone\n");

    FE::FrontEndManager &feManager = TheFrontEndManager::Get();

    mPresenceHandler = NULL;



    StatePrintHelper(this).Print("Clearing messenger lists\n");
    FE::MessengerManager &messengerMan = feManager.GetMessengerManager();
    messengerMan.ClearMessengerLists();

    StatePrintHelper(this).Print("Closing SmartPhone\n");

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    if (!mIsEnteringOnlineGame)
    {
        // Close the backpack too when the smartphone was opened from it.
        if (mCloseBackpack && be.IsStateInStack(FE::eSk8HUDState_Backpack))
        {
            be.PopState(FE::eSk8HUDState_Backpack);
        }
        else
        {
            if (be.IsStateInStack(FE::eSk8HUDState_Sidekick))
            {
                if (Net::IsInMainMenu())
                {
                    // In the main menu the main menu state replaces the sidekick.
                    TheBackEndStateManager::Get().SetState(FE::eSk8HUDState_MainMenu, -1);
                }
                else
                {

                    be.PopState(FE::eSk8HUDState_Sidekick);
                }
            }
        }
    }

    cMsgProgressActionDone msgActionDone(6);    // progression: the smartphone action is done
    TheSimulation::Get().GetBroadcaster().SendMsg(msgActionDone);

    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));

    be_sk->SetIsIncomingCallFromProgression(false);
    Reset();
}

/**
  \brief Waits while StateMessenger runs; back to the online page (home page thumbnails reloaded) afterwards.
  \param event  The state event.
*/
// 0x82C59E20
#line 6685
void StateSmartPhone::MessengerOpen(EventType event)
{
    switch (event)
    {
        case Event_SubstateExit:
        {




            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
            XCORE_ASSERT(be_sk);
            FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
            XCORE_ASSERT(homepageman);
            homepageman->GetThumbnails();



            void (StateSmartPhone::*nextState)(EventType) = mIsExitSubStateAndTransitToIdle ? &StateSmartPhone::SmartPhoneIdle : &StateSmartPhone::SmartPhoneOnline;



            TransitionTo(nextState);
            break;
        }

        case Event_RequestExit:







            TransitionToExit();
            break;

        default:
            break;
    }


}

/**
  \brief Waits while the create-a-character flow runs; back to the idle smartphone afterwards.
  \param event  The state event.
*/
// 0x82CAB590
#line 6730
void StateSmartPhone::InCAC(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone::InCAC Enter (just waiting for CAC to finish now)\n");
            break;

        case Event_SubstateExit:

            StatePrintHelper(this).Print("FLOW: StateSmartPhone::InCAC substate exit\n");
            TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            break;

        case Event_RequestExit:







            TransitionToExit();
            break;

        default:
            break;
    }


}

/**
  \brief Requests the online progression (skill) of every friend in the friend list.
  \param myFriendListEvent  The friend list.
*/
// 0x82C66C28
#line 6763
void StateSmartPhone::GetFriendListSkill(const Sk8::Net::OutputEvent_FriendList &myFriendListEvent)
{
    __int64 userIds[Net::MAX_STATS_NUM_USERS];

    int numFriends = myFriendListEvent.mFriendList.size();
    XCORE_PRINT("FE", "Friends list received. Total %d friends\n", numFriends);

    for (int i = 0; i < numFriends; ++i)
    {
        userIds[i] = myFriendListEvent.mFriendList[i].userId;
    }




    if (numFriends > 0)
    {
        TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, numFriends));
    }
}

/**
  \brief Requests the online progression (skill) of a friend just added.
  \param data  The friend.
*/
// 0x82C66DE0
#line 6784
void StateSmartPhone::GetFriendAddedSkill(const Sk8::Net::NetUserData &data)
{
    __int64 userIds[Net::MAX_STATS_NUM_USERS];
    userIds[0] = data.userId;
    TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, 1));
}

/**
  \brief Requests the online progression (skill) of every player skating with the local player.
  \param skatersListEvent  The players.
*/
// 0x82C66E88
#line 6791
void StateSmartPhone::GetSkatingWithSkill(const Sk8::Net::OutputEvent_PlayersSkatingWith &skatersListEvent)
{
    __int64 userIds[Net::MAX_STATS_NUM_USERS];

    int numSkaters = skatersListEvent.mPlayerList.size();

    for (int i = 0; i < numSkaters; ++i)
    {
        userIds[i] = skatersListEvent.mPlayerList[i].userId;
    }




    if (numSkaters > 0)
    {
        TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, numSkaters));
    }
}

/**
  \brief Requests the online progression (skill) of a player who joined.
  \param data  The player.
*/
// 0x82C67008
#line 6811
void StateSmartPhone::GetPlayerJoinSkill(const Sk8::Net::NetUserData &data)
{
    __int64 userIds[Net::MAX_STATS_NUM_USERS];



    userIds[0] = data.userId;
    TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, 1));
}

/** \brief Reloads the online home page: resets the home page manager and its components, requests the best
           overall, race and trick skaters, the games accepting observers (Skate TV) and the top rated photo and
           videos. */
// 0x82C670B0
#line 6821
void StateSmartPhone::RefreshHomepage()
{
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    homepageman->Reset();

    for (int i = 0; i < eOHPNO_MAX; ++i)
    {
        mHomepageComponentReady[i] = false;
    }

    GetBestOverallSkater();
    GetBestRaceSkater();
    GetBestTrickSkater();
    TheNetwork::Get().PostEvent(Net::InputEvent_EnumGames(true, Net::GetAttributeName(Net::Attribute_AcceptObservers), "true"));


    Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetTopNRatedBlobs") Net::Transaction_GetTopNRatedBlobs(Net::CT_ScreenShot, 1);
    mTopPhotoTransactionId = TheNetwork::Get().StartTransaction(transaction1, this);
    Net::Ptr<Net::ITransaction> transaction2 = new ("Transaction_GetTopNRatedBlobs") Net::Transaction_GetTopNRatedBlobs(Net::CT_Video, 25);
    mTopReplayTransactionId = TheNetwork::Get().StartTransaction(transaction2, this);
}

/** \brief Requests the best online skater overall (rank 1 of the overall stats) for the home page. */
// 0x82C59F30
#line 6847
void StateSmartPhone::GetBestOverallSkater()
{
    Net::Ptr<Net::ITransaction> transaction1 = new ("Transaction_GetOverallStatsForTOPNUsers") Net::Transaction_GetOverallStatsForTopNUsers(1, 1);
    TheNetwork::Get().StartTransaction(transaction1, this);
}

/** \brief Requests the best online race skater (rank 1 of the race skill stats) for the home page. */
// 0x82C44D98
#line 6853
void StateSmartPhone::GetBestRaceSkater()
{
    Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForTopNUsers") Net::Transaction_GetSkillOverallStatsForTopNUsers(1, 1, Net::Skill_Race);
    TheNetwork::Get().StartTransaction(transaction, this);
}

/** \brief Requests the best online trick skater (rank 1 of the trick skill stats) for the home page. */
// 0x82C44F18
#line 6859
void StateSmartPhone::GetBestTrickSkater()
{
    Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetSkillOverallStatsForTopNUsers") Net::Transaction_GetSkillOverallStatsForTopNUsers(1, 1, Net::Skill_Trick);
    TheNetwork::Get().StartTransaction(transaction, this);
}

/** \brief Requests the local player's online profile and progression. */
// 0x82C67598
#line 6865
void StateSmartPhone::GetOnlineProgressionData()
{

    Net::Ptr<Net::ITransaction> profileTrans = new ("Transaction_GetUserProfile") Net::Transaction_GetUserProfile(Net::GetLocalPeerID());
    TheNetwork::Get().StartTransaction(profileTrans, this);

    __int64 userIds[Net::MAX_STATS_NUM_USERS];

    userIds[0] = Net::GetLocalPeerID();
    TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, 1));
}

/**
  \brief The location file name of a world file: its file name without directory and extension.
  \param locationFile  Receives the name.
  \param worldFile     The world file path.
*/
// 0x82C6D248
#line 6877
void StateSmartPhone::GenerateWorldFileName(eastl::basic_string<char,eastl::allocator> &locationFile, const char *worldFile)
{
    char tmp[256];



    strcpy(tmp, worldFile);


    char *extension = strrchr(tmp, '.');
    if (extension != NULL)
    {
        *extension = '\0';
    }


    const char *fileName = strrchr(tmp, '\\');
    if (fileName != NULL)
    {
        ++fileName;
    }
    else
    {
        fileName = tmp;
    }

    locationFile.sprintf("%s", fileName);
}

/** \brief Finds a location name (string pointer) equal to location. */
// 0x82C247B0
#line 6908
FindLocation::FindLocation(const char *location) : mLocation(location)
{
}

/** \brief Whether loc is the location looked for. */
// 0x82C45098
#line 6911
bool FindLocation::operator()(const eastl::basic_string<char,eastl::allocator> *loc) const
{
    return *loc == mLocation;
}

/**
  \brief Finds the world file whose location table lists the location of a challenge: every streamed world's
         .loc file is parsed until one does.
  \param challengeKey  The challenge (collection key).
  \param locationFile  Receives the world's location file name (GenerateWorldFileName).
  \return              Whether a world was found.
*/
// 0x82C6D300
#line 6920
bool StateSmartPhone::FindWorldForChallenge(unsigned __int64 challengeKey, eastl::basic_string<char,eastl::allocator> &locationFile)
{

    rw::core::filesys::DirectoryEntry directory_entry;
    directory_entry.OpenDirectory(kWorldStreamedFolder, "*.loc");

    Attrib::Gen::challenges challenge(challengeKey, 0);

    if (!challenge.IsValid())
    {
        return false;
    }



    bool found = false;
    while (directory_entry.IsValid() && !found)
    {
        char temp[256];
        rw::core::stdc::Snprintf(temp, sizeof(temp), "%s\\%s", kWorldStreamedFolder, directory_entry.GetName());

        eastl::vector<eastl::basic_string<char,eastl::allocator> *,eastl::allocator> locations;
        MenuUtil::cEnumTagParser<eastl::basic_string<char,eastl::allocator> > parser(temp, "LocationTable", "Location", locations);

        if (eastl::find_if(locations.begin(), locations.end(), FindLocation(challenge.Location().LocationName)) != locations.end())
        {

            GenerateWorldFileName(locationFile, directory_entry.GetName());
            StatePrintHelper(this).Print("Found world file %s for challenge %s\n", locationFile.c_str(), challenge.Name());
            found = true;
        }

        // The parser allocated the location names.
        eastl::for_each(locations.begin(), locations.end(), xcore::DeleteItem());
        directory_entry.GetNextFile();
    }
    return found;
}

/**
  \brief Shows the gamer card of a player picked on the home page, if the local user may view it.
  \param userId  The player.
*/
// 0x82C5A0D0
#line 6960
void StateSmartPhone::HandleHomepageViewGamerCard(__int64 userId)
{
    unsigned __int64 myXUID = Net::GetXUIDByUserId(userId);
    if (Net::CanUserViewGamercardForUser(Net::Xbox2_GetUserIndex(), &myXUID))
    {
        Net::PlatformData platData;
        platData.xuid = myXUID;     // isValid stays false (binary)
        TheNetwork::Get().PostEvent(Net::InputEvent_ShowGamerCard(platData));
    }
    else
    {
        StateManagerBackEnd &be = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
        be_sk->OpenCannotViewGamerCardForUserPopup();
    }
}

/**
  \brief Network messages: a game host's kick request shows the matching kick error (once).
  \param msg    The message.
  \param srcId  The sender.
*/
// 0x82C450B0
#line 6978
void StateSmartPhone::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId)
{
    if (msg->GetType() == Net::MT_GameRequest)
    {


        StatePrintHelper(this).Print("INFO:: StateSmartPhone::OnMessage MT_GameRequest \n");
        Net::Ptr<Net::Message_GameRequest> ptr = Net::Message_GameRequest::PtrCast(msg);

        if (ptr->mRequest == Net::Request_KickPlayer && !mIsKicked)
        {
            mIsKicked = true;
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            switch (ptr->mValue)
            {
                case Net::KR_KickedByGameHost:

                    StatePrintHelper(this).Print("INFO:: StateSmartPhone::OnMessage MT_GameRequest KR_KickedByGameHost\n");
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_KICKED_BY_GAME_HOST);
                    break;
                case Net::KR_KickedForInactivity:
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_KICKED_FOR_INACTIVITY);
                    break;
                case Net::KR_KickedDirtyDisc:
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_KICKED_FOR_DIRTY_DISC);
                    break;
                case Net::KR_Unknown:   // shipped: mValue is unsigned char, so this never matches
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_KICKED_UNKNOWN);
                    break;
                default:
                    break;
            }
        }
    }




}

/**
  \brief Network events (the state's IEventListener): Skate TV's featured skater from the game list, the
         messenger's friend/presence/player events, the online progression lookup, join failures, game left,
         disconnects and sign in errors (error dialogs), and the transactions the smartphone pages started:
         home page stats and media, announcements, the media page and render-to-web blob lists, the
         community media reels (which may continue with LoadCommunityMedia).
  \param event  The network event.
*/
// 0x82C855C8
#line 7018
void StateSmartPhone::OnEvent(const Sk8::Net::OutputEvent &event)
{
    FE::FrontEndManager &feManager = TheFrontEndManager::Instance();
    FE::MessengerManager &messengerMan = feManager.GetMessengerManager();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *sidekick = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));

    switch (event.mType)
    {
        case Net::OE_GameList:
        {
            // Skate TV's featured skater: the top ranked game's Attribute_TopRanked holds "<user id>#<user name>".
            const Net::OutputEvent_GameList &gameList = static_cast<const Net::OutputEvent_GameList &>(event);


            char buffer[64];
            buffer[0] = '\0';
            const int topRanked = Net::FindTopRankedGame(gameList);
            if (topRanked != -1)
            {
                Fesl::GameBrowserGame *game = gameList.mGameList[topRanked];
                game->GetAttributes()->GetString(Net::GetAttributeName(Net::Attribute_TopRanked), buffer, sizeof(buffer));
                StatePrintHelper(this).Print("FLOW::INFO: StateSmartPhone::OnEvent OE_GameList,  buffer:%s\n", buffer);

                const char *userName = strchr(buffer, '#');
                if (userName != NULL)
                {
                    ++userName;     // past the '#'; ConvertAToI64 stops at it
                    const __int64 userId = rw::core::stdc::ConvertAToI64(buffer);
                    FE::HomepageManager *homepageman = sidekick->GetHomepageManager();
                    XCORE_ASSERT(homepageman);

                    FE::sSkaterInfo skater(userId, userName);
                    homepageman->SetTVFeaturedSkater(skater);
                    StatePrintHelper(this).Print("FLOW::INFO: StateSmartPhone::OnEvent OE_GameList, found a featured skater, userName:%s, userId:%d\n", userName, userId);
                    mHomepageComponentReady[eOHPNO_TV] = true;
                }
                else
                {
                    StatePrintHelper(this).Print("FLOW::INFO: StateSmartPhone::OnEvent OE_GameList, featured skater found but name is null?!?\n");
                    FE::HomepageManager *homepageman = sidekick->GetHomepageManager();
                    XCORE_ASSERT(homepageman);
                    homepageman->SetNoTVFeaturedSkater();
                }
            }
            else
            {
                StatePrintHelper(this).Print("FLOW::INFO: StateSmartPhone::OnEvent OE_GameList, NO featured skater found\n");
                FE::HomepageManager *homepageman = sidekick->GetHomepageManager();
                XCORE_ASSERT(homepageman);
                homepageman->SetNoTVFeaturedSkater();
            }
            break;
        }

        case Net::OE_FriendList:
            StatePrintHelper(this).Print("friends list received\n");

            messengerMan.HandleFriendListEvent(static_cast<const Net::OutputEvent_FriendList &>(event));
            GetFriendListSkill(static_cast<const Net::OutputEvent_FriendList &>(event));
            break;

        case Net::OE_OnFriendAdded:
        {

            StatePrintHelper(this).Print("Friend Added\n");
            const Net::OutputEvent_OnFriendAdded OnFriendAdded = static_cast<const Net::OutputEvent_OnFriendAdded &>(event);

            messengerMan.HandleFriendAddedEvent(OnFriendAdded.mUserData);
            GetFriendAddedSkill(OnFriendAdded.mUserData);
            break;
        }
        case Net::OE_OnFriendRemoved:
        {
            StatePrintHelper(this).Print("Friend Removed\n");
            const Net::OutputEvent_OnFriendRemoved OnFriendRemoved = static_cast<const Net::OutputEvent_OnFriendRemoved &>(event);

            messengerMan.HandleFriendRemovedEvent(OnFriendRemoved.mUserData);
            break;
        }
        case Net::OE_OnUserPresenceUpdated:
        {
            StatePrintHelper(this).Print("User Presence Updated\n");
            const Net::OutputEvent_OnUserPresenceUpdated OnUserPresenceUpdated = static_cast<const Net::OutputEvent_OnUserPresenceUpdated &>(event);

            messengerMan.HandlePresenceUpdatedEvent(OnUserPresenceUpdated.mUserData);
            break;
        }
        case Net::OE_PlayersSkatingWith:

            StatePrintHelper(this).Print("Skating with list received\n");

            messengerMan.HandlePlayersSkatingWithEvent(static_cast<const Net::OutputEvent_PlayersSkatingWith &>(event));
            GetSkatingWithSkill(static_cast<const Net::OutputEvent_PlayersSkatingWith &>(event));
            break;

        case Net::OE_GameJoinFailed:
        {
            const Net::OutputEvent_GameJoinFailed &joinFailed = static_cast<const Net::OutputEvent_GameJoinFailed &>(event);
            StatePrintHelper(this).Print("Player OE_GameJoinFailed err:%d\n", joinFailed.mError);

            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            if (mConnectingPopupId >= 0)
            {
                FE::FrontEndManager &frontEnd = TheFrontEndManager::Get();
                frontEnd.ClosePopup(mConnectingPopupId);
                mConnectingPopupId = -1;
            }
            switch (joinFailed.mError)
            {
                case Fesl::GAMEMANAGER_ERR_JOIN_DENIED:
                    // Why it was denied (the binary shares the TIMEOUT and default bodies with the ones below).
                    switch (joinFailed.mReason)
                    {
                        case Fesl::GAMEMANAGER_ENTRY_FAILURE_FULL:
                            onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_SESSION_IS_FULL);
                            break;
                        case Fesl::GAMEMANAGER_ENTRY_FAILURE_CLOSED:
                            onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_EVENT_HAS_STARTED);
                            break;
                        case Fesl::GAMEMANAGER_ENTRY_FAILURE_TIMEOUT:
                            onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_UNABLE_TO_CONNECT_TO_RB);
                            break;
                        default:
                            if (SK8App->GetFlowMan().IsActive(STATE_OnlineUpload))
                            {
                                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_GENERIC);
                            }
                            else
                            {
                                onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_NO_GAME_SERVER);
                            }
                            break;
                    }
                    break;

                case Fesl::GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST:






                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_UNABLE_TO_CONNECT_TO_RB);
                    break;

                default:
                    // Uploading: the generic error; otherwise no game server.

                    if (SK8App->GetFlowMan().IsActive(STATE_OnlineUpload))
                    {
                        onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_GENERIC);
                    }
                    else
                    {
                        onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_NO_GAME_SERVER);
                    }
                    break;
            }
            mErrorJoiningGame = true;
            break;
        }

        case Net::OE_PlayerJoin:
        {

            StatePrintHelper(this).Print("Player joined game");
            const Net::NetUserData &player = static_cast<const Net::OutputEvent_PlayerJoin &>(event).mPlayer;
            messengerMan.HandlePlayerJoinEvent(player);
            GetPlayerJoinSkill(player);
            break;
        }
        case Net::OE_PlayerLeave:
        {
            StatePrintHelper(this).Print("Player left game\n");
            const Net::OutputEvent_PlayerLeave OnPlayerLeft = static_cast<const Net::OutputEvent_PlayerLeave &>(event);

            messengerMan.HandlePlayerLeaveEvent(OnPlayerLeft.mPlayer);
            break;
        }
        case Net::OE_ProgressionLookup:
        {
            const Net::OutputEvent_ProgressionLookup &lookup = static_cast<const Net::OutputEvent_ProgressionLookup &>(event);
            StatePrintHelper(this).Print("%d ProgessionLookupResults received\n", lookup.mCount);

            for (unsigned int i = 0; i < lookup.mCount; ++i)
            {
                if (lookup.mResults[i].userId == Net::GetLocalPeerID())
                {
                    // The local user's levels (shipped: the loop applies every result's level, not only theirs).
                    FE::ProgressionManager *progman = sidekick->GetProgressionManager();
                    XCORE_ASSERT(progman);

                    for (unsigned int j = 0; j < lookup.mCount; ++j)
                    {
                        if (lookup.mResults[j].progressionType == Net::PT_Trick)
                        {
                            progman->SetCurrentTrickLevel(lookup.mResults[j].progressionLevel);
                        }
                        else if (lookup.mResults[j].progressionType == Net::PT_Race)
                        {
                            progman->SetCurrentRaceLevel(lookup.mResults[j].progressionLevel);
                        }
                    }
                }
                else
                {
                    StatePrintHelper(this).Print("Online Progression received. userId=%d, progType=%d, skillTrick=%d \n", lookup.mResults[i].userId, lookup.mResults[i].progressionType, lookup.mResults[i].progressionLevel);
                    messengerMan.UpdateOnlineProgression(lookup.mResults[i].userId, lookup.mResults[i].progressionType, lookup.mResults[i].progressionLevel);
                }
            }
            messengerMan.UpdateMasterList();
            break;
        }

        case Net::OE_Disconnected:
        {
            StatePrintHelper(this).Print("Disconnect event received\n");

            // A pending game invitation is dropped.
            mGameInvite.Reset();

            messengerMan.HandleDisconnectedEvent();
            sidekick->UpdateMessengerBar(BE::eONLINE_DISCONNECTED);

            // Dropped out of an online game with no other popup up (no profile, controller or replay popup,
            // no failed account creation): close every back end popup.





            BE::FEBackEnd *feBackEnd = static_cast<BE::FEBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_FE));
            BE::ReplayBackEnd *replayBackEnd = static_cast<BE::ReplayBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY));
            if (!feBackEnd->GetIsNoProfilePopupOpen() && !TheFrontEndManager::Get().GetControllerManager().IsControllerPulled() && replayBackEnd->GetPopupID() < 0 && !mCreateAccountFailed && Net::IsInOnlineGame())
            {
                StateManagerBackEnd &beManager = TheBackEndStateManager::Get();
                beManager.CloseAllPopups();

                mPopupId = mConnectingPopupId = -1;
            }

            StatePrintHelper(this).Print("Came from Main Menu, showing error dialogue\n");

            const Net::OutputEvent_Disconnected msg = static_cast<const Net::OutputEvent_Disconnected &>(event);
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            switch (msg.mErrorCode)
            {
                case Net::OutputEvent_Disconnected::DE_DisconnectedFromEAServer:
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_DISCONNECT_FROM_EA_SERVER);
                    break;
                case Net::OutputEvent_Disconnected::DE_DisconnectedFromServiceProvider:
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_DISCONNECT_FROM_SERVICE_PROVIDER);
                    break;

                case Net::OutputEvent_Disconnected::DE_DisconnectedByUser:
                    if (mTosRejected || mCreateAccountFailed)
                    {
                        // The sign in already showed its own error.
                        mCreateAccountFailed = mTosRejected = false;
                    }
                    else
                    {
                        // Signed out during the sign in: it was cancelled, or the user signed out.
                        StateOnlineSignIn *signIn = GetState<StateOnlineSignIn>();
                        XCORE_ASSERT(signIn);
                        if (signIn->IsCancelled())
                        {
                            onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_SIGNIN_CANCELLED);
                        }
                        else
                        {
                            onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_DISCONNECT_BY_USER);
                        }
                    }

                    break;
                case Net::OutputEvent_Disconnected::DE_DisconnectedBanned:
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_DISCONNECT_BANNED);
                    break;
                case Net::OutputEvent_Disconnected::DE_DisconnectedForcedLogoff:
                    onlineBackEnd->ShowErrorDialog(BE::eONLINE_ERROR_DISCONNECT_FORCED_LOGOFF);
                    break;
                default:
                    break;
            }

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            if (beManager.IsStateInStack(FE::eSk8HUDState_Options))
            {
                BackEndState_OptionsBase *options = static_cast<BackEndState_OptionsBase *>(beManager.GetBackEndState(FE::eSk8HUDState_Options));
                options->UpdateOnlineStatus();
            }
            break;
        }

        case Net::OE_GameLeft:
        {
            if (GetState<StateOnlineGame>()->IsActive() && Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
            {
                const Net::OutputEvent_GameLeft msg = static_cast<const Net::OutputEvent_GameLeft &>(event);
                if (msg.mReason == Net::OutputEvent_GameLeft::LGR_Lost_Connection || msg.mReason == Net::OutputEvent_GameLeft::LGR_Game_Destroyed)
                {
                    if (mConnectingPopupId >= 0)
                    {
                        FE::FrontEndManager &frontEnd = TheFrontEndManager::Get();
                        frontEnd.ClosePopup(mConnectingPopupId);
                        mConnectingPopupId = -1;
                    }

                    // A disc read error ended the game: the dirty disc message.
                    if (mOnlineDiscReadError)
                    {
                        static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ShowErrorDialog(BE::eONLINE_ERROR_KICKED_FOR_DIRTY_DISC);
                    }
                    else
                    {
                        static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ShowErrorDialog(BE::eONLINE_ERROR_GAME_LEFT);
                    }
                }
            }

            mOnlineDiscReadError = false;
            break;
        }

        case Net::OE_Error:
        {
            const Net::OutputEvent_Error error = static_cast<const Net::OutputEvent_Error &>(event); SK8_ONLINE(if (Sk8Online::SignInNameRefused()) break;)   // PC: the sign-in asks for another name
            if (error.mErrorType == Net::OE_ERROR_CONNECTION_FAILED || error.mErrorType == Net::OE_ERROR_SIGN_IN_ERROR)
            {
                sidekick->UpdateMessengerBar(BE::eONLINE_DISCONNECTED);

                if (error.mErrorType == Net::OE_ERROR_CONNECTION_FAILED)
                {
                    StatePrintHelper(this).Print("Received error event from Online: OE_ERROR_CONNECTION_FAILED\n");
                    mSignInErrorType = eSET_ConnectionError;
                }
                else
                {
                    StatePrintHelper(this).Print("Received error event from Online: OE_ERROR_SIGN_IN_ERROR\n");
                    mSignInErrorType = eSET_SignInError;
                }
                mSignInErrorCode = error.mCode;
                if (error.mCode == Net::SIE_CREATE_ACCOUNT_INVALID_BIRTHDATE || error.mCode == Net::SIE_CREATE_ACCOUNT_GENERIC_ERROR || error.mCode == Net::SIE_PS3_CONTNET_RESTRICTED)
                    mCreateAccountFailed = true;
            }
            break;
        }

        case Net::OE_OnTransactionCompleted:
        {




            Net::Ptr<Net::ITransaction> ptr = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            switch (ptr->GetType())
            {
                case Net::TT_GetContentBlob:
                {
                    Net::CastPtr<Net::Transaction_GetContentBlob> blobData(ptr);
                    if (blobData->GetTransactionId() == mGetVideoThumbnailBlobTransactionId)
                    {
                        // The selected video's thumbnail: shown on the sidekick, then the video downloads.
                        const void *content = blobData->GetContent();
                        const unsigned int contentSize = blobData->GetContentSize();

                        BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(FE::eSk8HUDState_Sidekick));
                        be_sk->CreateVideoThumbnailToSidekick(content, contentSize);
                        mStartVideoDownload = true;
                    }
                }
                break;
                case Net::TT_ListContentBlobs:
                {
                    Net::CastPtr<Net::Transaction_ListContentBlobs> blobData(ptr);

                    StatePrintHelper(this).Print("Content Blob received\n");
                    StatePrintHelper(this).Print("BlobInfo contains %d blobs (content type=%d)\n", blobData->GetBlobInfoCount(), mCurrentContentType);

                    if (mWaitForRenderToWeb)
                    {
                        // Render to web: the replay slots' thumbnails.
                        Net::CastPtr<Net::Transaction_ListContentBlobs> listPtr(ptr);
                        if (listPtr)
                        {
                            FE::FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
                            fePic->Reset();

                            BackEndState_Replay *be_replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
                            const unsigned int numBlobs = listPtr->GetBlobInfoCount();

                            be_replay->ResetSlots();
                            for (unsigned int i = 0; i < numBlobs; ++i)
                            {
                                be_replay->SetSlot(listPtr->GetBlobInfo(i).slot, true);
                                be_replay->SetThumbnailBlobId(listPtr->GetBlobInfo(i).slot, listPtr->GetBlobInfo(i).thumbnailId);
                            }
                            // An empty first picture, then one per replay slot (its thumbnail when used), 160 x 120.
                            enum { kNumReplaySlots = 6 };      // BackEndState_Replay::MAX_RTW_SLOTS (private)

                            FE::FEOnlineJPEGTexture *textures[kNumReplaySlots + 1];
                            FE::FEOnlineJPEGTexture *emptyTexture = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0, 160.0f, 120.0f);
                            fePic->AddPicture(emptyTexture);    // textures[0] is never set

                            for (int slot = 0; slot < kNumReplaySlots; ++slot)
                            {
                                if (be_replay->GetIsSlotFull(slot))
                                {
                                    textures[slot + 1] = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(be_replay->GetThumbnailBlobId(slot), 160.0f, 120.0f);
                                }
                                else
                                {
                                    textures[slot + 1] = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0, 160.0f, 120.0f);
                                }
                                fePic->AddPicture(textures[slot + 1]);
                            }

                            fePic->Setup(kNumReplaySlots + 1);
                        }

                        mWaitForRenderToWeb = false;
                    }
                    else
                    {
                        // A media page: one picture per slot, the slots' blob ids, the server media info.

                        FE::FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
                        fePic->Reset();

                        if (mCurrentContentType == Net::CT_ScreenShot || mCurrentContentType == Net::CT_Replay)
                        {
                            const int numSlots = Net::GetMaxSlotCount(mCurrentContentType);

                            XCORE_ASSERT_MSG(numSlots > 0, "IF YOU HIT THIS YOU ALLOCATED AN ARRAY OF 0 in StateSmartPhone.cpp");

                            FE::FEOnlineJPEGTexture **slotTextures = new FE::FEOnlineJPEGTexture *[numSlots];
                            memset(slotTextures, 0, numSlots * sizeof(FE::FEOnlineJPEGTexture *));

                            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                            be_sk->ResetServerMediaInfo();


                            for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                            {
                                StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                                slotTextures[blobData->GetBlobInfo(i).slot] = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(blobData->GetBlobInfo(i).thumbnailId);

                                // Grow the page's slot list up to the blob's slot.
                                if (mCurrentContentType == Net::CT_ScreenShot)
                                {
                                    if (blobData->GetBlobInfo(i).slot >= static_cast<int>(mReplaySlots.size()))     // shipped: the replay list's size
                                    {
                                        XCORE_PRINT("FE", "Slot %d, PhotoSlots has %d elements", blobData->GetBlobInfo(i).slot, mPhotoSlots.size());
                                        for (int slot = mPhotoSlots.size(); slot <= blobData->GetBlobInfo(i).slot; ++slot)
                                        {
                                            mPhotoSlots.push_back(sSlotStatus());
                                        }
                                    }

                                    mPhotoSlots[blobData->GetBlobInfo(i).slot].isUsed = true;
                                    mPhotoSlots[blobData->GetBlobInfo(i).slot].blobId = blobData->GetBlobInfo(i).blobId;
                                }


                                else
                                {
                                    if (blobData->GetBlobInfo(i).slot >= static_cast<int>(mReplaySlots.size()))
                                    {
                                        XCORE_PRINT("FE", "Slot %d, ReplaySlots has %d elements", blobData->GetBlobInfo(i).slot, mReplaySlots.size());
                                        for (int slot = mReplaySlots.size(); slot <= blobData->GetBlobInfo(i).slot; ++slot)
                                        {
                                            mReplaySlots.push_back(sSlotStatus());
                                        }
                                    }

                                    mReplaySlots[blobData->GetBlobInfo(i).slot].isUsed = true;
                                    mReplaySlots[blobData->GetBlobInfo(i).slot].blobId = blobData->GetBlobInfo(i).blobId;
                                }
                                be_sk->SetServerMediaInfo(i, blobData->GetBlobInfo(i).userId, blobData->GetBlobInfo(i).blobId, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).creatorName, blobData->GetBlobInfo(i).downloadCount, blobData->GetBlobInfo(i).reviewCount, blobData->GetBlobInfo(i).rating);
                            }

                            // A slot without a blob gets an empty picture.
                            for (int slot = 0; slot < numSlots; ++slot)
                            {
                                FE::FEOnlineJPEGTexture *texture = slotTextures[slot];



                                if (texture == NULL)
                                {
                                    texture = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0);
                                }
                                fePic->AddPicture(texture);
                            }
                            delete[] slotTextures;
                        }
                        else
                        {
                            for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                            {
                                StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);

                                const __int64 thumbnailId = blobData->GetBlobInfo(i).thumbnailId;
                                fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(thumbnailId));
                            }
                        }
                        fePic->Setup(mNumPictures);
                    }
                }
                break;
                case Net::TT_GetOverallStatsForTopNUsers:
                {
                    Net::CastPtr<Net::Transaction_GetOverallStatsForTopNUsers> statsData(ptr);
                    StatePrintHelper(this).Print("Stats received for Top Overall Skater: %d stats received\n", statsData->GetNumberOfPlayers());
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);
                    FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                    XCORE_ASSERT(homepageman);

                    if (statsData->GetNumberOfPlayers() > 0)
                    {
                        FE::sSkaterInfo skater(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName);
                        homepageman->SetBestOverallSkater(skater);
                        mHomepageComponentReady[eOHPNO_OVERALL_PROFILE] = true;
                    }
                    else
                    {
                        homepageman->SetNoBestOverallSkater();
                    }
                }
                break;
                case Net::TT_GetSkillOverallStatsForTopNUsers:
                {
                    Net::CastPtr<Net::Transaction_GetSkillOverallStatsForTopNUsers> statsData(ptr);
                    StatePrintHelper(this).Print("Stats received for Top Skill players: %d stats received\n", statsData->GetNumberOfPlayers());
                    StatePrintHelper(this).Print("These stats are for %d\n", statsData->GetSkillType());

                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);
                    FE::HomepageManager *homepageman = be_sk->GetHomepageManager();
                    XCORE_ASSERT(homepageman);

                    FE::sSkaterInfo skater(statsData->GetPlayerStatsByIndex(0).userId, statsData->GetPlayerStatsByIndex(0).userName);

                    switch (statsData->GetSkillType())
                    {
                        case Net::Skill_Race:

                            if (statsData->GetNumberOfPlayers() > 0)
                            {
                                homepageman->SetBestRaceSkater(skater);
                                mHomepageComponentReady[eOHPNO_RACE_PROFILE] = true;
                            }
                            else
                            {
                                homepageman->SetNoBestRaceSkater();
                            }
                            break;

                        case Net::Skill_Trick:

                            if (statsData->GetNumberOfPlayers() > 0)
                            {
                                homepageman->SetBestTrickSkater(skater);
                                mHomepageComponentReady[eOHPNO_TRICK_PROFILE] = true;
                            }
                            else
                            {
                                homepageman->SetNoBestTrickSkater();
                            }

                            break;
                        default:
                            break;
                    }
                }
                break;
                case Net::TT_GetUserProfile:
                {
                    Net::CastPtr<Net::Transaction_GetUserProfile> profileData(ptr);

                    StatePrintHelper(this).Print("User Profile received\n");

                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    XCORE_ASSERT(be_sk);
                    FE::ProgressionManager *progman = be_sk->GetProgressionManager();
                    XCORE_ASSERT(progman);

                    progman->SetCurrentRacePoints(profileData->mResult.racePoints);
                    progman->SetCurrentTrickPoints(profileData->mResult.trickPoints);
                }
                break;
                case Net::TT_GetAnnouncements:
                {
                    eastl::basic_string<char, xcore::eastl_allocator<32,0> > newsString;

                    Net::CastPtr<Net::Transaction_GetAnnouncements> announcementsData(ptr);
                    StatePrintHelper(this).Print("Announcements received\n");

                    const unsigned int numAnnouncements = announcementsData->GetCount();
                    for (unsigned int i = 0; i < numAnnouncements; ++i)
                    {
                        Net::Transaction_GetAnnouncements::Announcement myAnnouncement = announcementsData->GetAnnouncement(i);
                        newsString += myAnnouncement.date;
                        newsString += "\n";
                        newsString += myAnnouncement.shortText;
                        newsString += "\n";
                        newsString += myAnnouncement.longText;
                        newsString += "\n\n";
                    }
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(beManager.GetBackEndState(FE::eSk8HUDState_TermsOfService));

                    be_tos->Open("ID_ONLINE_HEADER_ANNOUNCEMENTS", newsString.c_str());
                    mAnnouncementsOpen = true;
                }
                break;

                case Net::TT_GetTopNDownloadedBlobs:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    Net::CastPtr<Net::Transaction_GetTopNDownloadedBlobs> blobData(ptr);
                    XCORE_ASSERT(be_sk);

                    FE::SkateReelManager *skateReel = be_sk->GetSkateReelManager();
                    if (blobData->GetBlobInfoCount() != 0)
                    {
                        if (blobData->GetBlobInfo(0).contentType == Net::CT_ScreenShot)
                        {
                            skateReel->SetTopDownloadedPhoto(blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                        }
                        else if (blobData->GetBlobInfo(0).contentType == Net::CT_Video)
                        {
                            skateReel->SetTopDownloadedVideo(blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                        }
                    }
                    else
                    {
                        if (blobData->GetTransactionId() == mReelTDPhotoTransactionId)
                        {
                            skateReel->SetNoTopDownloadedPhoto();
                        }
                        else if (blobData->GetTransactionId() == mReelTDReplayTransactionId)
                        {
                            skateReel->SetNoTopDownloadedVideo();
                        }
                    }
                    // Browsing the community media: the browse page's list.
                    if (be_sk->GetCurrentBrowsingState() != BackEndState_Sidekick::eBrowse_NONE && !skateReel->GetBCMediaOpen())
                    {
                        LoadCommunityMedia(event);
                    }
                }
                break;
                case Net::TT_ListNewestContentBlobs:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    Net::CastPtr<Net::Transaction_ListNewestContentBlobs> blobData(ptr);
                    XCORE_ASSERT(be_sk);

                    FE::SkateReelManager *skateReel = be_sk->GetSkateReelManager();
                    if (blobData->GetBlobInfoCount() != 0)
                    {
                        if (blobData->GetBlobInfo(0).contentType == Net::CT_ScreenShot)
                        {
                            skateReel->SetMostRecentPhoto(blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                        }
                        else if (blobData->GetBlobInfo(0).contentType == Net::CT_Video)
                        {
                            skateReel->SetMostRecentVideo(blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                        }
                    }
                    else
                    {
                        if (blobData->GetTransactionId() == mReelMRPhotoTransactionId)
                        {
                            skateReel->SetNoMostRecentPhoto();
                        }
                        else if (blobData->GetTransactionId() == mReelMRReplayTransactionId)
                        {
                            skateReel->SetNoMostRecentVideo();
                        }
                    }
                    if (!skateReel->GetBCMediaOpen())     // unlike the other reels, no browsing state check
                    {
                        LoadCommunityMedia(event);
                    }
                }
                break;
                case Net::TT_GetTopNRatedBlobs:
                {
                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    FE::SkateReelManager *skateReel = be_sk->GetSkateReelManager();
                    // Browsing the community media: the browse page's list; otherwise the home page (or the reel).
                    if (be_sk->GetCurrentBrowsingState() != BackEndState_Sidekick::eBrowse_NONE && !skateReel->GetBCMediaOpen())
                    {
                        LoadCommunityMedia(event);
                    }
                    else
                    {
                        Net::CastPtr<Net::Transaction_GetTopNRatedBlobs> blobData(ptr);

                        FE::HomepageManager *homepageman = be_sk->GetHomepageManager();


                        XCORE_ASSERT(homepageman);

                        if (blobData->GetBlobInfoCount() != 0)
                        {
                            FE::sSkaterInfo skater(blobData->GetBlobInfo(0).userId, blobData->GetBlobInfo(0).creatorName);

                            if (blobData->GetBlobInfo(0).contentType == Net::CT_ScreenShot)
                            {
                                if (!skateReel->GetBCMediaOpen())
                                {
                                    homepageman->SetTopRatedPhoto(skater, blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                                    mHomepageComponentReady[eOHPNO_PHOTO] = true;
                                }
                                else
                                {
                                    skateReel->SetTopRatedPhoto(blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                                }
                            }

                            else if (blobData->GetBlobInfo(0).contentType == Net::CT_Video)
                            {
                                if (!skateReel->GetBCMediaOpen())
                                {
                                    homepageman->SetTopRatedVideo(skater, blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                                    mHomepageComponentReady[eOHPNO_REPLAY] = true;
                                }
                                else
                                {
                                    skateReel->SetTopRatedVideo(blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).blobId);
                                }
                            }
                        }
                        else
                        {
                            if (blobData->GetTransactionId() == mTopPhotoTransactionId || blobData->GetTransactionId() == mReelTRPhotoTransactionId)
                            {
                                if (!skateReel->GetBCMediaOpen())
                                    homepageman->SetNoTopRatedPhoto();
                                else
                                    skateReel->SetNoTopRatedPhoto();
                            }
                            else if (blobData->GetTransactionId() == mTopReplayTransactionId || blobData->GetTransactionId() == mReelTRReplayTransactionId)
                            {
                                if (!skateReel->GetBCMediaOpen())
                                    homepageman->SetNoTopRatedVideo();
                                else
                                    skateReel->SetNoTopRatedVideo();
                            }
                        }
                    }
                }
                break;
                default:
                    break;
            }
        }
        break;

        default:
            break;
    }
#line 7812
}

/**
  \brief Shows a community media list (top downloaded, top rated or newest, from OnEvent's transaction) on the
         browse community page: one picture per blob, the media slots used and the server media info, then
         opens the page's sub screen. The slots are filled in list order (index, not the blob's slot).
  \param event  The OE_OnTransactionCompleted event of the list's transaction.
*/
// 0x82C7F7C8
#line 7814
void StateSmartPhone::LoadCommunityMedia(const Net::OutputEvent &event)
{
    StatePrintHelper(this).Print("Loading Community Media\n");
    Net::Ptr<Net::ITransaction> ptr = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;


    FE::FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();


    switch (ptr->GetType())
    {
        case Net::TT_GetTopNDownloadedBlobs:
        {
            Net::CastPtr<Net::Transaction_GetTopNDownloadedBlobs> blobData(ptr);
            const unsigned int numBlobs = blobData->GetBlobInfoCount();
            if (numBlobs != 0)
            {
                FE::FEOnlineJPEGTexture **textures = new FE::FEOnlineJPEGTexture *[numBlobs];     // shipped: never used
                memset(textures, 0, numBlobs * sizeof(FE::FEOnlineJPEGTexture *));

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->ResetServerMediaInfo();

                for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                {
                    StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                    fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(blobData->GetBlobInfo(i).thumbnailId));


                    if (mCurrentContentType == Net::CT_ScreenShot)
                    {
                        mPhotoSlots[i].isUsed = true;
                        mPhotoSlots[i].blobId = blobData->GetBlobInfo(i).blobId;
                    }

                    else
                    {
                        // shipped: a replay slot's blobId is not set
                        mReplaySlots[i].isUsed = true;
                    }
                    be_sk->SetServerMediaInfo(i, blobData->GetBlobInfo(i).userId, blobData->GetBlobInfo(i).blobId, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).creatorName, blobData->GetBlobInfo(i).downloadCount, blobData->GetBlobInfo(i).reviewCount, blobData->GetBlobInfo(i).rating);
                }

                fePic->Setup(numBlobs);

                delete[] textures;
            }
        }
        break;
        case Net::TT_GetTopNRatedBlobs:
        {
            Net::CastPtr<Net::Transaction_GetTopNRatedBlobs> blobData(ptr);

            const unsigned int numBlobs = blobData->GetBlobInfoCount();

            if (numBlobs != 0)
            {
                FE::FEOnlineJPEGTexture **textures = new FE::FEOnlineJPEGTexture *[numBlobs];     // shipped: never used
                memset(textures, 0, numBlobs * sizeof(FE::FEOnlineJPEGTexture *));

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->ResetServerMediaInfo();

                for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                {
                    StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                    fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(blobData->GetBlobInfo(i).thumbnailId));


                    if (mCurrentContentType == Net::CT_ScreenShot)
                    {
                        mPhotoSlots[i].isUsed = true;
                        mPhotoSlots[i].blobId = blobData->GetBlobInfo(i).blobId;
                    }
                    else
                    {
                        // shipped: a replay slot's blobId is not set
                        mReplaySlots[i].isUsed = true;
                    }
                    be_sk->SetServerMediaInfo(i, blobData->GetBlobInfo(i).userId, blobData->GetBlobInfo(i).blobId, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).creatorName, blobData->GetBlobInfo(i).downloadCount, blobData->GetBlobInfo(i).reviewCount, blobData->GetBlobInfo(i).rating);
                }
                fePic->Setup(numBlobs);

                delete[] textures;
            }
        }
        break;
        case Net::TT_ListNewestContentBlobs:
        {
            Net::CastPtr<Net::Transaction_ListNewestContentBlobs> blobData(ptr);
            unsigned int numBlobs = blobData->GetBlobInfoCount();

            if (numBlobs != 0)
            {
                FE::FEOnlineJPEGTexture **textures = new FE::FEOnlineJPEGTexture *[numBlobs];     // shipped: never used
                memset(textures, 0, numBlobs * sizeof(FE::FEOnlineJPEGTexture *));

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->ResetServerMediaInfo();

                for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                {
                    StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                    fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(blobData->GetBlobInfo(i).thumbnailId));

                    if (blobData->GetBlobInfo(i).thumbnailId == 0)
                    {
                        // No thumbnail: one picture less for Setup (shipped: its empty picture was added above).
                        --numBlobs;
                    }
                    else
                    {
                        if (mCurrentContentType == Net::CT_ScreenShot)
                        {
                            if (blobData->GetBlobInfo(i).slot >= static_cast<int>(mReplaySlots.size()))     // shipped: the replay list's size
                            {
                                XCORE_PRINT("FE", "Slot %d, PhotoSlots has %d elements", blobData->GetBlobInfo(i).slot, mPhotoSlots.size());
                                for (int slot = mPhotoSlots.size(); slot <= blobData->GetBlobInfo(i).slot; ++slot)
                                {
                                    mPhotoSlots.push_back(sSlotStatus());
                                }
                            }

                            mPhotoSlots[i].isUsed = true;
                            mPhotoSlots[i].blobId = blobData->GetBlobInfo(i).blobId;
                        }

                        else
                        {
                            if (blobData->GetBlobInfo(i).slot >= static_cast<int>(mReplaySlots.size()))
                            {
                                XCORE_PRINT("FE", "Slot %d, ReplaySlots has %d elements", blobData->GetBlobInfo(i).slot, mReplaySlots.size());
                                for (int slot = mReplaySlots.size(); slot <= blobData->GetBlobInfo(i).slot; ++slot)
                                {
                                    mReplaySlots.push_back(sSlotStatus());
                                }
                            }

                            mReplaySlots[i].isUsed = true;    // shipped: a replay slot's blobId is not set
                        }
                        be_sk->SetServerMediaInfo(i, blobData->GetBlobInfo(i).userId, blobData->GetBlobInfo(i).blobId, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).creatorName, blobData->GetBlobInfo(i).downloadCount, blobData->GetBlobInfo(i).reviewCount, blobData->GetBlobInfo(i).rating);
                    }
                }

                fePic->Setup(numBlobs);

                delete[] textures;
            }
        }
        break;
        default:
            return;
    }

    // The browse community page shows the list.
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    be_sk->OpenBrowseCommunitySubscreen();
}

} // namespace Flow
} // namespace Sk8
