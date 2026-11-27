// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ILocationSpawner: where the skater spawns (implemented by cLocationManager).

#ifndef INTERFACES_ILOCATIONSPAWNER_H
#define INTERFACES_ILOCATIONSPAWNER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44affine.h"

namespace Sk8 {

/// Interface of the skater's spawn points: the spawn transforms and whether spawning can go ahead.
class ILocationSpawner
{
public:
    // 0x829B2A00
    virtual ~ILocationSpawner()
    {
    }

    virtual rw::math::vpu::Matrix44Affine GetSpawnLocation(int) const = 0;

    virtual bool IsSpawnerReady() = 0;
};

// 0x829B3678: ILocationSpawner() (compiler-generated)

} // namespace Sk8

#endif // INTERFACES_ILOCATIONSPAWNER_H
