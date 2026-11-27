// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::CensusTargetCache: the census's cache of model LOD and simulation radii.
#include "censustargetcache.h"

#include "xcore/impl/memory.h"

namespace Sk8 {
namespace LivingWorld {

// 0x82B03920
CensusTargetCache::~CensusTargetCache()
#line 10
{
    ClearCache();
}

/**
  \brief The radii of a model, read from its attributes the first time it is asked for.
  \param modelKey  The model's livingworld_models collection.
  \return          Its cached radii.
*/
// 0x82B13330
const tAttribCache *CensusTargetCache::GetCensusTarget(unsigned __int64 modelKey)
#line 15
{
    tAttribCache *pCache = mCensusTargetMap[modelKey];
    if (pCache == NULL)
    {
        pCache = new (kMemCategory_LivingWorld, "tAttribCache", EA::Allocator::MEM_PERM) tAttribCache;
        pCache->modelAttribKey = modelKey;
        pCache->Refresh();
        mCensusTargetMap[modelKey] = pCache;
    }
    return pCache;
}

/// Deletes every cached model and empties the map.
// 0x82AFA3D8
void CensusTargetCache::ClearCache()
#line 32
{
    for (CensusTargetMap::iterator it = mCensusTargetMap.begin(); it != mCensusTargetMap.end(); ++it)
    {
        delete it->second;
    }
    mCensusTargetMap.clear();
}

} // namespace LivingWorld
} // namespace Sk8
