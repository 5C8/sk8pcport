// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skateboard's physics body: building the deck, truck and wheel parts with their volumes, joints
/// and drives, the per-part collision state after each step, materials, damping and the hook drive.

#include "physicsskateboardbody.h"

#include "physicsskateboard.h"
#include "command/commandmanager.h"
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/physics_reckoning.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "generated/attribsys/classes/physicsdeck.h"
#include "generated/attribsys/classes/physicstrucks.h"
#include "generated/attribsys/classes/physicswheels.h"
#include "physics/physicsisland.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/mappedarray.h"
#include "rw/collision/sphere.h"
#include "rw/collision/triangle.h"
#include "rw/core/bittable/bittable.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/contactspymethods.h"
#include "rw/physics/inertiautils.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/part.h"
#include "rw/physics/partdefinition.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"
#include "util/synclog.h"

#include <xboxmath.h>

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

#line 29
static cVarEnumRef kForcedWorldSurface("Physics_Surfaces", "kForcedWorldSurface", "World Surface", 0, "as detected, smooth, rough, slow, slippery, very slow, unrideable, doNotAlign", NULL);

#line 33
static cVarFloatRef kMinDPWithZToBeConsideredDeckEnd("Physics_Skateboard", "kMinDPWithZToBeConsideredDeckEnd", "DP Skateboard Contact", 0.92f, 0.0, 1.0, NULL);

#define COLLISIONINFO_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

#define COLLISIONINFO_SYNC_ARRAY(array) \
    for (int i = 0; i < NUM_SKATEBOARD_PARTS; ++i) \
    { \
        DoCRC(log, array[i]); \
        log.AddToken(MakeValueArrayToken(log, #array, array[i], i)); \
    }

/**
  \brief Logs the contact state for network synchronization checks.
  \param log  The sync log.
*/
// 0x82D82BD0
#line 38
void SkateboardBody::CollisionInfo::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "CollisionInfo", TableSyncToken::PUSH));

#line 42
    COLLISIONINFO_SYNC_VALUE(averageGroundNormal);
    COLLISIONINFO_SYNC_VALUE(numPartsInContact);
    COLLISIONINFO_SYNC_VALUE(numWheelsInContact);

#line 46
    COLLISIONINFO_SYNC_ARRAY(contactNormal);
    COLLISIONINFO_SYNC_ARRAY(contactPos);
    COLLISIONINFO_SYNC_ARRAY(velocity);
    COLLISIONINFO_SYNC_ARRAY(acceleration);
    COLLISIONINFO_SYNC_ARRAY(inContact);

#line 53
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef COLLISIONINFO_SYNC_ARRAY
#undef COLLISIONINFO_SYNC_VALUE

/**
  \brief Builds the board body at a transform in the owner's island: the parts, drives (wheel drives
         when UseWheelDrives), the hook drive, contact spies on every part, and registers for commands.
  \param board  The skateboard.
  \param owner  The entity that owns the board.
  \param mtx    The deck transform.
*/
// 0x82D8AA18
#line 77
SkateboardBody::SkateboardBody(Skateboard *board, Sk8::Entity *owner, const rw::math::vpu::Matrix44Affine &mtx)
    : Body("SkateBoard"), mSkateboard(board), mPhysicsIsland(&owner->GetPhysicsIsland()), mDrive(NULL), mHookAssembly(NULL), mAggregate(NULL), mNumDebugObjects(0), mHasWheelDrives(false), mNumDrives(0), mForceTurn(false), mTurnAngleFront(0.0f), mTurnAngleBack(0.0f), mSpeedDampingFactor(0.0f), mTimeSinceWheelsTouching(0.0f), mTimeFrontWheelsOnGround(0.0f), mTimeBackWheelsOnGround(0.0f), mAverageFrontWheelCompression(0.0f), mAverageBackWheelCompression(0.0f)
{
#line 82
    RegisterOwnerEntity(owner);

#line 86
    for (int deckPart = DECK_NOSE; deckPart < DECK_NUM_PARTS; ++deckPart)
    {
        mDeckCollisionEnabled[deckPart] = true;
        mDeckPartVolIndex[deckPart] = 0;
        mNumDeckPartVolumes[deckPart] = 0;
    }

#line 89
    Init();

#line 91
    mPhysicsIsland->AddBody(this, rw::physics::ACTIVE_BODY);

#line 93
    mPhysicsIsland->SyncCheckBody(this);

#line 99
    CalcTruckTransforms();

#line 101
    CreateDrives();

#line 103
    if (TheGlobalAttributeCollection::Get().physicswheels_default->UseWheelDrives())
    {
#line 105
        CreateWheelDrives();
    }

#line 109
    CreateHookDrive();

#line 111
    SetTransform(mtx);

    // Spy on every part's contacts (tagged with the part number).
#line 115
    unsigned int tag = 0;
    for (int part = FIRST_PART; part < NUM_SKATEBOARD_PARTS; ++part)
    {
#line 117
        mPhysicsIsland->RegisterSpyTarget(GetAssembly()->Part(part).GetBody(), this, tag++);
    }

#line 121
    Sk8::TheSimulation::Get().GetCommandManager().RegisterReceiver(this);
}

/// Removes the drives, the hook assembly and the body from the island and frees the hook's
/// definition, volume and assembly and the deck aggregate.
// 0x82D7C6B0
#line 130
SkateboardBody::~SkateboardBody()
{
#line 133
    Sk8::TheSimulation::Get().GetCommandManager().UnregisterReceiver(this);

#line 135
    rw::physics::Simulation &simulation = mPhysicsIsland->GetRWPhysicsWorld()->Simulation();

#line 138
    for (int drive = 0; drive < mNumDrives; ++drive)
    {
#line 140
        simulation.RemoveDrive(mTruckDrives[drive]);
    }

#line 143
    if (mHasWheelDrives)
    {
#line 145
        for (int wheel = 0; wheel < NUM_SKATEBOARD_WHEELS; ++wheel)
        {
#line 147
            simulation.RemoveDrive(mWheelDrives[wheel]);
        }
    }

#line 152
    simulation.RemoveDrive(mDrive);

#line 154
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);

#line 157
    XCORE_ASSERT(mHookAssembly);
    mPhysicsIsland->GetRWPhysicsWorld()->RemoveAssembly(*mHookAssembly);

#line 160
    RemoveFromIsland();

#line 163
    allocator.Free(rw::Resource(mHookAssemblyDefinition->PartDef(0).GetVolume()));

#line 167
    allocator.Free(rw::Resource(mHookAssemblyDefinition));

#line 170
    allocator.Free(rw::Resource(mHookAssembly));

#line 172
    mAggregate->Release();
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(rw::Resource(mAggregate));
}

/// Disables the collision of the three deck volumes.
// 0x82D72640
#line 177
void SkateboardBody::DisableCollisionVolumes()
{
#line 181
    mVolumes[DECK_NOSE]->SetEnabled(0);
    mVolumes[DECK_TAIL]->SetEnabled(0);
    mVolumes[DECK_MIDDLE]->SetEnabled(0);
}

/// Enables the collision of the three deck volumes.
// 0x82D72688
#line 185
void SkateboardBody::EnableCollisionVolumes()
{
#line 189
    mVolumes[DECK_NOSE]->SetEnabled(1);
    mVolumes[DECK_TAIL]->SetEnabled(1);
    mVolumes[DECK_MIDDLE]->SetEnabled(1);
}

/// Whether a part touched something this step.
// 0x82D6F1C8
#line 194
bool SkateboardBody::IsPartColliding(SkateboardBody::SkateboardPart part) const
{
    XCORE_ASSERT(part < NUM_SKATEBOARD_PARTS);
#line 198
    return mCollisionInfo.inContact[part];
}

/// The transform of a part's rigid body.
// 0x82D726D0
#line 201
rw::math::vpu::Matrix44Affine SkateboardBody::GetPartTransform(SkateboardBody::SkateboardPart part) const
{
    XCORE_ASSERT(part < NUM_SKATEBOARD_PARTS);
    return GetAssembly()->Part(part).GetBodyTransform();
}

/// A part's contact force: its acceleration along its contact normal scaled to [0, 1] (0 without a
/// contact).
// 0x82D72748
#line 212
float SkateboardBody::GetPartContactForce(SkateboardBody::SkateboardPart part) const
{
    XCORE_ASSERT(part < NUM_SKATEBOARD_PARTS);
    if (!mCollisionInfo.inContact[part])
    {
        return 0.0f;
    }

#line 221
    return rw::math::fpu::Clamp(static_cast<float>(rw::math::vpu::Abs(rw::math::vpu::Dot(mCollisionInfo.acceleration[part], mCollisionInfo.contactNormal[part]))) * 0.00125f, 0.0f, 1.0f);
}

/// A part's slide speed: the speed of its velocity relative to the contact, across the contact
/// normal (0 without a contact).
// 0x82D72850
#line 228
float SkateboardBody::GetPartSlideSpeed(SkateboardBody::SkateboardPart part) const
{
    XCORE_ASSERT(part < NUM_SKATEBOARD_PARTS);
#line 232
    if (!mCollisionInfo.inContact[part])
    {
        return 0.0f;
    }

#line 234
    const rw::math::vpu::Vector3 relativeVelocity = mCollisionInfo.relativeVelocity[part];
    const rw::math::vpu::Vector3 contactNormal = mCollisionInfo.contactNormal[part];
#line 238
    return rw::math::vpu::Magnitude(relativeVelocity - contactNormal * rw::math::vpu::Dot(contactNormal, relativeVelocity));
}

/// The sum of the parts' masses.
// 0x82D72978
#line 248
float SkateboardBody::GetMass() const
{
#line 251
    float mass = 0.0f;
    for (unsigned int part = 0; part < GetAssembly()->GetNumParts(); ++part)
    {
#line 252
        mass += 1.0f / GetAssembly()->Part(part).GetBody()->GetInverseMass();
    }

#line 254
    return mass;
}

/**
  \brief Applies a force to the deck at a point, both in deck space.
  \param force  The force.
  \param pos    The point.
*/
// 0x82D83390
#line 261
void SkateboardBody::ApplyLocalForce(const rw::math::vpu::Vector3 &force, const rw::math::vpu::Vector3 &pos)
{
#line 263
    GetAssembly()->Part(DECK).GetBody()->AddLocalForce(force, rw::physics::BODY_SPACE, pos, rw::physics::BODY_SPACE);
}

/**
  \brief Applies an impulse to the deck at a point, both in deck space.
  \param force  The impulse.
  \param pos    The point.
*/
// 0x82D83828
#line 271
void SkateboardBody::ApplyLocalImpulse(const rw::math::vpu::Vector3 &force, const rw::math::vpu::Vector3 &pos)
{
    GetAssembly()->Part(DECK).GetBody()->AddLocalImpulse(force, rw::physics::BODY_SPACE, pos, rw::physics::BODY_SPACE);
}

/**
  \brief Turns the deck by an angular displacement, less what it already turns about that axis (none
         when it already turns past it; all of it when it turns the other way).
  \param ai  The angular displacement.
*/
// 0x82D83C10
#line 285
void SkateboardBody::TargetAngularDisplacement(const rw::math::vpu::Vector3 &ai)
{
#line 287
    const rw::math::vpu::Vector3 angularDisplacement = GetAssembly()->Part(DECK).GetBody()->GetAngularDisplacement();
#line 290
    const rw::math::vpu::Vector3 axis = Math::NormalizeSafe(ai);
#line 294
    const rw::math::vpu::Vector3 current = axis * rw::math::vpu::Dot(axis, angularDisplacement);
#line 298
    rw::math::vpu::Vector3 remaining = ai - current;
    if (0.0f > rw::math::vpu::Dot(remaining, ai))
    {
        remaining = rw::math::vpu::GetVector3_Zero();
    }

#line 301
    const rw::math::vpu::Vector3 &displacement = 0.0f > rw::math::vpu::Dot(current, ai) ? ai : remaining;
#line 303
    GetAssembly()->Part(DECK).GetBody()->AddAngularDisplacement(displacement, rw::physics::WORLD_SPACE);
}

/// Applies an angular impulse (world space) to the deck.
// 0x82D7CA48
#line 307
void SkateboardBody::ApplyAngularImpulseToDeck(const rw::math::vpu::Vector3 &ai)
{
    GetAssembly()->Part(DECK).GetBody()->AddAngularImpulse(ai, rw::physics::WORLD_SPACE);
}

/// Applies an angular displacement (world space) to the deck.
// 0x82D83E68
#line 312
void SkateboardBody::ApplyAngularDisplacementToDeck(const rw::math::vpu::Vector3 &ai)
{
    GetAssembly()->Part(DECK).GetBody()->AddAngularDisplacement(ai, rw::physics::WORLD_SPACE);
}

/// Applies an impulse (world space) to the deck.
// 0x82D83FB0
#line 323
void SkateboardBody::ApplyImpulse(const rw::math::vpu::Vector3 &force)
{
    GetAssembly()->Part(DECK).GetBody()->AddImpulse(force, rw::physics::WORLD_SPACE);
}

/// Applies a force (world space) to the deck.
// 0x82D84118
#line 332
void SkateboardBody::ApplyForce(const rw::math::vpu::Vector3 &force)
{
    GetAssembly()->Part(DECK).GetBody()->AddForce(force, rw::physics::WORLD_SPACE);
}

/// The deck's velocity.
// 0x82D72A38
#line 337
rw::math::vpu::Vector3 SkateboardBody::GetVelocity() const
{
    return GetAssembly()->Part(DECK).GetBody()->GetVelocity();
}

