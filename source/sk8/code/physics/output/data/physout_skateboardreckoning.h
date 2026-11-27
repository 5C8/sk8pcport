// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_SkateboardReckoning: physics output of the skateboard transform and wheel positions.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_SKATEBOARDRECKONING_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_SKATEBOARDRECKONING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "physics/output/data/physout.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the skateboard transform (256 bytes): transform and effective transform, nose direction, deck
/// position, deck to wheel base distance, contact error distance, the four wheel positions and the flipped flag.
/// Get/Set accessors for every member; Reset (SetResetValues) restores identity transforms, the I axis as nose
/// direction, zero vectors and scalars.
struct PhysOut_SkateboardReckoning
{
private:
    rw::math::vpu::Matrix44Affine mTransform;
    rw::math::vpu::Matrix44Affine mEffectiveTransform;
    rw::math::vpu::Vector3 mDeckNoseDir;
    rw::math::vpu::Vector3 mDeckPosition;
    float mDeckToWheelBase;
    float mContactErrorDist;
    rw::math::vpu::Vector3 mWheelPos[4];
    bool mIsTransformFlipped;

public:
    const rw::math::vpu::Matrix44Affine &GetTransform() const;

    const rw::math::vpu::Matrix44Affine &GetEffectiveTransform() const;

    const rw::math::vpu::Vector3 &GetDeckNoseDir() const;

    const rw::math::vpu::Vector3 &GetDeckPosition() const;

    const float &GetDeckToWheelBase() const;

    const float &GetContactErrorDist() const;

    const bool GetIsTransformFlipped() const;

    const rw::math::vpu::Vector3 &GetWheelPos(eWheelIndex i) const;

    void SetTransform(const rw::math::vpu::Matrix44Affine &val);

    void SetEffectiveTransform(const rw::math::vpu::Matrix44Affine &val);

    void SetDeckNoseDir(const rw::math::vpu::Vector3 &val);

    void SetDeckPosition(const rw::math::vpu::Vector3 &val);

    void SetDeckToWheelBase(const float &val);

    void SetContactErrorDist(const float &val);

    void SetIsTransformFlipped(const bool &val);

    void SetWheelPos(eWheelIndex i, const rw::math::vpu::Vector3 &val);

    PhysOut_SkateboardReckoning();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_SkateboardReckoning
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Matrix44Affine, Transform, rw::math::vpu::GetMatrix44Affine_Identity()) \
    X(rw::math::vpu::Matrix44Affine, EffectiveTransform, rw::math::vpu::GetMatrix44Affine_Identity()) \
    X(rw::math::vpu::Vector3, DeckNoseDir, rw::math::vpu::GetVector3_XAxis()) \
    X(rw::math::vpu::Vector3, DeckPosition, rw::math::vpu::GetVector3_Zero()) \
    X(float, DeckToWheelBase, 0.0f) \
    X(float, ContactErrorDist, 0.0f)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsTransformFlipped, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X) \
    X(rw::math::vpu::Vector3, WheelPos, eWheelIndex, WHEEL_NUM, rw::math::vpu::GetVector3_Zero())
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_SKATEBOARDRECKONING_H
