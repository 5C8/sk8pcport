// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOut: a skater's physics output blocks (skateboard, air, grinds, skeleton, scoring, ...), read
/// by the camera, AI path recording and rumble code.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_H

#if defined _MSC_VER
    #pragma once
#endif
#include "util/synclog.h"
namespace Sk8 {
namespace Physics {
struct PhysOut_Air;
struct PhysOut_Animation;
struct PhysOut_Audio;
struct PhysOut_Camera;
struct PhysOut_Collision;
struct PhysOut_Filtered;
struct PhysOut_Grinds;
struct PhysOut_Ground;
struct PhysOut_Intents;
struct PhysOut_PathRecording;
struct PhysOut_Physics;
struct PhysOut_Scoring;
struct PhysOut_Scoring2;
struct PhysOut_SkateboardMotion;
struct PhysOut_SkateboardReckoning;
struct PhysOut_Skeleton;
struct PhysOut_State;
struct PhysOut_SystemReckoning;
struct PhysOut_Trick;

} // namespace Physics

class SyncLog;

namespace Physics {

/// The output blocks in member order: X(name) is the block PhysOut_##name, held in m##name.
#define PHYSOUT_BLOCKS(X) \
    X(SkateboardReckoning) /* Get 0x82D05128, Get const 0x827EC2C8 */ \
    X(SkateboardMotion) /* Get 0x82D05138, Get const 0x82963278 */ \
    X(Air) /* Get 0x82D05148, Get const 0x827EC2D8 */ \
    X(Physics) /* Get 0x82D05158 */ \
    X(Grinds) /* Get 0x82D05168, Get const 0x82963288 */ \
    X(Skeleton) /* Get 0x82D05178, Get const 0x827EC2E8 */ \
    X(Collision) /* Get 0x82D05188, Get const 0x82A3AE20 */ \
    X(State) /* Get 0x82D05198, Get const 0x827EC2F8 */ \
    X(Ground) /* Get 0x82D051A8, Get const 0x82963298 */ \
    X(SystemReckoning) /* Get 0x82D051B8, Get const 0x829632A8 */ \
    X(Audio) /* Get 0x82D50DF0, Get const 0x827EC308 */ \
    X(Camera) \
    X(Trick) /* Get 0x82D051C8, Get const 0x82E48578 */ \
    X(Intents) /* Get 0x82D051D8, Get const 0x829632B8 */ \
    X(Animation) /* Get 0x82D051E8, Get const 0x827EC318 */ \
    X(Scoring) /* Get 0x82D50E00, Get const 0x827EC328 */ \
    X(Scoring2) /* Get 0x82D50E10, Get const 0x827EC338 */ \
    X(Filtered) /* Get 0x82D051F8, Get const 0x82A3AE30 */ \
    X(PathRecording) /* Get 0x82D50E20, Get const 0x82D50DE0 */

/// Pointers to the physics output blocks of one skater, with const and non-const getters.
struct PhysOut
{
private:
    friend class PhysicalPlayerHiLOD; // creates, resets and deletes the output (private constructor and Reset)
#define PHYSOUT_DECLARE_BLOCK(name) PhysOut_##name *m##name;
    PHYSOUT_BLOCKS(PHYSOUT_DECLARE_BLOCK)
#undef PHYSOUT_DECLARE_BLOCK
public:
    ~PhysOut();
#define PHYSOUT_CONST_GETTER(name) \
    const PhysOut_##name *Get##name() const \
    { return m##name; }
    PHYSOUT_BLOCKS(PHYSOUT_CONST_GETTER)
#undef PHYSOUT_CONST_GETTER

#define PHYSOUT_GETTER(name) \
    PhysOut_##name *Get##name() \
    { return m##name; }
    PHYSOUT_BLOCKS(PHYSOUT_GETTER)
#undef PHYSOUT_GETTER

    void GetSyncLog(Sk8::SyncLog &log) const;

private:
    PhysOut();

    void Reset();
};

} // namespace Physics
} // namespace Sk8

/// Reads variable var of physics output block block of a PhysOut pointer (the form the game's asserts
/// spell, e.g. "GetPhysOutVar(physOut, Scoring2, AirFinished)").
#define GetPhysOutVar(physOut, block, var) ((physOut)->Get##block()->Get##var())

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_H
