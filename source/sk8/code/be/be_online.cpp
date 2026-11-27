// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BE::OnlineBackEnd: online state shared with the game (game/event type, challenge keys,
/// timers, VOIP), the online error and confirmation popups and their callbacks, and the media
/// downloadables that receive photos and videos from the servers.
#include "be_online.h"

#include "be_fe.h"
#include "be_game.h"
#include "netattributes.h"
#include "netchallenge.h"
#include "netmemory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/replay/bestate_replay.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fesl/gamemanager/gamemanagerplayer.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include "rw/core/timer/detail/inlines.h"

#include <string.h>
#include <xbox.h>
#include <xtl.h>

namespace Sk8 {
namespace BE {

eOnlineGameType OnlineBackEnd::mOnlineGameType = eONLINE_NO_GAME_TYPE;
eOnlineChallengeType OnlineBackEnd::mOnlineChallengeType = eONLINE_NO_CHALLENGE_TYPE;
Sk8::Challenge::eChallengeTypes OnlineBackEnd::mEventType = Sk8::Challenge::eChallengeTypes_Unknown;
eTOS_states OnlineBackEnd::mTOSstate = eTOS_VIEW;
eOnlineProfileType OnlineBackEnd::mProfileType = eONLINE_PROFILE_EXTERNAL;
bool OnlineBackEnd::mLoadingScreenLoaded;
bool OnlineBackEnd::mCloseLoadingScreen;
bool OnlineBackEnd::mIsLobbySkate;
eOnlineConnectionState OnlineBackEnd::mOnlineState;

/// Localization string ids (LocalizerManager string hashes) of the upload/download popup texts.
enum
{
    kLocIdFindingServers = 0x0EDF0A76,      ///< Upload popup: looking for an upload server.
    kLocIdWaitingForNextAttempt = 0x69FA1944, ///< Upload popup: waiting to retry.
    kLocIdUploading = 0xD959AA9D,           ///< Upload popup: upload progress.
    kLocIdDownloading = 0x4AD37550,         ///< Download popup: download percentage.
    kLocIdInviteNonActiveController = 0x453CF549 ///< Invite popup for a controller that is not the active one.
};

/// HTTP status of a successful download.
enum { kHttpResultOK = 200 };

// 0x83873B48
void OnlineBackEnd::Init()
{
    mDownloadToSavePhoto = new ("DownloadToSavePhoto") PhotoSaveDownloadable();
    mDownloadToViewPhoto = new ("DownloadToViewPhoto") PhotoViewDownloadable();
    mDownloadToSaveVideo = new ("DownloadToSaveVideo") VideoSaveDownloadable();
    mDownloadToViewSinglePhoto = new ("DownloadToViewSinglePhoto") SinglePhotoViewDownloadable();
    mPhotoMode = eOPM_NONE;
    mVideoMode = eOVM_NONE;
    mChallengeKeys.clear();
    mPostEventTimer.Reset();
    mLockedRoomInterval = 0;
    mHurryInterval = 0;
    mPostEventDisplayInterval = 0;
    mGameStartTime = 0;
    mGameLockTime = 0;
    mLocationChangeTime = 0;
    mDownloadPercent = 0;
    mSkateTVPopupID = -1;
    mOnlineGameErrorPopupID = -1;

    mGameInvite.Reset();

}
// 0x83873D60
eOnlineConnectionState OnlineBackEnd::GetOnlineConnectionState()
{
    return mOnlineState;
}
// 0x83873D78
void OnlineBackEnd::SetOnlineConnectionState(eOnlineConnectionState onlineState)
{
    mOnlineState = onlineState;
}
// 0x83873D98
void OnlineBackEnd::SetEventType(Sk8::Challenge::eChallengeTypes eventType)
{
    mEventType = eventType;
    GenerateChallengeKeys();
}
// 0x83873DD8
eOnlineVOIPStatus OnlineBackEnd::GetVOIPStatus(__int64 id)
{


    if (Net::GetPlayer(id) == NULL)
        return eONLINE_VOIP_DISABLED;

    Fesl::GameManagerSpeakerStatus status = Net::GetPlayer(id)->GetSpeakingStatus();
    switch (status)
    {
        case Fesl::GAMEMANAGER_SPEAKER_STATUS_DISABLED:
            return eONLINE_VOIP_DISABLED;
        case Fesl::GAMEMANAGER_SPEAKER_STATUS_ENABLED:
            return eONLINE_VOIP_ENABLED;
        case Fesl::GAMEMANAGER_SPEAKER_STATUS_SPEAKING:
            return eONLINE_VOIP_SPEAKING;
        case Fesl::GAMEMANAGER_SPEAKER_STATUS_MUTED:
            return eONLINE_VOIP_MUTED;
        default:

            XCORE_ASSERT_MSG(false, "Invalid VOIP status returned by FESL!");
            return eONLINE_VOIP_DISABLED;
    }
}
// 0x83873ED0
void OnlineBackEnd::StartPostEventTimer(unsigned int time)
{
    mPostEventTime = time;
    mPostEventTimer.Restart();
}
// 0x83873F10
unsigned __int64 OnlineBackEnd::GetPostEventDisplayTime()
{
    unsigned __int64 timeLeft = mPostEventTime - mPostEventTimer.GetElapsedTime();
    if (timeLeft <= 0) // unsigned: the time has run out
    {
        mPostEventTimer.Stop();
    }
    return timeLeft;
}

// 0x8390A628
/// Orders two challenges by the localized name of their location (challenges without a location id are never "less").
bool SortChallengeByLocationID::operator()(const unsigned __int64 &k1, const unsigned __int64 &k2) const
{
    Attrib::Gen::challenges challengeInfo1(k1, 0);
    Attrib::Gen::challenges challengeInfo2(k2, 0);
    if (challengeInfo1.LocationID() != NULL && challengeInfo2.LocationID() != NULL)
    {
        const char *stringID1 = challengeInfo1.LocationID();
        const char *stringID2 = challengeInfo2.LocationID();



        unsigned int stringHash1 = EA::Localizer::LocalizerManager::StringHash(stringID1);
        unsigned int stringHash2 = EA::Localizer::LocalizerManager::StringHash(stringID2);


        char location1[64] = { 0 };
        char location2[64] = { 0 };
        EA::Localizer::LocalizerManager::FormatString(location1, stringHash1);
        EA::Localizer::LocalizerManager::FormatString(location2, stringHash2);

        // SortAsciiStringCompare takes pointers to the string pointers (qsort style).
        char *loc1 = location1;
        char *loc2 = location2;


        int cmp = EA::Localizer::LocalizerManager::SortAsciiStringCompare(&loc1, &loc2);
        if (cmp < 0)
        {
            return true;
        }
    }
    return false;
}

// 0x83873F70
void OnlineBackEnd::GenerateChallengeKeys()
{
    mChallengeKeys.clear();
    Sk8::Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(mEventType, mChallengeKeys);
    SortChallenges(SortChallengeByLocationID());
}
// 0x83873FD8
void OnlineBackEnd::UpdateData()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    if (gameBackEnd->GetIsNetworkGame())
    {
        // Game and event type from the network game attributes.
        bool ranked = Net::GetAttributeValueBool(Net::Attribute_IsRanked);
        if (ranked)
        {
            mOnlineGameType = eONLINE_RANKED;
        }
        else
        {
            mOnlineGameType = eONLINE_UNRANKED;
        }


        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
        mEventType = Net::GetSk8ChallengeType(challengeType);

        if (challengeType == Net::Challenge_OnlineFreeSkate)
        {
            mOnlineGameType = eONLINE_FREESKATE;
            GenerateChallengeKeys();
        }
    }
}
// 0x838740A0
void OnlineBackEnd::ShowErrorDialog(eOnlineErrorCode err)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    FE::InviteChyron *chyron = fe.GetInviteChyron();
    switch (err)
    {
        case eONLINE_ERROR_LOAD_PROFILE_FROM_GUIDE:

            XCORE_PRINT("Plasma", "eONLINE_ERROR_LOAD_PROFILE_FROM_GUIDE");
            fe.OpenPopup(FE::eSk8FEPopup_Online_Error_LoadProfileFromGuide);

            break;
        case eONLINE_ERROR_LOAD_VIDEO_FROM_GUIDE:

            XCORE_PRINT("Plasma", "eONLINE_ERROR_LOAD_VIDEO_FROM_GUIDE");
            fe.OpenPopup(FE::eSk8FEPopup_Online_Error_LoadVideoFromGuide);

            break;
        case eONLINE_ERROR_LOAD_SKATE_TV_FROM_GUIDE:

            XCORE_PRINT("Plasma", "eONLINE_ERROR_LOAD_SKATE_TV_FROM_GUIDE");
            fe.OpenPopup(FE::eSk8FEPopup_Online_Error_LoadSkateTVFromGuide);

            break;
        case eONLINE_ERROR_PS3AGE_RESTRICTION:

            XCORE_PRINT("Plasma", "eONLINE_ERROR_PS3AGE_RESTRICTION");
            fe.OpenPopup(FE::eSk8FEPopup_Online_ErrorPS3Age, MainMenuAutoSignInFailedCallback);

            break;
        case eONLINE_ERROR_NO_NETWORK_CABLE:

            XCORE_PRINT("Plasma", "No network cable plugged in");
            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_NoNetworkCable, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_NoNetworkCable);
            }

            break;
        case eONLINE_ERROR_CONN_CAN_NOT_CONNECT:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_CONN_CAN_NOT_CONNECT\n");
            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedEAServers, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedEAServers);
            }

            break;
        case eONLINE_ERROR_CONN_SERVICE_NOT_AVAILABLE:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_CONN_SERVICE_NOT_AVAILABLE\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_CONN_NOT_VALID_PROFILE:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_CONN_NOT_VALID_PROFILE\n");

            if (Net::IsInMainMenu())
            {
                if (kbEnableDownloadableDEMO)
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_InvalidGamerTagDemo, MainMenuAutoSignInFailedCallback);
                }
                else
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_InvalidGamerTag, MainMenuAutoSignInFailedCallback);
                }

            }
            else
            {
                if (kbEnableDownloadableDEMO)
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_InvalidGamerTagDemo);
                }
                else
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_InvalidGamerTag);
                }
            }












            break;
            // Sign-in errors: in the main menu the popup tells the flow that the automatic sign-in
            // failed (MainMenuAutoSignInFailedCallback).
        case eONLINE_ERROR_CONN_Unknown:



















            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_CONN_Unknown\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_ACCT_AUTH_FAIL:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_ACCT_AUTH_FAIL\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_ACCT_DISABLED:











            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_ACCT_DISABLED\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_ACCT_BANNED:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_ACCT_BANNED\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_ACCT_DEACTIVATED:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_ACCT_DEACTIVATED\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_UNABLE_TO_SIGNIN:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_UNABLE_TO_SIGNIN\n");

            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInFailedXbox360);
            }











            break;
        case eONLINE_ERROR_SIGNIN_CANCELLED:

            XCORE_PRINT("Plasma", "INFO:ShowErrordialog eONLINE_ERROR_SIGNIN_CANCELLED\n");
            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInCancelled, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_SignInCancelled);
            }

            break;
        case eONLINE_ERROR_GENERIC_CREATE_ACCOUNT:

            XCORE_PRINT("Plasma", "INFO:ShowErrordialog eONLINE_ERROR_GENERIC_CREATE_ACCOUNT\n");
            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_ErrorCreateAccountGeneric, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_ErrorCreateAccountGeneric);
            }

            break;
        case eONLINE_ERROR_INVALID_BIRTHDATE:

            XCORE_PRINT("Plasma", "INFO:ShowErrordialog eONLINE_ERROR_INVALID_BIRTHDATE\n");
            if (Net::IsInMainMenu())
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_InvalidBirthdate, MainMenuAutoSignInFailedCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_InvalidBirthdate);
            }

            break;
        case eONLINE_ERROR_GAME_LEFT:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_GAME_LEFT\n");
            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_GameLeft);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_GameLeft);
            }

            break;
        case eONLINE_ERROR_KICKED_BY_GAME_HOST:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_LEAVE_GAME_DISCONNECTED\n");
            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_KickedByHost);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_KickedByHost);
            }

            break;
        case eONLINE_ERROR_KICKED_FOR_INACTIVITY:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_LEAVE_GAME_KICKED\n");
            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_KickedInactivity);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_KickedInactivity);
            }

            break;
        case eONLINE_ERROR_KICKED_FOR_DIRTY_DISC:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_LEAVE_GAME_NO_ACTIVITY_TIMEOUT\n");
            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_KickedDirtyDisc);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_KickedDirtyDisc);
            }

            break;
        case eONLINE_ERROR_KICKED_UNKNOWN:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog  eONLINE_ERROR_LEAVE_GAME_OTHER_REASON\n");
            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_GameLeft);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_GameLeft);
            }

            break;
        case eONLINE_ERROR_DISCONNECT_FROM_EA_SERVER:

            XCORE_PRINT("Plasma", "INFO:ShowErrorDialog eONLINE_ERROR_DISCONNECT_FROM_EA_SERVER\n");

            if (!Net::IsNetworkCableConnected())
            {
                XCORE_PRINT("Plasma", "===== This is cable pull during sign in\n");

                if (Net::IsInMainMenu())
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_Error_SignInCablePull, MainMenuAutoSignInFailedCallback);
                }
                else if (be.GetState() != FE::eSk8HUDState_Idle)
                {


                    fe.OpenPopup(FE::eSk8FEPopup_Online_Error_SignInCablePull);
                }
                else
                {
                    chyron->Display(FE::eSk8FEPopup_Online_Error_SignInCablePull);
                }
                // Idle HUD (no front-end state up): the invite chyron shows the message instead of a popup.
            }
            else
            {


























                if (Net::IsInOnlineGame())
                {
                    OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_DisconnectFromEAOnlineGame);
                }
                else if (be.GetState() != FE::eSk8HUDState_Idle)
                {


                    if (Net::IsInMainMenu())
                    {
                        fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectFromEA, MainMenuAutoSignInFailedCallback);
                    }
                    else
                    {
                        fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectFromEA);
                    }

                }
                else
                {
                    chyron->Display(FE::eSk8FEPopup_Online_Error_DisconnectFromEA);
                }
            }


            break;
        case eONLINE_ERROR_DISCONNECT_FROM_SERVICE_PROVIDER:

            // Still signed in locally: the cable was pulled (signed out or still on Live: nothing to show).























            if (XUserGetSigninState(Net::Xbox2_GetUserIndex()) == eXUserSigninState_SignedInLocally)
            {
                XCORE_PRINT("Plasma", "===== This is cable pull\n");
                if (Net::IsInOnlineGame())
                {
                    OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_DisconnectFromXBL);
                }
                else
                {

                    FEBackEnd *feBackEnd = (FEBackEnd *)BackEndManager::GetInterface(BE_MODULE_FE);
                    if (Net::IsInMainMenu() && !feBackEnd->IsBootFlowExecuted())
                    {
                        fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectFromXBL_SP, MainMenuAutoSignInFailedCallback);
                    }
                    else if (be.GetState() != FE::eSk8HUDState_Idle)
                    {


                        fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectFromXBL_SP);
                    }
                    else
                    {
                        chyron->Display(FE::eSk8FEPopup_Online_Error_DisconnectFromXBL_SP);
                    }
                }
            }
            else if (XUserGetSigninState(Net::Xbox2_GetUserIndex()) == eXUserSigninState_NotSignedIn)
            {

                XCORE_PRINT("Plasma", "===== User signed out\n");
            }
            else
            {
                XCORE_PRINT("Plasma", "===== User still connected to xbox live\n");
            }




            break;
        case eONLINE_ERROR_DISCONNECT_BY_USER:

            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_DisconnectByUser);
            }
            else if (be.GetState() != FE::eSk8HUDState_Idle)
            {


                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectByUser);
            }
            else
            {
                chyron->Display(FE::eSk8FEPopup_Online_Error_DisconnectByUser);
            }


            break;
        case eONLINE_ERROR_DISCONNECT_BANNED:

            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_DisconnectBanned);
            }
            else if (be.GetState() != FE::eSk8HUDState_Idle)
            {


                if (Net::IsInMainMenu())
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectBanned, MainMenuAutoSignInFailedCallback);
                }
                else
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectBanned);
                }

            }
            else
            {
                chyron->Display(FE::eSk8FEPopup_Online_Error_DisconnectBanned);
            }

            break;
        case eONLINE_ERROR_DISCONNECT_FORCED_LOGOFF:

            if (Net::IsInOnlineGame())
            {
                OpenOnlineGameError(FE::eSk8FEPopup_Online_Error_DisconnectForcedOnlineGame);
            }
            else if (be.GetState() != FE::eSk8HUDState_Idle)
            {


                if (Net::IsInMainMenu())
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectForced, MainMenuAutoSignInFailedCallback);
                }
                else
                {
                    fe.OpenPopup(FE::eSk8FEPopup_Online_Error_DisconnectForced);
                }

            }
            else
            {
                chyron->Display(FE::eSk8FEPopup_Online_Error_DisconnectForced);
            }

            break;
        case eONLINE_ERROR_NO_WATCHABLE_GAME:
        case eONLINE_ERROR_QUICKMATCH_NO_RB_OR_GAME:

            fe.OpenPopup(FE::eSk8FEPopup_Online_QuickMatchNoMatch);
            break;
        case eONLINE_ERROR_NO_GAME_SERVER:
        case eONLINE_ERROR_UNABLE_TO_CONNECT_TO_RB:


            OpenOnlineGameError(FE::eSk8FEPopup_Online_CannotConnectToGame);
            break;
        case eONLINE_ERROR_SESSION_IS_FULL:


            OpenOnlineGameError(FE::eSk8FEPopup_Online_SessionFullError);
            break;
        case eONLINE_ERROR_EVENT_HAS_STARTED:


            OpenOnlineGameError(FE::eSk8FEPopup_Online_EventStartedError);
            break;
        case eONLINE_ERROR_NO_FILESERVER_FOR_UPLOAD:


            if (kbEnableDownloadableDEMO)
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_NoUploadServerDemo, BackEndState_Replay::RenderToWebCompleteCallback);
            }
            else
            {
                fe.OpenPopup(FE::eSk8FEPopup_Online_Error_NoUploadServer, BackEndState_Replay::RenderToWebCompleteCallback);
            }


            break;
        case eONLINE_ERROR_CANNOT_JOIN_SPECTATOR:

            OpenOnlineGameError(FE::eSk8FEPopup_Online_CannotJoinSpectator);
            break;
        default:




            fe.OpenPopup(FE::eSk8FEPopup_Online_GenericError);
            break;
    }

}
// 0x83874E90
void OnlineBackEnd::OpenOnlineGameError(Sk8::FE::eSk8FEPopup popupTemplate)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    xcore::ConsolePrintFunction("fe.EnableRenderBackground true OnlineBackEnd::OpenOnlineGameError\n");
    fe.EnableRenderBackground(true);
    if (mOnlineGameErrorPopupID != -1) // one game error popup at a time; its callback returns to the FE
    {
        fe.ClosePopup(mOnlineGameErrorPopupID);
        mOnlineGameErrorPopupID = -1;
    }
    mOnlineGameErrorPopupID = fe.OpenPopup(popupTemplate, OnlineGameDisconnectCallback);
}
// 0x83874F28
void OnlineBackEnd::OpenUploadPopup()
{
    char formattedName[512];
    unsigned int length;
    unsigned int loc_id = kLocIdFindingServers;

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, 0);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");




    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_UploadMessage, formattedName, CancelUploadPopup, UpdateUploadPopupStatus);
}
// 0x83874FD8
void OnlineBackEnd::OpenDownloadPopup()
{
    char formattedName[512];
    unsigned int length;
    unsigned int loc_id = kLocIdDownloading;

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, 0);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");




    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_DownloadMessage, formattedName, NULL, SetDownloadPopupPercentDialogue);
}

