// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MainMenu: back-end state of the main menu.

#ifndef BE_BESTATES_MAIN_BESTATE_MAINMENU_H
#define BE_BESTATES_MAIN_BESTATE_MAINMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the main menu (career, online, free skate, party play, tutorial, media, options,
/// extras; demo builds have their own selections): handles profile changes, popups and input blocking.
class BackEndState_MainMenu : public BackEndState
{
public:
    enum eMenuSelection
    {
        eMenu_SinglePlayer = 0,
        eMenu_DEMOSinglePlayer = 0,
        eMenu_Online = 1,
        eMenu_DEMOExitDemo = 1,
        eMenu_FreeSkate = 2,
        eMenu_PartyPlay = 3,
        eMenu_Tutorial = 4,
        eMenu_Media = 5,
        eMenu_Opttions = 6,
        eMenu_Extras = 7,
    };

    enum eInputState
    {
        eInputState_Allow = 0,
        eInputState_Block = 1,
    };

private:
    bool mTransitionCompleted;
    bool mIsNewProfile;
    int mPopupId;
    bool mIsProfileChanging;
    bool mLoadingMedia;
    BackEndState_MainMenu::eInputState mLocalInputState;

public:
    BackEndState_MainMenu()
    : mTransitionCompleted(false),
      mIsNewProfile(false),
      mPopupId(-1),
      mIsProfileChanging(false),
      mLoadingMedia(false),
      mLocalInputState(eInputState_Allow)
    {
    }

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    void ChangingProfile();

    void ProfileChanged();

    bool IsProfileChanging()
    {
        return mIsProfileChanging;
    }

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    void OpenMainMenu();

    bool IsTransitionCompleted() const
    {
        return mTransitionCompleted;
    }

    void UnblockInput();

    void BlockInput()
    {
        mLocalInputState = eInputState_Block;
    }

    void LoadingMediaFiles();

private:
    void OnMenuSelectGame(int menuId, int index, const char *pItemText);

    void OnMenuSelectDemo(int menuId, int index, const char *pItemText);

    void SetTutorialChallenge();

    static void QuitPopupCallback(int popupid, int index, void *pObject);

    static void ChangeSkaterPopupCallback(int popupid, int index, void *pObject);

    static void TutorialCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_MAINMENU_H
