// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::CensusUtils: helpers of the living world census.

#ifndef LIVINGWORLD_CENSUSUTILS_H
#define LIVINGWORLD_CENSUSUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Attrib {
namespace Gen {

class livingworld_categorygroups;

} // namespace Gen
} // namespace Attrib

namespace Sk8 {
namespace LivingWorld {
namespace CensusUtils {

// Picks the living world entity a category group spawns: a weighted random entry of the group (the "ped_class_business"
// group when it has none), then a random entity of that entry ("business_male01" when it has none). Returns its key.
unsigned __int64 ResolveCategoryGroupToEntity(const Attrib::Gen::livingworld_categorygroups &categoryGroups);

} // namespace CensusUtils
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_CENSUSUTILS_H