// 0x83875088
void OnlineBackEnd::ShowUploadingCancelledPopup()
{
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().UnlockInput();
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadCancelled);
}
// 0x838750C8
void OnlineBackEnd::ShowUploadingErrorPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadError);
}
// 0x83875100
void OnlineBackEnd::OpenTOSDeclinedPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_TOS_Declined, TOSDeclinedCallback);
}
// 0x83875148
void OnlineBackEnd::ClosePopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mPopupID >= 0)
    {
        fe.ClosePopup(mPopupID);
        mPopupID = -1;
    }
    if (mSkateTVPopupID >= 0)
    {
        fe.ClosePopup(mSkateTVPopupID);
        mSkateTVPopupID = -1;
    }
}
// 0x838751C8
void OnlineBackEnd::ClearPopupId()
{
    mSkateTVPopupID = -1;
}

// 0x838751E0
void OnlineBackEnd::OpenSkateTVLeaveGameConfirmPopup(eSkateTVError error)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    if (mSkateTVPopupID >= 0)
    {
        fe.ClosePopup(mSkateTVPopupID);
        mSkateTVPopupID = -1;
    }
    switch (error)
    {
        case eSTVE_NO_PARTICIPANT:

            mSkateTVPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_SkateTVLeaveGame, this, SkateTVLeaveGameCallback);

            break;
        case eSTVE_FRIEND_LEFT_GAME:

            mSkateTVPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_SkateTVConfirmLeaveGame, this, SkateTVLeaveGameConfirmCallback);
            break;
    }





}
// 0x838752B0
void OnlineBackEnd::SkateTVLeaveGameConfirmCallback(int popupId, int buttonindex, void *pObject)
{
    OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)pObject;
    onlineBackEnd->ClearPopupId();
    switch (buttonindex)
    {
        case 0:

            XCORE_PRINT("FE", "SkateTVLeaveGameConfirmCallback Confirmation Popup Callback received, NO clear pending game invite\n");

            break;
        case 1:

            XCORE_PRINT("FE", "SkateTVLeaveGameConfirmCallback Confirmation Popup Callback received, yes, leave game\n");
            SK8App->EnterFE();
            break;
    }
}
// 0x83875388
void OnlineBackEnd::SkateTVLeaveGameCallback(int popupId, int buttonindex, void *pObject)
{
    OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)pObject;
    onlineBackEnd->ClearPopupId();
    XCORE_PRINT("FE", "SkateTVLeaveGameCallback Confirmation Popup Callback received, ok, returning to Sidekick\n");
    SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterMainFE_OpenSmartPhone());
}

