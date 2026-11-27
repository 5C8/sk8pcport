// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineProfile: the smartphone screens of a player's online profile (home page, stats, shared photos and
/// videos): loads the profile and its media lists, browses, views, rates, downloads, saves, uploads and deletes the
/// shared media and opens the gamer card or the messenger.
#include "stateonlineprofile.h"
#include "statemessenger.h"
#include "StateOnlineDownload.h"
#include "StateOnlineMovie.h"
#include "StateOnlineUpload.h"
#include "statesmartphone.h"
#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/imemcardfile.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_profile.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/bestates/sidekick/bestate_sidekickvideo.h"
#include "fe/fe.h"
#include "fe/fe_thumbnail.h"
#include "juice/juicehookmanager.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/States/memcard/statememcard.hpp"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/netranking.h"
#include "net/netuploadable.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include <string.h>

namespace Sk8 {
namespace Flow {

typedef SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> > TheNetwork;
typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;

// Registers the state with the flow factory at static initialization.
#line 30
static StateRegObject sRegStateOnlineProfile(STATE_OnlineProfile, CreateHelper<StateOnlineProfile>);

/**
  \brief Makes the profile state with no profile loaded (Reset).
  \param manager  The flow manager.
*/
// 0x82C7A670
#line 35
StateOnlineProfile::StateOnlineProfile(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Forgets the profile: clears every request, the user, the media slots (one per uploadable slot) and the home page. */
// 0x82C74800
#line 40
void StateOnlineProfile::Reset()
{
    StatePrintHelper(this).Print("Reseting flow state\n");




    mMessengerOpen = false;
    mGoBack = false;
    mSelectionPending = false;
    mSelectedIndex = 0;
    mDataReady = false;
    mOptionPressed = false;
    mOpenReplay = false;
    mFromMessenger = false;
    mFromOTS = false;
    mNewProfile = false;
    mBrowseMedia = false;
    mStartDownload = false;
    mStartMemCardFlow = false;
    mSelectedSlot = 0;
    mCurrentUser = -1;
    mCurrentContentType = Net::CT_Count;
    mNumPictures = 0;
    mPhotoSlots.clear();
    const unsigned int numPhotoSlots = Net::GetMaxSlotCount(Net::CT_ScreenShot);
    mPhotoSlots.reserve(numPhotoSlots);
    for (unsigned int i = 0; i < numPhotoSlots; ++i)
    {
        mPhotoSlots.push_back(sSlotStatus());
    }

    mReplaySlots.clear();
    const unsigned int numReplaySlots = Net::GetMaxSlotCount(Net::CT_Video);
    mReplaySlots.reserve(numReplaySlots);
    for (unsigned int i = 0; i < numReplaySlots; ++i)
    {
        mReplaySlots.push_back(sSlotStatus());
    }

    for (unsigned int i = 0; i < mPhotoSlots.size(); ++i)
    {
        mPhotoSlots[i].isUsed = false;
    }

    for (unsigned int i = 0; i < mReplaySlots.size(); ++i)
    {
        mReplaySlots[i].isUsed = false;
    }

    mHomepageSlots.Reset();
    mDoRating = false;
    mDeleteMedia = false;
    mDeleteMediaComplete = false;
    mFromGuide = false;
    mIsWaitingForData = false;

    mViewGamerCard = false;

}

/**
  \brief Shows a player's profile home page: loads the profile and ranking summary and looks up the progression.
  \param userId         The player's user id.
  \param profileName    The player's name.
  \param fromMessenger  Opened from the messenger (leaving the messenger leaves the profile too).
  \param fromOTS        Opened from the online trick screen (the messenger and smartphone state messages are ignored).
  \return               False when the local player may not view the player's gamer card.
*/
// 0x82C9C450
#line 101
bool StateOnlineProfile::DoProfile(__int64 userId, const char *profileName, bool fromMessenger, bool fromOTS)
{
    StatePrintHelper(this).Print("DoProfile\n");
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


    if (!Net::CanUserViewGamercardForUser(Net::Xbox2_GetUserIndex(), userId))
    {
        be_sk->OpenCannotViewGamerCardForUserPopup();
        return false;
    }

    Reset();


    mFromMessenger = fromMessenger;
    be_sk->SetProfileOnMessenger(fromMessenger);
    mFromOTS = fromOTS;
    mGotoMediaSelection = ePSMEDIA_NONE;
    mFromGuide = false;
    BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
    XCORE_ASSERT(be_prof);

    be_prof->Reset();
    be_prof->SetProfileName(profileName);

    mCurrentUser = userId;

    Net::Ptr<Net::ITransaction> profileTrans = new ("Transaction_GetUserProfile") Net::Transaction_GetUserProfile(userId);
    TheNetwork::Get().StartTransaction(profileTrans, this);


    Net::Ptr<Net::ITransaction> rankingTrans = new ("Transaction_GetUserRankingSummary") Net::Transaction_GetUserRankingSummary(userId);
    TheNetwork::Get().StartTransaction(rankingTrans, this);


    // The player's progression (trick and race levels) comes back as OE_LookupProgression.
    __int64 userIds[1] = { userId };
    TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, 1));

    TransitionTo(&StateOnlineProfile::ProfileHome);

    return true;
}

/**
  \brief Shows a profile picked in the Xbox Guide (an external profile), optionally going straight to its photos or videos.
  \param userId         The player's user id.
  \param profileName    The player's name.
  \param gotoFootage    Go to the player's videos.
  \param fromMessenger  Opened from the messenger.
  \param gotoPhotos     Go to the player's photos (when not gotoFootage).
  \return               False when the local player may not view the player's gamer card, or the content asked for.
*/
// 0x82C9C838
#line 147
bool StateOnlineProfile::DoProfileFromGuide(__int64 userId, const char *profileName, bool gotoFootage, bool fromMessenger, bool gotoPhotos)
{
    StatePrintHelper(this).Print("DoProfileFromGuide\n");
    BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


    if (!Net::CanUserViewGamercardForUser(Net::Xbox2_GetUserIndex(), userId))
    {
        be_sk->OpenCannotViewGamerCardForUserPopup();
        return false;
    }


    Reset();

    mFromMessenger = fromMessenger;
    mFromOTS = false;
    be_sk->SetProfileOnMessenger(fromMessenger);

    if (gotoFootage)
    {
        // Player created content may be blocked for the local player (parental controls).
        if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), userId))
        {



            be_sk->OpenCannotViewContentPopup();
            return false;
        }

        mGotoMediaSelection = ePSMEDIA_FOOTAGE;
    }
    else if (gotoPhotos)
    {

        if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), userId))
        {



            be_sk->OpenCannotViewContentPopup();
            return false;
        }

        mGotoMediaSelection = ePSMEDIA_PHOTOS;
    }
    else
        mGotoMediaSelection = ePSMEDIA_NONE;

    mFromGuide = true;
    BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
    XCORE_ASSERT(be_prof);

    be_prof->Reset();
    be_prof->SetProfileName(profileName);
    be_prof->SetIsFromGuide(true);

    mCurrentUser = userId;

    Net::Ptr<Net::ITransaction> profileTrans = new ("Transaction_GetUserProfile") Net::Transaction_GetUserProfile(userId);
    TheNetwork::Get().StartTransaction(profileTrans, this);


    Net::Ptr<Net::ITransaction> rankingTrans = new ("Transaction_GetUserRankingSummary") Net::Transaction_GetUserRankingSummary(userId);
    TheNetwork::Get().StartTransaction(rankingTrans, this);



    __int64 userIds[1] = { userId };
    TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, 1));

    if (mGotoMediaSelection == ePSMEDIA_FOOTAGE)
    {
        TransitionTo(&StateOnlineProfile::ProfileVideos);
    }
    else if (mGotoMediaSelection == ePSMEDIA_PHOTOS)
    {
        TransitionTo(&StateOnlineProfile::ProfilePhotos);
    }
    else
    {
        TransitionTo(&StateOnlineProfile::ProfileHome);
    }

    return true;
}

