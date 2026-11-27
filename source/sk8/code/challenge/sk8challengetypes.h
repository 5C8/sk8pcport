// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8 challenge types header of the game's challenge code.
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (script_lib.obj), but no function or
/// line record of the binary comes from it, so no code from it survives. Its declarations and includes are
/// unknown (the PDB keeps no type source lines).

#ifndef SK8_CHALLENGE_SK8CHALLENGETYPES_H
#define SK8_CHALLENGE_SK8CHALLENGETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

/// game types.
struct tChallengePair
{
    const char *heChallengeName;
    const char *ahChallengeName;
    const char *cellCallName;
};

#endif // SK8_CHALLENGE_SK8CHALLENGETYPES_H