// 0x83875458
void OnlineBackEnd::OpenSigninConfirmPopup()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_ConfirmSignin, SigninConfirmCallback);
}
// 0x838754A0
void OnlineBackEnd::SigninConfirmCallback(int popupId, int buttonindex, void *pObject)
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    switch (buttonindex)
    {
        case 0: // sign in to join the invited game
        {
            XCORE_PRINT("FE", "Signin Confirmation Popup Callback received, joining game\n");
            Flow::StateMessage_EnterOnline *signIn = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_EnterOnline();
            signIn->mAllowCancel = false;
            manager.SendMessage(signIn);
        }
            break;
        case 1: // drop the pending game invite
        {
            OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
            onlineBackEnd->ClearCachedGameInvite();

            XCORE_PRINT("FE", "Signin Confirmation Popup Callback received, NO clear pending game invite\n");
            Flow::StateMessage *clearGameInvite = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ClearGameInvite();
            manager.SendMessage(clearGameInvite);
        }
            break;
    }
}
// 0x83875670
void OnlineBackEnd::OpenGameInviteConfirmPopup(Sk8::Net::GameInvite invite)
{
    mGameInvite = invite;

    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    bool HasDataToSave = gameBackEnd->GetGameMode() == CommonBackEnd::GM_SinglePlayer; // unused

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    mPopupID = fe.OpenPopup(FE::eSk8FEPopup_Online_ConfirmGameInviteFromMainMenu, GameInviteConfirmFromMainMenuCallback);


}
// 0x83875718
void OnlineBackEnd::OpenGameInviteNonActiveControllerPopup(Sk8::Net::GameInvite invite)
{
    mGameInvite = invite;

    char valText[256];
    valText[0] = '\0';
    unsigned int loc_id = 0;
    // The invite was accepted with a controller that is not the active one: the popup names the
    // invited gamer tag, and confirming it reboots the title into the invite.
    char gamerTagName[32];
    DWORD lError;
    lError = XUserGetName(mGameInvite.mUserIndex, gamerTagName, sizeof(gamerTagName));

    if (lError == ERROR_SUCCESS)
    {
        loc_id = kLocIdInviteNonActiveController;
        if (loc_id != 0)
        {
            EA::Localizer::LocalizerManager::FormatString(valText, loc_id, gamerTagName);
        }

        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_Online_GameInviteNonActiveController, valText, GameInviteNonActiveControllerCallback);
    }
}
// 0x838757F8
void OnlineBackEnd::GameInviteConfirmed()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *joinGame = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_JoinGameInvite(mGameInvite);
    manager.SendMessage(joinGame);
    mGameInvite.Reset();
}
// 0x838758E8
void OnlineBackEnd::GameInviteNonActiveControllerConfirmed()
{


    SK8App->RebootTitle(&mGameInvite);

}
// 0x83875920
void OnlineBackEnd::GameInviteConfirmFromGameCallback(int popupId, int buttonindex, void *pObject)
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *clearGameInvite = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ClearGameInvite();
    manager.SendMessage(clearGameInvite);
    switch (buttonindex)
    {
        case 0: // join: abandon the running challenge, then join in online free skate
        {
            XCORE_PRINT("FE", "Online Game Invite Confirmation Popup Callback received, joining game\n");
            GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
            gameBackEnd->SetGameMode(CommonBackEnd::GM_OnlineFreeSkate);

            cMsgAbandonChallenge msg(false);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
            onlineBackEnd->GameInviteConfirmed();
            break;
        }
        case 1:
            XCORE_PRINT("FE", "Online Game Invite Confirmation Popup Callback received, doing nothing\n");
            break;
    }
}
// 0x83875AC0
void OnlineBackEnd::GameInviteConfirmFromMainMenuCallback(int popupId, int buttonindex, void *pObject)
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *clearGameInvite = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ClearGameInvite();
    manager.SendMessage(clearGameInvite);
    switch (buttonindex)
    {
        case 0:
            XCORE_PRINT("FE", "Online Game Invite Confirmation Popup Callback received, joining game\n");

            TheSimulation::Get().GetChallengeSys().QuittingToFE();

            cMsgAbandonChallenge msg(true);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

            OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
            onlineBackEnd->GameInviteConfirmed();
    }
}
// 0x83875C10
void OnlineBackEnd::GameInviteNonActiveControllerCallback(int popupId, int buttonindex, void *pObject)
{
    switch (buttonindex)
    {
        case 0:
            XCORE_PRINT("FE", "Online Game Invite Confirmation Popup Callback received, joining game\n");
            OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
            onlineBackEnd->GameInviteNonActiveControllerConfirmed();
    }
}
// 0x83875C98
bool OnlineBackEnd::CanShowCustomGamerCard()
{
    bool isOk = false; // free skate, sidekick or main menu; never in an online game; only while connected

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    if (!be.IsStackEmpty() && (be.GetState() == FE::eSk8HUDState_Idle || be.GetState() == FE::eSk8HUDState_Sidekick || be.GetState() == FE::eSk8HUDState_MainMenu))
    {
        isOk = true;
    }

    if (Net::IsInOnlineGame())
    {
        isOk = false;
    }

    if (!Net::IsConnected())
    {
        isOk = false;
    }
    return isOk;
}


