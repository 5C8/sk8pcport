// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::Reckoning: the skater's filtered orientation. Blends the up vector between the ground normal, the
/// dynamic up and world up, integrates body spin and flips in the air, and builds the skater transforms and the
/// animation tilt from them.
#include "physicsreckoning.h"

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicsutility.h"
#include "physics/privatephysdata.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
#include "util/synclog.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Physics {

#line 23
static cVarBoolRef kShowReckoningInfo("Physics_Reckoning", "kShowReckoningInfo", "Show Reckoning Info", false, NULL);
static cVarBoolRef kShowBodyTiltInfo("Physics_Reckoning", "kShowBodyTiltInfo", "Show BodyTilt Info", false, NULL);
static cVarBoolRef kShowCoffinInfo("Physics_Reckoning", "kShowCoffinInfo", "Show Coffin Info", false, NULL);

/**
  \brief Constructor: identity transforms, the up vectors on world up, heading along x, and the three filters from
         the attributes.
  \param processedPhysIn  The processed physics input.
*/
// 0x82DD40C0
#line 28
Reckoning::Reckoning(const ProcessedPhysIn *processedPhysIn)
: mAttribs(PHYSICS_COLLECTION_DEFAULT, 0),
  mProcessedPhysIn(processedPhysIn),
  mGroundTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
  mTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
  mTransformNoFlip(rw::math::vpu::GetMatrix44Affine_Identity()),
  mInverseTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
  mFlipTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
  mBodySpinTransform(rw::math::vpu::GetMatrix44Affine_Identity()),
  mDynamicUpVector(0.0f, 1.0f, 0.0f),
  mUpVector(0.0f, 1.0f, 0.0f),
  mUpVectorTarget(0.0f, 1.0f, 0.0f),
  mUpVectorSpeed(0.0f, 0.0f, 0.0f),
  mHeading(1.0f, 0.0f, 0.0f),
  mGroundNormal(0.0f, 1.0f, 0.0f),
  mFlipAxis(1.0f, 0.0f, 0.0f),
  mAnimTilt(0.0f, 0.0f, 0.0f),
  mAnimTiltSpeed(0.0f, 0.0f, 0.0f),
  mGroundNormalFilter(mAttribs.GroundNormalSmoothing(), rw::math::vpu::GetVector3_YAxis()),
  mUpVectorFilterGroundSlow(mAttribs.UpVectorSmoothingSlow(), rw::math::vpu::GetVector3_YAxis()),
  mUpVectorFilterGroundFast(mAttribs.UpVectorSmoothingFast(), rw::math::vpu::GetVector3_YAxis()),
  mBodySpinAngle(0.0f),
  mBodySpinSpeed(0.0f),
  mDynamicLean(0.0f),
  mGroundBlendValue(0.0f),
  mBodyFlipAngle(0.0f),
  mBodyFlipSpeed(0.0f),
  mTargetBodyFlipSpeed(0.0f),
  mIsFlipping(false),
  mIsFrontFlipping(false)
{
}

/**
  \brief Puts the up vectors back on world up, the heading along x and clears spin, lean and tilt (flips are reset by
         ResetFlipping).
*/
// 0x82DD4490
#line 66
void Reckoning::Reset()
{
    mUpVector = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    mUpVectorTarget = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    mDynamicUpVector = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    mUpVectorSpeed = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mBodySpinAngle = 0.0f;
    mBodySpinSpeed = 0.0f;
    mDynamicLean = 0.0f;
    mGroundBlendValue = 0.0f;
    mHeading = rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f);
    mGroundNormal = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    mAnimTilt = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mAnimTiltSpeed = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief One frame in the air: the up vector turns towards a blend of itself and the ground normal, by no more than
         the angle Air_MaxUpVectAngleDelta allows for the centre of mass's distance from the deck; body spin turns the
         heading (and flips are integrated) about it.
  \param groundNormal         The ground normal below the skater.
  \param normalBlend          How much of the ground normal goes into the up vector (0 to 1).
  \param targetBodySpinSpeed  The body spin speed to approach.
  \param targetBodyFlipSpeed  The flip speed to approach (while flipping).
