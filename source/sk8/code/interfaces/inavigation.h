// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::INavigation: the navigation of a living world pedestrian.

#ifndef INTERFACES_INAVIGATION_H
#define INTERFACES_INAVIGATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/datatypes.h"

namespace Pathogen {

struct NavTileHandle;

} // namespace Pathogen

namespace Sk8 {
namespace LivingWorld {

class ITargetIterator;

/// A pedestrian's navigation (Navigation): steers towards a target over the nav mesh or by physics; the
/// pedestrian switches between the navigation types.
struct INavigation
{
    /// How a navigation finds its path.
    enum eNavigationType
    {
        eNavigationType_None = 0,
        eNavigationType_Mesh = 1,
        eNavigationType_Physics = 2,
    };

    // 0x82B73348
    INavigation()
    {
    }

    // 0x82B73360
    virtual ~INavigation()
    {
    }

    virtual void TargetExplicit(const rw::math::vpu::Vector3 &, eNavTargetMode) = 0;

    virtual float GetSeekSpeed() const = 0;

    virtual rw::math::vpu::Vector3 GetSeekDirection() const = 0;

    virtual bool Seek(bool) = 0;

    virtual void Update(float) = 0;

    virtual bool HasValidPath() = 0;

    virtual bool HasDebugTuningVelocityOverride() const = 0;

    virtual void SetDebugTuningVelocityOverride(float) = 0;

    virtual void ClearDebugTuningVelocityOverride() = 0;

    virtual float GetDebugTuningVelocityOverride() const = 0;

    virtual eNavTargetMode GetTargetMode() const = 0;

    // 0x82B20A00
    virtual void ResetPath()
    {
    }

    // 0x82B73378
    virtual INavigation::eNavigationType GetNavigationType() const
    {
        return eNavigationType_None;
    }

    // 0x82B20A08
    virtual void ReleaseNavMeshTile(Pathogen::NavTileHandle *pHandle)
    {
    }

    // 0x82B20A10
    virtual void ResolvePath()
    {
    }

    // 0x82B20A18
    virtual void DebugDraw()
    {
    }

    // 0x82B73388
    virtual void SetCurrentTargetIterator(ITargetIterator &iterator)
    {
    }

    // 0x82B73390
    virtual ITargetIterator *GetCurrentTargetIterator()
    {
        return NULL;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // INTERFACES_INAVIGATION_H
