// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateLoading: the flow state shown while the game loads, unloads, teleports or restarts.

#ifndef MAIN_FLOW_STATES_STATELOADING_H
#define MAIN_FLOW_STATES_STATELOADING_H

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

/// Runs a loading sequence (eLoadingType: game or replay load, unload, teleport, NIS, create-a-skater
/// parts database ...) as a chain of event-driven steps behind a loading screen, then moves on.
class StateLoading : public State
{
public:
    enum
    {
        STATE_TYPE = 13,
    };

    enum eLoadingType
    {
        eLoadingType_GameLoad = 0,
        eLoadingType_ReplayLoad = 1,
        eLoadingType_GameUnload = 2,
        eLoadingType_StreamingStalled = 3,
        eLoadingType_RestartChallenge = 4,
        eLoadingType_Teleport = 5,
        eLoadingType_NIS = 6,
        eLoadingType_ReplayView_Enter = 7,
        eLoadingType_ReplayView_Exit = 8,
        eLoadingType_StartNewPartyPlayChallenge = 9,
        eLoadingType_TransitionManager = 10,
        eLoadingType_CACLoad = 11,
        eLoadingType_CACUnload = 12,
    };

private:
    eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> mRestoreRecipes;
    StateLoading::eLoadingType mLoadingType;
    Sk8::FE::eSk8HUDState mLoadingScreen;
    bool mLoading;
    bool mReEnableInput;
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    rw::math::vpu::Matrix44Affine mTeleportLocationTransform;
    unsigned int mTeleportLocationKey;
    Sk8::Skater::FootForward mTeleportFootForward;
    unsigned int mCheckWorldPrepareTick;

public:
    // 0x82C730D0
    virtual StateType GetType() const
    {
        return STATE_Loading;
    }

    // 0x82C730E0
    virtual const char *GetName() const
    {
        return "StateLoading";
    }

    StateLoading(Manager *manager);

    void DoLoading(StateLoading::eLoadingType type);

    bool DoTeleport(const rw::math::vpu::Matrix44Affine &location_transform, unsigned int location_key, Sk8::Skater::FootForward footforward);

    // 0x82C1CEC8
    bool IsLoading() const
    {
        return mLoading;
    }

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    // 0x82C730F0
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
    {
        return FR_NotFiltered;
    }

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    Sk8::FE::eSk8HUDState SelectGameLoadScreen();

    void DoNextTransition();

    void PreLoadingState(EventType event);

    void ReplayLoadState(EventType event);

    void ReplayLoadingGameState(EventType event);

    void GameLoadState(EventType event);

    void GameLoadingState(EventType event);

    void CharacterPrepareState(EventType event);

    void WorldPrepareState(EventType event);

    void OnlineWorldPrepareState(EventType event);

    void TeleportLoadState(EventType event);

    void WaitStreamFocusState(EventType event);

    void NISLoadingState(EventType event);

    void TransitionManagerLoadingState(EventType event);

    void PartyPlayLoadState(EventType event);

    void PartyPlayLoadingState(EventType event);

    void RestartChallengeState(EventType event);

    void PostLoadingState(EventType event);

    void CaCLoadPartsDatabase(EventType event);

    void CaCManagerStartup(EventType event);

    void CaCUnloadPartsDatabase(EventType event);

    void CaCManagerShutdown(EventType event);

    void CaCFlushMarquees(EventType event);

    void CaCRestoreMarquees(EventType event);

    void CaCRestoreSkater(EventType event);

    void Load(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    void Unload(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    bool IsLoaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    bool IsUnloaded(const eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &recipes);

    bool IsLoadingToWorld();

    bool IsLoadingToGame();

    void SendTeleportMsg(const rw::math::vpu::Matrix44Affine &location_transform, unsigned int location_key, Sk8::Skater::FootForward footforward);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATELOADING_H
