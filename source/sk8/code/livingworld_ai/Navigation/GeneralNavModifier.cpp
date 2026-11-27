// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::GeneralNavModifier: the "rules of the road" navigation modifier, which resolves how
/// a pedestrian's predicted path meets another entity's and steers, stops or follows to give way.
// The asserts and the profile marker keep the binary's __LINE__ values through #line directives.

#include "generalnavmodifier.h"

#include "navigation.h"
#include "debug/debugoverlay.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgen.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/profiling/Profile.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/util/UCOM.h"
#include "sim/sim.h"

namespace
{
    typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;
}

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;


static cVarBoolRef kDebugGeneralNavModifier_ShowQuadrantTests("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_ShowQuadrantTests", "Show GeneralNavModifier Quadrant Tests", false, NULL);
static cVarBoolRef kDebugGeneralNavModifier_ShowSituations("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_ShowSituations", "Show GeneralNavModifier Situation Results", false, NULL);
static cVarFloatRef kDebugGeneralNavModifier_maxTurnAngle("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_maxTurnAngle", "Max Turn Angle: Degrees", 8.0, 0.1f, 360.0, NULL);
static cVarBoolRef kDebugGeneralNavModifier_ShowSkaterSituations("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_ShowSkaterSituations", "Show GeneralNavModifier Skater Situation Results", false, NULL);
static cVarBoolRef kDebugGeneralNavModifier_ShowChaseSituations("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_ShowChaseSituations", "Show GeneralNavModifier Chase Situation Results", false, NULL);
static cVarFloatRef kDebugGeneralNavModifier_ZeroVelocityThreshold("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_ZeroVelocityThreshold", "ZeroVelocity Threshold", 0.1f, 0.000001f, 2.0, NULL);
static cVarBoolRef kDebugGeneralNavModifier_AllowHandlePerpendicular("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_AllowHandlePerpendicular", "Allow Handle Perpendicular", true, NULL);
static cVarBoolRef kDebugGeneralNavModifier_AllowHandleIntersectOpposing("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_AllowHandleIntersectOpposing", "Allow Handle Intersect Opposing", true, NULL);
static cVarBoolRef kDebugGeneralNavModifier_AllowHandleIntersectNonOpposing("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_AllowHandleIntersectNonOpposing", "Allow Handle Intersect Non Opposing", true, NULL);
static cVarBoolRef kDebugGeneralNavModifier_AllowHandleMinDistance("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_AllowHandleMinDistance", "Allow Handle MinDistance", true, NULL);
static cVarBoolRef kDebugGeneralNavModifier_DEBUGFORCESTOP("AI_Navigation_Modifier_RulesOfRoad", "kDebugGeneralNavModifier_DEBUGFORCESTOP", "Debug Force Stop", false, NULL);
static cVarFloatRef kPerpendicularDot("AI_Navigation_Modifier_RulesOfRoad", "kPerpendicularDot", "Perpendicular DotProdThreshold", 0.9f, 0.0, 1.0, NULL);

// 0x82BD2C58
GeneralNavModifier::GeneralNavModifier()
    : mTarget(0.0f, 0.0f, 0.0f)
    , mIntentPacket(false)
    , mTurnMask(IntentGen::eTurnBits_All)
    , mpMyNavigation(NULL)
    , mpTargetEntity(NULL)
    , mbIsActive(false)
    , mbIsEnabled(true)
{
}

// 0x82B8EE70
GeneralNavModifier::~GeneralNavModifier()
{
}

// 0x82B7C190
void GeneralNavModifier::Init(const Navigation *pMyNavigation)
{
#line 47
    XCORE_ASSERT(pMyNavigation);
    mpMyNavigation = pMyNavigation;
}

/**
  \brief Sets the tuning of the modifier.
  \param predictTime    How far ahead (seconds) the two paths are predicted.
  \param minDistance    Distance to the other entity below which the pedestrian stops turning.
  \param stopDistance   Distance below which a burdened pedestrian stops.
  \param dodgeDistance  Distance kept when dodging.
*/
// 0x82B7C200
void GeneralNavModifier::SetParamData(const rw::math::vpu::VecFloat &predictTime, rw::math::vpu::VecFloat minDistance, rw::math::vpu::VecFloat stopDistance, rw::math::vpu::VecFloat dodgeDistance)
{
    mPredictTime = predictTime;
    mMinInterEntityDistance = minDistance;
    mDodgeDistance = dodgeDistance;
    mStopDistance = stopDistance;
}

