// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics body of the skateboard: deck, trucks and wheels as one RenderWare physics assembly,
/// with the drives that hold the parts together and the per-part collision state.

#ifndef PHYSICS_SKATEBOARD_PHYSICSSKATEBOARDBODY_H
#define PHYSICS_SKATEBOARD_PHYSICSSKATEBOARDBODY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/icommandreceiver.h"
#include "physics/physicsbody.h"
#include "physics/physicsutility.h"
#include "physics/skateboard/physicsskateboard.h"
#include "rw/collision/simplemappedarray.h"
#include "rw/physics/drivedynamics.h"
#include "rw/physics/driveframes.h"

namespace Sk8 {
class Command;
class Entity;
namespace Physics {

class Island;
class Skateboard;

} // namespace Physics

class SyncLog;

} // namespace Sk8

namespace rw {
namespace collision {

class AggregateVolume;
class Volume;

} // namespace collision

namespace physics {
class Assembly;
class AssemblyDefinition;
} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

/// The skateboard's physics body: the seven parts (four wheels, two trucks, the deck) with their
/// volumes, materials and drives (truck, wheel and hook drives), the collision state of each part
/// (CollisionInfo), and the commands it receives (ICommandReceiver).
class SkateboardBody : public Body, private Sk8::ICommandReceiver
{
public:
    enum SkateboardPart
    {
        WHEEL1 = 0,
        FIRST_PART = 0,
        WHEEL2 = 1,
        WHEEL3 = 2,
        WHEEL4 = 3,
        TRUCK_FRONT = 4,
        TRUCK_BACK = 5,
        DECK = 6,
        NUM_SKATEBOARD_PARTS = 7,
    };

    enum
    {
        NUM_SKATEBOARD_WHEELS = 4,
    };

    enum DeckPart
    {
        DECK_NOSE = 0,
        DECK_TAIL = 1,
        DECK_MIDDLE = 2,
        DECK_NUM_PARTS = 3,
    };

    /// What each part touches this step: contact normal, position, velocities and surface types per
    /// part, the average and last valid ground normal, the counts of parts and wheels in contact.
    struct CollisionInfo
    {
        rw::math::vpu::Vector3 averageGroundNormal;
        rw::math::vpu::Vector3 lastValidGroundNormal;
        rw::math::vpu::Vector3 contactNormal[7];
        rw::math::vpu::Vector3 contactPos[7];
        rw::math::vpu::Vector3 velocity[7];
        rw::math::vpu::Vector3 acceleration[7];
        rw::math::vpu::Vector3 relativeVelocity[7];
        rw::math::vpu::Vector3 maxContactVel;
        pegasus::tPhysicsSurfaceType physicsSurfaceType[7];
        pegasus::tAudioSurfaceType audioSurfaceType[7];
        pegasus::tSurfacePatternType surfacePatternType[7];
        pegasus::tPhysicsSurfaceType overallPhysicsSurfaceType;
        bool inContact[7];
        bool inContactWithStairs;
        bool inContactWithSkateboard;
        float maxContactSpeed;
        int numPartsInContact;
        int numWheelsInContact;
        float wheelHeightToGround;
        float upDownOpposingContactDelta;

        // 0x82D74AD0
        CollisionInfo()
            : numPartsInContact(0), numWheelsInContact(0)
        {
            Reset();
        }

        /**
          \brief Clears the contacts: no part in contact, ground normals and contact normals up (y axis),
                 contact positions, velocities and accelerations zero, surfaces undefined.
        */
        // 0x82D71728
        void Reset()
        {
            maxContactVel = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
            averageGroundNormal = rw::math::vpu::GetVector3_YAxis();
            lastValidGroundNormal = rw::math::vpu::GetVector3_YAxis();
            numPartsInContact = 0;
            maxContactSpeed = 0.0f;
            numWheelsInContact = 0;
            inContactWithStairs = false;
            inContactWithSkateboard = false;

            for (int part = 0; part < NUM_SKATEBOARD_PARTS; ++part)
            {
                // Indexed by part like the arrays, so parts 3 to 6 write past the vector's three
                // elements (the binary reads gSwizzleStoreConstants[part * 4], up to entry 24 of 16).
                maxContactVel[part] = 0.0f;
                inContact[part] = false;
                contactNormal[part] = rw::math::vpu::GetVector3_YAxis();
                contactPos[part] = rw::math::vpu::GetVector3_Zero();
                velocity[part] = rw::math::vpu::GetVector3_Zero();
                acceleration[part] = rw::math::vpu::GetVector3_Zero();
                wheelHeightToGround = 0.0f;
                upDownOpposingContactDelta = 0.0f;
                audioSurfaceType[part] = pegasus::eAudioSurfaceType_Undefined;
                physicsSurfaceType[part] = pegasus::ePhysicsSurfaceType_Undefined;
                surfacePatternType[part] = pegasus::eSurfacePatternType_None;
            }
        }

        void GetSyncLog(Sk8::SyncLog &log) const;
    };

