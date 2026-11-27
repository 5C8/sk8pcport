// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Sidekick: back end state of the Sidekick phone menu (music, online, media, incoming calls).

#include "bestate_sidekick.h"

#include "netmemory.h"
#include "be/be_game.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardreplay.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/netuploadable.h"
#include "net/NetUtil.h"
#include "xcore/impl/xallocator.h"

/// File constants (names reconstructed).
enum
{
    kSidekickLocIdProfileChoice = 0x742596BF,   ///< Localizer label hash of the user/media choice question (label not in the binary).
    kSidekickNumProfilePhotos = 6,              ///< Placeholder pictures shown while the uploaded photos load.
    kSidekickFileAliasLength = 6,               ///< Characters of the drive alias in front of a browser file name.
    kSidekickSendToServer = -2                  ///< Net::Network::SendMessage destination of game requests (the game host).
};

namespace Sk8 {

/// Time (timer units) between two mode switches (messenger toggle, back, left/right).
const unsigned int BackEndState_Sidekick::sSwitchModeDelay = 500;

/// Localizer labels of the online trick challenges, by BackEndState_Sidekick::FE_Online_TrickChallengeMapping.
sOnlineChallengeTemplates gOnlineTrickChallengeTemplates[4] =
{
    { "ID_MISSION_TEMPLATE_ONLINE_SPOTBATTLE", "ID_MISSION_TEMPLATE_ONLINE_SPOTBATTLE_DESCRIPTION" },
    { "ID_MISSION_TEMPLATE_ONLINE_BEST_TRICK", "ID_MISSION_TEMPLATE_BEST_TRICK_DESCRIPTION" },
    { "ID_MISSION_TEMPLATE_ONLINE_JAM", "ID_MISSION_TEMPLATE_JAM_DESCRIPTION" },
    { "ID_MISSION_TEMPLATE_SKATE_TITLE", "ID_MISSION_TEMPLATE_SKATE_DESCRIPTION" }
};

/// Localizer labels of the online race challenges, by BackEndState_Sidekick::FE_Online_RaceChallengeMapping.
sOnlineChallengeTemplates gOnlineRaceChallengeTemplates[2] =
{
    { "ID_MISSION_TEMPLATE_ONLINE_DEATHRACE", "ID_MISSION_TEMPLATE_ONLINE_DEATH_RACE_DESCRIPTION" },
    { "ID_MISSION_TEMPLATE_SPOT_RACE_TITLE", "ID_MISSION_TEMPLATE_SPOT_RACE_DESCRIPTION" }
};
/// Localizer label of an online challenge type's title.
// 0x838C9718
const char *GetOnlineChallengeName(Net::ChallengeType netChallengeType)
{
    switch (netChallengeType)
    {
    case Net::Challenge_OnlineFreeSkate:
        {
            return "ID_SIDEKICK_ONLINE_MENU_FREESKATE";
        }
        break;
    case Net::Challenge_SKATE:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_SKATE].mTitle;
        }
        break;
    case Net::Challenge_BestTrick:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_BestTrick].mTitle;
        }
        break;
    case Net::Challenge_OwnTheSpot:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_OwnTheSpot].mTitle;
        }
        break;
    case Net::Challenge_Jam:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_Jam].mTitle;
        }
        break;
    case Net::Challenge_SpotRace:
        {
            return gOnlineRaceChallengeTemplates[BackEndState_Sidekick::FE_RaceChallenge_SpotRace].mTitle;
        }
        break;
    case Net::Challenge_DeathRace:
        {
            return gOnlineRaceChallengeTemplates[BackEndState_Sidekick::FE_RaceChallenge_DeathRace].mTitle;
        }
        break;
    default:
        {
            XCORE_ASSERT_MSG(false, "Invalid net challenge type %d!\n", netChallengeType);
            return gOnlineRaceChallengeTemplates[BackEndState_Sidekick::FE_RaceChallenge_DeathRace].mTitle;
        }
        break;
    }
}

#line 100
// 0x838C9858
const char *GetOnlineChallengeDesc(Net::ChallengeType netChallengeType)
{
    switch (netChallengeType)
    {
    case Net::Challenge_OnlineFreeSkate:
        {
            return "ID_MISSION_TEMPLATE_ONLINE_FREEKSATE_INGAME_DESCRIPTION";
        }
        break;
    case Net::Challenge_SKATE:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_SKATE].mDescription;
        }
        break;
    case Net::Challenge_BestTrick:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_BestTrick].mDescription;
        }
        break;
    case Net::Challenge_OwnTheSpot:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_OwnTheSpot].mDescription;
        }
        break;
    case Net::Challenge_Jam:
        {
            return gOnlineTrickChallengeTemplates[BackEndState_Sidekick::FE_TrickChallenge_Jam].mDescription;
        }
        break;
    case Net::Challenge_SpotRace:
        {
            return gOnlineRaceChallengeTemplates[BackEndState_Sidekick::FE_RaceChallenge_SpotRace].mDescription;
        }
        break;
    case Net::Challenge_DeathRace:
        {
            return gOnlineRaceChallengeTemplates[BackEndState_Sidekick::FE_RaceChallenge_DeathRace].mDescription;
        }
        break;
    default:
        {
            XCORE_ASSERT_MSG(false, "Invalid net challenge type %d!\n", netChallengeType);
            return gOnlineRaceChallengeTemplates[BackEndState_Sidekick::FE_RaceChallenge_DeathRace].mDescription;
        }
        break;
    }
}

#line 147
// 0x838C9998
const char *GetOnlineChallengeName(Challenge::eChallengeTypes sk8ChallengeType)
{
    Net::ChallengeType netChallengeType = Net::GetNetChallengeType(sk8ChallengeType);
    return GetOnlineChallengeName(netChallengeType);
}

#line 152
// 0x838C99D0
const char *GetOnlineChallengeDesc(Challenge::eChallengeTypes sk8ChallengeType)
{
    Net::ChallengeType netChallengeType = Net::GetNetChallengeType(sk8ChallengeType);
    return GetOnlineChallengeDesc(netChallengeType);
}














/// Starts on the online option with the messenger and profile closed; fills the server media list
/// with NUM_MEDIA_TO_GET empty entries.
// 0x838C9A08
BackEndState_Sidekick::BackEndState_Sidekick() : mSidekickState(eSidekick_Online), mMessengerOn(false), mProfileOn(false), mIsRoot(true), mGoToMyMediaScreen(false), mNumScreens(0), mSwitchModeTimer(0), mSidekickScreenState(MAIN), mMediaDeletionReload(false), mOnlinePopupId(-1), mDeletingMediaPopupId(-1), mSelectedMediaSlot(-1), mSelectedMediaIndex(-1), mCurrentBrowsingState(eBrowse_NONE), mIsIncomingCallFromProgression(false)
{
    mCurrentScreenName = "";
    unsigned int numSlots = NUM_MEDIA_TO_GET;
    mServerMediaInfo.reserve(numSlots);
    mVideoThumbnailDataSize = 0;
    for (unsigned int i = 0; i < numSlots; i++)
    {
        mServerMediaInfo.push_back(sServerMediaInfo());
    }
}



