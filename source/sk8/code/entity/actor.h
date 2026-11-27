// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Actor: a skater entity in the simulation (physics, animation, action graph, AI, camera data).

#ifndef ENTITY_ACTOR_H
#define ENTITY_ACTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "actiongraphinputlistener.h"
#include "Entity.h"
#include "iskatermotiongraph.h"                 // Skater::FootForward, NaturalStance, RelativeStance
#include "physics/physdata.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "xcore/containers/xcontainer_common.h"
#line 17
#include "ai/skater/aiclienttype.h"
#include "interfaces/iactor.h"
#include "physics/icollidable.h"
#include "physics/iphysical.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/util/FastString.h"

namespace Anim {
namespace AnimTree {

class BlendPoseBuffer;
class Clip;

} // namespace AnimTree
} // namespace Anim

namespace AnimCmdSys {

struct SQTExt;

} // namespace AnimCmdSys

namespace Sk8 {

class ActionGraph;

namespace AI {

class AIController;
struct AIOut;

} // namespace AI

namespace Camera {

struct CamPlayerData;

} // namespace Camera

namespace Particle {

class SkaterParticlesController;

} // namespace Particle

namespace Skater {

class BreadCrumbManager;
class SkaterAnim;
class SkaterMotionGraph;

} // namespace Skater

namespace Debug {

class TracerManager;

} // namespace Debug

namespace Input {

class InputSK8;

} // namespace Input

namespace Physics {

struct AIPhysicsInput;
struct AnimOutPhysIn;
struct ContactInfo;
struct IPhysical;
struct PhysOut;

} // namespace Physics

class SyncLog;

/// A skater in the simulation: owns the action graph, motion graph, animation and physics of one
/// player (local, remote or AI controlled) and the respawn, fade and wipe-out state around them.
class Actor : public Entity, public ICollidable, public IActor
{
protected:
    int mPlayerID;
    SimulationFlags mFlags;
    Skater::ActionGraphInputListener mActionGraphInputListener;
    ActionGraph *mpActionGraph;
    Skater::SkaterMotionGraph *mSkaterMotionGraph;
    Skater::SkaterAnim *mSkaterAnim;
    Physics::IPhysical *mPhysical;
    Physics::AnimOutPhysIn *mAnimOutPhysIn;
    Camera::CamPlayerData *mCamPlayerData;
    Particle::SkaterParticlesController *mpParticlesController;
    Skater::BreadCrumbManager *mpBreadCrumbs;
    Debug::TracerManager *mpTracerManager;
    AI::AIController *mAIController;
    Physics::ExternalPlayerImpulse *mLivingWorldImpulse;
    Physics::ExternalPlayerReset *mExternalPlayerReset;
    Physics::AIPhysicsInput *mAIPhysicsInput;
    unsigned int mSetTransformCount;
    unsigned int mTeleportCount;
    float mTimeSinceFadeInStarted;
    float mTimeSinceFadeOutStarted;
    Skater::FootForward mLastSetFootForward;
    unsigned int mManualWipeOut : 1;
    unsigned int mLivingWorldImpulseActive : 1;
    unsigned int mExternalPlayerResetActive : 1;
    unsigned int mPreventManualRespawn : 1;
    unsigned int mAIPhysicsInputActive : 1;
    unsigned int mForceBrake : 1;

public:
    Actor(const rw::math::vpu::Matrix44Affine &pos, int playerID, SimulationFlags flags);

    virtual ~Actor();

    virtual void Reload();

    virtual rw::math::vpu::Vector3 GetPosition() const;

    virtual rw::math::vpu::Matrix44Affine GetTransform() const;

    rw::math::vpu::Matrix44Affine GetEffectiveTransform() const;

    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &transform);

    rw::math::vpu::Matrix44Affine CalcRespawnTransform() const;

    // 0x827EEB20
    bool IsExternalPlayerResetActive() const
    {
        return mExternalPlayerResetActive != 0;
    }

    // 0x827EEB30
    const rw::math::vpu::Matrix44Affine &GetExternalPlayerResetTransform() const
    {
        return mExternalPlayerReset->mTransform;
    }

    virtual void Teleport(const rw::math::vpu::Matrix44Affine &transform);

    virtual void TeleportSomewhereAppropriate();

