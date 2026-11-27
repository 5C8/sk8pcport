// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The hooks the game supplies to the challenge package: the Lua bindings of its message types.

#ifndef CHALLENGE_USER_CHALLENGEUSERINCLUDE_H
#define CHALLENGE_USER_CHALLENGEUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

// Recreated: the PDB module file lists name this header (challenges_lib, the game's messagedefs module that defines
// both hooks, and every game module that includes the challenge headers) but the tree had no copy. Its only known
// contents are the two hooks the package calls and the game defines; it may have held more.

#include "EASTL/fixed_vector.h"

struct lua_State;

namespace Hermes {
struct _h_HHANDLER__;
}

/// Creates the Hermes handler of every message type that has a Lua binding and adds its handle to handlers (generated,
/// messagedefs.cpp); cLuaPostOffice calls it.
void BindAllMessageHandlersToLua(eastl::fixed_vector<Hermes::_h_HHANDLER__ *,256,1,eastl::allocator> &handlers);

/// Registers the Lua functions that post each message type from script (generated, messagedefs.cpp);
/// cLuaStateManager::CreateState calls it.
void BindAllMessageExportersToLua(lua_State *luaState);

#endif // CHALLENGE_USER_CHALLENGEUSERINCLUDE_H