// 0x838C9C30
BackEndState_Sidekick::~BackEndState_Sidekick()
{
}
// 0x838C9CD8
int BackEndState_Sidekick::GetSelectedIndex(const eastl::basic_string<char,eastl::allocator> &screenName) const
{
    int index = 0;

    if (!mSelectedIndexMap.empty())
    {
        eastl::hash_map<eastl::basic_string<char,eastl::allocator>, int>::const_iterator iter = mSelectedIndexMap.find_as(screenName);
        if (iter != mSelectedIndexMap.end())
        {
            index = (*iter).second;
        }
    }

    return index;
}
// 0x838C9D70
void BackEndState_Sidekick::SetSelectedIndex(const eastl::basic_string<char,eastl::allocator> &screenName, int selectedIndex)
{
    mSelectedIndexMap[screenName] = selectedIndex;

    if (screenName.compare("current") != 0 && screenName.compare("onlineprofile") != 0)
    {
        mCurrentScreenName = screenName;
    }
}
// 0x838C9DF0
void BackEndState_Sidekick::ResetSelectedIndex()
{
    mSelectedIndexMap.clear();
}
/// Shows or hides the Sidekick screen.
// 0x838C9E20
void BackEndState_Sidekick::Show(bool bShow)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.ShowScreen(mScreenId, bShow);
}
/// Opens the Sidekick screen in its main state and refreshes the online data.
// 0x838C9E60
void BackEndState_Sidekick::OnEnter()
{
    OpenScreen();
    mSidekickScreenState = MAIN;
    mCurrentTimer = 0;
    mSwitchModeTimer = 0;
    mMediaDeletionReload = false;
    mProfileOnMessenger = false;

    BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
    onlineBackEnd->UpdateData();
}
/// Closes the sub screens and the Sidekick screen and frees the homepage and media pictures.
// 0x838C9ED8
void BackEndState_Sidekick::OnLeave()
{
    CallActionScript(FE::eASCall_CloseSidekickSubscreens);

    mMediaDeletionReload = false;
    CloseScreen(false);
    mHomePage.Clear();

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();
}


// 0x838C9F50
void BackEndState_Sidekick::OnGainFocus()
{
}

/// Advances the state timer and the mode switch timer.
// 0x838C9F58
void BackEndState_Sidekick::OnUpdate(unsigned int dT)
{
    mCurrentTimer += dT;
    mSwitchModeTimer += dT;
}
// 0x838C9F98
void BackEndState_Sidekick::OpenScreen()
{
    mScreenCallBack.SetCallBackObject(this);
    mScreenCallBack.SetLoadedCallBack(BackEndState::OnScreenLoadedCallBack);
    mScreenCallBack.SetIntroCallBack(BackEndState_Sidekick::OnScreenIntroCallBack);
    mScreenCallBack.SetOutroCallBack(BackEndState::OnScreenOutroCallBack);

    mScreenType = FE::eSk8FEScreenState_SidekickOverlay;
    mScreenLayer = NULL;

    mScreenState = FE::eScreenState_RequestLoad;
}
// 0x838CA028
void BackEndState_Sidekick::OnScreenReady(int screenId)
{
    if (IsProfileOn())
    {
        OpenProfile();
    }

    BackEndState::OnScreenReady(screenId);
}


// 0x838CA078
void BackEndState_Sidekick::OnScreenIntroCallBack(int screenId, void *pObject)
{
    BackEndState_Sidekick *pBEState = (BackEndState_Sidekick *)pObject;
    pBEState->OnScreenReady(screenId);
}
/// Opens or closes the messenger (at most once per sSwitchModeDelay).
// 0x838CA0B0
void BackEndState_Sidekick::ToggleMessenger()
{
    if (mSwitchModeTimer < sSwitchModeDelay)
        return;

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *messenger = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ToggleMessenger();
    manager.SendMessage(messenger);

    mSwitchModeTimer = 0;
}

/// Goes back one Sidekick screen (at most once per sSwitchModeDelay).
// 0x838CA178
void BackEndState_Sidekick::GoBack()
{
    if (mSwitchModeTimer < sSwitchModeDelay)
        return;

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_GoBack();
    manager.SendMessage(message);

    FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_BACK);

    mSwitchModeTimer = 0;
}