// 0x83875D48
/// Update callback of the upload popup: refreshes its text from the upload status.
void OnlineBackEnd::UpdateUploadPopupStatus(int screenId, int buttonIndex, void *pObject)
{
    OnlineBackEnd *onlineBE = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
    onlineBE->SetUploadPopupText(kLocIdUploading);
}
// 0x83875D90
void OnlineBackEnd::SetUploadPopupText(unsigned int loc_id)
{
    char formattedName[512];
    unsigned int length;
    // Text for the upload state; other states leave the popup unchanged. loc_id is the
    // text while uploading.
    switch (mUploadStatus.state)
    {
        case Net::US_FINDING_SERVERS:
        {

            loc_id = kLocIdFindingServers;
        }
            break;
        case Net::US_WAITING_FOR_NEXT_ATTEMPT:
        {

            loc_id = kLocIdWaitingForNextAttempt;
        }
            break;
        case Net::US_UPLOADING:
            break;
        default:
            return;
    }


    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, mUploadStatus.param);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetActivePopup()->SetDescription(formattedName);
    fe.GetActivePopup()->Refresh();
}

// 0x83875EB0
void OnlineBackEnd::SetDownloadPopupPercentDialogue(int screenid, int buttonIndex, void *pObject)
{
    char formattedName[512];
    unsigned int length;
    // Update callback of the download popup; closes it when the connection is lost.
    int percent = -1;

    unsigned int loc_id = kLocIdDownloading;
    OnlineBackEnd *onlineBE = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
    percent = onlineBE->GetDownloadPercentComplete();

    XCORE_ASSERT_MSG(percent >= 0 && percent <= 100, "Percent should always be from 0 - 100");

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, percent);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetActivePopup()->SetDescription(formattedName);
    fe.GetActivePopup()->Refresh();


    if (!Net::IsConnected())
    {
        onlineBE->ClosePopup();
    }
}
// 0x83875FF0
void OnlineBackEnd::OnlineGameDisconnectCallback(int popupId, int buttonindex, void *pObject)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    xcore::ConsolePrintFunction("fe.EnableRenderBackground false OnlineBackEnd::OnlineGameDisconnectCallback\n");
    fe.EnableRenderBackground(false);


    XCORE_PRINT("FE", "Online Game Disconnect Popup Callback received, back to FE\n");

    OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
    onlineBackEnd->UpdateData();


    SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterMainFE_OpenSmartPhone());

}
// 0x838760E8
void OnlineBackEnd::OnlineGameSignoutCallback(int popupId, int buttonindex, void *pObject)
{
    XCORE_PRINT("FE", "User signed out of online game, returning to main FE");
    OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
    onlineBackEnd->UpdateData();

    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    gameBackEnd->SetGameMode(CommonBackEnd::GM_ProfileFreeSkate);

    FEBackEnd *feBackEnd = (FEBackEnd *)BackEndManager::GetInterface(BE_MODULE_FE);
    feBackEnd->SetFEState(FEBackEnd::eFE_STATE_EXIT_GAME);
    SK8App->EnterFE();
}
// 0x838761A0
void OnlineBackEnd::MainMenuAutoSignInFailedCallback(int popupId, int buttonIndex, void *pObject)
{
    XCORE_PRINT("FE", "Main Menu auto sign in failed, signalling flow to continue\n");
    SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_SignInFailedCallback());
}
// 0x83876260
void OnlineBackEnd::TOSDeclinedCallback(int popupid, int buttonIndex, void *pObject)
{
    Flow::StateMessage_FE_ConfirmTOSResponse *tos = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ConfirmTOSResponse();
    Flow::Manager &manager = SK8App->GetFlowMan();

    switch (buttonIndex)
    {
        case 0: // view the terms of service again
            XCORE_PRINT("FE", "View Terms of Service selected\n");
            tos->mTOSRejected = false;
            break;

        case 1: // go on without them: drop any pending game invite
        {
            XCORE_PRINT("FE", "User is ok with not showing TOS\n");
            tos->mTOSRejected = true;


            Net::ClearPendingGameInvite();

            if (manager.IsActive(Flow::STATE_SmartPhone))
            {
                Flow::StateMessage *clearGameInvite = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_ClearGameInvite();
                manager.SendMessage(clearGameInvite);
            }
        }

            break;
        default:
            XCORE_ASSERT_MSG(false, "Unknown popup selection %d\n", buttonIndex);
    }
    manager.SendMessage(tos);
}
// 0x83876470
Sk8::Net::Ptr<Sk8::Net::IDownloadable> OnlineBackEnd::GetDownloadedPhoto()
{
    switch (mPhotoMode)
    {
        case eOPM_VIEW:
            return mDownloadToViewPhoto;
        case eOPM_SAVE:
            return mDownloadToSavePhoto;
        default:
            XCORE_ASSERT_MSG(false, "Unknown for downloading photos");
    }
    return mDownloadToViewPhoto;
}
// 0x83876530
Sk8::Net::Ptr<Sk8::Net::IDownloadable> OnlineBackEnd::GetSingleDownloadedPhoto()
{
    XCORE_ASSERT_MSG(mPhotoMode == eOPM_VIEW, "ERROR: Online Backend Not in the correct view mode for grabbing a single-view downloaded pick. Current mode is %d.", mPhotoMode);
    return mDownloadToViewSinglePhoto;
}
// 0x838765B0
int OnlineBackEnd::GetGameLockTimeRemaining()
{
    unsigned __int64 serverTime = Net::GetServerTimeInSeconds();
    unsigned __int64 timeRemaining = 0;
    // Seconds left (0..100) in the current 120-second cycle before the game lock time.

    if (mGameLockTime > serverTime)
        timeRemaining = (mGameLockTime - serverTime) % 120;

    if (timeRemaining > 100)
        timeRemaining = 0;

    return (int)timeRemaining;
}
// 0x83876638
int OnlineBackEnd::GetLocationChangeTimeRemaining() const
{
    unsigned __int64 serverTime = Net::GetServerTimeInSeconds();
    unsigned __int64 timeRemaining = 0;
    // Seconds left (0..100) in the current 120-second cycle before the location change time.

    if (mLocationChangeTime > serverTime)
        timeRemaining = (mLocationChangeTime - serverTime) % 120;

    if (timeRemaining > 100)
        timeRemaining = 0;

    return (int)timeRemaining;
}
// 0x838766C0
void OnlineBackEnd::CancelUploadPopup(int screenId, int buttonIndex, void *pObject)
{
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().LockInput();
    // Cancel callback of the upload popup: locks the input and tells the flow to cancel the upload.
    Flow::StateMessage *cancel = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CancelUpload();
    SK8App->GetFlowMan().SendMessage(cancel);
}


