// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Livingworld reflect types header of the game's livingworld code.
///
/// Recreated (files1): the PDB names it in the file lists of 42 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_LIVINGWORLD_LIVINGWORLDREFLECTTYPES_H
#define SK8_LIVINGWORLD_LIVINGWORLDREFLECTTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/livingworldmodelinfo.h"
#include "attribsys/runtime/attribsys.h"

namespace Sk8 {
namespace LivingWorld {

/// One entry of a living world census (attribute class livingworld_census: Vehicles, PedGroups,
/// Pedestrians): the group to spawn from and its minimum spawn count.
struct tLWCensusEntry
{
    Attrib::RefSpec Group;
    unsigned int SpawnMinCount;
};

/// One member of a living world category group (attribute class livingworld_categorygroups,
/// Members): a category and the probability of spawning from it.
struct tLWGroupEntry
{
    Attrib::RefSpec Category;
    float SpawnProbability;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // SK8_LIVINGWORLD_LIVINGWORLDREFLECTTYPES_H