// 0x838CA248
bool BackEndState_Sidekick::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (mSidekickScreenState == MAIN)
    {
        switch (keycode)
        {
        case FE::eAptInput_AptOption:
            // Toggles the messenger unless a profile is open on it.
            if (!mMessengerOn || !mProfileOn || !mProfileOnMessenger)
            {
                ToggleMessenger();
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptRShift2:
            if (!mMessengerOn)
            {
                RequestGoRight();
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptLShift2:
            if (!mMessengerOn)
            {
                RequestGoLeft();
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptPrevious:
            {
                // Back closes the messenger first (unless its menu is open), else goes back a screen.
                FE::MessengerManager &mm = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetMessengerManager();
                if (!mm.GetMenuOpenState() && mMessengerOn)
                {
                    ToggleMessenger();
                    AllowInput(false);
                }
                else
                {
                    GoBack();
                    AllowInput(false);
                }
            }
            break;

        case FE::eAptInput_AptNext:
            if (!mMessengerOn)
            {
                NotifySelection();
                if (mSidekickState == eSidekick_Online || mSidekickState == eSidekick_Media)
                {
                    FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_ACCEPT);
                }
                AllowInput(false);
            }

            if (mMessengerOn && mProfileOn && mProfileOnMessenger)
            {
                NotifySelection();
                FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_ACCEPT);
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptMisc:
            if (!mMessengerOn)
            {
                NotifyMiscPressed();
                AllowInput(false);
            }

            if (mMessengerOn && mProfileOn && mProfileOnMessenger)
            {
                NotifyMiscPressed();
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptRShift3:
            if (mProfileOn || mProfileOnMessenger)
            {
                Flow::Manager &manager = SK8App->GetFlowMan();
                Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ViewGamercard();
                manager.SendMessage(message);
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptLeft:
            {
                Flow::Manager &manager = SK8App->GetFlowMan();
                Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_GetPreviousLeaderboard();
                manager.SendMessage(message);
                AllowInput(false);
            }
            break;

        case FE::eAptInput_AptRight:
            {
                Flow::Manager &manager = SK8App->GetFlowMan();
                Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_GetNextLeaderboard();
                manager.SendMessage(message);
                AllowInput(false);
            }
            break;
        }
    }

    return false;
}














/// Makes a main option current after the switch to the left.
// 0x838CA6D8
void BackEndState_Sidekick::GoLeft(BackEndState_Sidekick::eSidekickMainOptionState newState)
{
    mSidekickState = newState;

    ResetSelectedIndex();
    HighlightLT();
}
/// Asks the flow to switch to the main option on the left (wrapping round), at most once per sSwitchModeDelay.
// 0x838CA718
void BackEndState_Sidekick::RequestGoLeft()
{
    if (mSwitchModeTimer < sSwitchModeDelay)
        return;

    eSidekickMainOptionState state = (eSidekickMainOptionState)(mSidekickState - 1);

    if (state < 0)
        state = (eSidekickMainOptionState)(MAX_SIDEKICK_STATES - 1);

    mSwitchModeTimer = 0;

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_SetSmartPhoneState *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_SetSmartPhoneState();
    message->mSmartPhoneState = state;
    message->mKeycode = FE::eAptInput_AptLShift2;
    manager.SendMessage(message);
}

/// Makes a main option current after the switch to the right.
// 0x838CA818
void BackEndState_Sidekick::GoRight(BackEndState_Sidekick::eSidekickMainOptionState newState)
{
    mSidekickState = newState;
    ResetSelectedIndex();
    HighlightRT();
}
/// Asks the flow to switch to the main option on the right (wrapping round), at most once per sSwitchModeDelay.
// 0x838CA858
void BackEndState_Sidekick::RequestGoRight()
{
    if (mSwitchModeTimer < sSwitchModeDelay)
        return;

    eSidekickMainOptionState state = (eSidekickMainOptionState)(mSidekickState + 1);

    if (state >= MAX_SIDEKICK_STATES)
        state = eSidekick_Music;

    mSwitchModeTimer = 0;

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_SetSmartPhoneState *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_SetSmartPhoneState();
    message->mSmartPhoneState = state;
    message->mKeycode = FE::eAptInput_AptRShift2;
    manager.SendMessage(message);
}


// 0x838CA958
void BackEndState_Sidekick::ExitConfirm()
{
}


// 0x838CA960
void BackEndState_Sidekick::Exit()
{
}

// 0x838CA968
void BackEndState_Sidekick::DoAction()
{
}
/// Calls an ActionScript function of the front end, without parameters.
// 0x838CA970
void BackEndState_Sidekick::CallActionScript(FE::eASCall asFunc)
{
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(asFunc, true, NULL, NULL, 0);
}
/// Stores the online connection state and refreshes the messenger bar.
// 0x838CA9C0
void BackEndState_Sidekick::UpdateMessengerBar(BE::eOnlineConnectionState connectionState)
{
    BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
    onlineBackEnd->SetOnlineConnectionState(connectionState);
    CallActionScript(FE::eASCall_UpdateSidekickMessengerBar);
}
/// Switches the Sidekick sub screen (the name is kept in mScreenToLoad).
// 0x838CAA08
void BackEndState_Sidekick::SwitchSidekickSubScreen(const char *screenName)
{
    rw::core::stdc::Snprintf(mScreenToLoad, 256, "%s", screenName);
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_SwitchSidekickSubScreen, true, NULL, NULL, 1, mScreenToLoad);
}
/// Sets the category text of the Sidekick screen.
// 0x838CAA78
void BackEndState_Sidekick::SetSidekickCategoryText(const char *text)
{
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_SetSidekickCategoryText, true, NULL, NULL, 1, text);
}
/// Opens the profile overlay.
// 0x838CAAC8
void BackEndState_Sidekick::OpenProfile()
{
    mProfileOn = true;
    CallActionScript(FE::eASCall_OpenProfile);
}
// 0x838CAB00
void BackEndState_Sidekick::CloseProfile()
{
    mProfileOn = false;
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    be.UnlockInput();
    CallActionScript(FE::eASCall_CloseProfile);

    // The profile hid the media pages: reload their thumbnails.
    RefreshMediaThumbnails();
}
// 0x838CAB50
void BackEndState_Sidekick::ResetCommunityMenu()
{
    CallActionScript(FE::eASCall_ResetCommunityMenu);
}
// 0x838CAB80
void BackEndState_Sidekick::RefreshMediaThumbnails()
{
    if (mSidekickState != eSidekick_Media)
        return;

    if (mCurrentScreenName.compare("mediabrowser/browsecommunitymedia/bcphotos.swf") == 0)
        PrepareBrowsingForState(mCurrentBrowsingState);
    else if (mCurrentScreenName.compare("mediabrowser/browsecommunitymedia/bcvideos.swf") == 0)
        PrepareBrowsingForState(mCurrentBrowsingState);
    else if (mCurrentScreenName.compare("mediabrowser/browsecommunity/browsecommunityselection.swf") == 0)
        SetupBCMedia();
    else if (mCurrentScreenName.compare("mediabrowser/downloadedmedia/downloadedcommunityphoto.swf") == 0)
        PrepareDownloadedMediaPhotoScreen();
    else if (mCurrentScreenName.compare("mediabrowser/downloadedmedia/downloadedcommunityfootage.swf") == 0)
        PrepareDownloadedMediaFootageScreen();
    else if (mCurrentScreenName.compare("mediabrowser/mymedia/mymediaphoto.swf") == 0)
        OpenMediaPhotoNotify();
    else if (mCurrentScreenName.compare("mediabrowser/mymedia/mymediafootage.swf") == 0)
        OpenMediaReplayNotify();
    else if (mCurrentScreenName.compare("mediabrowser/downloadedcommunity/dlcselection.swf") == 0)
    {
        // The downloaded media selection shows the downloaded photos.
        PrepareDownloadedMediaPhotoScreen();
    }
    else if (mCurrentScreenName.compare("mediabrowser/mediabrowsermenu.swf") == 0)
    {
        // The media browser menu shows the saved replays.
        OpenMediaReplayNotify();
    }
}












/// Loads the thumbnails of the saved replay slots into the front end picture list (cached THUMB.JPG
/// of each full slot, the "empty" image when there is no cache drive).
// 0x838CAD28
void BackEndState_Sidekick::OpenMediaReplayNotify()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    eastl::string jpgPathName;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    int numFiles = profileBackEnd->GetMaxBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Replays);
    for (int i = 1; i < numFiles + 1; i++)
    {
        if (profileBackEnd->IsSlotFull(BE::ProfileBackEnd::eBrowserMode_Replays, i))
        {
            if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
            {
                jpgPathName = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Replays, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
            else
            {
                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile("data/fe/source/images/mediasave/MEDIASAVEEMPTY.JPG", 142.0f, 79.0f));
            }
        }
    }

    fePic->Setup(profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Replays));
}

// 0x838CAF78
void BackEndState_Sidekick::OpenMediaPhotoNotify()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    eastl::string jpgPathName;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    int numFiles = profileBackEnd->GetMaxBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos);
    for (int i = 1; i < numFiles + 1; i++)
    {
        if (profileBackEnd->IsSlotFull(BE::ProfileBackEnd::eBrowserMode_Photos, i))
        {
            if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
            {
                jpgPathName = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Photos, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
            else
            {
                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile("data/fe/source/images/mediasave/MEDIASAVEEMPTY.JPG", 142.0f, 79.0f));
            }
        }
    }
    fePic->Setup(profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Photos));
}

