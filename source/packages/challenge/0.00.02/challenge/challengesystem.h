// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cChallengeSystem: the challenge runtime's singleton and its activity factory.
#ifndef CHALLENGE_CHALLENGESYSTEM_H
#define CHALLENGE_CHALLENGESYSTEM_H
#if defined _MSC_VER
    #pragma once
#endif
#include "challenge/stategraph/activity.h"
#include "challenge/stategraph/activitystatemanager.h"
#include "xcore/impl/assert.h"
namespace ChallengeRuntime {
class IMessageDeliveryUpdater;
class cActivityStateManager;
class cLuaPostOffice;
class cState;
/// Challenge runtime singleton: Lua state manager, post office, activity states, shared maps; Get* assert both exist.
class cChallengeSystem
{
    static cChallengeSystem *Instance;
    cLuaStateManager *LuaStateManager;
    cLuaPostOffice *LuaPostOffice;
    cActivityStateManager *ActivityStateManager;
    eastl::fixed_map<unsigned __int64,cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator> MessageHandlerMap;
    eastl::fixed_map<unsigned __int64,cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator> StateMap;
public:
    cChallengeSystem(unsigned int luaStateMemPoolSize, ILuaStateUtility &luaStateUtility);
    ~cChallengeSystem();
    static cLuaStateManager &GetLuaStateManager()
    {
        XCORE_ASSERT(cChallengeSystem::Instance != 0);
        XCORE_ASSERT(cChallengeSystem::Instance->LuaStateManager);
        return *cChallengeSystem::Instance->LuaStateManager;
    }

    static cLuaPostOffice &GetLuaPostOffice()
    {
        XCORE_ASSERT(cChallengeSystem::Instance != 0);
        XCORE_ASSERT(cChallengeSystem::Instance->LuaPostOffice);
        return *cChallengeSystem::Instance->LuaPostOffice;
    }

    static cActivityStateManager &GetActivityStateManager()
    {
        XCORE_ASSERT(cChallengeSystem::Instance != 0);
        XCORE_ASSERT(cChallengeSystem::Instance->ActivityStateManager);
        return *cChallengeSystem::Instance->ActivityStateManager;
    }

    /// Creates the activity of the challenges collection activityKey and registers it for Lua heap resets.
    static cActivity *CreateActivity(const unsigned __int64 &activityKey)
    {
        XCORE_ASSERT(cChallengeSystem::Instance != 0);

        // The activity runs in the system's Lua state, which also delivers its messages (the Lua state manager
        // passed as IMessageDeliveryUpdater), takes its state objects from the activity state manager and shares
        // the system's state and message handler maps with every other activity. The challenges operator new
        // allocates it from the attribute heap.
        cActivity *activity = new cActivity(activityKey, GetLuaStateManager(), GetActivityStateManager(),
                                            GetLuaStateManager(), Instance->StateMap, Instance->MessageHandlerMap);
        XCORE_ASSERT(cChallengeSystem::Instance->LuaStateManager);
        cChallengeSystem::Instance->LuaStateManager->AddNotifier(activity);
        return activity;
    }
    /// Unregisters activity from the Lua state manager and deletes it.
    static void DestroyActivity(cActivity *activity)
    {
        XCORE_ASSERT(cChallengeSystem::Instance->LuaStateManager);
        cChallengeSystem::Instance->LuaStateManager->RemoveNotifier(activity);
        delete activity;
    }
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_CHALLENGESYSTEM_H