/**
  \brief Shows the local player's own profile from a media screen (a personal profile), optionally going straight to
         its photos or videos.
  \param userId         The player's user id.
  \param profileName    The player's name.
  \param gotoFootage    Go to the videos.
  \param fromMessenger  Opened from the messenger.
  \param gotoPhotos     Go to the photos (when not gotoFootage).
  \return               False when the local player may not view the gamer card.
*/
// 0x82C9CCF8
#line 237
bool StateOnlineProfile::DoProfileFromMedia(__int64 userId, const char *profileName, bool gotoFootage, bool fromMessenger, bool gotoPhotos)
{
    StatePrintHelper(this).Print("DoProfileFromMedia\n");
    BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_PERSONAL);
    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));


    if (!Net::CanUserViewGamercardForUser(Net::Xbox2_GetUserIndex(), userId))
    {
        be_sk->OpenCannotViewGamerCardForUserPopup();
        return false;
    }

    Reset();

    mFromMessenger = fromMessenger;
    mFromOTS = false;
    be_sk->SetProfileOnMessenger(fromMessenger);

    if (gotoFootage)
        mGotoMediaSelection = ePSMEDIA_FOOTAGE;
    else if (gotoPhotos)
        mGotoMediaSelection = ePSMEDIA_PHOTOS;
    else
        mGotoMediaSelection = ePSMEDIA_NONE;

    mFromGuide = false;
    BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
    XCORE_ASSERT(be_prof);

    be_prof->Reset();
    be_prof->SetProfileName(profileName);

    mCurrentUser = userId;

    Net::Ptr<Net::ITransaction> profileTrans = new ("Transaction_GetUserProfile") Net::Transaction_GetUserProfile(userId);
    TheNetwork::Get().StartTransaction(profileTrans, this);


    Net::Ptr<Net::ITransaction> rankingTrans = new ("Transaction_GetUserRankingSummary") Net::Transaction_GetUserRankingSummary(userId);
    TheNetwork::Get().StartTransaction(rankingTrans, this);



    __int64 userIds[1] = { userId };
    TheNetwork::Get().PostEvent(Net::InputEvent_LookupProgression(userIds, 1));

    if (mGotoMediaSelection == ePSMEDIA_FOOTAGE)
    {
        TransitionTo(&StateOnlineProfile::ProfileVideos);
    }
    else if (mGotoMediaSelection == ePSMEDIA_PHOTOS)
    {
        TransitionTo(&StateOnlineProfile::ProfilePhotos);
    }
    else
    {
        TransitionTo(&StateOnlineProfile::ProfileHome);
    }

    return true;
}

/**
  \brief The profile is entered through DoProfile* only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C24838
#line 303
bool StateOnlineProfile::AcceptImpl(const Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Never called (AcceptImpl takes no message): fails the state.
  \param msg  The message.
*/
// 0x82C5B170
#line 310
void StateOnlineProfile::EnterImpl(const Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/**
  \brief Takes the front end's profile and smartphone messages: each sets a request the state functions handle on
         their next update; a profile picked on the screen (or in the guide) is loaded right away.
  \param msg  The message.
  \return     FR_Filtered for a handled message, FR_Queue to keep it for the next state, else FR_NotFiltered.
*/
// 0x82C74B98
#line 318
FilterResult StateOnlineProfile::FilterImpl(const Net::Ptr<StateMessage> &msg)
{
    switch (msg->mType)
    {
        case MESSAGE_ToggleMessenger:
        {
            if (!mFromOTS)
            {
                mMessengerOpen = true;
            }

            return FR_Filtered;
        }

        case MESSAGE_SetSmartPhoneState:
        {
            if (mFromOTS || mFromGuide)
                return FR_Filtered;

            TransitionToExit();
            return FR_Queue;
        }





        case MESSAGE_SmartPhoneSelection:
        {
            const StateMessage_SmartPhoneSelection *selection = static_cast<const StateMessage_SmartPhoneSelection *>(msg.get());
            mSelectionPending = true;
            mSelectedIndex = selection->mSelectedIndex;

            return FR_Filtered;
        }

        case MESSAGE_FE_OptionPressed:
        {
            if (mIsWaitingForData)
            {
                return FR_Queue;
            }
            mOptionPressed = true;
            return FR_Filtered;
        }


        case MESSAGE_OpenMediaBrowsing:
        case MESSAGE_FE_GoBack:
        {
            mGoBack = true;

            return FR_Filtered;
        }

        case MESSAGE_FE_ReplaceReplayPhoto:
        case MESSAGE_FE_ReplaceReplayVideo:
            mBrowseMedia = true;

            return FR_Filtered;

        case MESSAGE_FE_RemoveReplayPhoto:
        case MESSAGE_FE_RemoveReplayVideo:
            mDeleteMedia = true;

            return FR_Filtered;

        case MESSAGE_FE_OpenReplay:

            mOpenReplay = true;

            return FR_Filtered;

        case MESSAGE_FE_CloseReplay:
            mOpenReplay = false;

            return FR_Filtered;

        case MESSAGE_CloseSmartPhone:

            RequestExit();
            return FR_Queue;

        case MESSAGE_FE_ViewProfile:
        {

            BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);
            const StateMessage_FE_ViewProfile *viewMsg = static_cast<const StateMessage_FE_ViewProfile *>(msg.get());
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
            XCORE_ASSERT(be_prof);

            be_prof->Reset();
            be_prof->SetProfileName(viewMsg->mProfileName);

            Reset();

            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetUserProfile") Net::Transaction_GetUserProfile(viewMsg->mUserId);
            TheNetwork::Get().StartTransaction(transaction, this);

            mNewProfile = true;
            mCurrentUser = viewMsg->mUserId;
            return FR_Filtered;
        }

        case MESSAGE_FE_ViewProfileFromGuide:
        {
            BE::OnlineBackEnd::SetProfileType(BE::eONLINE_PROFILE_EXTERNAL);

            const StateMessage_FE_ViewProfileFromGuide *viewMsg = static_cast<const StateMessage_FE_ViewProfileFromGuide *>(msg.get());
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
            XCORE_ASSERT(be_prof);

            be_prof->Reset();
            be_prof->SetProfileName(viewMsg->mProfileName);

            Reset();

            // The listener is this state's Net::IEventListener base.
            Net::Ptr<Net::ITransaction> transaction = new ("Transaction_GetUserProfile") Net::Transaction_GetUserProfile(viewMsg->mUserId);
            TheNetwork::Get().StartTransaction(transaction, this);

            mNewProfile = true;
            mFromGuide = true;
            if (viewMsg->mGoToFootage)
                mGotoMediaSelection = ePSMEDIA_FOOTAGE;
            else
                mGotoMediaSelection = ePSMEDIA_NONE;

            mCurrentUser = viewMsg->mUserId;
            return FR_Filtered;
        }

        case MESSAGE_FE_TriggerPhotoDownload:
        case MESSAGE_FE_TriggerThumbnailDownload:
        case MESSAGE_FE_TriggerVideoDownload:
            mStartDownload = true;
            return FR_Filtered;

        case MESSAGE_Memcard_Start_Flow:
        {
            // Saving a downloaded photo: DownloadingPhotoState starts the memory card flow with this message.
            mStartMemCardFlow = true;
            mpMemcardMsg = static_cast<StateMessage_Memcard_Start_Flow *>(msg.get());
            return FR_Filtered;
        }

        case MESSAGE_RateCommunityMedia:

            mDoRating = true;
            return FR_Filtered;

        case MESSAGE_ViewGamercard:

            // Profile home shows the gamer card on its next update.

            mViewGamerCard = true;

            return FR_Filtered;

        default:
            break;
    }

    return FR_NotFiltered;
}

