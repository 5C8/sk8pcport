// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim support header of the game's anim\shared code.
///
/// Recreated (files1): the PDB names it in the file lists of 53 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are otherwise unknown (the PDB keeps no type source lines). Skate 2's andaleformat\support.h
/// (its successor, listed by every module that lists the other andaleformat headers) is the base header of
/// the format headers, so the shared name typedef lives here.

#ifndef SK8_SHARED_ANIMSUPPORT_H
#define SK8_SHARED_ANIMSUPPORT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"
#include "scaffold/util/FastString.h"

namespace Anim {

/// The name type of animation parts and assets (the binary's asserts spell Anim::Name( "LeftHand" )).
typedef Util::FastString<36> Name;

} // namespace Anim

#endif // SK8_SHARED_ANIMSUPPORT_H
