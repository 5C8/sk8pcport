// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::SkaterAvoidanceNavModifier: the navigation modifier that makes a pedestrian jump out of
/// the way of a skater coming at it.
// PROFILE_FUNCTION keeps the binary's __LINE__ through a #line directive.

#include "skateravoidancenavmodifier.h"

#include "navigation.h"
#include "debug/debugoverlay.h"
#include "interfaces/iactor.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgen.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "physics/collision/customcollision.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/Profile.h"
#include "scaffold/util/singletonholder.h"

namespace
{
    typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;
}

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

static cVarFloatRef kSkaterAvoidanceNavModifier_influenceradius("AI_Navigation_Modifier_SkaterAvoidance", "kSkaterAvoidanceNavModifier_influenceradius", "SkaterAvoidance Influence Radius", 10.0, 0.1f, 360.0, NULL);
static cVarFloatRef kDebugSkaterAvoidanceNavModifier_MinVelocityToStartAvoid("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_MinVelocityToStartAvoid", "Min Velocity To Start Avoid", 1.0, 0.0, 15.0, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_ShowQuadrantTests("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_ShowQuadrantTests", "Show SkaterAvoidance NavModifier Quadrant Tests", false, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_ShowSituations("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_ShowSituations", "Show SkaterAvoidance Situation Results", false, NULL);
static cVarFloatRef kDebugSkaterAvoidanceNavModifier_maxTurnAngle("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_maxTurnAngle", "Max Turn Angle: Degrees", 8.0, 0.1f, 360.0, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations", "Show SkaterAvoidance Skater Situation Results", false, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_ShowChaseSituations("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_ShowChaseSituations", "Show SkaterAvoidance Chase Situation Results", false, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_AllowHandleAvoidSkater("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_AllowHandleAvoidSkater", "Allow Handle Avoid Skater", true, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_AllowHandleChaser("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_AllowHandleChaser", "Allow Handle Chaser", true, NULL);

// 0x82BD2DC0
SkaterAvoidanceNavModifier::SkaterAvoidanceNavModifier()
    : mTarget(0.0f, 0.0f, 0.0f)
    , mIntentPacket(false)
    , mpMyNavigation(NULL)
    , mpTargetEntity(NULL)
    , mbIsActive(false)
    , mbIsEnabled(true)
{
}

// 0x82B8F0B0
SkaterAvoidanceNavModifier::~SkaterAvoidanceNavModifier()
{
}

// 0x82B7C4B0
void SkaterAvoidanceNavModifier::Init(const Navigation *pMyNavigation)
{
    mpMyNavigation = pMyNavigation;
}

/**
  \brief Sets the tuning of the modifier.
  \param predictTime    How far ahead (seconds) the two paths are predicted.
  \param minDistance    Minimum distance kept to the other entity.
  \param stopDistance   Distance below which the pedestrian stops.
  \param dodgeDistance  Distance below which an approaching skater is dodged.
*/
// 0x82B7C4C0
void SkaterAvoidanceNavModifier::SetParamData(const rw::math::vpu::VecFloat &predictTime, rw::math::vpu::VecFloat minDistance, rw::math::vpu::VecFloat stopDistance, rw::math::vpu::VecFloat dodgeDistance)
{
    mPredictTime = predictTime;
    mMinInterEntityDistance = minDistance;
    mDodgeDistance = dodgeDistance;
    mStopDistance = stopDistance;
}

// 0x82B7C508
unsigned int SkaterAvoidanceNavModifier::GetTurnMask() const
{
    return IntentGen::eTurnBits_All;
}

/**
  \brief Resolves the situation against a skater within the influence radius that moves at least the
         minimum velocity, and records the recommendations.
  \param pEntity  The skater.
  \param pNavRig  The pedestrian's nav rig (unused).
*/
// 0x82BDD5D8
void SkaterAvoidanceNavModifier::RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig)
{
#line 61
    PROFILE_FUNCTION();

    mpTargetEntity = pEntity;
    mbIsActive = false;
    mbHasTargetRecommendation = false;
    mbHasSpeedRecommendation = false;
    mbHasIntentRecommendation = false;
    mMaxTurnAngleDegrees = kDebugSkaterAvoidanceNavModifier_maxTurnAngle;

    if (!mbIsEnabled)
    {
        return;
    }

    if (Magnitude(pEntity->GetPosition() - mpMyNavigation->GetPosition()) > kSkaterAvoidanceNavModifier_influenceradius)
    {
        return;
    }

    if (kDebugSkaterAvoidanceNavModifier_MinVelocityToStartAvoid > Magnitude(pEntity->GetVelocity()))
    {
        return;
    }

    ResolveSituation();

    if (kDebugSkaterAvoidanceNavModifier_ShowSituations)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        if (mbIsActive)
        {
            debugOverlay.DrawCircle(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.25f, 5,
                                    xcore::tRGBA::kBlack, xcore::tRGBA::kRed, 12);
        }
        else
        {
            debugOverlay.DrawCircle(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.25f, 5,
                                    xcore::tRGBA::kBlack, xcore::tRGBA::kTransparent, 12);
        }
    }

    if (kDebugSkaterAvoidanceNavModifier_ShowChaseSituations)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        if (mSituation == eSituationType_Burdened_Chaser)
        {
            debugOverlay.DrawCircle(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.25f, 5,
                                    xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 12);
        }
    }
}

