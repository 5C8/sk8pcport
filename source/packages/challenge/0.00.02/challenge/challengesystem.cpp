// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cChallengeSystem: creation and teardown of the challenge runtime singleton.
#include "challengesystem.h"
#include "challenge/lua/luapostoffice.h"
#include "challenge/lua/luastateutility.h"
#include "challenge/stategraph/activitystatemanager.h"
#include "challenge/stategraph/messagehandler.h"
#include "challenge/stategraph/state.h"
namespace ChallengeRuntime {
cChallengeSystem *cChallengeSystem::Instance;
// 0x83784E18
cChallengeSystem::cChallengeSystem(unsigned int luaStateMemPoolSize, ILuaStateUtility &luaStateUtility)
{
    XCORE_ASSERT(Instance == 0);
    Instance = this;

    LuaStateManager = new ("cChallengeSystem::LuaStateManager", EA::Allocator::MEM_PERM) cLuaStateManager(luaStateMemPoolSize, luaStateUtility);
    LuaStateManager->TakeResetSnapshot();
    // The snapshot holds the freshly bound Lua heap; the post office delivers messages into that state.
    LuaPostOffice = new ("cChallengeSystem::LuaPostOffice", EA::Allocator::MEM_PERM) cLuaPostOffice(*LuaStateManager);
    ActivityStateManager = new ("cChallengeSystem::ActivityStateManager", EA::Allocator::MEM_PERM) cActivityStateManager();
}
// 0x83784998
cChallengeSystem::~cChallengeSystem()
{
    XCORE_ASSERT(Instance != 0);
    typedef eastl::fixed_map<unsigned __int64, cMessageHandler *, 512, 1, eastl::less<unsigned __int64>, eastl::allocator> tMessageHandlerMap;
    // The system owns the message handlers and states the activities registered in its maps.
    for (tMessageHandlerMap::iterator it = MessageHandlerMap.begin(); it != MessageHandlerMap.end(); ++it)
    {
        delete it->second;
    }
    MessageHandlerMap.clear();
    typedef eastl::fixed_map<unsigned __int64, cState *, 512, 1, eastl::less<unsigned __int64>, eastl::allocator> tStateMap;
    for (tStateMap::iterator it = StateMap.begin(); it != StateMap.end(); ++it)
    {
        delete it->second;
    }
    StateMap.clear();

    delete ActivityStateManager;
    delete LuaPostOffice;
    delete LuaStateManager;

    Instance = NULL;
}

} // namespace ChallengeRuntime
