// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world population criteria: how many entities of each type and recipe the census wants.

#ifndef LIVINGWORLD_POPULATIONCRITERIA_H
#define LIVINGWORLD_POPULATIONCRITERIA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "datatypes.h"
#include "EASTL/list.h"
#include "EASTL/map.h"

namespace Sk8 {
namespace LivingWorld {

/// One population target: the minimum number of entities of a type and recipe key, with the open and most recent
/// counts the census keeps for it.
struct tCriteriaTarget
{
    eBaseEntityType entityType;
    unsigned __int64 entityKey;
    unsigned int minEntities;
    unsigned int openCount;
    unsigned int mostRecentCount;

    tCriteriaTarget(eBaseEntityType, unsigned __int64, unsigned int);

    tCriteriaTarget();

    // 0x82AC8838
    ~tCriteriaTarget()
    {
    }

    // PDB: user-declared (attr 3), no code in the binary.
    tCriteriaTarget &operator=(const tCriteriaTarget &);

    bool operator<(const tCriteriaTarget &) const;
};

/// The census's population criteria: the targets in a list, indexed by recipe key.
struct tPopulationCriteria
{
    eastl::map<unsigned __int64,tCriteriaTarget *,eastl::less<unsigned __int64>,eastl::allocator> criteriaStore;
    eastl::list<tCriteriaTarget,eastl::allocator> criteriaList;

    void ResetSpawnCriteria();

    // 0x82B010E0
    tPopulationCriteria()
    {
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_POPULATIONCRITERIA_H
