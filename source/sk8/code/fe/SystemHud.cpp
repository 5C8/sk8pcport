// (c) Electronic Arts. All Rights Reserved.
/// \file
/// XenonSystemHudMonitor: watches the Xbox 360 Guide through an XNotify listener (sign-in changes, Guide open and
/// close, Live connection, profile settings) and turns gamer card custom actions into front-end flow messages.

#include "systemhud.hpp"

#include "fe.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_online.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "Localizer/localizer.hpp"
#include "main/flow/flowmessages.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "net/NetUtil.h"
#include "rw/core/stdc/string.h"

#include <string.h>
#include <xbox.h>
#include <xonline.h>
#include <xtl.h>

/// game types (sk8-unopt.lib).
enum eActionId
{
    Action_ViewProfile = 0,
    Action_ViewReel = 1,
    Action_SkateTV = 2,
};

/// The front-end manager singleton.
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton.
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// The custom actions the monitor adds to a gamer card in the Guide (XCUSTOMACTION ids).
enum
{
    kGamercardAction_ViewProfile = 0,   ///< the user's skater profile
    kGamercardAction_ViewSkateReel = 1, ///< the user's skate reel
    kGamercardAction_WatchSkateTV = 2   ///< join the user's game (only when it is joinable)
};

/// Localized string hashes of the gamer card action texts.
enum
{
    kGamercardText_ViewProfile = 0x23ADF99D,
    kGamercardText_ViewSkateReel = 0x4C018014,
    kGamercardText_WatchSkateTV = 0x4FD187B4
};

bool XenonSystemHudMonitor::mbFirstTimeSignin = true;
signed char XenonSystemHudMonitor::nUserIndex = NOUSERINDEX;
bool XenonSystemHudMonitor::NotRebooting = true;
int XenonSystemHudMonitor::mPopupID = -1;
unsigned long XenonSystemHudMonitor::mControllerStatus[4] =
{
    ERROR_DEVICE_NOT_CONNECTED, ERROR_DEVICE_NOT_CONNECTED, ERROR_DEVICE_NOT_CONNECTED, ERROR_DEVICE_NOT_CONNECTED
};
bool XenonSystemHudMonitor::bSysUIActive;
void *XenonSystemHudMonitor::XNotifyHandle;
bool XenonSystemHudMonitor::pastSplash;
bool XenonSystemHudMonitor::bControllingUserHasSignedIn;
bool XenonSystemHudMonitor::bNonControllingUserHasSignedIn;
bool XenonSystemHudMonitor::bSignInHudShowing;
bool XenonSystemHudMonitor::bSigningInUser;
char XenonSystemHudMonitor::macSignedInUserName[16];
eSigninStates UserChangedStateManager;

// 0x83827418
/**
  \brief Creates the XNotify listener (system, Live and custom notifications) and registers the gamer card
         custom actions.
*/
void XenonSystemHudMonitor::Init()
{
    XCORE_ASSERT(XNotifyHandle == 0);
    XNotifyHandle = XNotifyCreateListener(XNOTIFY_SYSTEM | XNOTIFY_LIVE | XNOTIFY_CUSTOM);

    XCustomRegisterDynamicActions();
}












// 0x83827480
/**
  \brief Closes the XNotify listener.
*/
void XenonSystemHudMonitor::Close()
{
    CloseHandle(XNotifyHandle);
}
// 0x838274B0
void XenonSystemHudMonitor::Reset()
{
    bSysUIActive = false;
    mbFirstTimeSignin = true;
    pastSplash = false;
    bControllingUserHasSignedIn = false;
    bNonControllingUserHasSignedIn = false;
    bSignInHudShowing = false;
    bSigningInUser = false;
    nUserIndex = NOUSERINDEX;
    mPopupID = -1;

    macSignedInUserName[0] = '\0';
}













// 0x83827558
/**
  \brief Tells whether the controlling user is signed in.
  \param toLive  true: signed in to Xbox Live; false: signed in at all (locally or to Live).
  \return        Whether the user is signed in that way.
*/
bool XenonSystemHudMonitor::IsCurrentUserSignedIn(bool toLive)
{
    if (toLive)
        return XUserGetSigninState(GetUserIndex()) == eXUserSigninState_SignedInToLive;
    else
        return eXUserSigninState_NotSignedIn != XUserGetSigninState(GetUserIndex());
}












