// (c) Electronic Arts. All Rights Reserved.

/// \file
/// script_lib: the game's Lua scripting sources (the Lua binding, manager, scripts and functions and the
/// script modules the challenges call) compiled as one translation unit.

// The original is sk8\code\script\script_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/script/LuaBinding.cpp"
#include "sk8/code/script/LuaDebug.cpp"
#include "sk8/code/script/LuaFunction.cpp"
#include "sk8/code/script/LuaManager.cpp"
#include "sk8/code/script/module/LuaModuleDebug.cpp"
#include "sk8/code/script/module/LuaModuleEntity.cpp"
#include "sk8/code/script/module/LuaModuleTrick.cpp"
#include "sk8/code/script/module/LuaModuleChallenge.cpp"
#include "sk8/code/script/module/LuaModuleBroadcasters.cpp"
#include "sk8/code/script/module/LuaModuleFilm.cpp"
#include "sk8/code/script/module/LuaModuleHUD.cpp"
#include "sk8/code/script/module/LuaModuleChallengeSpeech.cpp"
#include "sk8/code/script/module/LuaModuleChallengeReplay.cpp"
#include "sk8/code/script/module/LuaModuleChallengeManager.cpp"
#include "sk8/code/script/module/LuaModuleChallengeSfx.cpp"
#include "sk8/code/script/module/LuaModuleChallengeMusic.cpp"
#include "sk8/code/script/module/LuaModuleOnline.cpp"
#include "sk8/code/script/module/LuaModuleSkate.cpp"
#include "sk8/code/script/module/LuaModuleNIS.cpp"
#include "sk8/code/script/module/luamodulemap.cpp"
#include "sk8/code/script/module/LuaModuleAI.cpp"
#include "sk8/code/script/module/luamodulefollowtheleader.cpp"
#include "sk8/code/script/module/LuaModuleContest.cpp"
#include "sk8/code/script/module/luamodulepro.cpp"
#include "sk8/code/script/module/LuaModulePhoto.cpp"
#include "sk8/code/script/module/LuaModuleObjectives.cpp"
#include "sk8/code/script/module/LuaModuleTransition.cpp"
#include "sk8/code/script/LuaScript.cpp"
#include "sk8/code/script/module/LuaModuleState.cpp"
#include "sk8/code/script/module/LuaModuleTime.cpp"
#include "sk8/code/script/module/luamodulecrowd.cpp"
#include "sk8/code/script/module/luamoduletrigger.cpp"
#include "sk8/code/script/module/LuaModuleScript.cpp"
#include "sk8/code/script/module/luamoduletimer.cpp"
#include "sk8/code/script/module/luamodulepause.cpp"
#include "sk8/code/script/module/luamodulerandom.cpp"
#include "sk8/code/script/module/luamoduleboundary.cpp"
#include "sk8/code/script/module/luamodulelivingworld.cpp"
#include "sk8/code/script/module/luamodulechallengeasset.cpp"
#include "sk8/code/script/module/luamodulecamera.cpp"
#include "packages/sk8generated/dev/generated/attribsys/classes/scoring_trick.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82FAECD8: Sk8::Flow::StateMessage_ChallengeComplete::~StateMessage_ChallengeComplete (compiler-generated)
// 0x82FAED38: Sk8::Flow::StateMessage_ChallengeLeaveGame::~StateMessage_ChallengeLeaveGame (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables and globals its sources and headers define
// (Lua::sScriptStack, Lua::Function::INVALID).
