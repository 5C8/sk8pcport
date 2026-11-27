// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sfxctl enums header of the game's audio\sfxctl code.
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (audioobjs_lib.obj), but no function or
/// line record of the binary comes from it, so no code from it survives. Its declarations and includes are
/// unknown (the PDB keeps no type source lines).

#ifndef SK8_SFXCTL_SFXCTL_ENUMS_HPP
#define SK8_SFXCTL_SFXCTL_ENUMS_HPP

#if defined _MSC_VER
    #pragma once
#endif

/// game types.
enum eSFXCTL_COLLISION_TYPES
{
    SFXCTL_3DCOLPOS = 0,
};

enum eSFXCTL_CROWD_TYPES
{
    SFXCTL_3DCROWDPOS = 0,
};

enum eSFXCTL_EMITTER_TYPES
{
    SFXCTL_3DEMITTERPOS = 0,
};

enum eSFXCTL_MUSICPOS_TYPES
{
    SFXCTL_MUSICPOS = 0,
};

enum eSFXCTL_PEDESTRIAN_TYPES
{
    SFXCTL_PEDESTRIANPHYSICS = 0,
    SFXCTL_3DPEDESTRIANPOS = 1,
};

enum eSFXCTL_SKATER_TYPES
{
    SFXCTL_PHYSICS = 0,
    SFXCTL_3DSKATERPOS = 1,
    SFXCTL_3DBOARDPOS = 2,
    MAX_SFXCTL = 3,
};

enum eSFXCTL_TRAFFICCAR_TYPES
{
    SFXCTL_TRAFFICCARPHYSICS = 0,
    SFXCTL_3DTRAFFICCARPOS = 1,
    SFXCTL_3DTRAFFICENGPOS = 2,
    SFXCTL_3DTRAFFICEXHPOS = 3,
};

#endif // SK8_SFXCTL_SFXCTL_ENUMS_HPP