/** \brief Entering the state: listens to the network and opens the profile on the smartphone. */
// 0x82C5B1E0
#line 488
void StateOnlineProfile::OnEnterState()
{
    StateOnlineBase::OnEnterState();

    StatePrintHelper(this).Print("Entering Online Profiles\n");


    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    be_sk->OpenProfile();
}

/** \brief Leaving the state: stops listening, drops the shown pictures, closes the profile and forgets it. */
// 0x82C75148
#line 501
void StateOnlineProfile::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();


    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    TheFrontEndManager::Get().GetPicture()->Reset();

    be_sk->CloseProfile();

    Reset();
}

/**
  \brief Shows the platform's gamer card of the profile's player. The platform data's isValid is left false, as
         shipped.
*/
// 0x82C45890
#line 517
void StateOnlineProfile::ShowGamerCard()
{

    Net::PlatformData platData;
    platData.xuid = Net::GetXUIDByUserId(mCurrentUser);

    TheNetwork::Get().PostEvent(Net::InputEvent_ShowGamerCard(platData));
}

/**
  \brief State function: the profile home page (the player's latest recipe, photo and video). Picks a media page,
         the stats, the messenger or the gamer card on request, and shows the home page pictures once
         OnEvent has the three blob ids.
  \param event  The flow event.
*/
// 0x82C9BBA8
#line 526
void StateOnlineProfile::ProfileHome(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Profile Home\n");

            LoadScreen(eSMARTPHONE_SCREEN_MyProfile);


            FE::FrontEndManager &feManager = TheFrontEndManager::Get();
            feManager.GetPicture()->Reset();
            mHomepageSlots.Reset();

            // The latest recipe, photo and video of the player: OnEvent fills mHomepageSlots.
            Net::Ptr<Net::ITransaction> queryTrans = new ("Transaction_ListContentBlobs") Net::Transaction_ListContentBlobs(Net::CT_Recipe, -1, mCurrentUser);
            TheNetwork::Get().StartTransaction(queryTrans, this);


            Net::Ptr<Net::ITransaction> queryTrans2 = new ("Transaction_ListContentBlobs") Net::Transaction_ListContentBlobs(Net::CT_ScreenShot, -1, mCurrentUser);
            TheNetwork::Get().StartTransaction(queryTrans2, this);


            Net::Ptr<Net::ITransaction> queryTrans3 = new ("Transaction_ListContentBlobs") Net::Transaction_ListContentBlobs(Net::CT_Video, -1, mCurrentUser);
            TheNetwork::Get().StartTransaction(queryTrans3, this);


            mPreviousState = ePPS_Home;
            mNumPictures = 3;
            mCurrentContentType = Net::CT_Count;

            break;
        }


        case Event_Update:
        {
            // Leaves the profile when the connection is lost; else handles the requests FilterImpl set.


            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }






            else if (mMessengerOpen)
            {
                if (mFromMessenger)
                {
                    TransitionToExit();
                }
                else
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessengerFromProfile();
                    TransitionToSubState(&StateOnlineProfile::MessengerOpenState, messenger);
                }

                mMessengerOpen = false;
            }
            else if (mSelectionPending)
            {

                mSelectionPending = false;

                if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), mCurrentUser))
                {



                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                    be_sk->OpenCannotViewContentPopup();
                }
                else
                {
                    switch (mSelectedIndex)
                    {
                        case ePS_VIDEOS:
                            TransitionTo(&StateOnlineProfile::ProfileVideos);
                            break;

                        default:    // ePS_PHOTOS


                            TransitionTo(&StateOnlineProfile::ProfilePhotos);
                            break;
                    }

                }
            }
            else if (mOptionPressed)
            {

                mOptionPressed = false;
                TransitionTo(&StateOnlineProfile::ProfileStats);
            }
            else if (mGoBack)
            {
                mGoBack = false;
                TransitionToExit();
            }
            else if (mNewProfile)
            {
                // A profile picked on the screen or in the guide (FilterImpl) is loading: show its first page.
                mNewProfile = false;
                if (mGotoMediaSelection == ePSMEDIA_FOOTAGE && mFromGuide)
                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                else
                    TransitionTo(&StateOnlineProfile::ProfileHome);

            }


            if (mHomepageSlots.isUpdated)
            {
                FE::FrontEndPicture *picture = TheFrontEndManager::Get().GetPicture();
                picture->Reset();

                if (!Net::CanUserViewPlayerCreatedContent(Net::Xbox2_GetUserIndex(), mCurrentUser))
                {
                    // Player created content is blocked for the local player: empty pictures.



                    picture->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0));
                    picture->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0));
                    picture->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0));
                }
                else
                {
                    picture->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(mHomepageSlots.recipeId));
                    picture->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(mHomepageSlots.videoId));
                    picture->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(mHomepageSlots.photoId));
                }
                picture->Setup(mNumPictures);

                mHomepageSlots.isUpdated = false;
            }

            if (mViewGamerCard)
            {

                mViewGamerCard = false;
                ShowGamerCard();
            }

            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;





    }
}

