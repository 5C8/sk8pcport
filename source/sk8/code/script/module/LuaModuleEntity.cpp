// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Entity module: the simulation's entities (players) as light userdata, their positions, and whether a
/// skater exists.

#include "entity/actor.h"
#include "entity/entitymanager.h"
#include "main/flow/flowman.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleEntity {

/**
  \brief Entity.CreateSkateboard(): deprecated; asserts.
  \param lua  The Lua state.
  \return     1 (nothing is pushed).
*/
// 0x82F9A228
// (#line: the brace on line 23 and the assert on 24, as in the original file.)
int CreateSkateboard(lua_State *lua)
#line 23
{
    XCORE_ASSERT_MSG(false, "This function is deprecated!!!\n");
    return 1;
}

/**
  \brief Entity.GetPlayer(index): the entity at index in the simulation's entity manager.
  \param lua  The Lua state.
  \return     1: the entity (light userdata).
*/
// 0x82FAED40
int GetPlayer(lua_State *lua)
{
    unsigned int index = Binding::GetInt(lua, 1, 0);
    Binding::PushData(lua, Sk8::TheSimulation::Get().GetEntityManager()[index]);
    return 1;
}

/**
  \brief Entity.GetPlayerIterator(iterator): steps through the entity manager, for a Lua generic for. Without an
         iterator (nil) it starts at the first entity; an iterator that still points at an entity moves to the
         next one, any other ends the iteration.
  \param lua  The Lua state.
  \return     2: the entity (nil at the end) and the new iterator (light userdata).
*/
// 0x82FAEE30
int GetPlayerIterator(lua_State *lua)
{
    Sk8::Entity **current = Binding::GetData<Sk8::Entity *>(lua, 1, NULL);
    Sk8::EntityManager &entities = Sk8::TheSimulation::Get().GetEntityManager();

    Sk8::Entity **next;
    if (current != NULL)
    {
        if (entities.validate_iterator(current) & eastl::isf_can_dereference)
            next = current + 1;
        else
            next = entities.end();
    }
    else
    {
        next = entities.begin();
    }

    if (next != entities.end())
        Binding::PushData(lua, *next);
    else
        lua_pushnil(lua);
    Binding::PushData(lua, next);
    return 2;
}

/**
  \brief Entity.GetPosition(entity): the entity's position.
  \param lua  The Lua state.
  \return     3: x, y and z; 0 when argument 1 is not an entity.
*/
// 0x82FAEF98
int GetPosition(lua_State *lua)
{
    Sk8::Entity *entity = Binding::GetData<Sk8::Entity>(lua, 1, NULL);
    if (entity == NULL)
        return 0;

    rw::math::vpu::Vector3 pos = entity->GetPosition();
    Binding::PushFloat(lua, pos.GetX());
    Binding::PushFloat(lua, pos.GetY());
    Binding::PushFloat(lua, pos.GetZ());
    return 3;
}

/**
  \brief Entity.SetPosition(entity, x, y, z): moves the entity to (x, y, z) with the identity orientation. Not
         allowed in an online game (asserts).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA99D8
int SetPosition(lua_State *lua)
#line 122
{
    Sk8::Entity *entity = Binding::GetData<Sk8::Entity>(lua, 1, NULL);
    if (entity != NULL)
    {
#line 129
        XCORE_ASSERT(!Sk8::Net::IsInOnlineGame());
        rw::math::vpu::Vector3 position(Binding::GetFloat(lua, 2), Binding::GetFloat(lua, 3), Binding::GetFloat(lua, 4));
        rw::math::vpu::Matrix44Affine transform = rw::math::vpu::GetMatrix44Affine_Identity();
        transform.SetW(position);
        entity->SetTransform(transform);
    }
    return 0;
}

/**
  \brief Entity.DoesSkaterExist(index): whether the skater manager has a skater at index.
  \param lua  The Lua state.
  \return     1: the result.
*/
// 0x82FAF0A8
int DoesSkaterExist(lua_State *lua)
{
    int index = Binding::GetInt(lua, 1);
    bool exists = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(index) != NULL SK8_ONLINE(|| Sk8Online::RemoteSkaterShown(index));
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptSkaterExists, index, exists);)
    Binding::PushBool(lua, exists);
    return 1;
}

} // namespace ModuleEntity

/**
  \brief Registers the Entity module's functions in the global table Entity.
  \param lua  The Lua state.
*/
// 0x82FAF180
void BindModuleEntity(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "CreateSkateboard", ModuleEntity::CreateSkateboard },
        { Binding::BIND::TYPE_FUNC, "GetPlayer", ModuleEntity::GetPlayer },
        { Binding::BIND::TYPE_FUNC, "GetPlayerIterator", ModuleEntity::GetPlayerIterator },
        { Binding::BIND::TYPE_FUNC, "GetPosition", ModuleEntity::GetPosition },
        { Binding::BIND::TYPE_FUNC, "SetPosition", ModuleEntity::SetPosition },
        { Binding::BIND::TYPE_FUNC, "DoesSkaterExist", ModuleEntity::DoesSkaterExist },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Entity", binding);
}

} // namespace Lua
