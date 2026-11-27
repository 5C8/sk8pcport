// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindAirAdjust: grind assist in the air. Predicts the deck over the next frames, picks the contact
/// point and grind type that will meet the grind, and spreads position and orientation corrections over the frames
/// left before the hit.
#include "grindairadjust.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_grinds_air.h"
#include "generated/attribsys/classes/physicsdeck.h"
#include "generated/attribsys/classes/physicstrucks.h"
#include "physics/output/data/physout.h"
#include "physics/privatephysdata.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

/// The most frames ahead the deck is predicted (the size of mDeckTransform and mContactPos).
enum { kMaxNumFramesToTest = 12 };

#line 15
static cVarBoolRef kDrawGrindAssistInfo("Physics_Grinds_AirAssist", "kDrawGrindAssistInfo", "Draw Grind Air Adjust", false, NULL);
static cVarBoolRef kGrindAssistActive("Physics_Grinds_AirAssist", "kGrindAssistActive", "Grind Air Adjust Active", true, NULL);
static cVarBoolRef kGrindAssistApplyOffset("Physics_Grinds_AirAssist", "kGrindAssistApplyOffset", "Grind Air Apply Pos Offset", true, NULL);
static cVarBoolRef kGrindAssistApplyAngleOffset("Physics_Grinds_AirAssist", "kGrindAssistApplyAngleOffset", "Grind Air Apply Angle Offset", true, NULL);

/**
  \brief Constructor: not started, no adjustment yet, targets read from the attributes.
  \param physOut          The physics output.
  \param processedPhysIn  The processed physics input.
*/
// 0x82DEC3A8
#line 35
GrindAirAdjust::GrindAirAdjust(const PhysOut *physOut, const ProcessedPhysIn *processedPhysIn)
: mPhysOut(physOut),
  mProcessedPhysIn(processedPhysIn),
  mStarted(false),
  mActivated(false),
  mComToDeckLast(0.0f, 0.0f, 0.0f),
  mClosestFrameToHit(0.0f)
{
    InitTargets();
}

/**
  \brief One frame of grind assist: predicts the deck, picks the contact and grind type, and works out this frame's
         position and orientation corrections. In the animation's danger zone the corrections are dropped.
  \param animToWorld  The animation-to-world transform (unused).
  \return             The corrections (mAdjustmentRequired false when there are none).
*/
// 0x82DEDF40
#line 40
GrindAirAdjustOut GrindAirAdjust::UpdateGrindAdjust(const rw::math::vpu::Matrix44Affine &animToWorld)
{
    GrindAirAdjustOut ret;
    ret.mAdjustmentRequired = false;

    if (mActivated && kGrindAssistActive)
    {
        if (mProcessedPhysIn->mAnimationDangerZone)
        {
            mTotalAdjust = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
            mOrientTotalAdjust = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
            ret.mAdjustmentRequired = false;
        }
        else
        {
            InitUpdate();
            CalculateGrindTransform();
            ProjectPoints();
            SelectContactPoint();
            SelectGrind();

            if (mChosenContactValid == true)
            {
                UpdateOffset(ret);
                UpdateAngle(ret);
            }

            if (kDrawGrindAssistInfo)
            {
                DebugDraw();
            }
        }
    }

    return ret;
}

/**
  \brief Starts a frame: remembers the last grind type, drops the chosen contact and clears the per-contact results.
*/
// 0x82DD04D0
#line 86
void GrindAirAdjust::InitUpdate()
{
    mLastChosenGrindType = mChosenGrindType;
    mChosenContactValid = false;
    for (int contact = 0; contact < NUM_GRIND_AIR_CONTACTS; ++contact)
    {
        mFramesToHitGrindPlane[contact] = -1.0f;
        mDistanceToGrind[contact] = 0.0f;
    }
}