*/
// 0x82DED850
#line 90
void Reckoning::UpdateAirStates(const rw::math::vpu::Vector3 &groundNormal, float normalBlend, float targetBodySpinSpeed, float targetBodyFlipSpeed)
{
    mDynamicUpVector = mUpVector;
    rw::math::vpu::Vector3 upVector = mUpVector;
    mDynamicLean = 0.0f;
    mGroundBlendValue = 0.0f;

    UpdateGroundNormal(groundNormal);
    UpdateBodySpin(targetBodySpinSpeed);
    if (mIsFlipping)
    {
        UpdateBodyFlip(targetBodyFlipSpeed);
    }

    upVector = rw::math::vpu::Normalize(mGroundNormal * normalBlend + upVector * (1.0f - normalBlend));

    // The further the centre of mass is from the deck, the less the up vector may turn in one frame.
    const float comDist = rw::math::vpu::Magnitude(mProcessedPhysIn->mComToDeck);
    const float maxAngle = mAttribs.Air_MaxUpVectAngleDelta().Evaluate(comDist);
    const float angle = Math::AngleBetweenVectors(upVector, mUpVector);

    if (kShowReckoningInfo)
    {
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2D(200, 380, xcore::tRGBA(0.5f, 1.0f, 0.5f, 1.0f), false, "comDist=%f, angularSpeed(unclamped)=%f, max=%f", comDist, angle, maxAngle);
    }

    rw::math::vpu::Vector3 newUpVector(0.0f, 1.0f, 0.0f);
    if (angle > maxAngle)
    {
        newUpVector = PhysicsUtility::ClampVectorWithinAngleRange(upVector, mUpVector, maxAngle);
    }
    else
    {
        newUpVector = upVector;
    }
    newUpVector = Math::NormalizeSafe(newUpVector, mUpVector);

    mUpVectorSpeed = newUpVector - mUpVector;
    mUpVector = newUpVector;
    mUpVectorTarget = newUpVector;

    if (!mIsFlipping)
    {
        // Body spin turns the heading about the up vector.
        const rw::math::vpu::Matrix44Affine tempMtx = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(mUpVector, rw::math::vpu::VecFloat(mProcessedPhysIn->mTimeDelta * mBodySpinSpeed));
        mHeading = rw::math::vpu::TransformVector(mHeading, tempMtx);
    }

    MaintainFilters();
    CalculateTransform();
    CalculateAirTilt();
}

/**
  \brief The animation tilt in the air (the air graphs).
*/
// 0x82DE9E28
#line 155
void Reckoning::CalculateAirTilt()
{
    CalculateTilt(mAttribs.TiltVsRotAir(), mAttribs.TiltVsSlopeAir());
}

/**
  \brief The animation tilt on the ground (the ground graphs).
*/
// 0x82DE9E40
#line 160
void Reckoning::CalculateGroundTilt()
{
    CalculateTilt(mAttribs.TiltVsRotGround(), mAttribs.TiltVsSlopeGround());
}

/**
  \brief Sets mAnimTilt (a roll about x): the rotation graph of how far the skater's z axis is turned across the slope
         (-1 to 1, mirrored when the board is flipped), scaled by the slope graph of how steep the skater's up is.
  \param pointGraphRot    Tilt against the rotation across the slope (0 to 1).
  \param pointGraphSlope  Scale against the slope (0 flat to 1 vertical).
*/
// 0x82DE00E8
#line 166
void Reckoning::CalculateTilt(const Sk8::PointGraphData8 &pointGraphRot, const Sk8::PointGraphData8 &pointGraphSlope)
{
    rw::math::vpu::Vector3 yAxis = mTransformNoFlip.yAxis;
    // World up less its part along the skater's up: the down-slope direction in the skater's plane.
    const rw::math::vpu::Vector3 upAlongY = yAxis * rw::math::vpu::Dot(yAxis, rw::math::vpu::GetVector3_YAxis());
    const rw::math::vpu::Vector3 upAcrossY = rw::math::vpu::GetVector3_YAxis() - upAlongY;

    if (static_cast<float>(rw::math::vpu::MagnitudeSquared(upAcrossY)) > 0.0005f)
    {
        float rotAngle = 0.0f;
        if (rw::math::vpu::GetVector3_YAxis() != upAlongY)
        {
            rotAngle = Math::AngleBetweenVectors(mTransformNoFlip.zAxis, rw::math::vpu::Normalize(upAcrossY), yAxis);
        }

        // 0 when z points down or up the slope, +-1 when it points across it.
        float rotRatio = (rw::math::vpu::Abs(rw::math::vpu::NormalizeAngle(rw::math::vpu::VecFloat(rotAngle - rw::math::fpu::HALF_PI))) - rw::math::fpu::HALF_PI) * -1.0f;
        rotRatio = rotRatio * 0.63661975f;
        if (mProcessedPhysIn->mSkateboardFlipped)
        {
            rotRatio = -rotRatio;
        }

        // 0 on flat ground, 1 on a vertical wall.
        const float slope = rw::math::vpu::VecFloat(rw::math::fpu::HALF_PI - static_cast<float>(rw::math::vpu::ASin(yAxis.GetY()))) * 0.63661975f;

        const float rotTilt = pointGraphRot.Evaluate(rw::math::fpu::Abs(rotRatio));
        const float slopeScale = pointGraphSlope.Evaluate(rw::math::fpu::Abs(slope));
        const float tilt = Math::Fsel(rotRatio, rotTilt, -rotTilt) * slopeScale;

        if (kShowBodyTiltInfo)
        {
            TheDebugOverlay::Get().DrawText2D(600, 540, xcore::tRGBA::kRed, true, "Angle: %f (%f)", rotTilt, rotRatio);
            TheDebugOverlay::Get().DrawText2D(600, 560, xcore::tRGBA::kRed, true, "Slope: %f (%f)", slopeScale, slope);
        }

        mAnimTilt = rw::math::vpu::Vector3(tilt, 0.0f, 0.0f);
    }
}

