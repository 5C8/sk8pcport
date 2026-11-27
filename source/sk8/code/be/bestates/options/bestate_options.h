// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Options: back-end state of the pause and options menu.

#ifndef BE_BESTATES_OPTIONS_BESTATE_OPTIONS_H
#define BE_BESTATES_OPTIONS_BESTATE_OPTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "bestate_optionsbase.h"

namespace Sk8 {

/// Back-end state of the pause and options menu: dispatches the pause, settings, audio, display
/// and online submenus, and runs the quit, restart/leave/skip event, leave session, disable cheat
/// and online sign-out popups.
class BackEndState_Options : public BackEndState_OptionsBase
{
    bool mbValidInput;
    bool mbQuitting;
    int mPopupId;
    int mQuitPopupId;
    bool mRefreshScreen;
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;

public:
    // 0x838EB2C8
    BackEndState_Options()
        : mPopupId(-1),
          mQuitPopupId(-1)
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnOutroDone();

    virtual bool ReceiveInput(int screenid, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    void OnSaveDone();

    void RefreshScreen();

private:
    void OnMenuSelectPause(int menuId, int index, const char *pItemText);

    void OnMenuSelectSettings(int menuId, int index, const char *pItemText);

    void OnMenuSelectAudio(int menuId, int index, const char *pItemText);

    void OnMenuSelectDisplay(int menuId, int index, const char *pItemText);

    void OnMenuSelectOnline(int menuId, int index, const char *pItemText);

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    static void QuitPopupCallback(int popupid, int index, void *pObject);

    static void RestartEventPopupCallback(int popupid, int index, void *pObject);

    static void LeaveEventPopupCallback(int popupid, int index, void *pObject);

    static void SkipEventPopupCallback(int popupid, int index, void *pObject);

    static void LeaveSessionPopupCallback(int popupid, int index, void *pObject);

    static void DisableCheatPopupCallback(int popupid, int index, void *pObject);

    static void OnlineGameSignOutCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_OPTIONS_BESTATE_OPTIONS_H