/// Sets the velocity of every part.
// 0x82D72AC0
#line 342
void SkateboardBody::SetVelocity(const rw::math::vpu::Vector3 &velocity)
{
    for (unsigned int part = 0; part < GetAssembly()->GetNumParts(); ++part)
    {
#line 345
        GetAssembly()->Part(part).GetBody()->SetVelocity(velocity);
    }
}

/// Sets the deck's velocity.
// 0x82D72B70
#line 348
void SkateboardBody::SetDeckVelocity(const rw::math::vpu::Vector3 &velocity)
{
    GetAssembly()->Part(DECK).GetBody()->SetVelocity(velocity);
}

/// Stops every part and clears its accumulated forces.
// 0x82D72C08
#line 354
void SkateboardBody::ZeroVelocitiesAndForces()
{
#line 358
    const rw::math::vpu::Vector3 zero = rw::math::vpu::GetVector3_Zero();
    for (unsigned int part = 0; part < GetAssembly()->GetNumParts(); ++part)
    {
#line 363
        rw::physics::RigidBody *rigidBody = GetAssembly()->Part(part).GetBody();
        rigidBody->SetVelocity(zero);
        rigidBody->SetAngularVelocity(zero);
        rigidBody->ResetForces();
    }
}

/**
  \brief Line tests down the up vector from each wheel (0.2 long): the shortest distance to the ground
         becomes wheelHeightToGround (0.2 when nothing is hit).
  \param up  The up vector.
*/
// 0x82D8A430
#line 371
void SkateboardBody::DoWheelLineTest(rw::math::vpu::Vector3 up)
{
#line 375
    PROFILE_FUNCTION();

#line 383
    mCollisionInfo.wheelHeightToGround = 0.2f;
    for (int wheel = WHEEL1; wheel <= WHEEL4; ++wheel)
    {
#line 386
        const rw::math::vpu::Matrix44Affine wheelTransform = GetAssembly()->Part(wheel).GetTransform();
#line 387
        const float testLength = 0.2f;
#line 389
        const rw::math::vpu::Vector3 start = wheelTransform.GetW();
        const rw::math::vpu::Vector3 end = start - up * testLength;
        const rw::collision::VolumeLineSegIntersectResult *result = mPhysicsIsland->LineCollisionTestCached(GetAssembly(), start, end, 0.0f);
#line 391
        if (result != NULL)
        {
#line 393
            const float heightToGround = result->lineParam * 0.2f;
            mCollisionInfo.wheelHeightToGround = heightToGround < mCollisionInfo.wheelHeightToGround ? heightToGround : mCollisionInfo.wheelHeightToGround;
        }
    }
#line 403
}

/// Whether the deck transform holds a NaN (printed).
// 0x82D7CC50
#line 406
bool SkateboardBody::IsBadData() const
{
    if (!rw::math::vpu::IsValid(GetPosition(DECK)))
    {
#line 410
        XCORE_PRINT("Physics", "SkateboardBody Pos is NAN\n");
        return true;
    }

#line 414
    return false;
}

/**
  \brief After the physics step: rebuilds the collision state from the island's contacts (per part the
         most upward contact normal, its position, relative velocity and surface; the most vertical
         normal; the deck's spread of contact normals along the up vector; contacts with another
         skateboard's deck end), the part velocities and accelerations, stairs, the surface type, the
         contact counts, the average ground normal (from the wheels near the most vertical normal, else
         from the deck and trucks, else up), the time since the wheels touched and the truck drives.
  \param dt        The step time.
  \param upVector  The up vector.
*/
// 0x82D84318
#line 423
void SkateboardBody::UpdatePostPhysics(float dt, const rw::math::vpu::Vector3 &upVector)
{
#line 425
    XCORE_ASSERT(dt>0.0f);

#line 427
    GetAssembly()->Activate();

#line 429
    CalculateAverageWheelCompressions();

#line 431
    const eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &collisions = mPhysicsIsland->GetCollisions(this);

#line 435
    for (int part = FIRST_PART; part < NUM_SKATEBOARD_PARTS; ++part)
    {
#line 439
        mCollisionInfo.inContact[part] = false;
        mCollisionInfo.maxContactSpeed = 0.0f;
        mCollisionInfo.maxContactVel = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

#line 442
        for (int debugObject = mDebugObjectIndexStart[part]; debugObject < mDebugObjectIndexEnd[part]; ++debugObject)
        {
#line 444
            mDebugObjects[debugObject].SetColor(xcore::tRGBA(0.1f, 0.1f, 0.2f, 1.0f));
        }
    }

#line 454
    mCollisionInfo.inContactWithSkateboard = false;

#line 457
    int mostVerticalNormal = -1;
    float minDeckUpDot = 1.0f;
    float mostVerticalY = -2.0f;
    float maxDeckUpDot = -1.0f;
    for (eastl::fixed_vector<ContactInfo,16,1,eastl::allocator>::const_iterator it = collisions.begin(); it != collisions.end(); ++it)
    {
#line 474
        const ContactInfo contactInfo = *it;
        const unsigned int part = contactInfo.tag;
        if (part == DECK)
        {
            // The spread of the deck's contact normals along the up vector (opposing contacts).
            const float upDot = rw::math::vpu::Dot(contactInfo.normal, upVector);
            minDeckUpDot = rw::math::fpu::Min(minDeckUpDot, upDot);
            maxDeckUpDot = rw::math::fpu::Max(maxDeckUpDot, upDot);
        }

#line 475
        const float contactSpeed = -rw::math::vpu::Dot(contactInfo.normal, mCollisionInfo.velocity[part]);
        if (contactSpeed > mCollisionInfo.maxContactSpeed)
        {
#line 478
            mCollisionInfo.maxContactSpeed = contactSpeed;
            mCollisionInfo.maxContactVel = contactInfo.normal * -contactSpeed;
        }

#line 482
        if (contactInfo.pBodyOther != NULL && contactInfo.pBodyOther->GetAssembly()->GetGroup() == GR_SKATEBOARD)
        {
            // Another skateboard: only a contact near our deck's ends counts.
#line 488
            const rw::math::vpu::Matrix44Affine deckTransform = GetAssembly()->Part(DECK).GetBodyTransform();
#line 491
            const rw::math::vpu::Vector3 toContact = contactInfo.pos - deckTransform.GetW();
            const rw::math::vpu::Vector3 toContactDir = Math::NormalizeSafe(toContact - deckTransform.GetY() * rw::math::vpu::Dot(deckTransform.GetY(), toContact));
#line 496
            const float dp = rw::math::vpu::Abs(rw::math::vpu::Dot(toContactDir, deckTransform.GetZ()));
#line 499
            if (dp > kMinDPWithZToBeConsideredDeckEnd)
            {
                XCORE_PRINT("Physics", "Hit End of skateboard dp=%f\n", dp);
                mCollisionInfo.inContactWithSkateboard = true;
            }
            else
            {
#line 503
                XCORE_PRINT("Physics", "Hit Side of skateboard - ignore contact dp=%f\n", dp);
            }
        }

        // Each part keeps its most upward contactInfo.
#line 512
        if (!mCollisionInfo.inContact[part] || contactInfo.normal.GetY() > mCollisionInfo.contactNormal[part].GetY())
        {
#line 527
            mCollisionInfo.contactNormal[part] = contactInfo.normal;
            mCollisionInfo.contactPos[part] = contactInfo.pos;
            mCollisionInfo.relativeVelocity[part] = contactInfo.relativeVel;
#line 529
            // The surface ID packs the audio surface (bits 0-6), physics surface (bits 7-11) and
            // surface pattern (bits 12-15).
            mCollisionInfo.audioSurfaceType[part] = static_cast<pegasus::tAudioSurfaceType>(contactInfo.surfaceID & 0x7F);
            mCollisionInfo.physicsSurfaceType[part] = static_cast<pegasus::tPhysicsSurfaceType>((static_cast<unsigned short>(contactInfo.surfaceID) >> 7) & 0x1F);
            mCollisionInfo.surfacePatternType[part] = static_cast<pegasus::tSurfacePatternType>(static_cast<unsigned short>(contactInfo.surfaceID) >> 12);
        }

#line 532
        if (mCollisionInfo.contactNormal[part].GetY() > mostVerticalY)
        {
#line 535
            mostVerticalNormal = part;
            mostVerticalY = mCollisionInfo.contactNormal[part].GetY();
        }

#line 541
        mCollisionInfo.inContact[part] = true;
        for (int debugObject = mDebugObjectIndexStart[part]; debugObject < mDebugObjectIndexEnd[part]; ++debugObject)
        {
#line 543
            mDebugObjects[debugObject].SetColor(xcore::tRGBA(0.6f, 0.6f, 0.6f, 1.0f));
        }
    }

#line 574
    mCollisionInfo.upDownOpposingContactDelta = rw::math::fpu::Max(maxDeckUpDot - minDeckUpDot, 0.0f);
    mCollisionInfo.inContactWithStairs = false;
    const float invDt = 1.0f / dt;
    for (int part = FIRST_PART; part < NUM_SKATEBOARD_PARTS; ++part)
    {
#line 557
        const rw::math::vpu::Vector3 velocity = GetVelocityOfPart(part);
        mCollisionInfo.acceleration[part] = velocity - mCollisionInfo.velocity[part];
#line 558
        mCollisionInfo.acceleration[part] *= invDt;
        mCollisionInfo.velocity[part] = velocity;
#line 560
        if (mCollisionInfo.inContact[part] && mCollisionInfo.physicsSurfaceType[part] == pegasus::ePhysicsSurfaceType_Stair)
        {
#line 562
            mCollisionInfo.inContactWithStairs = true;
        }
    }

#line 568
    UpdatePostPhysics_ChoosePhysicsSurfaceType();

#line 572
    int numPartsInContact = 0;
    for (int part = FIRST_PART; part < NUM_SKATEBOARD_PARTS; ++part)
    {
#line 576
        if (mCollisionInfo.inContact[part])
        {
            ++numPartsInContact;
        }
    }

#line 583
    rw::math::vpu::Vector3 groundNormalSum(0.0f, 0.0f, 0.0f);
#line 588
    mCollisionInfo.numPartsInContact = numPartsInContact;
    int numWheelsInContact = 0;
    const float cosMaxAngle = rw::math::vpu::Cos(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physics_reckoning_default->MaxAllowedGroundNormalFromUp()) * rw::math::fpu::DEGREES_TO_RADIANS);
#line 590
    for (int wheel = WHEEL1; wheel <= WHEEL4; ++wheel)
    {
#line 594
        float angularDrag = 0.006f;
        if (mCollisionInfo.inContact[wheel])
        {
#line 596
            angularDrag = 0.0f;
            SK8_MOD_offboard(angularDrag = ::Mods::OffBoard::FreeBoardWheelDrag(*mSkateboard, angularDrag);)  // MOD(offboard) H41
            ++numWheelsInContact;
#line 599
            rwASSERT(mostVerticalNormal >= 0);
#line 602
            if (rw::math::vpu::Dot(mCollisionInfo.contactNormal[wheel], upVector) > cosMaxAngle)
            {
                // Only wheels whose normal is near the most vertical contact normal count.
#line 604
                if (Math::AngleBetweenVectors(mCollisionInfo.contactNormal[mostVerticalNormal], mCollisionInfo.contactNormal[wheel]) < rw::math::fpu::QUARTER_PI)
                {
#line 606
                    groundNormalSum += mCollisionInfo.contactNormal[wheel];
                }
            }
        }

#line 610
        GetAssembly()->Part(wheel).GetBody()->GetInertia()->SetAngularDrag(angularDrag);
    }

#line 616
    mCollisionInfo.numWheelsInContact = numWheelsInContact;
    if (numWheelsInContact > 0 && rw::math::vpu::MagnitudeSquared(groundNormalSum) > rw::math::fpu::SMALL_FLOAT)
    {
#line 619
        mCollisionInfo.averageGroundNormal = rw::math::vpu::Normalize(groundNormalSum);
        mCollisionInfo.lastValidGroundNormal = mCollisionInfo.averageGroundNormal;
    }
    else
    {
        // No wheel on the ground: the deck and truck contacts.
#line 623
        rw::math::vpu::Vector3 partNormalSum = rw::math::vpu::GetVector3_Zero();
#line 625
        if (mCollisionInfo.inContact[DECK])
        {
            partNormalSum += mCollisionInfo.contactNormal[DECK];
        }
#line 626
        if (mCollisionInfo.inContact[TRUCK_FRONT])
        {
            partNormalSum += mCollisionInfo.contactNormal[TRUCK_FRONT];
        }
#line 627
        if (mCollisionInfo.inContact[TRUCK_BACK])
        {
            partNormalSum += mCollisionInfo.contactNormal[TRUCK_BACK];
        }

#line 629
        const float partNormalLength = rw::math::vpu::Magnitude(partNormalSum);
#line 633
        if (partNormalLength > 0.01f)
        {
            mCollisionInfo.averageGroundNormal = partNormalSum / rw::math::vpu::VecFloat(partNormalLength);
        }
        else
        {
#line 637
            mCollisionInfo.averageGroundNormal = rw::math::vpu::GetVector3_YAxis();
        }
    }

#line 642
    mTimeSinceWheelsTouching = mCollisionInfo.numWheelsInContact != 0 ? 0.0f : mTimeSinceWheelsTouching + dt;

#line 644
    SetTruckDriveDynamics();
#line 645
    SetTruckDriveFrames();
}

