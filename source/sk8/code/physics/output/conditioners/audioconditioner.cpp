// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Audio: derives the audio part of the physics output (wheel slide and landings, jump size,
/// angular speeds, grinds, wipeout events, averaged collision forces).
#include "audioconditioner.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "generated/attribsys/classes/aud_contacts.h"
#include "generated/attribsys/classes/aud_wheelslide.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "util/globalattributecollection.h"
#include "scaffold/util/singletonholder.h"
#include "physics/output/conditioners/externaldata.h"

namespace Sk8 {

#line 18
static cVarIntRef kMinAirFrames("Audio_JumpTuning", "kMinAirFrames", "Min Air Frames", 5, 0, 60, NULL);
static cVarFloatRef kSmallJumpDV("Audio_JumpTuning", "kSmallJumpDV", "Min Jump Delta", 0.0, 0.0, 2.65f, NULL);
static cVarFloatRef kLargeJumpDV("Audio_JumpTuning", "kLargeJumpDV", "Max Jump Delta", 2.65f, 0.0, 10.0, NULL);

namespace Physics {

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

/**
  \brief Starts from the physics output's current wipeout state, everything else reset.
  \param physOut  The physics output it conditions.
*/
// 0x82D5CF98
#line 31
PhysOutConditioner_Audio::PhysOutConditioner_Audio(PhysOut *physOut)
    : IPhysOutConditioner(physOut), mIsWipingOut(GetPhysOutVar(physOut, State, IsWipingOut))
{
    Reset();
}

/**
  \brief Wheels in contact and at rest, an identity deck, no grind, and cleared collision histories.
*/
// 0x82D59BF8
#line 40
void PhysOutConditioner_Audio::Reset()
{
    const rw::math::vpu::Vector3 zero = rw::math::vpu::GetVector3_Zero();
    mDeckTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    collisionInfoIndex = 0;
    boardCollisionInfoIndex = 0;
    mLastGrindImpactSpeed = 0.0f;
    mGrindType = GRIND_TYPE_NONE;
    mGrindAudioSurfaceType = pegasus::eAudioSurfaceType_Undefined;

    for (int wheel = 0; wheel < 4; ++wheel)
    {
        mWheelInContact[wheel] = true;
        mNumFramesInAir[wheel] = 0;
        mWheelVelocity[wheel] = zero;
    }

    mTorsoAngularVelocity = zero;

    for (int i = 0; i < 4; ++i)
    {
        skeletonCollisionInfo[i].Reset();
        boardCollisionInfo[i] = 0.0f;
    }
}

/**
  \brief Raises the just-wiped-out and just-respawned events when the wipeout state changes.
*/
// 0x82D55088
#line 66
void PhysOutConditioner_Audio::UpdateWipeoutStatus()
{
    const bool isWipingOut = GetPhysOutVar(GetPhysOut(), State, IsWipingOut); const bool justWipedOut = !mIsWipingOut && isWipingOut;
    const bool justRespawned = mIsWipingOut && !isWipingOut;


    GetPhysOut()->GetAudio()->SetJustWipedOut(justWipedOut);


    GetPhysOut()->GetAudio()->SetJustRespawned(justRespawned);
    mIsWipingOut = isWipingOut;
}

/**
  \brief Updates every audio output.
*/
// 0x82D65398
#line 79
void PhysOutConditioner_Audio::Update(const PhysOutConditionerExternalInput &externalInput)
{
    PROFILE_SCOPE(PhysOutConditioner_Audio);

    UpdateWheelSlide();
    UpdateWheelLanding();
    UpdateJump();
    UpdateAngularVelocity();
    UpdateGrinds();
    UpdateAveragedCollisionInfo();
    UpdateAveragedBoardCollisionInfo();
    UpdateWipeoutStatus();
}

/**
  \brief The jump size for the audio: the jump's velocity change mapped from [kSmallJumpDV, kLargeJumpDV] to [0, 1].
*/
// 0x82D59D48
#line 103
void PhysOutConditioner_Audio::UpdateJump()
{
    const float jumpDV = rw::math::vpu::Magnitude(GetPhysOutVar(GetPhysOut(), Air, JumpDV)); GetPhysOut()->GetAudio()->SetJumpFraction(jumpDV < kSmallJumpDV ? 0.0f : jumpDV > kLargeJumpDV ? 1.0f : (jumpDV - kSmallJumpDV) / (kLargeJumpDV - kSmallJumpDV));
}

/**
  \brief The wheel slide for the audio: the board's sideways speed above the slide threshold, as a fraction of the
         maximum slide speed; none without wheel contact.
*/
// 0x82D5D038
#line 111
void PhysOutConditioner_Audio::UpdateWheelSlide()
{
    if (GetPhysOutVar(GetPhysOut(), Collision, NumWheelsInContact) > 0)
    {
        const Attrib::Gen::aud_wheelslide &wheelSlide = *TheGlobalAttributeCollection::Get().aud_wheelslide_default;


        const float sideSpeed = rw::math::vpu::Dot(GetPhysOutVar(GetPhysOut(), SkateboardMotion, DeckVelocity), GetPhysOutVar(GetPhysOut(), SkateboardReckoning, Transform).xAxis);

        float slide = fabsf(sideSpeed) - wheelSlide.WheelSlideSpeedThreshold();

        slide = rw::math::vpu::Max(slide, 0.0f) / wheelSlide.WheelSlideMaxSpeed();
        if (slide > 1.0f)
        {
            slide = 1.0f;
        }
        GetPhysOut()->GetAudio()->SetWheelSlide(slide);
    }
    else
    {
        GetPhysOut()->GetAudio()->SetWheelSlide(0.0f);
    }
}

/**
  \brief Wheel landings for the audio: a wheel that touches down after more than kMinAirFrames frames in the air
         lands with an impact strength from its speed into the contact normal (1 at the full impact speed).
*/
// 0x82D5D178
#line 135
void PhysOutConditioner_Audio::UpdateWheelLanding()
{











    tWheelLanding &physOutWheelLanding = GetPhysOut()->GetAudio()->ManageWheelLanding();
    GetPhysOut()->GetAudio()->ManagePrevWheelLanding() = physOutWheelLanding;




























    rw::math::vpu::Vector3 wheelVelocity[4];
    bool wheelInContact[4];
    for (int wheel = 0; wheel < 4; ++wheel)
    {
        const bool wasInContact = mWheelInContact[wheel];
        wheelInContact[wheel] = GetPhysOut()->GetCollision()->GetIsWheelInContact(static_cast<eWheelIndex>(wheel));
        wheelVelocity[wheel] = GetPhysOut()->GetSkateboardMotion()->GetWheelLinearVelocity(static_cast<eWheelIndex>(wheel));
        if (!wasInContact && mNumFramesInAir[wheel] > kMinAirFrames)
        {
            physOutWheelLanding.mLanded[wheel] = false;
        }
        if (wheelInContact[wheel] && !mWheelInContact[wheel] && mNumFramesInAir[wheel] > kMinAirFrames)
        {
            // Landing: the speed the wheel had into the surface, against the full impact speed.
            const float fullImpactSpeed = TheGlobalAttributeCollection::Get().aud_contacts_default->Full_Impact_Speed();
            const float impactSpeed = rw::math::vpu::Max(static_cast<float>(-rw::math::vpu::Dot(GetPhysOut()->GetCollision()->GetWheelContactNormal(static_cast<eWheelIndex>(wheel)), mWheelVelocity[wheel])), 0.0f);
            physOutWheelLanding.mImpactStrength[wheel] = rw::math::vpu::Min(impactSpeed / fullImpactSpeed, 1.0f);
            physOutWheelLanding.mLanded[wheel] = true;
        }
        mWheelInContact[wheel] = wheelInContact[wheel];
        mWheelVelocity[wheel] = wheelVelocity[wheel];
        mNumFramesInAir[wheel] = wheelInContact[wheel] ? 0 : mNumFramesInAir[wheel] + 1;
    }
}

/**
  \brief The skeleton's torso angular velocity change, and the deck's angular velocity in deck space for the audio.
*/
// 0x82D59E58
#line 197
void PhysOutConditioner_Audio::UpdateAngularVelocity()
{
    const rw::math::vpu::Vector3 torsoAngularVelocity = GetPhysOutVar(GetPhysOut(), Skeleton, SkeletonTorsoAngularVel);
    GetPhysOut()->GetSkeleton()->SetSkeletonTorsoAngularVelDelta(torsoAngularVelocity - mTorsoAngularVelocity);
    mTorsoAngularVelocity = torsoAngularVelocity;
    rw::math::vpu::VecFloat determinant;
    const rw::math::vpu::Matrix44Affine invDeckTransform = rw::math::vpu::Inverse(GetPhysOutVar(GetPhysOut(), SkateboardReckoning, Transform), determinant);


    GetPhysOut()->GetAudio()->SetDeckLocalXYZAngularSpeed(rw::math::vpu::TransformVector(GetPhysOutVar(GetPhysOut(), SkateboardMotion, DeckAngularVelocity), invDeckTransform));
}

/**
  \brief The grind for the audio: its type and surface (kept from the last grind), whether the skater grinds (a
         grind state, or hanging on a primitive in the nonspecific state), and the last impact speed.
*/
// 0x82D55110
#line 211
void PhysOutConditioner_Audio::UpdateGrinds()
{
    if (GetPhysOutVar(GetPhysOut(), Grinds, IsGrinding))
    {
        mGrindType = GetPhysOutVar(GetPhysOut(), Grinds, GrindType);
        mGrindAudioSurfaceType = GetPhysOutVar(GetPhysOut(), Grinds, GrindAudioSurfaceType);
    }


    bool isGrinding = GetPhysOutVar(GetPhysOut(), State, PhysicsStateCategory) == PHYSICS_CATEGORY_GRIND;

    if (!isGrinding)
    {



        isGrinding = GetPhysOutVar(GetPhysOut(), State, PhysicsState) == PHYSICS_STATE_NONSPECIFIC && GetPhysOutVar(GetPhysOut(), Grinds, HangPrimitiveExists);
    }



    GetPhysOut()->GetAudio()->SetIsGrinding(isGrinding);
    GetPhysOut()->GetAudio()->SetGrindType(mGrindType);
    GetPhysOut()->GetAudio()->SetGrindAudioSurfaceType(mGrindAudioSurfaceType);

    const float grindImpactSpeed = GetPhysOutVar(GetPhysOut(), Grinds, GrindImpactSpeed);


    if (grindImpactSpeed > 0.0f)
    {
        GetPhysOut()->GetAudio()->SetGrindImpactSpeed(grindImpactSpeed);
        mLastGrindImpactSpeed = grindImpactSpeed;
    }
    else
    {

        GetPhysOut()->GetAudio()->SetGrindImpactSpeed(mLastGrindImpactSpeed);
    }
}

/**
  \brief Keeps the last four skeleton collision infos and gives the audio their per-part maximum contact force.
*/
// 0x82D59F40
#line 246
void PhysOutConditioner_Audio::UpdateAveragedCollisionInfo()
{
    const SkeletonCollisionInfoAudio collisionInfo = GetPhysOutVar(GetPhysOut(), Collision, SkeletonCollisionInfo);

    skeletonCollisionInfo[collisionInfoIndex] = collisionInfo;
    collisionInfoIndex = (collisionInfoIndex + 1) % 4;

    SkeletonCollisionInfoAudio averagedInfo = collisionInfo;

    for (int part = SKELETON_COLLISION_HEAD; part < NUM_SKELETON_COLLISION_PARTS; ++part)
    {
        averagedInfo.SetContactForce(static_cast<SkeletonCollisionPart>(part), GetMaxValueForPart(static_cast<SkeletonCollisionPart>(part)));
    }


    GetPhysOut()->GetAudio()->SetAveragedSkeletonCollisionInfo(averagedInfo);
}

/**
  \brief The largest contact force of a skeleton part over the last four updates.
  \param part  The skeleton part.
  \return      The largest contact force.
*/
// 0x82D55210
#line 264
float PhysOutConditioner_Audio::GetMaxValueForPart(SkeletonCollisionPart part)
{
    float maxValue = skeletonCollisionInfo[0].GetContactForce(part);
    for (int i = 1; i < 4; ++i)
    {

        if (skeletonCollisionInfo[i].GetContactForce(part) > maxValue)
        {
            maxValue = skeletonCollisionInfo[i].GetContactForce(part);
        }
    }

    return maxValue;
}

/**
  \brief Keeps the last four deck contact forces and gives the audio their maximum.
*/
// 0x82D55328
#line 278
void PhysOutConditioner_Audio::UpdateAveragedBoardCollisionInfo()
{
    boardCollisionInfo[boardCollisionInfoIndex] = GetPhysOutVar(GetPhysOut(), Collision, DeckContactForce);
    boardCollisionInfoIndex = (boardCollisionInfoIndex + 1) % 4;

    float maxForce = boardCollisionInfo[0];


    for (int i = 1; i < 4; ++i)
    {
        if (boardCollisionInfo[i] > maxForce)
        {
            maxForce = boardCollisionInfo[i];
        }
    }
    GetPhysOut()->GetAudio()->SetAveragedDeckContactForce(maxForce);
}

} // namespace Physics
} // namespace Sk8