/**
  \brief One frame of grinding: the up vector is the grind normal blended into the last up vector, the heading is
         given, and there is no up vector speed, lean or flip.
  \param grindNormal  The grind's normal.
  \param heading      The heading along the grind.
  \param smoothing    How much of the last up vector is kept (0 to 1).
*/
// 0x82DE9E58
#line 351
void Reckoning::UpdateGrindStates(const rw::math::vpu::Vector3 &grindNormal, const rw::math::vpu::Vector3 &heading, float smoothing)
{
    XCORE_ASSERT(mIsFlipping == false);

    mDynamicUpVector = mUpVector;
    rw::math::vpu::Vector3 lastUpVector = mUpVector;
    mDynamicLean = 0.0f;
    mGroundBlendValue = 0.0f;
    mUpVectorSpeed = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    const rw::math::vpu::Vector3 targetNormal = grindNormal;

    UpdateGroundNormal(grindNormal);

    mHeading = heading;
    lastUpVector = lastUpVector * smoothing + targetNormal * (1.0f - smoothing);
    mUpVector = Math::NormalizeSafe(lastUpVector, mUpVector);
    mUpVectorTarget = mUpVector;

    MaintainFilters();
    CalculateTransform();
    CalculateGroundTilt();
}

/**
  \brief Filters the ground normal (GroundNormalSmoothing) and keeps it unit length.
  \param groundNormal  This frame's ground normal.
*/
// 0x82DD4638
#line 397
void Reckoning::UpdateGroundNormal(const rw::math::vpu::Vector3 &groundNormal)
{
    mGroundNormalFilter.SetControlData(mAttribs.GroundNormalSmoothing());
    mGroundNormal = mGroundNormalFilter.Update(groundNormal);
    mGroundNormal = rw::math::vpu::Normalize(mGroundNormal);
    mGroundNormalFilter.SetVal(mGroundNormal);
}

/**
  \brief One frame on the ground with the heading given.
  \param groundNormal  The ground normal.
  \param dynamicUp     The dynamic up vector.
  \param heading       The heading.
*/
// 0x82DEF168
#line 413
void Reckoning::UpdateGroundStates(const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &dynamicUp, const rw::math::vpu::Vector3 &heading)
{
    PROFILE_FUNCTION();
    mDynamicUpVector = dynamicUp;
    mHeading = heading;
    UpdateGroundStatesFixedHeading(groundNormal, dynamicUp);
}

/**
  \brief Keeps the two ground up vector filters on the current up vector (used where the up vector is set directly).
*/
// 0x82DD4738
#line 430
void Reckoning::MaintainFilters()
{
    mUpVectorFilterGroundSlow.Update(mUpVector);
    mUpVectorFilterGroundFast.Update(mUpVector);
    mUpVectorFilterGroundSlow.SetVal(mUpVector);
    mUpVectorFilterGroundFast.SetVal(mUpVector);
}

