// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Debug module: printing, debug overlay text and the debug graph for scripts.

#include "debug/debuggraph.h"
#include "debug/debugoverlay.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/print.h"
#if defined(SK8_PC)
#include "sk8pc/log.h"
#endif

namespace Lua {
namespace ModuleDebug {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> > TheDebugGraph;

/**
  \brief Debug.CreateTracerManager(): not supported in this build; asserts.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82F9A1D0
// (#line: the brace and the assert on lines 20 and 21, as in the original file.)
int CreateTracerManager(lua_State *lua)
#line 20
{
    XCORE_ASSERT(0);
    return 0;
}

/**
  \brief Debug.Print(text): prints a line on the Lua print channel.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA9918
// (#line: the print reports line 39, as in the original file.)
int Print(lua_State *lua)
{
    const char *text = Binding::GetString(lua, 1);
#line 39
    XCORE_PRINT("Lua", "%s\n", text);
#if defined(SK8_PC)
    if (sk8pc::ScriptTrace())
        sk8pc::Logf("[script] %s\n", text != NULL ? text : "(nil)");
#endif
    return 0;
}

/**
  \brief Debug.DebugText(text, x, y): draws text on the debug overlay for one frame, in white with a shadow.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAE858
int DebugText(lua_State *lua)
{
    const char *text = Binding::GetString(lua, 1);
    int x = Binding::GetInt(lua, 2);
    int y = Binding::GetInt(lua, 3);
    // The text goes in as the format string.
    TheDebugOverlay::Get().DrawText2D(x, y, xcore::tRGBA::kWhite, true, text);
    return 0;
}

/**
  \brief Debug.DebugTextTimed(text, x, y, life): draws text on the debug overlay for a while, in white with a
         shadow.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAE968
int DebugTextTimed(lua_State *lua)
{
    const char *text = Binding::GetString(lua, 1);
    int x = Binding::GetInt(lua, 2);
    int y = Binding::GetInt(lua, 3);
    int life = Binding::GetInt(lua, 4);
    TheDebugOverlay::Get().DrawText2DPersistent(x, y, xcore::tRGBA::kWhite, true, life, text);
    return 0;
}

/**
  \brief Debug.DebugTextPermanent(text, x, y): draws text on the debug overlay until RemoveTextPermanent removes it,
         in white with a shadow.
  \param lua  The Lua state.
  \return     1: the text's shape, as a light userdata.
*/
// 0x82FAEA90
int DebugTextPermanent(lua_State *lua)
{
    const char *text = Binding::GetString(lua, 1);
    int x = Binding::GetInt(lua, 2);
    int y = Binding::GetInt(lua, 3);
    Sk8::Debug::Shape *shape = TheDebugOverlay::Get().DrawText2DPermanent(x, y, xcore::tRGBA::kWhite, true, text);
    Binding::PushData(lua, shape);
    return 1;
}

/**
  \brief Debug.RemoveTextPermanent(shape): removes text that DebugTextPermanent drew (nil does nothing).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FAEBA8
int RemoveTextPermanent(lua_State *lua)
{
    Sk8::Debug::Shape *shape = Binding::GetData<Sk8::Debug::Shape>(lua, 1);
    if (shape != NULL)
        TheDebugOverlay::Get().Remove2DPermanent(shape);
    return 0;
}

/**
  \brief Debug.DebugEnableGraph(enable): turns the debug graph on or off.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBC930
int DebugEnableGraph(lua_State *lua)
{
    bool enable = Binding::GetBool(lua, 1);
    TheDebugGraph::Instance().SetEnabled(enable);
    return 0;
}

/**
  \brief Debug.DebugEnableChannel(name, enable): turns a channel of the debug graph on or off.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBC9C8
int DebugEnableChannel(lua_State *lua)
{
    const char *name = Binding::GetString(lua, 1);
    bool enable = Binding::GetBool(lua, 2);
    TheDebugGraph::Instance().EnableChannel(name, enable);
    return 0;
}

} // namespace ModuleDebug

/**
  \brief Registers the Debug module's functions in the global table Debug.
  \param lua  The Lua state.
*/
// 0x82FBCAA0
void BindModuleDebug(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "CreateTracerManager", ModuleDebug::CreateTracerManager },
        { Binding::BIND::TYPE_FUNC, "Print", ModuleDebug::Print },
        { Binding::BIND::TYPE_FUNC, "DebugText", ModuleDebug::DebugText },
        { Binding::BIND::TYPE_FUNC, "DebugTextTimed", ModuleDebug::DebugTextTimed },
        { Binding::BIND::TYPE_FUNC, "DebugTextPermanent", ModuleDebug::DebugTextPermanent },
        { Binding::BIND::TYPE_FUNC, "RemoveTextPermanent", ModuleDebug::RemoveTextPermanent },
        { Binding::BIND::TYPE_FUNC, "DebugEnableGraph", ModuleDebug::DebugEnableGraph },
        { Binding::BIND::TYPE_FUNC, "DebugEnableChannel", ModuleDebug::DebugEnableChannel },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Debug", binding);
}

} // namespace Lua