/// Resets the skate reel page for browsing community media and opens the browse selection.
// 0x838CB1C8
void BackEndState_Sidekick::SetupBCMedia()
{
    mSkateReelPage.Reset();
    mSkateReelPage.SetBCMediaOpen(true);

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenBrowseSelection();
    manager.SendMessage(phone);
}
// 0x838CB288
void BackEndState_Sidekick::PrepareDownloadedMediaPhotoScreen()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    eastl::string jpgPathName;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        int numFiles = profileBackEnd->GetMaxBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos);
        for (int i = 1; i < numFiles + 1; i++)
        {
            // The photo screen reuses the downloaded videos' texture name.
            if (profileBackEnd->IsSlotFull(BE::ProfileBackEnd::eBrowserMode_Download_Photos, i))
            {

                jpgPathName = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Download_Photos, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserDownloadedVideosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
        }

        fePic->Setup(profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Photos));
    }
}
// 0x838CB460
void BackEndState_Sidekick::PrepareDownloadedMediaFootageScreen()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    eastl::string jpgPathName;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        int numFiles = profileBackEnd->GetMaxBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Replays);
        for (int i = 1; i < numFiles + 1; i++)
        {
            if (profileBackEnd->IsSlotFull(BE::ProfileBackEnd::eBrowserMode_Download_Replays, i))
            {

                jpgPathName = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Download_Replays, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserDownloadedVideosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
        }

        fePic->Setup(profileBackEnd->GetBrowserFileCount(BE::ProfileBackEnd::eBrowserMode_Download_Replays));
    }
}
// 0x838CB638
void BackEndState_Sidekick::SwitchProfileScreen(const char *screenName)
{
    rw::core::stdc::Snprintf(mProfileScreenToLoad, 256, "%s", screenName);

    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_SwitchProfileScreen, true, NULL, NULL, 1, screenName);
}
// 0x838CB6A8
void BackEndState_Sidekick::HighlightLT()
{
    CallActionScript(FE::eASCall_HighlightSidekickLT);
}
// 0x838CB6D8
void BackEndState_Sidekick::HighlightRT()
{
    CallActionScript(FE::eASCall_HighlightSidekickRT);
}
// 0x838CB708
void BackEndState_Sidekick::RefreshPlaylist()
{
    CallActionScript(FE::eASCall_RefreshPlaylist);
}
// 0x838CB738
void BackEndState_Sidekick::SavePlaylist()
{
    CallActionScript(FE::eASCall_SavePlaylist);
}
// 0x838CB768
void BackEndState_Sidekick::ShowOnlineLoadingIcon()
{
    CallActionScript(FE::eASCall_ShowOnlineLoadingIcon);
}
// 0x838CB798
void BackEndState_Sidekick::RemoveOnlineLoadingIcon()
{
    CallActionScript(FE::eASCall_RemoveOnlineLoadingIcon);
}
// 0x838CB7C8
void BackEndState_Sidekick::UpdateTimerText(const char *text)
{
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    if (be.IsStateInStack(FE::eSk8HUDState_Sidekick))
    {
        FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
        aptInt.CallFunction(FE::eASCall_UpdateSidekickTimer, true, NULL, NULL, 1, text);
    }
}
// 0x838CB838
void BackEndState_Sidekick::NotifySelection()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_SmartPhoneSelection *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_SmartPhoneSelection();
    if (mProfileOn)
    {
        message->mSelectedIndex = mSelectedIndexMap["onlineprofile"];
    }
    else
    {
        message->mSelectedIndex = mSelectedIndexMap["current"];
    }
    manager.SendMessage(message);
}
// 0x838CB980
void BackEndState_Sidekick::NotifyMiscPressed()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_NotifyOptionPressed();
    manager.SendMessage(message);
}
// 0x838CBA28
void BackEndState_Sidekick::EnterPhotoSlotSelectionMode()
{
    CallActionScript(FE::eASCall_PhotoSlotSelectionMode);
}
// 0x838CBA58
void BackEndState_Sidekick::EnterTransitionFromSlotsToPhoto()
{
    CallActionScript(FE::eASCall_TransitionFromSlots);
}
// 0x838CBA88
void BackEndState_Sidekick::OpenBrowseCommunitySubscreen()
{
    CallActionScript(FE::eASCall_OpenBrowseCommunitySubscreen);
}
// 0x838CBAB8
void BackEndState_Sidekick::OpenBrowseCommunityMedia()
{
    CallActionScript(FE::eASCall_OpenBrowseCommunityMedia);
}
// 0x838CBAE8
void BackEndState_Sidekick::OpenSharedMediaSelection()
{
    CallActionScript(FE::eASCall_OpenSharedMediaSelection);
}

// 0x838CBB18
void BackEndState_Sidekick::ErrorPopupCallback(int screenId, int buttonIndex, void *pObject)
{
}
/// Does nothing in this build (the ranked event flow is driven by RankedEventCallback's popup).
// 0x838CBB28
void BackEndState_Sidekick::RankedEventSelected()
{
}






























/// Ranked event popup: only logs which button was pressed.
// 0x838CBB30
void BackEndState_Sidekick::RankedEventCallback(int screenId, int buttonIndex, void *pObject)
{
    if (buttonIndex == 0)
    {

        XCORE_PRINT("FE", "[Sidekick:Online] Ranked Event flow - Enter Event pressed\n");
    }

    if (buttonIndex == 1)
    {

        XCORE_PRINT("FE", "[Sidekick:Online] Ranked Event flow - Leaderboard pressed\n");
    }
    if (buttonIndex == 2)
    {

        XCORE_PRINT("FE", "[Sidekick:Online] Ranked Event flow - Cancel pressed\n");
    }
}
// 0x838CBC08
void BackEndState_Sidekick::OpenOneSongPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_SideKick_OneSongPopup);
}
// 0x838CBC40
void BackEndState_Sidekick::OpenSavePlaylistPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_SideKick_SavePlayList, SavePlaylistCallback);
}
// 0x838CBC88
void BackEndState_Sidekick::OpenSignInPromptPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_SideKick_SignIn, SignInPromptCallback);
}

// 0x838CBCD0
void BackEndState_Sidekick::OpenXboxProfileChoicePopup(const char *name)
{
    char valText[FE::MAX_CONFIRMATION_TEXT_LENGTH];
    valText[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0xDF8E6C22; // string id hash (the messenger's kick confirmation text)
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valText, kSidekickLocIdProfileChoice, name); // not loc_id: shipped code, kept
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_XboxProfileChoice, valText, XboxProfileChoiceCallback, NULL);
}
/// Asks what to do with a homepage photo (view media, skate profile or gamer card).
// 0x838CBD60
void BackEndState_Sidekick::OpenHomepagePhotoChoicePopup(const char *name)
{
    char valText[FE::MAX_CONFIRMATION_TEXT_LENGTH];
    valText[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0xDF8E6C22; // string id hash (the messenger's kick confirmation text)
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valText, kSidekickLocIdProfileChoice, name); // not loc_id: shipped code, kept
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    FE::eSk8FEPopup popupTemplate;
    popupTemplate = FE::eSk8FEPopup_XboxHomepagePhotoChoice;



    mOnlinePopupId = fe.OpenPopup(popupTemplate, valText, HomepageMediaChoiceCallback, NULL);
}
// 0x838CBDF8
void BackEndState_Sidekick::OpenHomepageVideoChoicePopup(const char *name)
{
    char valText[FE::MAX_CONFIRMATION_TEXT_LENGTH];
    valText[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0xDF8E6C22; // string id hash (the messenger's kick confirmation text)
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valText, kSidekickLocIdProfileChoice, name); // not loc_id: shipped code, kept
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    FE::eSk8FEPopup popupTemplate;
    popupTemplate = FE::eSk8FEPopup_XboxHomepageVideoChoice;



    mOnlinePopupId = fe.OpenPopup(popupTemplate, valText, HomepageMediaChoiceCallback, NULL);
}
// 0x838CBE90
void BackEndState_Sidekick::OpenMyProfilePhotoPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_MyProfilePhotoOption, MyProfilePhotosCallback);
}
// 0x838CBEE0
void BackEndState_Sidekick::OpenMyProfileNoPhotoPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_MyProfileNoPhotoOption, MyProfileNoPhotosCallback);
}