    void PreventManualRespawn();

    void SetVelocityUnsafe(rw::math::vpu::Vector3 vel);

    void DisableNonWorldCollisionsForFadeout();

    virtual rw::math::vpu::Vector3 GetVelocity() const;

    virtual unsigned int GetRandomInt();

    // 0x82A3A820
    virtual int GetPlayerID() const
    {
        return mPlayerID;
    }

    virtual Input::InputSK8 *GetInput();

    virtual void GetSyncLog(SyncLog &log) const;

    // 0x82A5ACB8
    virtual SimulationFlags GetFlags() const
    {
        return mFlags;
    }

    virtual bool IsLocalPlayer() const;

    virtual void DebugDraw() const;

    virtual bool OnEntityCollision(const Physics::ContactInfo &contactInfo);

    // 0x827EEB50
    AI::AIController *GetAIController()
    {
        return mAIController;
    }

    // 0x827EEB40
    const AI::AIController *GetAIController() const
    {
        return mAIController;
    }

    // 0x827EEB60
    const Physics::PhysOut *GetPhysOut() const
    {
        return mPhysical->GetPhysOut();
    }

    const AI::AIOut *GetAIOut() const;

    Particle::SkaterParticlesController *GetParticlesController();

    const Particle::SkaterParticlesController *GetParticlesController() const;

    // 0x829E6C60
    Skater::BreadCrumbManager *GetBreadCrumbSystem()
    {
        return mpBreadCrumbs;
    }

    // 0x83098440
    const Skater::BreadCrumbManager *GetBreadCrumbSystem() const
    {
        return mpBreadCrumbs;
    }

    // 0x82D562D0
    Camera::CamPlayerData &ProvideCamPlayerDataForOutputModule()
    {
        return *mCamPlayerData;
    }

    void WriteCamPlayerDataTo(Camera::CamPlayerData &camPlayerData_outArg) const;

    void LivingWorldWipeOut(const rw::math::vpu::Vector3 &source);

    void ApplyAIPhysicsInput(const Physics::AIPhysicsInput &aipi);

    void CreateAiController(AI::AIClientType clientType, const char *skaterProfileName);

    void DestroyAiController();

    void SetUpBlendPoseStream(Anim::AnimTree::BlendPoseBuffer &buffer, const Util::FastString<36> &pbdName, Anim::AnimTree::Clip *clip, const Util::FastString<36> &partName, AnimCmdSys::SQTExt *posebuffer, int clamp, bool addbindpose);

    void SetUpAnimation(const float dT);

    void DispatchBodyAnim(const float dT);

    void DispatchHandsFaceAnim(const float dT, int lod);

    void SetUpPhysics(const float dT);

    void PostPhysicsUpdate();

    void GenerateActionGraphIntents();

    // 0x82A3A830
    void SetFlags(SimulationFlags flags)
    {
        mFlags = flags;
    }

    // 0x82A3A840
    void ManuallyWipeOut()
    {
        mManualWipeOut = 1;
    }

    // 0x82A3A858
    void ForceBrake()
    {
        mForceBrake = 1;
    }

    // 0x827EEB80
    void ReleaseForceBrake()
    {
        mForceBrake = 0;
    }

    // 0x827EEB98
    bool IsForceBraking() const
    {
        return mForceBrake != 0;
    }

    bool CanSeeSkater(const Actor *actor) const;

    bool GetCrouchIntent(float &outIntentValue) const;

    Skater::NaturalStance GetNaturalStance() const;

    Skater::RelativeStance GetRelativeStance() const;

    Skater::FootForward GetFootForwardWithFakie() const;

    void SpawnRelativeStance(Skater::RelativeStance stance);

    void SpawnFootForwardStance(Skater::FootForward footForward);

    // 0x829E6C70
    Skater::FootForward GetLastSetFootForward() const
    {
        return mLastSetFootForward;
    }

    bool IsFadingIn() const;

    float GetOpacity() const;

    float GetFadeOutTime() const;

    void SetFadingOut(bool fade);

    void SetOpacity(float opacity, bool mainCameraOnly);

private:
    void UpdateSkaterOpacity(const float dT);
};

} // namespace Sk8

#endif // ENTITY_ACTOR_H