// 0x82B7C248
unsigned int GeneralNavModifier::GetTurnMask() const
{
    return mTurnMask;
}

/**
  \brief Resolves the situation against an entity and records the recommendations; a pedestrian
         that is no longer in a perpendicular situation stops following its pathing master.
  \param pEntity  The entity to give way to.
  \param pNavRig  The pedestrian's nav rig.
*/
// 0x82BBD370
void GeneralNavModifier::RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig)
{
#line 70
    PROFILE_FUNCTION();

    mpTargetEntity = pEntity;
    mbIsActive = false;
    mbHasSpeedRecommendation = false;
    mbHasIntentRecommendation = false;
    mbHasTargetRecommendation = false;
    mMaxTurnAngleDegrees = kDebugGeneralNavModifier_maxTurnAngle;

    if (mbIsEnabled)
    {
        ResolveSituation(pNavRig);

        if (mSituation != eSituationType_Burdened_Perpendicular)
        {
            Sk8::Pedestrian *pMyPedestrian = static_cast<Sk8::Pedestrian *>(mpMyNavigation->GetEntity());
            tPedestrianStateStorage &myStorage = pMyPedestrian->GetAIStateStorage();

            if (myStorage.IsPathingSlave())
            {
                Sk8::Pedestrian *pMaster = Sk8::TheSimulation::Get().GetLivingWorldManager().GetPedestrian(myStorage.mIsSlave_MastersId);
                if (pMaster == NULL)
                {
                    pMaster = pMyPedestrian;
                }
                pMaster->ClearPathingMasterSlaveChain();
                myStorage.mIsSlave_MastersId = -1;
            }
        }

        if (kDebugGeneralNavModifier_ShowSituations)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            if (mbHasTargetRecommendation)
            {
                debugOverlay.DrawCircle(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.25f, 5,
                                        xcore::tRGBA::kBlack, xcore::tRGBA::kRed, 12);
            }
        }
    }
}

/**
  \brief Recommends a speed of zero.
*/
// 0x82BB0090
void GeneralNavModifier::ForceStop()
{
    mbHasSpeedRecommendation = true;
    mbIsActive = true;
    mSpeed = 0.0f;

    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
    if (kDebugGeneralNavModifier_DEBUGFORCESTOP)
    {
        debugOverlay.DrawCircle(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 0.5f, 0.0f), 0.25f, 5,
                                xcore::tRGBA::kBlack, xcore::tRGBA::kYellow, 6);
    }
}

// 0x82B7C258
void GeneralNavModifier::Reset()
{
    mbHasTargetRecommendation = false;
    mTurnMask = IntentGen::eTurnBits_All;
    mbHasSpeedRecommendation = false;
    mbHasIntentRecommendation = false;
    mbIsActive = false;
}