/**
  \brief One frame on the ground, heading kept. The up vector target lies between the ground normal and world up,
         taken from the dynamic up where it falls between them, blended towards the ground normal by speed and wheel
         contact and towards the deck's up at speed. The slow and fast filters of the target are mixed by speed, and
         the up vector moves towards that mix with a capped step and a capped acceleration (sideways speed damped,
         reversals damped). Coffins keep the up vector off the skater's z.
  \param groundNormal  The ground normal.
  \param dynamicUp     The dynamic up vector.
*/
// 0x82DEA038
#line 443
void Reckoning::UpdateGroundStatesFixedHeading(const rw::math::vpu::Vector3 &groundNormal, const rw::math::vpu::Vector3 &dynamicUp)
{
    XCORE_ASSERT(mIsFlipping == false);

    // The dynamic up, less the direction from the centre of mass to the deck, about world up, then blended with the
    // ground normal (more of it the flatter the ground).
    const rw::math::vpu::Vector3 comToDeckDir = Math::NormalizeSafe(mProcessedPhysIn->mComToDeck);
    rw::math::vpu::Vector3 dynamicUpTarget = rw::math::vpu::GetVector3_YAxis() + (dynamicUp - comToDeckDir);
    const float dynamicBlend = TheGlobalAttributeCollection::Get().physics_reckoning_default->DynamicUpVsGroundY().Evaluate(groundNormal.GetY());
    dynamicUpTarget = Math::NormalizeSafe(dynamicUpTarget * dynamicBlend + mGroundNormal * (1.0f - dynamicBlend));
    mDynamicUpVector = dynamicUp;

    UpdateGroundNormal(groundNormal);

    const rw::math::vpu::Vector3 worldUp(0.0f, 1.0f, 0.0f);
    rw::math::vpu::Vector3 slopeAxis = rw::math::vpu::Cross(worldUp, mGroundNormal);
    if (rw::math::vpu::MagnitudeSquared(slopeAxis) > 0.001f)
    {
        slopeAxis = rw::math::vpu::Normalize(slopeAxis);

        // The dynamic up in the plane of the ground normal and world up.
        const rw::math::vpu::Vector3 dynamicUpInPlane = dynamicUpTarget - slopeAxis * static_cast<float>(rw::math::vpu::Dot(slopeAxis, dynamicUpTarget));
        const float dynamicToGround = Math::AngleBetweenVectors(dynamicUpInPlane, mGroundNormal);
        const float dynamicToWorld = Math::AngleBetweenVectors(dynamicUpInPlane, worldUp);
        const float groundToWorld = Math::AngleBetweenVectors(mGroundNormal, worldUp);
        const float upToWorld = Math::AngleBetweenVectors(mUpVector, worldUp);
        const float upToGround = Math::AngleBetweenVectors(mUpVector, mGroundNormal);

        // The dynamic up where it lies between the ground normal and world up, else the nearer of the two.
        const rw::math::vpu::Vector3 nearer = (dynamicToGround < dynamicToWorld) ? mGroundNormal : worldUp;
        const rw::math::vpu::Vector3 target = (dynamicToGround < groundToWorld && dynamicToWorld < groundToWorld) ? dynamicUpInPlane : nearer;

        const float approach = (mProcessedPhysIn->mDeckSpeed + 1.0f) * 0.001f;
        const rw::math::vpu::Vector3 approached = mUpVector * (1.0f - approach) + target * approach;
        // Outside the range the up vector jumps to the target; inside it, it creeps towards it.
        const rw::math::vpu::Vector3 upTarget = (upToWorld > groundToWorld || dynamicToWorld > upToWorld) ? target : approached;

        // The steeper the ground (0 flat, 1 upside down), or the faster, the more of the ground normal.
        const float slopeBlend = mAttribs.GroundVectorBlendGraph().Evaluate(rw::math::fpu::Clamp(groundToWorld * 0.31830987f, 0.0f, 1.0f));
        float groundBlend = rw::math::fpu::Max(mAttribs.GroundVectorBlendVsSpeed().Evaluate(mProcessedPhysIn->mDeckSpeed * 0.1f), slopeBlend);

        if (kShowReckoningInfo)
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawText2D(200, 380, xcore::tRGBA(0.5f, 1.0f, 0.5f, 1.0f), false, "angle dist=%f, wheels=%d, raw blend=%f", upToGround, mProcessedPhysIn->mNumWheelsInContact, groundBlend);
        }

        if (mProcessedPhysIn->mNumWheelsInContact <= mAttribs.MinWheelsToUseGroundVector())
        {
            groundBlend = 0.0f;
        }
        const float maxBlendDelta = mAttribs.GroundVMaxBlendDelta();
        mGroundBlendValue = mGroundBlendValue + rw::math::fpu::Clamp(groundBlend - mGroundBlendValue, -maxBlendDelta, maxBlendDelta);

        mUpVectorTarget = mGroundNormal * mGroundBlendValue + upTarget * (1.0f - mGroundBlendValue);
        mUpVectorTarget = Math::NormalizeSafe(mUpVectorTarget);
    }
    else
    {
        mUpVectorTarget = mGroundNormal;
    }

    mUpVectorFilterGroundSlow.SetControlData(mAttribs.UpVectorSmoothingSlow());
    mUpVectorFilterGroundFast.SetControlData(mAttribs.UpVectorSmoothingFast());

    // Rolling on all wheels and not balancing: lean the target towards the deck's up, more of it at speed.
    if (mProcessedPhysIn->mNumWheelsInContact >= 2 && mProcessedPhysIn->mBalance == 0.0f)
    {
        const float deckUsage = mAttribs.DeckAngleUsageVsSpeed().Evaluate(mProcessedPhysIn->mAbsBodySpeed);
        rw::math::vpu::Vector3 deckSide = rw::math::vpu::Cross(mProcessedPhysIn->mDeckTransform.zAxis, mGroundNormal);
        deckSide = Math::NormalizeSafe(deckSide);
        rw::math::vpu::Vector3 deckUp = mProcessedPhysIn->mDeckTransform.yAxis - deckSide * rw::math::vpu::Dot(mProcessedPhysIn->mDeckTransform.yAxis, deckSide);
        deckUp = Math::NormalizeSafe(deckUp);
        mUpVectorTarget = deckUp * deckUsage + mUpVectorTarget * (1.0f - deckUsage);
        mUpVectorTarget = Math::NormalizeSafe(mUpVectorTarget);

        if (kShowReckoningInfo)
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            const rw::math::vpu::Vector3 deckPos = mProcessedPhysIn->mDeckTransform.wAxis;
            overlay.DrawArrow(deckPos, deckPos + deckUp, xcore::tRGBA::kOrange, xcore::tRGBA(1.0f, 0.0f, 0.0f, 0.5f), 1);
            overlay.DrawText2D(200, 350, xcore::tRGBA::kOrange, false, "deck up(%f)", deckUsage);
        }
    }

    // Slow and fast filters of the target, mixed by speed.
    const rw::math::vpu::Vector3 slowUp = Math::NormalizeSafe(mUpVectorFilterGroundSlow.Update(mUpVectorTarget));
    const rw::math::vpu::Vector3 fastUp = Math::NormalizeSafe(mUpVectorFilterGroundFast.Update(mUpVectorTarget));
    const float speedScaled = mProcessedPhysIn->mDeckSpeed * 0.1f;
    const float maxAcceleration = mAttribs.UpVectorMaxAcceleration() * mProcessedPhysIn->mTimeDelta;
    const float fastShare = mAttribs.UpVectorSmoothingVsSpeed().Evaluate(speedScaled);
    const rw::math::vpu::Vector3 desiredUp = Math::NormalizeSafe(fastUp * fastShare + slowUp * (1.0f - fastShare));

    // A step towards it of no more than a fifth of the speed's max delta.
    const float maxDelta = mAttribs.UpVectorMaxDeltaVsSpeed().Evaluate(speedScaled);
    const rw::math::vpu::Vector3 toDesired = desiredUp - mUpVector;
    const float step = rw::math::fpu::Min<float>(rw::math::vpu::Magnitude(toDesired), maxDelta * 0.2f);
    const rw::math::vpu::Vector3 steppedUp = Math::NormalizeSafe(Math::NormalizeSafe(toDesired) * step + mUpVector);
    const rw::math::vpu::Vector3 upDelta = steppedUp - mUpVector;

    // The up vector speed approaches that step with a capped acceleration, its sideways part damped.
    mUpVectorSpeed += PhysicsUtility::ClampVectorWithinMaxLength(upDelta - mUpVectorSpeed, maxAcceleration);
    const float sideDamping = TheGlobalAttributeCollection::Get().physics_reckoning_default->ExtraSideDamping();
    const rw::math::vpu::Vector3 xAxis = mTransform.xAxis;
    const rw::math::vpu::Vector3 sideSpeed = xAxis * rw::math::vpu::Dot(mUpVectorSpeed, xAxis);
    mUpVectorSpeed = mUpVectorSpeed - sideSpeed + sideSpeed * sideDamping;
    mUpVector += mUpVectorSpeed;
    mUpVector = Math::NormalizeSafe(mUpVector, mUpVector);

    // Moving against the step: damp the wobble.
    if (rw::math::vpu::Dot(mUpVectorSpeed, upDelta) < 0.0f)
    {
        mUpVectorSpeed = mUpVectorSpeed * mAttribs.UpVectAntiWobbleDamping();
    }

    if (mProcessedPhysIn->mIsGenerallyDoingCoffin)
    {
        const rw::math::vpu::Vector3 coffinZ = mProcessedPhysIn->mEffectiveTransform.zAxis;
        if (static_cast<float>(rw::math::vpu::Dot(mUpVector, coffinZ)) < 0.0f)
        {
            if (kShowCoffinInfo)
            {
                TheDebugOverlay::Get().DrawText2D(450, 460, xcore::tRGBA(1.0f, 0.5f, 1.0f, 1.0f), false, "Coffin Going the wrong way");
            }
            // Take the up vector's part along the skater's z out.
            mUpVector = Math::NormalizeSafe(rw::math::vpu::Cross(coffinZ, rw::math::vpu::Cross(mUpVector, coffinZ)), mUpVector);
            mUpVectorSpeed = mUpVectorSpeed * 0.5f;
        }
    }

    mUpVectorFilterGroundSlow.SetVal(mUpVector);
    mUpVectorFilterGroundFast.SetVal(mUpVector);

    CalculateTransform();
    CalculateDynamicLean();
    CalculateGroundTilt();

    if (kShowReckoningInfo)
    {
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        const rw::math::vpu::Vector3 deckPos = mProcessedPhysIn->mDeckTransform.wAxis;
        const rw::math::vpu::Vector3 groundNormalEnd = deckPos + groundNormal;
        const rw::math::vpu::Vector3 dynamicUpEnd = deckPos + dynamicUpTarget;
        const rw::math::vpu::Vector3 filteredNormalEnd = deckPos + mGroundNormal;
        const rw::math::vpu::Vector3 upVectorTargetEnd = deckPos + mUpVectorTarget;
        const rw::math::vpu::Vector3 upVectorEnd = deckPos + mUpVector;
        overlay.DrawArrow(deckPos, groundNormalEnd, xcore::tRGBA::kBlack, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.5f), 1);
        overlay.DrawArrow(deckPos, dynamicUpEnd, xcore::tRGBA::kWhite, xcore::tRGBA(1.0f, 0.0f, 0.0f, 0.5f), 1);
        overlay.DrawArrow(deckPos, filteredNormalEnd, xcore::tRGBA::kRed, xcore::tRGBA(1.0f, 1.0f, 1.0f, 0.5f), 1);
        overlay.DrawArrow(deckPos, upVectorTargetEnd, xcore::tRGBA::kBlack, xcore::tRGBA(0.0f, 0.0f, 0.6f, 0.5f), 1);
        overlay.DrawArrow(deckPos, upVectorEnd, xcore::tRGBA::kWhite, xcore::tRGBA(0.5f, 1.0f, 0.5f, 0.5f), 1);
        overlay.DrawText2D(200, 300, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.5f), false, "ground Normal");
        overlay.DrawText2D(200, 310, xcore::tRGBA(1.0f, 0.0f, 0.0f, 0.5f), false, "dynamic up");
        overlay.DrawText2D(200, 320, xcore::tRGBA(1.0f, 1.0f, 1.0f, 0.5f), false, "groundNormal");
        overlay.DrawText2D(200, 330, xcore::tRGBA(0.0f, 0.0f, 0.6f, 0.5f), false, "up vector target");
        overlay.DrawText2D(200, 340, xcore::tRGBA(0.5f, 1.0f, 0.5f, 0.5f), false, "up vector");
    }
}

