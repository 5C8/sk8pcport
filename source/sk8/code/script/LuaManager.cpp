// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua::Manager: launches, updates and terminates the Lua scripts, creates their Lua states (allocator, panic
/// handler, standard libraries and the game's C modules) and hands the challenge runtime the accessors that push
/// the game's attribute types to the challenge scripts.

#include "luamanager.h"

#include "luadebug.h"
#include "luascript.h"
#include "be/be_online.h"
#include "challenge/challengestatus.h"
#include "challenge/lua/luaattributes.h"
#include "fe/fe_thumbnail.h"
#include "generated/attribsys/classes/challenges.h"
#include "net/netinputevent.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "sk8extern/scene/scenenotificationids.h"
#include "util/WorldPainter/quadtree.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <string.h>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

namespace Lua {

// The binding functions of the game's Lua modules: each module's source file defines one (BindModuleGameCameraShot
// is the camera library's).
void BindModuleDebug(lua_State *lua);
void BindModuleScript(lua_State *lua);
void BindModuleTime(lua_State *lua);
void BindModuleEntity(lua_State *lua);
void BindModuleGameCameraShot(lua_State *lua);
void BindModuleState(lua_State *lua);
void BindModuleTrick(lua_State *lua);
void BindModuleRandom(lua_State *lua);
void BindModuleChallenge(lua_State *lua);
void BindModuleChallengeTimer(lua_State *lua);
void BindModuleBroadcasters(lua_State *lua);
void BindModuleFilm(lua_State *lua);
void BindModulePause(lua_State *lua);
void BindModuleHUD(lua_State *lua);
void BindModuleChallengeSpeech(lua_State *lua);
void BindModuleChallengeReplay(lua_State *lua);
void BindModuleChallengeManager(lua_State *lua);
void BindModuleChallengeSFX(lua_State *lua);
void BindModuleChallengeMusic(lua_State *lua);
void BindModuleOnline(lua_State *lua);
void BindModuleSkate(lua_State *lua);
void BindModuleNIS(lua_State *lua);
void BindModuleMap(lua_State *lua);
void BindModuleAI(lua_State *lua);
void BindModuleCrowd(lua_State *lua);
void BindModuleFollowTheLeader(lua_State *lua);
void BindModuleContest(lua_State *lua);
void BindModulePro(lua_State *lua);
void BindModulePhoto(lua_State *lua);
void BindModuleChallengeBoundary(lua_State *lua);
void BindModuleObjectives(lua_State *lua);
void BindModuleLivingWorld(lua_State *lua);
void BindModuleTrigger(lua_State *lua);
void BindModuleChallengeAsset(lua_State *lua);
void BindModuleCamera(lua_State *lua);
void BindModuleTransition(lua_State *lua);

} // namespace Lua

/// The modules every Lua state gets, registered in this order by Manager::PerformLuaCBinding.
static void (*sModuleList[])(lua_State *) =
{
    Lua::BindModuleDebug,
    Lua::BindModuleScript,
    Lua::BindModuleTime,
    Lua::BindModuleEntity,
    Lua::BindModuleGameCameraShot,
    Lua::BindModuleState,
    Lua::BindModuleTrick,
    Lua::BindModuleRandom,
    Lua::BindModuleChallenge,
    Lua::BindModuleChallengeTimer,
    Lua::BindModuleBroadcasters,
    Lua::BindModuleFilm,
    Lua::BindModulePause,
    Lua::BindModuleHUD,
    Lua::BindModuleChallengeSpeech,
    Lua::BindModuleChallengeReplay,
    Lua::BindModuleChallengeManager,
    Lua::BindModuleChallengeSFX,
    Lua::BindModuleChallengeMusic,
    Lua::BindModuleOnline,
    Lua::BindModuleSkate,
    Lua::BindModuleNIS,
    Lua::BindModuleMap,
    Lua::BindModuleAI,
    Lua::BindModuleCrowd,
    Lua::BindModuleFollowTheLeader,
    Lua::BindModuleContest,
    Lua::BindModulePro,
    Lua::BindModulePhoto,
    Lua::BindModuleChallengeBoundary,
    Lua::BindModuleObjectives,
    Lua::BindModuleLivingWorld,
    Lua::BindModuleTrigger,
    Lua::BindModuleChallengeAsset,
    Lua::BindModuleCamera,
    Lua::BindModuleTransition
};

