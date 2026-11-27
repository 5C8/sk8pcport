// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics skateboard: the deck rigid body and the toolkit forces that drive a skater's board.

#ifndef PHYSICS_SKATEBOARD_PHYSICSSKATEBOARD_H
#define PHYSICS_SKATEBOARD_PHYSICSSKATEBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "entity/iskateboard.h"
#include "generated/attribsys/classes/physicsdeck.h"
#include "physics/physdata.h"
#include "rw/math/vpu/quaternion.h"
#include "generated/attribsys/classes/physicsdeck_debug.h"
namespace Attrib { namespace Gen { class physics_ai; } }
namespace rw { namespace physics { class RigidBody; } }

namespace Sk8 {

class Entity;
namespace Physics {

struct IPhysical;
class Island;
struct PhysOut;
struct ProcessedPhysIn;
class Pumping;
class Reckoning;
class SkateboardBody;
class SpeedWobble;

} // namespace Physics

class SyncLog;

} // namespace Sk8

namespace Sk8 {
namespace Physics {

/// A skater's physics skateboard (ISkateboard): the board's body, its deck and the toolkit forces.
class Skateboard : public Sk8::ISkateboard
{
public:
    /// What UpdatePostPhysics found.
    enum PostPhysicsResult
    {
        eSKATEBOARD_OK = 0,
        eSKATEBOARD_BADACCELERATION = 1,
        eSKATEBOARD_QNAN = 2,
    };

    /// A force on the deck: the force in world space and the deck-local point it acts on.
    struct SkateboardForce
    {
        // 0x82DBF090 (this constructor), 0x82D74A38 (the default constructor, = Reset())
        SkateboardForce(rw::math::vpu::Vector3 worldspaceforce, rw::math::vpu::Vector3 localspacepose) : mWorldSpaceForce(worldspaceforce), mLocalSpacePos(localspacepose) {}
        SkateboardForce() { Reset(); }

        /// No force: both vectors zero.
        // 0x82D71548
        void Reset()
        {
            *this = SkateboardForce(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
        }

        rw::math::vpu::Vector3 mWorldSpaceForce;
        rw::math::vpu::Vector3 mLocalSpacePos;
    };

    /// What CalcManualEffect returns: the angular displacement to apply to the deck and the
    /// corrective force.
    struct SkateboardManualEffect
    {
        rw::math::vpu::Vector3 mAngularDisplacement;
        Skateboard::SkateboardForce mCorrectiveForce;
    };

    Skateboard(IPhysical *physical, Sk8::Entity *owner, const ProcessedPhysIn *processedPhysIn, Reckoning *reckoning, Pumping *pumping, const rw::math::vpu::Matrix44Affine &mtx);

    virtual ~Skateboard();

    virtual void Reload();

    void Reload(const rw::math::vpu::Matrix44Affine &mtx);

    void ResetSkateboard();

    void TeleportReset(const rw::math::vpu::Matrix44Affine &resetTransform);

    rw::math::vpu::Matrix44Affine GetEffectiveTransform() const;

    rw::math::vpu::Matrix44Affine GetTransform() const;

    void SetTransform(const rw::math::vpu::Matrix44Affine &mtx);

    void SetEffectiveTransform(const rw::math::vpu::Matrix44Affine &mtx);

    void SetPosition(const rw::math::vpu::Vector3 &pos);

    void SetDeckPosition(const rw::math::vpu::Vector3 &pos);

    rw::math::vpu::Vector3 GetDeckVelocity() const;

    void CollideWithWorldOnly();

    void CollideNormally();

    virtual SkateboardBody *GetSkateboardBody() { return mSkateboardBody; }           // 0x82D88A30
    const SkateboardBody *GetSkateboardBody() const { return mSkateboardBody; }       // 0x82A5F108

    Island *GetPhysicsIsland();
    const Island *GetPhysicsIsland() const;

    void UpdatePrePhysics();
    Skateboard::PostPhysicsResult UpdatePostPhysics();
    void StoreForceDisplacement();
    bool HasAcceleratedStrangely() const;
    bool IsOnGround() const;

    void DebugDrawJoints();

