// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Intents: the skater intents the physics outputs.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_INTENTS_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_INTENTS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

/// What the skater is doing, as the physics reports it to the rest of the game: pushing, player input, new
/// auto pump, kickturning, anticipating, and in general coffin and grab poses.
struct PhysOut_Intents
{
private:
    bool mIsPushing;
    bool mIsPlayerProvidingInput;
    bool mIsNewAutoPump;
    bool mIsKickturning;
    bool mIsAnticipating;
    bool mIsGenerallyDoingCoffin;
    bool mIsGenerallyGrabbing;

public:
    const bool GetIsPushing() const;

    const bool GetIsPlayerProvidingInput() const;

    const bool GetIsNewAutoPump() const;

    const bool GetIsKickturning() const;

    const bool GetIsAnticipating() const;

    const bool GetIsGenerallyDoingCoffin() const;

    const bool GetIsGenerallyGrabbing() const;

    void SetIsPushing(const bool &val);

    void SetIsPlayerProvidingInput(const bool &val);

    void SetIsNewAutoPump(const bool &val);

    void SetIsKickturning(const bool &val);

    void SetIsAnticipating(const bool &val);

    void SetIsGenerallyDoingCoffin(const bool &val);

    void SetIsGenerallyGrabbing(const bool &val);

    PhysOut_Intents();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Intents
#define PHYSOUT_VALUES(X)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsPushing, false) \
    X(bool, IsPlayerProvidingInput, false) \
    X(bool, IsNewAutoPump, false) \
    X(bool, IsKickturning, false) \
    X(bool, IsAnticipating, false) \
    X(bool, IsGenerallyDoingCoffin, false) \
    X(bool, IsGenerallyGrabbing, false)
#define PHYSOUT_STRUCTS(X)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_INTENTS_H