/**
  \brief The overall physics surface: the surface most wheels touch (on a tie the first in enum order),
         unless kForcedWorldSurface forces one.
*/
// 0x82D72D58
#line 650
void SkateboardBody::UpdatePostPhysics_ChoosePhysicsSurfaceType()
{
#line 666
    int numWheelsOnSurface[11] = { 0 };

#line 673
    if (mCollisionInfo.inContact[WHEEL1])
    {
#line 675
        ++numWheelsOnSurface[mCollisionInfo.physicsSurfaceType[WHEEL1]];
    }

#line 678
    if (mCollisionInfo.inContact[WHEEL2])
    {
#line 680
        ++numWheelsOnSurface[mCollisionInfo.physicsSurfaceType[WHEEL2]];
    }

#line 683
    if (mCollisionInfo.inContact[WHEEL3])
    {
#line 685
        ++numWheelsOnSurface[mCollisionInfo.physicsSurfaceType[WHEEL3]];
    }

#line 688
    if (mCollisionInfo.inContact[WHEEL4])
    {
#line 690
        ++numWheelsOnSurface[mCollisionInfo.physicsSurfaceType[WHEEL4]];
    }

#line 701
    int mostWheels = 0;
    pegasus::tPhysicsSurfaceType surfaceType = pegasus::ePhysicsSurfaceType_Smooth;
    for (int type = pegasus::ePhysicsSurfaceType_Smooth; type < pegasus::kPhysicsSurfaceTypeCount; ++type)
    {
#line 704
        if (numWheelsOnSurface[type] > mostWheels)
        {
            mostWheels = numWheelsOnSurface[type];
            surfaceType = static_cast<pegasus::tPhysicsSurfaceType>(type);
        }
    }

#line 709
    if (kForcedWorldSurface != pegasus::ePhysicsSurfaceType_Undefined)
    {
#line 712
        mCollisionInfo.overallPhysicsSurfaceType = static_cast<pegasus::tPhysicsSurfaceType>(static_cast<int>(kForcedWorldSurface));
    }
    else
    {
        mCollisionInfo.overallPhysicsSurfaceType = surfaceType;
    }
}

/// The average compression of the front and of the back wheel pairs: their height in deck space
/// less the wheels' rest distance from the deck.
// 0x82D72F30
#line 722
void SkateboardBody::CalculateAverageWheelCompressions()
{
#line 725
    const rw::math::vpu::Matrix44Affine invDeckTransform = rw::math::vpu::Inverse(GetAssembly()->Part(DECK).GetBodyTransform());
#line 728
    const rw::math::vpu::Vector3 wheel1Pos = GetAssembly()->Part(WHEEL1).GetBodyTransform().GetW();
    const rw::math::vpu::Vector3 wheel2Pos = GetAssembly()->Part(WHEEL2).GetBodyTransform().GetW();
    const rw::math::vpu::Vector3 wheel3Pos = GetAssembly()->Part(WHEEL3).GetBodyTransform().GetW();
    const rw::math::vpu::Vector3 wheel4Pos = GetAssembly()->Part(WHEEL4).GetBodyTransform().GetW();

#line 738
    const rw::math::vpu::VecFloat frontHeight = rw::math::vpu::TransformPoint(wheel1Pos, invDeckTransform).GetY() + rw::math::vpu::TransformPoint(wheel2Pos, invDeckTransform).GetY();
    const rw::math::vpu::VecFloat backHeight = rw::math::vpu::TransformPoint(wheel3Pos, invDeckTransform).GetY() + rw::math::vpu::TransformPoint(wheel4Pos, invDeckTransform).GetY();
#line 739
    mAverageFrontWheelCompression = 0.5f * frontHeight - mWheelDistFromDeck;
    mAverageBackWheelCompression = 0.5f * backHeight - mWheelDistFromDeck;
}

/// The deck's angular velocity.
// 0x82D73220
#line 748
rw::math::vpu::Vector3 SkateboardBody::GetDeckAngularVelocity() const
{
    return GetAssembly()->Part(DECK).GetBody()->GetAngularVelocity();
}

/// Sets the deck's angular velocity.
// 0x82D732A8
#line 754
void SkateboardBody::SetDeckAngularVelocity(rw::math::vpu::Vector3 angVel)
{
    GetAssembly()->Part(DECK).GetBody()->SetAngularVelocity(angVel);
}

/// A part's velocity.
// 0x82D73340
#line 761
rw::math::vpu::Vector3 SkateboardBody::GetVelocityOfPart(int part) const
{
    XCORE_ASSERT((part >= 0)&&(part <=NUM_SKATEBOARD_PARTS));
    return GetAssembly()->Part(part).GetBody()->GetVelocity();
}

/// Sets a part's velocity.
// 0x82D733F0
#line 768
void SkateboardBody::SetVelocityOfPart(int part, const rw::math::vpu::Vector3 &vel)
{
    XCORE_ASSERT((part >= 0)&&(part <=NUM_SKATEBOARD_PARTS));
    GetAssembly()->Part(part).GetBody()->SetVelocity(vel);
}

/// A part's centre of mass.
// 0x82D734A8
#line 775
rw::math::vpu::Vector3 SkateboardBody::GetPositionOfPart(int part) const
{
    XCORE_ASSERT((part >= 0)&&(part <=NUM_SKATEBOARD_PARTS));
    return GetAssembly()->Part(part).GetBody()->GetPosition();
}

/// Debug draw: the enabled deck volumes, then the wheel and truck volumes.
// 0x82D73530
#line 786
void SkateboardBody::DebugDraw()
{
#line 793
    const rw::math::vpu::Matrix44Affine deckTransform = GetAssembly()->Part(DECK).GetTransform();
#line 796
    unsigned short volumeIndex = 0;
    for (int debugObject = mDebugObjectIndexStart[DECK]; debugObject < mDebugObjectIndexEnd[DECK]; ++debugObject)
    {
#line 798
        if (mAggregate->GetVolume(volumeIndex++)->GetFlags() & rw::collision::VOLUMEFLAG_ISENABLED)
        {
#line 800
            mDebugObjects[debugObject].Draw(deckTransform);
        }
    }

#line 804
    for (int part = FIRST_PART; part < DECK; ++part)
    {
#line 806
        const rw::math::vpu::Matrix44Affine partTransform = GetAssembly()->Part(part).GetTransform();
#line 808
        for (int debugObject = mDebugObjectIndexStart[part]; debugObject < mDebugObjectIndexEnd[part]; ++debugObject)
        {
#line 810
            mDebugObjects[debugObject].Draw(partTransform);
        }
    }
}

/// The attribute collection "default" (Attrib::StringToKey("default")).
#define SKATEBOARDBODY_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/**
  \brief Builds the assembly: the definition (seven parts; six joints when DebugHaveJoints), the
         wheels, trucks and triangle deck, the joints, the collision culling table, the assembly
         itself (skateboard group) at its initial transforms, and the materials.
*/
// 0x82D891C0
#line 823
void SkateboardBody::Init()
{
#line 825
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
#line 831
    const unsigned int numJoints = TheGlobalAttributeCollection::Get().physicstrucks_default->DebugHaveJoints() ? MAX_SKATEBOARD_DRIVES : 0;
    const rw::ResourceDescriptor definitionDescriptor = rw::physics::AssemblyDefinition::GetResourceDescriptor(NUM_SKATEBOARD_PARTS, numJoints, 0);
#line 832
    const rw::Resource definitionResource = allocator.Allocate(definitionDescriptor);
#line 833
    SetAssemblyDefinition(rw::physics::AssemblyDefinition::Initialize(definitionResource, NUM_SKATEBOARD_PARTS, numJoints, 0));

    // Read and never used (the binary still builds and destroys it).
    Attrib::Gen::animation animAttribs(SKATEBOARDBODY_COLLECTION_DEFAULT, 0);

#line 865
    mWheelDistFromDeck = TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos();
    CreateWheels();
    CreateTrucks();
    CreateTriangleDeck();
    if (numJoints > 0)
    {
        CreateJoints();
    }

    InitializeCullingTable();

    const rw::ResourceDescriptor assemblyDescriptor = rw::physics::Assembly::GetResourceDescriptor(GetAssemblyDefinition()->GetNumParts(), GetAssemblyDefinition()->GetNumJoints(), GetAssemblyDefinition()->GetNumDrives());
    const rw::Resource assemblyResource = allocator.Allocate(assemblyDescriptor);
    SetAssembly(rw::physics::Assembly::Initialize(assemblyResource, *GetAssemblyDefinition()));
    InitializeTransforms();
    GetAssembly()->SetGroup(GR_SKATEBOARD);

#line 882
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
    const Attrib::Gen::physicswheels *wheelAttributes = attributes.physicswheels_default;
    const Attrib::Gen::physicsdeck *deckAttributes = attributes.physicsdeck_default;
    const Attrib::Gen::physicstrucks *truckAttributes = attributes.physicstrucks_default;
    const Attrib::Gen::physics_wipeout *wipeoutAttributes = attributes.physics_wipeout_default;
    mWheelMaterial.SetRestitution(wheelAttributes->WheelRestitution());
#line 883
    mWheelMaterial.SetFriction(wheelAttributes->WheelStaticFriction(), wheelAttributes->WheelDynamicFriction());

#line 885
    mDeckMaterial.SetRestitution(deckAttributes->DeckRestitution());
#line 886
    mDeckMaterial.SetFriction(deckAttributes->DeckStaticFriction(), deckAttributes->DeckDynamicFriction());

#line 888
    mTruckMaterial.SetRestitution(truckAttributes->TruckRestitution());
#line 889
    mTruckMaterial.SetFriction(truckAttributes->TruckStaticFriction(), truckAttributes->TruckDynamicFriction());

#line 891
    mWipeoutMaterial.SetRestitution(wipeoutAttributes->SkateboardRestitution());
#line 892
    mWipeoutMaterial.SetFriction(wipeoutAttributes->SkateboardFriction(), wipeoutAttributes->SkateboardFriction());

    // Grinding parts slide without friction or bounce.
#line 894
    mWheelGrindMaterial.SetRestitution(0.0f);
#line 895
    mWheelGrindMaterial.SetFriction(0.0f, 0.0f);

#line 897
    mDeckGrindMaterial.SetRestitution(0.0f);
#line 898
    mDeckGrindMaterial.SetFriction(0.0f, 0.0f);

#line 900
    mTruckGrindMaterial.SetRestitution(0.0f);
#line 901
    mTruckGrindMaterial.SetFriction(0.0f, 0.0f);
#line 903
}

/// Puts the grind materials (no friction, no bounce) on all parts.
// 0x82D73798
#line 909
void SkateboardBody::SetGrindMaterials()
{
    GetAssembly()->Part(DECK).SetMaterial(&mDeckGrindMaterial);
    GetAssembly()->Part(WHEEL1).SetMaterial(&mWheelGrindMaterial);
    GetAssembly()->Part(WHEEL2).SetMaterial(&mWheelGrindMaterial);
    GetAssembly()->Part(WHEEL3).SetMaterial(&mWheelGrindMaterial);
    GetAssembly()->Part(WHEEL4).SetMaterial(&mWheelGrindMaterial);
    GetAssembly()->Part(TRUCK_FRONT).SetMaterial(&mTruckGrindMaterial);
    GetAssembly()->Part(TRUCK_BACK).SetMaterial(&mTruckGrindMaterial);
}

/// Puts the standard materials on all parts.
// 0x82D73858
#line 923
void SkateboardBody::SetStandardMaterials()
{
    GetAssembly()->Part(DECK).SetMaterial(&mDeckMaterial);
    GetAssembly()->Part(WHEEL1).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(WHEEL2).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(WHEEL3).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(WHEEL4).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(TRUCK_FRONT).SetMaterial(&mTruckMaterial);
    GetAssembly()->Part(TRUCK_BACK).SetMaterial(&mTruckMaterial);
}

/// Wipeout: no deck angular drag, the wipeout material on all parts.
// 0x82D7CCF0
#line 935
void SkateboardBody::SetWipeout()
{
    GetAssembly()->Part(DECK).GetBody()->GetInertia()->SetAngularDrag(0.0f);

#line 938
    GetAssembly()->Part(DECK).SetMaterial(&mWipeoutMaterial);
    GetAssembly()->Part(WHEEL1).SetMaterial(&mWipeoutMaterial);
    GetAssembly()->Part(WHEEL2).SetMaterial(&mWipeoutMaterial);
    GetAssembly()->Part(WHEEL3).SetMaterial(&mWipeoutMaterial);
    GetAssembly()->Part(WHEEL4).SetMaterial(&mWipeoutMaterial);
    GetAssembly()->Part(TRUCK_FRONT).SetMaterial(&mWipeoutMaterial);
    GetAssembly()->Part(TRUCK_BACK).SetMaterial(&mWipeoutMaterial);
}

/// The standard deck angular damping and materials.
// 0x82D85058
#line 948
void SkateboardBody::SetStandard()
{
    SetStandardAngularDamping();
    SetStandardMaterials();
}

/// Puts a material on the four wheels.
// 0x82D73918
#line 957
void SkateboardBody::ApplyWheelMaterial(const rw::physics::Material *material)
{
    GetAssembly()->Part(WHEEL1).SetMaterial(material);
    GetAssembly()->Part(WHEEL2).SetMaterial(material);
    GetAssembly()->Part(WHEEL3).SetMaterial(material);
    GetAssembly()->Part(WHEEL4).SetMaterial(material);
}

/// Puts the standard wheel material back on the four wheels.
// 0x82D739B0
#line 968
void SkateboardBody::RestoreWheelMaterial()
{
    GetAssembly()->Part(WHEEL1).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(WHEEL2).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(WHEEL3).SetMaterial(&mWheelMaterial);
    GetAssembly()->Part(WHEEL4).SetMaterial(&mWheelMaterial);
}

