// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::SkateOnlineSkateTV: the online Skate TV (spectator) flow state.

#ifndef MAIN_FLOW_STATES_STATEONLINESKATETV_H
#define MAIN_FLOW_STATES_STATEONLINESKATETV_H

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

/// The Skate TV state (STATE_OnlineSkateTV): lists the online games open to spectators with a spectator mode filter
/// and joins one to watch; entered through DoFindAndWatchGame.
class SkateOnlineSkateTV : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 10,
    };

private:
    Sk8::Net::SpectatorModeFilter mSpectatorModeFilter;
    int mGame;

public:
    // 0x82C34E80, 0x82C34E90 (on one line of the original header)
#line 21
    virtual StateType GetType() const { return STATE_OnlineSkateTV; } virtual const char *GetName() const { return "SkateOnlineSkateTV"; }

    SkateOnlineSkateTV(Manager *manager);

    void DoFindAndWatchGame(Sk8::Net::SpectatorModeFilter filter);

private:
    void Reset();

    void ListGamesForSpectators(EventType event);

#line 35
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return FR_NotFiltered; }
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    // 0x82C34F08: Skate TV takes no network messages.
#line 41
    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId) {}
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINESKATETV_H
