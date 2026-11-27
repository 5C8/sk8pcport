// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::ChaseGlue: the navigation modifier that keeps a chasing security guard at its
/// optimal distance from the skater.

#include "chaseglue.h"

#include "navigation.h"
#include "debug/debugoverlay.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld_ai/intent/intentgen.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

static cVarBoolRef kDebugDrawSecurityGuard_ShowGlue("AI_SecurityGuard", "kDebugDrawSecurityGuard_ShowGlue", "Show Glue", false, NULL);

// 0x82BD2D60
ChaseGlue::ChaseGlue()
    : mIntentPacket(false)
    , mbIsEnabled(true)
{
}

// 0x82B8EF88
ChaseGlue::~ChaseGlue()
{
}

/**
  \brief Sets the tuning of the glue.
  \param optimalDistanceFromSkater  Distance the guard keeps from the skater.
  \param activationRange            Distance from the skater within which the glue works.
  \param glueTimeOut                How long the guard stays glued once at the optimal distance.
  \param maxSpeed                   Speed the guard closes in at.
  \param dt                         Time step the glue timer counts down by per update.
*/
// 0x82B7C288
void ChaseGlue::SetParamData(float optimalDistanceFromSkater, float activationRange, float glueTimeOut, float maxSpeed, float dt)
{
    mOptimalDistanceFromSkater = optimalDistanceFromSkater;
    mActivationRange = activationRange;
    mMaxSpeed = maxSpeed;
    mGlueTimeOut = glueTimeOut;
    mDT = dt;
}

// 0x82B7C398
void ChaseGlue::Reset()
{
    mSpeed = 0.0f;
    mMaxTurnAngleDegrees = cIntentGenPacketStage::kDefaultMaxRotation;
    mpTargetEntity = NULL;
    mbIsActive = false;
    mbHasTargetRecommendation = false;
    mbHasSpeedRecommendation = false;
    mbHasExplicitTarget = false;
    mGlueTimer = 0.0f;
    bGlueActive = false;
}

/**
  \brief A chasing guard may only turn around.
*/
// 0x82B7C470
unsigned int ChaseGlue::GetTurnMask() const
{
    return IntentGen::eTurnBits_L180 | IntentGen::eTurnBits_R180;
}

// 0x82B7C480
void ChaseGlue::SetExplicitTarget(const rw::math::vpu::Vector3 &target)
{
    mbHasExplicitTarget = true;
    mExplicitTarget = target;
}

// 0x82B7C4A0
void ChaseGlue::Init(const Navigation *pMyNavigation)
{
    mpMyNavigation = pMyNavigation;
}

/**
  \brief Recommends the explicit target when there is one; otherwise, within the activation range of
         the chased entity, the maximum speed while farther than the optimal distance, and 3/4 of the
         seek speed while closer, until the glue timer (started on first getting closer) runs out.
  \param pEntity   The chased entity.
  \param pNavRig   The guard's nav rig (unused).
*/
// 0x82BB0BB0
void ChaseGlue::RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig)
{
    mbHasSpeedRecommendation = false;
    mbIsActive = false;
    mbHasTargetRecommendation = false;
    mpTargetEntity = pEntity;

    if (mbHasExplicitTarget)
    {
        mbIsActive = true;
        mbHasTargetRecommendation = true;
        mTarget = mExplicitTarget;
        return;
    }

    const VecFloat distanceToTarget = Magnitude(mpTargetEntity->GetPosition() - mpMyNavigation->GetPosition());
    const VecFloat seekSpeed(mpMyNavigation->GetSeekSpeed());

    if (kDebugDrawSecurityGuard_ShowGlue)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

        debugOverlay.DrawText2DPersistent(720, 500, xcore::tRGBA::kYellow, true, 5, "Guard Velocity %f",
                                          Magnitude(mpMyNavigation->GetEntity()->GetVelocity()).GetFloat());
        debugOverlay.DrawSphere(mpMyNavigation->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.5f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 12);
        debugOverlay.DrawSphere(mpTargetEntity->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.5f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 12);
        debugOverlay.DrawText2DPersistent(720, 540, xcore::tRGBA::kYellow, true, 5, "Guard Position %.4f, %.4f, %.4f",
                                          mpMyNavigation->GetPosition().X().GetFloat(),
                                          mpMyNavigation->GetPosition().Y().GetFloat(),
                                          mpMyNavigation->GetPosition().Z().GetFloat());
        debugOverlay.DrawText2DPersistent(720, 560, xcore::tRGBA::kYellow, true, 5, "Skater Position %.4f, %.4f, %.4f",
                                          mpTargetEntity->GetPosition().X().GetFloat(),
                                          mpTargetEntity->GetPosition().Y().GetFloat(),
                                          mpTargetEntity->GetPosition().Z().GetFloat());
    }

    if (mActivationRange > distanceToTarget)
    {
        // The glue sphere shrinks as the glue timer runs out.
        if (kDebugDrawSecurityGuard_ShowGlue)
        {
            SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawSphere(
                mpMyNavigation->GetPosition() + Vector3(0.0f, 4.0f, 0.0f), (mGlueTimer / mGlueTimeOut * 1.0f).GetFloat(),
                xcore::tRGBA::kPurple, xcore::tRGBA(0.0f, 0.0f, 0.5f, 0.2f), 12);
        }

        // Too far: close in at full speed.
        if (distanceToTarget > mOptimalDistanceFromSkater)
        {
            mbHasSpeedRecommendation = true;
            mbIsActive = true;
            mSpeed = mMaxSpeed;

            if (kDebugDrawSecurityGuard_ShowGlue)
            {
                SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawArrow(
                    mpMyNavigation->GetPosition() + Vector3(0.0f, 4.0f, 0.0f), mpMyNavigation->GetPosition() + Vector3(0.0f, 6.0f, 0.0f),
                    xcore::tRGBA::kPurple, xcore::tRGBA::kGreen, 12);
            }
        }

        // Close enough: hold back, but only for the glue time.
        if (mOptimalDistanceFromSkater > distanceToTarget)
        {
            if (!bGlueActive)
            {
                bGlueActive = true;
                mGlueTimer = mGlueTimeOut;
            }

            if (mGlueTimer > 0.0f)
            {
                mbHasSpeedRecommendation = true;
                mbIsActive = true;
                mSpeed = seekSpeed * 0.75f;

                if (kDebugDrawSecurityGuard_ShowGlue)
                {
                    SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawArrow(
                        mpMyNavigation->GetPosition() + Vector3(0.0f, 4.0f, 0.0f), mpMyNavigation->GetPosition() + Vector3(0.0f, 2.0f, 0.0f),
                        xcore::tRGBA::kPurple, xcore::tRGBA::kRed, 12);
                }
            }
        }
    }

    if (bGlueActive)
        mGlueTimer -= mDT;
}

} // namespace LivingWorld
} // namespace Sk8