// 0x838CBF30
void BackEndState_Sidekick::OpenExternalProfilePhotoPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_ExternalPhotoOption, ExternalProfilePhotosCallback);
}
// 0x838CBF80
void BackEndState_Sidekick::OpenExternalProfileNoMediaPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_ExternalNoMediaOption);
}
// 0x838CBFC0
void BackEndState_Sidekick::OpenMyProfileVideoPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_MyProfileVideoOption, MyProfileVideosCallback);
}
// 0x838CC010
void BackEndState_Sidekick::OpenMyProfileNoVideoPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_MyProfileNoVideoOption);
}
// 0x838CC050
void BackEndState_Sidekick::OpenExternalProfileVideoPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_SideKick_ExternalVideoOption, ExternalProfileVideosCallback);
}












// 0x838CC0A0
void BackEndState_Sidekick::OpenStartOnlineChallengePopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_StartChallenge, StartOnlineChallengeCallback);
}
// 0x838CC0F0
void BackEndState_Sidekick::OpenConvertPrivateSessionPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_ConvertPrivateSession, ConvertPrivateSessionCallback);
}
// 0x838CC140
void BackEndState_Sidekick::OpenConfirmDestructiveActionPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer && !profileBackEnd->GetAutoSave())
    {

        mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_ConfirmDestructiveActionCareer, ConfirmDestructiveActionCallback);
    }
    else
    {
        mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_ConfirmDestructiveAction, ConfirmDestructiveActionCallback);
    }
}

// 0x838CC1F0
void BackEndState_Sidekick::OpenStartFreeskatePopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_StartFreeskateGame, StartFreeskateCallback);
}
// 0x838CC240
void BackEndState_Sidekick::OpenChangeUnrankedGamePopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_ChangeUnrankedGame, ChangeUnrankedGameCallback);
}
// 0x838CC290
void BackEndState_Sidekick::OpenNeedMorePlayersPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_NeedMorePlayers);
}
/// Shipped bug, kept: opens eSk8FEPopup_Online_CannotPlay, not eSk8FEPopup_Online_CannotViewGamerCard.
// 0x838CC2D0
void BackEndState_Sidekick::OpenCannotViewGamerCardForUserPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_CannotPlay, PopupClosedCallback);
}

// 0x838CC320
void BackEndState_Sidekick::OpenUserCannotPlayOnlinePopup()
{

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_CannotPlay, PopupClosedCallback);
}





// 0x838CC370
void BackEndState_Sidekick::OpenCannotSendMessageToUserPopup()
{

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_CannotSendMessage, PopupClosedCallback);
}




// 0x838CC3C0
void BackEndState_Sidekick::OpenCannotViewContentPopup()
{

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mOnlinePopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_CannotViewContent, PopupClosedCallback);
}



/// Closes the open online popup, if any.
// 0x838CC410
void BackEndState_Sidekick::CloseOnlinePopup()
{
    if (mOnlinePopupId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.ClosePopup(mOnlinePopupId);
        mOnlinePopupId = -1;
    }
}
/// An online popup was closed by the player: forgets its id.
// 0x838CC468
void BackEndState_Sidekick::PopupClosedCallback(int screenId, int buttonIndex, void *pObject)
{
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}


/// Listed user popup: 0 views the skate profile, 1 the gamer card.
// 0x838CC4A8
void BackEndState_Sidekick::XboxProfileChoiceCallback(int screenId, int buttonIndex, void *pObject)
{
    if (buttonIndex == 0)
    {


        XCORE_PRINT("FE", "[Sidekick:Online] Enumerated list item selected - View Skate Profile\n");

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ViewProfile();
        manager.SendMessage(message);
    }
    if (buttonIndex == 1)
    {

        XCORE_PRINT("FE", "[Sidekick:Online] Enumerated list item selected - View Gamer Card\n");

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ViewGamercard();
        manager.SendMessage(message);
    }

    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}


/// Homepage media popup: 0 views the media, 1 the skate profile, 2 the gamer card.
// 0x838CC668
void BackEndState_Sidekick::HomepageMediaChoiceCallback(int screenId, int buttonIndex, void *pObject)
{
    if (buttonIndex == 0)
    {






        XCORE_PRINT("FE", "[Sidekick:Online] Enumerated list item selected - View Media\n");

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ViewMedia();
        manager.SendMessage(message);
    }
    if (buttonIndex == 1)
    {

        XCORE_PRINT("FE", "[Sidekick:Online] Enumerated list item selected - View Skate Profile\n");

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ViewProfile();
        manager.SendMessage(message);
    }
    if (buttonIndex == 2)
    {


        XCORE_PRINT("FE", "[Sidekick:Online] Enumerated list item selected - View Gamer Card\n");

        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ViewGamercard();
        manager.SendMessage(message);
    }

    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}

/// Starts browsing community media in a browse state (highest rated, most popular, most recent ...).
// 0x838CC8E8
void BackEndState_Sidekick::PrepareBrowsingForState(BackEndState_Sidekick::eBrowseCommunityState browseState)
{
    mCurrentBrowsingState = browseState;

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenMediaBrowsing();
    manager.SendMessage(phone);
}
// 0x838CC9A0
void BackEndState_Sidekick::RateMedia()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_RateCommunityMedia();
    manager.SendMessage(phone);
}
// 0x838CCA48
void BackEndState_Sidekick::OpenBrowseCommunityVideosPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_BrowseCommunityVideosPopup, BrowseCommunityVideosPopupCallback);
}

