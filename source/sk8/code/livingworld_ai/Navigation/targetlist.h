// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::NavTargetList: a fixed set of navigation targets generated around a point.

#ifndef LIVINGWORLD_AI_NAVIGATION_TARGETLIST_H
#define LIVINGWORLD_AI_NAVIGATION_TARGETLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/rain/pedrainnode.h"
#include "livingworld/datatypes.h"
#include "livingworld_ai/pathogen/navrigvalidator.h"
#include "physics/collision/customcollision.h"
#include "rw/math/vpu/vector3.h"
#include "state/StateCommon.h"
#include "state/statecomparisoncondition.h"
#include "state/statecondition.h"
#include "state/statetransitionhook.h"

namespace Sk8 {
namespace LivingWorld {

/// Up to 16 navigation targets generated around a root position (between two directions, or rotated
/// about an axis), which pedestrians request and free again (an intersection corner keeps one per side).
class NavTargetList
{
public:
    enum
    {
        emaxTargets = 16,
    };

private:
    tNavTarget mTargets[16];
    unsigned int mNumTargets;
    bool mbHasGeneratedTargets;

public:
    NavTargetList();

    virtual ~NavTargetList();

    void GenerateTargets(const rw::math::vpu::Vector3 &rootPosition, const rw::math::vpu::Vector3 &fromVector, const rw::math::vpu::Vector3 &toVector);

    void GenerateTargets(const rw::math::vpu::Vector3 &rootPosition, const rw::math::vpu::Vector3 &axis, rw::math::vpu::VecFloat xzRotAngle);

    tNavTarget *RequestTarget();

    void FreeTarget(tNavTarget &target);

    // 0x82B5A870
    tNavTarget &GetTarget(unsigned int id)
    {
        return mTargets[id];
    }

    // 0x82B5A858
    const tNavTarget &GetTarget(unsigned int id) const
    {
        return mTargets[id];
    }

    // 0x82B5A888
    unsigned int GetNumTargets() const
    {
        return mNumTargets;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_TARGETLIST_H