// 0x83876778
MediaDownloadableBase::~MediaDownloadableBase()
{
}
// 0x838767B0
void *MediaDownloadableBase::CreateBuffer(unsigned int size)
{
    ReleaseBuffer();
    mSize = size;
    mBuffer = new (kMemCategory_FE, "MediaDownloadableBase", 0) char[size];
    return mBuffer;
}
// 0x83876820
void MediaDownloadableBase::DownloadProgress(int percentComplete)
{
    OnlineBackEnd *onlineBackEnd = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
    onlineBackEnd->SetDownloadPercentComplete(percentComplete);
}
// 0x83876860
void MediaDownloadableBase::ReleaseBuffer()
{
    if (mBuffer != NULL)
    {
        delete[] (char *)mBuffer;
        mBuffer = NULL;
        mSize = 0;
    }
}
// 0x838768C0
void PhotoSaveDownloadable::DownloadComplete(int httpResult, void *data, unsigned int size)
{
    XCORE_PRINT("FE", "PhotoSaveDownloadable - download complete [%d]!\n", httpResult);
    if (httpResult == kHttpResultOK) // arrived: open the photo save screen over the current one
    {
        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true;
        beInfo.mbKeepPreviousVisible = true;
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_OnlinePhotoSave, beInfo);
    }
}

