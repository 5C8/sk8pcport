// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonCollision: per-part contact forces, slide speeds, normals, surfaces and damage of the skeleton.

#include "physicsskeletoncollision.h"

#include "physicsskeletonbody.h"
#include "physicsskeletonstate.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_collision.h"
#include "generated/attribsys/classes/physics_skeleton.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "physics/physicsbody.h"
#include "physics/physicsutility.h"
#include "rw/physics/assembly.h"
#include "rw/physics/contactspymethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

/// The collision part (Sk8::Physics::SkeletonCollisionPart) each skeleton part belongs to; the
/// skateboard root belongs to none.
static const int kCollisionPart[24] = {
    -1,
    0,
    1,
    2,
    2,
    2,
    1,
    3,
    3,
    3,
    1,
    1,
    1,
    1,
    1,
    6,
    6,
    4,
    4,
    7,
    7,
    5,
    5,
    1
};

/// Scale of the bruise, sprain and break force thresholds per skeleton part (hands, forearms and the
/// upper spine get hurt more easily).
static const float kBoneSensitivityScalar[25] = {
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    0.600000024f,
    0.600000024f,
    1.0f,
    1.0f,
    0.600000024f,
    0.600000024f,
    1.0f,
    1.0f,
    0.400000006f,
    0.400000006f,
    0.400000006f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f
};

