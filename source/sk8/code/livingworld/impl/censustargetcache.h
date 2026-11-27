// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::CensusTargetCache: the census's cache of model LOD and simulation radii.

#ifndef LIVINGWORLD_IMPL_CENSUSTARGETCACHE_H
#define LIVINGWORLD_IMPL_CENSUSTARGETCACHE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "EASTL/fixed_map.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "rw/math/vpu/scalar.h"

namespace Sk8 {
namespace LivingWorld {

/// The radii of one living world model (livingworld_models attributes) that the census tests every entity against:
/// the hi/lo LOD radii and the hi/lo simulation (line of sight) radii, kept as VecFloats.
struct tAttribCache
{
    rw::math::vpu::VecFloat hi_lodradius;
    rw::math::vpu::VecFloat lo_lodradius;
    rw::math::vpu::VecFloat hi_losim_radius;
    rw::math::vpu::VecFloat lo_losim_radius;
    unsigned __int64 modelAttribKey;

    /**
      \brief Reads the four radii again from the model's livingworld_models collection (modelAttribKey).
    */
    void Refresh()
    {
        Attrib::Gen::livingworld_models model(modelAttribKey, 0);
        // VecFloat::operator=(const float &): the value goes through a zeroed stack vector and is splatted.
        hi_lodradius = model.Hi_LOD_Radius();
        lo_lodradius = model.Lo_LOD_Radius();
        hi_losim_radius = model.Hi_LOS_Radius();
        lo_losim_radius = model.Lo_LOS_Radius();
    }
};

/// The census's map of tAttribCache by model attribute key (up to 256 models), filled on demand by GetCensusTarget and
/// refreshed or cleared as a whole.
class CensusTargetCache
{
    typedef eastl::fixed_map<unsigned __int64,tAttribCache *,256,0,eastl::less<unsigned __int64>,eastl::allocator> CensusTargetMap;
    eastl::fixed_map<unsigned __int64,tAttribCache *,256,0,eastl::less<unsigned __int64>,eastl::allocator> mCensusTargetMap;

public:
    CensusTargetCache()
    {
    }

    virtual ~CensusTargetCache();

    const tAttribCache *GetCensusTarget(unsigned __int64 modelAttribKey);

    void RefreshCache();

    void ClearCache();
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_IMPL_CENSUSTARGETCACHE_H
