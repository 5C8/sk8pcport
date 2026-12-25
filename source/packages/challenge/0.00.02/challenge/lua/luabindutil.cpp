// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::LuaBindUtil: Lua helpers of the challenge runtime (metatables, debug printing, packed identifiers,
/// table serialization).
#include "luabindutil.h"

#include "challenge/challengedebugdumper.h"
#include "scaffold/util/stringhash.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "rw/core/stdc/string.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
}

#include <stdio.h>
#include <string.h>

// Lua type checks below are written expanded (lua_istable(L, i) is (lua_type(L, (i)) == LUA_TTABLE), LUA_TTABLE 5)
// where an assert stringizes them, so that the assert text is the binary's.
// The #line directives put the __LINE__ of the asserts and prints (and each function) on the original lines.

namespace ChallengeRuntime {
namespace LuaBindUtil {

namespace {

/// Bits per character code of a packed identifier (PackIdentifier).
enum { kPackedString_BitsPerCode = 5 };

} // namespace

/**
  \brief Pushes the metatable registered under metatableName, creating it (with __index pointing at itself) if needed.
  \param luaState       Lua state.
  \param metatableName  Registry name of the metatable.
*/
// 0x83778748
#line 12
void LoadMetatable(lua_State *luaState, const char *metatableName)
{
    if (luaL_newmetatable(luaState, metatableName) != 0)
    {
        // A new metatable: methods are looked up in the metatable itself.
        lua_pushstring(luaState, "__index");
        lua_pushvalue(luaState, -2);
        lua_settable(luaState, -3);
    }
}

/**
  \brief Sets the metatable registered under metatableName on the value at the top of the stack.
  \param luaState       Lua state.
  \param metatableName  Registry name of the metatable.
*/
// 0x837787A8
#line 22
void AttachMetatable(lua_State *luaState, const char *metatableName)
{
    luaL_getmetatable(luaState, metatableName);
    lua_setmetatable(luaState, -2);
}

/**
  \brief Prints the table at the top of the stack on one line ("{ key=value, ... }"), nested tables recursively.
  \param state   Lua state; the table is at the top of the stack.
  \param suffix  Printed after the closing brace.
*/
// 0x837787E8
#line 28
void DebugPrintTable(lua_State *state, const char *suffix)
{
    XCORE_ASSERT((lua_type(state, (-1)) == 5));

    XCORE_PRINT("Challenge", "{");

    bool printedPair = false;
    lua_pushnil(state);
    while (lua_next(state, -2) != 0)
    {
        // The key at -2, then the value at -1.
        for (int stackIndex = -2; stackIndex <= -1; ++stackIndex)
        {
            const char *separator = (stackIndex == -2) ? (printedPair ? ", " : " ") : "=";

            XCORE_PRINT("Challenge", "%s", separator);

            switch (lua_type(state, stackIndex))
            {
                case LUA_TNIL:
                {

                    XCORE_PRINT("Challenge", "nil");
                    break;
                }

                case LUA_TBOOLEAN:
                {
                    XCORE_PRINT("Challenge", lua_toboolean(state, stackIndex) ? "true" : "false");
                    break;
                }

                case LUA_TNUMBER:
                {
                    const lua_Number number = lua_tonumber(state, stackIndex);
                    const int numAsInt = (int)number;

                    // Whole numbers print as integers.
                    if (numAsInt == number)
                    {
                        XCORE_PRINT("Challenge", "%d", numAsInt);
                    }
                    else
                    {
                        XCORE_PRINT("Challenge", "%.2f", number);
                    }
                    break;
                }

                case LUA_TSTRING:
                {
                    // Keys print bare, string values quoted.
                    const char *quote = (stackIndex == -2) ? "" : "\"";


                    XCORE_PRINT("Challenge", "%s%s%s", quote, lua_tostring(state, stackIndex), quote);
                    break;
                }

                case LUA_TTABLE:
                {
                    DebugPrintTable(state, "");
                    break;
                }

                case LUA_TFUNCTION:
                {
                    if (lua_iscfunction(state, stackIndex))
                    {
                        lua_CFunction function = lua_tocfunction(state, stackIndex);


                        XCORE_PRINT("Challenge", "C FUNC:%08X", function);
                    }
                    else
                    {
                        XCORE_PRINT("Challenge", "Lua FUNC");
                    }
                    break;
                }

                case LUA_TTHREAD:
                {


                    XCORE_PRINT("Challenge", "THREAD:%08X", lua_touserdata(state, stackIndex));
                    break;
                }

                case LUA_TLIGHTUSERDATA:
                {
                    XCORE_PRINT("Challenge", "LUD:%08X", lua_touserdata(state, stackIndex));
                    break;
                }

                case LUA_TUSERDATA:
                {
                    // The registry maps a bound type's metatable back to its name.
                    const char *typeName = "UD";
                    lua_getmetatable(state, stackIndex);
                    if (lua_type(state, -1) == LUA_TTABLE)
                    {
                        lua_rawget(state, LUA_REGISTRYINDEX);
                        if (lua_isstring(state, -1))
                            typeName = lua_tostring(state, -1);
                    }
                    lua_pop(state, 1);



                    XCORE_PRINT("Challenge", "%s:%08X", typeName, lua_topointer(state, stackIndex));
                    break;
                }

                default:
                {
                    XCORE_PRINT("Challenge", "?");
                    break;
                }
            }
        }

        printedPair = true;
        lua_pop(state, 1);
    }
    XCORE_PRINT("Challenge", " }%s", suffix);
}

/**
  \brief Writes the table at the top of the stack to a debug dumper, one "key(type): value" line per entry, nested tables
         indented one level deeper.
  \param state        Lua state; the table is at the top of the stack.
  \param indentLevel  Indent level of the entries.
  \param dumper       Output.
*/
// 0x8377BB40
#line 156
void DebugPrintTableDumper(lua_State *state, int indentLevel, ChallengeRuntime::cChallengeDebugDumper &dumper)
{
    XCORE_ASSERT((lua_type(state, (-1)) == 5));

    char typeBuffer[256];
    char valueBuffer[256];
    char keyBuffer[256];

    lua_pushnil(state);
    while (lua_next(state, -2) != 0)
    {
        FormatValue(state, -2, keyBuffer, sizeof(keyBuffer), NULL, 0);
        FormatValue(state, -1, valueBuffer, sizeof(valueBuffer), typeBuffer, sizeof(typeBuffer));
        dumper.DrawText(indentLevel, "%s(%s): %s", keyBuffer, typeBuffer, valueBuffer);

        if (lua_type(state, -1) == LUA_TTABLE)
            DebugPrintTableDumper(state, indentLevel + 1, dumper);

        lua_pop(state, 1);
    }
}

/**
  \brief Prints a table one "key - value" line per entry, nested tables (except _G) indented below their key, down to
         depth 4.
  \param lua    Lua state.
  \param index  Stack index (or pseudo-index) of the table; nothing is printed if it is not a table.
  \param depth  Nesting depth of this table (indent level).
*/
// 0x8377BC50
#line 178
void DebugPrintTable(lua_State *lua, int index, int depth)
{
    // Make a relative index absolute, as the pushes below move the top.
    const int top = lua_gettop(lua);
    if (index != LUA_GLOBALSINDEX && index < 0)
    {
        index += top + 1;
    }

    enum { kMaxDepth = 4 };
    if (lua_type(lua, index) == LUA_TTABLE && depth <= kMaxDepth)
    {
        char key[256];
        char value[256];

        lua_pushnil(lua);

#line 201
        XCORE_ASSERT((lua_type(lua, (index)) == 5));
        while (lua_next(lua, index) != 0)
        {
            bool recurse = true;
            for (int indent = 0; indent < depth; ++indent)
            {
                XCORE_PRINT("Challenge", "    ");
            }

            FormatValue(lua, -2, key, sizeof(key), NULL, 0);
            FormatValue(lua, -1, value, sizeof(value), NULL, 0);
            if (strcmp(key, "\"_G\"") == 0)
                recurse = false; // _G contains itself

            if (recurse)
            {

                XCORE_PRINT("Challenge", "%s - %s\n", key, value);
                DebugPrintTable(lua, -1, depth + 1);
            }

            lua_pop(lua, 1);
        }
    }
}

/**
  \brief Prints the global table.
  \param lua  Lua state.
*/
// 0x8377BE10
#line 225
void DebugPrintGlobals(lua_State *lua)
{
    XCORE_PRINT("Challenge", "\n\nGlobals:\n");
    DebugPrintTable(lua, LUA_GLOBALSINDEX, 0);
}

/**
  \brief Formats a stack value as text: strings quoted, whole numbers as integers, pointers of functions and user data.
  \param lua       Lua state.
  \param index     Stack index of the value.
  \param valstr    Receives the value text.
  \param valsize   Size of valstr.
  \param typestr   Receives the Lua type name (NULL: not wanted).
  \param typesize  Size of typestr.
*/
// 0x83778C68
#line 231
void FormatValue(lua_State *lua, int index, char *valstr, int valsize, char *typestr, int typesize)
{
    const int type = lua_type(lua, index);
    if (typestr != NULL)
    {
        rw::core::stdc::Snprintf(typestr, typesize, "%s", lua_typename(lua, type));
    }

    switch (type)
    {
        case LUA_TNIL:
        {
            rw::core::stdc::Snprintf(valstr, valsize, "%s", "nil");
            break;
        }

        case LUA_TBOOLEAN:
        {
            rw::core::stdc::Snprintf(valstr, valsize, "%s", lua_toboolean(lua, index) ? "true" : "false");
            break;
        }

        case LUA_TNUMBER:
        {
            const lua_Number number = lua_tonumber(lua, index);
            const int numAsInt = (int)number;
            if (numAsInt == number)
                rw::core::stdc::Snprintf(valstr, valsize, "%d", numAsInt);
            else
                rw::core::stdc::Snprintf(valstr, valsize, "%.2f", number);
            break;
        }

        case LUA_TSTRING:
        {
            rw::core::stdc::Snprintf(valstr, valsize, "\"%s\"", lua_tostring(lua, index));
            break;
        }

        case LUA_TTABLE:
        {
            rw::core::stdc::Snprintf(valstr, valsize, "");
            break;
        }

        case LUA_TFUNCTION:
        {
            if (lua_iscfunction(lua, index))
                rw::core::stdc::Snprintf(valstr, valsize, "C Function: 0x%p", lua_tocfunction(lua, index));
            else
                rw::core::stdc::Snprintf(valstr, valsize, "Lua Function");
            break;
        }

        case LUA_TTHREAD:
        {
            rw::core::stdc::Snprintf(valstr, valsize, "THREAD: 0x%p", lua_touserdata(lua, index));
            break;
        }

        case LUA_TLIGHTUSERDATA:
        {
            rw::core::stdc::Snprintf(valstr, valsize, "0x%p", lua_touserdata(lua, index));
            break;
        }

        case LUA_TUSERDATA:
        {
            // The registry maps a bound type's metatable back to its name.
            const char *typeName = "UD";
            lua_getmetatable(lua, index);
            if (lua_type(lua, -1) == LUA_TTABLE)
            {
                lua_rawget(lua, LUA_REGISTRYINDEX);
                if (lua_isstring(lua, -1))
                    typeName = lua_tostring(lua, -1);
            }
            lua_pop(lua, 1);
            rw::core::stdc::Snprintf(valstr, valsize, "%s:%p", typeName, lua_topointer(lua, index));
            break;
        }

        default:
        {
            sprintf(valstr, "?");
            break;
        }
    }
}

/**
  \brief Prints the Lua call stack from a level up: source, line and function name of each level, and its named
         locals.
  \param lua          Lua state.
  \param start_level  First stack level printed (0: the running function).
*/
// 0x83778F50
#line 343
void DumpStack(lua_State *lua, int start_level)
{
    lua_Debug ar;
    for (int level = start_level; lua_getstack(lua, level, &ar) != 0; ++level)
    {
        if (lua_getinfo(lua, "nSlu", &ar) == 0)
            break;

        if (ar.name != NULL)
        {


            XCORE_PRINT("Challenge", "\n%s line %d - function %s\n", ar.short_src, ar.currentline, ar.name);
        }
        else if (ar.currentline > 0)
        {
            XCORE_PRINT("Challenge", "\n%s line %d\n", ar.short_src, ar.currentline);
        }
        else
        {
            XCORE_PRINT("Challenge", "\n%s\n", ar.short_src);
        }

        // lua_getlocal pushes each local's value.
        char valstr[256];
        const char *localName;
        for (int localIndex = 1; (localName = lua_getlocal(lua, &ar, localIndex)) != NULL; ++localIndex)
        {
            if (strcmp(localName, "(*temporary)") != 0)
            {
                FormatValue(lua, -1, valstr, sizeof(valstr), NULL, 0);
#line 384
                XCORE_PRINT("Challenge", "    local %s = %s\n", localName, valstr);
            }
            lua_pop(lua, 1);
        }
    }
}

/**
  \brief Packs an identifier into 5-bit codes: 1-26 the letters, kPackedString_CodeUnderscore '_', an upper-case letter
         escaped by kPackedString_CodeUppercase, 0 the end; the codes fill bytes from the least significant bit up.
  \param src   Identifier (letters and '_' only).
  \param dest  Receives the packed bytes (NULL: only measure).
  \return      Packed size in bytes, or 0 if src has a character that cannot be packed.
*/
// 0x83779110
#line 392
int PackIdentifier(const char *src, unsigned char *dest)
{
    int packedSize = 0;
    int bits = 0;
    int numBits = 0;
    char c;
    do
    {
        int code = 0;
        bool upperCase = false;
        c = *src++;
        if (c != '\0')
        {
            // Letters: 1-26 (the unsigned compares also reject c below 'a' or 'A').
            unsigned int letterIndex = c - 'a';
            if (letterIndex <= 'z' - 'a')
            {
                code = letterIndex + 1;
            }
            else if ((letterIndex = c - 'A') <= 'Z' - 'A')
            {
                upperCase = true;
                code = letterIndex + 1;
            }
            else if (c == '_')
            {
                code = kPackedString_CodeUnderscore;
            }
            else
            {
                return 0;
            }
        }

        if (upperCase)
        {
            bits |= kPackedString_CodeUppercase << numBits;
            numBits += kPackedString_BitsPerCode;
        }
        bits |= code << numBits;
        numBits += kPackedString_BitsPerCode;

        // Write out the complete bytes; after the terminating code, the last partial byte too.
        const int bitsToKeep = (c != '\0') ? 7 : 0;
        while (numBits > bitsToKeep)
        {
            if (dest != NULL)
                *dest++ = (unsigned char)bits;
            ++packedSize;
            bits >>= 8;
            numBits -= 8;
        }
    }
    while (c != '\0');

    return packedSize;
}

/**
  \brief Unpacks an identifier packed by PackIdentifier.
  \param src   Packed bytes.
  \param dest  Receives the identifier (NUL-terminated).
  \return      Number of packed bytes read.
*/
// 0x83779210
#line 467
int UnpackIdentifier(const unsigned char *src, char *dest)
{
    int bits = 0;
    int numBits = 0;
    const unsigned char *start = src;
    bool upperCase = false;
    for (;;)
    {
        if (numBits < kPackedString_BitsPerCode)
        {
            bits |= *src++ << numBits;
            numBits += 8;
        }

        const int code = bits & ((1 << kPackedString_BitsPerCode) - 1);
        numBits -= kPackedString_BitsPerCode;
        bits >>= kPackedString_BitsPerCode;
        if (code == 0)
            break;

        if (code <= 'z' - 'a' + 1)
        {
            if (upperCase)
            {
                *dest++ = (char)(code + 'A' - 1);
                upperCase = false;
            }
            else
            {
                *dest++ = (char)(code + 'a' - 1);
            }
        }
        else if (code == kPackedString_CodeUnderscore)
        {
            *dest++ = '_';
        }
        else if (code == kPackedString_CodeUppercase)
        {
            upperCase = true;
        }
    }
    *dest = '\0';

    return src - start;
}

/**
  \brief lua_Writer for lua_dump: appends a chunk of the dumped function to the tWriterData buffer (only counts it
         without a buffer).
  \param state       Lua state.
  \param sourceData  Chunk.
  \param size        Chunk size in bytes.
  \param userdata    The tWriterData.
  \return            0 (success).
*/
// 0x837792C0
#line 515
int SerializeWriter(lua_State *state, const void *sourceData, unsigned int size, void *userdata)
{
    tWriterData *writerData = static_cast<tWriterData *>(userdata);
    if (writerData->buffer != NULL)
        memcpy(writerData->buffer + writerData->bytesWritten, sourceData, size);

    writerData->bytesWritten += size;
    return 0;
}

/**
  \brief Serializes the table at the top of the stack: per entry a tSerializedTableVar tag and the data of the key, then
         of the value; a zero byte ends the table. Booleans live in the tag; numbers are one byte when a small whole
         number, else a float; key strings are packed identifiers where possible; tables nest; functions are lua_dump
         chunks; user data (only with allowUserData) are copied with the hash of their metatable's name. Entries with
         keys or values that cannot be serialized are skipped with a warning.
  \param state          Lua state; the table is at the top of the stack.
  \param buffer         Receives the data (NULL: only measure).
  \param allowUserData  Serialize (light) user data values; also keeps key strings unpacked.
  \return               Size of the serialized table in bytes.
*/
// 0x83779320
#line 527
unsigned int SerializeTable(lua_State *state, unsigned char *buffer, bool allowUserData)
{
    XCORE_ASSERT((lua_type(state, (-1)) == 5));

    // Identifier keys are packed only when user data is not serialized.
    unsigned int size = 0;
    bool packKeys = true;
    if (allowUserData)
        packKeys = false;

    if (lua_istable(state, -1))
    {
        for (lua_pushnil(state); lua_next(state, -2) != 0; lua_pop(state, 1))
        {
            const int keyType = lua_type(state, -2);
            const int valueType = lua_type(state, -1);

            switch (keyType)
            {
                case LUA_TNIL:
                case LUA_TLIGHTUSERDATA:
                case LUA_TTABLE:
                case LUA_TUSERDATA:
                case LUA_TTHREAD:
#line 566
                    XCORE_PRINT("Challenge", "WARNING: LuaBindUtil::SerializeTable() skipping invalid key of type %s\n", lua_typename(state, keyType));
                    continue;
            }

            switch (valueType)
            {
                case LUA_TLIGHTUSERDATA:
                case LUA_TUSERDATA:
                    if (allowUserData)
                        break;
                    // fall through: user data not allowed
                case LUA_TNIL:
                case LUA_TTHREAD:
#line 586
                    XCORE_PRINT("Challenge", "WARNING: LuaBindUtil::SerializeTable() skipping invalid value of type %s\n", lua_typename(state, valueType));
                    continue;
            }

            // The key at -2, then the value at -1.
            for (int stackIndex = -2; stackIndex <= -1; ++stackIndex)
            {
                tSerializedTableVar header;
                header.Valid = 1;
                header.IsKey = (stackIndex == -2);
                header.VarType = lua_type(state, stackIndex);

                // Written in place, so that the cases below can still set its flags.
                tSerializedTableVar *headerOut = &header;
                if (buffer != NULL)
                {
                    headerOut = reinterpret_cast<tSerializedTableVar *>(&buffer[size]);
                    *headerOut = header;
                }
                ++size;

                switch (header.VarType)
                {
                    case LUA_TBOOLEAN:
                    {
                        headerOut->BoolValue = (lua_toboolean(state, stackIndex) != 0);
                        break;
                    }

                    case LUA_TNUMBER:
                    {
                        // A whole number that fits a signed byte is stored as one.
                        float number = lua_tonumber(state, stackIndex);
                        const signed char smallNumber = (number >= -128.0f && number <= 127.0f) ? (signed char)number : 0;   // PC: range first (outside it the conversion is undefined: clang stored every whole number as its low byte)
                        if (number == smallNumber)
                            headerOut->Packed = 1;

                        if (headerOut->Packed)
                        {
                            if (buffer != NULL)
                                buffer[size] = smallNumber;
                            ++size;
                        }
                        else
                        {
                            XCORE_ASSERT(sizeof( number ) == 4);
                            if (buffer != NULL)
                                memcpy(&buffer[size], &number, sizeof(number));
                            size += sizeof(number);
                        }
                        break;
                    }

                    case LUA_TSTRING:
                    {
                        const char *str = lua_tostring(state, stackIndex);
                        const int length = strlen(str);

                        int packedSize;
                        if (headerOut->IsKey && packKeys && (packedSize = PackIdentifier(str, NULL)) > 0 && packedSize < length + 1 && packedSize <= kPackedString_MaxLength)
                        {
                            if (buffer != NULL)
                                PackIdentifier(str, &buffer[size]);
                            size += packedSize;
                            headerOut->Packed = 1;
                        }
                        else
                        {
                            if (buffer != NULL)
                                strcpy(reinterpret_cast<char *>(&buffer[size]), str);
                            size += length + 1;
                        }
                        break;
                    }

                    case LUA_TLIGHTUSERDATA:
                    {
                        void *pointer = lua_touserdata(state, stackIndex);
                        if (buffer != NULL)
                            *reinterpret_cast<void **>(&buffer[size]) = pointer;
                        size += sizeof(void *);
                        break;
                    }

                    case LUA_TUSERDATA:
                    {
                        // The size byte, the data, then the hash of the metatable's registered name
                        // (0: none), which DeserializeTable looks up in the registry.
                        const size_t userDataSize = lua_userdatalen(state, stackIndex);
#line 710
                        XCORE_ASSERT_MSG((userDataSize & ~0xFF) == 0, "ERROR: Lua userdata too big to serialize");
                        if (buffer != NULL)
                            buffer[size] = (unsigned char)userDataSize;
                        ++size;

                        const void *userData = lua_touserdata(state, stackIndex);
                        if (buffer != NULL)
                            memcpy(&buffer[size], userData, userDataSize);
                        size += userDataSize;

                        unsigned int typeHash = 0;
                        lua_getmetatable(state, stackIndex);
                        if (lua_type(state, -1) == LUA_TTABLE)
                        {
                            lua_rawget(state, LUA_REGISTRYINDEX);
                            if (lua_isstring(state, -1))
                                typeHash = stringhash32(lua_tostring(state, -1));
                        }
                        lua_pop(state, 1);

                        if (buffer != NULL)
                            *reinterpret_cast<unsigned int *>(&buffer[size]) = typeHash;
                        size += sizeof(typeHash);
                        break;
                    }

                    case LUA_TTABLE:
                    {
                        size += SerializeTable(state, (buffer != NULL) ? &buffer[size] : NULL, allowUserData);
                        break;
                    }

                    case LUA_TFUNCTION:
                    {
                        // The dump size, then the lua_dump chunk.
                        tWriterData writerData;
                        writerData.buffer = (buffer != NULL) ? &buffer[size + sizeof(unsigned int)] : NULL;
                        writerData.bytesWritten = 0;
                        lua_dump(state, SerializeWriter, &writerData);
                        if (buffer != NULL)
                            memcpy(&buffer[size], &writerData.bytesWritten, sizeof(writerData.bytesWritten));
                        size += writerData.bytesWritten + sizeof(unsigned int);
                        break;
                    }

                    default:
                    {
#line 784
                        XCORE_PRINT("Challenge", "ERROR: LuaBindUtil::SerializeTable() found unhandled %s of type %s\n", (stackIndex == -2) ? "key" : "value", lua_typename(state, lua_type(state, stackIndex)));
                        XCORE_ASSERT(0);
                        break;
                    }
                }
            }
        }
    }

    // End of table.
    if (buffer != NULL)
        buffer[size] = 0;
    return size + 1;
}

/**
  \brief Rebuilds a table written by SerializeTable and pushes it.
  \param state          Lua state.
  \param buffer         Serialized table (NULL: nothing is pushed).
  \param allowUserData  Accept (light) user data values.
  \return               Number of bytes read, or 0 on bad data (the stack is then restored).
*/
// 0x83779918
#line 806
unsigned int DeserializeTable(lua_State *state, unsigned char *buffer, bool allowUserData)
{
    if (buffer == NULL)
        return 0;

    unsigned char *const start = buffer;
    const int top = lua_gettop(state);
    lua_newtable(state);

    tSerializedTableVar header;
    memcpy(&header, buffer++, sizeof(header));
    bool expectKey = true;
    while (header.Valid)
    {
        if (expectKey != (header.IsKey != 0))
        {
#line 827
            XCORE_PRINT("Challenge", "ERROR: expected %s but found %s while deserializing Lua table\n", expectKey ? "key" : "value", expectKey ? "value" : "key");
            goto LabelDeserializeFailed;
        }

        const int varType = header.VarType;
        switch (varType)
        {
            case LUA_TBOOLEAN:
            {
                lua_pushboolean(state, header.BoolValue != 0);
                break;
            }

            case LUA_TNUMBER:
            {
                if (header.Packed)
                {
                    lua_pushnumber(state, (signed char)*buffer++);
                }
                else
                {
                    float numValue;
                    memcpy(&numValue, buffer, sizeof(numValue));
                    buffer += sizeof(numValue);
                    lua_pushnumber(state, numValue);
                }
                break;
            }

            case LUA_TSTRING:
            {
                if (header.Packed)
                {
                    char unpacked[kPackedString_MaxLength];
                    buffer += UnpackIdentifier(buffer, unpacked);
                    lua_pushstring(state, unpacked);
                }
                else
                {
                    lua_pushstring(state, reinterpret_cast<const char *>(buffer));
                    buffer += strlen(reinterpret_cast<const char *>(buffer)) + 1;
                }
                break;
            }

            case LUA_TLIGHTUSERDATA:
            {
                if (expectKey)
                {
#line 883
                    XCORE_PRINT("Challenge", "ERROR: found light user data as a key (not expected) while deserializing a Lua table\n");
                    goto LabelDeserializeFailed;
                }
                if (!allowUserData)
                {

                    XCORE_PRINT("Challenge", "ERROR: found light user data (not allowed) while deserializing a Lua table\n");
                    goto LabelDeserializeFailed;
                }

                lua_pushlightuserdata(state, *reinterpret_cast<void **>(buffer));
                buffer += sizeof(void *);
                break;
            }

            case LUA_TUSERDATA:
            {
                if (expectKey)
                {
#line 906
                    XCORE_PRINT("Challenge", "ERROR: found user data as a key (not expected) while deserializing a Lua table\n");
                    goto LabelDeserializeFailed;
                }
                if (!allowUserData)
                {

                    XCORE_PRINT("Challenge", "ERROR: found user data (not allowed) while deserializing a Lua table\n");
                    goto LabelDeserializeFailed;
                }

                const char userDataSize = *buffer++;
                memcpy(lua_newuserdata(state, userDataSize), buffer, userDataSize);
                buffer += userDataSize;
                const unsigned int typeHash = *reinterpret_cast<unsigned int *>(buffer);
                buffer += sizeof(typeHash);

                if (typeHash != 0)
                {
                    // Find the registry entry whose name hashes to typeHash: its value is the metatable.
                    bool found = false;
                    lua_pushvalue(state, LUA_REGISTRYINDEX);
                    lua_pushnil(state);
                    while (lua_next(state, -2) != 0)
                    {
                        if (lua_type(state, -2) == LUA_TSTRING && stringhash32(lua_tostring(state, -2)) == typeHash)
                        {
#line 952
                            XCORE_ASSERT((lua_type(state, (-1)) == 5));
                            lua_setmetatable(state, -4);
                            found = true;
                            lua_pop(state, 1);
                            break;
                        }
                        lua_pop(state, 1);
                    }
                    lua_pop(state, 1);
                    if (!found)
                    {
#line 971
                        XCORE_PRINT("Challenge", "ERROR: unable to find metatable from hash while deserializing a Lua table\n");
                        goto LabelDeserializeFailed;
                    }
                }
                break;
            }

            case LUA_TTABLE:
            {
                if (expectKey)
                {
                    XCORE_PRINT("Challenge", "ERROR: found a table as a key (not expected) while deserializing a Lua table\n");
                    goto LabelDeserializeFailed;
                }

                const unsigned int tableSize = DeserializeTable(state, buffer, allowUserData);
                if (tableSize == 0)
                    goto LabelDeserializeFailed;
                buffer += tableSize;
                break;
            }

            case LUA_TFUNCTION:
            {
                const unsigned int functionSize = *reinterpret_cast<unsigned int *>(buffer);
                buffer += sizeof(functionSize);
                if (luaL_loadbuffer(state, reinterpret_cast<const char *>(buffer), functionSize, "Lua Function") != 0)
                {
                    if (lua_isstring(state, -1))
                    {
#line 1009
                        XCORE_ASSERT_MSG(false, "LUA PANIC: %s\n", lua_tostring(state, -1));
                    }
                }
                buffer += functionSize;
                break;
            }

            default:
            {

                XCORE_PRINT("Challenge", "ERROR: found unexpected type %s as a %s while deserializing a Lua table\n", lua_typename(state, varType), expectKey ? "key" : "value");
                goto LabelDeserializeFailed;
            }
        }

        // A value completes an entry.
        if (!expectKey)
            lua_settable(state, -3);

        expectKey = !expectKey;
        memcpy(&header, buffer++, sizeof(header));
    }

    if (!expectKey)
    {
#line 1042
        XCORE_PRINT("Challenge", "ERROR: found a key without a value while deserializing a Lua table\n");
        goto LabelDeserializeFailed;
    }

    XCORE_ASSERT_MSG(lua_gettop(state) == top + 1, "ERROR: unexpected amount of data on stack while deserializing a Lua table");

    return buffer - start;

LabelDeserializeFailed:
    XCORE_ASSERT(0);
    lua_settop(state, top);
    return 0;
}

} // namespace LuaBindUtil
} // namespace ChallengeRuntime
