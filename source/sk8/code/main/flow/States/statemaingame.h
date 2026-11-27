// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateMainGameFlow: the flow state of the game itself.

#ifndef MAIN_FLOW_STATES_STATEMAINGAME_H
#define MAIN_FLOW_STATES_STATEMAINGAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The main game state (STATE_MainGameFlow): loads and unloads the game and runs single player, online and replay
/// play as sub states (with the career intro, the memory card flows and the transition manager loads between them).
class StateMainGameFlow : public State
{
public:
    enum
    {
        STATE_TYPE = 1,
    };

    enum ReplayMode
    {
        RM_None = 0,
        RM_MainMenu = 1,
        RM_InGame = 2,
    };

private:
    bool mIsInSinglePlayerGame;
    bool mWaitingForTransitionManager;
    bool mIsInOnlineGame;
    bool mIsInReplay;
    bool mIsLoadingReplay;
    StateMainGameFlow::ReplayMode mReplayMode;
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    Sk8::Net::Ptr<StateMessage> mStateMessage;

public:
    // 0x82C35B70, 0x82C35B80 (on one line of the original header)
#line 17
    virtual StateType GetType() const { return STATE_MainGameFlow; } virtual const char *GetName() const { return "StateMainGameFlow"; }

    StateMainGameFlow(Manager *manager);

    void DoStartReplay(const Sk8::Net::Ptr<StateMessage> &msg);

    void DoStartSinglePlayerGame();

    void DoStartOnlineGame(const Sk8::Net::Ptr<StateMessage> &msg);

    // 0x82C20D38, 0x82C20D48, 0x82C20D58, 0x82C20D68
#line 31
    bool GetIsInSinglePlayerGame() const { return mIsInSinglePlayerGame; }
    bool GetIsInOnlineGame() const { return mIsInOnlineGame; }
    bool GetIsInReplay() const { return mIsInReplay; }
    bool GetIsLoadingReplay() const { return mIsLoadingReplay; }

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    // 0x82C35B90
#line 40
    virtual void OnEnterState() {}

    virtual void OnLeaveState();

private:
    void SinglePlayerSubstate(EventType event);

    void WaitTransitionManagerSubstate(EventType event);

    void OnlineSubState(EventType event);

    void ReplayState(EventType event);

    void LoadReplayState(EventType event);

    void LoadGameState(EventType event);

    void UnloadGameState(EventType event);

    void HandleRequestExit(EventType event);

    void LoadingTransition(EventType event);

    void GodIntro(EventType event);

    void MemcardFlow(EventType event);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEMAINGAME_H
