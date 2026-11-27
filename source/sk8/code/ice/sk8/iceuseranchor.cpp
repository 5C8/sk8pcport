// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICECameraAnchor: the game's ICE camera anchor (the local skater), and the game-to-ICE matrix conversion.

#include "iceuseranchor.h"

#include "ICE/runtime/common/icemath.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Scene {

/**
  \brief Converts a game matrix to ICE's axes: ICE x, y and z are the game's z, x and y, both for the rows (ICE's
         forward, left and up rows are the game's z, x and y axes) and for the elements of each row.
  \param iceMat  Receives the ICE matrix.
  \param rwMat   The game matrix.
*/
// 0x82A6AE68
void MakeICEFromSkate(ICE::Matrix4 &iceMat, rw::math::vpu::Matrix44 &rwMat)
{
    iceMat.v0.x = rwMat.zAxis.GetZ();
    iceMat.v0.y = rwMat.zAxis.GetX();
    iceMat.v0.z = rwMat.zAxis.GetY();
    iceMat.v0.w = rwMat.zAxis.GetW();
    iceMat.v1.x = rwMat.xAxis.GetZ();
    iceMat.v1.y = rwMat.xAxis.GetX();
    iceMat.v1.z = rwMat.xAxis.GetY();
    iceMat.v1.w = rwMat.xAxis.GetW();
    iceMat.v2.x = rwMat.yAxis.GetZ();
    iceMat.v2.y = rwMat.yAxis.GetX();
    iceMat.v2.z = rwMat.yAxis.GetY();
    iceMat.v2.w = rwMat.yAxis.GetW();
    iceMat.v3.x = rwMat.wAxis.GetZ();
    iceMat.v3.y = rwMat.wAxis.GetX();
    iceMat.v3.z = rwMat.wAxis.GetY();
    iceMat.v3.w = rwMat.wAxis.GetW();
}

} // namespace Scene
} // namespace Sk8

/**
  \brief Creates the anchor.
*/
// 0x82A6B010
User_ICECameraAnchor::User_ICECameraAnchor()
{
}

/**
  \brief Creates the anchor; the game camera anchor is not used.
  \param a  The game camera anchor.
*/
// 0x82A6B028
User_ICECameraAnchor::User_ICECameraAnchor(CameraAnchor *a)
{
}

/**
  \brief Destroys the anchor.
*/
// 0x82A6B040
User_ICECameraAnchor::~User_ICECameraAnchor()
{
}

/**
  \brief Position of the anchor in ICE axes: the local skater's root position, or its hips while it wipes out (the
         origin without a local player).
  \return  The position (a function-local static, overwritten by each call).
*/
// 0x82A770C0
const ICE::Vector3 *User_ICECameraAnchor::GetPosition() const
{
    static ICE::Vector3 p(0.0f, 0.0f, 0.0f);

    rw::math::vpu::Vector3 trackingPos(0.0f, 0.0f, 0.0f);
    const Sk8::SkaterPresentation &skaterPresentation = Sk8::Presentation::Get()->GetSkaterPresentation();
    unsigned int playerIndex = skaterPresentation.GetLocalPlayerIndex();
    if (playerIndex != (unsigned int)-1)
    {
        if (!skaterPresentation.IsWipingOut(playerIndex))
            trackingPos = rw::math::vpu::Vector3(skaterPresentation.GetSkaterRoot(playerIndex).GetW().mV);
        else
            trackingPos = skaterPresentation.GetHipsPos(playerIndex);
    }

    // Taken as an ICE vector in the game's axes first, then reordered to ICE's (x, y, z = game z, x, y).
    const ICE::Vector3 skatePos(trackingPos.GetX(), trackingPos.GetY(), trackingPos.GetZ());
    p.x = skatePos.z;
    p.y = skatePos.x;
    p.z = skatePos.y;
    return &p;
}

/**
  \brief Orientation of the anchor in ICE axes: the local skater's root matrix, or its hips matrix while it wipes
         out (the identity without a local player), with the translation row cleared.
  \return  The orientation (a function-local static, overwritten by each call).
*/
// 0x82A71AB8
const ICE::Matrix4 *User_ICECameraAnchor::GetOrientation() const
{
    static ICE::Matrix4 iceMat;

    const Sk8::SkaterPresentation &skaterPresentation = Sk8::Presentation::Get()->GetSkaterPresentation();
    rw::math::vpu::Matrix44 rwMat;
    rwMat.SetIdentity();
    unsigned int playerIndex = skaterPresentation.GetLocalPlayerIndex();
    if (playerIndex != (unsigned int)-1)
    {
        if (!skaterPresentation.IsWipingOut(playerIndex))
            rwMat = skaterPresentation.GetSkaterRoot(playerIndex);
        else
            rwMat = skaterPresentation.GetHipsMatrix(playerIndex);
    }

    Sk8::Scene::MakeICEFromSkate(iceMat, rwMat);
    iceMat.v3.x = 0.0f;
    iceMat.v3.y = 0.0f;
    iceMat.v3.z = 0.0f;
    iceMat.v3.w = 1.0f;
    return &iceMat;
}

/**
  \brief Acceleration of the anchor: not tracked.
  \return  A zero vector (function-local static).
*/
// 0x82A6B058
const ICE::Vector3 *User_ICECameraAnchor::GetAcceleration() const
{
    static ICE::Vector3 p(0.0f, 0.0f, 0.0f);
    return &p;
}

/**
  \brief Velocity of the anchor: not tracked.
  \return  A zero vector (function-local static).
*/
// 0x82A6B0A8
const ICE::Vector3 *User_ICECameraAnchor::GetVelocity() const
{
    static ICE::Vector3 p(0.0f, 0.0f, 0.0f);
    return &p;
}
