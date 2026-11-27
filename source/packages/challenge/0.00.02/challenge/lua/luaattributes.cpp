// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cLuaAttributes: moves attribute values of the challenge classes between attribsys and Lua.
#include "luaattributes.h"
#include "generated/attribsys/codegen.h"
#include "luabindutil.h"
#include "luastateutility.h"
#include "xcore/impl/assert.h"
#include <string.h>
#include <exception>

namespace ChallengeRuntime {

/**
  \brief Looks up the attribute class and builds the type-to-accessors table.
  \param classKey          Key of the attribsys class whose attributes Lua reads and writes.
  \param luaStateUtility   The game's Lua hooks (its accessor binding table).
*/
// 0x837848F8
#line 7
cLuaAttributes::cLuaAttributes(unsigned __int64 classKey, ILuaStateUtility &luaStateUtility)
{
    AttribClass = Attrib::Database::Get().GetClass(classKey);
    BuildAttributeTypeTable(luaStateUtility);
}

// 0x83780C60
#line 13
cLuaAttributes::~cLuaAttributes()
{
}

/**
  \brief Pushes a char attribute element as a one-character Lua string.
  \param info  Lua state, attribute and element index.
*/
// 0x8377C068
#line 17
template <>
void PushAttribValue<char>(const tLuaAttribAccessInfo &info)
{
    char text[2];
    text[0] = info.Attribute->Get<char>(info.AttributeIndex);
    text[1] = '\0';
    lua_pushstring(info.LuaState, text);
}

/**
  \brief Pushes a bool attribute element as a Lua boolean.
  \param info  Lua state, attribute and element index.
*/
// 0x8377C0E8
#line 28
template <>
void PushAttribValue<bool>(const tLuaAttribAccessInfo &info)
{
    lua_pushboolean(info.LuaState, info.Attribute->Get<bool>(info.AttributeIndex));
}

/**
  \brief Pushes a text attribute element as a Lua string.
  \param info  Lua state, attribute and element index.
*/
// 0x8377C168
#line 34
template <>
void PushAttribValue<const char *>(const tLuaAttribAccessInfo &info)
{
    lua_pushstring(info.LuaState, info.Attribute->Get<const char *>(info.AttributeIndex));
}

/**
  \brief Pushes the address of a RefSpec attribute element as Lua light userdata.
  \param info  Lua state, attribute and element index.
*/
// 0x8377C1D8
#line 40
template <>
void PushAttribValue<Attrib::RefSpec>(const tLuaAttribAccessInfo &info)
{
    lua_pushlightuserdata(info.LuaState, const_cast<Attrib::RefSpec *>(&info.Attribute->Get<Attrib::RefSpec>(info.AttributeIndex)));
}

/**
  \brief Fills TypeAccessors: for every indexed attribute type, the built-in accessors of that type name, replaced by
         the game's when its binding table names the type too; types neither knows get NULL accessors.
  \param luaStateUtility  The game's Lua hooks.
*/
// 0x83783D90
#line 47
void cLuaAttributes::BuildAttributeTypeTable(ILuaStateUtility &luaStateUtility)
{
    tLuaAccessorBinding *gameBindingTable = NULL;
    int numGameBinding = luaStateUtility.GetLuaAccessorBindingTable(&gameBindingTable);

    // Accessors of the attribute types the runtime knows itself (attribsys type names). Written with &, as in the
    // binary this compiler initializes the table on the first call (guard bit, stores) rather than statically.
    static tLuaAccessorBinding bindingTable[] =
    {
        { "EA::Reflection::Float",  { &PushAttribValue<float>,            NULL } },
        { "EA::Reflection::Double", { &PushAttribValue<double>,           NULL } },
        { "EA::Reflection::Int64",  { &PushAttribValue<__int64>,          NULL } },
        { "EA::Reflection::Int32",  { &PushAttribValue<int>,              NULL } },
        { "EA::Reflection::Int16",  { &PushAttribValue<short>,            NULL } },
        { "EA::Reflection::Int8",   { &PushAttribValue<signed char>,      NULL } },
        { "EA::Reflection::UInt64", { &PushAttribValue<unsigned __int64>, NULL } },
        { "EA::Reflection::UInt32", { &PushAttribValue<unsigned int>,     NULL } },
        { "EA::Reflection::UInt16", { &PushAttribValue<unsigned short>,   NULL } },
        { "EA::Reflection::UInt8",  { &PushAttribValue<unsigned char>,    NULL } },
        { "EA::Reflection::Char",   { &PushAttribValue<char>,             NULL } },
        { "EA::Reflection::Bool",   { &PushAttribValue<bool>,             NULL } },
        { "EA::Reflection::Text",   { &PushAttribValue<const char *>,     NULL } },
        { "Attrib::RefSpec",        { &PushAttribValue<Attrib::RefSpec>,  NULL } },
    };
    const int kNumBindings = sizeof(bindingTable) / sizeof(bindingTable[0]);

    for (unsigned int typeIndex = 0; typeIndex < Attrib::Database::Get().GetNumIndexedTypes(); ++typeIndex)
    {
        const Attrib::TypeDesc &typeDesc = Attrib::Database::Get().GetIndexedTypeDesc(static_cast<unsigned short>(typeIndex));
        tLuaAttribAccessors &accessors = TypeAccessors[typeDesc.GetType()];
        accessors.PushAttrib = NULL;
        accessors.SetAttrib = NULL;

        for (int binding = 0; binding < kNumBindings; ++binding)
        {
            if (strcmp(bindingTable[binding].Name, typeDesc.GetName()) == 0)
            {
                accessors = bindingTable[binding].Accessors;
                break;
            }
        }

        // The game's accessors take precedence.
        for (int binding = 0; binding < numGameBinding; ++binding)
        {
            if (strcmp(gameBindingTable[binding].Name, typeDesc.GetName()) == 0)
            {
                accessors = gameBindingTable[binding].Accessors;
                break;
            }
        }
    }
}

/**
  \brief Pushes the value of an attribute onto the Lua stack: an array attribute (unless arrayAccess) as a
         tLuaAttribArrayInfo userdata that indexes its elements, anything else through the PushAttrib accessor of its
         type. Pushes nil for an unset non-array attribute or a type without accessors.
  \param info         Lua state, field key, instance, attribute and element index.
  \param arrayAccess  Push element info.AttributeIndex of an array rather than the array object.
*/
// 0x8377DF18
#line 101
void cLuaAttributes::PushAttributeValue(const tLuaAttribAccessInfo &info, bool arrayAccess)
{
    // A field the collection does not have still gets pushed when it is an array (as an empty array object);
    // any other unset field pushes nil.
    const Attrib::Definition *definition;
    if (!info.Attribute->IsValid())
    {
        definition = AttribClass->GetDefinition(info.FieldKey);

        // Not an array (or no such field in the class): nothing to push.
        if (definition == NULL || !definition->IsArray())
        {
            lua_pushnil(info.LuaState);
            return;
        }
    }
    else
    {
        definition = AttribClass->GetDefinition(info.Attribute->GetKey());
    }

    XCORE_ASSERT(definition != 0);

    if (definition->IsArray() && !arrayAccess)
    {
        // Lua indexes the elements through the userdata's metatable (cLuaStateManager's LuaAttribArrayInfoMetaTable__*).
        tLuaAttribArrayInfo *arrayInfo = static_cast<tLuaAttribArrayInfo *>(lua_newuserdata(info.LuaState, sizeof(tLuaAttribArrayInfo)));

        arrayInfo->AttribInstance = info.AttribInstance;
        arrayInfo->AttributeKey = info.Attribute->GetKey();
        LuaBindUtil::AttachMetatable(info.LuaState, "tLuaAttribArrayInfo");
        return;
    }

    // Anything else goes through the PushAttrib accessor of the attribute's type.
    tTypeToAccessorsMap::iterator it = TypeAccessors.find(info.Attribute->GetType());

    if (it != TypeAccessors.end())
    {
        // A type the game binds without a PushAttrib accessor pushes nothing, not even nil.

        if (it->second.PushAttrib != NULL)
        {
            it->second.PushAttrib(info);
        }
        return;
    }

    lua_pushnil(info.LuaState);
}

/**
  \brief Stores the Lua value at info.SourcercStackIndex into the attribute through the SetAttrib accessor of its type
         (nothing happens for a type without one).
  \param info  Lua state, instance, attribute, element index and source stack index.
*/
// 0x8377E070
#line 154
void cLuaAttributes::SetAttributeValue(const tLuaAttribAccessInfo &info)
{
    tTypeToAccessorsMap::iterator it = TypeAccessors.find(info.Attribute->GetType());
    if (it != TypeAccessors.end())
    {
        if (it->second.SetAttrib != NULL)
            it->second.SetAttrib(info);
    }
}

} // namespace ChallengeRuntime