/**
  \brief Predicts the deck over the next mNumFramesToTest frames: the velocity takes gravity and the stomp
         acceleration each frame, the orientation turns at the deck's angular velocity. Fills mDeckTransform, the
         contact points of each frame (mContactPos) and the deck-to-grind angle of each frame.
*/
// 0x82DE3088
#line 99
void GrindAirAdjust::ProjectPoints()
{
    const rw::math::vpu::Vector3 gravityStep(0.0f, mProcessedPhysIn->mTimeDelta * -9.8f, 0.0f);
    const Attrib::Gen::physics_grinds_air *grindsAir = TheGlobalAttributeCollection::Get().physics_grinds_air_default;
    const rw::math::vpu::Vector3 velocityStep = mProcessedPhysIn->mUpVector * (grindsAir->StompAccelerationAdjust() * mProcessedPhysIn->mTimeDelta) + gravityStep;

    // The rotation of one frame.
    const float angularSpeed = rw::math::vpu::Magnitude(mProcessedPhysIn->mDeckAngularVelocity);
    rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
    float angle = mProcessedPhysIn->mTimeDelta * angularSpeed;
    mDeckTransform[0] = mProcessedPhysIn->mDeckTransform;
    rw::math::vpu::Matrix44Affine rotation;
    if (angularSpeed >= rw::math::fpu::SMALL_FLOAT)
    {
        const rw::math::vpu::Vector3 axis = mProcessedPhysIn->mDeckAngularVelocity * (1.0f / angularSpeed);
        rotation = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(axis, rw::math::vpu::VecFloat(angle));
    }
    else
    {
        rotation = rw::math::vpu::GetMatrix44Affine_Identity();
    }

    for (int frame = 1; frame < mNumFramesToTest; ++frame)
    {
        velocity += velocityStep;
        // Shipped quirk, kept: the inverse is never used, and on frame 1 it reads the matrix before mDeckTransform[0].
        rw::math::vpu::VecFloat determinant;
        rw::math::vpu::Inverse(mDeckTransform[frame - 2], determinant);
        mDeckTransform[frame] = mDeckTransform[frame - 1] * rotation;
        mDeckTransform[frame].wAxis = mDeckTransform[frame - 1].wAxis + velocity * mProcessedPhysIn->mTimeDelta;
    }

    for (int frame = 0; frame < mNumFramesToTest; ++frame)
    {
        rw::math::vpu::TransformPoints(mOffsetPos, NUM_GRIND_AIR_CONTACTS, mDeckTransform[frame], mContactPos[frame]);
        mAngleBetweenDeckZandGrind[frame] = CalculateAngleBetweenDeckZandGrind(frame);
    }
}