// 0x838275C8
/**
  \brief Tells whether the controlling user's account may use Xbox Live.
  \return  Whether the sign-in info has the Live-enabled flag.
*/
bool XenonSystemHudMonitor::IsCurrentUserLiveEnabled()
{
    XUSER_SIGNIN_INFO SigninInfo;
    XUserGetSigninInfo(GetUserIndex(), 0, &SigninInfo);
    return SigninInfo.dwInfoFlags == XUSER_INFO_FLAG_LIVE_ENABLED;
}














// 0x83827618
/**
  \brief Tells whether a user other than the controlling one is signed in on any controller.
  \return  Whether such a user was found.
*/
bool XenonSystemHudMonitor::IsNonControllingUserSignedIn()
{
    for (int i = 0; i < XUSER_MAX_COUNT; ++i)
    {

        if (GetUserIndex() != i)
        {

            if (XUserGetSigninState(i) != eXUserSigninState_NotSignedIn)
            {
                return true;
            }
        }
    }


    return false;
}
















// 0x83827690
/**
  \brief Records which users are already signed in when the game starts (the controlling one, the others).
*/
void XenonSystemHudMonitor::InitSignedInUsers()
{
    if (IsCurrentUserSignedIn(false))
    {

        bControllingUserHasSignedIn = true;
    }

    if (IsNonControllingUserSignedIn())
    {

        bNonControllingUserHasSignedIn = true;
    }
}














// 0x838276F0
/**
  \brief Steps the "signed-in user changed" sequence: after the message it moves back to the main menu, and once
         the game is past the splash screen the sequence ends and the game no longer counts as safe to reset.
*/
void XenonSystemHudMonitor::MaybeKickUserBackToMainMenu()
{
    if (UserChangedStateManager == NEWSIGNIN_STATE_REQUEST_MESSAGE)
    {
        UserChangedStateManager = NEWSIGNIN_STATE_MOVING_BACK_TO_MAIN;
    }
    else if (UserChangedStateManager == NEWSIGNIN_STATE_MOVING_BACK_TO_MAIN)
    {
        if (pastSplash)
        {
            UserChangedStateManager = NEWSIGNIN_STATE_IDLE;



            NotRebooting = false;
        }
    }
}














// 0x83827768
/**
  \brief Tells whether a forced reset is still allowed (false once the user-changed sequence ran).
  \return  NotRebooting.
*/
bool XenonSystemHudMonitor::IsOkayToForceReset()
{

    return NotRebooting;

}













// 0x83827778
/**
  \brief Signs the controlling user in: tells the memory card front end the sign-in is complete when the user
         already is, else opens the Guide's sign-in UI (the XN_SYS_UI notification completes it).
*/
void XenonSystemHudMonitor::SignInUser()
{
    if (IsCurrentUserSignedIn(false))
    {
        XCORE_ASSERT(EA::Memcard::MemcardManager::Get());
        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->OnSignInComplete();

    }
    else
    {
        XShowSigninUI(1, 0);
        bSigningInUser = true;
    }
}













// 0x83827818
/**
  \brief As SignInUser, for a Live sign-in: completes at once when the user is signed in to Live, else opens the
         Guide's sign-in UI.
*/
void XenonSystemHudMonitor::SignInUserToLive()
{

    if (IsCurrentUserSignedIn(true))
    {
        XCORE_ASSERT(EA::Memcard::MemcardManager::Get());
        EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->OnSignInComplete();
    }
    else
    {
        XShowSigninUI(1, 0);
        bSigningInUser = true;
    }
}


















// 0x838278B8
/**
  \brief The first sign-in of the controlling user: remembers the user's gamertag.
*/
void XenonSystemHudMonitor::OnInitialSignIn()
{
    unsigned long lError;
    signed char lnLockedUserIndex;


    lnLockedUserIndex = GetUserIndex();

    lError = XUserGetName(lnLockedUserIndex, macSignedInUserName, MAX_GAMERTAG_LENGTH);
    if (lError != ERROR_SUCCESS)
    {
        XCORE_ASSERT("SystemHUD: Update: XN_SYS_SIGNINCHANGED: Failed to Get Current User's XUID");
    }

    mbFirstTimeSignin = false;

}


