namespace ChallengeRuntime {

// The challenge runtime pushes an attribute of a challenge to its script through the accessor that
// Manager::GetLuaAccessorBindingTable lists for the attribute's type. The generic PushAttribValue (luaattributes.h)
// pushes the value as a number; the game's types below are specializations. A structure (and the enumerations the
// scripts only hand back to the modules) is pushed as a light userdata pointing at the attribute element, which
// the modules read back with Binding::GetData; Attribute::Get gives a zero element when the index is out of range.

/**
  \brief Pushes a trigger volume instance ID attribute: its volume ID, as a number.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8928
template <>
void PushAttribValue<Sk8::Challenge::tTriggerVolumeInstanceID>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tTriggerVolumeInstanceID &instanceID =
        info.Attribute->Get<Sk8::Challenge::tTriggerVolumeInstanceID>(info.AttributeIndex);
    lua_pushnumber(info.LuaState, static_cast<lua_Number>(instanceID.VolumeID));
}

/**
  \brief Pushes a scene type attribute as a number.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA89C0
template <>
void PushAttribValue<Sk8::Scene::eSceneType>(const tLuaAttribAccessInfo &info)
{
    lua_pushnumber(info.LuaState, static_cast<lua_Number>(info.Attribute->Get<Sk8::Scene::eSceneType>(info.AttributeIndex)));
}

/**
  \brief Pushes a location ID attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8A68
template <>
void PushAttribValue<Sk8::Challenge::tLocationID>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tLocationID &value = info.Attribute->Get<Sk8::Challenge::tLocationID>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tLocationID *>(&value));
}

/**
  \brief Pushes a camera pan attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8AF8
template <>
void PushAttribValue<Sk8::Challenge::tCameraPanInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tCameraPanInfo &value = info.Attribute->Get<Sk8::Challenge::tCameraPanInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tCameraPanInfo *>(&value));
}

/**
  \brief Pushes a trick sequence attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8B88
template <>
void PushAttribValue<Sk8::Challenge::tTrickSequenceInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tTrickSequenceInfo &value = info.Attribute->Get<Sk8::Challenge::tTrickSequenceInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tTrickSequenceInfo *>(&value));
}

/**
  \brief Pushes a trick type bonus attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8C18
template <>
void PushAttribValue<Sk8::Challenge::tTrickTypeBonus>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tTrickTypeBonus &value = info.Attribute->Get<Sk8::Challenge::tTrickTypeBonus>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tTrickTypeBonus *>(&value));
}

/**
  \brief Pushes a 4-point graph attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8CA8
template <>
void PushAttribValue<Sk8::PointNegGraphData4>(const tLuaAttribAccessInfo &info)
{
    const Sk8::PointNegGraphData4 &value = info.Attribute->Get<Sk8::PointNegGraphData4>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::PointNegGraphData4 *>(&value));
}

/**
  \brief Pushes an 8-point graph attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8D38
template <>
void PushAttribValue<Sk8::PointNegGraphData8>(const tLuaAttribAccessInfo &info)
{
    const Sk8::PointNegGraphData8 &value = info.Attribute->Get<Sk8::PointNegGraphData8>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::PointNegGraphData8 *>(&value));
}

/**
  \brief Pushes a 16-point graph attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8DC8
template <>
void PushAttribValue<Sk8::PointNegGraphData16>(const tLuaAttribAccessInfo &info)
{
    const Sk8::PointNegGraphData16 &value = info.Attribute->Get<Sk8::PointNegGraphData16>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::PointNegGraphData16 *>(&value));
}

/**
  \brief Pushes a follow-the-leader warning attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8E58
template <>
void PushAttribValue<Sk8::Challenge::tFollowTheLeaderWarningInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tFollowTheLeaderWarningInfo &value =
        info.Attribute->Get<Sk8::Challenge::tFollowTheLeaderWarningInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tFollowTheLeaderWarningInfo *>(&value));
}

/**
  \brief Pushes a film measurement objective attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8EE8
template <>
void PushAttribValue<Sk8::Challenge::tFilmMeasurementObjective>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tFilmMeasurementObjective &value =
        info.Attribute->Get<Sk8::Challenge::tFilmMeasurementObjective>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tFilmMeasurementObjective *>(&value));
}

/**
  \brief Pushes a skate shop HUD type attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA8F78
template <>
void PushAttribValue<Sk8::FE::eSk8HUDSkateShopType>(const tLuaAttribAccessInfo &info)
{
    const Sk8::FE::eSk8HUDSkateShopType &value = info.Attribute->Get<Sk8::FE::eSk8HUDSkateShopType>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::FE::eSk8HUDSkateShopType *>(&value));
}

/**
  \brief Pushes an announcer speech ID attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9008
template <>
void PushAttribValue<Sk8::Audio::eSk8Spch_Announcer_ID>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Audio::eSk8Spch_Announcer_ID &value = info.Attribute->Get<Sk8::Audio::eSk8Spch_Announcer_ID>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Audio::eSk8Spch_Announcer_ID *>(&value));
}

/**
  \brief Pushes a teleporter HUD type attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9098
template <>
void PushAttribValue<Sk8::FE::eSk8HUDTeleporterType>(const tLuaAttribAccessInfo &info)
{
    const Sk8::FE::eSk8HUDTeleporterType &value = info.Attribute->Get<Sk8::FE::eSk8HUDTeleporterType>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::FE::eSk8HUDTeleporterType *>(&value));
}

/**
  \brief Pushes a train station HUD type attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9128
template <>
void PushAttribValue<Sk8::FE::eSk8HUDTrainStationType>(const tLuaAttribAccessInfo &info)
{
    const Sk8::FE::eSk8HUDTrainStationType &value = info.Attribute->Get<Sk8::FE::eSk8HUDTrainStationType>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::FE::eSk8HUDTrainStationType *>(&value));
}

/**
  \brief Pushes a round paths attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA91B8
template <>
void PushAttribValue<Sk8::Challenge::tRoundPaths>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tRoundPaths &value = info.Attribute->Get<Sk8::Challenge::tRoundPaths>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tRoundPaths *>(&value));
}

/**
  \brief Pushes a speech attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9248
template <>
void PushAttribValue<Sk8::Challenge::tSpeechInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tSpeechInfo &value = info.Attribute->Get<Sk8::Challenge::tSpeechInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tSpeechInfo *>(&value));
}

/**
  \brief Pushes a follow-me speech attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA92D8
template <>
void PushAttribValue<Sk8::Challenge::tFollowMeSpeechInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tFollowMeSpeechInfo &value = info.Attribute->Get<Sk8::Challenge::tFollowMeSpeechInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tFollowMeSpeechInfo *>(&value));
}

/**
  \brief Pushes an own-the-spot speech attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9368
template <>
void PushAttribValue<Sk8::Challenge::tOwnSpotSpeechInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tOwnSpotSpeechInfo &value = info.Attribute->Get<Sk8::Challenge::tOwnSpotSpeechInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tOwnSpotSpeechInfo *>(&value));
}

/**
  \brief Pushes a context speech attribute as a light userdata.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA93F8
template <>
void PushAttribValue<Sk8::Challenge::tContextSpeechInfo>(const tLuaAttribAccessInfo &info)
{
    const Sk8::Challenge::tContextSpeechInfo &value = info.Attribute->Get<Sk8::Challenge::tContextSpeechInfo>(info.AttributeIndex);
    lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tContextSpeechInfo *>(&value));
}

/**
  \brief Pushes a world painter layer ID attribute as a number.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9488
template <>
void PushAttribValue<WorldPainter::eLayerID>(const tLuaAttribAccessInfo &info)
{
    lua_pushnumber(info.LuaState, static_cast<lua_Number>(info.Attribute->Get<WorldPainter::eLayerID>(info.AttributeIndex)));
}

/**
  \brief Pushes a spectator spawn attribute as a light userdata; past the end of the attribute's array the pointer
         is NULL.
  \param info  The attribute access: Lua state, attribute and element index.
*/
// 0x82FA9530
template <>
void PushAttribValue<Sk8::Challenge::tSpectatorSpawnInfo>(const tLuaAttribAccessInfo &info)
{
    if (info.AttributeIndex < static_cast<int>(info.Attribute->GetLength()))
    {
        const Sk8::Challenge::tSpectatorSpawnInfo &value =
            info.Attribute->Get<Sk8::Challenge::tSpectatorSpawnInfo>(info.AttributeIndex);
        lua_pushlightuserdata(info.LuaState, const_cast<Sk8::Challenge::tSpectatorSpawnInfo *>(&value));
    }
    else
    {
        lua_pushlightuserdata(info.LuaState, NULL);
    }
}

} // namespace ChallengeRuntime

