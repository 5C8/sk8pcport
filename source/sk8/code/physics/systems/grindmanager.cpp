// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindManager: owns and runs the grind systems of a physical player (collision, materials,
/// investigation, balance, engagement, controls, jumper), the grind permission, time in grind, coping gravity relief
/// and the state flicker monitor.
#include "grindmanager.h"

#include "grindbalance.h"
#include "grindcontrols.h"
#include "grindengagement.h"
#include "grindexits.h"
#include "grindinvestigator.h"
#include "grindmaterials.h"
#include "physicstrajectoryselector.h"
#include "statechanger.h"
#include "generated/attribsys/classes/physics_grinds.h"
#include "physics/collision/grindcollision.h"
#include "physics/collision/grindgeometry.h"
#include "physics/grindutils.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor: creates the grind systems.
  \param processedPhysIn     The processed physics input.
  \param skateboard          The skateboard.
  \param wipeout             The wipeout system.
  \param stateChanger        The physics state changer.
  \param trajectorySelector  The trajectory selector.
*/
// 0x82DD39B0
#line 27
GrindManager::GrindManager(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, Wipeout *wipeout, PhysicalPlayerStateChanger *stateChanger, TrajectorySelector *trajectorySelector)
: mProcessedPhysIn(processedPhysIn),
  mSkateboard(skateboard),
  mStateChanger(stateChanger)
{
    mCollision = new (kMemCategory_Physics, "GrindCollision", EA::Allocator::MEM_PERM) GrindCollision(processedPhysIn);
    mMaterialsManager = new (kMemCategory_Physics, "GrindMaterialsManager", EA::Allocator::MEM_PERM) GrindMaterialsManager(processedPhysIn, skateboard, mCollision, trajectorySelector);
    mInvestigator = new (kMemCategory_Physics, "GrindInvestigator", EA::Allocator::MEM_PERM) GrindInvestigator(processedPhysIn, skateboard, mCollision);
    mBalance = new (kMemCategory_Physics, "GrindBalance", EA::Allocator::MEM_PERM) GrindBalance(processedPhysIn);
    mEngagement = new (kMemCategory_Physics, "GrindEngagement", EA::Allocator::MEM_PERM) GrindEngagement(processedPhysIn, wipeout);
    mControls = new (kMemCategory_Physics, "GrindControls", EA::Allocator::MEM_PERM) GrindControls(processedPhysIn);
    mGrindJumper = new (kMemCategory_Physics, "GrindJumper", EA::Allocator::MEM_PERM) GrindJumper(processedPhysIn, skateboard);

    mTimeInGrind = 0.0f;
    mGravityReliefTimer = 0.0f;
    mFlickerState = PHYSICS_STATE_INVALID;
    mInvestigation.mIsGrindPossible = false;
    mGrindForbidden = false;
    mTooMuchStateFlickering = false;
    mStateFlickerScore = 0;
    mFlickerAvoidGrindFrames = 0;
}

/**
  \brief Destructor: deletes the grind systems.
*/
// 0x82DD3D50
#line 53
GrindManager::~GrindManager()
{
    delete mMaterialsManager;
    mMaterialsManager = NULL;
    delete mCollision;
    mCollision = NULL;
    delete mInvestigator;
    mInvestigator = NULL;
    delete mBalance;
    mBalance = NULL;
    delete mEngagement;
    mEngagement = NULL;
    delete mControls;
    mControls = NULL;
    delete mGrindJumper;
    mGrindJumper = NULL;
}

#line 65
static cVarBoolRef kEnableUsualGrinds("Physics", "kEnableUsualGrinds", "kEnableUsualGrinds", true, NULL);