/**
  \brief State function: the player's shared photos. Lists them, then opens, downloads, deletes or replaces the
         selected one, or goes to the videos, the home page or the messenger on request.
  \param event  The flow event.
*/
// 0x82C9B018
#line 696
void StateOnlineProfile::ProfilePhotos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Profile Photos\n");

            // OnEvent fills the slots and the pictures once the list arrives.
            FE::FrontEndPicture *picture = TheFrontEndManager::Get().GetPicture();
            picture->Reset();


            mNumPictures = 6;
            mCurrentContentType = Net::CT_ScreenShot;
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->ResetServerMediaInfo();

            mIsWaitingForData = true;
            Net::Ptr<Net::ITransaction> queryTrans = new ("Transaction_ListContentBlobs") Net::Transaction_ListContentBlobs(Net::CT_ScreenShot, -1, mCurrentUser);
            TheNetwork::Get().StartTransaction(queryTrans, this);

            LoadScreen(eSMARTPHONE_SCREEN_ProfilePhotos);

            mPreviousState = ePPS_Photos;
            break;
        }





        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }
            else if (mMessengerOpen)
            {

                mMessengerOpen = false;
                if (mFromMessenger)
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                    mMessengerOpen = true;      // the home page leaves the profile for the messenger
                }
                else
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessengerFromProfile();
                    TransitionToSubState(&StateOnlineProfile::MessengerOpenState, messenger);
                }
            }

            else if (mSelectionPending)
            {
                mSelectionPending = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                mSelectedSlot = mSelectedIndex;


                if (BE::OnlineBackEnd::GetProfileType() == BE::eONLINE_PROFILE_PERSONAL)
                {
                    if (mPhotoSlots[mSelectedSlot].isUsed)
                    {
                        be_sk->OpenMyProfilePhotoPopup();
                    }
                    else
                    {
                        be_sk->OpenMyProfileNoPhotoPopup();
                    }
                }
                else
                {
                    if (mPhotoSlots[mSelectedSlot].isUsed)
                    {
                        be_sk->OpenExternalProfilePhotoPopup();
                    }
                    else
                    {
                        be_sk->OpenExternalProfileNoMediaPopup();
                    }
                }
            }

            else if (mDeleteMedia)
            {
                mDeleteMedia = false;
                if (mPhotoSlots[mSelectedSlot].isUsed)
                {
                    Net::Ptr<Net::ITransaction> deleteTrans = new ("Transaction_DeleteContentBlob") Net::Transaction_DeleteContentBlob(Net::CT_ScreenShot, mSelectedSlot);
                    TheNetwork::Get().StartTransaction(deleteTrans, this);

                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                    be_sk->OpenDeletingMediaPopup();
                    mPhotoSlots[mSelectedSlot].isUsed = false;
                }
            }

            else if (mDeleteMediaComplete)
            {
                mDeleteMediaComplete = false;
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->CloseDeletingMediaPopup();
                TransitionTo(&StateOnlineProfile::ProfilePhotos);
            }
            else if (mStartDownload)
            {
                // Download the selected photo, to view it (the single photo) or to save it (with its thumbnail).
                mStartDownload = false;
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));

                StateOnlineDownload *download = GetState<StateOnlineDownload>();
                XCORE_ASSERT(download);

                XCORE_PRINT("FE", "Downloading Photo with Blob ID %d:", mPhotoSlots[mSelectedSlot].blobId);

                if (onlineBackEnd->GetDownloadedPhotoMode() == BE::eOPM_VIEW)
                {
                    download->DoFileDownload(mPhotoSlots[mSelectedSlot].blobId, onlineBackEnd->GetSingleDownloadedPhoto());
                }
                else
                {
                    download->DoFileDownload(mPhotoSlots[mSelectedSlot].blobId, onlineBackEnd->GetDownloadedPhoto());
                }

                TransitionToSubState(&StateOnlineProfile::DownloadingPhotoState, download);
            }
            else if (mOptionPressed)
            {
                mOptionPressed = false;
                TransitionTo(&StateOnlineProfile::ProfileVideos);
            }
            else if (mGoBack)
            {
                mGoBack = false;

                // Entered straight at the photos (from the guide or a media screen): back leaves the profile.

                if (mGotoMediaSelection == ePSMEDIA_PHOTOS)

                    TransitionToExit();
                else
                    TransitionTo(&StateOnlineProfile::ProfileHome);
            }

            else if (mNewProfile)
            {
                mNewProfile = false;
                if (mGotoMediaSelection == ePSMEDIA_FOOTAGE && mFromGuide)
                {
                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                }
                else
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                }
            }

            else if (mOpenReplay)
            {
                TransitionTo(&StateOnlineProfile::ViewPhotos);
            }
            else if (mBrowseMedia)
            {
                mBrowseMedia = false;
                TransitionTo(&StateOnlineProfile::BrowseUploadPhotos);
            }

            else if (mViewGamerCard)
            {
                mViewGamerCard = false;     // shipped: the gamer card is only shown from the home page
            }

            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            mIsWaitingForData = false;
            break;
    }

}

