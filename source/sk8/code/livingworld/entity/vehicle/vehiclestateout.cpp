// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::tVehicleStateOut: the state a living world vehicle reports to the rest of the game.
#include "vehiclestateout.h"

#include "vehicle.h"
#include "generated/attribsys/classes/livingworld_entities.h"

namespace Sk8 {

/**
  \brief A stopped vehicle's state: no acceleration or speed, horn off, no flags set (cornering and the
         rule-breaking flag are left as they are).
  \param pVehicle  The vehicle.
*/
// 0x82B25AD0
tVehicleStateOut::tVehicleStateOut(Vehicle *pVehicle)
    : mAcceleration(0.0f)
    , mSpeed(0.0f)
    , mHornState(HORNSTATE_OFF)
    , mIsParked(false)
    , mIsBackingUp(false)
    , mIsColliding(false)
    , mIsAlarming(false)
    , mIsSkidding(false)
    , mVehicle(pVehicle)
#line 15
{
}

// 0x82B25B40
const LivingWorld::tEntityLivingWorldID &tVehicleStateOut::GetID() const
#line 19
{
    return mVehicle->GetID();
}

/// The engine key: the audio characteristics collection of the vehicle characteristics its entity collection names.
// 0x82B2D280
unsigned __int64 tVehicleStateOut::GetEngineKey() const
#line 24
{
    Attrib::Gen::livingworld_entities vehicle(mVehicle->GetEntityKey(), 0);
    Attrib::Gen::livingworld_vehicle_characteristics vehiclechars(vehicle.VehicleCharacteristic().GetCollectionKey(), 0);
    return vehiclechars.Audio_Characteristics().GetCollectionKey();
}

} // namespace Sk8