/**
  \brief Builds the transforms from the up vector and heading: the heading made square to the up vector, the flip
         applied on top (mTransformNoFlip keeps the transform without it), the inverse, and the ground transform from
         the ground normal and heading. Translations are left as they are.
*/
// 0x82DD47E0
#line 704
void Reckoning::CalculateTransform()
{
    const rw::math::vpu::Vector3 upVector = mUpVector;
    const rw::math::vpu::Vector3 xAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(upVector, mHeading));
    mHeading = rw::math::vpu::Normalize(rw::math::vpu::Cross(xAxis, upVector));
    mTransform.xAxis = xAxis;
    mTransform.yAxis = mUpVector;
    mTransform.zAxis = mHeading;
    mTransformNoFlip = mTransform;
    mTransform = rw::math::vpu::Mult(mTransform, mFlipTransform);
    mInverseTransform = rw::math::vpu::Inverse(mTransform);

    const rw::math::vpu::Vector3 groundNormal = mGroundNormal;
    const rw::math::vpu::Vector3 groundXAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(groundNormal, mHeading));
    mGroundTransform.xAxis = groundXAxis;
    mGroundTransform.yAxis = mGroundNormal;
    mGroundTransform.zAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(groundXAxis, groundNormal));
}

/**
  \brief The lean: the angle about the skater's z from the up vector to the dynamic up vector, both projected square
         to z (0 when either projection is too short).
*/
// 0x82DE0598
#line 743
void Reckoning::CalculateDynamicLean()
{
    const rw::math::vpu::Vector3 upVector = mUpVector;
    rw::math::vpu::Vector3 zAxis = mTransform.zAxis;
    const rw::math::vpu::Vector3 dynamicUpVector = mDynamicUpVector;
    const rw::math::vpu::Vector3 upFlat = upVector - zAxis * rw::math::vpu::Dot(upVector, zAxis);
    const rw::math::vpu::Vector3 dynamicUpFlat = dynamicUpVector - zAxis * rw::math::vpu::Dot(dynamicUpVector, zAxis);

    const rw::math::vpu::VecFloat minLengthSquared(0.00001f);
    rw::math::vpu::VecFloat lean(0.0f);
    if (rw::math::vpu::MagnitudeSquared(upFlat) > minLengthSquared && rw::math::vpu::MagnitudeSquared(dynamicUpFlat) > minLengthSquared)
    {
        lean = Math::Angle::Normalize(Math::AngleBetweenVectors(upFlat, dynamicUpFlat, zAxis));
    }
    mDynamicLean = lean;
}

