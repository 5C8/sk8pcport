// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drive dynamics: the spring, damping and strength coefficients of a drive's linear and
/// angular parts. The #line directives give the asserts the line numbers the binary passes.

#ifndef RW_PHYSICS_DRIVEDYNAMICS_H
#define RW_PHYSICS_DRIVEDYNAMICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/physics/contactgenerator.h"    // DriveType

/// Alignment of drive dynamics.
#define RWPDRIVEDYNAMICSALIGNMENT 16

namespace rw {
namespace physics {

/// The dynamics of a drive: one set of coefficients for its linear and one for its angular motion.
/// Aligned (the binary copies it with 64-bit loads and stores, DrivenPair::Initialize).
class __declspec(align(RWPDRIVEDYNAMICSALIGNMENT)) DriveDynamics
{
public:
    /// The coefficients of one drive axis set. A soft drive is a damped spring (m_spring is the
    /// spring coefficient); a hard drive moves at most m_spring per step (the maximum
    /// displacement). m_strength limits the force or torque the drive applies.
    class Params
    {
        float m_spring;
        float m_damping;
        float m_strength;
        DriveType m_type;

    public:
        // 0x82D70380
        Params()
        : m_spring(0.0f),
          m_damping(0.0f),
          m_strength(0.0f),
          m_type(NO_DRIVE)
        {
        }

        // 0x82D70370
        ~Params()
        {
        }

        // 0x8342CF68
        void EndianSwap()
        {
        }

        /**
          \brief Gets the spring coefficient of a soft drive.
          \return The spring coefficient.
        */
        // 0x834304C8
        const float &GetSpring() const
        {
#line 466
            rwASSERTM(m_type == SOFT_DRIVE, ("The spring coefficient is only defined for soft drives"));
            return m_spring;
        }

        /**
          \brief Gets the maximum displacement per step of a hard drive (kept in the spring slot).
          \return The maximum displacement.
        */
        // 0x83430560
        const float &GetMaxDisplacement() const
        {
#line 492
            rwASSERTM(m_type == HARD_DRIVE, ("The displacement control is only defined for hard drives"));
            return m_spring;
        }

        // 0x834305F8
        const float &GetDamping() const
        {
            return m_damping;
        }

        // 0x83430600
        const float &GetMaxStrength() const
        {
            return m_strength;
        }

        // 0x83430608
        DriveType GetDriveType() const
        {
            return m_type;
        }

        void SetInactive();

        /**
          \brief Makes this a hard drive.
          \param displacement  Maximum displacement per step.
          \param damping       Damping coefficient.
          \param strength      Maximum force or torque.
        */
        // 0x82D703C0
        void SetHard(const float displacement, const float damping, const float strength)
        {
            m_spring = displacement;
            m_damping = damping;
            m_strength = strength;
            m_type = HARD_DRIVE;
        }

        /**
          \brief Makes this a soft (damped spring) drive.
          \param spring    Spring coefficient.
          \param damping   Damping coefficient.
          \param strength  Maximum force or torque.
        */
        // 0x82D703E0
        void SetSoft(const float spring, const float damping, const float strength)
        {
            m_spring = spring;
            m_damping = damping;
            m_strength = strength;
            m_type = SOFT_DRIVE;
        }

        void SetSpring(const float);

        void SetMaxDisplacement(const float);

        void SetDamping(const float);

        void SetMaxStrength(const float);
    };

private:
    DriveDynamics::Params m_linear;
    DriveDynamics::Params m_angular;

public:
    // 0x82D746F0
    DriveDynamics()
    {
    }

    // 0x82D70378
    ~DriveDynamics()
    {
    }

    /**
      \brief Gets the resource requirements of drive dynamics.
    */
    // 0x8342EEC0
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(DriveDynamics), RWPDRIVEDYNAMICSALIGNMENT);
    }

    // 0x8342CF70
    void EndianSwap()
    {
    }

    // 0x82D703A8
    DriveDynamics::Params &LinearParams()
    {
        return m_linear;
    }

    // 0x82D703B0
    DriveDynamics::Params &AngularParams()
    {
        return m_angular;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_DRIVEDYNAMICS_H
