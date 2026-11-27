// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drive frames: the frames (orientation and position) of a drive in the body spaces of the
/// two parts it connects. Also the vector permute constants the physics VMX code shares.

#ifndef RW_PHYSICS_DRIVEFRAMES_H
#define RW_PHYSICS_DRIVEFRAMES_H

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

/// The permute controls (vperm) that rotate the x, y and z elements of a vector left, (z, x, y, w),
/// and right, (y, z, x, w), as the cross products of the physics VMX code use them, are defined in
/// xenonconstants.h with every other rwp_ constant (fin6: one list, in the binary's .rdata order).
#include "rw/physics/xenonconstants.h"     // rwp_Swizzle_Z0X0Y0W0
                                            // rwp_Swizzle_Y0Z0X0W0

/// Alignment of drive frames (they hold vectors).
#define RWPDRIVEFRAMESALIGNMENT 16

namespace rw {
namespace physics {

/// The frames of a drive in the body spaces of its parts: orientation and position of the frame
/// in the child part (A) and in the parent part (B).
class DriveFrames
{
    rw::math::vpu::Quaternion m_qA;
    rw::math::vpu::Vector3 m_posA;
    rw::math::vpu::Quaternion m_qB;
    rw::math::vpu::Vector3 m_posB;

public:
    // 0x82D70078
    DriveFrames()
    {
    }

    // 0x82D70080
    ~DriveFrames()
    {
    }

    /**
      \brief Gets the resource requirements of drive frames.
    */
    // 0x8342EE88
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(DriveFrames), RWPDRIVEFRAMESALIGNMENT);
    }

    // 0x8342CF60
    void EndianSwap()
    {
    }

    // 0x82D07000
    rw::math::vpu::Vector3 GetChildPosition() const
    {
        return m_posA;
    }

    // 0x82D07018
    rw::math::vpu::Vector3 GetParentPosition() const
    {
        return m_posB;
    }

    // 0x82D07030
    rw::math::vpu::Quaternion GetChildOrientation() const
    {
        return m_qA;
    }

    // 0x82D07040
    rw::math::vpu::Quaternion GetParentOrientation() const
    {
        return m_qB;
    }

    // 0x82D70088
    void SetChildPosition(const rw::math::vpu::Vector3 &p)
    {
        m_posA = p;
    }

    // 0x82D700A0
    void SetParentPosition(const rw::math::vpu::Vector3 &p)
    {
        m_posB = p;
    }

    void SetChildOrientation(const rw::math::vpu::Quaternion &);

    /**
      \brief Sets the orientation of the frame in the child part from a rotation matrix.
      \param m  The rotation.
    */
    // 0x82D700B8
    void SetChildOrientation(const rw::math::vpu::Matrix33 &m)
    {
        // The rotation goes through an affine matrix with no translation.
        m_qA = rw::math::vpu::QuaternionFromMatrix44Affine(
            rw::math::vpu::Matrix44Affine(m.XAxis(), m.YAxis(), m.ZAxis(), rw::math::vpu::GetVector3_Zero()),
            rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    }

    void SetParentOrientation(const rw::math::vpu::Quaternion &);

    /**
      \brief Sets the orientation of the frame in the parent part from a rotation matrix.
      \param m  The rotation.
    */
    // 0x82D70178
    void SetParentOrientation(const rw::math::vpu::Matrix33 &m)
    {
        // The rotation goes through an affine matrix with no translation.
        m_qB = rw::math::vpu::QuaternionFromMatrix44Affine(
            rw::math::vpu::Matrix44Affine(m.XAxis(), m.YAxis(), m.ZAxis(), rw::math::vpu::GetVector3_Zero()),
            rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    }

    void SetChildFrame(const rw::math::vpu::QuatPos &);

    /**
      \brief Sets the frame in the child part from an affine matrix.
      \param m  The frame (rotation and position).
    */
    // 0x82D70240
    void SetChildFrame(const rw::math::vpu::Matrix44Affine &m)
    {
        m_qA = rw::math::vpu::QuaternionFromMatrix44Affine(m, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
        m_posA = m.WAxis();
    }

    void SetParentFrame(const rw::math::vpu::QuatPos &);

    /**
      \brief Sets the frame in the parent part from an affine matrix.
      \param m  The frame (rotation and position).
    */
    // 0x82D702D8
    void SetParentFrame(const rw::math::vpu::Matrix44Affine &m)
    {
        m_qB = rw::math::vpu::QuaternionFromMatrix44Affine(m, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
        m_posB = m.WAxis();
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_DRIVEFRAMES_H
