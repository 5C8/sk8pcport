// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::LuaBindUtil: Lua helpers of the challenge runtime (metatables, debug printing, packed identifiers,
/// table serialization).

#ifndef CHALLENGE_LUA_LUABINDUTIL_H
#define CHALLENGE_LUA_LUABINDUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

struct lua_State;

namespace ChallengeRuntime {

class cChallengeDebugDumper;

namespace LuaBindUtil {

/// Packed identifier encoding (PackIdentifier): 5-bit codes, with escape codes for '_' and upper case.
enum IndentifierSettings
{
    kPackedString_CodeUnderscore = 27,
    kPackedString_CodeUppercase = 28,
    kPackedString_MaxLength = 128,
};

/// Tag byte SerializeTable writes before each key and value: Lua type, key flag, inline bool value, packed-identifier flag.
struct tSerializedTableVar
{
    char VarType : 4;
    unsigned char BoolValue : 1;
    unsigned char Packed : 1;
    unsigned char IsKey : 1;
    unsigned char Valid : 1;

    tSerializedTableVar()
    {
        VarType = 0;
        BoolValue = 0;
        Packed = 0;
        IsKey = 0;
        Valid = 0;
    }
};

/// Output cursor of SerializeWriter (the lua_dump writer): destination buffer and bytes written so far.
struct tWriterData
{
    unsigned char *buffer;
    unsigned int bytesWritten;

    tWriterData()
    : buffer(NULL),
      bytesWritten(0)
    {
    }
};

void LoadMetatable(lua_State *luaState, const char *metatableName);

void AttachMetatable(lua_State *luaState, const char *metatableName);

void DebugPrintTable(lua_State *state, const char *suffix);

void DebugPrintTableDumper(lua_State *state, int indentLevel, ChallengeRuntime::cChallengeDebugDumper &dumper);

void DebugPrintTable(lua_State *lua, int index, int depth);

void DebugPrintGlobals(lua_State *lua);

void FormatValue(lua_State *lua, int index, char *valstr, int valsize, char *typestr, int typesize);

void DumpStack(lua_State *lua, int start_level);

int PackIdentifier(const char *src, unsigned char *dest);

int UnpackIdentifier(const unsigned char *src, char *dest);

int SerializeWriter(lua_State *state, const void *sourceData, unsigned int size, void *userdata);

unsigned int SerializeTable(lua_State *state, unsigned char *buffer, bool allowUserData);

unsigned int DeserializeTable(lua_State *state, unsigned char *buffer, bool allowUserData);

} // namespace LuaBindUtil
} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUABINDUTIL_H
