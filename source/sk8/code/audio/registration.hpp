// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::RegisterSFX, RegisterStates, RegisterStateManagers: registration of the audio state manager types.

#ifndef AUDIO_REGISTRATION_HPP
#define AUDIO_REGISTRATION_HPP

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Audio {

// The three register the audio object types with CSTATEMGR_Base, in this order, when the audio system is set up
// (audiosystem.cpp): the SFX objects and controllers (SFXObj_, SFXCTL_), the 8 states (CSTATE_Collision, Environment,
// Main, Player, TrafficCar, Pedestrian, Emitter, Crowd) and the 8 state managers of the same names (CSTATEMGR_).
void RegisterSFX();

void RegisterStates();

void RegisterStateManagers();

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_REGISTRATION_HPP
