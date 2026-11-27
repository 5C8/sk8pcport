// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Trick: the trick output of the physics.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_TRICK_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_TRICK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"

namespace Sk8 {
namespace Physics {

/// Trick data the physics outputs: the names of the current and of the last completed trick (set when
/// mHasCompletedTrick), and the trick animation data.
struct PhysOut_Trick
{
private:
    Util::FastString<36> mCurrentTrickName;
    Util::FastString<36> mCompletedTrickName;
    AnimOutTrickData mCurrentAnimData;
    bool mHasCompletedTrick;

public:
    const Util::FastString<36> &GetCurrentTrickName() const;

    const Util::FastString<36> &GetCompletedTrickName() const;

    const AnimOutTrickData &GetCurrentAnimData() const;

    const bool GetHasCompletedTrick() const;

    AnimOutTrickData &ManageCurrentAnimData();

    void SetCurrentTrickName(const Util::FastString<36> &val);

    void SetCompletedTrickName(const Util::FastString<36> &val);

    void SetHasCompletedTrick(const bool &val);

    void SetCurrentAnimData(const AnimOutTrickData &val);

    PhysOut_Trick();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Trick
#define PHYSOUT_VALUES(X) \
    X(Util::FastString<36>, CurrentTrickName, AnimOutTrickData::kInvalidTrick) \
    X(Util::FastString<36>, CompletedTrickName, AnimOutTrickData::kInvalidTrick)
#define PHYSOUT_BOOLS(X) \
    X(bool, HasCompletedTrick, false)
#define PHYSOUT_STRUCTS(X) \
    X(AnimOutTrickData, CurrentAnimData, PHYSOUT_CALL_RESET)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_TRICK_H