/**
  \brief Stops body spin.
*/
// 0x82DD0170
#line 764
void Reckoning::ResetBodySpin()
{
    mBodySpinSpeed = 0.0f;
    mBodySpinAngle = 0.0f;
}

/**
  \brief Moves the body spin speed towards the target (SpinSpeedSmoothingFactor, change capped by the
         SpinSpeedMaxDelta graph of the time in state) and integrates the spin angle.
  \param targetBodySpinSpeed  The spin speed to approach.
*/
// 0x82DD4B20
#line 770
void Reckoning::UpdateBodySpin(float targetBodySpinSpeed)
{
    const float maxDelta = mAttribs.SpinSpeedMaxDelta().Evaluate(mProcessedPhysIn->mStateTimer);
    const float delta = rw::math::fpu::Clamp((targetBodySpinSpeed - mBodySpinSpeed) * mAttribs.SpinSpeedSmoothingFactor(), -maxDelta, maxDelta);
    mBodySpinSpeed = delta + mBodySpinSpeed;
    mBodySpinAngle = mProcessedPhysIn->mTimeDelta * mBodySpinSpeed + mBodySpinAngle;
}

/**
  \brief Moves the flip speed towards the target (FlipSpeedSmoothingFactor, capped at FlipMaxSpeed), integrates the
         flip angle and rebuilds the body spin and flip transforms.
  \param targetBodyFlipSpeed  The flip speed to approach.
*/
// 0x82DE0748
#line 785
void Reckoning::UpdateBodyFlip(float targetBodyFlipSpeed)
{
    mTargetBodyFlipSpeed = targetBodyFlipSpeed;
    mBodyFlipSpeed = (targetBodyFlipSpeed - mBodyFlipSpeed) * mAttribs.FlipSpeedSmoothingFactor() + mBodyFlipSpeed;
    mBodyFlipSpeed = rw::math::fpu::Clamp(mBodyFlipSpeed, -mAttribs.FlipMaxSpeed(), mAttribs.FlipMaxSpeed());
    mBodyFlipAngle = mProcessedPhysIn->mTimeDelta * mBodyFlipSpeed + mBodyFlipAngle;

    mBodySpinTransform = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(mUpVector, rw::math::vpu::VecFloat(mBodySpinAngle * mAttribs.FlipBodySpinScalar()));
    if (mBodyFlipAngle != 0.0f)
    {
        mFlipTransform = rw::math::vpu::Mult(mBodySpinTransform, rw::math::vpu::Matrix44AffineFromAxisRotationAngle(mFlipAxis, rw::math::vpu::VecFloat(mBodyFlipAngle)));
    }
}

