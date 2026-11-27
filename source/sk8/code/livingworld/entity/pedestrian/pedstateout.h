// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PedStateOut: the state a pedestrian reports to the audio code each update.

#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_PEDSTATEOUT_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_PEDSTATEOUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"
#include "livingworld/datatypes.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

struct tEntityLivingWorldID;

} // namespace LivingWorld

class Pedestrian;

/// Output of a Pedestrian for the audio code: whether it stands still, which feet are down, its
/// pedestrian audio state (ePedestrianAudioState_Max until set) and whether the player hit it.
struct PedStateOut
{
    Pedestrian *pPedestrian;
    bool bIsStopped;
    bool bLeftFootDown;
    bool bRightFootDown;
    Audio::ePedestrianAudioState eState;
    bool mbWasPlayerCollision;

    PedStateOut(Pedestrian *pPed);

    const LivingWorld::tEntityLivingWorldID &GetEntityID() const;

    LivingWorld::eBaseEntityType GetEntityType() const;

    rw::math::vpu::Vector3 GetVelocity() const;

    unsigned __int64 GetPedestrianKey() const;

    const char *GetAIStateName() const;

    // 0x82E481D0
    Audio::ePedestrianAudioState GetAudioState() const
    {
        return eState;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_PEDSTATEOUT_H