/// The deck's angular drag back to DeckAngularDrag.
// 0x82D7CDE8
#line 979
void SkateboardBody::SetStandardAngularDamping()
{
    const float angularDrag = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckAngularDrag();
#line 981
    GetAssembly()->Part(DECK).GetBody()->GetInertia()->SetAngularDrag(angularDrag);
}

/// Sets the deck's angular drag.
// 0x82D73A48
#line 985
void SkateboardBody::SetAngularDamping(float damping)
{
    GetAssembly()->Part(DECK).GetBody()->GetInertia()->SetAngularDrag(damping);
}

/// Sets a part's angular drag.
// 0x82D73AA0
#line 991
void SkateboardBody::SetPartAngularDrag(SkateboardBody::SkateboardPart part, float drag)
{
    GetAssembly()->Part(part).GetBody()->GetInertia()->SetAngularDrag(drag);
}

/**
  \brief Enables or disables the collision of one deck part's volumes in the deck aggregate (the nose
         and tail volumes are every other one from their first; the middle ones the first ones).
  \param enabled   Enable or disable.
  \param deckPart  The deck part.
*/
// 0x82D73AF0
#line 1001
void SkateboardBody::DeckCollisionSetEnabled(bool enabled, SkateboardBody::DeckPart deckPart)
{
#line 1006
    int volumeIndex = 0;
    int volumeEnd = 0;
    if (mDeckCollisionEnabled[deckPart] == enabled)
    {
        return;
    }

#line 1017
    int step = 1;
    switch (deckPart)
    {
    case DECK_NOSE:
#line 1022
        volumeIndex = mDeckPartVolIndex[DECK_NOSE];
#line 1024
        step = 2;
        volumeEnd = volumeIndex + mNumDeckPartVolumes[DECK_NOSE] * 2;
        break;

    case DECK_TAIL:
#line 1030
        volumeIndex = mDeckPartVolIndex[DECK_TAIL];
#line 1032
        step = 2;
        volumeEnd = volumeIndex + mNumDeckPartVolumes[DECK_TAIL] * 2;
        break;

    case DECK_MIDDLE:
#line 1038
        volumeIndex = 0;
        volumeEnd = mNumDeckPartVolumes[DECK_MIDDLE];
        break;

    default:
#line 1043
        XCORE_ASSERT(0);
        break;
    }

#line 1047
    for (; volumeIndex < volumeEnd; volumeIndex += step)
    {
#line 1049
        mAggregate->GetVolume(static_cast<unsigned short>(volumeIndex))->SetEnabled(enabled);
    }

#line 1054
    mDeckCollisionEnabled[deckPart] = enabled;
    SetDirty();
}

/// Elements of the (sin, cos, 0, 0) vectors rw::math::vpu::SinCos returns.
enum
{
    kSin = 0,
    kCos = 1
};

/**
  \brief Builds the deck's collision: a box for the middle with a capsule along each side, and at
         each end a fan of triangles over a half ellipse tilted by that end's angle, all in a simple
         mapped array behind an aggregate volume that becomes the deck part's volume; then the deck
         part's material, drag and mass. The tail triangles are the odd volumes from 3, the nose
         triangles the even ones from 4 (DeckCollisionSetEnabled relies on it).
*/
// 0x82D850A0
#line 1064
void SkateboardBody::CreateTriangleDeck()
{
#line 1067
    rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
#line 1069
    mDebugObjectIndexStart[DECK] = mNumDebugObjects;
#line 1071
    const Attrib::Gen::physicsdeck *deckAttributes = TheGlobalAttributeCollection::Get().physicsdeck_default;

#line 1093
    const float halfWidth = deckAttributes->DeckWidth() * 0.5f;
    const float halfLength = deckAttributes->DeckMidLength() * 0.5f;
    const float halfThickness = deckAttributes->DeckThickness() * 0.5f;
    mDebugObjects[mNumDebugObjects++].SetBox(rw::math::vpu::Vector3(halfWidth, halfThickness, halfLength));

    const int numEndCapsules = deckAttributes->DeckEndCapsules();
    // Both ends use DeckBackEndSize (DeckFrontEndSize is never read): shipped as is, kept.
    const float endSize = deckAttributes->DeckBackEndSize();

    mNumDeckPartVolumes[DECK_NOSE] = numEndCapsules;
    mNumDeckPartVolumes[DECK_TAIL] = numEndCapsules;
    mNumDeckPartVolumes[DECK_MIDDLE] = 3;
    mDeckPartVolIndex[DECK_NOSE] = 4;
    mDeckPartVolIndex[DECK_TAIL] = 3;
    mDeckPartVolIndex[DECK_MIDDLE] = 0;

#line 1097
    unsigned int numDeckVolumes = 0;
    for (int deckPart = 0; deckPart < DECK_NUM_PARTS; ++deckPart)
    {
        numDeckVolumes += mNumDeckPartVolumes[deckPart];
    }

#line 1107
    const rw::ResourceDescriptor aggdesc = rw::collision::SimpleMappedArray::GetResourceDescriptor(numDeckVolumes);
#line 1108
    const rw::Resource resource = resourceAllocator.Allocate(aggdesc);
#line 1109
    rw::collision::SimpleMappedArray *aggregate = rw::collision::SimpleMappedArray::Initialize(resource, numDeckVolumes);
#line 1117
    mAggregate = aggregate;

    // The middle: a box whose rounding radius makes up most of the thickness.
    const float boxRadius = halfThickness * 0.9f;
    rw::collision::BoxVolume *box = rw::collision::BoxVolume::Initialize(rw::Resource(mAggregate->GetVolume(0)), halfWidth - boxRadius, halfThickness - boxRadius, halfLength - boxRadius);
#line 1118
    box->SetRadius(boxRadius);
#line 1119
    box->SetEnabled(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckEnableDeckVolumeCollisions());

    // Built and never used.
#line 1122
    const rw::math::vpu::Matrix44Affine unusedRotation = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));

    // The capsules along both sides of the middle.
#line 1130
    AddCapsule(rw::math::vpu::Vector3(halfWidth - halfThickness, 0.0f, halfLength), rw::math::vpu::Vector3(halfWidth - halfThickness, 0.0f, -halfLength), 1, halfThickness);
#line 1131
    AddCapsule(rw::math::vpu::Vector3(halfThickness - halfWidth, 0.0f, halfLength), rw::math::vpu::Vector3(halfThickness - halfWidth, 0.0f, -halfLength), 2, halfThickness);

    // (sin, cos) of the angle swept so far round each end, and of each end's tilt.
#line 1136
    rw::math::vpu::Vector4 tailSweep = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(0.0f));
#line 1137
    rw::math::vpu::Vector4 noseSweep = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(0.0f));
#line 1140
    const Attrib::Gen::physicsdeck *endAttributes = TheGlobalAttributeCollection::Get().physicsdeck_default;
    rw::math::vpu::Vector4 noseTilt = rw::math::vpu::SinCos(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(endAttributes->DeckFrontEndAngle())));
#line 1141
    rw::math::vpu::Vector4 tailTilt = rw::math::vpu::SinCos(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(endAttributes->DeckBackEndAngle())));

#line 1148
    const rw::math::vpu::Vector3 tailMidPoint(0.0f, 0.0f, -halfLength);
    const rw::math::vpu::Vector3 noseMidPoint(0.0f, 0.0f, halfLength);

    const float sweepWidth = halfWidth - halfThickness;
    const float sweepLength = endSize - halfThickness;
    unsigned short volumeIndex = 3;
#line 1208
    for (int step = 0; step < numEndCapsules; ++step)
    {
        // Tail: the triangle from the tail mid point to the last and the next point of a half
        // ellipse (half width by end size, less the rounding), tilted down by the tail angle.
        {
#line 1209
            const float angle = static_cast<float>(step + 1) * -rw::math::fpu::PI / static_cast<float>(numEndCapsules);
            const rw::math::vpu::Vector4 nextTailSweep = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(angle));
            const float x1 = tailSweep[kCos] * sweepWidth;
            const float along1 = tailSweep[kSin] * sweepLength;
            const float y1 = tailTilt[kSin] * -along1;
            const float z1 = along1 * tailTilt[kCos].GetFloat();
            const float x2 = nextTailSweep[kCos] * sweepWidth;
            const float along2 = nextTailSweep[kSin] * sweepLength;
            const float y2 = tailTilt[kSin] * -along2;
            const float z2 = along2 * tailTilt[kCos].GetFloat();
            const rw::math::vpu::Vector3 p1(x1, y1, z1 - halfLength);
            const rw::math::vpu::Vector3 p2(x2, y2, z2 - halfLength);
            AddTriangle(tailMidPoint, p1, p2, volumeIndex++, halfThickness);
            tailSweep = nextTailSweep;
        }

        // Nose: the same the other way round, tilted by the nose angle.
        {
#line 1211
            const float angle = static_cast<float>(step + 1) * rw::math::fpu::PI / static_cast<float>(numEndCapsules);
            const rw::math::vpu::Vector4 nextNoseSweep = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(angle));
#line 1231
            const float x1 = noseSweep[kCos] * sweepWidth;
            const float along1 = noseSweep[kSin] * sweepLength;
            const float y1 = noseTilt[kSin] * along1;
            const float z1 = along1 * noseTilt[kCos].GetFloat();
            const float x2 = nextNoseSweep[kCos] * sweepWidth;
            const float along2 = nextNoseSweep[kSin] * sweepLength;
            const float y2 = noseTilt[kSin] * along2;
            const float z2 = along2 * noseTilt[kCos].GetFloat();
            const rw::math::vpu::Vector3 p1(x1, y1, z1 + halfLength);
            const rw::math::vpu::Vector3 p2(x2, y2, z2 + halfLength);
            AddTriangle(noseMidPoint, p1, p2, volumeIndex++, halfThickness);
#line 1234
            noseSweep = nextNoseSweep;
        }
    }

#line 1241
    XCORE_ASSERT(volumeIndex == numDeckVolumes);

#line 1245
    mAggregate->Update();

#line 1250
    const rw::ResourceDescriptor desc = rw::collision::AggregateVolume::GetResourceDescriptor(mAggregate);
#line 1251
    const rw::Resource resourceVol = resourceAllocator.Allocate(desc);
#line 1258
    rw::collision::AggregateVolume *deckVolume = rw::collision::AggregateVolume::Initialize(resourceVol, mAggregate);
    mVolumes[0] = deckVolume;
    GetAssemblyDefinition()->PartDef(DECK).SetVolume(deckVolume);
#line 1259
    GetAssemblyDefinition()->PartDef(DECK).Material().SetFriction(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckStaticFriction(), TheGlobalAttributeCollection::Get().physicsdeck_default->DeckDynamicFriction());
#line 1260
    GetAssemblyDefinition()->PartDef(DECK).Material().SetRestitution(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckRestitution());
#line 1262
    GetAssemblyDefinition()->PartDef(DECK).Inertia().SetAngularDrag(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckAngularDrag());
#line 1264
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
    rw::physics::ComputeMassProperties(GetAssemblyDefinition()->PartDef(DECK), attributes.physicsdeck_default->DeckMass() * attributes.physics_world_default->SkateboardMassFactor(), 1.0f, NULL);
#line 1286
    const rw::math::vpu::Matrix44Affine identity = rw::math::vpu::GetMatrix44Affine_Identity();
    GetAssemblyDefinition()->PartDef(DECK).SetInverseBodyLTM(&identity);
#line 1291
    mDebugObjectIndexEnd[DECK] = mNumDebugObjects;
}

/**
  \brief Builds a stand-alone deck volume like CreateTriangleDeck's (box, then the tail and nose
         triangle fans; no side capsules) in a new simple mapped array, for callers outside the body.
  \return  The aggregate volume.
*/
// 0x82D86100
#line 1298
rw::collision::AggregateVolume *SkateboardBody::CreateTriangleDeckAggregateVolume()
{
#line 1300
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
#line 1302
    const Attrib::Gen::physicsdeck *deckAttributes = TheGlobalAttributeCollection::Get().physicsdeck_default;

#line 1322
    const int numEndCapsules = deckAttributes->DeckEndCapsules();
    const float endSize = deckAttributes->DeckBackEndSize();
    const float halfWidth = deckAttributes->DeckWidth() * 0.5f;
    const float halfLength = deckAttributes->DeckMidLength() * 0.5f;
    const float halfThickness = deckAttributes->DeckThickness() * 0.5f;
    const unsigned int numDeckVolumes = numEndCapsules * 2 + 1;
    const rw::ResourceDescriptor aggdesc = rw::collision::SimpleMappedArray::GetResourceDescriptor(numDeckVolumes);
#line 1323
    const rw::Resource resource = allocator.Allocate(aggdesc);
#line 1324
    rw::collision::SimpleMappedArray *aggregate = rw::collision::SimpleMappedArray::Initialize(resource, numDeckVolumes);

#line 1332
    const float boxRadius = halfThickness * 0.9f;
    rw::collision::BoxVolume *box = rw::collision::BoxVolume::Initialize(rw::Resource(aggregate->GetVolume(0)), halfWidth - boxRadius, halfThickness - boxRadius, halfLength - boxRadius);
#line 1333
    box->SetRadius(boxRadius);
#line 1334
    box->SetEnabled(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckEnableDeckVolumeCollisions());

    unsigned short volumeIndex = 1;

    // Built and never used.
#line 1337
    const rw::math::vpu::Matrix44Affine rotY = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));

    // Tail: as in CreateTriangleDeck. sincosXZLast is the (sin, cos) swept so far, sincosYZ the tilt.
