// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonState: the per-frame state of the physics skeleton (part transforms, velocities, masses, errors).

#ifndef PHYSICS_SKELETON_PHYSICSSKELETONSTATE_H
#define PHYSICS_SKELETON_PHYSICSSKELETONSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physicsskeletondata.h"
#include "generated/attribsys/classes/physics.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "xcore/impl/assert.h"

namespace rw {
namespace physics {

class Assembly;

} // namespace physics
} // namespace rw

namespace Sk8 {

class SyncLog;

namespace Physics {

/**
  \brief The state of the physics skeleton: the physics attributes, the last animation pose
         (AnimRecord), the simulated part transforms and velocities (PhysRecord), the animation's
         centre of mass and its offset to the deck, the part masses and the per-part translation
         errors between the animation and the simulation.
*/
class SkeletonState
{
public:
    enum
    {
        MAX_NUM_BONES = 24,
    };

    /// The simulated state of every part: transform, position, velocity and velocity change, and
    /// the centre of mass. The setters assert that no x, y or z element is a NaN.
    class PhysRecord
    {
        rw::math::vpu::Matrix44Affine mTransform[MAX_NUM_BONES];
        rw::math::vpu::Vector3 mPosition[MAX_NUM_BONES];
        rw::math::vpu::Vector3 mVelocity[MAX_NUM_BONES];
        rw::math::vpu::Vector3 mVelocityDelta[MAX_NUM_BONES];
        rw::math::vpu::Vector3 mCentreOfMass;

    public:
        PhysRecord();

        unsigned int GetSize() const;

        // 0x82D8E228
        rw::math::vpu::Matrix44Affine GetTransform(unsigned int index) const
        {
            return mTransform[index];
        }

        // 0x82D8E270
        rw::math::vpu::Vector3 GetPosition(unsigned int index) const
        {
            return mPosition[index];
        }

        // 0x82D8E290
        rw::math::vpu::Vector3 GetVelocity(unsigned int index) const
        {
            return mVelocity[index];
        }

        // 0x82D8E2B0
        rw::math::vpu::Vector3 GetVelocityDelta(unsigned int index) const
        {
            return mVelocityDelta[index];
        }

        // 0x82D8C188
        rw::math::vpu::Matrix44Affine *GetTransforms()
        {
            return mTransform;
        }

        rw::math::vpu::Vector3 *GetPositions();

        rw::math::vpu::Vector3 *GetVelocities();

        // 0x82D8E2D0
        rw::math::vpu::Vector3 GetCentreOfMass()
        {
            return mCentreOfMass;
        }

        // (#line: the setters sit on the lines of the original header; the asserts report them.)
        // 0x82D8E2E8
#line 97
        void SetTransform(unsigned int index, const rw::math::vpu::Matrix44Affine &mtx)
        {
            XCORE_ASSERT_MSG(!IsAnyNaN(mtx.GetX()), "SetTransform Part (%d) X Is Nan\n", index);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtx.GetY()), "SetTransform Part (%d) Y Is Nan\n", index);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtx.GetZ()), "SetTransform Part (%d) Z Is Nan\n", index);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtx.GetW()), "SetTransform Part (%d) W Is Nan\n", index);
            mTransform[index] = mtx;
        }
        // 0x82D8E498
        void SetPosition(unsigned int index, const rw::math::vpu::Vector3 &pos)
        {
            XCORE_ASSERT_MSG(!IsAnyNaN(pos), "SetPosition Part (%d) Is Nan\n", index);
            mPosition[index] = pos;
        }
        // 0x82D8E528
        void SetVelocity(unsigned int index, const rw::math::vpu::Vector3 &vel)
        {
            XCORE_ASSERT_MSG(!IsAnyNaN(vel), "SetVelocity Part (%d) Is Nan\n", index);
            mVelocity[index] = vel;
        }
        // 0x82D8E5B8
        void SetVelocityDelta(unsigned int index, const rw::math::vpu::Vector3 &vel)
        {
            XCORE_ASSERT_MSG(!IsAnyNaN(vel), "SetVelocityDelta Part (%d) Is Nan\n", index);
            mVelocityDelta[index] = vel;
        }
        // 0x82D8E648
        void SetCentreOfMass(rw::math::vpu::Vector3 com)
        {
            XCORE_ASSERT_MSG(!IsAnyNaN(com), "SetCentreOfMass Part Is Nan\n");
            mCentreOfMass = com;
        }

        void AddOffsetToPhysSkeleton(const rw::math::vpu::Vector3 &offset);

        void GetSyncLog(Sk8::SyncLog &log, const char *name) const;
    };

    /// The animation pose buffer of the last update (one transform per part).
    class AnimRecord
    {
        // SkeletonState holds an AnimRecord and uses its protected members.
        friend class SkeletonState;

        rw::math::vpu::Matrix44Affine mPoseBuffer[MAX_NUM_BONES];

    protected:
        // 0x82D8E6D0
        AnimRecord()
        {
        }

        // 0x82D8C190
        ~AnimRecord()
        {
        }

        void Update(rw::math::vpu::Matrix44Affine *pose);

        // 0x82D8C198
        rw::math::vpu::Matrix44Affine *GetPoseBuffer()
        {
            return mPoseBuffer;
        }

        void GetSyncLog(Sk8::SyncLog &log) const;
    };

