// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMessenger: the flow state that handles the guide's messenger (game invites, viewing a profile).

#ifndef MAIN_FLOW_STATES_STATEMESSENGER_H
#define MAIN_FLOW_STATES_STATEMESSENGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"
#include "net/netoutputevent.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// Online flow state entered from the messenger: joins the invited game (mGameInfo) or opens a
/// player's profile, and closes the messenger when done.
class StateMessenger : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 43,
    };

private:
    bool mGameInfoReceived;
    Sk8::Net::GameDetail mGameInfo;
    bool mRequestClose;
    __int64 mUserId;
    char mProfileName[33];
    bool mViewProfile;
    bool mFromProfile;
    bool mWaitingForClose;
    bool mViewProfileFromGuide;
    bool mGotoProfileFootage;
    Sk8::Net::Ptr<StateMessage_FE_ViewProfile> mpViewProfileMsg;
    Sk8::Net::Ptr<StateMessage_MessengerJoinGame> mpJoinGameMsg;
    bool mSaveComplete;

public:
    virtual StateType GetType() const
    {
        return STATE_Messenger;
    }

    virtual const char *GetName() const
    {
        return "StateMessenger";
    }

    StateMessenger(Manager *manager);

    void DoMessenger();

    void DoMessengerFromProfile();

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

private:
    void MessengerOpen(EventType event);

    void ProfileOpen(EventType event);

    void MemcardState(EventType event);

    void Reset();

    void ThreadSleep();

    void CloseMessenger();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEMESSENGER_H