/**
  \brief State function: the player's shared videos. Lists them, then plays, downloads, deletes or replaces the
         selected one, or goes to the photos, the home page or the messenger on request.
  \param event  The flow event.
*/
// 0x82C9A598
#line 893
void StateOnlineProfile::ProfileVideos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Profile Videos\n");


            FE::FrontEndPicture *picture = TheFrontEndManager::Get().GetPicture();
            picture->Reset();


            mNumPictures = 4;
            mCurrentContentType = Net::CT_Video;

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->ResetServerMediaInfo();

            mIsWaitingForData = true;
            Net::Ptr<Net::ITransaction> queryTrans = new ("Transaction_ListContentBlobs") Net::Transaction_ListContentBlobs(Net::CT_Video, -1, mCurrentUser);
            TheNetwork::Get().StartTransaction(queryTrans, this);



            LoadScreen(eSMARTPHONE_SCREEN_ProfileVideos);

            mPreviousState = ePPS_Videos;
            break;
        }





        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }
            else if (mMessengerOpen)
            {

                mMessengerOpen = false;
                if (mFromMessenger)
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                    mMessengerOpen = true;      // the home page leaves the profile for the messenger
                }
                else
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessengerFromProfile();
                    TransitionToSubState(&StateOnlineProfile::MessengerOpenState, messenger);
                }
            }

            else if (mSelectionPending)
            {
                mSelectionPending = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                mSelectedSlot = mSelectedIndex;


                if (BE::OnlineBackEnd::GetProfileType() == BE::eONLINE_PROFILE_PERSONAL)
                {
                    if (mReplaySlots[mSelectedSlot].isUsed)
                    {
                        be_sk->OpenMyProfileVideoPopup();
                    }
                    else
                    {
                        be_sk->OpenMyProfileNoVideoPopup();
                    }
                }
                else
                {
                    if (mReplaySlots[mSelectedSlot].isUsed)
                    {
                        be_sk->OpenExternalProfileVideoPopup();
                    }
                    else
                    {
                        be_sk->OpenExternalProfileNoMediaPopup();
                    }
                }
            }
            else if (mDeleteMedia)
            {
                mDeleteMedia = false;
                if (mReplaySlots[mSelectedSlot].isUsed)
                {
                    Net::Ptr<Net::ITransaction> deleteTrans = new ("Transaction_DeleteContentBlob") Net::Transaction_DeleteContentBlob(Net::CT_Video, mSelectedSlot);
                    TheNetwork::Get().StartTransaction(deleteTrans, this);

                    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                    be_sk->OpenDeletingMediaPopup();
                    mReplaySlots[mSelectedSlot].isUsed = false;
                }
            }
            else if (mDeleteMediaComplete)
            {
                mDeleteMediaComplete = false;
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick));
                be_sk->CloseDeletingMediaPopup();
                TransitionTo(&StateOnlineProfile::ProfileVideos);
            }
            else if (mOptionPressed)
            {
                mOptionPressed = false;
                TransitionTo(&StateOnlineProfile::ProfilePhotos);
            }
            else if (mGoBack)
            {
                mGoBack = false;

                // Entered straight at the videos (from the guide or a media screen): back leaves the profile.

                if (mGotoMediaSelection == ePSMEDIA_FOOTAGE)

                    TransitionToExit();
                else
                    TransitionTo(&StateOnlineProfile::ProfileHome);
            }

            else if (mNewProfile)
            {
                mNewProfile = false;
                if (mFromGuide && mGotoMediaSelection == ePSMEDIA_FOOTAGE)
                {


                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                }
                else TransitionTo(&StateOnlineProfile::ProfileHome);
            }

            else if (mBrowseMedia)
            {
                mBrowseMedia = false;
                TransitionTo(&StateOnlineProfile::BrowseUploadVideos);
            }
            else if (mStartDownload)
            {
                // Play the selected video (StateOnlineMovie streams it) or download it to save it.
                mStartDownload = false;
                BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
                if (onlineBackEnd->GetDownloadedVideoMode() == BE::eOVM_VIEW)
                {

                    StatePrintHelper(this).Print("Opening Video Player with Blob ID %d:", mReplaySlots[mSelectedSlot].blobId);

                    StateOnlineMovie *movie = GetState<StateOnlineMovie>();
                    movie->DoMovieView(mReplaySlots[mSelectedSlot].blobId);
                    TransitionToSubState(&StateOnlineProfile::ViewVideos, movie);
                }
                else
                {
                    XCORE_PRINT("FE", "Downloading Video with Blob ID %d:", mReplaySlots[mSelectedSlot].blobId);
                    StateOnlineDownload *download = GetState<StateOnlineDownload>();
                    download->DoFileDownload(mReplaySlots[mSelectedSlot].blobId, onlineBackEnd->GetDownloadedVideo());
                    TransitionToSubState(&StateOnlineProfile::DownloadingVideoState, download);
                }
            }


            else if (mViewGamerCard)
            {
                mViewGamerCard = false;     // shipped: the gamer card is only shown from the home page
            }

            break;
        }

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            mIsWaitingForData = false;
            break;
    }

}

/**
  \brief State function: picks one of the local player's saved photos to replace the selected profile photo slot,
         and uploads it (with its thumbnail) from the hard drive cache.
  \param event  The flow event.
*/
// 0x82C997E0
#line 1087
void StateOnlineProfile::BrowseUploadPhotos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Browsing Photos\n");


            FE::FrontEndPicture *picture = TheFrontEndManager::Get().GetPicture();
            picture->Reset();


            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode_Photos);
            LoadScreen(eSMARTPHONE_SCREEN_ReplaceOnlinePhoto);

            mPreviousState = ePPS_LocalPhotos;
            break;
        }





        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }
            else if (mMessengerOpen)
            {

                mMessengerOpen = false;
                if (mFromMessenger)
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                    mMessengerOpen = true;      // the home page leaves the profile for the messenger
                }
                else
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessengerFromProfile();
                    TransitionToSubState(&StateOnlineProfile::MessengerOpenState, messenger);
                }
            }
            else if (mSelectionPending)
            {

                mSelectionPending = false;
                BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));


                if (profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos) > 0)
                {
                    const char *fileName = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Photos, mSelectedIndex));
                    char fullFileName[128];
                    char thumbName[128];
                    rw::core::stdc::Sprintf(fullFileName, "%s.JPG", fileName);

                    // The photo's thumbnail is saved next to it.
                    rw::core::stdc::Sprintf(thumbName, "%sTHUMB.JPG", fileName);

                    StatePrintHelper(this).Print("Uploading screenshot (%s) to slot %d.\n", fileName, mSelectedSlot);

                    char mCacheFilePath[256];
                    char mCacheFileThumbPath[256];
                    rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), fullFileName);


                    rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), thumbName);


                    Net::IUploadable *uploadable = new ("PhotoUpload") Net::SidekickFileUploadable(mCacheFilePath, mCacheFileThumbPath, Net::CT_ScreenShot, mSelectedSlot);


                    StateOnlineUpload *upload = GetState<StateOnlineUpload>();
                    XCORE_ASSERT(upload);

                    upload->DoFileUpload(uploadable);
                    TransitionToSubState(&StateOnlineProfile::UploadingPhotoState, upload);
                }
            }

            else if (mOptionPressed)
            {
                mOptionPressed = false;
            }
            else if (mGoBack)
            {


                mGoBack = false;
                TransitionTo(&StateOnlineProfile::ProfilePhotos);
            }
            else if (mNewProfile)
            {
                mNewProfile = false;
                if (mGotoMediaSelection == ePSMEDIA_FOOTAGE && mFromGuide)
                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                else
                    TransitionTo(&StateOnlineProfile::ProfileHome);

            }



            if (mViewGamerCard)
            {
                mViewGamerCard = false;     // shipped: the gamer card is only shown from the home page
            }
            break;
        }


        case Event_RequestExit:

            TransitionToExit();
            break;




    }

}

/**
  \brief State function: picks one of the local player's saved videos to replace the selected profile video slot,
         and uploads it with its thumbnail.
  \param event  The flow event.
*/
// 0x82C99CC8
#line 1219
void StateOnlineProfile::BrowseUploadVideos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Browsing Videos\n");

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
            be_sk->SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode_Replays);
            LoadScreen(eSMARTPHONE_SCREEN_BrowseMyVideos);
            break;
        }





        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {

                TransitionToExit();
            }
            else if (mMessengerOpen)
            {

                mMessengerOpen = false;
                if (mFromMessenger)
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                    mMessengerOpen = true;      // the home page leaves the profile for the messenger
                }
                else
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessengerFromProfile();
                    TransitionToSubState(&StateOnlineProfile::BrowseUploadVideos, messenger);   // shipped: waits in this state, not MessengerOpenState
                }
            }

            else if (mSelectionPending)
            {


                mSelectionPending = false;
                BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
                const char *fileName = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Replays, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Replays, mSelectedIndex));

                // The thumbnail's name leaves out the first 6 characters of the replay's file name.
                char thumbName[128];
                rw::core::stdc::Sprintf(thumbName, "%sTHUMB.JPG", fileName + 6);
                StatePrintHelper(this).Print("Uploading screenshot (%s) to slot %d.\n", fileName, mSelectedSlot);


                Net::IUploadable *uploadable = new ("ReplayUpload") Net::FileUploadable(fileName, thumbName, Net::CT_Video, mSelectedSlot);


                StateOnlineUpload *upload = GetState<StateOnlineUpload>();
                XCORE_ASSERT(upload);

                upload->DoFileUpload(uploadable);
                TransitionToSubState(&StateOnlineProfile::UploadingVideoState, upload);
            }

            else if (mOptionPressed)
            {
                mOptionPressed = false;
            }
            else if (mGoBack)
            {

                mGoBack = false;
                TransitionTo(&StateOnlineProfile::ProfileVideos);
            }
            else if (mNewProfile)
            {
                if (mGotoMediaSelection == ePSMEDIA_FOOTAGE && mFromGuide)     // shipped: mNewProfile stays set
                {
                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                }
                else
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                }
            }

            else if (mViewGamerCard)
            {
                mViewGamerCard = false;
            }
            break;
        }


        case Event_RequestExit:

            TransitionToExit();
            break;




    }

}