/**
  \brief One frame of the grind systems: flicker monitor, permission and time in grind, then the grind collision,
         materials, investigation (with the grind geometry and its tweaks), coping assistance, balance, engagement,
         controls and the jumper; the investigation goes to the processed physics input.
*/
// 0x82DEEC30
#line 68
void GrindManager::Update()
{
    PROFILE_FUNCTION();
    mInvestigation.Reset();

    {
#line 75
        PROFILE_SCOPE(MonitorStateFlickering);
        MonitorStateFlickering();
    }

    {
#line 80
        PROFILE_SCOPE(UpdateGrindPermission);
        UpdateGrindPermission();
    }

    {
#line 85
        PROFILE_SCOPE(UpdateTimeInGrind);
        UpdateTimeInGrind();
    }

    if (kEnableUsualGrinds)
    {
#line 92
        PROFILE_SCOPE(FindNearbyPrimitives);
        mCollision->FindNearbyPrimitives();
    }

    {
#line 98
        PROFILE_SCOPE(mMaterialsManager_Update);
        mMaterialsManager->Update();
    }

    {
#line 103
        PROFILE_SCOPE(mInvestigator_Update);
        mInvestigation = mInvestigator->Update(mGrindForbidden);
    }

    {
#line 108
        PROFILE_SCOPE(UpdateFrictionVsTime);
        UpdateFrictionVsTime();
    }

    if (mInvestigation.mIsGrindPossible)
    {
        {
#line 117
            PROFILE_SCOPE(CalcGrindGeometry);
            mInvestigation.mGrindGeometry = GrindGeometryAnalyzer::CalcGrindGeometry(mInvestigation.mGrindPrimitive, mInvestigation.mPrimitiveLocation, *mSkateboard->GetPhysicsIsland());
        }

        {
#line 124
            PROFILE_SCOPE(TweakForGeometry);
            mInvestigator->TweakForGeometry(&mInvestigation, mBalance->GetExitLeanAngleDeg(), mBalance->GetExitLeanHighSideDir());
        }
    }

    {
#line 131
        PROFILE_SCOPE(ManageCopingAssistance);
        ManageCopingAssistance();
    }

    {
#line 137
        PROFILE_SCOPE(mBalance_Update);
        mBalance->Update(&mInvestigation, *mSkateboard->GetPhysicsIsland());
    }

    {
#line 144
        PROFILE_SCOPE(mEngagement_Update);
        mEngagement->Update(&mInvestigation);
    }

    {
#line 151
        PROFILE_SCOPE(mControls_Update);
        mControls->Update(&mInvestigation);
    }

    {
#line 157
        PROFILE_SCOPE(mGrindJumper_Update);
        mGrindJumper->Update(&mInvestigation);
    }

    mProcessedPhysIn->mGrindInvestigation = mInvestigation;
}

#line 168
static cVarIntRef kDeckFlickerScore("Physics_Grinds", "kDeckFlickerScore", "Deck Grind Flicker Score", 50, 0, 1000, NULL);
static cVarIntRef kTruckFlickerScore("Physics_Grinds", "kTruckFlickerScore", "Truck Grind Flicker Score", 20, 0, 1000, NULL);
static cVarIntRef kTooMuchFlickerThresh("Physics_Grinds", "kTooMuchFlickerThresh", "Too Much Flicker Thresh", 151, 0, 100000, NULL);

/**
  \brief Scores changes of the physics state into grinds (deck grinds score more than the 5-0, a 50-50 not at all); the score
         decays each frame, and too much of it means too much flickering.
*/
// 0x82DD3E08
#line 173
void GrindManager::MonitorStateFlickering()
{
    const ePhysicsState physicsState = mProcessedPhysIn->mPhysicsState;
    if (physicsState != mFlickerState)
    {
        switch (physicsState)
        {
        case PHYSICS_STATE_GRIND_BOARDSLIDE:
        case PHYSICS_STATE_GRIND_TIPSLIDE:
        case PHYSICS_STATE_GRIND_BACKSLASH:
            mStateFlickerScore += kDeckFlickerScore;
            break;

        case PHYSICS_STATE_GRIND_5_O:
            mStateFlickerScore += kTruckFlickerScore;
            break;

        default:
            break;
        }
        mFlickerState = physicsState;
    }

    int stateFlickerScore = mStateFlickerScore - 1;
    if (stateFlickerScore < 0)
    {
        stateFlickerScore = 0;
    }
    mStateFlickerScore = stateFlickerScore;
    mTooMuchStateFlickering = stateFlickerScore > kTooMuchFlickerThresh;
}

#line 208
static cVarIntRef kStateFlickerAvoidGrindFrames("Physics_Grinds", "kStateFlickerAvoidGrindFrames", "State Flicker Avoid Grind Frames", 90, 0, 300, NULL);

