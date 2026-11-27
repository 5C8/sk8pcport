// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua State module: loads action and motion graphs into an entity's state graph controllers.

#include "entity/Entity.h"
#include "entity/iactiongraph.h"
#include "entity/imotiongraph.h"
#include "script/LuaBinding.h"
#include "state/statehierarchicalcontroller.h"

namespace Lua {
namespace ModuleState {

/**
  \brief State.LoadActionGraph(entity, filename): loads an action graph into the entity's action graph controller.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA9BA0
// (#line: the assert reports line 33, as in the original file.)
int LoadActionGraph(lua_State *lua)
{
    Sk8::Entity *entity = Binding::GetData<Sk8::Entity>(lua, 1);
    const char *filename = Binding::GetString(lua, 2);
    Sk8::IActionGraph *actionGraph;
    if (entity->QueryInterface(&actionGraph))
    {
        actionGraph->GetController()->Load(filename);
    }
    else
    {
#line 33
        XCORE_ASSERT(0);
    }
    return 0;
}

/**
  \brief State.LoadMotionGraph(entity, filename): loads a motion graph into the entity's motion graph controller.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA9CC8
// (#line: the assert reports line 56, as in the original file.)
int LoadMotionGraph(lua_State *lua)
{
    Sk8::Entity *entity = Binding::GetData<Sk8::Entity>(lua, 1);
    const char *filename = Binding::GetString(lua, 2);
    Sk8::IMotionGraph *motionGraph;
    if (entity->QueryInterface(&motionGraph))
    {
        motionGraph->GetController()->Load(filename);
    }
    else
    {
#line 56
        XCORE_ASSERT(0);
    }
    return 0;
}

/**
  \brief State.Execute(entity, path): executes a state of the entity's action graph. Not supported in this build:
         asserts first.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA9DF0
// (#line: the asserts report lines 69 and 80, as in the original file.)
int Execute(lua_State *lua)
{
#line 69
    XCORE_ASSERT(0);
    Sk8::Entity *entity = Binding::GetData<Sk8::Entity>(lua, 1);
    const char *path = Binding::GetString(lua, 2);
    Sk8::IActionGraph *actionGraph;
    if (entity->QueryInterface(&actionGraph))
    {
        actionGraph->GetController()->Execute(path);
    }
    else
    {
#line 80
        XCORE_ASSERT(0);
    }
    return 0;
}

} // namespace ModuleState

/**
  \brief Registers the State module's functions in the global table State.
  \param lua  The Lua state.
*/
// 0x82FA9F30
void BindModuleState(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "LoadActionGraph", ModuleState::LoadActionGraph },
        { Binding::BIND::TYPE_FUNC, "LoadMotionGraph", ModuleState::LoadMotionGraph },
        { Binding::BIND::TYPE_FUNC, "Execute", ModuleState::Execute },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "State", binding);
}

} // namespace Lua
