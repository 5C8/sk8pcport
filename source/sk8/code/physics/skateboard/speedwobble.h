// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SpeedWobble: the speed wobble of the skateboard.

#ifndef PHYSICS_SKATEBOARD_SPEEDWOBBLE_H
#define PHYSICS_SKATEBOARD_SPEEDWOBBLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/physics_speed_wobble.h"

namespace Sk8 {
namespace Physics {

/// The speed wobble of the board: above a start speed the board tilts back and forth (a sine of
/// mAnglePos), with an amplitude and frequency from the physics_speed_wobble attributes.
class SpeedWobble
{
    Attrib::Gen::physics_speed_wobble mAttribs;
    float mTimeInSpeedWobble;
    float mAmplitude;
    float mFrequency;
    float mLastTilt;
    float mAnglePos;
    float mSpeedWobbleEffect;
    float mWobbleTilt;
    bool mSpeedWobbleActive;

public:
    SpeedWobble();

    ~SpeedWobble()
    {
    }

    void Reset();

    float CalculateSpeedWobble(float tilt, float speed, float comToDeck, float truckTightness, float timeDelta);

    float GetSpeedWobble() const
    {
        return mSpeedWobbleEffect;
    }

    float GetSpeedWobbleTilt() const
    {
        return mWobbleTilt;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKATEBOARD_SPEEDWOBBLE_H