    virtual void GetSyncLog(Sk8::SyncLog &log) const;

    void PrepareToolkitInput();
    void FillPhysOut(PhysOut *physOut_outArg);

    void AddSkateboardForce(eSkateboardForceType forcetype, const Skateboard::SkateboardForce &skateboardForce);

    void SetLinearDrag(const float linearDrag);
    void SetTruckDamping(const float damping);
    void SetSteeringTilt(const float steeringTilt);
    void UpdateSteeringTilt(const float targetSteeringTilt);
    void SetVelocity(const rw::math::vpu::Vector3 &v);

    void TargetAngularDisplacement(const rw::math::vpu::Vector3 &disp);
    void ApplyAngularImpulseToDeck(const rw::math::vpu::Vector3 &ai);
    void ApplyAngularDisplacementToDeck(const rw::math::vpu::Vector3 &ai);
    void ApplyWorldSpaceForceToDeck(const rw::math::vpu::Vector3 &force, const rw::math::vpu::Vector3 &worldPos);

    void UpdatePhysicsError();
    void ResetPhysicsError();

    void RemovePartVelAlongNormalVector(int part, const rw::math::vpu::Vector3 &v);

    void DisableBoardAnimation();

    void SetMaterialsForGrind();
    void RestoreMaterialsFromGrind();
    void SetWheelMaterialForSurface();
    void RestoreWheelMaterial();

    void SetWipeout();
    void SetStandard();

    // 0x82DBDE10
    void RequestSpeedModelReset() { mShouldResetSpeedModel = 1; }

    rw::math::vpu::Matrix44Affine ApplyBoardAnimation(bool bUseFastBlend);

    void DebugDraw();

    void DebugOutput();

    void SetTargetOrientation(const rw::math::vpu::Matrix44Affine &transform, float strength);
    void SetHookDriveStrength(float strength);

    // 0x82D05018
    void ResetPushAbort() { mAbortPush = 0; }

    void EnableDeckVolumes();

    void UpdateDeckVolumes();

    rw::math::vpu::Vector3 CalculateGroundPos();

    void PostPhysics_AdjustPosition(const rw::math::vpu::Vector3 &targetPos, float blend, float maxAdjust);
    void PostPhysics_AdjustVelocity(const rw::math::vpu::Vector3 &targetVel, float blend, float maxAdjust);
    void PostPhysics_AdjustHeading(const rw::math::vpu::Vector3 &targetZAxis, float blend);

    void UpdateAIPathFollowing(const Attrib::Gen::physics_ai *attributeCollection);
    void FollowPath_NoGeometry();

    // 0x82D6E990
    Sk8::Entity *GetOwner() const { return mOwnerEntity; }

    rw::math::vpu::Vector3 GetCombinedForces();

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    // 0x82D6E9A0
    const ProcessedPhysIn *GetProcessedPhysIn() const { return mProcessedPhysIn; }

    void DrawForceArrow(eSkateboardForceType forcetype, const Skateboard::SkateboardForce &skateboardForce);

    void DrawCumulativeForceArrow();

    void ApplyForces();

    void ResetForces();

    bool ShouldSpeedModelApplyForce();

    void UpdateUpVector();

    rw::math::vpu::Matrix44Affine BlendToAnimatedBoard(const rw::math::vpu::Matrix44Affine &boardTransform, bool bUseFastBlend);

