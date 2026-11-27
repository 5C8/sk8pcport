// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Framing techniques of the game camera: how a shot's framing parameters turn into the camera rotation.

#include "framingtechnique.h"

#include "shotinstance.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace Camera {

/**
  \brief Rotates the camera so the reference point sits where the shot's framing angles put it.
  \param dT              Frame time (unused).
  \param shot            The shot whose FramingX/FramingY angles offset the view.
  \param referencePoint  The point the camera frames.
  \param cameraPos       The camera position.
  \param roll            Roll (dutch angle) of the final rotation.
  \param aspectRatio     Screen aspect ratio (unused).
  \param mirroring       1 or -1: mirrors the horizontal framing angle.
  \return                The camera rotation.
*/
// 0x82995170
rw::math::vpu::Quaternion RelativeFramingTechnique::Apply(const float dT, const ShotInstance &shot, const rw::math::vpu::Vector3 &referencePoint, const rw::math::vpu::Vector3 &cameraPos, float roll, float aspectRatio, float mirroring) const
{
    // The framing angles as a rotation relative to looking straight at the reference point.
    const float framingX = shot.GetAngleParameterValue(FramingX);
    rw::math::vpu::Vector3 eulerRot = rw::math::vpu::Vector3(-shot.GetAngleParameterValue(FramingY), framingX * mirroring, 0.0f);
    rw::math::vpu::Matrix33 rotMtx = rw::math::vpu::Matrix33FromEulerXYZ(eulerRot);

    rw::math::vpu::Vector3 lookAt = referencePoint - cameraPos;
    if (rw::math::vpu::IsZero(lookAt, rw::math::vpu::VecFloat(rw::math::fpu::EPSILON)))
    {
        lookAt = rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f);
    }
    else
    {
        lookAt = rw::math::vpu::Normalize(lookAt);
    }

    rw::math::vpu::Matrix33 lookAtMtx = Math::Matrix33FromLookAtRoll(lookAt, 0.0f);
    rw::math::vpu::Matrix33 finalMtx = rotMtx * lookAtMtx;
    return Math::QuaternionFromLookAtRoll(finalMtx.GetZ(), roll);
}

} // namespace Camera
} // namespace Sk8