namespace Lua {

/**
  \brief The Lua states' allocator (a lua_Alloc). Blocks come from the Lua memory category in multiples of 16
         bytes, so a reallocation that stays within the rounded size keeps the block; otherwise the contents move
         to a new block.
  \param ud     User data (unused).
  \param ptr    The block to reallocate or free; NULL for a new block.
  \param osize  The block's size; 0 when ptr is NULL.
  \param nsize  The size wanted; 0 frees the block.
  \return       The block, or NULL when nsize is 0.
*/
// 0x82FA95E8
// (#line: the assert reports line 244, as in the original file.)
static void *LuaAlloc(void *ud, void *ptr, unsigned int osize, unsigned int nsize)
{
#line 244
    XCORE_ASSERT((ptr == NULL) == (osize == 0));
    unsigned int oldSize = (osize + 15) & ~15u;
    unsigned int newSize = (nsize + 15) & ~15u;
    if (oldSize == newSize)
        return ptr;

    void *newPtr = NULL;
    if (newSize != 0)
        newPtr = new (kMemCategory_Lua, "LuaAlloc", EA::Allocator::MEM_PERM) char[newSize];
    if (oldSize != 0 && newSize != 0)
        rw::core::stdc::MemCopy(newPtr, ptr, oldSize < newSize ? oldSize : newSize);
    if (ptr != NULL)
        delete[] static_cast<char *>(ptr);
    return newPtr;
}

// 0x82FAE0B0
Manager::Manager()
{
}

// 0x82FAE0E8
Manager::~Manager()
{
}

/**
  \brief Runs a script held in a buffer.
  \param name    The script's name (Terminate finds the script by it).
  \param buffer  The script's text.
  \param flags   LaunchFlags: Launch_TerminateExisting first terminates the running scripts of this name;
                 Launch_NonTask runs the buffer to completion at once on a temporary script without a fiber,
                 instead of adding a script to the manager (which then also runs library/startup.lua).
*/
// 0x82FC1B00
void Manager::LaunchBuffer(const char *name, const char *buffer, unsigned int flags)
{
    if (flags & Launch_TerminateExisting)
        Terminate(name);

    if (flags & Launch_NonTask)
    {
        Script oneShot(*this, name, false);
        oneShot.ExecuteBuffer(buffer);
    }
    else
    {
        Script *script = new (kMemCategory_Lua, "Script", EA::Allocator::MEM_PERM) Script(*this, name, true);
        mScriptList.push_back(script);
        script->ExecuteBuffer(buffer);
        script->ExecuteFile("library/startup.lua");
    }
}

/**
  \brief Runs a script file.
  \param filename  The script file, also the script's name.
  \param flags     LaunchFlags, as for LaunchBuffer.
*/
// 0x82FC1C78
void Manager::Launch(const char *filename, unsigned int flags)
{
    if (flags & Launch_TerminateExisting)
        Terminate(filename);

    if (flags & Launch_NonTask)
    {
        Script oneShot(*this, filename, false);
        oneShot.ExecuteFile(filename);
    }
    else
    {
        Script *script = new (kMemCategory_Lua, "Script", EA::Allocator::MEM_PERM) Script(*this, filename, true);
        mScriptList.push_back(script);
        script->ExecuteFile(filename);
        script->ExecuteFile("library/startup.lua");
    }
}

/**
  \brief Flags every script of a name for termination; Update destroys them.
  \param name  The scripts' name (compared without case).
*/
// 0x82FA9700
void Manager::Terminate(const char *name)
{
    for (eastl::vector<Script *, eastl::allocator>::iterator iter = mScriptList.begin(); iter != mScriptList.end(); ++iter)
    {
        Script *script = *iter;
        if (stricmp(script->GetName(), name) == 0)
            script->Terminate();
    }
}

/**
  \brief Removes a script from the manager's list (the script object itself is not freed).
  \param script  The script, which must be in the list.
*/
// 0x82FBFE38
// (#line: the brace on line 353 and the assert on 355, as in the original file.)
void Manager::Destroy(Script *script)
#line 353
{
    eastl::vector<Script *, eastl::allocator>::iterator iter = eastl::find(mScriptList.begin(), mScriptList.end(), script);
    XCORE_ASSERT(iter != mScriptList.end());
    mScriptList.erase(iter);
}

/**
  \brief Updates every script, and destroys the ones flagged for termination.
  \param dT  The frame time.
*/
// 0x82FC17A0
void Manager::Update(float dT)
{
    for (unsigned int i = 0; i < mScriptList.size(); )
    {
        Script *script = mScriptList[i];
        if (script->IsTerminating())
        {
            // Destroy removes the script, so the next one moves to index i.
            Destroy(script);
        }
        else
        {
            script->Update(dT);
            ++i;
        }
    }
}

/**
  \brief Creates a Lua state: the Lua allocator, the panic handler and the standard libraries.
  \return  The new state.
*/
// 0x82FA9778
lua_State *Manager::CreateLuaState()
{
    lua_State *lua = lua_newstate(LuaAlloc, NULL);
    lua_atpanic(lua, Debug::OnPanic);
    luaL_openlibs(lua);
    return lua;
}

/**
  \brief Registers the game's C modules in a Lua state.
  \param state  The Lua state.
*/
// 0x82F9A160
void Manager::PerformLuaCBinding(lua_State *state)
{
    const int moduleCount = sizeof(sModuleList) / sizeof(sModuleList[0]);
    for (int i = 0; i < moduleCount; ++i)
        sModuleList[i](state);
}

/**
  \brief Registers the game's global values in a Lua state: there are none.
  \param state  The Lua state.
*/
// 0x82F9A1B8
void Manager::PerformLuaGlobalBinding(lua_State *state)
{
}

/**
  \brief Runs the challenge scripts' global definitions (data\script/challenge/global.lua) in a Lua state; a load
         error asserts with Lua's message.
  \param state  The Lua state.
*/
// 0x82FAE150
// (#line: the asserts report lines 421 and 427, as in the original file.)
void Manager::PerformChallengeBinding(lua_State *state)
{
    unsigned int bufferSize = 0;
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *buffer = static_cast<char *>(fileLoader.SyncLoad("data\\script/challenge/global.lua", &bufferSize, 0, 16,
                                                           &xallocator.GetCoreAllocator(kMemCategory_Lua)));
#line 421
    XCORE_ASSERT(buffer != 0);

    if (luaL_loadbuffer(state, buffer, bufferSize, "data\\script/challenge/global.lua") != 0)
    {
        if (lua_isstring(state, -1))
        {
#line 427
            XCORE_ASSERT_MSG(false, "LUA PANIC: %s\n", lua_tostring(state, -1));
        }
    }

    lua_pcall(state, 0, 0, 0);
    delete[] buffer;
}

/**
  \brief Gives the challenge runtime the accessors of the game's attribute types, by type name.
  \param gameBindTable  Receives the table.
  \return               The number of entries in the table.
*/
// 0x82FAE2F8
int Manager::GetLuaAccessorBindingTable(ChallengeRuntime::tLuaAccessorBinding **gameBindTable)
{
    // Built on the first call: this compiler does not fold an address taken with & of a template specialization
    // into static data, so only the first name is static data.
    static ChallengeRuntime::tLuaAccessorBinding bindingTable[] =
    {
        { "ChallengePrereq::eChallengeLevel", { &ChallengeRuntime::PushAttribValue<ChallengePrereq::eChallengeLevel>, NULL } },
        { "Sk8::Challenge::eFilmChallengeType", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::eFilmChallengeType>, NULL } },
        { "Sk8::Challenge::tTriggerVolumeInstanceID", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tTriggerVolumeInstanceID>, NULL } },
        { "Sk8::Challenge::tCameraPanInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tCameraPanInfo>, NULL } },
        { "Sk8::Score::ETrickType", { &ChallengeRuntime::PushAttribValue<Sk8::Score::ETrickType>, NULL } },
        { "Sk8::Challenge::tLocationID", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tLocationID>, NULL } },
        { "Sk8::Challenge::eSkateChallengeType", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::eSkateChallengeType>, NULL } },
        { "Sk8::Audio::eSk8Spch_Announcer_ID", { &ChallengeRuntime::PushAttribValue<Sk8::Audio::eSk8Spch_Announcer_ID>, NULL } },
        { "Sk8::Challenge::tTrickSequenceInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tTrickSequenceInfo>, NULL } },
        { "Sk8::Scene::eSceneType", { &ChallengeRuntime::PushAttribValue<Sk8::Scene::eSceneType>, NULL } },
        { "Sk8::Challenge::tTrickTypeBonus", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tTrickTypeBonus>, NULL } },
        { "Sk8::Challenge::eChallengeTypes", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::eChallengeTypes>, NULL } },
        // The original lists tTrickTypeBonus twice.
        { "Sk8::Challenge::tTrickTypeBonus", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tTrickTypeBonus>, NULL } },
        { "Sk8::PointNegGraphData4", { &ChallengeRuntime::PushAttribValue<Sk8::PointNegGraphData4>, NULL } },
        { "Sk8::PointNegGraphData8", { &ChallengeRuntime::PushAttribValue<Sk8::PointNegGraphData8>, NULL } },
        { "Sk8::PointNegGraphData16", { &ChallengeRuntime::PushAttribValue<Sk8::PointNegGraphData16>, NULL } },
        { "Sk8::Challenge::tFollowTheLeaderWarningInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tFollowTheLeaderWarningInfo>, NULL } },
        { "Sk8::Challenge::tFilmMeasurementObjective", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tFilmMeasurementObjective>, NULL } },
        { "Sk8::Challenge::tRoundPaths", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tRoundPaths>, NULL } },
        { "Sk8::Challenge::ePhotoChallengePhotoType", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::ePhotoChallengePhotoType>, NULL } },
        { "Sk8::Scene::eNISChallengeNotification", { &ChallengeRuntime::PushAttribValue<Sk8::Scene::eNISChallengeNotification>, NULL } },
        { "Sk8::Challenge::tSpeechInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tSpeechInfo>, NULL } },
        { "Sk8::Challenge::tFollowMeSpeechInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tFollowMeSpeechInfo>, NULL } },
        { "Sk8::Challenge::tOwnSpotSpeechInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tOwnSpotSpeechInfo>, NULL } },
        { "Sk8::Challenge::tContextSpeechInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tContextSpeechInfo>, NULL } },
        { "Sk8::BE::ObjectiveType", { &ChallengeRuntime::PushAttribValue<Sk8::BE::ObjectiveType>, NULL } },
        { "WorldPainter::eLayerID", { &ChallengeRuntime::PushAttribValue<WorldPainter::eLayerID>, NULL } },
        { "Sk8::Challenge::tSpectatorSpawnInfo", { &ChallengeRuntime::PushAttribValue<Sk8::Challenge::tSpectatorSpawnInfo>, NULL } },
    };

    *gameBindTable = bindingTable;
    return sizeof(bindingTable) / sizeof(bindingTable[0]);
}

} // namespace Lua
