// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateMainMenu: the flow state of the main front end.

#ifndef MAIN_FLOW_STATES_STATEMAINMENU_H
#define MAIN_FLOW_STATES_STATEMAINMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The main front end state (STATE_MainFE): loads the front end, runs the main menu screens, the online sign in, the
/// skater profile create, load and delete prompts (keyboard entry, memory card flows) and the unload of a game left
/// for the menu.
class StateMainMenu : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 16,
    };

private:
    Sk8::FE::eSk8HUDState mNextScreen;
    int mSkaterMessageId;
    bool mMaxProfileCreateAttempt;
    bool mContinueLoadProfiles;
    bool mDeleteLoadProfiles;
    char mProfileToDelete[128];
    bool mChangeProfile;
    bool mListSkateProfile;
    bool mDoSignin;
    bool mInFEState;
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    bool mSignInFailedCallback;
    bool mSkipMemcard;
    bool mExitDemo;

public:
    // 0x82C35408, 0x82C35418 (on one line of the original header)
#line 22
    virtual StateType GetType() const { return STATE_MainFE; } virtual const char *GetName() const { return "StateMainMenu"; }

    StateMainMenu(Manager *manager);

    void DoEnterMainFE(bool skipLoading);

    void DoEnterMainFEOpenSmartPhone();

    void DoSignIn();

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

    int GetSkaterMessageId();

private:
    void LoadFEState(EventType event);

    void MainFEState(EventType event);

    void InFEState(EventType event);

    void DoKeyboardEntry(EventType);

    void DoSkaterMessage(EventType event);

    void DoSkaterDeleteMessage(EventType event);

    void SignInState(EventType event);

    void MemcardFlow(EventType event);

    void UnloadGameState(EventType event);

    void SendListSkaterProfilesMemcardMsg();

    // 0x82C209B8 to 0x82C20A28: the profile flags and name the memory card callbacks set
#line 62
    bool GetMaxProfileCreateAttempt() { return mMaxProfileCreateAttempt; }
    void SetMaxProfileCreateAttempt(bool attempt) { mMaxProfileCreateAttempt = attempt; }
    bool GetContinueLoadProfiles() { return mContinueLoadProfiles; }
    void SetContinueLoadProfiles(bool continueLoad) { mContinueLoadProfiles = continueLoad; }
    bool GetDeleteLoadProfiles() { return mDeleteLoadProfiles; }
    void SetDeleteLoadProfiles(bool deleteLoad) { mDeleteLoadProfiles = deleteLoad; }
    char *GetDeleteProfileName() { return mProfileToDelete; }
    void SetDeleteProfileName(char *name) { rw::core::stdc::StringCopy(mProfileToDelete, name); }

    static void KeyboardAcceptCallback(int screenId, const char *buffer);

    static void KeyboardCancelCallback();

    static void SkaterProfileCallback(int popupid, int index, void *pObject);

    static void SkaterDeleteProfileCallback(int popupid, int index, void *pObject);

    static void TooManyProfilesCallback(int popupid, int index, void *pObject);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEMAINMENU_H
