// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Filtered: physics output of the filtered physics state and the grind it is in.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_FILTERED_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_FILTERED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "score/trickpattern.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_skateboardreckoning.h"

namespace Sk8 {
namespace Physics {

/// Physics output of the filtered physics state (64 bytes): the filtered state (eFilteredPhysicsState: ground, air, grind,
/// wipeout or teleport), the name of the current grind (and the one the score uses), its scorable ID and type, the crouch
/// and the last distance of the grind, and flags for grinding and grinding on the front. Get/Set accessors for every
/// member; Reset restores the defaults.
struct PhysOut_Filtered
{
private:
    eFilteredPhysicsState mFilteredPhysicsState;
    Util::FastString<30> mSkatingGrindName;
    Util::FastString<30> mSkatingGrindName_Scoring;
    Sk8::Score::EScorableID mGrindScorableID;
    eGrindType mGrindType;
    float mGrindCrouch;
    float mLastGrindDist;
    bool mIsGrinding;
    bool mIsGrindOnFront;

public:
    const eFilteredPhysicsState &GetFilteredPhysicsState() const;

    const Util::FastString<30> &GetSkatingGrindName() const;

    const Util::FastString<30> &GetSkatingGrindName_Scoring() const;

    const Sk8::Score::EScorableID &GetGrindScorableID() const;

    const eGrindType &GetGrindType() const;

    const float &GetGrindCrouch() const;

    const float &GetLastGrindDist() const;

    const bool GetIsGrinding() const;

    const bool GetIsGrindOnFront() const;

    void SetFilteredPhysicsState(const eFilteredPhysicsState &val);

    void SetSkatingGrindName(const Util::FastString<30> &val);

    void SetSkatingGrindName_Scoring(const Util::FastString<30> &val);

    void SetGrindScorableID(const Sk8::Score::EScorableID &val);

    void SetGrindType(const eGrindType &val);

    void SetGrindCrouch(const float &val);

    void SetLastGrindDist(const float &val);

    void SetIsGrinding(const bool &val);

    void SetIsGrindOnFront(const bool &val);

    PhysOut_Filtered();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Filtered
#define PHYSOUT_VALUES(X) \
    X(eFilteredPhysicsState, FilteredPhysicsState, FILTERED_PHYSICS_STATE_INVALID) \
    X(Util::FastString<30>, SkatingGrindName, NULL_SKATINGGRINDNAME) \
    X(Util::FastString<30>, SkatingGrindName_Scoring, NULL_SKATINGGRINDNAME) \
    X(Sk8::Score::EScorableID, GrindScorableID, Sk8::Score::eScorableID_INVALID) \
    X(eGrindType, GrindType, GRIND_TYPE_NONE) \
    X(float, GrindCrouch, 0.0f) \
    X(float, LastGrindDist, -1.0f)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsGrinding, false) \
    X(bool, IsGrindOnFront, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_FILTERED_H