/**
  \brief Whether a flip that has stopped turning has left the skater upside down.
  \return True when flipping, the target flip speed is 0 and the skater's up points down.
*/
// 0x82DE08E8
#line 806
bool Reckoning::DoesRequestBodyFlipWipeout()
{
    if (mIsFlipping && mTargetBodyFlipSpeed == 0.0f && mTransform.yAxis.GetY() < 0.0f)
    {
        return true;
    }
    return false;
}

/**
  \brief Starts a flip (once): the flip transform is reset and the flip axis is the skater's x (mirrored for flipped
         controls), tipped by FlipAxisAdjustment as far as the body spin input goes.
  \param forward  True for a front flip (the axis reversed).
*/
// 0x82DE0978
#line 826
void Reckoning::StartFlipping(bool forward)
{
    if (!mIsFlipping)
    {
        mFlipTransform = rw::math::vpu::GetMatrix44Affine_Identity();
        mBodyFlipSpeed = 0.0f;
        mBodyFlipAngle = 0.0f;

        rw::math::vpu::Vector3 xAxis = mTransform.xAxis;
        const rw::math::vpu::Vector3 yAxis = mTransform.yAxis;
        rw::math::vpu::Vector3 zAxis = mTransform.zAxis;
        if (mProcessedPhysIn->mFlippedControlsScalar < 0.0f)
        {
            xAxis = -xAxis;
            zAxis = -zAxis;
        }

        const float spinEffect = rw::math::fpu::Clamp(mProcessedPhysIn->mBodySpin * 4.0f, 0.0f, 1.0f);


        XCORE_PRINT("Physics", "Spin effect=%f\n", spinEffect);

        const rw::math::vpu::Vector3 adjustment = mAttribs.FlipAxisAdjustment() * spinEffect;
        mFlipAxis = xAxis + yAxis * adjustment.GetY() + zAxis * adjustment.GetZ();
        mFlipAxis = Math::NormalizeSafe(mFlipAxis);
        mFlipAxis = forward ? -mFlipAxis : mFlipAxis;
        mIsFrontFlipping = forward;
        mIsFlipping = true;
    }
}

