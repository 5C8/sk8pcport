// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The JointHelper class, a utility for configuring JointFrames from world-space positions and axes.
///
/// Parameter names follow the reference (rwphysics_parts 6.08.04 jointhelper.h). Of the inline
/// members the reference defines in this header, only ConvertTo3x3 is in the binary.

#ifndef RW_PHYSICS_JOINTHELPER_H
#define RW_PHYSICS_JOINTHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace physics {

class JointFrames;
class Part;
class PartDefinition;
class RigidBody;

/**
\brief Helper that configures joint frames in world space.

Struct-like: define one on the stack, call one of the SetReferenceFrame methods to store the parent
and child body-to-world transforms, then call the Setup methods, which map world-space positions and
orientations into parent and child body space and store them in the JointFrames.
*/
class JointHelper
{
public:
    rw::math::vpu::Matrix44Affine mParentBodyFrame;
    rw::math::vpu::Matrix44Affine mChildBodyFrame;

    unsigned int IsValid() const;

    void SetReferenceFrame(const PartDefinition &parentPartDef, const rw::math::vpu::Matrix44Affine &parentPartTM, const PartDefinition &childPartDef, const rw::math::vpu::Matrix44Affine &childPartTM);

    void SetReferenceFrame(const Part &parentPart, const Part &childPart);

    void SetReferenceFrame(const RigidBody &parentBody, const RigidBody &childBody);

    void SetReferenceFrame(const rw::math::vpu::Matrix44Affine &parentBodyFrame, const rw::math::vpu::Matrix44Affine &childBodyFrame);

    void SetupPosition(JointFrames *frameToBeSet, const rw::math::vpu::Vector3 &jointPos) const;

    void SetupAngularConstraintFrame(JointFrames *frameToBeSet, const rw::math::vpu::Vector3 &twistAxis, const rw::math::vpu::Vector3 &swingAxis) const;

    void SetupLinearConstraintFrame(JointFrames *frameToBeSet, const rw::math::vpu::Vector3 &xAxis, const rw::math::vpu::Vector3 &yAxis) const;

    void SetupLinearConstraintFrame(JointFrames *frameToBeSet, const rw::math::vpu::Matrix33 &linearFrame) const;

    static rw::math::vpu::Matrix44Affine BodyTMFromPartDef(const PartDefinition &partDef, const rw::math::vpu::Matrix44Affine &partTM);

    static unsigned int IsOrthonormal(const rw::math::vpu::Matrix33 &m, float tolerance = 0.001f);

    /**
    \brief Converts a 4x3 matrix to 3x3 (drops the position).
    \param m  A matrix.
    \return   The 3x3 rotation part of m.
    */
    // 0x8343B968
    static rw::math::vpu::Matrix33 ConvertTo3x3(const rw::math::vpu::Matrix44Affine &m)
    {
        return rw::math::vpu::Matrix33(m.XAxis(), m.YAxis(), m.ZAxis());
    }

    static rw::math::vpu::Matrix44Affine ConvertTo4x3(const rw::math::vpu::Matrix33 &m, const rw::math::vpu::Vector3 &pos);

    static rw::math::vpu::Matrix44Affine Inverse(const rw::math::vpu::Matrix44Affine &m);

    static rw::math::vpu::Matrix33 CreateOrthonormal(const rw::math::vpu::Vector3 &right, const rw::math::vpu::Vector3 &up);

    static rw::math::vpu::Vector3 Perpendicular(const rw::math::vpu::Vector3 &a);
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_JOINTHELPER_H
