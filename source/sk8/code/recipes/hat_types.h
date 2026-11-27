// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Hat types header of the game's recipes code.
///
/// Schema::eHatType, the hat a character recipe wears.
///
/// Recreated (files1): the PDB names it in the file lists of 47 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it. game310 moved its type here from
/// the generator's recipes_lib.h (the physics modules list this header for it).

#ifndef SK8_RECIPES_HAT_TYPES_H
#define SK8_RECIPES_HAT_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Schema {

/// Hat types of a character recipe.
enum eHatType
{
    eHatType_None = 0,
    eHatType_Helmet = 1,
    eHatType_Beenie = 2,
    eHatType_Crochet = 3,
    eHatType_FrontBrimOnly = 4,
    eHatType_FullBrim = 5,
    eHatType_MAX = 6,
};

} // namespace Schema

#endif // SK8_RECIPES_HAT_TYPES_H