// 0x838CCA90
void BackEndState_Sidekick::OpenBrowseCommunityPhotosPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_BrowseCommunityPopup, BrowseCommunityPhotosPopupCallback);
}
// 0x838CCAD8
void BackEndState_Sidekick::OpenDeletingMediaPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    mDeletingMediaPopupId = fe.OpenPopup(FE::eSk8FEPopup_Online_DeletingBlob);
}
// 0x838CCB18
void BackEndState_Sidekick::CloseDeletingMediaPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    if (mDeletingMediaPopupId >= 0)
    {
        fe.ClosePopup(mDeletingMediaPopupId);
        mDeletingMediaPopupId = -1;
    }
}
/// My profile photos popup: 0 views the photos, 1 replaces the photo (needs the hard drive cache),
/// 2 removes it.
// 0x838CCB70
void BackEndState_Sidekick::MyProfilePhotosCallback(int popupId, int buttonIndex, void *pObject)
{
    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {
            XCORE_PRINT("FE", "[Sidekick:Online] Profile Photos selected - View Photos\n");
















            FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
            fePic->Reset();

            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedPhotoMode(BE::eOPM_VIEW);


            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
            manager.SendMessage(photo);
        }
        break;

    case 1:
        XCORE_PRINT("FE", "[Sidekick:Online] Profile Photos selected - Replace photo selected\n");
        if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ReplaceReplayPhoto();
            manager.SendMessage(message);
        }
        else
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_NoHardDisk);
        }
        break;

    case 2:
        {

            XCORE_PRINT("FE", "[Sidekick:Online] Profile Photos selected - Remove photo selected\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_RemoveReplayPhoto();
            manager.SendMessage(message);
        }
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
/// My profile without photos: 0 uploads one (needs the hard drive cache).
// 0x838CCE78
void BackEndState_Sidekick::MyProfileNoPhotosCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
    case 0:

        XCORE_PRINT("FE", "[Sidekick:Online] Profile Photos selected - Upload photo selected\n");
        if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ReplaceReplayPhoto();
            manager.SendMessage(message);
        }
        else
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_NoHardDisk);
        }
        break;
    }




    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
/// My profile videos popup: 0 streams the videos, 1 removes one.
// 0x838CCFC8
void BackEndState_Sidekick::MyProfileVideosCallback(int popupId, int buttonIndex, void *pObject)
{
    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {
            XCORE_PRINT("FE", "[Sidekick:Online] Profile Videos selected - Stream Videos\n");

            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedVideoMode(BE::eOVM_VIEW);

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *video = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerVideoDownload();
            manager.SendMessage(video);
        }
        break;
    case 1:
        {
            XCORE_PRINT("FE", "[Sidekick:Online] Profile Videos selected - Remove video selected\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_RemoveReplayVideo();
            manager.SendMessage(message);
        }
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
/// FMV popup: 0 plays the movie (pushes the movie player state).
// 0x838CD1B8
void BackEndState_Sidekick::SidekickPopupFMVCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
    case 0:
        {



            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            sBEStateInfo beInfo;
            beInfo.mSubState = 0;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
        }
        break;
    }
}

/// Photo slot popup: 1 uploads the selected photo slot (photo file and its THUMB.JPG from the hard
/// drive cache) to the profile.
// 0x838CD228
void BackEndState_Sidekick::SidekickPopupPhotoSlotCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
    case 1:
        {
            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

            Flow::StateMessage_UploadFile *upload = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_UploadFile();

            eastl::string MediaFileName(SK8App->GetHDCacheMan().GetCacheHardDrivePath());

            MediaFileName.append(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Photos, be_sk->GetSelectedMediaIndex())));
            eastl::string thumbName(MediaFileName);

            MediaFileName.append(".JPG");
            thumbName.append("THUMB.JPG");

            upload->mUploadable = new ("MovieFileUpload") Net::SidekickFileUploadable(MediaFileName.c_str(), thumbName.c_str(), Net::CT_ScreenShot, be_sk->GetSelectedMediaSlot());

            BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
            replay->SetLastUploadWasReplay(false);


            be_sk->EnterTransitionFromSlotsToPhoto();
            be_sk->RefreshMediaThumbnails();

            Flow::Manager &manager = SK8App->GetFlowMan();
            manager.SendMessage(upload);
        }
        break;
    }
}


/// Browse community videos popup: 0 streams the videos, 1 views the selected video's creator profile.
// 0x838CD478
void BackEndState_Sidekick::BrowseCommunityVideosPopupCallback(int popupId, int buttonIndex, void *pObject)
{
    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {

            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedVideoMode(BE::eOVM_VIEW);

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *video = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerVideoDownload();
            manager.SendMessage(video);
        }
        break;

    case 1:
        {

            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
            int selectedSlot = be_sk->GetMediaSelectedIndex();

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_FE_ViewProfile *profile = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ViewProfile();
            rw::core::stdc::StringnCopy(profile->mProfileName, be_sk->GetServerMediaCreator(selectedSlot), FE::MAX_MESSENGER_NAME_LENGTH);
            profile->mUserId = be_sk->GetServerMediaCreatorID(selectedSlot);
            manager.SendMessage(profile);
        }
        break;
    }
}






/// Browse community photos popup: 0 views the photos, 1 saves (downloads) them, 2 views the selected
/// photo's creator profile.
// 0x838CD648
void BackEndState_Sidekick::BrowseCommunityPhotosPopupCallback(int popupId, int buttonIndex, void *pObject)
{
    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {

            XCORE_PRINT("FE", "[Sidekick:Online] Profile Photos selected - View Photos\n");

            FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
            fePic->Reset();


            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedPhotoMode(BE::eOPM_VIEW);


            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
            manager.SendMessage(photo);
        }
        break;

    case 1:
        {

            FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
            fePic->Reset();


            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedPhotoMode(BE::eOPM_SAVE);


            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
            manager.SendMessage(photo);
        }
        break;

    case 2:
        {


            StateManagerBackEnd &be = TheBackEndStateManager::Instance();
            BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
            int selectedSlot = be_sk->GetMediaSelectedIndex();

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_FE_ViewProfile *profile = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ViewProfile();
            rw::core::stdc::StringnCopy(profile->mProfileName, be_sk->GetServerMediaCreator(selectedSlot), FE::MAX_MESSENGER_NAME_LENGTH);
            profile->mUserId = be_sk->GetServerMediaCreatorID(selectedSlot);
            manager.SendMessage(profile);
        }
        break;
    }
}