// 0x83876988
/// A single photo to view has arrived: shows it in the replay viewer (top photos bar).
void SinglePhotoViewDownloadable::DownloadComplete(int httpResult, void *data, unsigned int size)
{
    XCORE_PRINT("FE", "PhotoViewDownloadable - download complete [%d]!\n", httpResult);
    if (httpResult == kHttpResultOK)
    {

        FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
        fePic->Reset();


        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineViewJPEGTexture", 0) FE::FEOnlineViewJPEGTexture(data, size, 640.0f, 360.0f));

        fePic->Setup(1);

        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true;

        BackEndState_Replay *replay = (BackEndState_Replay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
        if (SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetState() != FE::eSk8HUDState_Replay)
        {
            replay->SetReplayBar(BackEndState_Replay::eReplayType_TOP_PHOTO);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Replay, beInfo);
        }
    }
}
// 0x83876B08
void PhotoViewDownloadable::DownloadComplete(int httpResult, void *data, unsigned int size)
{
    XCORE_PRINT("FE", "PhotoViewDownloadable - download complete [%d]!\n", httpResult);
    // A photo to view has arrived: shows it in the replay viewer (online photos bar), then lets the viewer switch photos again.
    BackEndState_Replay *replay = (BackEndState_Replay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay);

    if (httpResult == kHttpResultOK)
    {
        FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();


        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineViewJPEGTexture", 0) FE::FEOnlineViewJPEGTexture(data, size, 640.0f, 360.0f));

        fePic->Setup(1);

        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true;

        if (SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetState() != FE::eSk8HUDState_Replay)
        {
            replay->SetReplayBar(BackEndState_Replay::eReplayType_VIEW_ONLINE_PHOTO);

            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_Replay, beInfo);
        }
    }

    replay->UnlockPhotoSwitching();
}
// 0x83876C88
void VideoSaveDownloadable::DownloadComplete(int httpResult, void *data, unsigned int size)
{
    XCORE_PRINT("FE", "VideoSaveDownloadable - download complete [%d]!\n", httpResult);
    if (httpResult == kHttpResultOK) // arrived: open the footage save screen over the current one
    {
        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true;
        beInfo.mbKeepPreviousVisible = true;
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_OnlineFootageSave, beInfo);
    }
}

} // namespace BE
} // namespace Sk8
