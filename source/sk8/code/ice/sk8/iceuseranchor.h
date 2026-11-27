// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICECameraAnchor: the ICE camera anchor of the game (the local skater).

#ifndef ICE_SK8_ICEUSERANCHOR_H
#define ICE_SK8_ICEUSERANCHOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iiceanchor.h"
#include "ice/sk8/channels/iceuserchanneltonemap.h"

class CameraAnchor;

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

namespace rw {
namespace math {
namespace vpu {

class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

/// The game's implementation of the ICE camera anchor: the anchor is the local skater (GetPosition gives the position of
/// its root, or of the ragdoll while it wipes out, converted to the ICE axes).
class User_ICECameraAnchor : public ICECameraAnchor
{
public:
    User_ICECameraAnchor(CameraAnchor *a);

    User_ICECameraAnchor();

    virtual ~User_ICECameraAnchor();

    virtual const ICE::Matrix4 *GetOrientation() const;

    virtual const ICE::Vector3 *GetPosition() const;

    virtual const ICE::Vector3 *GetVelocity() const;

    virtual const ICE::Vector3 *GetAcceleration() const;
};

namespace Sk8 {
namespace Scene {

// Converts a game matrix to ICE's axes (ICE x, y, z are the game's z, x, y).
void MakeICEFromSkate(ICE::Matrix4 &iceMat, rw::math::vpu::Matrix44 &rwMat);

} // namespace Scene
} // namespace Sk8

#endif // ICE_SK8_ICEUSERANCHOR_H