/**
  \brief Predicts where the pedestrian's path meets the target entity's and classifies the situation:
         no intersection; burdened (the pedestrian must give way) crossing nearly perpendicular, head
         on (opposing), or otherwise; then handles it when its console switch allows. Within the
         minimum or stop distance a moving pedestrian may no longer turn.
  \param pNavRig  The pedestrian's nav rig (unused).
*/
// 0x82BB8CF8
void GeneralNavModifier::ResolveSituation(Pathogen::NavRig *pNavRig)
{
    const Vector3 heading = Math::NormalizeXZ(mpMyNavigation->GetEntity()->GetVelocity());

    Sk8::Debug::DebugOverlay *pSituationOverlay = NULL;
    if (kDebugGeneralNavModifier_ShowSituations)
    {
        pSituationOverlay = &DebugOverlayHolder::Get();
    }

    // Paths whose closest points are within this distance intersect.
    const VecFloat lineIntersectTolerance(10.0f);
    Sk8::geotest::PredictIntersectDistance(mIntersectInfo,
                                           mpMyNavigation->GetEntity()->GetPosition(), mpMyNavigation->GetEntity()->GetVelocity(),
                                           mpTargetEntity->GetPosition(), mpTargetEntity->GetVelocity(),
                                           mPredictTime, lineIntersectTolerance, pSituationOverlay);

    Sk8::Debug::DebugOverlay *pDebugOverlay = NULL;
    if (kDebugGeneralNavModifier_ShowQuadrantTests)
    {
        pDebugOverlay = &DebugOverlayHolder::Get();
    }

    // Where the target is now, and where it will be in a second, as seen from the pedestrian.
    mQuadrant = Sk8::geotest::ResolveQuadrant(mpMyNavigation->GetEntity()->GetPosition(), heading,
                                              mpTargetEntity->GetPosition(), pDebugOverlay);
    mTargetQuadrant = Sk8::geotest::ResolveQuadrant(mpMyNavigation->GetEntity()->GetPosition(), heading,
                                                    mpTargetEntity->GetPosition() + mpTargetEntity->GetVelocity(), pDebugOverlay);
    mDistance = Magnitude(mpTargetEntity->GetPosition() - mpMyNavigation->GetEntity()->GetPosition());

    if (kDebugGeneralNavModifier_ShowSituations)
    {
        if (pDebugOverlay == NULL)
        {
            pDebugOverlay = &DebugOverlayHolder::Get();
        }

        // The distance, written halfway between the two, and the line between them.
        pDebugOverlay->DrawText3D(Vector3(0.0f, 1.0f, 0.0f) + mpMyNavigation->GetEntity()->GetPosition()
                                      + (mpTargetEntity->GetPosition() - mpMyNavigation->GetEntity()->GetPosition()) * 0.5f,
                                  10.0f, xcore::tRGBA::kRed, "%f", mDistance.GetFloat());
        pDebugOverlay->DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                  mpTargetEntity->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kPurple, 12);
    }

    if (mMinInterEntityDistance > mDistance || mStopDistance > mDistance)
    {
        if (kDebugGeneralNavModifier_AllowHandleMinDistance)
        {
            // Moving faster than 0.1 m/s.
            if ((MagnitudeSquared(mpMyNavigation->GetEntity()->GetVelocity()) - 0.1f * 0.1f).GetFloat() > 0.0f)
            {
                mTurnMask = IntentGen::eTurnBits_NoTurn;
                mbIsActive = true;
            }
        }
    }

    if (!mIntersectInfo.bPathIntersect)
    {
        mSituation = eSituationType_NOSITUATION;
        return;
    }

    if (kDebugGeneralNavModifier_ShowQuadrantTests)
    {
        pDebugOverlay->DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                  mpTargetEntity->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kPurple, 12);
    }

    const Vector3 TargetsHeading = Math::NormalizeSafe(mpTargetEntity->GetVelocity());
    const Vector3 MyHeading = Math::NormalizeSafe(mpMyNavigation->GetEntity()->GetVelocity());
    const VecFloat headingDot = Dot(MyHeading, TargetsHeading);
    const VecFloat absHeadingDot = Abs(headingDot);

    // The pedestrian is burdened when it reaches the crossing later than the target; at the same
    // time, when the target is to its front right.
    bool bBurdened = mIntersectInfo.lineDistance1 > mIntersectInfo.lineDistance2;
    if (mIntersectInfo.predictTimeDistance1 == mIntersectInfo.predictTimeDistance2)
    {
        bBurdened = mQuadrant == Sk8::geotest::eQuadrant_FrontRight;
    }

    if (absHeadingDot < kPerpendicularDot && bBurdened)
    {
        mSituation = eSituationType_Burdened_Perpendicular;
        if (!kDebugGeneralNavModifier_AllowHandlePerpendicular)
        {
            return;
        }
        if (mMinInterEntityDistance > mDistance)
        {
            ForceStop();
        }
        HandleBurdened_Perpendicular();
        mbHasTargetRecommendation = true;
    }
    else if (headingDot < 0.0f && mQuadrant == Sk8::geotest::eQuadrant_FrontRight)
    {
        mSituation = eSituationType_Burdened_IntersectOpposing;
        if (!kDebugGeneralNavModifier_AllowHandleIntersectOpposing)
        {
            return;
        }
        HandleBurdened_IntersectOpposing();
        mbHasTargetRecommendation = true;
    }
    else
    {
        mSituation = eSituationType_Burdened_IntersectNonOpposing;
        if (!kDebugGeneralNavModifier_AllowHandleIntersectNonOpposing)
        {
            return;
        }
        HandleBurdened_IntersectNonOpposing();
    }

    mbIsActive = true;
}

// 0x82B7C280
void GeneralNavModifier::HandleBurdened_MinDistance(Pathogen::NavRig *pNavRig)
{
}

