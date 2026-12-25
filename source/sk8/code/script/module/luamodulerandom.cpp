// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Random module: the challenge status's random numbers for scripts.

#include "challenge/sk8challengesystem.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"

namespace Lua {
namespace ModuleRandom {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Random.GetRandomNumber(max): a random number from the challenge status's generator.
  \param lua  The Lua state.
  \return     1: the number.
*/
// 0x82FB5560
int GetRandomNumber(lua_State *lua)
{
    int max = Binding::GetInt(lua, 1);
    int number = TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetRandomNumber(max);
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptRandom, -1, number);)   // online turns: the turn player's draw
    Binding::PushInt(lua, number);
    return 1;
}

/**
  \brief Random.GetRandomNumberRange(min, max): a random number in a range from the challenge status's generator.
  \param lua  The Lua state.
  \return     1: the number.
*/
// 0x82FB5648
int GetRandomNumberRange(lua_State *lua)
{
    int min = Binding::GetInt(lua, 1);
    int max = Binding::GetInt(lua, 2);
    int number = TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetRandomNumberRange(min, max);
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptRandom, -1, number);)   // online turns: the turn player's draw
    Binding::PushInt(lua, number);
    return 1;
}

} // namespace ModuleRandom

/**
  \brief Registers the Random module's functions in the global table Random.
  \param lua  The Lua state.
*/
// 0x82FB5748
void BindModuleRandom(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "GetRandomNumber", ModuleRandom::GetRandomNumber },
        { Binding::BIND::TYPE_FUNC, "GetRandomNumberRange", ModuleRandom::GetRandomNumberRange },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Random", binding);
}

} // namespace Lua
