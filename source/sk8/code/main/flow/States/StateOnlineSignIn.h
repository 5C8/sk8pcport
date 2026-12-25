// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineSignIn: the online flow state that signs the player in to the online service.

#ifndef MAIN_FLOW_STATES_STATEONLINESIGNIN_H
#define MAIN_FLOW_STATES_STATEONLINESIGNIN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// Signs the player in to the online service (DoSignIn, silently or with cancelling allowed): connects to Plasma,
/// creates the account when there is none (terms of service and contact permission popups), then reads the recent
/// players and checks the skate celebrity achievement, reporting the sign-in status to the front end.
class StateOnlineSignIn : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 2,
    };

private:
    bool mSlientLogin;
    bool mWaitForAccount;
    bool mConnected;
    bool mConnectionFailed;
    int mConnectionError;
    eastl::basic_string<char,eastl::allocator> mTos;
    int mPopupId;
    bool mPopupShown;
    bool mDisplayTOS;
    bool mIsCancelled;
    bool mAllowCancel;
    bool mEAContactAllowed;
    bool mPartnerContactAllowed;
    bool mContinueAccountSetup;
    Sk8::Net::Ptr<StateMessage_FE_TOS_Response> mpTOSResponse;
    Sk8::Net::Ptr<StateMessage_FE_ConfirmTOSResponse> mpConfirmTOSResponse;

public:
    // 0x82C60A58, 0x82C60A68 (both on one line of the original header)
    virtual StateType GetType() const { return STATE_OnlineSignIn; }
    virtual const char *GetName() const { return "StateOnlineSignIn"; }

    StateOnlineSignIn(Manager *manager);

    void DoSignIn(bool slientLogin, bool allowCancel);

    // 0x82C1F948
    bool IsCancelled() { return mIsCancelled; }

    void ClosePopup();

    void SetEAContactPermission(bool allowed);

    void SetPartnerContactPermission(bool allowed);

private:
    void ConnectToPlasma(EventType event);
    SK8_ONLINE(bool WaitForName();)   // PC (port/online/game/name.cpp): the sign-in's name, asked before it connects
    void CreateAccount(EventType event);

    void ConnectedToPlasma(EventType event);

    void GetRecentPlayers(EventType event);

    void CheckSkateCelebrityAchievement(EventType event);

    void Reset();

    void GetEAContactPermission(EventType event);

    void GetPartnerContactPermission(EventType event);

    // 0x82C60A78
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    // Never entered by message (the binary's assert reports line 54 of the original header).
    // 0x82C60A88
#line 54
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    static void CancelPopupCallback(int popupId, int buttonIndex, void *pObject);

    static void SetSignInStatus(int screenId, int buttonIndex, void *pObject);

    static void EAContactCallback(int popupId, int buttonIndex, void *pObject);

    static void PartnerContactCallback(int popupId, int buttonIndex, void *pObject);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINESIGNIN_H
