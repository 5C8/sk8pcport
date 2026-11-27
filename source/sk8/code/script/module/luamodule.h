// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lua module header of the game's script\module code.
///
/// Recreated (files1): the PDB names it in the file lists of 2 modules (camera_lib.obj, script_lib.obj), but
/// no function or line record of the binary comes from it, so no code from it survives. Its declarations and
/// includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_MODULE_LUAMODULE_H
#define SK8_MODULE_LUAMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

/// game types.
enum eLuaModule
{
    eLuaModule_Debug = 0,
    eLuaModule_Script = 1,
    eLuaModule_Time = 2,
    eLuaModule_Entity = 3,
    eLuaModule_GameCameraShot = 4,
    eLuaModule_State = 5,
    eLuaModule_Trick = 6,
    eLuaModule_Random = 7,
    eLuaModule_Challenge = 8,
    eLuaModule_ChallengeTimer = 9,
    eLuaModule_Broadcasters = 10,
    eLuaModule_Film = 11,
    eLuaModule_Pause = 12,
    eLuaModule_HUD = 13,
    eLuaModule_ChallengeSpeech = 14,
    eLuaModule_ChallengeReplay = 15,
    eLuaModule_ChallengeManager = 16,
    eLuaModule_ChallengeSFX = 17,
    eLuaModule_ChallengeMusic = 18,
    eLuaModule_Online = 19,
    eLuaModule_Skate = 20,
    eLuaModule_NIS = 21,
    eLuaModule_Map = 22,
    eLuaModule_AI = 23,
    eLuaModule_Crowd = 24,
    eLuaModule_FollowTheLeader = 25,
    eLuaModule_Contest = 26,
    eLuaModule_Pro = 27,
    eLuaModule_Photo = 28,
    eLuaModule_ChallengeBoundary = 29,
    eLuaModule_Objectives = 30,
    eLuaModule_LivingWorld = 31,
    eLuaModule_Trigger = 32,
    eLuaModule_ChallengeAsset = 33,
    eLuaModule_Camera = 34,
    eLuaModule_Transition = 35,
    eLuaModule_Count = 36,
};

#endif // SK8_MODULE_LUAMODULE_H
