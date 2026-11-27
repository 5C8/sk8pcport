// glue/ob_skateboard.h - the sk83 view of Skate 1's Skateboard / SkateboardBody (proxies; see glue/ob_skeleton.h for
// the rules). The decomp's view is src/port/inc/obshared/physics/skateboard/physicsskateboard.h (not included).
#pragma once

#include "rw/math/vpu.h"
#include "rw/physics/assembly.h"

namespace rw { namespace physics { class RigidBody; } }

namespace Sk8 {
namespace Physics {
class Skateboard;
class SkateboardBody;
}
namespace OB {
namespace Physics {

struct ProcessedPhysIn;

/// sk83 SkateboardBody (proxy of Skate 1's SkateboardBody).
class SkateboardBody
{
public:
    explicit SkateboardBody(::Sk8::Physics::SkateboardBody &s1);

    ::Sk8::Physics::SkateboardBody *mS1;

    /// sk83 +0x348 (6 = the board is stuck: hide it). Written by sk83's board collision update, which Skate 1 does not
    /// have: stays 0 in the mod.
    int mCollisionState;
    float &mWheelHeightToGround;                     // & Skate 1 mCollisionInfo.wheelHeightToGround
    int &mNumWheelsInContact;                        // & Skate 1 mCollisionInfo.numWheelsInContact (sk83: a byte)
    /// sk83 +0x368 bit 27 = board fully animated (sk83 board update; Skate 1 has none: stays 0).
    unsigned int mStateFlags;
    // the deck hook's linear drive = Skate 1 mDriveDynamics.LinearParams() (rw DriveDynamics::Params: spring /
    // displacement, damping, strength, type; sk83 +0x3C0..+0x3CC is the same Params block)
    float &mLinearDriveParam0;
    float &mLinearDriveParam1;
    float &mLinearDriveParam2;
    int &mLinearDriveMode;
    /// sk83 +0x3F0 / +0x400 (SkateboardController::UpdateGrip). Skate 1's board update does not read them.
    rw::math::vpu::Vector3 mGripDirection;
    float mGripCosAngle;
    /// RETAIL (default.xex TU): the second grip cone (deck -> centre of mass, body +0x400) and the mode byte (+0x414).
    rw::math::vpu::Vector3 mGripDirection2;
    unsigned char mGripMode;
    float &mTimeSinceWheelsTouching;                 // & Skate 1
    /// sk83 +0x2098: 0x40 grip active, 0x80 free (Skate::SetFree). No Skate 1 reader.
    unsigned char mControlFlags;

    void DisableCollisionVolumes();                 // 0x82EA6D50 -> Skate 1
    void EnableCollisionVolumes();                  // 0x82EA6DD0 -> Skate 1
    void HookDisableLinearDrive();                  // 0x82EA7AF0 -> Skate 1
    void SetVelocity(const rw::math::vpu::Vector3 &velocity);   // 0x82EA70D8 -> Skate 1
    void HookEnableAngularDriveSoft(float strength);            // 0x82EA7910 (listing)
    void HookEnableLinearDriveSoft(float strength);             // 0x82EA79F0 (listing)
    void SetUpFreeCollision();                                  // 0x82EA7818 (listing)
    void ApplyRightingTorque(const rw::math::vpu::Vector3 &torque);   // 0x82EB6808 (listing)
    rw::physics::Assembly *GetAssembly() const;
};

/// sk83 Skateboard (proxy of Skate 1's Skateboard).
class Skateboard
{
public:
    explicit Skateboard(::Sk8::Physics::Skateboard &s1);

    ::Sk8::Physics::Skateboard *mS1;

    SkateboardBody *GetSkateboardBody() { return mSkateboardBody; }   // vtable +0x04 in sk83

    SkateboardBody *mSkateboardBody;                                   // the player's SkateboardBody proxy
    /// sk83 +0x102 (Skate 2 offset): set by EnableBoardAnimation*, cleared by DisableBoardAnimation and TeleportReset.
    /// Skate 1 has no such member; H25 reads it (no strange-acceleration reset of an animated board), H26 clears it.
    bool mSkateboardAnimated;
    const ProcessedPhysIn *mProcessedPhysIn;                           // the player's sk83 PPI view (PORT-FIX, as Skeleton)

    /// sk83 inline (+0x530 &= ~0x40000000): Skate 1's ResetPushAbort (mAbortPush = 0, the same bit's role).
    void ResetPushAbort();

    rw::math::vpu::Matrix44Affine GetTransform() const;                 // 0x82EA6418 -> Skate 1
    rw::math::vpu::Vector3 GetDeckVelocity() const;                     // 0x82EA81B8 -> Skate 1
    rw::physics::RigidBody *GetDeckRigidBody();                         // 0x82EA7DB0 -> Skate 1 mDeckRigidBody
    void UpdateSteeringTilt(float tilt);                                // 0x82EABAC0 -> Skate 1
    void EnableAngularDriveOnly(float strength);                        // 0x82EAC6C8 (decomp)
    void EnableBoardAnimation();                                        // 0x82EABD30 (decomp)
    void EnableBoardAnimationSoft(float blend);                         // 0x82EABD78 (decomp)
    void DisableBoardAnimation();                                       // 0x82EABCF0 -> Skate 1
    void SetStandard();                                                 // 0x82EB5850 -> Skate 1
    void SetPosition(const rw::math::vpu::Vector3 &position);           // 0x82EB5D50 -> Skate 1
    void SetVelocity(const rw::math::vpu::Vector3 &velocity);           // 0x82EABB98 -> Skate 1
    void SetTargetOrientation(const rw::math::vpu::Matrix44Affine &orientation);   // 0x82EB30F8 (listing)
    void TargetPositionWithVelocity(const rw::math::vpu::Vector3 &position);       // 0x82EABC30 (decomp)
    void SetFree();                                                     // 0x82EB14E0 (decomp)
    void ApplyRightingTorque(const rw::math::vpu::Vector3 &torque);     // 0x82EB8078 (decomp)
    rw::math::vpu::Matrix44Affine ApplyBoardAnimation(bool held);       // 0x82EB5AC0 -> Skate 1
    void DebugOutput() {}                                               // 0x831F4B98 (empty in sk83_na_m)
    void UpdatePrePhysics();                                            // 0x82EB7E80 -> Skate 1
    void StoreForceDisplacement();                                      // 0x82EA6450 -> Skate 1
};

} // namespace Physics
} // namespace OB
} // namespace Sk8