    static const int MAX_SKATEBOARD_DRIVES = 6;      // COMDAT constants (.rdata), folded into their uses
    static const int MAX_SKATEBOARD_VOLUMES = 32;
    SkateboardBody::CollisionInfo mCollisionInfo;
private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    Skateboard *mSkateboard;
    Island *mPhysicsIsland;
    rw::physics::DriveFrames mDriveFrames;
    rw::physics::DriveDynamics mDriveDynamics;
    rw::physics::Drive *mDrive;
    rw::physics::Assembly *mHookAssembly;
    rw::physics::AssemblyDefinition *mHookAssemblyDefinition;
    rw::collision::SimpleMappedArray *mAggregate;
    int mNumDebugObjects;
    PhysicsUtility::PhysicsDebugObject mDebugObjects[32];
    int mDebugObjectIndexStart[7];
    int mDebugObjectIndexEnd[7];
    rw::physics::DriveFrames mTruckdriveframe[6];
    rw::physics::DriveDynamics mTruckdrivedynamics[6];
    rw::physics::DriveFrames mWheeldriveframe[4];
    rw::physics::DriveDynamics mWheeldrivedynamics;
    rw::physics::Drive *mTruckDrives[6];
    rw::physics::Drive *mWheelDrives[4];
    bool mHasWheelDrives;
    int mNumDrives;
    bool mForceTurn;
    float mTurnAngleFront;
    float mTurnAngleBack;
    float mSpeedDampingFactor;
    float mTimeSinceWheelsTouching;
    rw::collision::Volume *mVolumes[3];
    rw::math::vpu::Matrix44Affine mFrontTruckTransformLevel;
    rw::math::vpu::Matrix44Affine mBackTruckTransformLevel;
    rw::math::vpu::Matrix44Affine mFrontTruckTransform;
    rw::math::vpu::Matrix44Affine mBackTruckTransform;
    int mNumDeckPartVolumes[3];
    int mDeckPartVolIndex[3];
    bool mDeckCollisionEnabled[3];
    rw::physics::Material mWheelMaterial;
    rw::physics::Material mDeckMaterial;
    rw::physics::Material mTruckMaterial;
    rw::physics::Material mWheelGrindMaterial;
    rw::physics::Material mDeckGrindMaterial;
    rw::physics::Material mTruckGrindMaterial;
    rw::physics::Material mWipeoutMaterial;
    float mTimeFrontWheelsOnGround;
    float mTimeBackWheelsOnGround;
    float mAverageFrontWheelCompression;
    float mAverageBackWheelCompression;
    float mWheelDistFromDeck;

public:
    SkateboardBody(Skateboard *board, Sk8::Entity *owner, const rw::math::vpu::Matrix44Affine &mtx);

    virtual ~SkateboardBody();

    void TeleportReset(const rw::math::vpu::Matrix44Affine &mtx);

    void UpdatePostPhysics(float dt, const rw::math::vpu::Vector3 &upVector);

    void CalculateAverageWheelCompressions();

    bool IsBadData() const;

    void DoWheelLineTest(rw::math::vpu::Vector3 up);

    void Init();

    void SetTransform(const rw::math::vpu::Matrix44Affine &mtx);

    float GetMass() const;

    void ApplyLocalForce(const rw::math::vpu::Vector3 &force, const rw::math::vpu::Vector3 &pos);

    void ApplyLocalImpulse(const rw::math::vpu::Vector3 &force, const rw::math::vpu::Vector3 &pos);

    void TargetAngularDisplacement(const rw::math::vpu::Vector3 &ai);

    void ApplyAngularImpulseToDeck(const rw::math::vpu::Vector3 &ai);

    void ApplyAngularDisplacementToDeck(const rw::math::vpu::Vector3 &ai);

    void ApplyImpulse(const rw::math::vpu::Vector3 &force);

    void ApplyForce(const rw::math::vpu::Vector3 &force);

    rw::math::vpu::Vector3 GetVelocity() const;

    void SetVelocity(const rw::math::vpu::Vector3 &velocity);

    void SetDeckVelocity(const rw::math::vpu::Vector3 &velocity);

    void ZeroVelocitiesAndForces();

    void SetGrindMaterials();

    void SetStandardMaterials();

    void SetAngularDamping(float damping);

    void SetStandardAngularDamping();

    void ApplyWheelMaterial(const rw::physics::Material *material);

    void RestoreWheelMaterial();

    void SetStandard();

    void SetWipeout();

    void SetPartAngularDrag(SkateboardBody::SkateboardPart part, float drag);

    // 0x82D6E9F8
    Island *GetPhysicsIsland()
    {
        return mPhysicsIsland;
    }

    void DisableCollisionVolumes();

    void EnableCollisionVolumes();

    // 0x82D6EA08
    int GetNumberOfWheelsColliding() const
    {
        return mCollisionInfo.numWheelsInContact;
    }

    int GetNumberOfPartsColliding() const { return mCollisionInfo.numPartsInContact; }    // not in the binary: always inlined (Skeleton::UpdatePostPhysics_PostWipeoutCheck)

    // 0x82D71870
    rw::math::vpu::Vector3 GetAverageGroundNormal() const
    {
        return mCollisionInfo.averageGroundNormal;
    }

