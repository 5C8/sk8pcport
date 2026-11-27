// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pumping: the pump acceleration a skater gets from crouching through transitions.

#ifndef PHYSICS_SYSTEMS_PHYSICSPUMPING_H
#define PHYSICS_SYSTEMS_PHYSICSPUMPING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

class SyncLog;

namespace Physics {

/// Pumping on transitions and bumps: tracks the deck's height along the ground normal between frames and turns
/// the skater's crouch timing into a pump acceleration (with ground normal and deck angle absorption).
class Pumping
{
    rw::math::vpu::Vector3 mLastPos;
    rw::math::vpu::Vector3 mLastNormal;
    float mLastHeight;
    float mPumping;
    float mPumpAcceleration;
    float mAngularSpeed;
    float mIdealPumpDelta;
    float mAbsorption;
    float mGroundNormalAbsorption;
    float mGroundNormalMinCrouch;
    float mDeckAngleAbsorption;
    float mLastdH;
    bool mRecordValid;

public:
    Pumping();

    // 0x82D0C340
    ~Pumping()
    {
    }

    void Update(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &ZAxisVelocity, const rw::math::vpu::Vector3 &normal, const rw::math::vpu::Vector3 &comToDeckWorld, float deckAngle, float timeDelta);

    void Reset();

    void FillPhysOut(PhysOut *physOut_outArg) const;

    // 0x82D6EA88
    float GetPumpAcceleration() const
    {
        return mPumpAcceleration;
    }

    // 0x82D6EA98
    float GetPumpPotential() const
    {
        return mPumping;
    }

    void GetSyncLog(Sk8::SyncLog &log) const;

private:
    float Calculate(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 normal, float deckAngle, float timeDelta);

    // 0x82DD0190
    float GetIdealPumpDelta() const
    {
        return mIdealPumpDelta;
    }

    // 0x82DD01A0
    float GetAbsorption() const
    {
        return mAbsorption;
    }

    // 0x82DD01B0
    float GetGroundNormalAbsorption() const
    {
        return mGroundNormalAbsorption;
    }

    // 0x82DD01C0
    float GetGroundNormalMinCrouch() const
    {
        return mGroundNormalMinCrouch;
    }

    // 0x82DD01D0
    float GetDeckAngleAbsorption() const
    {
        return mDeckAngleAbsorption;
    }

    void DebugDraw(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 normal, float comHeight);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_PHYSICSPUMPING_H