    IPhysical *mPhysical;
    SkateboardBody *mSkateboardBody;
    rw::physics::RigidBody *mDeckRigidBody;
    Sk8::Entity *mOwnerEntity;
    rw::math::vpu::Matrix44Affine mEffectiveTransform;
    rw::math::vpu::Vector3 mExpectedDisplacement;
    rw::math::vpu::Vector3 mUpVectorDynamic;
    rw::math::vpu::Vector3 mUpVectorDynamicSpeed;
    rw::math::vpu::Vector3 mContactAcceleration;
    rw::math::vpu::Vector3 mAverageGroundNormal;
    rw::math::vpu::Vector3 mJumpDV;
    rw::math::vpu::Vector3 mJumpNormal;
    rw::math::vpu::Quaternion mSkateboardErrorQuat;
    float mDeckTilt;
    float mTargetSpeed;
    float mManualErrorIntegral;
    float mManualLastTargetAngle;
    float mManualLastActualAngle;
    float mManualTorque;
    float mManualUpdateTimeSinceReset;
    float mManualSpinAngle;
    int mEnableDeckTimer;
    bool mPhysicsErrorBlending;
    bool mWantsRespawn;
    Reckoning *mReckoning;
    Pumping *mPumping;
    SpeedWobble *mSpeedWobble;
    const ProcessedPhysIn *mProcessedPhysIn;

public:
    /// A force added this update by AddSkateboardForce, with its type: ApplyForces goes through
    /// the collected forces (mSkateBoardForcesAdded), drawing each one with DrawForceArrow, and
    /// ResetForces empties the list.
    struct AppliedSkateboardForce
    {
        // 0x82D74AA8
        AppliedSkateboardForce(eSkateboardForceType forcetype, const Skateboard::SkateboardForce &force)
          : mForceType(forcetype),
            mForce(force)
        {
        }

        eSkateboardForceType mForceType;
        Skateboard::SkateboardForce mForce;
    };

    typedef eastl::fixed_vector<Skateboard::AppliedSkateboardForce,19,1,eastl::allocator> AppliedSkateboardForceContainer_t;

private:
    eastl::fixed_vector<Skateboard::AppliedSkateboardForce,19,1,eastl::allocator> mSkateBoardForcesAdded;
    unsigned int mDidTeleport : 1;
    unsigned int mShouldResetSpeedModel : 1;
    unsigned int mAbortPush : 1;
    Attrib::Gen::physicsdeck mDebugAttributes;

public:
    void ResetSpeedModel();

    Skateboard::SkateboardForce UpdateSpeedModel();

    void ResetSpeedWobble();

    float UpdateSpeedWobble(float tilt, float comToDeck);

    void ResetManual();

    void ScaleManualForce(float scalar);

    Skateboard::SkateboardManualEffect CalcManualEffect(bool powerSliding);

    bool Toolkit_CalcWallRideForce(float groundTime, float wallRideTime, Skateboard::SkateboardForce &skateboardForce, SkateboardJumpInfo &jumpInfo);

    Skateboard::SkateboardForce Toolkit_CalcBraking();

    Skateboard::SkateboardForce Toolkit_CalcPushAcceleration();

    Skateboard::SkateboardForce Toolkit_CalcFrontFootForce(float timeSinceLanding, float comScalar);

    Skateboard::SkateboardForce Toolkit_CalcRearFootForce(float timeSinceLanding, float comScalar);

    Skateboard::SkateboardForce ToolKit_CalcSlideFriction(float time);

    Skateboard::SkateboardForce ToolKit_CalcPowerSlideForce();

    Skateboard::SkateboardForce Toolkit_CalcPumpForce();

    rw::math::vpu::Vector3 ToolKit_CalcStraightenOutTorque(float time);

    rw::math::vpu::Vector3 ToolKit_CalcHeadingTorque();

    rw::math::vpu::Vector3 Toolkit_ClampJumpVelocity(const rw::math::vpu::Vector3 &vel);

    float Toolkit_CalcLinearDrag();

    float Toolkit_CalcTruckDamping();

    float Toolkit_CalcSteeringTilt(float *pushScalar, float *dampedTurn);

    bool Toolkit_CalcCollisionForce(Skateboard::SkateboardForce *skateboardForce_outArg, rw::math::vpu::Vector3 *torque_outArg, rw::math::vpu::Vector3 *newVel_outArg);

    SkateboardJumpInfo Toolkit_CalcGroundJump();

    rw::math::vpu::Vector3 ToolKit_AntiFlipTorque();

private:
    rw::math::vpu::Vector3 ToolkitHelper_CalcSurfaceSideVelocity();

    Skateboard::SkateboardForce ToolkitHelper_CalcFootForce(float timeSinceLanding, float forwardDisplacement, float comScalar, float generalScalar);

    rw::math::vpu::Vector3 ToolKitHelper_CalcTorqueCorrection(float);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKATEBOARD_PHYSICSSKATEBOARD_H
