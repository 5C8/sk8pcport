// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAX sound enums header of the game's audio code.
///
/// Recreated (files1): the PDB names it in the file lists of 37 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_AUDIO_EAXSOUNDENUMS_HPP
#define SK8_AUDIO_EAXSOUNDENUMS_HPP

#if defined _MSC_VER
    #pragma once
#endif

/// game types.
enum e3DPlayerMix : int
{
    EAXS3D_SINGLE_PLAYER_MIX = 0,
    EAXS3D_TWO_PLAYER_MIX = 1,
};

enum eMAINMAPSTATES
{
    eMM_MAIN = 0,
    eMM_PLAYER = 1,
    eMM_ENVIRONMENT = 2,
    eMM_COLLISION = 3,
    eMM_TRAFFICCAR = 4,
    eMM_PEDESTRIAN = 5,
    eMM_EMITTER = 6,
    eMM_CROWD = 7,
    eMM_MAX_MAIN_MIXSTATES = 8,
};

#endif // SK8_AUDIO_EAXSOUNDENUMS_HPP