/**
  \brief Builds the grind transform (z along the grind, x square to it and the skater's up vector) and the grind
         velocity transform (x square to the grind and the velocity).
*/
// 0x82DD5500
#line 163
void GrindAirAdjust::CalculateGrindTransform()
{
    const rw::math::vpu::Vector3 zAxis = Math::NormalizeSafe(mGrindAirAdjustIn.mGrindPrimitive.mEndPoint - mGrindAirAdjustIn.mGrindPrimitive.mStartPoint);
    const rw::math::vpu::Vector3 xAxis = rw::math::vpu::Cross(mProcessedPhysIn->mUpVector, zAxis);
    const rw::math::vpu::Vector3 yAxis = rw::math::vpu::Cross(zAxis, xAxis);
    mGrindTransform.xAxis = Math::NormalizeSafe(xAxis);
    mGrindTransform.yAxis = Math::NormalizeSafe(yAxis);
    mGrindTransform.zAxis = zAxis;
    mGrindTransform.wAxis = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

    const rw::math::vpu::Vector3 xAxis2 = rw::math::vpu::Cross(mProcessedPhysIn->mVelocity, zAxis);
    // Shipped bug, kept: yAxis2 is built from xAxis, not xAxis2, so it equals yAxis.
    const rw::math::vpu::Vector3 yAxis2 = rw::math::vpu::Cross(zAxis, xAxis);
    mGrindVelTransform.xAxis = Math::NormalizeSafe(xAxis2);
    mGrindVelTransform.yAxis = Math::NormalizeSafe(yAxis2);
    mGrindVelTransform.zAxis = zAxis;
    mGrindVelTransform.wAxis = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief The roll about the grind that brings the deck's z axis, at the frame of the hit, to the chosen grind type's
         landing direction: the tip slide or backslash direction for tip slides (whichever is nearer), the board slide
         direction (either way round) for board slides.
  \return The roll in radians (0 for the truck grinds).
*/
// 0x82DEC440
#line 188
float GrindAirAdjust::CalculateAngleBetweenDeckZAndDesiredLandingZ()
{
    const int index = static_cast<int>(mFramesToHitGrindPlane[mChosenContact] + 0.5f);
    // The deck's z axis (tail to nose) at that frame, projected square to the grind's z.
    rw::math::vpu::Vector3 projectedZAxisOfDeck = mContactPos[index][GRIND_AIR_CONTACT_NOSE] - mContactPos[index][GRIND_AIR_CONTACT_TAIL];
    projectedZAxisOfDeck = projectedZAxisOfDeck - mGrindTransform.zAxis * rw::math::vpu::Dot(mGrindTransform.zAxis, projectedZAxisOfDeck);
    projectedZAxisOfDeck = Math::NormalizeSafe(projectedZAxisOfDeck);

    switch (mChosenGrindType)
    {
    case GRIND_AIR_BOARDSLIDE:
        {
            float angle = CalculateXRotAngleToAchieveTargetZ(mGrindAirAdjustIn.mGrindOrientations.mBoardslideDir, projectedZAxisOfDeck);
            // A board slide lands either way round: take the nearer.
            if (angle > rw::math::fpu::HALF_PI)
            {
                angle -= rw::math::fpu::PI;
            }
            if (angle < -rw::math::fpu::HALF_PI)
            {
                angle += rw::math::fpu::PI;
            }
            return angle;
        }

    case GRIND_AIR_TIPSLIDE_NOSE:
        // A nose slide lands the deck the other way round.
        projectedZAxisOfDeck = -projectedZAxisOfDeck;
        break;

    case GRIND_AIR_TIPSLIDE_TAIL:
        break;

    default:
        return 0.0f;
    }







    XCORE_ASSERT((mChosenGrindType==GRIND_AIR_TIPSLIDE_NOSE) || (mChosenGrindType==GRIND_AIR_TIPSLIDE_TAIL));

    const float tipslideAngle = CalculateXRotAngleToAchieveTargetZ(mGrindAirAdjustIn.mGrindOrientations.mTipslideDir, projectedZAxisOfDeck);
    const float backslashAngle = CalculateXRotAngleToAchieveTargetZ(mGrindAirAdjustIn.mGrindOrientations.mBackslashDir, projectedZAxisOfDeck);

    return rw::math::vpu::Abs(tipslideAngle) < rw::math::vpu::Abs(backslashAngle) ? tipslideAngle : backslashAngle;
}

/**
  \brief The roll about the grind direction from the projected deck z axis to a desired z axis.
  \param desiredZAxis    The desired z axis.
  \param projectedZAxis  The deck's z axis projected square to the grind.
  \return                The roll in radians, in [-PI, PI).
*/
// 0x82DE3578
#line 248
float GrindAirAdjust::CalculateXRotAngleToAchieveTargetZ(const rw::math::vpu::Vector3 &desiredZAxis, const rw::math::vpu::Vector3 &projectedZAxis)
{
    return Math::Angle::Normalize(Math::AngleBetweenVectors(projectedZAxis, desiredZAxis, mGrindTransform.zAxis));
}

/**
  \brief The angle between the deck's z axis and the grind at a predicted frame, about the grind's y axis.
  \param frame  The predicted frame.
  \return       The angle in degrees (negated).
*/
// 0x82DD5770
#line 260
float GrindAirAdjust::CalculateAngleBetweenDeckZandGrind(int frame)
{
    XCORE_ASSERT(frame < mNumFramesToTest);

    // The deck's z axis (tail to nose) at that frame, projected square to the grind's y.
    rw::math::vpu::Vector3 projectedZAxisOfDeck = mContactPos[frame][GRIND_AIR_CONTACT_NOSE] - mContactPos[frame][GRIND_AIR_CONTACT_TAIL];
    projectedZAxisOfDeck = projectedZAxisOfDeck - mGrindTransform.yAxis * rw::math::vpu::Dot(mGrindTransform.yAxis, projectedZAxisOfDeck);
    projectedZAxisOfDeck = Math::NormalizeSafe(projectedZAxisOfDeck);
    projectedZAxisOfDeck = static_cast<float>(rw::math::vpu::Dot(projectedZAxisOfDeck, mGrindTransform.zAxis)) < 0.0f ? -projectedZAxisOfDeck : projectedZAxisOfDeck;

    float angle = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(projectedZAxisOfDeck, mGrindTransform.zAxis),
                                                           rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)));
    angle = fabsf(angle);
    // Shipped bug, kept: the angle is in radians here, so it is never above 90.
    if (angle > 90.0f)
    {
        angle = 180.0f - angle;
    }

    const float sign = rw::math::vpu::Dot(mGrindTransform.yAxis, rw::math::vpu::Cross(projectedZAxisOfDeck, mGrindTransform.zAxis)) < 0.0f ? -1.0 : 1.0;
    const float angleBetweenDeckZandGrind = sign * angle;
    return -static_cast<float>(rw::math::vpu::RadToDeg(rw::math::vpu::VecFloat(angleBetweenDeckZandGrind)));
}

/**
  \brief Whether the deck contact crosses the grind plane between the first and the last predicted frame.
  \return True when it does.
*/
// 0x82DD0528
#line 298
bool GrindAirAdjust::DoesDeckCrossGrindPlane()
{
    const float lastSide = rw::math::vpu::Dot(mGrindVelTransform.yAxis, mContactPos[mNumFramesToTest - 1][GRIND_AIR_CONTACT_DECK] - mGrindAirAdjustIn.mGrindPrimitive.mStartPoint);
    const float firstSide = rw::math::vpu::Dot(mGrindVelTransform.yAxis, mContactPos[0][GRIND_AIR_CONTACT_DECK] - mGrindAirAdjustIn.mGrindPrimitive.mStartPoint);
    return lastSide * firstSide < 0.0f;
}

