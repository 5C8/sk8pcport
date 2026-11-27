// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cActivity: one challenge activity (mission) and its scripted state graph.

#ifndef CHALLENGE_STATEGRAPH_ACTIVITY_H
#define CHALLENGE_STATEGRAPH_ACTIVITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/lua/luastatemanager.h"
#include "generated/attribsys/classes/challenges.h"
#include "scaffold/util/ucrc.h"

namespace ChallengeRuntime {

class IActivityStateAllocator;
class ILuaStateHolder;
class IMessageDeliveryUpdater;
class cChallengeDebugDumper;
class cLuaMessageDeliveryInfo;
class cMessageHandler;
class cState;

/// A challenge activity: an instance of the generated attribute class challenges (keyed by its collection) that runs a
/// state graph of cState objects, each with the cMessageHandler scripts that are registered while it is current. Its Lua
/// variables live in the shared Lua state (PushActivityVars) and are saved to an activity state block
/// (IActivityStateAllocator) when the Lua heap is flushed or the activity is serialized.
class cActivity : public Attrib::Gen::challenges, public IFlushedStateNotifier
{
public:
    /// Start of a saved activity state block: current state's name hash, kFlag_* flags and the size of the saved variable table.
    struct tSerializedHeader
    {
        enum
        {
            kFlag_Running = 1,
            kFlag_Terminated = 2,
        };

        UCrc32 StateNameHash;
        unsigned int Flags;
        unsigned int TableSize;
    };

    typedef eastl::fixed_vector<cMessageHandler *,16,1,eastl::allocator> tMessageHandlerVector;
    typedef eastl::fixed_map<cState *,eastl::fixed_vector<cMessageHandler *,16,1,eastl::allocator>,16,1,eastl::less<cState *>,eastl::allocator> tStateToHandlers;
private:
    cState *CurrentState;
    cState *RegisteredState;
    eastl::fixed_map<cState *,eastl::fixed_vector<cMessageHandler *,16,1,eastl::allocator>,16,1,eastl::less<cState *>,eastl::allocator> StateHandlerMapping;
    bool VarsInLuaVM;
    bool Running;
    ILuaStateHolder &LuaStateHolder;
    IActivityStateAllocator &ActivityStateAllocator;
    IMessageDeliveryUpdater &Updater;

public:
    cActivity(const unsigned __int64 &activityKey, ILuaStateHolder &stateHolder, IActivityStateAllocator &activityStateAllocator, IMessageDeliveryUpdater &updater, eastl::fixed_map<unsigned __int64,cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &stateMap, eastl::fixed_map<unsigned __int64,cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &messageHandlerMap);

    virtual ~cActivity();

    void HandleMessage(cLuaMessageDeliveryInfo &deliveryInfo);

    void EnterStateByName(const char *stateName);

    void EnterState(cState *newState);

    cState *GetStateByName(unsigned int stateNameHash);

    cState *GetStateByName(const char *stateName);

    static int ChangeStateFromScript(lua_State *luaState);

    bool IsRunning() const
    {
        return Running;
    }

    void Run();

    void Suspend();

    void Reset();

    void RestartMission(int playerID);

    void TerminateMission();

    void DebugWinAcitivity(int playerID);

    void DebugLoseAcitivity(int playerID);

    void DebugKillActivity();

    void PushActivityVars(lua_State *luaState);

    void ClearActivityVars(lua_State *luaState);

private:
    void HandleLocalMessage(const Hermes::Message &message, void (*buildMessageTableFunc)(lua_State *, const Hermes::Message &));

    int BuildActivityTables(lua_State *luaState);

    void GatherStatesAndHandlers(eastl::fixed_map<unsigned __int64,cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &stateMap, eastl::fixed_map<unsigned __int64,cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator> &messageHandlerMap);

    void RemoveStatesAndHandlers();

    void RegisterMessageHandlers(cState *state);

    void UnregisterMessageHandlers();

public:
    void DebugDump(int indentLevel, cChallengeDebugDumper &dumper);

    void SerializeVars(bool abandonLuaTable);

    void DeserializeVars();

    virtual void NofityLuaStateFlushed();
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_STATEGRAPH_ACTIVITY_H