private:
    Attrib::Gen::physics mAttributes;
    SkeletonState::AnimRecord mAnimationRecord;
    SkeletonState::PhysRecord mPhysRecord;
    rw::math::vpu::Vector3 mCentreOfMassAnim;
    rw::math::vpu::Vector3 mComToDeckWorldAnimDelta;
    rw::math::vpu::Vector3 mComToDeckWorldAnim;
    float mPartMass[MAX_NUM_BONES];
    float mFractionalPartMass[MAX_NUM_BONES];
    rw::math::vpu::Vector3 mLinearError[MAX_NUM_BONES];
    float mTotalMass;
    float mTimeDelta;
    float mResetScalar;

public:
    SkeletonState();

    void UpdatePhysicsRecord(rw::physics::Assembly *assembly, const rw::math::vpu::Vector3 &upVector);

    void UpdateAnimRecord(rw::math::vpu::Matrix44Affine *pose, const rw::math::vpu::Matrix44Affine &animToBoardPos);

    void CalculateErrors(const rw::math::vpu::Matrix44Affine &animToWorld, rw::math::vpu::Matrix44Affine *animVolumesPoseBuffer);

    void AddOffsetToPhysSkeleton(const rw::math::vpu::Vector3 &offset);

    unsigned int GetSize() const;

    rw::math::vpu::Matrix44Affine GetLastAnimVolumeTransform(SkeletonData::PartIndex partIdx);

    // 0x82D94478
    void SetPartTransform(const rw::math::vpu::Matrix44Affine &transform, SkeletonData::PartIndex partIdx)
    {
        mPhysRecord.SetTransform(partIdx, transform);
    }

    // 0x82D94498
    rw::math::vpu::Matrix44Affine GetPartTransform(SkeletonData::PartIndex partIdx) const
    {
        return mPhysRecord.GetTransform(partIdx);
    }

    // 0x82D944E8
    rw::math::vpu::Vector3 GetPartPosition(SkeletonData::PartIndex partIdx) const
    {
        return mPhysRecord.GetPosition(partIdx);
    }

    // 0x82D94508
    rw::math::vpu::Vector3 GetPartVelocity(SkeletonData::PartIndex partIdx) const
    {
        return mPhysRecord.GetVelocity(partIdx);
    }

    // 0x82D94528
    rw::math::vpu::Vector3 GetPartVelocityDelta(SkeletonData::PartIndex partIdx) const
    {
        return mPhysRecord.GetVelocityDelta(partIdx);
    }

    // 0x82D94548
    rw::math::vpu::Vector3 GetCentreOfMass()
    {
        return mPhysRecord.GetCentreOfMass();
    }

    // 0x82D8E1B0
    rw::math::vpu::Vector3 GetCentreOfMassAnim()
    {
        return mCentreOfMassAnim;
    }

    // 0x82D8E1C8
    rw::math::vpu::Vector3 GetComToDeckWorldDelta()
    {
        return mComToDeckWorldAnimDelta;
    }

    // 0x82D8E1E0
    rw::math::vpu::Vector3 GetComToDeckWorld()
    {
        return mComToDeckWorldAnim;
    }

    void SetMass(unsigned int index, float mass);

    // 0x82D8C160
    float GetPartMass(SkeletonData::PartIndex index)
    {
        return mPartMass[index];
    }

    void InitializeMasses();

    // 0x82D8C178
    const rw::math::vpu::Vector3 *GetLinearError()
    {
        return mLinearError;
    }

    // 0x82D8E1F8
    rw::math::vpu::Vector3 GetTranslationError(SkeletonData::PartIndex index)
    {
        return mLinearError[index];
    }

    // 0x82D8E218
    rw::math::vpu::Matrix44Affine *GetPhysTransforms()
    {
        return mPhysRecord.GetTransforms();
    }

    void Reset(rw::physics::Assembly *assembly);

    void GetSyncLog(Sk8::SyncLog &log) const;

    void _VerifyRWPhysicsTransforms(rw::physics::Assembly *);

private:
    void CalculateCentreOfMassAnim();

    rw::math::vpu::Vector3 CalculateCentreOfMass(const rw::math::vpu::Vector3 &upVector);

    rw::math::vpu::Vector3 CalculateLocalAngularVelocity();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKELETON_PHYSICSSKELETONSTATE_H
