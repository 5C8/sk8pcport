// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateReplay: the replay (video editor) flow state.

#ifndef MAIN_FLOW_STATES_STATEREPLAY_H
#define MAIN_FLOW_STATES_STATEREPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace Schema {

class CharacterRecipeLoader;

} // namespace Schema

namespace Sk8 {
namespace Flow {

class Manager;

/// The replay state (STATE_Replay): pauses the game, swaps the loaded character recipes for the replay's, plays the
/// replay and restores the recipes and the game afterwards; entered through DoStartReplay.
class StateReplay : public State
{
public:
    enum
    {
        STATE_TYPE = 48,
    };

private:
    eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> mLoadRecipes;
    eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> mRestoreRecipes;
    bool mStartReplay;
    bool mError;
    bool mIsSystemPaused;
    bool mExit;
    bool mIsInReplay;
    Sk8::Net::Ptr<StateMessage> mStateMessage;

public:
    // 0x82C75358, 0x82C75368 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Replay; } virtual const char *GetName() const { return "StateReplay"; }

    StateReplay(Manager *manager);

    void DoStartReplay(const Sk8::Net::Ptr<StateMessage> &msg);

    // 0x82C20C60
#line 32
    bool IsInReplay() { return mIsInReplay; }

protected:
#line 35
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

#line 37
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void TeleportState(EventType event);

    void LoadReplayData(EventType event);

    void SaveAndUnloadRecipesState(EventType event);

    void LoadRecipesState(EventType event);

    void ReplayState(EventType event);

    void UnloadRecipesState(EventType event);

    void RestoreRecipesState(EventType event);

    void DoLoadReplayRecipes(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    void DoRestoreRecipes();

    void Load(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    void Unload(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    bool IsLoaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    bool IsUnloaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    void Cleanup(eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    void PauseGame();

    void GameContinue();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEREPLAY_H
