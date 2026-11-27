// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cLuaAttributes: access from Lua to the attributes (attribsys) of the challenge activities.

#ifndef CHALLENGE_LUA_LUAATTRIBUTES_H
#define CHALLENGE_LUA_LUAATTRIBUTES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "luamessagedeliveryinfo.h"
#include "attribsys/runtime/attribsys.h"
#include "EASTL/fixed_map.h"

extern "C" {
#include "lua.h"
}

namespace ChallengeRuntime {

class ILuaStateUtility;

/// Lua access to the attributes of one attribsys class (2140 bytes): TypeAccessors maps an attribute type key to the
/// tLuaAttribAccessors that move a value of that type between attribsys and the Lua stack (BuildAttributeTypeTable fills it
/// from the built-in types and the game's ILuaStateUtility binding table); PushAttributeValue and SetAttributeValue use them.
class cLuaAttributes
{
    typedef eastl::fixed_map<unsigned __int64,tLuaAttribAccessors,64,1,eastl::less<unsigned __int64>,eastl::allocator> tTypeToAccessorsMap;
    Attrib::Class *AttribClass;
    eastl::fixed_map<unsigned __int64,tLuaAttribAccessors,64,1,eastl::less<unsigned __int64>,eastl::allocator> TypeAccessors;

public:
    cLuaAttributes(unsigned __int64 classKey, ILuaStateUtility &luaStateUtility);

    virtual ~cLuaAttributes();

    void PushAttributeValue(const tLuaAttribAccessInfo &info, bool arrayAccess);

    void SetAttributeValue(const tLuaAttribAccessInfo &info);

private:
    void BuildAttributeTypeTable(ILuaStateUtility &luaStateUtility);
};

/**
  \brief Pushes one element of a numeric (or enum) attribute onto the Lua stack as a Lua number; the PushAttrib accessor
         of those types (char, bool, strings and RefSpec have their own, in luaattributes.cpp).
  \param info  Lua state, attribute and element index.
*/
// 0x82FAD2E8: PushAttribValue<ChallengePrereq::eChallengeLevel>
// 0x82FAD390: PushAttribValue<Sk8::Challenge::eFilmChallengeType>
// 0x82FAD438: PushAttribValue<Sk8::Score::ETrickType>
// 0x82FAD4E0: PushAttribValue<Sk8::Challenge::eSkateChallengeType>
// 0x82FAD588: PushAttribValue<Sk8::Challenge::eChallengeTypes>
// 0x82FAD630: PushAttribValue<Sk8::Challenge::ePhotoChallengePhotoType>
// 0x82FAD6D8: PushAttribValue<Sk8::Scene::eNISChallengeNotification>
// 0x82FAD780: PushAttribValue<Sk8::BE::ObjectiveType>
// 0x8377CC58: PushAttribValue<float>
// 0x8377CCC8: PushAttribValue<double>
// 0x8377CD40: PushAttribValue<__int64>
// 0x8377CDC0: PushAttribValue<int>
// 0x8377CE48: PushAttribValue<short>
// 0x8377CED0: PushAttribValue<signed char>
// 0x8377CF58: PushAttribValue<unsigned __int64>
// 0x8377CFD0: PushAttribValue<unsigned int>
// 0x8377D050: PushAttribValue<unsigned short>
// 0x8377D0D8: PushAttribValue<unsigned char>
template <typename T>
inline void PushAttribValue(const tLuaAttribAccessInfo &info)
{
    lua_pushnumber(info.LuaState, static_cast<lua_Number>(info.Attribute->Get<T>(info.AttributeIndex)));
}

} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUAATTRIBUTES_H
