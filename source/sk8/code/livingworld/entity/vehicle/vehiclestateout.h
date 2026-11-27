// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::tVehicleStateOut: the state a living world vehicle reports to the rest of the game.

#ifndef LIVINGWORLD_ENTITY_VEHICLE_VEHICLESTATEOUT_H
#define LIVINGWORLD_ENTITY_VEHICLE_VEHICLESTATEOUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace Sk8 {
namespace LivingWorld {

struct tEntityLivingWorldID;

} // namespace LivingWorld

class Vehicle;

/// Output state of a living world vehicle (64 bytes; Vehicle::mVehicleState): acceleration, speed and cornering, the
/// horn state, flags for parked, backing up, colliding, alarming, skidding and breaking the rules, and the vehicle
/// itself; GetID gives the vehicle's living world id, GetEngineKey the engine key of its Attrib vehicle
/// characteristics.
struct tVehicleStateOut
{
    /// Why the horn of the vehicle sounds: not at all, an entity cutting the vehicle off or making it wait, a vehicle
    /// doing so to another one, a traffic jam or the car alarm.
    enum tHornState
    {
        HORNSTATE_OFF = 0,
        HORNSTATE_ENTITYCUTS = 1,
        HORNSTATE_ENTITYWAITS = 2,
        HORNSTATE_VEHICLECUTS = 3,
        HORNSTATE_VEHICLEWAITS = 4,
        HORNSTATE_JAM = 5,
        HORNSTATE_ALARM = 6,
        HORNSTATE_NUMSTATES = 7,
    };

    rw::math::vpu::VecFloat mAcceleration;
    rw::math::vpu::VecFloat mSpeed;
    rw::math::vpu::VecFloat mCornering;
    tVehicleStateOut::tHornState mHornState;
    bool mIsParked;
    bool mIsBackingUp;
    bool mIsColliding;
    bool mIsAlarming;
    bool mIsSkidding;
    bool mIsBreakingRules;
private:
    Vehicle *mVehicle;

public:
    tVehicleStateOut(Vehicle *pVehicle);

    const LivingWorld::tEntityLivingWorldID &GetID() const;

    unsigned __int64 GetEngineKey() const;
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_VEHICLE_VEHICLESTATEOUT_H