#line 1350
    rw::math::vpu::Vector4 sincosXZLast = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(0.0f));
#line 1353
    rw::math::vpu::Vector4 sincosYZ = rw::math::vpu::SinCos(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckBackEndAngle())));
#line 1356
    const rw::math::vpu::Vector3 tailMidPoint(0.0f, 0.0f, -halfLength);

    const float sweepWidth = halfWidth - halfThickness;
    const float sweepLength = endSize - halfThickness;
#line 1358
    for (int step = 0; step < numEndCapsules; ++step)
    {
#line 1374
        const float angle = static_cast<float>(step + 1) * -rw::math::fpu::PI / static_cast<float>(numEndCapsules);
        const rw::math::vpu::Vector4 sincosXZ = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(angle));
        const float x1 = sincosXZLast[kCos] * sweepWidth;
        const float along1 = sincosXZLast[kSin] * sweepLength;
        const float y1 = sincosYZ[kSin] * -along1;
        const float z1 = along1 * sincosYZ[kCos].GetFloat();
        const float x2 = sincosXZ[kCos] * sweepWidth;
        const float along2 = sincosXZ[kSin] * sweepLength;
        const float y2 = sincosYZ[kSin] * -along2;
        const float z2 = along2 * sincosYZ[kCos].GetFloat();
        const rw::math::vpu::Vector3 p1(x1, y1, z1 - halfLength);
        const rw::math::vpu::Vector3 p2(x2, y2, z2 - halfLength);
#line 1395
        AddTriangle2(aggregate, tailMidPoint, p1, p2, volumeIndex, halfThickness);
#line 1398
        ++volumeIndex;
        sincosXZLast = sincosXZ;
    }

    // Nose.
#line 1408
    sincosXZLast = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(0.0f));
#line 1411
    sincosYZ = rw::math::vpu::SinCos(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckFrontEndAngle())));
#line 1415
    const rw::math::vpu::Vector3 noseMidPoint(0.0f, 0.0f, halfLength);
#line 1430
    for (int step = 0; step < numEndCapsules; ++step)
    {
#line 1431
        const float angle = static_cast<float>(step + 1) * rw::math::fpu::PI / static_cast<float>(numEndCapsules);
        const rw::math::vpu::Vector4 sincosXZ = rw::math::vpu::SinCos(rw::math::vpu::VecFloat(angle));
        const float x1 = sincosXZLast[kCos] * sweepWidth;
#line 1453
        const float along1 = sincosXZLast[kSin] * sweepLength;
        const float y1 = sincosYZ[kSin] * along1;
        const float z1 = along1 * sincosYZ[kCos].GetFloat();
        const float x2 = sincosXZ[kCos] * sweepWidth;
        const float along2 = sincosXZ[kSin] * sweepLength;
        const float y2 = sincosYZ[kSin] * along2;
        const float z2 = along2 * sincosYZ[kCos].GetFloat();
        const rw::math::vpu::Vector3 p1(x1, y1, z1 + halfLength);
        const rw::math::vpu::Vector3 p2(x2, y2, z2 + halfLength);
        AddTriangle2(aggregate, noseMidPoint, p1, p2, volumeIndex, halfThickness);
#line 1456
        ++volumeIndex;
        sincosXZLast = sincosXZ;
    }

#line 1462
    XCORE_ASSERT(volumeIndex == numDeckVolumes);

#line 1466
    aggregate->Update();

#line 1472
    const rw::ResourceDescriptor desc = rw::collision::AggregateVolume::GetResourceDescriptor(aggregate);
#line 1473
    const rw::Resource resourceVol = allocator.Allocate(desc);
#line 1474
    return rw::collision::AggregateVolume::Initialize(resourceVol, aggregate);
}

/**
  \brief Makes a volume of an aggregate a triangle (static version of AddTriangle, no debug object).
  \param aggregate    The simple mapped array.
  \param p1           First corner.
  \param p2           Second corner.
  \param p3           Third corner.
  \param volumeIndex  The volume to set.
  \param radius       The rounding radius.
*/
// 0x82D7CEA0
#line 1482
void SkateboardBody::AddTriangle2(rw::collision::SimpleMappedArray *aggregate, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, int volumeIndex, float radius)
{
#line 1484
    rw::collision::TriangleVolume *triangle = rw::collision::TriangleVolume::Initialize(rw::Resource(aggregate->GetVolume(static_cast<unsigned short>(volumeIndex))), p1, p2, p3);
#line 1485
    triangle->SetEnabled(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckEnableDeckVolumeCollisions());
#line 1486
    triangle->SetRadius(radius);
}

/**
  \brief Makes a deck volume a box over the quad p1 p2 p3 p4 (p1 to p2 its x side, p1 to p4 its z
         side) with the given thickness, and adds its debug box.
  \param p1           First corner.
  \param p2           Second corner (along x from p1).
  \param p3           Third corner.
  \param p4           Fourth corner (along z from p1).
  \param volumeIndex  The volume to set.
  \param thickness    The box's thickness (y).
  \param radius       The rounding radius.
*/
// 0x82D7CFB0
#line 1490
void SkateboardBody::AddBox(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, const rw::math::vpu::Vector3 &p4, int volumeIndex, float thickness, float radius)
{
#line 1502
    const rw::math::vpu::Vector3 centre = (p1 + p2 + p3 + p4) * 0.25f;
    const rw::math::vpu::Vector3 x = p2 - p1;
    const rw::math::vpu::Vector3 z = p4 - p1;
#line 1506
    const float halfX = rw::math::vpu::Magnitude(x) * 0.5f;
    const float halfY = thickness * 0.5f;
    const float halfZ = rw::math::vpu::Magnitude(z) * 0.5f;
    rw::math::vpu::Vector3 xAxis = Math::NormalizeSafe(x);
#line 1507
    const rw::math::vpu::Vector3 zAxis = Math::NormalizeSafe(z);
#line 1509
    const rw::math::vpu::Vector3 yAxis = Math::NormalizeSafe(rw::math::vpu::Cross(zAxis, xAxis));
#line 1512
    xAxis = Math::NormalizeSafe(rw::math::vpu::Cross(yAxis, zAxis));

#line 1515
    rw::collision::BoxVolume *box = rw::collision::BoxVolume::Initialize(rw::Resource(mAggregate->GetVolume(static_cast<unsigned short>(volumeIndex))), halfX, halfY, halfZ);
#line 1516
    box->SetEnabled(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckEnableDeckVolumeCollisions());
#line 1518
    box->SetRadius(radius);
#line 1530
    rw::math::vpu::Matrix44Affine &boxTransform = *box->GetRelativeTransform();
    boxTransform.xAxis = xAxis;
    boxTransform.yAxis = yAxis;
    boxTransform.zAxis = zAxis;
    boxTransform.wAxis = centre;
#line 1531
    mDebugObjects[mNumDebugObjects].SetOffset(*box->GetRelativeTransform());
    mDebugObjects[mNumDebugObjects++].SetBox(rw::math::vpu::Vector3(halfX + radius, halfY + radius, halfZ + radius));
}

/**
  \brief Makes a deck volume a triangle (edge contacts culled at two edges, its first vertex
         disabled) and adds its debug triangle.
  \param p1           First corner.
  \param p2           Second corner.
  \param p3           Third corner.
  \param volumeIndex  The volume to set.
  \param radius       The rounding radius.
*/
// 0x82D7D448
#line 1536
void SkateboardBody::AddTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, int volumeIndex, float radius)
{
#line 1538
    rw::collision::TriangleVolume *triangle = rw::collision::TriangleVolume::Initialize(rw::Resource(mAggregate->GetVolume(static_cast<unsigned short>(volumeIndex))), p1, p2, p3);
#line 1539
    triangle->SetEnabled(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckEnableDeckVolumeCollisions());
#line 1540
    triangle->SetRadius(radius);
#line 1550
    triangle->SetEdgeCos(1.0f, triangle->GetEdgeCos(1), 1.0f);
    triangle->SetFlags(triangle->GetFlags() | rw::collision::VOLUMEFLAG_TRIANGLEVERT0DISABLE);
    mDebugObjects[mNumDebugObjects++].SetTriangle(p1, p2, p3, radius);
}

/**
  \brief Makes a deck volume a capsule from p1 to p2 and adds its debug capsule.
  \param p1             One end.
  \param p2             The other end.
  \param volumeIndex    The volume to set.
  \param halfThickness  The capsule radius.
*/
// 0x82D7D5E8
#line 1554
void SkateboardBody::AddCapsule(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, int volumeIndex, float halfThickness)
{
#line 1556
    rw::collision::CapsuleVolume *capsule = PhysicsUtility::InitializeCapsule(rw::Resource(mAggregate->GetVolume(static_cast<unsigned short>(volumeIndex))), p1, p2, halfThickness);
#line 1557
    capsule->SetEnabled(TheGlobalAttributeCollection::Get().physicsdeck_default->DeckEnableEndVolumeCollisions());
#line 1562
    mDebugObjects[mNumDebugObjects].SetOffset(*capsule->GetRelativeTransform());
#line 1563
    mDebugObjects[mNumDebugObjects++].SetCapsule(rw::math::vpu::Magnitude(p1 - p2) * 0.5f, halfThickness);
}

/**
  \brief Builds the trucks: one capsule volume (scaled from the wheel radius and spacing) shared by
         both truck parts, their materials and masses, and a debug capsule for each.
*/
// 0x82D86DC0
#line 1570
void SkateboardBody::CreateTrucks()
{
#line 1572
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
#line 1583
    const float radius = attributes.physicswheels_default->WheelRadius() * attributes.physicstrucks_default->RadiusScalar() * 0.5f;
    const float halfHeight = attributes.physicswheels_default->WheelXDist() * attributes.physicstrucks_default->HalfHeightScalar() * 0.5f;
    const rw::ResourceDescriptor desc = rw::collision::CapsuleVolume::GetResourceDescriptor(radius, halfHeight);
#line 1584
    const rw::Resource resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(desc);
#line 1585
    rw::collision::CapsuleVolume *truckVolume = rw::collision::CapsuleVolume::Initialize(resource, radius, halfHeight);
#line 1586
    mVolumes[1] = truckVolume;
#line 1588
    truckVolume->SetEnabled(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckEnableVolumeCollisions());

#line 1595
    GetAssemblyDefinition()->PartDef(TRUCK_FRONT).SetVolume(truckVolume);
#line 1596
    GetAssemblyDefinition()->PartDef(TRUCK_FRONT).Material().SetFriction(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckStaticFriction(), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckDynamicFriction());
#line 1597
    GetAssemblyDefinition()->PartDef(TRUCK_FRONT).Material().SetRestitution(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckRestitution());

#line 1600
    GetAssemblyDefinition()->PartDef(TRUCK_BACK).SetVolume(truckVolume);
#line 1601
    GetAssemblyDefinition()->PartDef(TRUCK_BACK).Material().SetFriction(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckStaticFriction(), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckDynamicFriction());
#line 1602
    GetAssemblyDefinition()->PartDef(TRUCK_BACK).Material().SetRestitution(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckRestitution());

#line 1604
    rw::physics::ComputeMassProperties(GetAssemblyDefinition()->PartDef(TRUCK_FRONT), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckMass() * TheGlobalAttributeCollection::Get().physics_world_default->SkateboardMassFactor(), 1.0f, NULL);
#line 1605
    rw::physics::ComputeMassProperties(GetAssemblyDefinition()->PartDef(TRUCK_BACK), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckMass() * TheGlobalAttributeCollection::Get().physics_world_default->SkateboardMassFactor(), 1.0f, NULL);

#line 1615
    mDebugObjectIndexStart[TRUCK_FRONT] = mNumDebugObjects;
    mDebugObjects[mNumDebugObjects++].SetCapsule(halfHeight, radius);
    mDebugObjectIndexEnd[TRUCK_FRONT] = mNumDebugObjects;
    mDebugObjectIndexStart[TRUCK_BACK] = mNumDebugObjects;
    mDebugObjects[mNumDebugObjects++].SetCapsule(halfHeight, radius);
#line 1616
    mDebugObjectIndexEnd[TRUCK_BACK] = mNumDebugObjects;
}

