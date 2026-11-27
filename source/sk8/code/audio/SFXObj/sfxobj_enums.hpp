// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sfxobj enums header of the game's audio\sfxobj code.
///
/// Recreated (files1): the PDB names it in the file lists of 3 modules (audio_lib.obj, audioobjs_lib.obj,
/// ...), but no function or line record of the binary comes from it, so no code from it survives. Its
/// declarations and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_SFXOBJ_SFXOBJ_ENUMS_HPP
#define SK8_SFXOBJ_SFXOBJ_ENUMS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "snd/sndo.h"
#include "generated/attribsys/classes/aud_pedestrian_hash.h"

/// game types.
enum eSFXOBJ_COLLISION_TYPES
{
    SFXOBJ_COLLISION = 0,
};

enum eSFXOBJ_CROWD_TYPES
{
    SFXOBJ_CROWD = 0,
};

enum eSFXOBJ_EMITTER_TYPES
{
    SFXOBJ_EMITTER = 0,
};

enum eSFXOBJ_ENVIRONMENT_TYPES
{
    SFXOBJ_AMBIENCE = 0,
};

enum eSFXOBJ_MAIN_TYPES
{
    SFXOBJ_PLUGINTEST = 0,
    SFXOBJ_ANNOUNCER = 1,
    SFXOBJ_MUSIC = 2,
    SFXOBJ_MASTER = 3,
    SFXOBJ_CAMERAMAN = 4,
    SFXOBJ_CROWDS = 5,
    SFXOBJ_REVERB = 6,
    SFXOBJ_NIS = 7,
    SFXOBJ_PAUSE = 8,
    SFXOBJ_MAINSPEECH = 9,
};

enum eSFXOBJ_PEDESTRIAN_TYPES
{
    SFXOBJ_SPEECH = 0,
    SFXOBJ_FOOTSTEPS = 1,
};

enum eSFXOBJ_SKATER_TYPES
{
    SFXOBJ_SKATEBOARD = 0,
    SFXOBJ_CONTACTS = 1,
    SFXOBJ_WHEELS = 2,
    SFXOBJ_RAIL = 3,
    SFXOBJ_CRACKS = 4,
    SFXOBJ_TRICK = 5,
    SFXOBJ_CLOTH = 6,
    SFXOBJ_PLYRSPEECH = 7,
    SFXOBJ_TREATMENTS = 8,
};

enum eSFXOBJ_TRAFFIC_TYPES
{
    SFXOBJ_TRAFFICENGINE = 0,
    SFXOBJ_TRAFFICSKIDS = 1,
    SFXOBJ_TRAFFICHORN = 2,
    SFXOBJ_TRAFFICWOOSH = 3,
};

#endif // SK8_SFXOBJ_SFXOBJ_ENUMS_HPP
