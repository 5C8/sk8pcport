// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua ChallengeReplay module: photo and film replays of a challenge (presentation messages), replay frame
/// queries, and camera movie and security camera functions that are empty in this build.

#include "challenge/challengestatus.h"
#include "generated/eventsys/messages/cmsgenterfilmreplay.h"
#include "generated/eventsys/messages/cmsgenterphotoreplay.h"
#include "main/simpres/datasysman.h"
#include "presentation/presentation.h"
#include "scaffold/util/singletonholder.h"
#include "script/LuaBinding.h"
#include "sim/sim.h"
#include <string.h>

namespace Lua {
namespace ModuleChallengeReplay {

/**
  \brief ChallengeReplay.EnterPhotoReplay(startFrame, endFrame, autoTimeID, frameCount, freezeFrameDelay, frames):
         starts a photo replay of the given frames (cMsgEnterPhotoReplay to the presentation).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBD9F8
// (#line: the table assert reports line 38, as in the original file.)
int EnterPhotoReplay(lua_State *lua)
{
    unsigned int startFrame = Binding::GetInt(lua, 1);
    unsigned int endFrame = Binding::GetInt(lua, 2);
    int autoTimeID = Binding::GetInt(lua, 3);
    int frameCount = Binding::GetInt(lua, 4);
    float freezeFrameDelay = Binding::GetFloat(lua, 5);
    Sk8::Challenge::tReplayFrameList replayFrameList;
    replayFrameList.Count = frameCount;

    // The frames come from the table in argument 6, at most Count of them.
#line 38
    LUA_BINDING_ASSERT(lua_istable(lua, 6));
    int frameIndex = 0;
    lua_pushnil(lua);
    while (lua_next(lua, 6) != 0)
    {
        if (frameIndex >= replayFrameList.Count)
            break;
        replayFrameList.Frames[frameIndex] = static_cast<int>(lua_tonumber(lua, -1));
        ++frameIndex;
        lua_pop(lua, 1);
    }

    cMsgEnterPhotoReplay enterPhotoReplay(startFrame, endFrame, autoTimeID, replayFrameList, freezeFrameDelay);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(enterPhotoReplay);
    return 0;
}

/**
  \brief ChallengeReplay.EnterFilmReplay(startFrame): starts a film replay from a frame (cMsgEnterFilmReplay).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBDC10
int EnterFilmReplay(lua_State *lua)
{
    cMsgEnterFilmReplay enterFilmReplay(Binding::GetInt(lua, 1), 0, 0, false);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(enterFilmReplay);
    return 0;
}

/**
  \brief ChallengeReplay.CameraIntroMovieStart(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA31A8
int CameraIntroMovieStart(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraIntroMovie(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA31B8
int CameraIntroMovie(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraIntroMovieStartTest(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA31C8
int CameraIntroMovieStartTest(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraIntroMovieEnd(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA31D8
int CameraIntroMovieEnd(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraOutroMovieSetup(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA31E8
int CameraOutroMovieSetup(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraOutroMovieSetupWithCameraInfo(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA31F8
int CameraOutroMovieSetupWithCameraInfo(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraOutroMovieStart(startFrame, endFrame, autoTimeID): starts the outro replay
         (cMsgEnterPhotoReplay with no frames and no freeze delay).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBDCD8
int CameraOutroMovieStart(lua_State *lua)
{
    unsigned int startFrame = Binding::GetInt(lua, 1);
    unsigned int endFrame = Binding::GetInt(lua, 2);
    int autoTimeID = Binding::GetInt(lua, 3);
    Sk8::Challenge::tReplayFrameList replayFrameList;
    replayFrameList.Count = 0;
    cMsgEnterPhotoReplay enterPhotoReplay(startFrame, endFrame, autoTimeID, replayFrameList, 0.0f);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(enterPhotoReplay);
    return 0;
}

/**
  \brief ChallengeReplay.CameraOutroMovieEnd(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3208
int CameraOutroMovieEnd(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.CameraBlurStart(amount, time): reads its arguments and does nothing else in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3218
int CameraBlurStart(lua_State *lua)
{
    Binding::GetFloat(lua, 1);
    Binding::GetFloat(lua, 2);
    return 0;
}

/**
  \brief ChallengeReplay.CameraBlurEnd(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA32E0
int CameraBlurEnd(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.SecurityCameraTestStart(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA32F0
int SecurityCameraTestStart(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.SecurityCameraTestEnd(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3300
int SecurityCameraTestEnd(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.SecurityCameraFlush(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3310
int SecurityCameraFlush(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.SecurityCameraAddCamera(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3320
int SecurityCameraAddCamera(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.SecurityCameraAddTransition(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3330
int SecurityCameraAddTransition(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.SecurityReplayStart(startFrame, endFrame, autoTimeID): starts the security camera film
         replay (cMsgEnterFilmReplay, IsSecurityFilm).
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FBDDD8
int SecurityReplayStart(lua_State *lua)
{
    unsigned int startFrame = Binding::GetInt(lua, 1);
    unsigned int endFrame = Binding::GetInt(lua, 2);
    cMsgEnterFilmReplay enterFilmReplay(startFrame, endFrame, Binding::GetInt(lua, 3), true);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(enterFilmReplay);
    return 0;
}

/**
  \brief ChallengeReplay.SecurityCameraCheckTransitions(): does nothing in this build.
  \param lua  The Lua state.
  \return     0 (no results).
*/
// 0x82FA3340
int SecurityCameraCheckTransitions(lua_State *lua)
{
    return 0;
}

/**
  \brief ChallengeReplay.GetLastFrameNumberWritten(): the last frame the replay data system recorded.
  \param lua  The Lua state.
  \return     1: the frame number.
*/
// 0x82FB36E8
int GetLastFrameNumberWritten(lua_State *lua)
{
    int frame = static_cast<int>(Sk8::TheSimulation::Get().GetDataSysMan().GetLastFrameNumberWritten());
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptReplayFrame, -1, frame);)   // online turns: the turn player's
    Binding::PushInt(lua, frame);
    return 1;
}

