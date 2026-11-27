// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::CensusUtils: picks the entity a census category group spawns.
#include "censusutils.h"

#include "generated/attribsys/classes/livingworld_categorygroups.h"
#include "generated/attribsys/classes/livingworld_entitycategories.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace CensusUtils {

/**
  \brief Picks the living world entity a category group spawns: a category of the group, weighted by the categories'
         spawn probabilities (the "ped_class_business" group when the group is empty), then a random member of it.
  \param categoryGroups  The category group.
  \return                The livingworld_entities key ("business_male01" when the category is empty).
*/
// 0x82B0A940
unsigned __int64 ResolveCategoryGroupToEntity(const Attrib::Gen::livingworld_categorygroups &categoryGroups)
{
    Attrib::Gen::livingworld_categorygroups groups(categoryGroups);
    if (groups.Num_Members() == 0)
        groups = Attrib::Gen::livingworld_categorygroups(Attrib::StringToKey("ped_class_business"), 0);

    eastl::fixed_vector<rw::math::vpu::VecFloat, 16, false> groupProbabilities;
    for (unsigned int i = 0; i < groups.Num_Members(); ++i)
        groupProbabilities.push_back(rw::math::vpu::VecFloat(groups.Members(i).SpawnProbability));

    int categoryIndex = Math::DiscreteRandom(groupProbabilities);
    if (categoryIndex < 0)
        categoryIndex = 0;

    Attrib::Gen::livingworld_entitycategories categoryGroup(groups.Members(categoryIndex).Category, 0);
    if (categoryGroup.Num_Members() == 0)
        return Attrib::StringToKey("business_male01");

    const int rand = (int)TheSimulation::Get().GetRandom(0.0f, 100.0f);
    return categoryGroup.Members(rand % categoryGroup.Num_Members()).GetCollectionKey();
}

} // namespace CensusUtils
} // namespace LivingWorld
} // namespace Sk8