/// External profile photos popup: 0 views the photos, 1 downloads them.
// 0x838CD928
void BackEndState_Sidekick::ExternalProfilePhotosCallback(int popupId, int buttonIndex, void *pObject)
{
    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {

            FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
            fePic->Reset();

            XCORE_PRINT("FE", "[Sidekick:Online] External Profile Photos selected - View Photos\n");


            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedPhotoMode(BE::eOPM_VIEW);


            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
            manager.SendMessage(photo);
        }
        break;
    case 1:
        {
            FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
            fePic->Reset();

            XCORE_PRINT("FE", "[Sidekick:Online] External Profile Photos selected - Download Photos\n");


            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedPhotoMode(BE::eOPM_SAVE);


            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *photo = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerPhotoDownload();
            manager.SendMessage(photo);
        }
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
/// External profile videos popup: 0 streams the videos.
// 0x838CDB60
void BackEndState_Sidekick::ExternalProfileVideosCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
    case 0:
        {
            XCORE_PRINT("FE", "[Sidekick:Online] External Profile Videos selected - Stream Videos\n");

            BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
            onlineBackEnd->SetDownloadedVideoMode(BE::eOVM_VIEW);

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *video = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_TriggerVideoDownload();
            manager.SendMessage(video);
        }
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
// 0x838CDC88
void BackEndState_Sidekick::SavePlaylistCallback(int popupId, int buttonIndex, void *pObject)
{
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);

    switch ((unsigned int)buttonIndex)
    {
    case 1:
        {
            XCORE_PRINT("FE", "[Music Player] Saving Playlist\n");
            be_sk->SavePlaylist();

            Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
            msg->mEntryState = EA::Memcard::MEMCARD_SAVE;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            SK8App->GetFlowMan().SendMessage(Net::Ptr<Flow::StateMessage>(msg));
        }
        break;

    case 0:
        XCORE_PRINT("FE", "[Music Player] No Change\n");
        break;
    }




    be_sk->SwitchSidekickSubScreen("source/screens/sidekick/music/musicmenu.swf");
}
// 0x838CDE20
void BackEndState_Sidekick::SidekickPopupReplayCallback(int popupId, int buttonIndex, void *pObject)
{

    switch (buttonIndex)
    {
    case 0:
        {
            BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
            if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer)
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe.OpenPopup(FE::eSk8FEPopup_Replay_ViewMediaLoseSaveCareer, ViewReplayCheck);
            }
            else
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
                fe.OpenPopup(FE::eSk8FEPopup_Replay_ViewMediaLoseSave, ViewReplayCheck);
            }
        }
        break;
    }
}












/// View replay confirmation: 1 loads the selected replay slot from the memory card, 0 keeps the current replay.
// 0x838CDEC0
void BackEndState_Sidekick::ViewReplayCheck(int popupId, int buttonIndex, void *pObject)
{
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);

    switch ((unsigned int)buttonIndex)
    {
    case 1:
        {
            EA::Memcard::MemcardReplay *memcardReplay = (EA::Memcard::MemcardReplay *)EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay();
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
            msg->mEntryState = EA::Memcard::MEMCARD_REPLAY_LOAD;



            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
            int index = be_sk->GetMediaSelectedIndex();
            XCORE_PRINT("FE", "MEDIA INDEX SELECTED WAS:%d", index);




            memcardReplay->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Replays, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Replays, index)));
            memcardReplay->SetDontLoad(false);
            memcardReplay->SetLoadData(false);

            msg->mMemcardFile = memcardReplay;
            manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
        }
        break;

    case 0:












        XCORE_PRINT("FE", "[Music Player] No Change\n");
        break;
    }
}


/// Photo popup: 0 loads the selected photo slot from the memory card; 1 opens the uploaded photos (six
/// default pictures while they load) and the photo slot selection, or reports the missing hard disk.
// 0x838CE0B8
void BackEndState_Sidekick::SidekickPopupPhotoCallback(int popupId, int buttonIndex, void *pObject)
{
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);

    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {



            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
            msg->mEntryState = EA::Memcard::MEMCARD_PHOTO_LOAD;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();


            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
            int index = be_sk->GetMediaSelectedIndex();
            XCORE_PRINT("FE", "MEDIA INDEX SELECTED WAS:%d", index);

            msg->mMemcardFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Photos, index)));
            msg->mMemcardFile->SetDontLoad(false);

            manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
        }
        break;

    case 1:



        if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
        {
            FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
            fePic->Reset();

            for (int temp = 0; temp < kSidekickNumProfilePhotos; temp++)
            {

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile("GlenPhotoDefault3", 142.0f, 79.0f));
            }

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenUploadedPhotos();
            manager.SendMessage(phone);

            be_sk->EnterPhotoSlotSelectionMode();
        }
        else
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.OpenPopup(FE::eSk8FEPopup_MemoryCard_NoHardDisk);
        }
        break;
    }
}









/// Downloaded replay popup: 0 loads the selected downloaded footage slot from the memory card.
// 0x838CE400
void BackEndState_Sidekick::SidekickPopupDLReplayCallback(int popupId, int buttonIndex, void *pObject)
{
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);

    switch (buttonIndex)
    {
    case 0:
        {
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
            msg->mEntryState = EA::Memcard::MEMCARD_ONLINEFOOTAGE_LOAD;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlineFootage();


            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
            int index = be_sk->GetMediaSelectedIndex();
            XCORE_PRINT("FE", "MEDIA INDEX SELECTED WAS:%d", index);

            const char *filenameMinusAlias = profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Download_Replays, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Download_Replays, index));
            filenameMinusAlias += kSidekickFileAliasLength;

            char replayname[512];
            rw::core::stdc::StringnCopy(replayname, filenameMinusAlias, 512);

            msg->mMemcardFile->InitFilename(replayname);
            msg->mMemcardFile->SetDontLoad(false);
            manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
        }
        break;
    }
}






/// Downloaded photo popup: 0 loads the selected downloaded photo slot from the memory card.
// 0x838CE5D0
void BackEndState_Sidekick::SidekickPopupDLPhotoCallback(int popupId, int buttonIndex, void *pObject)
{
    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);

    switch (buttonIndex)
    {
    case 0:
        {

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
            msg->mEntryState = EA::Memcard::MEMCARD_ONLINEPHOTO_LOAD;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlinePhoto();


            BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
            int index = be_sk->GetMediaSelectedIndex();
            XCORE_PRINT("FE", "MEDIA INDEX SELECTED WAS:%d", index);

            msg->mMemcardFile->SetFilename(profileBackEnd->GetBrowserFileName(BE::ProfileBackEnd::eBrowserMode_Download_Photos, profileBackEnd->MapScrollerIndexToSlot(BE::ProfileBackEnd::eBrowserMode_Download_Photos, index)));
            msg->mMemcardFile->SetDontLoad(false);

            manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
        }
        break;
    }
}




















