/**
  \brief ChallengeReplay.AddFrames(frame): the recorded frame numFrames forward of startFrame; both come from
         argument 1 (as the binary).
  \param lua  The Lua state.
  \return     1: the frame number.
*/
// 0x82FB37A8
int AddFrames(lua_State *lua)
{
    unsigned int startFrame = Binding::GetInt(lua, 1);
    unsigned int numFrames = Binding::GetInt(lua, 1);
    Binding::PushInt(lua, Sk8::TheSimulation::Get().GetDataSysMan().SkipForward(startFrame, numFrames));
    return 1;
}

/**
  \brief ChallengeReplay.MinusFrames(frame): the recorded frame numFrames backward of startFrame; both come from
         argument 1 (as the binary).
  \param lua  The Lua state.
  \return     1: the frame number.
*/
// 0x82FB3878
int MinusFrames(lua_State *lua)
{
    unsigned int startFrame = Binding::GetInt(lua, 1);
    unsigned int numFrames = Binding::GetInt(lua, 1);
    int frame = static_cast<int>(Sk8::TheSimulation::Get().GetDataSysMan().SkipBackward(startFrame, numFrames));
    SK8_ONLINE(Sk8Online::ScriptAnswer(Sk8Online::kScriptReplayFrame, -1, frame);)   // online turns: the turn player's
    Binding::PushInt(lua, frame);
    return 1;
}

} // namespace ModuleChallengeReplay

/**
  \brief Registers the ChallengeReplay module's functions in the global table ChallengeReplay.
  \param lua  The Lua state.
*/
// 0x82FBDEB0
void BindModuleChallengeReplay(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "EnterPhotoReplay", ModuleChallengeReplay::EnterPhotoReplay },
        { Binding::BIND::TYPE_FUNC, "EnterFilmReplay", ModuleChallengeReplay::EnterFilmReplay },
        { Binding::BIND::TYPE_FUNC, "CameraIntroMovieStart", ModuleChallengeReplay::CameraIntroMovieStart },
        { Binding::BIND::TYPE_FUNC, "CameraIntroMovieStartTest", ModuleChallengeReplay::CameraIntroMovieStartTest },
        { Binding::BIND::TYPE_FUNC, "CameraIntroMovieEnd", ModuleChallengeReplay::CameraIntroMovieEnd },
        { Binding::BIND::TYPE_FUNC, "CameraOutroMovieSetup", ModuleChallengeReplay::CameraOutroMovieSetup },
        { Binding::BIND::TYPE_FUNC, "CameraIntroMovie", ModuleChallengeReplay::CameraIntroMovie },
        { Binding::BIND::TYPE_FUNC, "CameraOutroMovieStart", ModuleChallengeReplay::CameraOutroMovieStart },
        { Binding::BIND::TYPE_FUNC, "CameraOutroMovieEnd", ModuleChallengeReplay::CameraOutroMovieEnd },
        { Binding::BIND::TYPE_FUNC, "CameraOutroMovieSetupWithCameraInfo", ModuleChallengeReplay::CameraOutroMovieSetupWithCameraInfo },
        { Binding::BIND::TYPE_FUNC, "CameraBlurStart", ModuleChallengeReplay::CameraBlurStart },
        { Binding::BIND::TYPE_FUNC, "CameraBlurEnd", ModuleChallengeReplay::CameraBlurEnd },
        { Binding::BIND::TYPE_FUNC, "SecurityCameraTestStart", ModuleChallengeReplay::SecurityCameraTestStart },
        { Binding::BIND::TYPE_FUNC, "SecurityCameraTestEnd", ModuleChallengeReplay::SecurityCameraTestEnd },
        { Binding::BIND::TYPE_FUNC, "SecurityCameraFlush", ModuleChallengeReplay::SecurityCameraFlush },
        { Binding::BIND::TYPE_FUNC, "SecurityCameraAddCamera", ModuleChallengeReplay::SecurityCameraAddCamera },
        { Binding::BIND::TYPE_FUNC, "SecurityCameraAddTransition", ModuleChallengeReplay::SecurityCameraAddTransition },
        { Binding::BIND::TYPE_FUNC, "SecurityReplayStart", ModuleChallengeReplay::SecurityReplayStart },
        { Binding::BIND::TYPE_FUNC, "SecurityCameraCheckTransitions", ModuleChallengeReplay::SecurityCameraCheckTransitions },
        { Binding::BIND::TYPE_FUNC, "GetLastFrameNumberWritten", ModuleChallengeReplay::GetLastFrameNumberWritten },
        { Binding::BIND::TYPE_FUNC, "AddFrames", ModuleChallengeReplay::AddFrames },
        { Binding::BIND::TYPE_FUNC, "MinusFrames", ModuleChallengeReplay::MinusFrames },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "ChallengeReplay", binding);
}

} // namespace Lua