/**
  \brief For each contact point, finds the predicted frame (with fraction) where it crosses the grind plane, where it
         crosses, the nearest point on the grind there and the offset and distance to it. Keeps the soonest crossing
         in mClosestFrameToHit.
*/
// 0x82DD05C8
#line 313
void GrindAirAdjust::SelectContactPoint()
{
    float closestFrameToHit = static_cast<float>(mNumFramesToTest);

    for (int contact = 0; contact < NUM_GRIND_AIR_CONTACTS; ++contact)
    {
        mFramesToHitGrindPlane[contact] = -1.0f;
        mDistanceToGrind[contact] = 0.0f;

        for (int frame = 1; frame < mNumFramesToTest; ++frame)
        {
            const float lastSide = rw::math::vpu::Dot(mGrindVelTransform.yAxis, mContactPos[frame - 1][contact] - mGrindAirAdjustIn.mGrindPrimitive.mStartPoint);
            const float side = rw::math::vpu::Dot(mGrindVelTransform.yAxis, mContactPos[frame][contact] - mGrindAirAdjustIn.mGrindPrimitive.mStartPoint);
            if (lastSide * side < 0.0f)
            {
                // Crossed between the last frame and this one.
                const float fraction = fabsf(lastSide / (lastSide - side));
                mFramesToHitGrindPlane[contact] = static_cast<float>(frame - 1) + fraction;
                mGrindPlaneIntersection[contact] = mContactPos[frame - 1][contact] * (1.0f - fraction) + mContactPos[frame][contact] * fraction;
                closestFrameToHit = rw::math::vpu::Min(closestFrameToHit, mFramesToHitGrindPlane[contact]);
                mNearestPointOnGrind[contact] = mGrindAirAdjustIn.mGrindPrimitive.mStartPoint
                                                + mGrindVelTransform.zAxis * rw::math::vpu::Dot(mGrindPlaneIntersection[contact] - mGrindAirAdjustIn.mGrindPrimitive.mStartPoint, mGrindVelTransform.zAxis);
                mWorldOffsetToHitGrind[contact] = mNearestPointOnGrind[contact] - mGrindPlaneIntersection[contact];
                mDistanceToGrind[contact] = rw::math::vpu::Magnitude(mWorldOffsetToHitGrind[contact]);
                break;
            }
        }
    }

    mClosestFrameToHit = closestFrameToHit;
}

/**
  \brief Picks the grind type: the first type in range, a tip slide kept over a board slide when it was the last
         choice and is still in range; among types in range the one whose contact is nearest the grind. Stops at the
         first tip slide, board slide or 50-50 that is chosen.
*/
// 0x82DEC650
#line 360
void GrindAirAdjust::SelectGrind()
{
    for (int grindType = 0; grindType < NUM_GRIND_AIR_TYPES; ++grindType)
    {
        if (IsThisGrindTypeWithinRange(grindType))
        {
            if (grindType == GRIND_AIR_BOARDSLIDE)
            {
                if ((mLastChosenGrindType == GRIND_AIR_TIPSLIDE_NOSE || mLastChosenGrindType == GRIND_AIR_TIPSLIDE_TAIL) && IsThisGrindTypeWithinRange(mLastChosenGrindType))
                {
                    // Shipped quirk, kept: this changes the loop counter.
                    grindType = mLastChosenGrindType;
                    if (kDrawGrindAssistInfo)
                    {
                        TheDebugOverlay::Get().DrawText2D(300, 540, xcore::tRGBA(1.0f, 0.4f, 0.6f, 1.0f), false, "Keeping Tipslide even though board slide is acceptable");
                    }
                }
            }

            // Shipped bug, kept: the per-frame angle array is indexed by the grind type.
            const float predictedAngle = mAngleBetweenDeckZandGrind[grindType];
            const GrindAirAdjustTargets &target = mTargets[grindType];
            if (!mChosenContactValid || mDistanceToGrind[target.mContact] < mDistanceToGrind[mChosenContact])
            {
                mChosenContactValid = true;
                mChosenContact = target.mContact;
                mChosenPredictedAngle = predictedAngle;
                mChosenGrindType = grindType;
            }

            if (mChosenGrindType < GRIND_AIR_5_0_FRONT)
            {
                break;
            }
        }
    }
}

