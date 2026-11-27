// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics output: the conditioners that fill a skater's PhysOut and the modules that consume it.

#ifndef PHYSICS_OUTPUT_PHYSICSOUTPUT_H
#define PHYSICS_OUTPUT_PHYSICSOUTPUT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

enum SimulationFlags : int;   // entity/Entity.h

namespace Physics {

struct PhysOut;
struct PhysOutConditionerExternalInput;
class PhysOutConditioner_Animation;
class PhysOutConditioner_Audio;
class PhysOutConditioner_Camera;
class PhysOutConditioner_GameCam;
class PhysOutConditioner_Grinds;
class PhysOutConditioner_Intents;
class PhysOutConditioner_MissionSystem;
class PhysOutConditioner_PathRecording;
class PhysOutConditioner_Physics;
class PhysOutConditioner_Scoring;
class PhysOutConditioner_Stats;
class PhysOutModule_Audio;
class PhysOutModule_Camera;
class PhysOutModule_Hud;
class PhysOutModule_Juice;
class PhysOutModule_MayaInput;
class PhysOutModule_MissionSystem;
class PhysOutModule_PathRecording;
class PhysOutModule_StatsKeeper;

/// The set of conditioners of one skater's PhysOut: each derives its part of the output from the
/// physics results; UpdateAll runs them in order, ResetAll resets them.

class PhysOutConditioners
{
    PhysOutConditioner_Intents *mPhysOutConditioner_Intents;
    PhysOutConditioner_Grinds *mPhysOutConditioner_Grinds;
    PhysOutConditioner_MissionSystem *mPhysOutConditioner_MissionSystem;
    PhysOutConditioner_Audio *mPhysOutConditioner_Audio;
    PhysOutConditioner_Camera *mPhysOutConditioner_Camera;
    PhysOutConditioner_Physics *mPhysOutConditioner_Physics;
    PhysOutConditioner_Animation *mPhysOutConditioner_Animation;
    PhysOutConditioner_Scoring *mPhysOutConditioner_Scoring;
    PhysOutConditioner_Stats *mPhysOutConditioner_Stats;
    PhysOutConditioner_PathRecording *mPhysOutConditioner_PathRecording;
    PhysOutConditioner_GameCam *mPhysOutConditioner_GameCam;

public:
    PhysOutConditioners(PhysOut *physOut);

    ~PhysOutConditioners();

    void UpdateAll(const PhysOutConditionerExternalInput &externalInput);

    void ResetAll();
};

/// The physics output modules (stats, missions, audio, HUD, camera, Maya input, path recording,
/// Juice), owned once and updated every simulation step.
class PhysicsOutput
{
    PhysOutModule_StatsKeeper *mPhysOutModule_StatsKeeper;
    PhysOutModule_MissionSystem *mPhysOutModule_MissionSystem;
    PhysOutModule_Audio *mPhysOutModule_Audio;
    PhysOutModule_Hud *mPhysOutModule_Hud;
    PhysOutModule_Camera *mPhysOutModule_Camera;
    PhysOutModule_MayaInput *mPhysOutModule_MayaInput;
    PhysOutModule_PathRecording *mPhysOutModule_PathRecording;
    PhysOutModule_Juice *mPhysOutModule_Juice;

public:
    PhysicsOutput();

    ~PhysicsOutput();

    void UpdateAll(Sk8::SimulationFlags updateMask);

    PhysOutModule_MayaInput *GetPhysOutModule_MayaInput()
    {
        return mPhysOutModule_MayaInput;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_PHYSICSOUTPUT_H
