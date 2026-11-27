// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICEWorldManager: the game's ICE world manager.

#ifndef ICE_SK8_ICEUSERWORLDMANAGER_H
#define ICE_SK8_ICEUSERWORLDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iiceworldmanager.h"
#include "ice/sk8/iceusertimer.h"
namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

/// The game's implementation of the ICE world manager: no collision or ground queries; ResetEffects makes the next
/// ICE camera matrix a hard cut.
class User_ICEWorldManager : public ICEWorldManager
{
public:
    User_ICEWorldManager()
    {
    }

    virtual ~User_ICEWorldManager()
    {
    }

    virtual void Reset();

    virtual void ResetEffects();

    virtual bool SegmentCollideWithWorld(const ICE::Vector3 *v_eye, const ICE::Vector3 *v_look);

    virtual bool ResolveAgainstStaticObjects(ICE::Matrix4 *mWorldToCamera, const ICE::Vector3 *anchorPosition);

    virtual bool ResolveAgainstDynamicObjects(ICE::Matrix4 *mWorldToCamera, const ICE::Vector3 *anchorPosition, const ICE::Vector3 *anchorVelocity);

    virtual float GetGroundElevation(float scene_elevation, const ICE::Vector3 *position);
};

#endif // ICE_SK8_ICEUSERWORLDMANAGER_H