/**
  \brief State function: the player's stats page (ranks and progression from OnEvent).
  \param event  The flow event.
*/
// 0x82C67EC0
#line 1330
void StateOnlineProfile::ProfileStats(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering Profile Stats\n");
            LoadScreen(eSMARTPHONE_SCREEN_ProfileStats);

            mPreviousState = ePPS_Stats;
            break;
        }





        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
                TransitionToExit();

            else if (mMessengerOpen)
            {
                if (mFromMessenger)
                {
                    // Opened from the messenger: going back to it leaves the profile.

                    TransitionToExit();
                }
                else
                {
                    StatePrintHelper(this).Print("Opening Messenger\n");
                    StateMessenger *messenger = GetState<StateMessenger>();
                    XCORE_ASSERT(messenger);
                    messenger->DoMessengerFromProfile();
                    TransitionToSubState(&StateOnlineProfile::MessengerOpenState, messenger);
                }

                mMessengerOpen = false;
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;
            }



            else if (mOptionPressed)
            {
                mOptionPressed = false;
            }
            else if (mGoBack)
            {

                mGoBack = false;
                TransitionTo(&StateOnlineProfile::ProfileHome);
            }
            else if (mNewProfile)
            {
                if (mGotoMediaSelection == ePSMEDIA_FOOTAGE && mFromGuide)     // shipped: mNewProfile stays set
                {
                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                }
                else
                {
                    TransitionTo(&StateOnlineProfile::ProfileHome);
                }
            }

            else if (mViewGamerCard)
            {
                mViewGamerCard = false;
            }
            break;
        }


        case Event_RequestExit:

            TransitionToExit();
            break;




    }

}

/**
  \brief State function: waits for the messenger (a sub state) to close, then goes back to the page it was opened from.
  \param event  The flow event.
*/
// 0x82C9A148
#line 1420
void StateOnlineProfile::MessengerOpenState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering MessengerOpen\n");
            break;
        }
        case Event_SubstateExit:
        {
            switch (mPreviousState)
            {
                case ePPS_Home:

                    TransitionTo(&StateOnlineProfile::ProfileHome);
                    break;

                case ePPS_Stats:

                    TransitionTo(&StateOnlineProfile::ProfileStats);
                    break;

                case ePPS_Videos:

                    TransitionTo(&StateOnlineProfile::ProfileVideos);
                    break;

                case ePPS_Photos:

                    TransitionTo(&StateOnlineProfile::ProfilePhotos);
                    break;

                case ePPS_LocalPhotos:

                    TransitionTo(&StateOnlineProfile::BrowseUploadPhotos);
                    break;
            }
            break;
        }










        case Event_Exit:
        {
            StatePrintHelper(this).Print("Exiting MessengerOpen\n");
            break;
        }
    }
}

/**
  \brief State function: waits for StateOnlineUpload (a sub state) to upload a photo, then shows the photos.
  \param event  The flow event.
*/
// 0x82C5B2A0
#line 1478
void StateOnlineProfile::UploadingPhotoState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Uploading Photos\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenUploadPopup();

            SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Instance().LogOnlinePhotoUploaded("not_used");
            break;
        }

        case Event_SubstateExit:
        {
            TransitionTo(&StateOnlineProfile::ProfilePhotos);      // shipped: the upload popup is not closed here
            break;
        }
    }













}

/**
  \brief State function: waits for StateOnlineUpload (a sub state) to upload a video, then shows the videos.
  \param event  The flow event.
*/
// 0x82C5B368
#line 1513
void StateOnlineProfile::UploadingVideoState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Uploading Video\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenUploadPopup();

            SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Instance().LogOnlineVideoUploaded("not_used");
            break;
        }

        case Event_SubstateExit:
        {

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ClosePopup();
            TransitionTo(&StateOnlineProfile::ProfileVideos);
            break;
        }
    }













}

/**
  \brief State function: waits for StateOnlineDownload (a sub state) to download the selected photo; then views it
         or, when the front end asks to save it, runs the memory card flow (SavingPhotoState).
  \param event  The flow event.
*/
// 0x82C681B0
#line 1552
void StateOnlineProfile::DownloadingPhotoState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateOnlineProfile:: enter DownloadingPhotoState\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenDownloadPopup();
            break;
        }
        case Event_SubstateExit:
        {
            BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
            onlineBackEnd->ClosePopup();
            if (onlineBackEnd->GetDownloadedPhotoMode() == BE::eOPM_VIEW)
            {
                mOpenReplay = true;
                TransitionTo(&StateOnlineProfile::ViewPhotos);
            }
            break;
        }
        case Event_Update:
        {
            if (mStartMemCardFlow)
            {
                mStartMemCardFlow = false;

                StateMemcard *memCard = GetState<StateMemcard>();
                XCORE_ASSERT(memCard);
                memCard->DoMemcardFlow(mpMemcardMsg->mEntryState, mpMemcardMsg->mMemcardFile);

                TransitionToSubState(&StateOnlineProfile::SavingPhotoState, memCard);
            }
            else if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateOnlineProfile::ProfilePhotos);
            }
            break;
        }
        case Event_RequestExit:
        {
            TransitionToExit();
            break;
        }
        case Event_Exit:
        {
            StatePrintHelper(this).Print("FLOW: StateOnlineProfile:: exit DownloadingPhotoState\n");
            break;
        }
    }
}

/**
  \brief State function: waits for StateOnlineDownload (a sub state) to download the selected video, then shows the
         videos; leaves the profile when the connection is lost.
  \param event  The flow event.
*/
// 0x82C45960
#line 1606
void StateOnlineProfile::DownloadingVideoState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateOnlineProfile::DownloadingVideoState enter\n");

            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->OpenDownloadPopup();
            break;
        }

        case Event_SubstateExit:
        {
            static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->ClosePopup();

            TransitionTo(&StateOnlineProfile::ProfileVideos);
            break;
        }
        case Event_Update:
        {
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                TransitionToExit();
            }
            break;
        }

        case Event_RequestExit:
        {
            TransitionToExit();
            break;
        }
        case Event_Exit:
            StatePrintHelper(this).Print("FLOW: StateOnlineProfile::DownloadingVideoState exit\n");
            break;
    }

}

