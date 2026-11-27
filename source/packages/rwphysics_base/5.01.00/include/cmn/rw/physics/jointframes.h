// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The joint frames: the frames (orientation and position) of a joint in the body spaces of the two
/// parts it connects, and the frame of its linear limits in the parent part.

#ifndef RW_PHYSICS_JOINTFRAMES_H
#define RW_PHYSICS_JOINTFRAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"

/// Alignment of joint frames (they hold vectors).
#define RWPJOINTFRAMESALIGNMENT 16

namespace rw {
namespace physics {

/// The frames of a joint: the angular frame (orientation) and position of the joint in the child
/// part (A) and in the parent part (B), and the parent-space frame of the linear limits (L).
class JointFrames
{
    rw::math::vpu::Quaternion m_qA;
    rw::math::vpu::Vector3 m_posA;
    rw::math::vpu::Quaternion m_qB;
    rw::math::vpu::Vector3 m_posB;
    rw::math::vpu::Quaternion m_qL;

public:
    // 0x82D6FAF0
    JointFrames()
    {
    }

    // 0x82D6FAF8
    ~JointFrames()
    {
    }

    /**
      \brief Gets the resource requirements of joint frames.
    */
    // 0x8342EE18
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(JointFrames), RWPJOINTFRAMESALIGNMENT);
    }

    // 0x8342CF58
    void EndianSwap()
    {
    }

    // 0x82D06F60
    rw::math::vpu::Vector3 GetChildPosition() const
    {
        return m_posA;
    }

    // 0x82D06F78
    rw::math::vpu::Vector3 GetParentPosition() const
    {
        return m_posB;
    }

    // 0x82D06F90
    rw::math::vpu::Quaternion GetChildAngularFrame() const
    {
        return m_qA;
    }

    // 0x82D06FA0
    rw::math::vpu::Quaternion GetParentAngularFrame() const
    {
        return m_qB;
    }

    // 0x82D06FB8
    rw::math::vpu::Quaternion GetParentLinearFrame() const
    {
        return m_qL;
    }

    // 0x82D6FB00
    void SetChildPosition(const rw::math::vpu::Vector3 &p)
    {
        m_posA = p;
    }

    // 0x82D6FB18
    void SetParentPosition(const rw::math::vpu::Vector3 &p)
    {
        m_posB = p;
    }

    // 0x82D8D6D8
    void SetChildAngularFrame(const rw::math::vpu::Quaternion &q)
    {
        m_qA = q;
    }

    /**
      \brief Sets the angular frame of the joint in the child part from a rotation matrix.
      \param m  The rotation.
    */
    // 0x82D6FB30
    void SetChildAngularFrame(const rw::math::vpu::Matrix33 &m)
    {
        // The rotation goes through an affine matrix with no translation.
        m_qA = rw::math::vpu::QuaternionFromMatrix44Affine(
            rw::math::vpu::Matrix44Affine(m.XAxis(), m.YAxis(), m.ZAxis(), rw::math::vpu::GetVector3_Zero()),
            rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    }

    // 0x82D8D6E8
    void SetParentAngularFrame(const rw::math::vpu::Quaternion &q)
    {
        m_qB = q;
    }

    /**
      \brief Sets the angular frame of the joint in the parent part from a rotation matrix.
      \param m  The rotation.
    */
    // 0x82D6FBF0
    void SetParentAngularFrame(const rw::math::vpu::Matrix33 &m)
    {
        // The rotation goes through an affine matrix with no translation.
        m_qB = rw::math::vpu::QuaternionFromMatrix44Affine(
            rw::math::vpu::Matrix44Affine(m.XAxis(), m.YAxis(), m.ZAxis(), rw::math::vpu::GetVector3_Zero()),
            rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    }

    void SetParentLinearFrame(const rw::math::vpu::Quaternion &);

    /**
      \brief Sets the parent-space frame of the linear limits from a rotation matrix.
      \param m  The rotation.
    */
    // 0x82D6FCB8
    void SetParentLinearFrame(const rw::math::vpu::Matrix33 &m)
    {
        // The rotation goes through an affine matrix with no translation.
        m_qL = rw::math::vpu::QuaternionFromMatrix44Affine(
            rw::math::vpu::Matrix44Affine(m.XAxis(), m.YAxis(), m.ZAxis(), rw::math::vpu::GetVector3_Zero()),
            rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_JOINTFRAMES_H
