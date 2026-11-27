// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::OnlineEventLog: the online HUD's event log (players joining and leaving, host and location
/// changes, challenge start, finish and winner).

#ifndef FE_HUD_ONLINEEVENTLOG_H
#define FE_HUD_ONLINEEVENTLOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"
#include "net/netinterfaces.h"

namespace Sk8 {
namespace Net {

class OutputEvent;

} // namespace Net

namespace FE {

/// Ring buffer of the last NUM_EVENTS online messages with their intro/outro timers; listens to network
/// events and messages to build them, and tracks the players who joined until the game resets.
class OnlineEventLog : public Sk8::Net::IEventListener
{
    static const int NUM_EVENTS = 5;
    static const int MAX_MESSAGE_LENGTH = 256;
    static const int EVENT_OUTRO_TIME = 1180;
    static const int EVENT_DELAY_TIME = 1200;
    static const int EVENT_INTRO_TIME = 20;
    char mEventEntries[5][256];
    int mCurFirstEntry;
    int mTimer[5];
    eEventLogState mState[5];
    int mNumEntries;
    __int64 mJoinedPlayers[6];
    int mNumJoined;
    bool mIsInit;

public:
    OnlineEventLog();

    virtual ~OnlineEventLog()
    {
    }

    void Init();

    void Shutdown();

    const char *GetEvent(int eventIdx) const;

    eEventLogState GetEventState(int eventIdx) const;

    void AddEvent(const char *eventMsg);

    int GetCount() const;

    void Update();

    void Clear();

    void AddPlayerJoinMessage(const char *playerName);

    void AddObserverJoinMessage(const char *playerName);

    void AddPlayerLeaveMessage(const char *playerName);

    void AddHostChangeMessage(const char *hostName);

    void AddOpenSessionToPublicMessage(const char *hostName);

    void AddLocationChangeMessage(unsigned __int64);

    void AddChallengeStartMessage();

    void AddChallengeFinishMessage();

    void AddChallengeWinnerMessage(int playerId);

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId);

private:
    void Reset();

    void ResetJoinedList();
};

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_ONLINEEVENTLOG_H
