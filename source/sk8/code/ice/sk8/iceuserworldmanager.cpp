// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICEWorldManager: the game's ICE world manager (no collision; camera cuts reset the camera's motion).

#include "iceuserworldmanager.h"

#include "ICE/runtime/common/icemath.h"
#include "presentation/presentation.h"

/**
  \brief Resets the world: nothing to do.
*/
// 0x82A6B0F8
void User_ICEWorldManager::Reset()
{
}

/**
  \brief Resets the effects at a camera cut: the next ICE camera matrix is also the previous one (no motion blur
         across the cut).
*/
// 0x82A71CA8
void User_ICEWorldManager::ResetEffects()
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEHardCut();
}

/**
  \brief Whether a segment hits the world: not tested.
  \param v_eye   Segment start.
  \param v_look  Segment end.
  \return        false.
*/
// 0x82A6B100
bool User_ICEWorldManager::SegmentCollideWithWorld(const ICE::Vector3 *v_eye, const ICE::Vector3 *v_look)
{
    return false;
}

/**
  \brief Moves the camera out of static objects: not done.
  \param mWorldToCamera  Camera matrix.
  \param anchorPosition  Anchor position.
  \return                false.
*/
// 0x82A6B110
bool User_ICEWorldManager::ResolveAgainstStaticObjects(ICE::Matrix4 *mWorldToCamera, const ICE::Vector3 *anchorPosition)
{
    return false;
}

/**
  \brief Moves the camera out of moving objects: not done.
  \param mWorldToCamera  Camera matrix.
  \param anchorPosition  Anchor position.
  \param anchorVelocity  Anchor velocity.
  \return                false.
*/
// 0x82A6B120
bool User_ICEWorldManager::ResolveAgainstDynamicObjects(ICE::Matrix4 *mWorldToCamera, const ICE::Vector3 *anchorPosition, const ICE::Vector3 *anchorVelocity)
{
    return false;
}

/**
  \brief Ground height under a position: not known.
  \param scene_elevation  Scene elevation.
  \param position         The position.
  \return                 0.
*/
// 0x82A6B130
float User_ICEWorldManager::GetGroundElevation(float scene_elevation, const ICE::Vector3 *position)
{
    return 0.0;
}
