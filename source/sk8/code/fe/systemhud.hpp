// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 system UI (Guide) monitor: sign-in, Live and controller state, Guide notifications.

#ifndef FE_SYSTEMHUD_HPP
#define FE_SYSTEMHUD_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "main/modules/sk8modules.h"
/// Watches the Xbox 360 system UI through an XNotify listener (all static): tracks whether the Guide is
/// showing, the sign-in and Live state of the controlling user and the controllers' status, and turns
/// Guide actions (sign-in changes, invites, gamer cards) into front-end popups and flow messages.
class XenonSystemHudMonitor
{
public:
    // Initialized in-class: the symbols are COMDAT data (0x820FB388 block, among EASTL class constants).
    static const int INVITE_BUF_SIZE = 256;
    static const int RICH_PRESENCE_SUBSCRIPTIONS = 100;
    static const int NOUSERINDEX = -1;
    static bool NotRebooting;
private:
    static const unsigned long MAX_GAMERTAG_LENGTH = 16;
    static char macSignedInUserName[16];
    static void *XNotifyHandle;
    static bool bSigningInUser;
    static bool bSignInHudShowing;
    static bool bSysUIActive;
    static bool mbFirstTimeSignin;
    static bool pastSplash;
    static bool bControllingUserHasSignedIn;
    static bool bNonControllingUserHasSignedIn;
    static signed char nUserIndex;
    static unsigned long mControllerStatus[4];
    static int mPopupID;

public:
    static void Init();

    static void Close();

    static void Update();

    static void Reset();

    static void SignInUser();

    static void SignInUserToLive();

    // 0x83836818
    static bool IsSysUIActive()
    {
        return XenonSystemHudMonitor::bSysUIActive;
    }

    static bool IsCurrentUserSignedIn(bool toLive);

    static bool IsNonControllingUserSignedIn();

    static void StartChangeSigninProcess(char *, int);

    // 0x82C1F958
    static void SetPastSplash(bool value)
    {
        XenonSystemHudMonitor::pastSplash = value;
    }

    static void InitSignedInUsers();

    // 0x82C1F968
    static signed char GetUserIndex()
    {
        return XenonSystemHudMonitor::nUserIndex;
    }

    // 0x82BEA018
    static void SetUserIndex(signed char index)
    {
        XenonSystemHudMonitor::nUserIndex = index;
    }

    static bool GetDidControllingUserSignOut();

    static void Reboot();

    static void ShowSysUIActive();

    static void HideSysUIActive();

    static int GetSetting(unsigned long setting_input);

    static bool IsCurrentUserLiveEnabled();

private:
    static void MaybeKickUserBackToMainMenu();

    static void OnInitialSignIn();

    static bool IsOkayToForceReset();
};

/// game types (sk8-unopt.lib).
enum eSigninStates
{
    NEWSIGNIN_STATE_IDLE = 0,
    NEWSIGNIN_STATE_REQUEST_MESSAGE = 1,
    NEWSIGNIN_STATE_SHOWING_ERROR_DIALOG = 2,
    NEWSIGNIN_STATE_MOVING_BACK_TO_MAIN = 3,
};

/// Progress of the "signed-in user changed" sequence (message, error dialog, back to the main menu).
extern eSigninStates UserChangedStateManager;

#endif // FE_SYSTEMHUD_HPP
