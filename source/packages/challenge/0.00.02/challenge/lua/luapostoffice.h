// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cLuaPostOffice: routes Hermes messages to the challenge activities that subscribed to them.

#ifndef CHALLENGE_LUA_LUAPOSTOFFICE_H
#define CHALLENGE_LUA_LUAPOSTOFFICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "eventsys/runtime/hermes.h"

namespace ChallengeRuntime {

class ILuaStateHolder;
class cActivity;
class cLuaMessageDeliveryInfo;

/// Post office of the challenge Lua runtime (6644 bytes). Subscribers maps a message id to the (up to 32) activities that
/// listen to it, RegisterHandler and UnregisterHandler subscribe and unsubscribe an activity, RouteMessage delivers a message
/// to the activities subscribed to its id; BindingHandlers holds up to 256 Hermes handler handles. Constructed and destroyed
/// only by its owner (private constructor and destructor).
class cLuaPostOffice
{
    typedef eastl::fixed_vector<cActivity *,32,1,eastl::allocator> tActivityList;
    typedef eastl::fixed_map<unsigned int,eastl::fixed_vector<cActivity *,32,1,eastl::allocator>,32,1,eastl::less<unsigned int>,eastl::allocator> tMessageSubscriberMap;
    eastl::fixed_map<unsigned int,eastl::fixed_vector<cActivity *,32,1,eastl::allocator>,32,1,eastl::less<unsigned int>,eastl::allocator> Subscribers;
    eastl::fixed_vector<Hermes::_h_HHANDLER__ *,256,1,eastl::allocator> BindingHandlers;
    ILuaStateHolder &LuaStateHolder;

public:
    const void RouteMessage(cLuaMessageDeliveryInfo &deliveryInfo);

    void RegisterHandler(unsigned int messageID, cActivity *activity);

    void UnregisterHandler(unsigned int messageID, cActivity *activity);

private:
    // Only cChallengeSystem creates and deletes the post office.
    friend class cChallengeSystem;

    cLuaPostOffice(ILuaStateHolder &stateHolder);

    ~cLuaPostOffice();
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUAPOSTOFFICE_H
