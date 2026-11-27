// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutModule_Audio: the audio module of the physics output.

#ifndef PHYSICS_OUTPUT_MODULES_AUDIO_H
#define PHYSICS_OUTPUT_MODULES_AUDIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutmodule.h"

namespace Sk8 {
namespace Physics {

/// Module of the physics output for the audio data; Update is empty in this build (PhysOutConditioner_Audio fills
/// PhysOut::mAudio).
class PhysOutModule_Audio : public IPhysOutModule
{
public:
    virtual void Update(Sk8::SimulationFlags updateMask);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_AUDIO_H