/**
  \brief Crossing nearly perpendicular: the pedestrian becomes a pathing slave of the target
         pedestrian (or of the last slave already following it) and targets a point beside or
         behind its master: one unit along the master's x axis when the target is to the front
         right, one unit against it when to the front left, half a unit behind it otherwise.
*/
// 0x82BB0240
void GeneralNavModifier::HandleBurdened_Perpendicular()
{
    tPedestrianStateStorage &myStorage = static_cast<Sk8::Pedestrian *>(mpMyNavigation->GetEntity())->GetAIStateStorage();
    Sk8::Pedestrian *pTargetPedestrian = static_cast<Sk8::Pedestrian *>(UCOM::QueryInterface<Sk8::IPedestrian>(const_cast<Sk8::Entity *>(mpTargetEntity)));
    Sk8::Pedestrian *pMaster;
    const bool bIsSlave = myStorage.IsPathingSlave();

    if (bIsSlave)
    {
        pMaster = Sk8::TheSimulation::Get().GetLivingWorldManager().GetPedestrian(myStorage.mIsSlave_MastersId);
    }
    else
    {
        // Join the end of the chain of pedestrians already following the target.
        pMaster = pTargetPedestrian->GetPathingSlaveTail();
        if (pMaster != NULL)
        {
            myStorage.mIsSlave_MastersId = pMaster->GetID();
            pMaster->GetAIStateStorage().mIsMaster_SlavesId = mpMyNavigation->GetEntity()->GetID();
        }
        else
        {
            myStorage.mIsSlave_MastersId = pTargetPedestrian->GetID();
            pTargetPedestrian->GetAIStateStorage().mIsMaster_SlavesId = mpMyNavigation->GetEntity()->GetID();
            pMaster = pTargetPedestrian;
        }
    }

    if (pMaster != NULL)
    {
        const VecFloat rearOffset(0.5f);
        const VecFloat sideOffset(1.0f);

        if (mQuadrant == Sk8::geotest::eQuadrant_FrontRight)
        {
            mTarget = pMaster->GetPosition() + pMaster->GetTransform().XAxis() * sideOffset;
        }
        else if (mQuadrant == Sk8::geotest::eQuadrant_FrontLeft)
        {
            mTarget = pMaster->GetPosition() - pMaster->GetTransform().XAxis() * sideOffset;
        }
        else
        {
            mTarget = pMaster->GetPosition() - pMaster->GetTransform().ZAxis() * rearOffset;
        }

        if (kDebugGeneralNavModifier_ShowSituations)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            debugOverlay.DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                    mTarget + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kOrange, 12);

            const Vector3 raised(0.0f, 1.5f, 0.0f);
            debugOverlay.DrawLine3D(pMaster->GetPosition() + raised, mTarget + raised, 1, xcore::tRGBA::kPurple, 12);
            debugOverlay.DrawArrow(mpMyNavigation->GetEntity()->GetPosition() + raised, mTarget + raised,
                                   xcore::tRGBA::kPurple, xcore::tRGBA::kRed, 12);
        }
    }
}

/**
  \brief Head on: the pedestrian may not turn and targets a point the minimum distance to the side of
         the target entity's path.
*/
// 0x82BB0810
void GeneralNavModifier::HandleBurdened_IntersectOpposing()
{
    const Vector3 up(0.0f, 1.0f, 0.0f);
    const Vector3 side = Cross(up, mpTargetEntity->GetVelocity());

    mTurnMask = IntentGen::eTurnBits_NoTurn;
    mTarget = mpTargetEntity->GetPosition() - Normalize(side) * mMinInterEntityDistance;

    if (kDebugGeneralNavModifier_ShowSituations)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawLine3D(mpMyNavigation->GetEntity()->GetPosition() + Vector3(0.0f, 1.0f, 0.0f),
                                mTarget + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kRed, 12);
    }
}

/**
  \brief Otherwise burdened: with the target in front, stop within the minimum or stop distance.
*/
// 0x82BB0AB0
void GeneralNavModifier::HandleBurdened_IntersectNonOpposing()
{
    if (mQuadrant == Sk8::geotest::eQuadrant_FrontRight || mQuadrant == Sk8::geotest::eQuadrant_FrontLeft)
    {
        if (mMinInterEntityDistance > mDistance || mStopDistance > mDistance)
        {
            ForceStop();
        }
    }
}

} // namespace LivingWorld
} // namespace Sk8