/**
  \brief State function: waits for the memory card flow (a sub state) to save a downloaded photo, then shows the photos.
  \param event  The flow event.
*/
// 0x82C45AD8
#line 1648
void StateOnlineProfile::SavingPhotoState(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("FLOW: StateOnlineProfile:: enter SavingPhotoState\n");
            break;
        }
        case Event_SubstateExit:
        {
            TransitionTo(&StateOnlineProfile::ProfilePhotos);
            break;
        }




        case Event_RequestExit:
        {
            TransitionToExit();
            break;
        }
        case Event_Exit:
        {
            StatePrintHelper(this).Print("FLOW: StateOnlineProfile:: exit SavingPhotoState\n");
            break;
        }
    }
}

/**
  \brief State function: views a downloaded photo full screen (front end background off) and sends the player's
         rating of it.
  \param event  The flow event.
*/
// 0x82C5B440
#line 1679
void StateOnlineProfile::ViewPhotos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Viewing Photos\n");
            FE::FrontEndManager &feManager = TheFrontEndManager::Get();
            feManager.EnableBackground(false);
            break;
        }





        case Event_Update:
        {
            if (!mOpenReplay)
            {
                TransitionTo(&StateOnlineProfile::ProfilePhotos);  // shipped: the update goes on below
            }

            if (mSelectionPending)
            {
                mSelectionPending = false;
            }

            if (mMessengerOpen)
            {
                mMessengerOpen = false;
            }
            if (mDoRating)
            {
                mDoRating = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));

                Net::Ptr<Net::ITransaction> sendTrans = new ("Transaction_RateBlob") Net::Transaction_RateBlob(mPhotoSlots[mSelectedSlot].blobId, be_sk->GetMediaSelectedRating());
                TheNetwork::Get().StartTransaction(sendTrans, this);
            }

            if (mViewGamerCard)
            {
                mViewGamerCard = false;
            }
            break;
        }






        case Event_Exit:
        {
            FE::FrontEndManager &feManager = TheFrontEndManager::Get();
            feManager.EnableBackground(true);
            break;
        }
    }
}

/**
  \brief State function: StateOnlineMovie (a sub state) plays the selected video; sends the player's rating of it and
         reopens the video player screen when the player closed it.
  \param event  The flow event.
*/
// 0x82C5B690
#line 1743
void StateOnlineProfile::ViewVideos(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Entering ViewVideos");
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_SidekickVideo *be_video = static_cast<BackEndState_SidekickVideo *>(beManager.GetBackEndState(FE::eSk8HUDState_SidekickVideo));
            BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));

            be_video->SetCreatorName(be_prof->GetProfileName());
            be_video->SetBlobId(mReplaySlots[mSelectedSlot].blobId);
            break;
        }
        case Event_SubstateExit:
        {
            TransitionTo(&StateOnlineProfile::ProfileVideos);
            break;
        }
        case Event_Update:
        {
            if (mDoRating)
            {
                mDoRating = false;

                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                BackEndState_SidekickVideo *be_video = static_cast<BackEndState_SidekickVideo *>(beManager.GetBackEndState(FE::eSk8HUDState_SidekickVideo));

                Net::Ptr<Net::ITransaction> sendTrans = new ("Transaction_RateBlob") Net::Transaction_RateBlob(mReplaySlots[mSelectedSlot].blobId, be_video->GetVideoRating());
                TheNetwork::Get().StartTransaction(sendTrans, this);
            }

            if (mSelectionPending)
            {
                mSelectionPending = false;
            }
            if (mGoBack)
            {
                mGoBack = false;
            }

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_SidekickVideo *be_video = static_cast<BackEndState_SidekickVideo *>(beManager.GetBackEndState(FE::eSk8HUDState_SidekickVideo));
            if (be_video->GetPlayerClosed())
            {
                StatePrintHelper(this).Print("Opening Video Player with Blob ID %d:", mReplaySlots[mSelectedSlot].blobId);
                sBEStateInfo beInfo;

                beInfo.mbKeepPrevious = true;
                beManager.PushState(FE::eSk8HUDState_SidekickVideo, beInfo);
            }

            if (mViewGamerCard)
            {
                mViewGamerCard = false;
            }
            break;
        }

        case Event_RequestExit:
        {
            TransitionToExit();
            break;
        }
        case Event_Exit:
        {
            StatePrintHelper(this).Print("Exiting ViewVideos");
            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            beManager.PopState();
            break;
        }
    }
}

/**
  \brief Switches the smartphone to a profile screen, unless it shows it already.
  \param screen  The screen.
*/
// 0x82C5B998
#line 1818
void StateOnlineProfile::LoadScreen(eSmartphoneScreens screen)
{
    XCORE_ASSERT_MSG(screen < eSMARTPHONE_SCREEN_Count, "Screen out of range");

    if (screen != mCurrentScreen)
    {
        StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
        BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
        be_sk->SwitchProfileScreen(StateSmartPhone::gSmartphoneScreens[screen]);

        mCurrentScreen = screen;
    }
}

