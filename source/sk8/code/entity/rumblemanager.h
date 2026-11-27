// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::RumbleManager: controller rumble of a player's skater.

#ifndef ENTITY_RUMBLEMANAGER_H
#define ENTITY_RUMBLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RumbleDataMapper.h"
#include "util/debuggraphsignal.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Input {

/// Controller rumble of one player's skater: Update turns the physics output into vibration, UpdateSurface from the
/// speed over the surface (and the board wobble), UpdateImpactStatus from the impacts of the skeleton, the landings, the
/// deck and the slides (the four channels of the enum), using the attribute sets for riding, braking and grinding that
/// mDataMapper holds. The mSig members are the signals of the debug graphs drawn while the console variable kRumbleDebug
/// is on.
class RumbleManager
{
public:
    enum
    {
        kSkeletonChannel = 0,
        kDeckChannel = 1,
        kLandingChannel = 2,
        kSlideChannel = 3,
    };

private:
    const Sk8::Physics::PhysOut *mPhysOut;
    RumbleDataMapper mDataMapper;
    Sk8::util::DebugGraphSignal mSigSkelImpact;
    Sk8::util::DebugGraphSignal mSigSkelHigh;
    Sk8::util::DebugGraphSignal mSigSkelLow;
    Sk8::util::DebugGraphSignal mSigLandingImpact;
    Sk8::util::DebugGraphSignal mSigLandingHigh;
    Sk8::util::DebugGraphSignal mSigLandingLow;
    Sk8::util::DebugGraphSignal mSigPushSpeed;
    Sk8::util::DebugGraphSignal mSigDeckImpact;
    Sk8::util::DebugGraphSignal mSigDeckHigh;
    Sk8::util::DebugGraphSignal mSigDeckLow;
    Sk8::util::DebugGraphSignal mSigSlideImpact;
    Sk8::util::DebugGraphSignal mSigSlideHigh;
    Sk8::util::DebugGraphSignal mSigSlideLow;
    Sk8::util::DebugGraphSignal mSigSurfaceSpeed;
    Sk8::util::DebugGraphSignal mSigSurfaceHigh;
    Sk8::util::DebugGraphSignal mSigSurfaceLow;
    Sk8::util::DebugGraphSignal mSigWobble;

public:
    RumbleManager();

    ~RumbleManager();

    void Update(const Sk8::Physics::PhysOut *physOut, int playerId);

private:
    void UpdateSurface(const Sk8::Physics::PhysOut *physOut, int playerId);

    void UpdateImpactStatus(const Sk8::Physics::PhysOut *physOut, int playerId);
};

} // namespace Input
} // namespace Sk8

#endif // ENTITY_RUMBLEMANAGER_H