    // 0x82D71888
    rw::math::vpu::Vector3 GetLastValidGroundNormal() const
    {
        return mCollisionInfo.lastValidGroundNormal;
    }

    // 0x82DCFF78
    float GetDistToGround() const
    {
        return mCollisionInfo.wheelHeightToGround;
    }

    // 0x82DCFF88
    float GetOpposingDeckContactValue() const
    {
        return mCollisionInfo.upDownOpposingContactDelta;
    }

    // 0x82D6EA18
    float GetTimeSinceWheelsTouching()
    {
        return mTimeSinceWheelsTouching;
    }

    // 0x82D8C468
    float GetAverageFrontWheelCompression() const
    {
        return mAverageFrontWheelCompression;
    }

    // 0x82D8C478
    float GetAverageBackWheelCompression() const
    {
        return mAverageBackWheelCompression;
    }

    float GetWheelDistFromDeck() const;

    // 0x82DCFF98
    bool IsInContactWithOtherSkateboard() const
    {
        return mCollisionInfo.inContactWithSkateboard;
    }

    float GetMaxContactSpeed() const;

    // 0x82DD3F20
    rw::math::vpu::Vector3 GetMaxContactVel() const
    {
        return mCollisionInfo.maxContactVel;
    }

    float GetPartContactForce(SkateboardBody::SkateboardPart part) const;

    float GetPartSlideSpeed(SkateboardBody::SkateboardPart part) const;

    bool IsPartColliding(SkateboardBody::SkateboardPart part) const;

    rw::math::vpu::Matrix44Affine GetPartTransform(SkateboardBody::SkateboardPart part) const;

    void HookSetDriveTransform(const rw::math::vpu::Matrix44Affine &mtx);

    void HookEnableAngularDrive(float disp, float damp, float str);

    void HookDisableAngularDrive();

    void HookEnableLinearDrive();

    void HookDisableLinearDrive();

    void TargetTransformWithAngularDisplacement(const rw::math::vpu::Matrix44Affine &mtx);

    void SetTruckDamping(float factor);

    void SetForceTurnAngle(float turnAngle, bool frontWheelInContact, bool backWheelInContact);

    void SetForceTurnAngle(float turnAngle);

    void DisableForceTurnAngle();

    void DeckCollisionSetEnabled(bool enabled, SkateboardBody::DeckPart deckPart);

    // 0x82D6EA28
    const SkateboardBody::CollisionInfo &GetCollisionInfo()
    {
        return mCollisionInfo;
    }

    float GetDeckToWheelBase() const;

    // 0x82D8F820
    rw::math::vpu::Matrix44Affine GetTruckDeckTransformBack() const
    {
        return mBackTruckTransform;
    }

    // 0x82D8F868
    rw::math::vpu::Matrix44Affine GetTruckDeckTransformFront() const
    {
        return mFrontTruckTransform;
    }

    rw::math::vpu::Vector3 GetDeckAngularVelocity() const;

    rw::math::vpu::Vector3 GetVelocityOfPart(int part) const;

    rw::math::vpu::Vector3 GetPositionOfPart(int part) const;

    void SetVelocityOfPart(int part, const rw::math::vpu::Vector3 &vel);

    void SetDeckAngularVelocity(rw::math::vpu::Vector3 angVel);

    void DebugDraw();

    void GetSyncLog(Sk8::SyncLog &log) const;

    virtual bool IsOnGround() const;

    void CollideWithWorldOnly();

    void CollideNormally();

    void InitializeTransforms();

    static rw::collision::AggregateVolume *CreateTriangleDeckAggregateVolume();

private:
    virtual void OnCommand(const Sk8::Command &command);

    virtual unsigned int GetReceiverID() const;

    static void AddTriangle2(rw::collision::SimpleMappedArray *aggregate, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, int volumeIndex, float radius);

    void UpdatePostPhysics_ChoosePhysicsSurfaceType();

    void CreateTriangleDeck();

    void AddCapsule(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, int volumeIndex, float halfThickness);

    void AddTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, int volumeIndex, float radius);

    void AddBox(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, const rw::math::vpu::Vector3 &p4, int volumeIndex, float thickness, float radius);

    void CreateSimpleDeck();

    void CreateWheels();

    void CreateTrucks();

    void InitializeCullingTable();

    void CreateJoints();

    void CreateDrives();

    void CreateWheelDrives();

    void CreateHookDrive();

    void CreateDrivesWithOffset(float offset);

    void SetTruckDriveDynamics();

    void SetTruckDriveFrames();

    void CalcTruckTransforms();

    void SetDriveFrames(rw::physics::DriveFrames &driveFrame, const rw::math::vpu::Matrix44Affine &invParentMtx, const rw::math::vpu::Matrix44Affine &childMtx);

    void SetDriveFrames2(rw::physics::DriveFrames &driveFrame, const rw::math::vpu::Matrix44Affine &parentMtx, const rw::math::vpu::Matrix44Affine &childMtx);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SKATEBOARD_PHYSICSSKATEBOARDBODY_H