namespace Sk8 {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;

namespace Physics {

#line 25
static cVarBoolRef kDrawAudioCollisionInfo("Physics_Skeleton_Collision", "kDrawAudioCollisionInfo", "Draw Audio Info", false, NULL);
static cVarBoolRef kDrawBodyPartCollision("Physics_Skeleton_Collision", "kDrawBodyPartCollision", "Draw Body Part Info", false, NULL);
static cVarBoolRef kAllowAnyContact("Physics_Skeleton_Collision", "kAllowAnyContact", "Allow Any Contact", false, NULL);
static cVarBoolRef kDrawCollisionUpdate("Physics_Skeleton_Collision", "kDrawCollisionUpdate", "Draw Collision Update", false, NULL);
static cVarBoolRef kDebugAlwayCollide("Physics_Skeleton_Collision", "kDebugAlwayCollide", "Always COLLIDE", false, NULL);
static cVarBoolRef kShowGroundPlane("Physics_Skeleton_Collision", "kShowGroundPlane", "Draw Groundplane Info", false, NULL);

/**
  \brief Collects this frame's contacts of the skeleton: per collision part the strongest contact
         (normal speed, slide speed, friction force, normal, bone, audio surface), the most vertical
         normals, the hit special body parts and other actors, the contact normals of the highest
         priority bones, and the drive strength that fades back in after a collision.
  \param sim             The simulation (resolves the contact spies' body links).
  \param contactSpyList  The skeleton's contacts of this frame.
  \param groundPos       A point on the ground under the skater.
  \param groundNormal    The ground normal.
  \param systemVelocity  The skater's velocity.
  \param time            The frame time.
  \param isRagDoll       Whether the skater is wiping out (ground plane contacts then count too).
  \param isDangerZone    Whether ground plane contacts count while riding.
  \param isAISkater      Whether this is an AI skater (scales skater against skater contacts).
*/
// 0x82D9F258
#line 105
void SkeletonCollision::Update(rw::physics::Simulation &sim, eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &contactSpyList, const rw::math::vpu::Vector3 &groundPos, const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &systemVelocity, float time, bool isRagDoll, bool isDangerZone, bool isAISkater)
{
    const rw::math::vpu::Vector3 velSkateboard = systemVelocity;
    const rw::math::vpu::Vector3 skateboardVelDir = Math::NormalizeSafe(velSkateboard);
    const float skateboardSpeed = rw::math::vpu::Magnitude(velSkateboard);

    mCollisionTimer -= time;
    mTimeInWipeout += time;
    mCompliantJustCollided = false;
    mNonCompliantJustCollided = false;
    mNumNormals = 0;
    mHitVehicle = false;
    mIsWipingOut = isRagDoll;

    const float collisionEffectTime = TheGlobalAttributeCollection::Get().physics_skeleton_default->CollisionEffectTime();

    mUnrideableContact = false;
    mCollisionPriority = 0.0f;
    mOpposingContacts = false;
    mSkaterContact = 0.0f;
    mVehicleContact = 0.0f;
    mPedestrianContact = 0.0f;
    mMostVerticalToeContactNormal = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

    for (int bone = 0; bone < SkeletonData::NUM_PHYSICS_BONES; ++bone)
    {
        mTimeSinceCollision[bone] -= time;
        mJustCollided[bone] = false;
        mContactStress[bone] = 0.0f;
    }

    for (int part = SKELETON_COLLISION_START; part < NUM_SKELETON_COLLISION_PARTS; ++part)
    {
        mContactForce[part] = 0.0f;
        mContactFrictionForce[part] = 0.0f;
        mSlideSpeed[part] = 0.0f;
        mContactNormal[part] = rw::math::vpu::GetVector3_Zero();
        mContactBone[part] = SkeletonData::INVALID_PART_INDEX;
    }

    mMostVerticalContactNormal = -rw::math::vpu::GetVector3_YAxis();

    if (!isRagDoll)
    {
        mTimeInWipeout = 0.0f;
        mContactForceTotalDuringWipeout = 0.0f;
        mSlideForceTotalDuringWipeout = 0.0f;

        for (int part = SKELETON_COLLISION_START; part < NUM_SKELETON_COLLISION_PARTS; ++part)
        {
            mIsBroken[part] = false;
        }

        for (int bone = 0; bone < SkeletonData::NUM_PHYSICS_BONES; ++bone)
        {
            mDamageLevel[bone] = eDAMAGELEVEL_FINE;
        }
    }

    float maxPriority = 0.0f;
    UpdateSpecificBodyParts();

    for (ContactInfo *it = contactSpyList.begin(); it != contactSpyList.end(); ++it)
    {
        ContactInfo contactInfo = *it;
        const int tag = contactInfo.tag;
#line 179
        XCORE_ASSERT(tag>=0 && tag < SkeletonData::NUM_PHYSICS_BONES);

        // Contacts between two parts of the skeleton itself are ignored.
        if (contactInfo.selfColliding)
            continue;

#line 183
        const SkeletonData::PartIndex bone = SkeletonData::PartIndexFromInt(tag);

        if (pegasus::cSurfaceID::GetPhysicsSurface(contactInfo.surfaceID) == pegasus::ePhysicsSurfaceType_Unrideable)
            mUnrideableContact = true;

        if (!isRagDoll)
        {
            // While riding, contacts with the ground under the board are not collisions.
            bool isGroundPlane = false;
            if (!isDangerZone)
                isGroundPlane = SK8_MOD_offboard(::Mods::OffBoard::SkelCollisionWalking() ? ::Mods::OffBoard::IsGroundPlaneOffBoard(contactInfo.pos, groundPos, groundNormal) :) CalculateIsGroundPlane(contactInfo, groundPos, groundNormal);  // MOD(offboard) H23

            if (isGroundPlane)
            {
                if (kDrawCollisionUpdate)
                {
                    TheDebugOverlay::Get().DrawText2D(650, 450, xcore::tRGBA::kGreen, false, "Ignoring GroundPlane!");
                }
                continue;
            }

            if (contactInfo.normal.GetY() > mMostVerticalContactNormal.GetY())
                mMostVerticalContactNormal = contactInfo.normal;

            if (bone == SkeletonData::PART_LEFTTOEBASE || bone == SkeletonData::PART_RIGHTTOEBASE)
            {
                if (contactInfo.normal.GetY() > mMostVerticalToeContactNormal.GetY())
                    mMostVerticalToeContactNormal = contactInfo.normal;
            }
        }

        for (int bodyPart = 0; bodyPart < NUM_SPECIFIC_BODY_PARTS; ++bodyPart)
        {
            if (kAllowAnyContact || bone == mSpecificBodyParts.mPartIndex[bodyPart])
            {
                if (static_cast<float>(rw::math::vpu::MagnitudeSquared(contactInfo.pos - mSpecificBodyParts.mWorldPos[bodyPart])) < mSpecificBodyParts.mRadiusSquared[bodyPart])
                {
                    mSpecificBodyParts.mContact[bodyPart] = true;
                    mSpecificBodyParts.mRecentContact[bodyPart] = true;

                    if (kDrawBodyPartCollision)
                    {
                        TheDebugOverlay::Get().DrawSphere(contactInfo.pos, 0.04f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 120);
                    }
                }
            }
        }

        if (mNumNormals < kMaxCollisionNormals)
        {
            mTimeSinceCollision[bone] = 0.0f;
            mJustCollided[bone] = true;

            // Keep the contact normals of the highest priority bones hit this frame.
            if (mPriority[bone] > maxPriority)
            {
                maxPriority = mPriority[bone];
                mNumNormals = 0;
            }

            if (mPriority[bone] == maxPriority)
            {
                mNormalInfo[mNumNormals].mNormal = contactInfo.normal;
                mNormalInfo[mNumNormals++].mPartIndex = bone;
            }

            const float mass = mSkeletonState.GetPartMass(bone);
            const float frictionStress = rw::math::vpu::Magnitude(contactInfo.pContactSpy->GetFrictionStress());

            rw::physics::RigidBody *otherBody;
            if (contactInfo.isThisBodyA)
                otherBody = contactInfo.pContactSpy->GetBodyB(&sim);
            else
                otherBody = contactInfo.pContactSpy->GetBodyA(&sim);

            int otherGroup = GR_DEFAULT;
            if (contactInfo.pBodyOther != NULL)
            {
                rw::physics::Assembly *assemblyOther = contactInfo.pBodyOther->GetAssembly();
#line 292
                XCORE_ASSERT(assemblyOther);
                otherGroup = assemblyOther->GetGroup();
            }

            // The part's velocity along the skateboard's direction of travel, no faster than the skateboard.
            rw::math::vpu::Vector3 partVel = mSkeletonState.GetPartVelocity(bone);
            partVel = skateboardVelDir * rw::math::vpu::Dot(partVel, skateboardVelDir);
            partVel = SK8_MOD_offboard(::Mods::OffBoard::SkelCollisionOffBoardAny() ? ::Mods::OffBoard::SkelCollisionPartVelocity() :) PhysicsUtility::ClampVectorWithinMaxLength(partVel, skateboardSpeed);  // MOD(offboard) H24

            const rw::math::vpu::Vector3 relativeVelocity = otherBody->GetVelocity() - partVel;
            float normalSpeed = rw::math::vpu::Abs(rw::math::vpu::Dot(relativeVelocity, contactInfo.normal));

            switch (otherGroup)
            {
            case GR_LW_VEHICLE_SKATER:
            {
                mHitVehicle = true;
                const float vehicleContact = mVehicleContact;
                mVehicleContact = rw::math::fpu::Max(vehicleContact, normalSpeed);
                break;
            }

            case GR_LW_PED_SKATER:
            {
                const float pedestrianContact = mPedestrianContact;
                mPedestrianContact = rw::math::fpu::Max(pedestrianContact, normalSpeed);
                break;
            }

            case GR_SKELETON:
            {
                float scalar;
                if (isAISkater)
                    scalar = TheGlobalAttributeCollection::Get().physics_collision_default->AISkeletonScalar();
                else
                    scalar = TheGlobalAttributeCollection::Get().physics_collision_default->SkaterSkeletonScalar();

                normalSpeed *= scalar;
                if (kDrawCollisionUpdate)
                {
#line 335
                    XCORE_PRINT("Physics", "Skater v Skater Collision AI=%d scalar=%f\n", isAISkater, scalar);
                }

                const float skaterContact = mSkaterContact;
                mSkaterContact = rw::math::fpu::Max(skaterContact, normalSpeed);
                break;
            }

            default:
                break;
            }

            // Each collision part keeps its strongest contact.
            if (normalSpeed > mContactForce[kCollisionPart[bone]])
            {
                mContactForce[kCollisionPart[bone]] = normalSpeed;
                const rw::math::vpu::Vector3 slideVelocity = rw::math::vpu::Cross(relativeVelocity, contactInfo.normal);
                mSlideSpeed[kCollisionPart[bone]] = rw::math::vpu::Magnitude(slideVelocity);
                mContactFrictionForce[kCollisionPart[bone]] = frictionStress * mass;
                mContactNormal[kCollisionPart[bone]] = contactInfo.normal;
                mContactBone[kCollisionPart[bone]] = bone;
                mAudioSurfaceType[kCollisionPart[bone]] = pegasus::cSurfaceID::GetAudioSurface(contactInfo.surfaceID);
            }

            mCollisionTimer = collisionEffectTime;

            if (mIsCompliant[bone])
                mCompliantJustCollided = true;
            else
                mNonCompliantJustCollided = true;
        }
    }

    if (!isRagDoll)
        mOpposingContacts = CheckForConflictingContacts();

    // The drives come back to full strength over the collision effect time after the last contact.
    mCollisionPriority = maxPriority;
    // (The double 1.0 makes the binary compute this in double and round it.)
    mDriveStrength = (collisionEffectTime == 0.0f) ? 1.0 : 1.0f - rw::math::fpu::Clamp(mCollisionTimer / collisionEffectTime, 0.0f, 1.0f);

    if (kDebugAlwayCollide)
    {
        mDriveStrength = 0.0f;
        mCompliantJustCollided = true;
    }

    mCompliantActive = mDriveStrength < 1.0f;
}

/**
  \brief Checks for two compliant contacts pushing the skeleton from opposite sides (normals more
         than about 135 degrees apart, the second contact's bone behind the first one's normal).
  \return Whether such a pair of contacts exists.
*/
// 0x82D8F310
#line 416
bool SkeletonCollision::CheckForConflictingContacts()
{
    const rw::math::vpu::VecFloat kOpposingDot(-0.7f);
    const rw::math::vpu::VecFloat kZero(0.0f);

    for (int partA = SKELETON_COLLISION_START; partA < NUM_SKELETON_COLLISION_PARTS; ++partA)
    {
        if (mContactForce[partA] > 0.0f)
        {
            const SkeletonData::PartIndex boneA = mContactBone[partA];

            if (mIsCompliant[boneA])
            {
                for (int partB = SKELETON_COLLISION_START; partB < NUM_SKELETON_COLLISION_PARTS; ++partB)
                {
                    if (mContactForce[partB] > 0.0f && partB != partA)
                    {
                        const SkeletonData::PartIndex boneB = mContactBone[partB];

                        if (mIsCompliant[boneB])
                        {
                            const rw::math::vpu::Vector3 normalA = mContactNormal[partA];
                            if (rw::math::vpu::Dot(normalA, mContactNormal[partB]) < kOpposingDot)
                            {
                                // Opposing only if the second bone lies behind the first contact's normal.
                                if (rw::math::vpu::Dot(mSkeletonBody->GetPosition(boneB).GetW() - mSkeletonBody->GetPosition(boneA).GetW(), normalA) < kZero)
                                    return true;
                            }
                        }
                    }
                }
            }
        }
    }

    return false;
}

/**
  \brief Decides whether a contact is with the ground under the skater: close to the ground plane
         and with a normal close to the ground normal.
  \param contactInfo   The contact.
  \param groundPos     A point on the ground.
  \param groundNormal  The ground normal.
  \return Whether the contact is on the ground plane.
*/
// 0x82D94560
#line 470
bool SkeletonCollision::CalculateIsGroundPlane(ContactInfo &contactInfo, const rw::math::vpu::Vector3 &groundPos, const rw::math::vpu::Vector3 &groundNormal)
{
    const Attrib::Gen::physics_collision &attribs = *TheGlobalAttributeCollection::Get().physics_collision_default;

    const float cn = rw::math::vpu::Abs(rw::math::vpu::Dot(contactInfo.normal, groundNormal));
    const float dist = rw::math::vpu::Abs(rw::math::vpu::Dot(groundNormal, contactInfo.pos - groundPos));

    bool isGroundPlane = dist < attribs.GroundPlaneMaxDist() && cn > attribs.GroundPlaneMaxAngle();

    if (kShowGroundPlane)
    {
        TheDebugOverlay::Get().DrawLine3D(contactInfo.pos, contactInfo.pos + contactInfo.normal, 1, xcore::tRGBA::kWhite, 10);
        TheDebugOverlay::Get().DrawSphere(groundPos, 0.02f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        TheDebugOverlay::Get().DrawSphere(contactInfo.pos, 0.06f, xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 1);

        if (isGroundPlane)
        {
#line 489
            XCORE_PRINT("Physics", "GroundPlane dist=%1.3f, cn=%1.3f\n", dist, cn);
        }
        else
        {
#line 493
            XCORE_PRINT("Physics", "NOT ground  dist=%1.3f, cn=%1.3f\n", dist, cn);
        }
    }

    return isGroundPlane;
}

/**
  \brief Projects a displacement onto the ground plane and turns it towards the middle of the
         directions of this frame's contact normals that lie within 90 degrees of it, scaled by the
         cosine of that turn (zero when no normal is within range).
  \param displacement  The displacement.
  \param groundNormal  The ground normal (the rotation axis).
  \return The adjusted displacement on the ground plane.
*/
// 0x82D948D0
#line 506
rw::math::vpu::Vector3 SkeletonCollision::CalculateNormalDisplacement(const rw::math::vpu::Vector3 &displacement, const rw::math::vpu::Vector3 &groundNormal)
{
    // The lower bound is a literal in the binary, the upper one rwmath's HALF_PI constant.
    const float kMinusHalfPi = -1.57079637f;
    float minAngle = rw::math::fpu::HALF_PI;
    float maxAngle = kMinusHalfPi;

    rw::math::vpu::Vector3 result = displacement - groundNormal * rw::math::vpu::Dot(displacement, groundNormal);
    const rw::math::vpu::Vector3 dsp = Math::NormalizeSafe(result);

    // NormalizeSafe gives zero for a displacement (almost) along the ground normal.
    if (!(rw::math::vpu::MagnitudeSquared(dsp) < 0.1f))
    {
        bool foundNormal = false;
        for (int normalIdx = 0; normalIdx < mNumNormals; ++normalIdx)
        {
            rw::math::vpu::Vector3 normal = mNormalInfo[normalIdx].mNormal - groundNormal * rw::math::vpu::Dot(mNormalInfo[normalIdx].mNormal, groundNormal);
            normal = Math::NormalizeSafe(normal);

            if (!(rw::math::vpu::MagnitudeSquared(normal) < 0.1f))
            {
                const float angle = rw::math::vpu::NormalizeAngle(Math::AngleBetweenVectors(dsp, normal, groundNormal));
                if (angle > kMinusHalfPi && angle < rw::math::fpu::HALF_PI)
                {
                    if (angle < minAngle)
                        minAngle = angle;
                    if (angle > maxAngle)
                        maxAngle = angle;
                    foundNormal = true;
                }
            }
        }

        const float medianAngle = (maxAngle + minAngle) * 0.5f;
        float scale = 0.0f;
        if (foundNormal)
            scale = rw::math::vpu::Cos(rw::math::vpu::VecFloat(medianAngle));

        const rw::math::vpu::Matrix33 tmp = Math::RotateAroundArbitraryAxis(rw::math::vpu::GetMatrix33_Identity(), groundNormal, rw::math::vpu::VecFloat(medianAngle));
        result = result * tmp * scale;
    }

    return result;
}

/**
  \brief Clears every per-bone and per-part contact value, the wipeout totals and the flags.
*/
// 0x82D8F508
#line 565
void SkeletonCollision::Reset()
{
    mHitVehicle = false;
    mOpposingContacts = false;

    for (int bone = 0; bone < SkeletonData::NUM_PHYSICS_BONES; ++bone)
    {
        mTimeSinceCollision[bone] = 0.0f;
        mPriority[bone] = 0.0f;
        mJustCollided[bone] = false;
        mIsCompliant[bone] = false;
        mContactStress[bone] = 0.0f;
    }

    for (int part = SKELETON_COLLISION_START; part < NUM_SKELETON_COLLISION_PARTS; ++part)
    {
        mContactForce[part] = 0.0f;
        mContactFrictionForce[part] = 0.0f;
        mSlideSpeed[part] = 0.0f;
        mContactNormal[part] = rw::math::vpu::GetVector3_Zero();
        mContactBone[part] = SkeletonData::INVALID_PART_INDEX;
        mAudioSurfaceType[part] = pegasus::eAudioSurfaceType_Undefined;
    }

    mContactForceTotalDuringWipeout = 0.0f;
    mUnrideableContact = false;
    mSlideForceTotalDuringWipeout = 0.0f;
    mNonCompliantJustCollided = false;
    mCollisionTimer = 0.0f;
    mCompliantJustCollided = false;
    mDriveStrength = 0.0f;
    mIsWipingOut = false;
    mCollisionPriority = 0.0f;
    mNumNormals = 0;
    mTimeInWipeout = 0.0f;
    mSkaterContact = 0.0f;
    mVehicleContact = 0.0f;
    mPedestrianContact = 0.0f;
}

/**
  \brief Sets up the groin (on the hips) and face (on the neck) contact spheres from the collision
         attributes.
*/
// 0x82D94C70
#line 610
void SkeletonCollision::InitSpecificBodyParts()
{
    mSpecificBodyParts.mPartIndex[SPECIFIC_BODY_PART_GROIN] = SkeletonData::PART_HIPS;
    mSpecificBodyParts.mPartIndex[SPECIFIC_BODY_PART_FACE] = SkeletonData::PART_NECK1;
    mSpecificBodyParts.mOffset[SPECIFIC_BODY_PART_GROIN] = TheGlobalAttributeCollection::Get().physics_collision_default->GroinLocalOffset();
    mSpecificBodyParts.mOffset[SPECIFIC_BODY_PART_FACE] = TheGlobalAttributeCollection::Get().physics_collision_default->FaceLocalOffset();
    const float groinRadius = TheGlobalAttributeCollection::Get().physics_collision_default->GroinRadius();
    mSpecificBodyParts.mRadiusSquared[SPECIFIC_BODY_PART_GROIN] = groinRadius * groinRadius;
    const float faceRadius = TheGlobalAttributeCollection::Get().physics_collision_default->FaceRadius();
    mSpecificBodyParts.mRadiusSquared[SPECIFIC_BODY_PART_FACE] = faceRadius * faceRadius;
    mSpecificBodyParts.mWorldPos[SPECIFIC_BODY_PART_GROIN] = rw::math::vpu::GetVector3_Zero();
    mSpecificBodyParts.mWorldPos[SPECIFIC_BODY_PART_FACE] = rw::math::vpu::GetVector3_Zero();
}

/**
  \brief Moves the groin and face contact spheres to their parts' current transforms and clears
         this frame's contacts; a recent contact is only remembered while wiping out.
*/
// 0x82D94E00
#line 625
void SkeletonCollision::UpdateSpecificBodyParts()
{
    // The debug display re-reads the attributes so they can be tuned live.
    if (kDrawBodyPartCollision)
        InitSpecificBodyParts();

    for (int bodyPart = 0; bodyPart < NUM_SPECIFIC_BODY_PARTS; ++bodyPart)
    {
        mSpecificBodyParts.mRecentContact[bodyPart] = mSpecificBodyParts.mRecentContact[bodyPart] && mIsWipingOut;
        mSpecificBodyParts.mContact[bodyPart] = false;
        mSpecificBodyParts.mWorldPos[bodyPart] = rw::math::vpu::TransformPoint(mSpecificBodyParts.mOffset[bodyPart], mSkeletonState.GetPartTransform(mSpecificBodyParts.mPartIndex[bodyPart]));

        if (kDrawBodyPartCollision)
        {
            TheDebugOverlay::Get().DrawSphere(mSpecificBodyParts.mWorldPos[bodyPart], rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(mSpecificBodyParts.mRadiusSquared[bodyPart])), xcore::tRGBA::kRed, xcore::tRGBA::kYellow, 1);
        }
    }
}

/**
  \brief Writes the skeleton's collision info to the physics output: damage levels, per-part
         contact force (normalised to 0..1), slide speed, surface and broken flags, the wipeout
         force totals, the special body part contacts and the vehicle and skater impacts; raises
         the damage level of every part hit hard enough.
  \param physOut_outArg  The physics output to fill.
*/
// 0x82D95030
#line 653
void SkeletonCollision::FillPhysOut_AudioCollisionInfo(PhysOut *physOut_outArg)
{
    const Attrib::Gen::physics_collision &attribs = *TheGlobalAttributeCollection::Get().physics_collision_default;
    const float scoreMax = attribs.ScoreMax();
    const float scoreScalarContact = attribs.ScoreScalarContact();
    const float scoreScalarSlide = attribs.ScoreScalarSlide();
    const float forceToBreakBone = attribs.ForceToBreakBone();
    const float forceToSprain = attribs.ForceToSprain();
    const float forceToBruise = attribs.ForceToBruise();
    const float forceScalar = attribs.ForceScalar();

    SkeletonCollisionInfo &collisionInfo = physOut_outArg->GetCollision()->ManageSkeletonCollisionInfo();
    collisionInfo.SetUnrideableContact(mUnrideableContact);

    for (SkeletonData::PartIndex bone = SkeletonData::FIRST_PART_INDEX; bone < SkeletonData::NUM_PART_INDEX; ++bone)
    {
        collisionInfo.mDamageLevel[bone] = mDamageLevel[bone];
    }

    int textY = 270;

    for (int part = SKELETON_COLLISION_START; part < NUM_SKELETON_COLLISION_PARTS; ++part)
    {
        const SkeletonData::PartIndex bone = mContactBone[part];
        float acceleration = 0.0f;
        collisionInfo.mSlideSpeed[part] = 0.0f;
        collisionInfo.mContactForce[part] = 0.0f;

        if (bone != SkeletonData::INVALID_PART_INDEX)
        {
            const float slideSpeed = mSlideSpeed[part];
            const rw::math::vpu::Vector3 velocityDelta = mSkeletonState.GetPartVelocityDelta(bone);
            const float mass = mSkeletonState.GetPartMass(bone);

            // Only real hits and real slides count towards the wipeout totals.
            const float isHit = (static_cast<float>(rw::math::vpu::MagnitudeSquared(velocityDelta)) > 0.1f) ? 1.0f : 0.0f;
            const float isSliding = (slideSpeed > 0.5f) ? 1.0f : 0.0f;

            acceleration = rw::math::vpu::Abs(rw::math::vpu::Dot(velocityDelta, mContactNormal[part]));
            const float contactScale = 1.0f / scoreMax * scoreScalarContact;
            const float slideScale = 1.0f / scoreMax * scoreScalarSlide;
            mSlideForceTotalDuringWipeout += slideScale * isSliding * slideSpeed;
            mContactForceTotalDuringWipeout += contactScale * acceleration * isHit;

            collisionInfo.mSlideSpeed[part] = slideSpeed;
            collisionInfo.mContactForce[part] = rw::math::fpu::Clamp(rw::math::fpu::Max(acceleration * mass * forceScalar, 0.001f), 0.0f, 1.0f);
            collisionInfo.mAudioSurfaceType[part] = mAudioSurfaceType[part];

            if (acceleration > kBoneSensitivityScalar[bone] * forceToBreakBone)
            {
                mIsBroken[part] = true;
                mDamageLevel[bone] = eDAMAGELEVEL_BROKEN;
            }
            else if (acceleration > kBoneSensitivityScalar[bone] * forceToSprain)
            {
                mDamageLevel[bone] = (mDamageLevel[bone] < eDAMAGELEVEL_SPRAINED) ? eDAMAGELEVEL_SPRAINED : mDamageLevel[bone];
            }
            else if (acceleration > kBoneSensitivityScalar[bone] * forceToBruise)
            {
                mDamageLevel[bone] = (mDamageLevel[bone] < eDAMAGELEVEL_BRUISED) ? eDAMAGELEVEL_BRUISED : mDamageLevel[bone];
            }
        }

        collisionInfo.mIsBroken[part] = mIsBroken[part];

        if (kDrawAudioCollisionInfo)
        {
            const char *debugPartName[NUM_SKELETON_COLLISION_PARTS] =
            {
                "SKELETON_COLLISION_HEAD      ",
                "SKELETON_COLLISION_TORSO     ",
                "SKELETON_COLLISION_LEFTARM   ",
                "SKELETON_COLLISION_RIGHTARM  ",
                "SKELETON_COLLISION_LEFTLEG   ",
                "SKELETON_COLLISION_RIGHTLEG  ",
                "SKELETON_COLLISION_LEFTFOOT  ",
                "SKELETON_COLLISION_RIGHTFOOT ",
            };

            // Black shadow first, then the white text over it.
            TheDebugOverlay::Get().DrawText2D(401, textY + 1, xcore::tRGBA::kBlack, false, "%s slide (%f) force(%f) acc(%f) broken(%d)", debugPartName[part], collisionInfo.mSlideSpeed[part], collisionInfo.mContactForce[part], acceleration, collisionInfo.mIsBroken[part]);
            TheDebugOverlay::Get().DrawText2D(400, textY, xcore::tRGBA::kWhite, false, "%s slide (%f) force(%f) acc(%f) broken(%d)", debugPartName[part], collisionInfo.mSlideSpeed[part], collisionInfo.mContactForce[part], acceleration, collisionInfo.mIsBroken[part]);
        }

        textY += 21;
    }

    mContactForceTotalDuringWipeout = rw::math::fpu::Clamp(mContactForceTotalDuringWipeout, 0.0f, 1.0f);
    mSlideForceTotalDuringWipeout = rw::math::fpu::Clamp(mSlideForceTotalDuringWipeout, 0.0f, 1.0f);
    collisionInfo.SetFaceContact(mSpecificBodyParts.mContact[SPECIFIC_BODY_PART_FACE]);
    collisionInfo.SetGroinContact(mSpecificBodyParts.mContact[SPECIFIC_BODY_PART_GROIN]);
    collisionInfo.SetHasGroinContacted(mSpecificBodyParts.mRecentContact[SPECIFIC_BODY_PART_GROIN]);
    collisionInfo.SetHasFaceContacted(mSpecificBodyParts.mRecentContact[SPECIFIC_BODY_PART_FACE]);
    collisionInfo.SetContactForceTotalDuringWipeout(mContactForceTotalDuringWipeout);
    collisionInfo.SetSlideForceTotalDuringWipeout(mSlideForceTotalDuringWipeout);
    collisionInfo.SetTimeInWipeout(mTimeInWipeout);
    collisionInfo.SetVehicleImpact(mVehicleContact);
    collisionInfo.SetSkaterImpact(mSkaterContact);

    if (kDrawAudioCollisionInfo)
    {
        TheDebugOverlay::Get().DrawText2D(401, 231, xcore::tRGBA::kWhite, false, "ATTRIB VALS: (ContactScalar = %f,  SlideScalar = %f  Max = %f", scoreScalarContact, scoreScalarSlide, scoreMax);
        // The totals with the scalars taken out again.
        TheDebugOverlay::Get().DrawText2D(401, 251, xcore::tRGBA::kBlack, false, "TOTALS: Force=%f (%f) Slide=%f (%f) Groin (%d) Face (%d) ", mContactForceTotalDuringWipeout, 1.0f / scoreScalarContact * mContactForceTotalDuringWipeout * scoreMax, mSlideForceTotalDuringWipeout, 1.0f / scoreScalarSlide * mSlideForceTotalDuringWipeout * scoreMax, collisionInfo.HasGroinContacted(), collisionInfo.HasFaceContacted());
        TheDebugOverlay::Get().DrawText2D(400, 250, xcore::tRGBA::kWhite, false, "TOTALS: Force=%f (%f) Slide=%f (%f) Groin (%d) Face (%d) ", mContactForceTotalDuringWipeout, 1.0f / scoreScalarContact * mContactForceTotalDuringWipeout * scoreMax, mSlideForceTotalDuringWipeout, 1.0f / scoreScalarSlide * mSlideForceTotalDuringWipeout * scoreMax, collisionInfo.HasGroinContacted(), collisionInfo.HasFaceContacted());
        TheDebugOverlay::Get().DrawText2D(400, 211, xcore::tRGBA::kWhite, false, "Vehicle Contact (%f) Skater Contact (%f) Pedestrian (%f)", mVehicleContact, mSkaterContact, mPedestrianContact);

        int damageY = 0;
        for (SkeletonData::PartIndex bone = SkeletonData::FIRST_PART_INDEX; bone < SkeletonData::NUM_PART_INDEX; ++bone)
        {
            TheDebugOverlay::Get().DrawText2D(1100, damageY + 300, xcore::tRGBA::kWhite, false, "[%d] %d", bone, collisionInfo.GetPartDamageLevel(bone));
            damageY += 10;
        }
    }
}

} // namespace Physics
} // namespace Sk8
