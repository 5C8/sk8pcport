// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scene system types: the scene name hash, the loader and NIS state enums, and the scene and character
/// animation data file records.

#ifndef SCENE_SYS_SCENETYPES_H
#define SCENE_SYS_SCENETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "ICE/runtime/common/icemath.h"
#include "scaffold/core/memory/eastl_allocator.h"

namespace Sk8 {
namespace Scene {

/// Hashes a scene system name string with ICE's string hash (hash maps keyed by name).
struct SceneString_ICEHash
{
    // 0x82F58E28
    unsigned int operator()(const eastl::basic_string<char,xcore::eastl_alloc<39> > &x) const
    {
        return ICE::StringHash(x.c_str());
    }
};

// The types below are used only by the scene system (scene_lib); the generator had put them in sceneloader.h.

/// Header of a character animation data file (scene character animation saver).
struct CharAnimDataFileHeader_t
{
    unsigned int fileIDA;
    unsigned int fileIDB;
    unsigned int numBones;
    unsigned int numFrames;
};

/// One bone name record of a character animation data file.
struct CharAnimDataBoneName_t
{
    char boneName[32];
};

/// Header of the scene bin file (the scene directory): the scene and scene character record counts.
struct SceneBinFileHeader_t
{
    unsigned int fileIDA;
    unsigned int fileIDB;
    unsigned int numScenes;
    unsigned int numSceneInfos;
};

/// One scene of the scene bin file: name, type, play flags, location, length and its character records.
struct SceneBinProperties_t
{
    unsigned int mNameHash;
    unsigned char mType;
    unsigned char mIsInGame;
    unsigned char mIsReplayOn;
    unsigned char mCameraTrack;
    float mLocationX;
    float mLocationY;
    float mLocationZ;
    float mOrientationX;
    float mOrientationY;
    float mOrientationZ;
    float mLength;
    unsigned short mNumSceneInfoCharacters;
    unsigned short mPosSceneInfoStart;
    char mName[64];
};

/// One character of a scene in the scene bin file: name, schema category and starting animation.
struct SceneBinCharacterInfo_t
{
    char mName[32];
    char mCategory[16];
    char mStartAnimDB[64];
    char mStartAnimName[36];
};

/// Slot of an entity in a scene.
enum eEntityIndex
{
    SCENE_ENTITY_INVALID = -1,
    SCENE_ENTITY_0 = 0,
    SCENE_ENTITY_1 = 1,
    SCENE_ENTITY_2 = 2,
    SCENE_ENTITY_3 = 3,
    SCENE_ENTITY_4 = 4,
    SCENE_ENTITY_5 = 5,
    SCENE_ENTITY_6 = 6,
    SCENE_ENTITY_7 = 7,
    SCENE_ENTITY_COUNT = 8,
};

/// What a scene loader (ILoader) loads.
enum eLoaderType
{
    LOADER_TYPE_NONE = 0,
    LOADER_TYPE_SCENE_CHARACTER = 1,
    LOADER_TYPE_SCENE_CHARACTER_ANIM = 2,
};

/// Why an NIS was stopped.
enum eNISKillType
{
    NIS_KILL_TYPE_NONE = 0,
    NIS_KILL_TYPE_ERROR = 1,
    NIS_KILL_TYPE_COMPLETED = 2,
    NIS_KILL_TYPE_INPUT = 3,
    NIS_KILL_TYPE_MESSAGE = 4,
    NIS_KILL_TYPE_COUNT = 5,
};

/// Steps of starting an NIS: stop the simulation, load, wait for the streamer and for the front end.
enum eNISLoadState
{
    NIS_LOAD_STATE_NONE = 0,
    NIS_LOAD_STATE_WAIT_FOR_SIM_STOP = 1,
    NIS_LOAD_STATE_LOADING = 2,
    NIS_LOAD_STATE_WAIT_FOR_STREAMER = 3,
    NIS_LOAD_STATE_WAIT_FOR_FE_GO = 4,
    NIS_LOAD_STATE_COUNT = 5,
};

/// Where scene characters render: an in-game NIS or the trick book.
enum eSceneRenderMode
{
    SCENE_RENDER_MODE_GAME_NIS = 0,
    SCENE_RENDER_MODE_TRICKBOOK = 1,
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENETYPES_H