/**
  \brief Whether a grind type can be reached: a 50-50 needs both trucks hitting about together, the other types their
         contact hitting about first; then the contact must hit the grind plane, close enough to the grind, at an
         angle within the type's range.
  \param grindType  The grind type (eGrindAirAdjust_Type).
  \return           True when it is in range.
*/
// 0x82DE3600
#line 412
bool GrindAirAdjust::IsThisGrindTypeWithinRange(int grindType)
{
    const GrindAirAdjustTargets &target = mTargets[grindType];

    if (grindType == GRIND_AIR_5050)
    {
        const float truckDifference = fabsf(mFramesToHitGrindPlane[GRIND_AIR_CONTACT_FRONT_TRUCK] - mFramesToHitGrindPlane[GRIND_AIR_CONTACT_BACK_TRUCK]);
        const float firstTruckFrame = rw::math::vpu::Min(mFramesToHitGrindPlane[GRIND_AIR_CONTACT_FRONT_TRUCK], mFramesToHitGrindPlane[GRIND_AIR_CONTACT_BACK_TRUCK]);
        if (firstTruckFrame < 4.0f && truckDifference > 2.0f)
        {
            if (kDrawGrindAssistInfo)
            {
                TheDebugOverlay::Get().DrawText2D(300, 520, xcore::tRGBA(1.0f, 0.8f, 0.6f, 1.0f), false, "Rejecting 50 50 because board is not level enough %f,%f", truckDifference, firstTruckFrame);
            }
            return false;
        }
    }
    else
    {
        const float closestFrameToHit = mClosestFrameToHit;
        const float frameDifference = fabsf(closestFrameToHit - mFramesToHitGrindPlane[target.mContact]);
        if (closestFrameToHit < 5.0f && frameDifference > 3.0f)
        {
            if (kDrawGrindAssistInfo)
            {
                TheDebugOverlay::Get().DrawText2D(300, 530, xcore::tRGBA(1.0f, 0.8f, 0.6f, 1.0f), false, "Rejected Grind because other contact is happening first %f,%f", closestFrameToHit, frameDifference);
            }
            return false;
        }
    }

    if (mFramesToHitGrindPlane[target.mContact] > 0.0f && mDistanceToGrind[target.mContact] < target.mMaxDistance)
    {
        const float predictedAngle = mAngleBetweenDeckZandGrind[static_cast<int>(mFramesToHitGrindPlane[target.mContact] + 0.5f)];
        if (fabsf(target.mAngle - fabsf(predictedAngle)) < target.mAngleRange)
        {
            return true;
        }
    }
    return false;
}

/**
  \brief Moves the board towards the grind: adds this frame's share of the offset to the grind to the per-frame
         adjustment (limited to MaxOffsetDeltaPerFrame), accumulates it (limited to MaxOffsetDist) and outputs it.
  \param ret  The result; receives mOffset and mAdjustmentRequired.
*/
// 0x82DE3928
#line 486
void GrindAirAdjust::UpdateOffset(GrindAirAdjustOut &ret)
{
    if (kGrindAssistApplyOffset)
    {
        mPosAdjustPerFrame = mPosAdjustPerFrame + mWorldOffsetToHitGrind[mChosenContact] / mFramesToHitGrindPlane[mChosenContact];
        const float adjustPerFrameLength = rw::math::vpu::Magnitude(mPosAdjustPerFrame);
        const Attrib::Gen::physics_grinds_air *grindsAir = TheGlobalAttributeCollection::Get().physics_grinds_air_default;
        if (adjustPerFrameLength > grindsAir->MaxOffsetDeltaPerFrame())
        {
            mPosAdjustPerFrame = mPosAdjustPerFrame * (grindsAir->MaxOffsetDeltaPerFrame() / adjustPerFrameLength);
        }

        mTotalAdjust += mPosAdjustPerFrame;
        const Attrib::Gen::physics_grinds_air *grindsAirTotal = TheGlobalAttributeCollection::Get().physics_grinds_air_default;
        const float totalAdjustLength = rw::math::vpu::Magnitude(mTotalAdjust);
        if (totalAdjustLength > grindsAirTotal->MaxOffsetDist())
        {
            mTotalAdjust = mTotalAdjust * (grindsAirTotal->MaxOffsetDist() / totalAdjustLength);
        }

        ret.mOffset = mTotalAdjust;
        ret.mAdjustmentRequired = true;
    }
}