/**
  \brief Builds the wheels: one volume shared by the four wheel parts (a capsule when
         WheelCapsuleLength is positive, else a sphere) in the wheel collision group, their
         materials (static friction at least the dynamic one), angular limits and masses, and a
         debug sphere for each.
*/
// 0x82D87260
#line 1625
void SkateboardBody::CreateWheels()
{
#line 1627
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    rw::collision::Volume *wheelVolume;

#line 1632
    if (TheGlobalAttributeCollection::Get().physicswheels_default->WheelCapsuleLength() > 0.0f)
    {
#line 1635
        const rw::ResourceDescriptor desc = rw::collision::CapsuleVolume::GetResourceDescriptor(0.0f, 0.0f);
#line 1636
        const rw::Resource resource = allocator.Allocate(desc);
#line 1637
        wheelVolume = rw::collision::CapsuleVolume::Initialize(resource, TheGlobalAttributeCollection::Get().physicswheels_default->WheelRadius(), TheGlobalAttributeCollection::Get().physicswheels_default->WheelCapsuleLength() * 0.5f);
    }
    else
    {
#line 1642
        const rw::ResourceDescriptor desc = rw::collision::SphereVolume::GetResourceDescriptor(0.0f);
#line 1643
        const rw::Resource resource = allocator.Allocate(desc);
#line 1644
        wheelVolume = rw::collision::SphereVolume::Initialize(resource, TheGlobalAttributeCollection::Get().physicswheels_default->WheelRadius());
    }

#line 1647
    wheelVolume->SetGroup(PRIMCOLL_SKATEBOARD_WHEELS);
#line 1648
    mVolumes[2] = wheelVolume;

#line 1652
    const Attrib::Gen::physicswheels *wheelAttributes = TheGlobalAttributeCollection::Get().physicswheels_default;
    const float dynamicFriction = wheelAttributes->WheelDynamicFriction();
#line 1653
    float staticFriction = wheelAttributes->WheelStaticFriction();
#line 1654
    if (staticFriction < dynamicFriction)
    {
        staticFriction = dynamicFriction;
    }

#line 1658
    for (unsigned int wheel = WHEEL1; wheel <= WHEEL4; ++wheel)
    {
#line 1661
        GetAssemblyDefinition()->PartDef(wheel).SetVolume(wheelVolume);
#line 1662
        GetAssemblyDefinition()->PartDef(wheel).Material().SetFriction(staticFriction, dynamicFriction);
#line 1664
        GetAssemblyDefinition()->PartDef(wheel).Inertia().SetMaxAngularDisplacement(1000.0f);
#line 1668
        GetAssemblyDefinition()->PartDef(wheel).Material().SetRestitution(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRestitution());
#line 1669
        rw::physics::ComputeMassProperties(GetAssemblyDefinition()->PartDef(wheel), TheGlobalAttributeCollection::Get().physicswheels_default->WheelMass() * TheGlobalAttributeCollection::Get().physics_world_default->SkateboardMassFactor(), 1.0f, NULL);
#line 1671
        mDebugObjectIndexStart[wheel] = mNumDebugObjects;
#line 1672
        mDebugObjects[mNumDebugObjects++].SetSphere(TheGlobalAttributeCollection::Get().physicswheels_default->WheelRadius());
#line 1673
        mDebugObjectIndexEnd[wheel] = mNumDebugObjects;
    }
}

/**
  \brief Places the parts at their rest transforms: the deck at the origin, the wheels at
         (+-WheelXDist, TruckYPos) at the front and back truck positions along z, and the trucks
         (turned a quarter turn about y) at those positions on the centre line.
*/
// 0x82D87668
#line 1684
void SkateboardBody::InitializeTransforms()
{
#line 1689
    GetAssembly()->Part(DECK).SetTransform(rw::math::vpu::GetMatrix44Affine_Identity());

#line 1692
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
#line 1700
    const float frontZ = attributes.physicsdeck_default->DeckMidLength() * 0.5f + attributes.physicstrucks_default->TruckZPosFront();
    const float backZ = -attributes.physicstrucks_default->TruckZPosBack() - attributes.physicsdeck_default->DeckMidLength() * 0.5f;
    rw::math::vpu::Matrix44Affine wheelTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    wheelTransform.wAxis = rw::math::vpu::Vector3(-attributes.physicswheels_default->WheelXDist(), attributes.physicstrucks_default->TruckYPos(), frontZ);
    GetAssembly()->Part(WHEEL1).SetTransform(wheelTransform);
#line 1703
    wheelTransform.wAxis = rw::math::vpu::Vector3(TheGlobalAttributeCollection::Get().physicswheels_default->WheelXDist(), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), frontZ);
    GetAssembly()->Part(WHEEL2).SetTransform(wheelTransform);
#line 1706
    wheelTransform.wAxis = rw::math::vpu::Vector3(-TheGlobalAttributeCollection::Get().physicswheels_default->WheelXDist(), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), backZ);
    GetAssembly()->Part(WHEEL3).SetTransform(wheelTransform);
#line 1709
    wheelTransform.wAxis = rw::math::vpu::Vector3(TheGlobalAttributeCollection::Get().physicswheels_default->WheelXDist(), TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), backZ);
    GetAssembly()->Part(WHEEL4).SetTransform(wheelTransform);

#line 1714
    rw::math::vpu::Matrix44Affine truckTransform = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));
#line 1716
    truckTransform.wAxis = rw::math::vpu::Vector3(0.0f, TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), frontZ);
    GetAssembly()->Part(TRUCK_FRONT).SetTransform(truckTransform);
#line 1719
    truckTransform.wAxis = rw::math::vpu::Vector3(0.0f, TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), backZ);
    GetAssembly()->Part(TRUCK_BACK).SetTransform(truckTransform);
}

#line 1727
static cVarFloatRef kOrthonalTolerance("Physics_ATEST", "kOrthonalTolerance", "Orthogonal Tolerance", 0.01f, 0.0, 1.0, NULL);

/**
  \brief Moves the whole board so the deck is at mtx (orthonormalized): every other part keeps its
         transform relative to the deck. The hook follows to mtx.
  \param mtx  The new deck transform (must be a rotation within kOrthonalTolerance).
*/
// 0x82D895B8
#line 1735
void SkateboardBody::SetTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
#line 1738
    XCORE_ASSERT(Math::IsOrthogonalRotation(mtx, Math::VecFloat(kOrthonalTolerance)));

#line 1743
    const rw::math::vpu::Matrix44Affine deckTransform = GetAssembly()->Part(DECK).GetTransform();
#line 1744
    const rw::math::vpu::Matrix44Affine inverseDeckTransform = rw::math::vpu::Inverse(deckTransform);
#line 1746
    const rw::math::vpu::Vector3 deckPosition = mtx.wAxis;
    rw::math::vpu::Matrix44Affine orthoNormalMtx = rw::math::vpu::OrthoNormalize(mtx);
#line 1747
    orthoNormalMtx.wAxis = deckPosition;
    // The move from the old deck transform to the new one.
    const rw::math::vpu::Matrix44Affine myTransform1 = rw::math::vpu::Mult(inverseDeckTransform, orthoNormalMtx);
#line 1750
    GetAssembly()->Part(DECK).SetTransform(orthoNormalMtx);

#line 1754
    for (unsigned int part = 0; part < NUM_SKATEBOARD_PARTS; ++part)
    {
#line 1756
        if (part != DECK)
        {
#line 1760
            rw::math::vpu::Matrix44Affine partTransform = GetAssembly()->Part(part).GetTransform();
#line 1763
            partTransform = rw::math::vpu::Mult(partTransform, myTransform1);
            const rw::math::vpu::Vector3 partPosition = partTransform.wAxis;
            partTransform = rw::math::vpu::OrthoNormalize(partTransform);
#line 1765
            partTransform.wAxis = partPosition;
            GetAssembly()->Part(part).SetTransform(partTransform);
        }
    }

#line 1769
    HookSetDriveTransform(mtx);
}

/**
  \brief Gives the assembly definition a culling table in which no two parts of the board collide.
*/
// 0x82D87B70
#line 1778
void SkateboardBody::InitializeCullingTable()
{
#line 1782
    const rw::ResourceDescriptor desc = rw::BitTable::GetResourceDescriptor(NUM_SKATEBOARD_PARTS, NUM_SKATEBOARD_PARTS);
#line 1783
    const rw::Resource resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(desc);
#line 1784
    rw::BitTable *cullingTable = rw::BitTable::Initialize(resource, NUM_SKATEBOARD_PARTS, NUM_SKATEBOARD_PARTS);
#line 1786
    for (unsigned int row = 0; row < NUM_SKATEBOARD_PARTS; ++row)
    {
#line 1788
        for (unsigned int column = 0; column < NUM_SKATEBOARD_PARTS; ++column)
        {
#line 1790
            cullingTable->SetBit(row, column);
        }
    }

#line 1795
    GetAssemblyDefinition()->SetCullingTable(cullingTable);
}

/**
  \brief Creates the truck drives with their frames and dynamics; with UseTruckDrives their linear
         parts become hard (UseHardDrives) or soft drives.
*/
// 0x82D898D8
#line 1804
void SkateboardBody::CreateDrives()
{
#line 1806
    CreateDrivesWithOffset(0.0f);
#line 1807
    SetTruckDriveDynamics();
#line 1808
    SetTruckDriveFrames();

#line 1810
    if (TheGlobalAttributeCollection::Get().physicstrucks_default->UseTruckDrives())
    {
#line 1815
        for (int drive = 0; drive < mNumDrives; ++drive)
        {
#line 1817
            if (TheGlobalAttributeCollection::Get().physicsdeck_default->UseHardDrives())
            {
#line 1819
                mTruckdrivedynamics[drive].LinearParams().SetHard(100.0f, 0.0f, 100.0f);
            }
            else
            {
#line 1824
                mTruckdrivedynamics[drive].LinearParams().SetSoft(3600.0f, 60.0f, 100.0f);
            }
        }
    }
}

/**
  \brief Adds the two truck drives (deck to each truck) to the simulation, with the current truck
         frames and dynamics.
  \param offset  Not used.
*/
// 0x82D87C70
#line 1836
void SkateboardBody::CreateDrivesWithOffset(float offset)
{
#line 1838
    const int index = mNumDrives;
#line 1839
    XCORE_ASSERT(index < MAX_SKATEBOARD_DRIVES);
#line 1842
    rw::physics::Simulation &simulation = GetIsland()->GetRWPhysicsWorld()->Simulation();
#line 1845
    SetTruckDriveFrames();
#line 1846
    SetTruckDriveDynamics();
#line 1848
    mTruckDrives[index] = simulation.AddDrive(GetAssembly()->Part(DECK).GetBody(), GetAssembly()->Part(TRUCK_FRONT).GetBody(), &mTruckdriveframe[index], &mTruckdrivedynamics[index]);
#line 1849
    mTruckDrives[index + 1] = simulation.AddDrive(GetAssembly()->Part(DECK).GetBody(), GetAssembly()->Part(TRUCK_BACK).GetBody(), &mTruckdriveframe[index + 1], &mTruckdrivedynamics[index + 1]);
#line 1851
    mNumDrives += 2;
}

/**
  \brief Turns the trucks by their turn angles (the back one way, the front the other) and sets the
         truck drive frames from the turned transforms.
*/
// 0x82D7D820
#line 1854
void SkateboardBody::SetTruckDriveFrames()
{
#line 1856
    mBackTruckTransform = rw::math::vpu::Mult(rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(mTurnAngleBack)), mBackTruckTransformLevel);
#line 1857
    mFrontTruckTransform = rw::math::vpu::Mult(rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(-mTurnAngleFront)), mFrontTruckTransformLevel);
#line 1859
    SetDriveFrames(mTruckdriveframe[0], rw::math::vpu::GetMatrix44Affine_Identity(), mBackTruckTransform);
#line 1860
    SetDriveFrames(mTruckdriveframe[1], rw::math::vpu::GetMatrix44Affine_Identity(), mFrontTruckTransform);
}

/**
  \brief Computes the level (unturned) truck transforms: a quarter turn about y, tilted about x by
         the truck rotation axis angle (the front one the other way), at TruckYPos below and
         TruckZPos (a fraction of the half deck length) along z.
*/
// 0x82D7DA30
#line 1874
void SkateboardBody::CalcTruckTransforms()
{
#line 1876
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
#line 1879
    const float frontZ = attributes.physicstrucks_default->TruckZPos() * (attributes.physicsdeck_default->DeckMidLength() * 0.5f);
    const float backZ = -(attributes.physicstrucks_default->TruckZPos() * (attributes.physicsdeck_default->DeckMidLength() * 0.5f));
    rw::math::vpu::Matrix44Affine frontTruckMtx = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));
#line 1880
    const float frontTilt = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(-TheGlobalAttributeCollection::Get().physicstrucks_default->TruckRotationAxisAngle()));
    frontTruckMtx = rw::math::vpu::Mult(frontTruckMtx, rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(frontTilt)));
#line 1883
    frontTruckMtx.wAxis = rw::math::vpu::Vector3(0.0f, -TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), -frontZ);
    rw::math::vpu::Matrix44Affine backTruckMtx = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));
#line 1884
    const float backTilt = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckRotationAxisAngle()));
    backTruckMtx = rw::math::vpu::Mult(backTruckMtx, rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(backTilt)));
#line 1888
    backTruckMtx.wAxis = rw::math::vpu::Vector3(0.0f, -TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), -backZ);
    mBackTruckTransformLevel = backTruckMtx;
    mFrontTruckTransformLevel = frontTruckMtx;
}

/**
  \brief Sets a drive's frames: the child frame identity, the parent frame childMtx relative to
         parentMtx.
  \param driveFrame  The drive frames.
  \param parentMtx   The parent part's transform.
  \param childMtx    The child part's transform.
*/
// 0x82D73C08
#line 1924
void SkateboardBody::SetDriveFrames2(rw::physics::DriveFrames &driveFrame, const rw::math::vpu::Matrix44Affine &parentMtx, const rw::math::vpu::Matrix44Affine &childMtx)
{
#line 1936
    const rw::math::vpu::Matrix44Affine parent = parentMtx;     // a copy, as the binary makes one
#line 1937
    const rw::math::vpu::Matrix44Affine childFrame = rw::math::vpu::GetMatrix44Affine_Identity();
    const rw::math::vpu::Matrix44Affine parentFrame = rw::math::vpu::Mult(childMtx, rw::math::vpu::Inverse(parent));
#line 1939
    driveFrame.SetChildFrame(childFrame);
#line 1940
    driveFrame.SetParentFrame(parentFrame);
}