/**
  \brief Ends a flip: the up vector and heading take the flip's rotation, and the flip transform goes back to
         identity.
*/
// 0x82DD4BE0
#line 863
void Reckoning::ResetFlipping()
{
    mUpVector = rw::math::vpu::TransformVector(mUpVector, mFlipTransform);
    mHeading = rw::math::vpu::TransformVector(mHeading, mFlipTransform);
    mFlipTransform = rw::math::vpu::GetMatrix44Affine_Identity();
    mIsFlipping = false;
    mBodyFlipSpeed = 0.0f;
    mIsFrontFlipping = false;
    mBodyFlipAngle = 0.0f;
}

/**
  \brief Writes the up vector, heading, lean (mirrored unless the board is flipped), body spin, flip state, animation
         tilt and ground transform to the physics output.
  \param physOut_outArg  The physics output.
*/
// 0x82DD4CE0
#line 876
void Reckoning::FillPhysOut(PhysOut *physOut_outArg) const
{
    physOut_outArg->GetSystemReckoning()->SetUpVector(mUpVector);
    physOut_outArg->GetSystemReckoning()->SetHeadingVector(mHeading);
    physOut_outArg->GetSystemReckoning()->SetTargetLeanAngle(mProcessedPhysIn->mSkateboardFlipped ? mDynamicLean : -mDynamicLean);
    physOut_outArg->GetAir()->SetBodySpinSpeed(mBodySpinSpeed);
    physOut_outArg->GetAir()->SetIsFlipping(mIsFlipping);
    physOut_outArg->GetAir()->SetIsFrontFlipping(mIsFrontFlipping);
    physOut_outArg->GetAnimation()->SetAnimTilt(mAnimTilt);
    physOut_outArg->GetGround()->SetGroundTransform(mGroundTransform);
}

#define RECKONING_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Adds the reckoning's state to the sync log (a "Reckoning" table).
  \param log  The sync log.
*/
// 0x82DE0BE8
#line 891
void Reckoning::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "Reckoning", TableSyncToken::PUSH));

    RECKONING_SYNC_VALUE(mGroundTransform);
    RECKONING_SYNC_VALUE(mTransform);
    RECKONING_SYNC_VALUE(mInverseTransform);
    RECKONING_SYNC_VALUE(mUpVector);
    RECKONING_SYNC_VALUE(mHeading);
    RECKONING_SYNC_VALUE(mGroundNormal);
    RECKONING_SYNC_VALUE(mBodySpinSpeed);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef RECKONING_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