/**
  \brief Decides whether grinds are forbidden this frame: braking, pushing, grinds made illegal, the animation's
         danger zone, a while after too much state flickering, the state changer, or a grind start made illegal
         outside a grind.
*/
// 0x82DDFBF8
#line 211
void GrindManager::UpdateGrindPermission()
{
    int flickerAvoidGrindFrames;
    if (mTooMuchStateFlickering)
    {
        flickerAvoidGrindFrames = kStateFlickerAvoidGrindFrames;
    }
    else
    {
        flickerAvoidGrindFrames = mFlickerAvoidGrindFrames - 1;
        if (flickerAvoidGrindFrames < 0)
        {
            flickerAvoidGrindFrames = 0;
        }
    }

    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    mFlickerAvoidGrindFrames = flickerAvoidGrindFrames;
    mGrindForbidden = processedPhysIn->mIsGenerallyBraking || processedPhysIn->mIsGenerallyPushing || processedPhysIn->mGrindIllegal
                      || processedPhysIn->mAnimationDangerZone || flickerAvoidGrindFrames > 0 || mStateChanger->WouldPreventGrind()
                      || (mProcessedPhysIn->mGrindStartIllegal && mProcessedPhysIn->mPhysicsCategory != PHYSICS_CATEGORY_GRIND);
}

/**
  \brief Counts the time in a grind (zero outside grinds).
*/
// 0x82DCFF08
#line 227
void GrindManager::UpdateTimeInGrind()
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const bool isGrinding = processedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GRIND || processedPhysIn->mPhysicsState == PHYSICS_STATE_NONSPECIFIC;
    if (isGrinding)
    {
        mTimeInGrind = processedPhysIn->mTimeDelta + mTimeInGrind;
    }
    else
    {
        mTimeInGrind = 0.0f;
    }
}

/**
  \brief The grind friction scale for the time in the grind.
*/
// 0x82DDFD20
#line 236
void GrindManager::UpdateFrictionVsTime()
{
    mInvestigation.mFrictionTimeScalar = TheGlobalAttributeCollection::Get().physics_grinds_default->FrictionVsTime().Evaluate(mTimeInGrind);
}

#line 247
static cVarFloatRef kMinCopingVert("Physics_Grinds_Coping", "kMinCopingVert", "Min Coping Vert", 0.85f, 0.0, 1.0, NULL);

/**
  \brief Riding up into a coping steeply enough starts a gravity relief timer (from the vertical speed and the speed
         along the coping), which then counts down.
*/
// 0x82DDFDC8
#line 250
void GrindManager::ManageCopingAssistance()
{
    if (mInvestigation.mIsGrindPossible)
    {
        const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
        if (processedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GROUND)
        {
            if (GrindUtils::CalcVerticalApproach(mInvestigation.mPrimitiveTangent, processedPhysIn->mVelocity) > kMinCopingVert)
            {
                const rw::math::vpu::Vector3 velocity = processedPhysIn->mVelocity;
                const float linearSpeed = rw::math::vpu::Abs(rw::math::vpu::Dot(mInvestigation.mPrimitiveTangent, velocity));
                const float reliefTime = TheGlobalAttributeCollection::Get().physics_grinds_default->TimeOfGravityReliefVsVerticalSpeed().Evaluate(velocity.GetY());
                mGravityReliefTimer = TheGlobalAttributeCollection::Get().physics_grinds_default->GravityReliefTimeVsLinearSpeed().Evaluate(linearSpeed) * reliefTime;
            }
        }
    }

    mGravityReliefTimer = rw::math::vpu::Max(0.0f, mGravityReliefTimer - mProcessedPhysIn->mTimeDelta);
    mInvestigation.mGravityReliefTimer = mGravityReliefTimer;
}

/**
  \brief Fills the grind output: whether the skater jumped out of a grind and whether there is a hang primitive.
  \param physOut_outArg  The output to fill.
*/
// 0x82DD3EF0
#line 283
void GrindManager::FillPhysOut(PhysOut *physOut_outArg) const
{
    mGrindJumper->FillPhysOut(physOut_outArg);
    physOut_outArg->GetGrinds()->SetHangPrimitiveExists(mInvestigation.mHangPrimitiveExists);
}

} // namespace Physics
} // namespace Sk8