/**
  \brief Sets a drive's frames: the child frame childFrame, the parent frame childMtx times the
         already inverted parent transform.
  \param driveFrame    The drive frames.
  \param invParentMtx  The inverse of the parent part's transform.
  \param childMtx      The child part's transform.
*/
// 0x82D73D40
#line 1947
void SkateboardBody::SetDriveFrames(rw::physics::DriveFrames &driveFrame, const rw::math::vpu::Matrix44Affine &invParentMtx, const rw::math::vpu::Matrix44Affine &childMtx)
{
#line 1955
    const rw::math::vpu::Matrix44Affine childFrame = rw::math::vpu::GetMatrix44Affine_Identity();
    const rw::math::vpu::Matrix44Affine parentFrame = rw::math::vpu::Mult(childMtx, invParentMtx);
#line 1957
    driveFrame.SetChildFrame(childFrame);
#line 1958
    driveFrame.SetParentFrame(parentFrame);
}

/**
  \brief Sets the angular part of the truck drives. With UseHardDrives: hard while the turn is
         forced, else soft with damping that grows with the speed damping factor. Without: soft
         either way (a stiff fixed spring while the turn is forced).
*/
// 0x82D7DE30
#line 1985
void SkateboardBody::SetTruckDriveDynamics()
{
#line 1988
    if (TheGlobalAttributeCollection::Get().physicsdeck_default->UseHardDrives())
    {
#line 1991
        for (int drive = 0; drive < mNumDrives; ++drive)
        {
#line 1993
            if (mForceTurn)
            {
#line 1998
                const Attrib::Gen::physicstrucks_drives *driveAttributes = TheGlobalAttributeCollection::Get().physicstrucks_drives_default;
                mTruckdrivedynamics[drive].AngularParams().SetHard(driveAttributes->Angular_Hard_Displacement(), driveAttributes->Angular_Hard_Damping(), driveAttributes->Angular_Hard_Strength());
            }
            else
            {
#line 2005
                const Attrib::Gen::physicstrucks_drives *driveAttributes = TheGlobalAttributeCollection::Get().physicstrucks_drives_default;
                mTruckdrivedynamics[drive].AngularParams().SetSoft(driveAttributes->Angular_Soft_Spring_Coefficient(), mSpeedDampingFactor * driveAttributes->Angular_Soft_Damping_Factor() + driveAttributes->Angular_Soft_Damping(), driveAttributes->Angular_Soft_Strength());
            }
        }
    }
    else
    {
#line 2016
        for (int drive = 0; drive < mNumDrives; ++drive)
        {
#line 2018
            if (mForceTurn)
            {
#line 2023
                mTruckdrivedynamics[drive].AngularParams().SetSoft(3600.0f, 62.4f, TheGlobalAttributeCollection::Get().physicstrucks_drives_default->Angular_Hard_Strength());
            }
            else
            {
#line 2030
                const Attrib::Gen::physicstrucks_drives *driveAttributes = TheGlobalAttributeCollection::Get().physicstrucks_drives_default;
                mTruckdrivedynamics[drive].AngularParams().SetSoft(driveAttributes->Angular_Soft_Spring_Coefficient(), mSpeedDampingFactor * driveAttributes->Angular_Soft_Damping_Factor() + driveAttributes->Angular_Soft_Damping(), driveAttributes->Angular_Soft_Strength());
            }
        }
    }
}

/// Sets the speed damping factor the soft truck drives use (SetTruckDriveDynamics).
// 0x82D6F240
#line 2042
void SkateboardBody::SetTruckDamping(float factor)
{
    mSpeedDampingFactor = factor;
}

/**
  \brief Defines the six joints of the assembly (DebugHaveJoints): deck to each truck (a quarter turn
         about y, tilted about x by the truck rotation axis angle; the twist limited by the truck
         twist angle and limit) and each truck to its two wheels (an axle swing limited by
         WheelSwingLimit).
*/
// 0x82D7E0E0
#line 2052
void SkateboardBody::CreateJoints()
{
    // Deck to front truck.
#line 2060
    const rw::math::vpu::Matrix33 frontTruckTurn = rw::math::vpu::Matrix33FromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));
#line 2061
    const float frontTruckTilt = rw::math::fpu::PI - rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckRotationAxisAngle()));
    const rw::math::vpu::Matrix33 frontTruckFrame = rw::math::vpu::Mult(frontTruckTurn, rw::math::vpu::Matrix33FromXRotationAngle(rw::math::vpu::VecFloat(frontTruckTilt)));
#line 2064
    const float frontTruckZ = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckMidLength() * 0.5f + TheGlobalAttributeCollection::Get().physicstrucks_default->TruckZPosFront();
    rw::physics::JointFrames jntFrameFront;
#line 2067
    jntFrameFront.SetChildAngularFrame(rw::math::vpu::GetMatrix33_Identity());
#line 2068
    jntFrameFront.SetParentAngularFrame(frontTruckFrame);
#line 2069
    jntFrameFront.SetParentLinearFrame(frontTruckFrame);
#line 2071
    jntFrameFront.SetChildPosition(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
#line 2075
    jntFrameFront.SetParentPosition(rw::math::vpu::Vector3(0.0f, TheGlobalAttributeCollection::Get().physicstrucks_default->TruckYPos(), frontTruckZ));

    // Deck to back truck.
    const rw::math::vpu::Matrix33 backTruckTurn = rw::math::vpu::Matrix33FromYRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));
#line 2076
    const rw::math::vpu::Matrix33 backTruckTilt = rw::math::vpu::Matrix33FromXRotationAngle(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physicstrucks_default->TruckRotationAxisAngle())));
#line 2077
    const rw::math::vpu::Matrix33 backTruckFrame = rw::math::vpu::Mult(backTruckTurn, backTruckTilt);
#line 2079
    const float backTruckZ = -TheGlobalAttributeCollection::Get().physicstrucks_default->TruckZPosBack() - TheGlobalAttributeCollection::Get().physicsdeck_default->DeckMidLength() * 0.5f;
    rw::physics::JointFrames jntFrameBack;
#line 2081
    jntFrameBack.SetChildAngularFrame(rw::math::vpu::GetMatrix33_Identity());
#line 2082
    jntFrameBack.SetParentAngularFrame(backTruckFrame);
#line 2083
    jntFrameBack.SetParentLinearFrame(backTruckFrame);
#line 2084
    jntFrameBack.SetChildPosition(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
#line 2085
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
#line 2097
    jntFrameBack.SetParentPosition(rw::math::vpu::Vector3(0.0f, attributes.physicstrucks_default->TruckYPos(), backTruckZ));

    // Both trucks twist within the truck twist angle.
    rw::physics::JointLimits jntLimits;
    jntLimits.SetTwistType(rw::physics::TWIST_ARC);
    jntLimits.SetTwistAngle(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(attributes.physicstrucks_default->TruckTwistAngle())));
#line 2098
    jntLimits.SetTwistDisplacementLimit(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(attributes.physicstrucks_default->TruckTwistLimit())));

#line 2100
    GetAssemblyDefinition()->JointedParts(0).SetParent(DECK);
#line 2101
    GetAssemblyDefinition()->JointedParts(0).SetChild(TRUCK_FRONT);
#line 2102
    GetAssemblyDefinition()->BodySpaceJointFrames(0) = jntFrameFront;
#line 2103
    GetAssemblyDefinition()->JointLimits(0) = jntLimits;

#line 2105
    GetAssemblyDefinition()->JointedParts(1).SetParent(DECK);
#line 2106
    GetAssemblyDefinition()->JointedParts(1).SetChild(TRUCK_BACK);
#line 2107
    GetAssemblyDefinition()->BodySpaceJointFrames(1) = jntFrameBack;
#line 2108
    GetAssemblyDefinition()->JointLimits(1) = jntLimits;

    // Truck to wheel: the wheels turn about the truck axle, one at each end.
#line 2118
    const rw::math::vpu::Matrix33 rotate = rw::math::vpu::Matrix33FromXRotationAngle(rw::math::vpu::VecFloat(rw::math::vpu::HALF_PI));
    rw::physics::JointFrames jntFramesLeft;
#line 2121
    jntFramesLeft.SetChildAngularFrame(rotate);
#line 2122
    jntFramesLeft.SetParentAngularFrame(rotate);
#line 2123
    jntFramesLeft.SetParentLinearFrame(rotate);
#line 2124
    jntFramesLeft.SetChildPosition(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
#line 2125
    jntFramesLeft.SetParentPosition(rw::math::vpu::Vector3(0.0f, 0.0f, TheGlobalAttributeCollection::Get().physicswheels_default->WheelXDist()));
    rw::physics::JointFrames jntFramesRight;
#line 2127
    jntFramesRight.SetChildAngularFrame(rotate);
#line 2128
    jntFramesRight.SetParentAngularFrame(rotate);
#line 2129
    jntFramesRight.SetParentLinearFrame(rotate);
#line 2130
    jntFramesRight.SetChildPosition(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
#line 2131
    const Attrib::Gen::physicswheels *wheelAttributes = TheGlobalAttributeCollection::Get().physicswheels_default;
#line 2139
    jntFramesRight.SetParentPosition(rw::math::vpu::Vector3(0.0f, 0.0f, -wheelAttributes->WheelXDist()));

    rw::physics::JointLimits jntLimitsWheel;
    jntLimitsWheel.SetSwingType(rw::physics::SWING_AXLE);
    jntLimitsWheel.SetSwingDisplacementLimit(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(wheelAttributes->WheelSwingLimit())));

#line 2141
    GetAssemblyDefinition()->JointedParts(2).SetParent(TRUCK_FRONT);
#line 2142
    GetAssemblyDefinition()->JointedParts(2).SetChild(WHEEL1);
#line 2143
    GetAssemblyDefinition()->BodySpaceJointFrames(2) = jntFramesLeft;
#line 2144
    GetAssemblyDefinition()->JointLimits(2) = jntLimitsWheel;

#line 2146
    GetAssemblyDefinition()->JointedParts(3).SetParent(TRUCK_FRONT);
#line 2147
    GetAssemblyDefinition()->JointedParts(3).SetChild(WHEEL2);
#line 2148
    GetAssemblyDefinition()->BodySpaceJointFrames(3) = jntFramesRight;
#line 2149
    GetAssemblyDefinition()->JointLimits(3) = jntLimitsWheel;

#line 2151
    GetAssemblyDefinition()->JointedParts(4).SetParent(TRUCK_BACK);
#line 2152
    GetAssemblyDefinition()->JointedParts(4).SetChild(WHEEL3);
#line 2153
    GetAssemblyDefinition()->BodySpaceJointFrames(4) = jntFramesLeft;
#line 2154
    GetAssemblyDefinition()->JointLimits(4) = jntLimitsWheel;

#line 2156
    GetAssemblyDefinition()->JointedParts(5).SetParent(TRUCK_BACK);
#line 2157
    GetAssemblyDefinition()->JointedParts(5).SetChild(WHEEL4);
#line 2158
    GetAssemblyDefinition()->BodySpaceJointFrames(5) = jntFramesRight;
#line 2159
    GetAssemblyDefinition()->JointLimits(5) = jntLimitsWheel;
}

/**
  \brief Adds a drive from each truck to each of its wheels (hard with UseHardDrives, else a soft
         spring), the wheel frames offset by WheelXDist along the truck axle.
*/
// 0x82D7F178
#line 2168
void SkateboardBody::CreateWheelDrives()
{
#line 2170
    mHasWheelDrives = true;
#line 2173
    rw::physics::Simulation &simulation = GetIsland()->GetRWPhysicsWorld()->Simulation();

#line 2180
    if (TheGlobalAttributeCollection::Get().physicsdeck_default->UseHardDrives())
    {
#line 2182
        mWheeldrivedynamics.LinearParams().SetHard(100.0f, 0.0f, 100.0f);
    }
    else
    {
#line 2187
        mWheeldrivedynamics.LinearParams().SetSoft(3600.0f, 60.0f, 10.0f);
    }

    // Read and never used.
#line 2194
    const rw::math::vpu::Matrix44Affine wheel1 = GetAssembly()->Part(WHEEL1).GetTransform();
#line 2195
    const rw::math::vpu::Matrix44Affine wheel2 = GetAssembly()->Part(WHEEL2).GetTransform();
#line 2196
    const rw::math::vpu::Matrix44Affine wheel3 = GetAssembly()->Part(WHEEL3).GetTransform();
#line 2197
    const rw::math::vpu::Matrix44Affine wheel4 = GetAssembly()->Part(WHEEL4).GetTransform();
#line 2199
    const rw::math::vpu::Matrix44Affine truckFront = GetAssembly()->Part(TRUCK_FRONT).GetTransform();
#line 2200
    const rw::math::vpu::Matrix44Affine truckBack = GetAssembly()->Part(TRUCK_BACK).GetTransform();

#line 2209
    const float wheelXDist = TheGlobalAttributeCollection::Get().physicswheels_default->WheelXDist();
#line 2213
    const rw::math::vpu::Matrix44Affine truckRight = rw::math::vpu::Matrix44AffineFromTranslation(rw::math::vpu::Vector3(0.0f, 0.0f, wheelXDist));
    const rw::math::vpu::Matrix44Affine truckLeft = rw::math::vpu::Matrix44AffineFromTranslation(rw::math::vpu::Vector3(0.0f, 0.0f, -wheelXDist));
    const rw::math::vpu::Matrix44Affine wheel = rw::math::vpu::GetMatrix44Affine_Identity();
    SetDriveFrames2(mWheeldriveframe[0], truckLeft, wheel);
#line 2214
    SetDriveFrames2(mWheeldriveframe[1], truckRight, wheel);
#line 2215
    SetDriveFrames2(mWheeldriveframe[2], truckLeft, wheel);
#line 2216
    SetDriveFrames2(mWheeldriveframe[3], truckRight, wheel);

#line 2219
    mWheelDrives[0] = simulation.AddDrive(GetAssembly()->Part(TRUCK_FRONT).GetBody(), GetAssembly()->Part(WHEEL1).GetBody(), &mWheeldriveframe[0], &mWheeldrivedynamics);
#line 2220
    mWheelDrives[1] = simulation.AddDrive(GetAssembly()->Part(TRUCK_FRONT).GetBody(), GetAssembly()->Part(WHEEL2).GetBody(), &mWheeldriveframe[1], &mWheeldrivedynamics);
#line 2221
    mWheelDrives[2] = simulation.AddDrive(GetAssembly()->Part(TRUCK_BACK).GetBody(), GetAssembly()->Part(WHEEL3).GetBody(), &mWheeldriveframe[2], &mWheeldrivedynamics);
#line 2222
    mWheelDrives[3] = simulation.AddDrive(GetAssembly()->Part(TRUCK_BACK).GetBody(), GetAssembly()->Part(WHEEL4).GetBody(), &mWheeldriveframe[3], &mWheeldrivedynamics);
}