// 0x82B7C518
void SkaterAvoidanceNavModifier::Reset()
{
    mbHasTargetRecommendation = false;
    mbHasSpeedRecommendation = false;
    mbHasIntentRecommendation = false;
    mbIsActive = false;
}

/**
  \brief Predicts where the pedestrian's path meets the skater's, records the skater's quadrant now and
         in a second and its distance, then dodges the skater when it should (and its console switch
         allows).
*/
// 0x82BD8728
void SkaterAvoidanceNavModifier::ResolveSituation()
{
    // The seek direction in the ground plane (the two components come from two calls).
    const Vector3 heading = Normalize(Vector3(mpMyNavigation->GetSeekDirection().GetX(), 0.0f, mpMyNavigation->GetSeekDirection().GetZ()));

    Sk8::Debug::DebugOverlay *pDebugOverlay = NULL;
    if (kDebugSkaterAvoidanceNavModifier_ShowQuadrantTests)
    {
        pDebugOverlay = &DebugOverlayHolder::Get();
    }

    // Paths whose closest points are within this distance intersect.
    const VecFloat lineIntersectTolerance(10.0f);
    Sk8::geotest::PredictIntersectDistance(mIntersectInfo,
                                           mpMyNavigation->GetEntity()->GetPosition(), mpMyNavigation->GetEntity()->GetVelocity(),
                                           mpTargetEntity->GetPosition(), mpTargetEntity->GetVelocity(),
                                           mPredictTime, lineIntersectTolerance, pDebugOverlay);

    // Where the skater is now, and where it will be in a second, as seen from the pedestrian.
    mQuadrant = Sk8::geotest::ResolveQuadrant(mpMyNavigation->GetEntity()->GetPosition(), heading,
                                              mpTargetEntity->GetPosition(), pDebugOverlay);
    mTargetQuadrant = Sk8::geotest::ResolveQuadrant(mpMyNavigation->GetEntity()->GetPosition(), heading,
                                                    mpTargetEntity->GetPosition() + mpTargetEntity->GetVelocity(), pDebugOverlay);
    mDistance = Magnitude(mpTargetEntity->GetPosition() - mpMyNavigation->GetEntity()->GetPosition());

    if (kDebugSkaterAvoidanceNavModifier_ShowSituations)
    {
        // The distance, written halfway between the two.
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawText3D(Vector3(0.0f, 1.0f, 0.0f) + mpMyNavigation->GetEntity()->GetPosition()
                                    + (mpTargetEntity->GetPosition() - mpMyNavigation->GetEntity()->GetPosition()) * 0.5f,
                                10.0f, xcore::tRGBA::kRed, "%f", mDistance.GetFloat());
    }

    if (kDebugSkaterAvoidanceNavModifier_AllowHandleAvoidSkater && Condition_ShouldAvoidSkater())
    {
        HandleBurdened_SkaterAvoid();
    }
}

/**
  \brief Whether the target is an actor (a skater) within the dodge distance that moves towards the
         pedestrian.
  \return  True when the skater should be dodged.
*/
// 0x82BB1778
bool SkaterAvoidanceNavModifier::Condition_ShouldAvoidSkater()
{
    const Sk8::IActor *pActor;
    if (!mpTargetEntity->QueryInterface(&pActor))
    {
        return false;
    }

    // Close enough, and coming at us: the skater's velocity points against the offset from us to it.
    const Vector3 toSkater = mpTargetEntity->GetPosition() - mpMyNavigation->GetEntity()->GetPosition();
    const VecFloat closing = Dot(toSkater, mpTargetEntity->GetVelocity());
    if (!(mDodgeDistance > mDistance) || !(0.0f > closing))
    {
        return false;
    }

    if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                mpTargetEntity->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kGreen, 12);
    }

    return true;
}

// 0x82B7C538
bool SkaterAvoidanceNavModifier::Condition_ShouldAvoidChaser()
{
    return false;
}

// 0x82B7C548
void SkaterAvoidanceNavModifier::HandleBurdened_ChaserAvoid()
{
}