/**
  \brief Turns the board towards the chosen grind type: about y towards the type's target angle (by its assist
         factor), about x towards the landing direction, each limited to MaxAngleDeltaPerFrame, accumulates the
         turn and outputs it with the grind direction.
  \param ret  The result; receives mGrindDirection, mOrientationEuler and mAdjustmentRequired.
*/
// 0x82DEC868
#line 523
void GrindAirAdjust::UpdateAngle(GrindAirAdjustOut &ret)
{
    XCORE_ASSERT(mChosenContactValid);

    if (kGrindAssistApplyAngleOffset)
    {
        ret.mGrindDirection = mGrindTransform.zAxis;
        const float kMaxAngleDelta = TheGlobalAttributeCollection::Get().physics_grinds_air_default->MaxAngleDeltaPerFrame();
        const GrindAirAdjustTargets &target = mTargets[mChosenGrindType];
        const float targetAngle = mChosenPredictedAngle > 0.0f ? target.mAngle : -target.mAngle;

        // About y, in degrees: this frame's share of the way to the target angle.
        const float angleYPerFrame = (targetAngle - mChosenPredictedAngle) / mFramesToHitGrindPlane[mChosenContact];
        mYAngleDist = mFramesToHitGrindPlane[mChosenContact] * angleYPerFrame;
        const float angleY = rw::math::vpu::Clamp(angleYPerFrame * target.mAngleAssistFactor, -kMaxAngleDelta, kMaxAngleDelta);
        const float newAdjustPerFrameY = rw::math::vpu::Clamp(static_cast<float>(rw::math::vpu::RadToDeg(mOrientAdjustPerFrame.GetY())) + angleY, -kMaxAngleDelta, kMaxAngleDelta);
        mOrientAdjustPerFrame.SetY(static_cast<float>(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(newAdjustPerFrameY))));

        // About x, in radians: this frame's share of the roll to the landing direction.
        const float maxAngleDelta = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(kMaxAngleDelta));
        const float angleX = CalculateAngleBetweenDeckZAndDesiredLandingZ();
        mXAngleDist = rw::math::vpu::RadToDeg(rw::math::vpu::VecFloat(angleX));
        mOrientAdjustPerFrame.SetX(rw::math::vpu::Clamp(static_cast<float>(mOrientAdjustPerFrame.GetX() + angleX / mFramesToHitGrindPlane[mChosenContact]), -maxAngleDelta, maxAngleDelta));

        mOrientTotalAdjust += mOrientAdjustPerFrame;
        ret.mOrientationEuler = mOrientTotalAdjust;
        ret.mAdjustmentRequired = true;
    }
}

