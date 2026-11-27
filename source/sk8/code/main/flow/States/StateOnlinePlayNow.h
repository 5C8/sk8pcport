// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlinePlayNow: the online flow state that finds or creates a game server (play now, quick match);
/// its filters and preferences are defined in StateOnlinePlayNow.cpp.

#ifndef MAIN_FLOW_STATES_STATEONLINEPLAYNOW_H
#define MAIN_FLOW_STATES_STATEONLINEPLAYNOW_H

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

/// Finds a game to join: reads the player's skill, searches existing servers with the filters and preferences,
/// else finds a new server and creates the game, then waits for the connection (or in the queue). Also finds a
/// file server for a protocol (DoFindFileServer).
class StateOnlinePlayNow : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 6,
    };

private:
    bool mConnected;
    bool mQueued;
    bool mCanceled;
    bool mError;
    bool mIsQuickMatch;
    bool mIsRankedQuickMatch;
    bool mIsFindingFileServer;
    bool mDisconnected;
    bool mAutoConnect;
    const char *mProtocol;
    float mSkillRace;
    float mSkillTrick;
    Sk8::Net::ChallengeType mChallengeType;
    unsigned __int64 mChallengeKey;
    eastl::basic_string<char,eastl::allocator> mWorldFile;
    bool mDevVersion;
    bool mIsPrivate;
    bool mIsRanked;
    eastl::vector<Sk8::Net::Ptr<Sk8::Net::IPlayNowFilter>,eastl::allocator> mFilters;
    eastl::vector<Sk8::Net::Ptr<Sk8::Net::IPlayNowIntegerPreference>,eastl::allocator> mIntegerPrefs;
    eastl::vector<Sk8::Net::Ptr<Sk8::Net::IPlayNowStringPreference>,eastl::allocator> mStringPrefs;
    Sk8::Net::PlayNowResult mPlayNowResult;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;
    int mMaxPlayers;

public:
    // 0x82C61AA0
    virtual StateType GetType() const
    {
        return STATE_OnlinePlayNow;
    }

    virtual const char *GetName() const
    {
        return "StateOnlinePlayNow";
    }

    StateOnlinePlayNow(Manager *manager);

    void DoPlayNow(Sk8::Net::ChallengeType type, unsigned __int64 challengeKey, bool isPrivate, bool isRanked, const char *world, bool devVersion);

    void DoQuickMatch(const char *world, bool devVersion, bool isRanked);

    void DoFindFileServer(const char *protocol, bool autoConnect);

private:
    void Reset();

    void BuildFilters();

    void CancelPlayNow();

    void FindMySkill(EventType event);

    void FindExistingServers(EventType event);

    void FindNewServer(EventType event);

    void CreateNewServer(EventType event);

    void WaitForConnection(EventType event);

    void ConnectToGame(EventType event);

    void WaitInQueue(EventType event);

    // 0x82C61AC0
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
    {
        return false;
    }

    // 0x82C61AD0
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
    {
        return FR_NotFiltered;
    }

    // Never entered by message (the binary's assert reports line 56 of the original header).
    // 0x82C61AE0
#line 56
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    // 0x82C61B28
    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId)
    {
    }
};

extern const char *const kDevVersion;

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEPLAYNOW_H