/**
  \brief Picks the jump that gets the pedestrian out of the skater's way and recommends it as a one-stage
         "Avoid" intent. When the paths intersect: stop and jump back if the meeting point is in the
         45-degree cone ahead, else jump to the side by the skater's quadrant. When they do not: compare
         how far along the pedestrian's forward (z) and side (x) axes the skater's line passes, and jump
         across the nearer one.
*/
// 0x82BD2EC0
void SkaterAvoidanceNavModifier::HandleBurdened_SkaterAvoid()
{
    /// The jump chosen, which is also the direction of the debug arrow drawn for it, along the pedestrian's own
    /// axes (z forward, y up, so x points left).
    enum eActionTaken
    {
        eJumpBack = 0,          ///< Minus the z axis.
        eJumpLeft = 1,          ///< The x axis.
        eJumpRight = 2,         ///< Minus the x axis.
        eJumpForward = 3,       ///< The z axis.
    };

    // The seek direction is fetched and not used (the call is in the binary).
    mpMyNavigation->GetSeekDirection();

    mbHasIntentRecommendation = true;
    cIntentGenPacketStage packetStage("Avoid");
    eActionTaken dodgeArrow = eJumpBack;

    if (mIntersectInfo.bPathIntersect)
    {
        // The cone's apex: the pedestrian, at the height of the meeting point.
        Vector3 pos = mpMyNavigation->GetEntity()->GetPosition();
        pos.SetY(mIntersectInfo.lineClosestPoint1.GetY());

        const float angle = 0.7853982f;        // pi / 4
        const float distance = 10.0f;

        const Sk8::geotest::eQuadrant quadrant = Sk8::geotest::ResolveQuadrant(mpMyNavigation->GetEntity()->GetPosition(), mpMyNavigation->GetSeekDirection(),
                                                                               mIntersectInfo.lineClosestPoint1, NULL);

        if (Sk8::geotest::PointInCone(mIntersectInfo.lineClosestPoint1, pos, mpMyNavigation->GetEntity()->GetTransform().ZAxis(),
                                      VecFloat(angle), VecFloat(distance)))
        {
            mSpeed = 0.0f;
            mbHasSpeedRecommendation = true;
            if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
            {
                Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                        xcore::tRGBA::kBlue, "Avoid: FrontCone");
            }
            packetStage.AddAnimIntent("JumpBack");
            dodgeArrow = eJumpBack;
        }
        else
        {
            switch (quadrant)
            {
                case Sk8::geotest::eQuadrant_FrontLeft:
                    if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                    {
                        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                        debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                                xcore::tRGBA::kBlue, "Avoid: FrontLeft");
                    }
                    packetStage.AddAnimIntent("JumpLeft");
                    dodgeArrow = eJumpLeft;
                    break;

                case Sk8::geotest::eQuadrant_RearLeft:
                    if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                    {
                        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                        debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                                xcore::tRGBA::kBlue, "Avoid: RearLeft");
                    }
                    packetStage.AddAnimIntent("JumpLeft");
                    // For both rear quadrants the debug arrow points to the other side than the jump (as shipped).
                    dodgeArrow = eJumpRight;
                    break;

                case Sk8::geotest::eQuadrant_FrontRight:
                    if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                    {
                        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                        debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                                xcore::tRGBA::kBlue, "Avoid: FrontRight");
                    }
                    packetStage.AddAnimIntent("JumpRight");
                    dodgeArrow = eJumpRight;
                    break;

                case Sk8::geotest::eQuadrant_RearRight:
                    if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                    {
                        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                        debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                                xcore::tRGBA::kBlue, "Avoid: RearRight");
                    }
                    packetStage.AddAnimIntent("JumpRight");
                    dodgeArrow = eJumpLeft;
                    break;
            }
        }
    }
    else
    {
        // Intersect the skater's line with the pedestrian's forward and side axes, in the ground plane.
        Vector3 myZNormal = mpMyNavigation->GetEntity()->GetTransform().ZAxis();
        Vector3 theirHeadingNormal = Normalize(mpTargetEntity->GetVelocity());
        Vector3 myXNormal = mpMyNavigation->GetEntity()->GetTransform().XAxis();
        Vector3 myPos = mpMyNavigation->GetEntity()->GetPosition();
        Vector3 theirPos = mpTargetEntity->GetPosition();
        myZNormal.SetY(0.0f);
        theirHeadingNormal.SetY(0.0f);
        myXNormal.SetY(0.0f);
        myPos.SetY(0.0f);
        theirPos.SetY(0.0f);

        // distance1: how far along the pedestrian's axis the skater's line passes.
        Sk8::Physics::LineIntersectInfo zInfo;
        Sk8::Physics::LineIntersectInfo xInfo;
        Sk8::Physics::CustomCollision::Line_Line_Test(myPos, myZNormal, theirPos, theirHeadingNormal, zInfo);
        Sk8::Physics::CustomCollision::Line_Line_Test(myPos, myXNormal, theirPos, theirHeadingNormal, xInfo);

        if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            debugOverlay.DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() - myZNormal * 2.0f + Vector3(0.0f, 1.0f, 0.0f),
                                    mpMyNavigation->GetEntity()->GetPosition() + myZNormal * 2.0f + Vector3(0.0f, 1.0f, 0.0f),
                                    1, xcore::tRGBA::kYellow, 12);
            debugOverlay.DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() - myXNormal * 2.0f + Vector3(0.0f, 1.0f, 0.0f),
                                    mpMyNavigation->GetEntity()->GetPosition() + myXNormal * 2.0f + Vector3(0.0f, 1.0f, 0.0f),
                                    1, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawLine3D(mpTargetEntity->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                    mpTargetEntity->GetPosition() + theirHeadingNormal * 4.0f + Vector3(0.0f, 1.0f, 0.0f),
                                    1, xcore::tRGBA::kPurple, 12);
            debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 1000.0f, xcore::tRGBA::kBlue,
                                    "Z %.4f  : X %.4f", zInfo.distance1.GetFloat(), xInfo.distance1.GetFloat());
            debugOverlay.DrawSphere(mpMyNavigation->GetEntity()->GetPosition() + myZNormal * zInfo.distance1 + Vector3(0.0f, 1.0f, 0.0f),
                                    0.05f, xcore::tRGBA::kYellow, xcore::tRGBA::kYellow, 12);
            debugOverlay.DrawSphere(mpMyNavigation->GetEntity()->GetPosition() + myXNormal * xInfo.distance1 + Vector3(0.0f, 1.0f, 0.0f),
                                    0.05f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 12);
        }

        if (Abs(zInfo.distance1) > Abs(xInfo.distance1))
        {
            if (xInfo.distance1 > 0.0f)
            {
                packetStage.AddAnimIntent("JumpRight");
                dodgeArrow = eJumpRight;
                if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                {
                    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                    debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                            xcore::tRGBA::kBlue, "Diagonal1");
                }
            }
            else
            {
                packetStage.AddAnimIntent("JumpLeft");
                dodgeArrow = eJumpLeft;
                if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                {
                    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                    debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                            xcore::tRGBA::kBlue, "Diagonal2");
                }
            }
        }
        else
        {
            if (zInfo.distance1 > 0.0f)
            {
                packetStage.AddAnimIntent("JumpBack");
                dodgeArrow = eJumpBack;
                if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                {
                    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                    debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                            xcore::tRGBA::kBlue, "Diagonal3");
                }
            }
            else
            {
                packetStage.AddAnimIntent("JumpForward");
                dodgeArrow = eJumpForward;
                if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
                {
                    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                    debugOverlay.DrawText3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1000.0f,
                                            xcore::tRGBA::kBlue, "Diagonal4");
                }
            }
        }
    }

    packetStage.SetRotateToTarget(false);
    mIntentPacket.SetPacketStage(packetStage);
    mbIsActive = true;
    mSituation = eSituationType_Burdened_AvoidSkater;

    if (kDebugSkaterAvoidanceNavModifier_ShowSkaterSituations)
    {
        // A line to the meeting point (orange when the paths intersect), and an arrow along the dodge.
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        const Vector3 pos = mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 0.5f, 0.0f);
        debugOverlay.DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                mIntersectInfo.lineClosestPoint1 + Vector3(0.0f, 1.0f, 0.0f), 1,
                                mIntersectInfo.bPathIntersect ? xcore::tRGBA::kOrange : xcore::tRGBA::kBlue, 12);

        if (mbHasIntentRecommendation)
        {
            switch (dodgeArrow)
            {
                case eJumpBack:
                    debugOverlay.DrawArrow(pos, pos + mpMyNavigation->GetEntity()->GetTransform().ZAxis() * -1.0f,
                                           xcore::tRGBA::kYellow, xcore::tRGBA::kRed, 15);
                    break;

                case eJumpRight:
                    debugOverlay.DrawArrow(pos, pos + mpMyNavigation->GetEntity()->GetTransform().XAxis() * -1.0f,
                                           xcore::tRGBA::kGreen, xcore::tRGBA::kRed, 15);
                    break;

                case eJumpLeft:
                    debugOverlay.DrawArrow(pos, pos + mpMyNavigation->GetEntity()->GetTransform().XAxis(),
                                           xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 15);
                    break;

                case eJumpForward:
                    debugOverlay.DrawArrow(pos, pos + mpMyNavigation->GetEntity()->GetTransform().ZAxis(),
                                           xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 15);
                    break;
            }
        }
    }
}

} // namespace LivingWorld
} // namespace Sk8