/// Start online challenge popup: 0 asks the game host to start the game and closes the Sidekick.
// 0x838CE780
void BackEndState_Sidekick::StartOnlineChallengeCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
    case 0:
        {

            Net::AutoPtr<Net::Message_GameRequest> msg;
            msg->mRequest = Net::Request_StartGame;
            msg->mValue = 1;
            SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().SendMessage(msg, kSidekickSendToServer, false);

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CloseSmartPhone();
            manager.SendMessage(phone);
        }
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
// 0x838CE8C8
void BackEndState_Sidekick::ConvertPrivateSessionCallback(int popupId, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
    case 0:
        {

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *convertPrivate = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_ConvertPrivateSession();
            manager.SendMessage(convertPrivate);


            Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CloseSmartPhone();
            manager.SendMessage(phone);
        }
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
// 0x838CEA18
void BackEndState_Sidekick::ConfirmDestructiveActionCallback(int popupId, int buttonindex, void *pObject)
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_SinglePlayer && !profileBackEnd->GetAutoSave())
    {
        switch ((unsigned int)buttonindex)
        {
        case 0:
            {

                XCORE_PRINT("FE", "[Sidekick:Online] Save and Continue selected for destructive action, sending start memcard flow message\n");
                Flow::Manager &manager = SK8App->GetFlowMan();
                Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
                msg->mEntryState = EA::Memcard::MEMCARD_SAVE;
                msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
                manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
            }
            break;

        case 1:
            {
                XCORE_PRINT("FE", "[Sidekick:Online] Continue w/o save selected for destructive action, sending message\n");
                Flow::Manager &manager = SK8App->GetFlowMan();
                Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_DestructiveActionConfirmed();
                manager.SendMessage(message);
            }
            break;

        case 2:

            XCORE_PRINT("FE", "[Sidekick:Online] Cancel to destructive action, returning to screen\n");
            break;
        }
    }
    else
    {


        switch ((unsigned int)buttonindex)
        {
        case 0:
            {

                XCORE_PRINT("FE", "[Sidekick:Online] Continue w/o save selected for destructive action, sending message\n");
                Flow::Manager &manager = SK8App->GetFlowMan();
                Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_DestructiveActionConfirmed();
                manager.SendMessage(message);
            }
            break;

        case 1:

            XCORE_PRINT("FE", "[Sidekick:Online] Cancel to destructive action, returning to screen\n");
            break;
        }
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
// 0x838CEDB0
void BackEndState_Sidekick::StartFreeskateCallback(int popupId, int buttonindex, void *pObject)
{
    switch ((unsigned int)buttonindex)
    {
    case 0:
        {

            XCORE_PRINT("FE", "[Sidekick:Online] Private game selected, sending message\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FreeSkateTypeChosen(true);
            manager.SendMessage(message);
        }
        break;

    case 1:
        {
            XCORE_PRINT("FE", "[Sidekick:Online] Public game selected, sending message\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FreeSkateTypeChosen(false);
            manager.SendMessage(message);
        }
        break;

    case 2:

        XCORE_PRINT("FE", "[Sidekick:Online] Cancel selected, returning to screen\n");
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
// 0x838CEFD0
void BackEndState_Sidekick::ChangeUnrankedGameCallback(int popupId, int buttonindex, void *pObject)
{
    switch ((unsigned int)buttonindex)
    {
    case 0:
        {


            XCORE_PRINT("FE", "[Sidekick:Online] Private game selected, sending message\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_DestructiveActionConfirmed();
            manager.SendMessage(message);
        }
        break;

    case 1:

        XCORE_PRINT("FE", "[Sidekick:Online] Cancel selected, returning to screen\n");
        break;
    }


    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->MarkOnlinePopupClosed();
}
// 0x838CF128
void BackEndState_Sidekick::SignInPromptCallback(int popupId, int buttonIndex, void *pObject)
{
    switch ((unsigned int)buttonIndex)
    {
    case 0:
        {
            XCORE_PRINT("FE", "[Sidekick:Online] Sign in selected, sending message\n");
            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_EnterOnline();
            manager.SendMessage(message);
        }
        break;

    case 1:

        XCORE_PRINT("FE", "[Sidekick:Online] Cancel selected, returning to screen\n");
        break;
    }
}


/// Loads the thumbnails of a media mode's slots (slots 0 to the maximum) into the front end picture list.
/// \param mode  The browser mode.
// 0x838CF268
void BackEndState_Sidekick::SetupMyMediaScreen(BE::ProfileBackEnd::eBrowserMode mode)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    eastl::string jpgPathName;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();


    int numFiles = profileBackEnd->GetMaxBrowserFileCount(mode) + 1;
    for (int i = 0; i < numFiles; i++)
    {
        if (profileBackEnd->IsSlotFull(mode, i))
        {
            if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
            {
                jpgPathName = profileBackEnd->GetBrowserFileName(mode, i);
                jpgPathName.append("THUMB.JPG");

                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());


                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
            else
            {

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile("data/fe/source/images/mediasave/MEDIASAVEEMPTY.JPG", 142.0f, 79.0f));
            }
        }
    }
    fePic->Setup(profileBackEnd->GetBrowserFileCount(mode));
}
// 0x838CF4C0
void BackEndState_Sidekick::DeleteSetMediaIndex(int mode)
{
    int index = GetMediaSelectedIndex();
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    profileBackEnd->RemoveBrowserFile((BE::ProfileBackEnd::eBrowserMode)mode, index);
    SetMediaDeletionReload(true);
}
// 0x838CF518
void BackEndState_Sidekick::SetServerMediaInfo(unsigned int index, __int64 userId, __int64 blobId, __int64 thumbnailId, const char *name, int views, int votes, float rating)
{
    XCORE_ASSERT(index < mServerMediaInfo.size());

    mServerMediaInfo[index].userId = userId;
    mServerMediaInfo[index].blobId = blobId;
    mServerMediaInfo[index].thumbnailId = thumbnailId;
    rw::core::stdc::Snprintf(mServerMediaInfo[index].userName, sizeof(mServerMediaInfo[index].userName), name); // the name is the format string: shipped code, kept
    mServerMediaInfo[index].views = views;
    mServerMediaInfo[index].votes = votes;
    mServerMediaInfo[index].rating = rating;
}

#line 2212
// 0x838CF648
void BackEndState_Sidekick::ResetServerMediaInfo()
{
    for (unsigned int i = 0; i < mServerMediaInfo.size(); i++)
    {
        SetServerMediaInfo(i, -1, 0, 0, "", 0, 0, 0.0f);
    }
}
// 0x838CF6D0
int BackEndState_Sidekick::GetServerMediaBlobIDSlotsFilled()
{
    int count = 0;
    for (int i = 0; i < (int)mServerMediaInfo.size(); i++)
    {
        if (GetServerMediaBlobID(i) != 0)
            count++;
        else
            break;
    }
    return count;
}

/// Incoming calls are ignored in free skate, online and tutorial game modes, in the main menu and online.
// 0x838CF758
bool BackEndState_Sidekick::ShouldIgnoreIncomingCalls()
{
    bool flag = false;
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    switch (gameBackEnd->GetGameMode())
    {
    case BE::CommonBackEnd::GM_NoProfileFreeSkate:
    case BE::CommonBackEnd::GM_ProfileFreeSkate:
    case BE::CommonBackEnd::GM_OnlineFreeSkate:
    case BE::CommonBackEnd::GM_OnlineChallenge:
        flag = true;
        break;
    default:
        flag = false;
    }
    if (Net::IsInMainMenu() || Net::IsInOnlineGame())
    {
        flag = true;
    }
    return flag;
}
// 0x838CF800
void BackEndState_Sidekick::CreateVideoThumbnailToSidekick(const void *data, unsigned int dataSize)
{

    xcore::Allocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_FE);
    mVideoThumbnailDataSize = dataSize;
    mVideoThumbnailData = allocator.Alloc(mVideoThumbnailDataSize, "VideoThumbnailData", 0);
    rw::core::stdc::MemCopy(mVideoThumbnailData, data, dataSize);
}

#line 2265
// 0x838CF8A8
void BackEndState_Sidekick::DeleteVideoThumbnailFromSidekick()
{

    xcore::Allocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_FE);
    allocator.Free(mVideoThumbnailData, mVideoThumbnailDataSize);
    mVideoThumbnailDataSize = 0;
}

} // namespace Sk8