/**
  \brief Network events: stores what the profile's transactions bring back (profile, ranks, progression, deleted
         blob, blob lists). A blob list fills the home page ids (recipe, best rated photo and video) or, on a media
         page, the slots and the page's pictures (an empty picture for each slot without a blob).
  \param event  The network event.
*/
// 0x82C80CA8
#line 1832
void StateOnlineProfile::OnEvent(const Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Net::OE_OnTransactionCompleted:
        {
            Net::Ptr<Net::ITransaction> ptr = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            switch (ptr->GetType())
            {
                case Net::TT_GetUserProfile:
                {
                    Net::CastPtr<Net::Transaction_GetUserProfile> profileData(ptr);

                    StatePrintHelper(this).Print("User Profile received\n");

                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
                    XCORE_ASSERT(be_prof);

                    be_prof->InitData(profileData->mResult);
                }
                break;

                case Net::TT_DeleteContentBlob:
                    mDeleteMediaComplete = true;

                    break;
                case Net::TT_ListContentBlobs:
                {
                    mIsWaitingForData = false;
                    Net::CastPtr<Net::Transaction_ListContentBlobs> blobData(ptr);

                    StatePrintHelper(this).Print("Content Blob received\n");
                    StatePrintHelper(this).Print("BlobInfo contains %d blobs (content type=%d)\n", blobData->GetBlobInfoCount(), mCurrentContentType);
                    if (blobData->GetBlobInfoCount() != 0)
                    {
                        if (mCurrentContentType == Net::CT_ScreenShot || mCurrentContentType == Net::CT_Video)
                        {
                            if (blobData->GetBlobInfo(0).contentType == Net::CT_ScreenShot || blobData->GetBlobInfo(0).contentType == Net::CT_Video)
                            {
                                // A media page: one picture per slot, the slots' blob ids, the server media info.
                                FE::FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
                                fePic->Reset();

                                const int numSlots = Net::GetMaxSlotCount(mCurrentContentType);
                                FE::FEOnlineJPEGTexture **textures = new FE::FEOnlineJPEGTexture *[numSlots];
                                memset(textures, 0, numSlots * sizeof(FE::FEOnlineJPEGTexture *));

                                StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                                BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                                be_sk->ResetServerMediaInfo();


                                for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                                {
                                    StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                                    textures[blobData->GetBlobInfo(i).slot] = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(blobData->GetBlobInfo(i).thumbnailId);

                                    // Grow the page's slot list up to the blob's slot.

                                    if (mCurrentContentType == Net::CT_ScreenShot)
                                    {
                                        if (blobData->GetBlobInfo(i).slot >= static_cast<int>(mPhotoSlots.size()))
                                        {
                                            XCORE_PRINT("FE", "Slot %d, PhotoSlots has %d elements", blobData->GetBlobInfo(i).slot, mPhotoSlots.size());
                                            for (int slot = mPhotoSlots.size(); slot <= blobData->GetBlobInfo(i).slot; ++slot)
                                            {
                                                mPhotoSlots.push_back(sSlotStatus());
                                            }
                                        }

                                        mPhotoSlots[blobData->GetBlobInfo(i).slot].isUsed = true;
                                        mPhotoSlots[blobData->GetBlobInfo(i).slot].blobId = blobData->GetBlobInfo(i).blobId;
                                        XCORE_PRINT("FE", "Slot %d has BlobID %d", blobData->GetBlobInfo(i).slot, mPhotoSlots[blobData->GetBlobInfo(i).slot].blobId);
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
                                    be_sk->SetServerMediaInfo(blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).userId, blobData->GetBlobInfo(i).blobId, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).creatorName, blobData->GetBlobInfo(i).downloadCount, blobData->GetBlobInfo(i).reviewCount, blobData->GetBlobInfo(i).rating);
                                }

                                for (int slot = 0; slot < numSlots; ++slot)
                                {
                                    FE::FEOnlineJPEGTexture *texture = textures[slot];

                                    // A slot without a blob gets an empty picture.

                                    if (texture == NULL)
                                    {
                                        texture = new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0);
                                    }
                                    fePic->AddPicture(texture);
                                }
                                delete[] textures;
                                fePic->Setup(mNumPictures);
                            }
                        }
                        else
                        {
                            float rating;     // the home page's lists: the recipe, the best rated photo and video
                            switch (blobData->GetBlobInfo(0).contentType)
                            {
                                case Net::CT_Recipe:

                                    StatePrintHelper(this).Print("Transaction to list recipe blobs complete. Received %d recipes", blobData->GetBlobInfoCount());
                                    XCORE_ASSERT(blobData->GetBlobInfoCount() == 1);
                                    StatePrintHelper(this).Print("Recipe Blob: slot=%d thumbnailId=%d size=%d\n", blobData->GetBlobInfo(0).slot, blobData->GetBlobInfo(0).thumbnailId, blobData->GetBlobInfo(0).contentSize);
                                    mHomepageSlots.recipeId = blobData->GetBlobInfo(0).thumbnailId;
                                    mHomepageSlots.isUpdated = true;

                                    break;

                                case Net::CT_ScreenShot:
                                    StatePrintHelper(this).Print("Transaction to list photo blobs complete. Received %d photos", blobData->GetBlobInfoCount());

                                    rating = -1.0f;
                                    for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                                    {
                                        StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                                        if (blobData->GetBlobInfo(i).rating > rating)
                                        {
                                            mHomepageSlots.photoId = blobData->GetBlobInfo(i).thumbnailId;
                                            rating = blobData->GetBlobInfo(i).rating;
                                            XCORE_PRINT(reinterpret_cast<const char *>(this), "New featured photo: Thumbnail ID %d, rating %f", mHomepageSlots.photoId, rating);   // shipped: the state pointer as the channel
                                            mHomepageSlots.isUpdated = true;
                                        }
                                    }

                                    break;

                                case Net::CT_Video:
                                    StatePrintHelper(this).Print("Transaction to list video blobs complete. Received %d videos", blobData->GetBlobInfoCount());

                                    rating = -1.0f;
                                    for (unsigned int i = 0; i < blobData->GetBlobInfoCount(); ++i)
                                    {
                                        StatePrintHelper(this).Print("Blob %d: slot=%d thumbnailId=%d size=%d\n", i, blobData->GetBlobInfo(i).slot, blobData->GetBlobInfo(i).thumbnailId, blobData->GetBlobInfo(i).contentSize);
                                        if (blobData->GetBlobInfo(i).rating > rating)
                                        {
                                            mHomepageSlots.videoId = blobData->GetBlobInfo(i).thumbnailId;
                                            rating = blobData->GetBlobInfo(i).rating;
                                            XCORE_PRINT(reinterpret_cast<const char *>(this), "New featured video: Thumbnail ID %d, rating %f", mHomepageSlots.videoId, rating);   // shipped: the state pointer as the channel
                                            mHomepageSlots.isUpdated = true;
                                        }
                                    }

                                    break;

                            }
                        }
                    }
                    else
                    {
                        // No blobs: an empty media page gets an empty picture per slot.
                        if (mCurrentContentType == Net::CT_ScreenShot || mCurrentContentType == Net::CT_Video)
                        {

                            FE::FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
                            fePic->Reset();

                            const int numSlots = Net::GetMaxSlotCount(mCurrentContentType);

                            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                            BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(beManager.GetBackEndState(FE::eSk8HUDState_Sidekick));
                            be_sk->ResetServerMediaInfo();


                            for (int slot = 0; slot < numSlots; ++slot)
                            {
                                fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FE::FEOnlineJPEGTexture(0));
                            }
                            fePic->Setup(mNumPictures);
                        }
                    }
                }
                break;

                case Net::TT_GetUserRankingSummary:
                {
                    Net::CastPtr<Net::Transaction_GetUserRankingSummary> userData(ptr);


                    StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
                    BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));
                    XCORE_ASSERT(be_prof);

                    be_prof->SetRanks(userData->mResult);
                }
                break;


            }

        }
        break;

        case Net::OE_ProgressionLookup:
        {
            const Net::OutputEvent_ProgressionLookup &lookup = static_cast<const Net::OutputEvent_ProgressionLookup &>(event);

            StateManagerBackEnd &beManager = TheBackEndStateManager::Instance();
            BackEndState_Profile *be_prof = static_cast<BackEndState_Profile *>(beManager.GetBackEndState(FE::eSk8HUDState_Profile));

            for (unsigned int i = 0; i < lookup.mCount; ++i)
            {
                StatePrintHelper(this).Print("User %d Progression[%d]=%d\n", lookup.mResults[i].userId, lookup.mResults[i].progressionType, lookup.mResults[i].progressionLevel);
                be_prof->SetProgressionLevel(lookup.mResults[i].progressionType, lookup.mResults[i].progressionLevel);
            }
            break;
        }


    }

}

} // namespace Flow
} // namespace Sk8