/**
  \brief Creates the hook: a static one-part assembly (a small box that collides with nothing) in
         the world, and a drive from the deck to it, inactive (hard, zero strength) until one of
         the Hook* functions turns it on.
*/
// 0x82D87DC8
#line 2228
void SkateboardBody::CreateHookDrive()
{
#line 2230
    rw::physics::World *world = GetIsland()->GetRWPhysicsWorld();
#line 2231
    rw::physics::Simulation &simulation = world->Simulation();
#line 2234
    const rw::math::vpu::Vector3 zero = rw::math::vpu::GetVector3_Zero();
#line 2237
    mDriveFrames.SetChildPosition(zero);
    mDriveFrames.SetParentPosition(zero);
    mDriveFrames.SetChildOrientation(rw::math::vpu::GetMatrix33_Identity());
#line 2238
    mDriveFrames.SetParentOrientation(rw::math::vpu::GetMatrix33_Identity());
#line 2241
    mDriveDynamics.AngularParams().SetHard(0.0f, 0.0f, 0.0f);
#line 2244
    mDriveDynamics.LinearParams().SetHard(0.0f, 0.0f, 0.0f);

#line 2246
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    mHookAssemblyDefinition = PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
#line 2248
    rw::physics::PartDefinition &hookPart = mHookAssemblyDefinition->PartDef(0);
#line 2250
    rw::collision::BoxVolume *hookVolume = PhysicsUtility::CreateCollisionBox(allocator, 0.1f, 0.1f, 0.1f);
#line 2252
    hookVolume->SetEnabled(false);
    hookPart.SetVolume(hookVolume);
#line 2253
    rw::physics::ComputeMassProperties(hookPart, 100.0f, 1.0f, NULL);

#line 2255
    mHookAssembly = PhysicsUtility::CreateAssembly(allocator, mHookAssemblyDefinition);
#line 2257
    mHookAssembly->Part(0).SetTransform(rw::math::vpu::GetMatrix44Affine_Identity());
#line 2258
    mHookAssembly->SetGroup(GR_NO_COLLISION);
#line 2259
    world->InsertAssembly(*mHookAssembly, rw::physics::STATIC_BODY);

#line 2262
    mDrive = simulation.AddDrive(GetAssembly()->Part(DECK).GetBody(), mHookAssembly->Part(0).GetBody(), &mDriveFrames, &mDriveDynamics);
}

/// Moves the hook (the target of the hook drive) to mtx.
// 0x82D880B8
#line 2270
void SkateboardBody::HookSetDriveTransform(const rw::math::vpu::Matrix44Affine &mtx)
{
#line 2272
    XCORE_ASSERT(mHookAssembly != 0);
#line 2273
    mHookAssembly->Part(0).SetTransform(mtx);
}

/**
  \brief Sets the deck's angular velocity so that it turns to the orientation of mtx in one step
         (60 steps per second).
  \param mtx  The target orientation.
*/
// 0x82D7F688
#line 2276
void SkateboardBody::TargetTransformWithAngularDisplacement(const rw::math::vpu::Matrix44Affine &mtx)
{
#line 2281
    const rw::math::vpu::Matrix44Affine currentTransform = GetAssembly()->Part(DECK).GetTransform();
    // The rotation from the deck to mtx, in the deck's frame.
#line 2283
    const rw::math::vpu::Matrix33 angularDisplacementMatrix = rw::math::vpu::OrthoNormalize(rw::math::vpu::Mult(rw::math::vpu::Matrix33(mtx.xAxis, mtx.yAxis, mtx.zAxis), rw::math::vpu::Transpose(rw::math::vpu::Matrix33(currentTransform.xAxis, currentTransform.yAxis, currentTransform.zAxis))));
#line 2284
    const rw::math::vpu::Vector3 rotation = Math::RotationVectorFromMatrix33(angularDisplacementMatrix);
#line 2287
    GetAssembly()->Part(DECK).GetBody()->SetAngularVelocity(rw::math::vpu::TransformVector(rotation, currentTransform) * rw::math::vpu::VecFloat(60.0f));
}

/**
  \brief Turns on the hook's angular drive as a soft drive.
  \param disp  The spring coefficient.
  \param damp  The damping.
  \param str   The maximum torque.
*/
// 0x82D73E00
#line 2295
void SkateboardBody::HookEnableAngularDrive(float disp, float damp, float str)
{
    mDriveDynamics.AngularParams().SetSoft(disp, damp, str);
}

/// Turns off the hook's angular drive (hard, zero strength).
// 0x82D73E20
#line 2303
void SkateboardBody::HookDisableAngularDrive()
{
    mDriveDynamics.AngularParams().SetHard(0.0f, 0.0f, 0.0f);
}

/// Turns on the hook's linear drive (hard).
// 0x82D73E48
#line 2311
void SkateboardBody::HookEnableLinearDrive()
{
    mDriveDynamics.LinearParams().SetHard(1.0f, 0.0f, 1.0f);
}

/// Turns off the hook's linear drive (hard, zero strength).
// 0x82D73E80
#line 2319
void SkateboardBody::HookDisableLinearDrive()
{
    mDriveDynamics.LinearParams().SetHard(0.0f, 0.0f, 0.0f);
}

/// The height of the deck above the wheel centres: the wheel radius less the truck height.
// 0x82D7F888
#line 2325
float SkateboardBody::GetDeckToWheelBase() const
{
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
#line 2328
    return attributes.physicswheels_default->WheelRadius() - attributes.physicstrucks_default->TruckYPos();
}

/**
  \brief Resets the board after a teleport: no motion, trucks straight (forced) and no contacts.
  \param mtx  The new transform (not used).
*/
// 0x82D73EA8
#line 2331
void SkateboardBody::TeleportReset(const rw::math::vpu::Matrix44Affine &mtx)
{
#line 2333
    ZeroVelocitiesAndForces();
#line 2335
    SetForceTurnAngle(0.0f);
    mCollisionInfo.Reset();
}

/// Forces both trucks to turnAngle.
// 0x82D6F310
#line 2339
void SkateboardBody::SetForceTurnAngle(float turnAngle)
{
    mTurnAngleFront = turnAngle;
    mTurnAngleBack = turnAngle;
    mForceTurn = true;
}

/// SetForceTurnAngle: the time over which a truck blends into the forced angle after its wheels land,
/// and how much the angle of a truck whose wheels stay off the ground decays per call.
#define SKATEBOARDBODY_TURN_BLEND_TIME 0.165f
#define SKATEBOARDBODY_TURN_DECAY 0.983f

/**
  \brief Forces the trucks towards turnAngle: a truck whose wheels just touched down blends in over
         0.165 s (one sixtieth of a second per call), one on the ground longer takes it at once; a
         truck whose wheels are off the ground lets its angle decay while it stays off.
  \param turnAngle            The target turn angle.
  \param frontWheelInContact  Whether the front wheels touch the ground.
  \param backWheelInContact   Whether the back wheels touch the ground.
*/
// 0x82D6F330
#line 2347
void SkateboardBody::SetForceTurnAngle(float turnAngle, bool frontWheelInContact, bool backWheelInContact)
{
#line 2355
    if (frontWheelInContact)
    {
        if (mTimeFrontWheelsOnGround > SKATEBOARDBODY_TURN_BLEND_TIME)
        {
#line 2357
            mTurnAngleFront = turnAngle;
        }
        else
        {
#line 2361
            mTimeFrontWheelsOnGround += 1.0f / 60.0f;
#line 2366
            const float blend = rw::math::fpu::Clamp(mTimeFrontWheelsOnGround * (1.0f / SKATEBOARDBODY_TURN_BLEND_TIME), 0.0f, 1.0f);
            mTurnAngleFront = (1.0f - blend) * mTurnAngleFront + blend * turnAngle;
        }
    }
    else
    {
#line 2371
        if (mTimeFrontWheelsOnGround == 0.0f)
        {
#line 2374
            mTurnAngleFront *= SKATEBOARDBODY_TURN_DECAY;
        }
#line 2376
        mTimeFrontWheelsOnGround = 0.0f;
    }

#line 2379
    if (backWheelInContact)
    {
        if (mTimeBackWheelsOnGround > SKATEBOARDBODY_TURN_BLEND_TIME)
        {
#line 2381
            mTurnAngleBack = turnAngle;
        }
        else
        {
#line 2385
            mTimeBackWheelsOnGround += 1.0f / 60.0f;
#line 2387
            const float blend = rw::math::fpu::Clamp(mTimeBackWheelsOnGround * (1.0f / SKATEBOARDBODY_TURN_BLEND_TIME), 0.0f, 1.0f);
            mTurnAngleBack = (1.0f - blend) * mTurnAngleBack + blend * turnAngle;
        }
    }
    else
    {
#line 2395
        if (mTimeBackWheelsOnGround == 0.0f)
        {
#line 2398
            mTurnAngleBack *= SKATEBOARDBODY_TURN_DECAY;
        }
#line 2401
        mTimeBackWheelsOnGround = 0.0f;
    }

#line 2407
    mForceTurn = true;
}

/// Lets the board collide with the world only (not with skaters or other boards).
// 0x82D73F08
#line 2411
void SkateboardBody::CollideWithWorldOnly()
{
    GetAssembly()->SetGroup(GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY);
}

/// Puts the board back in the skateboard collision group.
// 0x82D73F20
#line 2416
void SkateboardBody::CollideNormally()
{
    GetAssembly()->SetGroup(GR_SKATEBOARD);
}

/**
  \brief Applies a network contact command to the deck: one contact, or the list a remote board
         sent.
  \param command  The command (Command_Contact or Command_SkateboardContacts).
*/
// 0x82D73F38
#line 2422
void SkateboardBody::OnCommand(const Sk8::Command &command)
{
#line 2424
    switch (command.GetType())
    {
    case Command_Contact:
        {
#line 2429
            ContactData data;
            command.GetData(data);
#line 2433
            GetIsland()->AddNetworkContact(GetAssembly()->Part(DECK).GetBody(), data.mPoint, data.mNormal);
        }
        break;
    case Command_SkateboardContacts:
        {
#line 2439
            SkateboardContactsData data;
            command.GetData(data);
#line 2441
            for (unsigned int contact = 0; contact < data.mCount; ++contact)
            {
#line 2443
                GetIsland()->AddNetworkContact(GetAssembly()->Part(DECK).GetBody(), data.mPoint[contact], data.mNormal[contact]);
            }
        }
        break;
    default:
#line 2448
        XCORE_ASSERT(xFAIL);
        break;
    }
}

/// The command receiver ID: the first skateboard ID plus the owner's player ID.
// 0x82D6F498
#line 2453
unsigned int SkateboardBody::GetReceiverID() const
{
#line 2455
    return CommandID_PhysicsSkateboard_0 + GetOwnerEntity()->GetPlayerID();
}

/// Whether the skater is on the ground (physics category ground or wipeout).
// 0x82D6F4E0
#line 2458
bool SkateboardBody::IsOnGround() const
{
#line 2461
    return mSkateboard->IsOnGround();
}

#define SKATEBOARDBODY_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Logs the board state for network synchronization checks: the contacts, the forced turn,
         damping, the truck transforms, and (in an "Extreme" table) the island's bodies and cache.
  \param log  The sync log.
*/
// 0x82D88140
#line 2464
void SkateboardBody::GetSyncLog(Sk8::SyncLog &log) const
{
#line 2466
    log.AddToken(MakeTableToken(log, "SkateboardBody", TableSyncToken::PUSH));
#line 2468
    mCollisionInfo.GetSyncLog(log);
#line 2470
    SKATEBOARDBODY_SYNC_VALUE(mForceTurn);
#line 2471
    SKATEBOARDBODY_SYNC_VALUE(mTurnAngleFront);
#line 2472
    SKATEBOARDBODY_SYNC_VALUE(mTurnAngleBack);
#line 2473
    SKATEBOARDBODY_SYNC_VALUE(mSpeedDampingFactor);
#line 2474
    SKATEBOARDBODY_SYNC_VALUE(mTimeSinceWheelsTouching);
#line 2476
    SKATEBOARDBODY_SYNC_VALUE(mFrontTruckTransformLevel);
#line 2477
    SKATEBOARDBODY_SYNC_VALUE(mBackTruckTransformLevel);
#line 2479
    SKATEBOARDBODY_SYNC_VALUE(mFrontTruckTransform);
#line 2480
    SKATEBOARDBODY_SYNC_VALUE(mBackTruckTransform);

#line 2482
    log.AddToken(MakeTableToken(log, "Extreme", TableSyncToken::PUSH));
#line 2484
    GetIsland()->AppendSyncLog(this, log);
#line 2485
    GetIsland()->SyncCheckCache(log, GetAssembly());
#line 2487
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
#line 2489
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef SKATEBOARDBODY_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