/**
  \brief Reads the assist targets from the attributes: the contact offsets on the deck (deck centre, nose and tail
         tips, trucks), and per grind type its contact, target angle and range, largest distance and assist factor.
*/
// 0x82DE3C78
#line 581
void GrindAirAdjust::InitTargets()
{
    mNumFramesToTest = TheGlobalAttributeCollection::Get().physics_grinds_air_default->NumFramesToTest();
    XCORE_ASSERT((mNumFramesToTest>= 2) &&(mNumFramesToTest <=kMaxNumFramesToTest));

    // The contact points in deck space.
    const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
    const Attrib::Gen::physicsdeck *deck = attributes.physicsdeck_default;
    const float tipOffset = attributes.physics_grinds_air_default->TipOffsetFraction() * deck->DeckBackEndSize();
    const float tipAngle = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(deck->DeckBackEndAngle()));
    const float halfMidLength = deck->DeckMidLength() * 0.5f;
    const float tipY = rw::math::vpu::Sin(rw::math::vpu::VecFloat(tipAngle)) * tipOffset;
    const Attrib::Gen::physicstrucks *trucks = attributes.physicstrucks_default;
    const float tipZ = tipOffset + halfMidLength;
    const float truckZ = deck->DeckMidLength() * 0.5f + trucks->TruckZPosFront();
    mOffsetPos[GRIND_AIR_CONTACT_NOSE] = rw::math::vpu::Vector3(0.0f, tipY, tipZ);
    mOffsetPos[GRIND_AIR_CONTACT_TAIL] = rw::math::vpu::Vector3(0.0f, tipY, -tipZ);
    mOffsetPos[GRIND_AIR_CONTACT_DECK] = rw::math::vpu::GetVector3_Zero();
    mOffsetPos[GRIND_AIR_CONTACT_FRONT_TRUCK] = rw::math::vpu::Vector3(0.0f, trucks->TruckYPos(), truckZ);
    mOffsetPos[GRIND_AIR_CONTACT_BACK_TRUCK] = rw::math::vpu::Vector3(0.0f, trucks->TruckYPos(), -truckZ);

    mTargets[GRIND_AIR_BOARDSLIDE].mContact = GRIND_AIR_CONTACT_DECK;
    mTargets[GRIND_AIR_BOARDSLIDE].mAngle = 90.0f;
    mTargets[GRIND_AIR_TIPSLIDE_NOSE].mContact = GRIND_AIR_CONTACT_NOSE;
    mTargets[GRIND_AIR_TIPSLIDE_NOSE].mAngle = 90.0f;
    mTargets[GRIND_AIR_5050].mContact = GRIND_AIR_CONTACT_FRONT_TRUCK;
    mTargets[GRIND_AIR_TIPSLIDE_TAIL].mAngle = 90.0f;
    mTargets[GRIND_AIR_TIPSLIDE_TAIL].mContact = GRIND_AIR_CONTACT_TAIL;
    mTargets[GRIND_AIR_5050].mAngle = 0.0f;
    mTargets[GRIND_AIR_5_0_FRONT].mContact = GRIND_AIR_CONTACT_FRONT_TRUCK;
    mTargets[GRIND_AIR_5_0_FRONT].mAngle = 0.0f;
    mTargets[GRIND_AIR_5_0_BACK].mContact = GRIND_AIR_CONTACT_BACK_TRUCK;
    mTargets[GRIND_AIR_5_0_BACK].mAngle = 0.0f;

    mTargets[GRIND_AIR_BOARDSLIDE].mAngleRange = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleRangeBoardSlide();
    mTargets[GRIND_AIR_TIPSLIDE_NOSE].mAngleRange = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleRangeTipSlide();
    mTargets[GRIND_AIR_TIPSLIDE_TAIL].mAngleRange = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleRangeTipSlide();
    mTargets[GRIND_AIR_5050].mAngleRange = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleRange50_50();
    mTargets[GRIND_AIR_5_0_FRONT].mAngleRange = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleRange5_0();
    mTargets[GRIND_AIR_5_0_BACK].mAngleRange = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleRange5_0();

    // The distances are fractions of the distance from the deck centre to a truck.
    const GlobalAttributeCollection &distanceAttributes = TheGlobalAttributeCollection::Get();
    const float truckDistance = distanceAttributes.physicsdeck_default->DeckMidLength() * 0.5f + distanceAttributes.physicstrucks_default->TruckZPosFront();
    mTargets[GRIND_AIR_BOARDSLIDE].mMaxDistance = distanceAttributes.physics_grinds_air_default->MaxDistBoardSlide() * truckDistance;
    mTargets[GRIND_AIR_TIPSLIDE_NOSE].mMaxDistance = TheGlobalAttributeCollection::Get().physics_grinds_air_default->MaxDistTipSlide() * truckDistance;
    mTargets[GRIND_AIR_TIPSLIDE_TAIL].mMaxDistance = TheGlobalAttributeCollection::Get().physics_grinds_air_default->MaxDistTipSlide() * truckDistance;
    mTargets[GRIND_AIR_5050].mMaxDistance = TheGlobalAttributeCollection::Get().physics_grinds_air_default->MaxDist50_50() * truckDistance;
    mTargets[GRIND_AIR_5_0_FRONT].mMaxDistance = TheGlobalAttributeCollection::Get().physics_grinds_air_default->MaxDist5_0() * truckDistance;
    mTargets[GRIND_AIR_5_0_BACK].mMaxDistance = TheGlobalAttributeCollection::Get().physics_grinds_air_default->MaxDist5_0() * truckDistance;

    mTargets[GRIND_AIR_BOARDSLIDE].mAngleAssistFactor = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleYAssistBoardSlide();
    mTargets[GRIND_AIR_TIPSLIDE_NOSE].mAngleAssistFactor = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleYAssistTipSlide();
    mTargets[GRIND_AIR_TIPSLIDE_TAIL].mAngleAssistFactor = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleYAssistTipSlide();
    mTargets[GRIND_AIR_5050].mAngleAssistFactor = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleYAssist50_50();
    mTargets[GRIND_AIR_5_0_FRONT].mAngleAssistFactor = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleYAssist5_0();
    mTargets[GRIND_AIR_5_0_BACK].mAngleAssistFactor = TheGlobalAttributeCollection::Get().physics_grinds_air_default->AngleYAssist5_0();
}