// 0x83827940
/**
  \brief Per-frame update: steps the user-changed sequence, handles the controlling user's first sign-in, then
         drains the XNotify queue (Guide open/close, sign-in changes, profile settings, Live connection, gamer card
         custom actions).
*/
void XenonSystemHudMonitor::Update()
{

    if (IsOkayToForceReset())
        MaybeKickUserBackToMainMenu();






    // The controlling user signed in for the first time since the splash screen: tell them, unless the boot flow
    // or the downloadable demo handles it.
    if (IsCurrentUserSignedIn(false) && mbFirstTimeSignin && pastSplash)
    {
        OnInitialSignIn();

        if (!kbEnableDownloadableDEMO)
        {

            Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
            if (!manager.IsActive(Sk8::Flow::STATE_BootFlow))
            {
                Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
                feBackEnd->OpenMainProfileSignedInPopup();
            }
        }
    }
    unsigned long id;
    unsigned long param;
    while (XNotifyGetNext(XNotifyHandle, 0, &id, &param))
    {
        switch (id)
        {

            break;  // unreachable; the binary keeps its branch

        case XN_SYS_UI:
            if (bSigningInUser)
            {
                bSignInHudShowing = !bSignInHudShowing;
                if (!bSignInHudShowing)
                {
                    bSigningInUser = false;
                    XCORE_ASSERT(EA::Memcard::MemcardManager::Get());
                    EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->OnSignInComplete();
                }
            }
            else
            {
                // No sign-in pending (sign-in UI: the second XN_SYS_UI, the Guide closing, completes the
                // sign-in SignInUser started). The Guide opened (param 1) or closed (param 0): in game,
                // pause under it.
                Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
                if (feBackEnd->GetFEState() == Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME)
                {
                    if (param == 1)
                    {
                        ShowSysUIActive();
                    }
                }


                if (param == 0)
                {
                    HideSysUIActive();
                }

                bSysUIActive = (param >= 1) ? true : false;
            }
            break;
        case XN_SYS_PROFILESETTINGCHANGED:
        {
            XCORE_PRINT("FE", "XenonSystemHudMonitor::Update() detected XN_SYS_PROFILESETTINGCHANGED!\n");
            char lacCurrentLockedUserName[MAX_GAMERTAG_LENGTH];
            XUserGetName(GetUserIndex(), lacCurrentLockedUserName, MAX_GAMERTAG_LENGTH);
            if (rw::core::stdc::StringCompare(lacCurrentLockedUserName, macSignedInUserName) != 0)
            {
                // The gamertag changed: remember the new one.
                XUserGetName(GetUserIndex(), macSignedInUserName, MAX_GAMERTAG_LENGTH);
            }

            break;
        }

        case XN_LIVE_CONNECTIONCHANGED:
            XCORE_PRINT("FE", "XenonSystemHudMonitor::Update() detected XN_LIVE_CONNECTIONCHANGED!\n");
            break;

        case XN_SYS_SIGNINCHANGED:
            XCORE_PRINT("FE", "XenonSystemHudMonitor::Update() detected XN_SYS_SIGNINCHANGED!\n");
            if (GetDidControllingUserSignOut())
            {
                bControllingUserHasSignedIn = false;


                // The controlling user signed out: tell them.
                Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
                feBackEnd->OpenMainProfileSignedOutPopup();
            }
            else if (pastSplash && IsCurrentUserSignedIn(false))
            {
                // A user signed in on the controlling user's controller: the same gamertag signing back in is a
                // first sign-in, another one a sign-out of the previous user.
                char lacCurrentLockedUserName[MAX_GAMERTAG_LENGTH];
                unsigned long lError;
                signed char lnLockedUserIndex;
                bool lbHasSignedInUserChanged;



                bControllingUserHasSignedIn = true;

                lnLockedUserIndex = GetUserIndex();



                lError = XUserGetName(lnLockedUserIndex, lacCurrentLockedUserName, MAX_GAMERTAG_LENGTH);

                if (lError != ERROR_SUCCESS)
                {
                    XCORE_ASSERT("SystemHUD: Update: XN_SYS_SIGNINCHANGED: Failed to Get Current User's XUID");
                }




                lbHasSignedInUserChanged = 0 != rw::core::stdc::StringCompare(lacCurrentLockedUserName, macSignedInUserName);

                if (!mbFirstTimeSignin && lbHasSignedInUserChanged)
                {


                    Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
                    feBackEnd->OpenMainProfileSignedOutPopup();
                    bControllingUserHasSignedIn = false;
                }
                else
                {
                    OnInitialSignIn();
                }
            }

            break;
        case XN_CUSTOM_GAMERCARD:
        {
            XCORE_SPAM("Custom Gamercard notification\n");
            // The Guide shows a gamer card: offer the custom actions for a user Plasma knows (a chosen one comes
            // back as XN_CUSTOM_ACTIONPRESSED).
            DWORD userIndex = 0;
            XUID xuid;
            if (XCustomGetCurrentGamercard(&userIndex, &xuid))
            {
                XCUSTOMACTION actions[3] = { 0 };
                char tempBuffer[23];
                int count = 0;

                Sk8::BE::OnlineBackEnd *onlineBackEnd = (Sk8::BE::OnlineBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE);
                if (onlineBackEnd->CanShowCustomGamerCard())
                {

                    Fesl::PlasmaUserManager *manager = Sk8::Net::GetUserManager();
                    Fesl::PlasmaUser *user = manager != NULL ? manager->GetByXuid(&xuid) : NULL;
                    if (user != NULL)
                    {

                        actions[count].wActionId = kGamercardAction_ViewProfile;
                        actions[count].dwFlags = XCUSTOMACTION_FLAG_CLOSES_GUIDE;
                        EA::Localizer::LocalizerManager::GetPackedString(tempBuffer, sizeof(tempBuffer), kGamercardText_ViewProfile, true);
                        EA::Localizer::LocalizerManager::PackedToUCS2((unsigned short *)actions[count].wszActionText, sizeof(tempBuffer), tempBuffer);
                        count++;


                        actions[count].wActionId = kGamercardAction_ViewSkateReel;
                        actions[count].dwFlags = XCUSTOMACTION_FLAG_CLOSES_GUIDE;
                        EA::Localizer::LocalizerManager::GetPackedString(tempBuffer, sizeof(tempBuffer), kGamercardText_ViewSkateReel, true);
                        EA::Localizer::LocalizerManager::PackedToUCS2((unsigned short *)actions[count].wszActionText, sizeof(tempBuffer), tempBuffer);
                        count++;


                        if (user->IsJoinable())
                        {
                            actions[count].wActionId = kGamercardAction_WatchSkateTV;
                            actions[count].dwFlags = XCUSTOMACTION_FLAG_CLOSES_GUIDE;
                            EA::Localizer::LocalizerManager::GetPackedString(tempBuffer, sizeof(tempBuffer), kGamercardText_WatchSkateTV, true);
                            EA::Localizer::LocalizerManager::PackedToUCS2((unsigned short *)actions[count].wszActionText, sizeof(tempBuffer), tempBuffer);
                            count++;
                        }
                    }
                }
                XCustomSetDynamicActions(userIndex, xuid, actions, (WORD)count);
            }
        }
            break;
        case XN_CUSTOM_ACTIONPRESSED:
        {
            DWORD userIndex = 0;
            DWORD actionId = 0;
            XUID xuid;
            if (XCustomGetLastActionPressEx(&userIndex, &actionId, &xuid, NULL, NULL) == ERROR_SUCCESS)
            {
                Sk8::BE::OnlineBackEnd *onlineBackEnd = (Sk8::BE::OnlineBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE);
                if (onlineBackEnd->CanShowCustomGamerCard())
                {
                    Fesl::PlasmaUserManager *manager = Sk8::Net::GetUserManager();
                    Fesl::PlasmaUser *user = manager != NULL ? manager->GetByXuid(&xuid) : NULL;
                    if (user != NULL)
                    {
                        switch (actionId)
                        {
                        case kGamercardAction_ViewProfile:
                        {
                            XCORE_SPAM("SystemHud: Requesting Skater profile for XUID: %I64d\n", xuid);
                            Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new (kMemCategory_System, "FlowMsg", EA::Allocator::MEM_TEMP) Sk8::Flow::StateMessage_FE_ViewProfileFromGuide(user->GetUserId(), user->GetUsername(), false));
                            Sk8::SK8App->GetFlowMan().SendMessage(msg);
                        }
                            break;
                        case kGamercardAction_ViewSkateReel:
                        {
                            XCORE_SPAM("SystemHud: Requesting Skater Reel for XUID: %I64d\n", xuid);
                            Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new (kMemCategory_System, "FlowMsg", EA::Allocator::MEM_TEMP) Sk8::Flow::StateMessage_FE_ViewProfileFromGuide(user->GetUserId(), user->GetUsername(), true));
                            Sk8::SK8App->GetFlowMan().SendMessage(msg);
                        }
                            break;
                        case kGamercardAction_WatchSkateTV:
                        {
                            XCORE_SPAM("SystemHud: Requesting SkateTV for XUID: %I64d\n", xuid);
                            Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new (kMemCategory_System, "FlowMsg", EA::Allocator::MEM_TEMP) Sk8::Flow::StateMessage_JoinGameByUserId(user->GetUserId(), false));
                            Sk8::SK8App->GetFlowMan().SendMessage(msg);
                        }
                            break;
                        }
                    }
                    else
                    {
                        switch (actionId)
                        {
                        case kGamercardAction_ViewProfile:
                        {
                            XCORE_SPAM("SystemHud: Requesting Skater profile error, user not found\n");
                            Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new (kMemCategory_System, "FlowMsg", EA::Allocator::MEM_TEMP) Sk8::Flow::StateMessage_FE_ErrorFromGuide(Sk8::Flow::StateMessage_FE_ErrorFromGuide::GE_LOAD_PROFILE));
                            Sk8::SK8App->GetFlowMan().SendMessage(msg);
                        }
                            break;
                        case kGamercardAction_ViewSkateReel:
                        {
                            XCORE_SPAM("SystemHud: Requesting Skate Reel error, user not found\n");
                            Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new (kMemCategory_System, "FlowMsg", EA::Allocator::MEM_TEMP) Sk8::Flow::StateMessage_FE_ErrorFromGuide(Sk8::Flow::StateMessage_FE_ErrorFromGuide::GE_LOAD_VIDEO));
                            Sk8::SK8App->GetFlowMan().SendMessage(msg);
                        }
                            break;
                        case kGamercardAction_WatchSkateTV:
                        {
                            XCORE_SPAM("SystemHud: Requesting SkateTV error, user not found\n");
                            Sk8::Net::Ptr<Sk8::Flow::StateMessage> msg(new (kMemCategory_System, "FlowMsg", EA::Allocator::MEM_TEMP) Sk8::Flow::StateMessage_FE_ErrorFromGuide(Sk8::Flow::StateMessage_FE_ErrorFromGuide::GE_LOAD_SKATE_TV));
                            Sk8::SK8App->GetFlowMan().SendMessage(msg);
                        }
                            break;
                        }
                    }
                }
            }
            break;
        }
        }
    }
}
// 0x838285E8
void XenonSystemHudMonitor::ShowSysUIActive()
{
    if (mPopupID == -1)
    {
        Sk8::BE::GameBackEnd *gameBackEnd = (Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        switch (gameBackEnd->GetGameMode())
        {
        case Sk8::BE::CommonBackEnd::GM_OnlineFreeSkate:
        case Sk8::BE::CommonBackEnd::GM_OnlineChallenge:
            break;
        default:
            {
                Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Get();
                if (!be.IsPaused())
                {
                    Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();
                    mPopupID = fe.OpenPopup(Sk8::FE::eSk8FEPopup_Game_Paused);
                    if (Sk8::ThePauseMan::IsValid())
                    {
                        Sk8::ThePauseMan::Get().Push(Sk8::kPAUSE_STATE_FRONTEND);
                    }
                }
            }
            break;
        }
    }
}
// 0x838286B0
void XenonSystemHudMonitor::HideSysUIActive()
{
    if (mPopupID != -1)
    {
        Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();
        fe.ClosePopup(mPopupID);
        mPopupID = -1;

        if (Sk8::ThePauseMan::IsValid())
        {
            Sk8::ThePauseMan::Get().Pull(Sk8::kPAUSE_STATE_FRONTEND);
        }
    }
}















// 0x83828730
/**
  \brief Tells whether the controlling user, once signed in, has signed out.
  \return  Whether the user had signed in and is now signed out.
*/
bool XenonSystemHudMonitor::GetDidControllingUserSignOut()
{
    return bControllingUserHasSignedIn && XUserGetSigninState(GetUserIndex()) == eXUserSigninState_NotSignedIn;
}














// 0x83828790
/**
  \brief Does nothing on Xbox 360.
*/
void XenonSystemHudMonitor::Reboot()
{




}
// 0x83828798
/// Reads one profile setting of the controlling user; -1 when no user or the read fails.
int XenonSystemHudMonitor::GetSetting(unsigned long setting_input)
{
    int player_index = GetUserIndex();
    if (player_index < 0)
    {
        return -1;
    }

    unsigned char settings_data[128];
    XUSER_READ_PROFILE_SETTING_RESULT *settings_results = (XUSER_READ_PROFILE_SETTING_RESULT *)settings_data;
    unsigned long settings_size = sizeof(settings_data);

    unsigned long dwErr = XUserReadProfileSettings(0,              // title id: this title
                                                   player_index,
                                                   1,              // one setting
                                                   &setting_input,
                                                   &settings_size,
                                                   settings_results,
                                                   NULL);

    if (dwErr == ERROR_SUCCESS)
    {
        XCORE_ASSERT(settings_results->pSettings->user.dwUserIndex == player_index);
        XCORE_ASSERT(settings_results->pSettings->dwSettingId == setting_input);


        return settings_results->pSettings->data.nData;
    }
    else
    {
        return -1;
    }
}
