// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineLeaderboard: the online leaderboard flow state.

#ifndef MAIN_FLOW_STATES_STATEONLINELEADERBOARD_H
#define MAIN_FLOW_STATES_STATEONLINELEADERBOARD_H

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

/// The online leaderboard state (STATE_OnlineLeaderboard): runs the smartphone leaderboard screens and the online top
/// score (OTS) leaderboard of a challenge, with the messenger, gamer card and profile views they open.
class StateOnlineLeaderboard : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 45,
    };

private:
    bool mMessengerOpen;
    bool mGoBack;
    bool mSelectionPending;
    int mSelectedIndex;
    bool mDataReady;
    bool mOptionPressed;
    int mSkaterIndex;
    bool mViewGamerCard;
    bool mViewProfile;
    bool mSwitchSmartPhoneState;
    bool mViewProfileFromGuide;
    __int64 mUserId;
    char mProfileName[33];
    bool mGotoProfileFootage;
    bool mNextLeaderboardType;
    bool mPreviousLeaderboardType;
    bool mIsOTS;
    bool mOTSFromCareer;
    unsigned __int64 mOTSChallengeKey;
    unsigned __int64 mNewOTSChallengeKey;

public:
    // 0x82C5ABD0, 0x82C5ABE0 (on one line of the original header)
#line 22
    virtual StateType GetType() const { return STATE_OnlineLeaderboard; } virtual const char *GetName() const { return "StateOnlineLeaderboard"; }

    StateOnlineLeaderboard(Manager *manager);

    void DoLeaderboard();

    void DoOTS();

    void DoOTS(unsigned __int64);

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnLeaveState();

private:
    void LeaderboardOpen(EventType event);

    void MessengerOpen(EventType event);

    void WaitingForData(EventType event);

    void ViewProfile(EventType event);

    void LoadScreen(eSmartphoneScreens screen);

    void Reset();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    void OTSLeaderboardOpen(EventType event);

    void HandleUserHasNoRank(Sk8::Net::PlatformData platData);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINELEADERBOARD_H