/**
  \brief Draws the prediction (the contact points of every frame, coloured by frame and contact, with the trail of
         each, and the grind) and, with a chosen contact, its crossing, the nearest point on the grind, the
         corrections as text and an arrow, and the chosen grind type.
*/
// 0x82DE4490
#line 643
void GrindAirAdjust::DebugDraw()
{
    for (int frame = 0; frame < mNumFramesToTest; ++frame)
    {
        const float frameFraction = static_cast<float>(frame) / static_cast<float>(mNumFramesToTest - 1);
        for (int contact = 0; contact < NUM_GRIND_AIR_CONTACTS; ++contact)
        {
            const xcore::tRGBA colour(frameFraction, 1.0f - frameFraction, static_cast<float>(contact) * 0.25f, 1.0f);
            TheDebugOverlay::Get().DrawSphere(mContactPos[frame][contact], 0.015f, colour, colour, 1);
            if (frame > 1)
            {
                TheDebugOverlay::Get().DrawLine3D(mContactPos[frame][contact], mContactPos[frame - 1][contact], 1, xcore::tRGBA::kGreen, 1);
            }
        }
        TheDebugOverlay::Get().DrawCapsule(mGrindAirAdjustIn.mGrindPrimitive.mStartPoint, mGrindAirAdjustIn.mGrindPrimitive.mEndPoint, 0.015f,
                                           xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 1);
    }

    if (mChosenContactValid == true)
    {
        TheDebugOverlay::Get().DrawLine3D(mGrindPlaneIntersection[mChosenContact], mNearestPointOnGrind[mChosenContact], 1, xcore::tRGBA::kWhite, 1);
        TheDebugOverlay::Get().DrawSphere(mGrindPlaneIntersection[mChosenContact], 0.02f, xcore::tRGBA::kBlack, xcore::tRGBA::kBlack, 1);
        TheDebugOverlay::Get().DrawSphere(mNearestPointOnGrind[mChosenContact], 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 1);
        TheDebugOverlay::Get().DrawSphere(mContactPos[0][mChosenContact], 0.02f, xcore::tRGBA::kTransparent, xcore::tRGBA::kGreen, 10);

        TheDebugOverlay::Get().DrawText2D(300, 380, xcore::tRGBA(1.0f, 0.5f, 1.0f, 1.0f), false, "frames to hit = %f", mFramesToHitGrindPlane[mChosenContact]);
        TheDebugOverlay::Get().DrawText2D(300, 400, xcore::tRGBA(1.0f, 0.5f, 1.0f, 1.0f), false, "dist = %f angle = %f ", mDistanceToGrind[mChosenContact], mChosenPredictedAngle);
        TheDebugOverlay::Get().DrawText2D(300, 440, xcore::tRGBA(1.0f, 0.5f, 1.0f, 1.0f), false, "offset = %f, %f, %f ",
                                          static_cast<float>(mTotalAdjust.GetX()), static_cast<float>(mTotalAdjust.GetY()), static_cast<float>(mTotalAdjust.GetZ()));
        TheDebugOverlay::Get().DrawText2D(300, 460, xcore::tRGBA(1.0f, 0.5f, 1.0f, 1.0f), false, "angle adjust = %f, %f, %f ",
                                          static_cast<float>(rw::math::vpu::RadToDeg(mOrientTotalAdjust.GetX())),
                                          static_cast<float>(rw::math::vpu::RadToDeg(mOrientTotalAdjust.GetY())),
                                          static_cast<float>(rw::math::vpu::RadToDeg(mOrientTotalAdjust.GetZ())));
        TheDebugOverlay::Get().DrawText2D(300, 480, xcore::tRGBA(1.0f, 0.5f, 1.0f, 1.0f), false, "angle dist = Y=%f  X=%f", mYAngleDist, mXAngleDist);

        const rw::math::vpu::Vector3 arrow1 = mContactPos[0][mChosenContact] + Math::NormalizeSafe(mTotalAdjust) * 0.1f;
        const rw::math::vpu::Vector3 arrow2 = arrow1 + mTotalAdjust * 10.0f;
        TheDebugOverlay::Get().DrawArrow(arrow1, arrow2, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, 1);

        switch (mChosenGrindType)
        {
        case GRIND_AIR_TIPSLIDE_NOSE:
            TheDebugOverlay::Get().DrawText2D(300, 420, xcore::tRGBA(1.0f, 0.6f, 0.2f, 1.0f), false, "TIPSLIDE NOSE");
            break;
        case GRIND_AIR_TIPSLIDE_TAIL:
            TheDebugOverlay::Get().DrawText2D(300, 420, xcore::tRGBA(1.0f, 0.6f, 0.2f, 1.0f), false, "TIPSLIDE TAIL");
            break;
        case GRIND_AIR_BOARDSLIDE:
            TheDebugOverlay::Get().DrawText2D(300, 420, xcore::tRGBA(1.0f, 0.6f, 0.2f, 1.0f), false, "BOARD SLIDE");
            break;
        case GRIND_AIR_5050:
            TheDebugOverlay::Get().DrawText2D(300, 420, xcore::tRGBA(1.0f, 0.6f, 0.2f, 1.0f), false, "50 50");
            break;
        case GRIND_AIR_5_0_FRONT:
            TheDebugOverlay::Get().DrawText2D(300, 420, xcore::tRGBA(1.0f, 0.6f, 0.2f, 1.0f), false, "5 - 0 FRONT");
            break;
        case GRIND_AIR_5_0_BACK:
            TheDebugOverlay::Get().DrawText2D(300, 420, xcore::tRGBA(1.0f, 0.6f, 0.2f, 1.0f), false, "5 - 0 BACK");
            break;
        }
    }
}

} // namespace Physics
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (systems_lib.cpp).
/// Board angles of the board slide, tail/nose (tip) slide, 50-50 and 5-0 grinds, in degrees
/// (.rdata 0x82161090 to 0x8216109C).
static const float kBoardSlideAngle = 90.0f;
static const float kTipSlideAngle = 90.0f;
static const float k50_50Angle = 0.0f;
static const float k5_0Angle = 0.0f;
