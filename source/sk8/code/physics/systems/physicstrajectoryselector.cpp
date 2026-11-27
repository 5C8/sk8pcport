// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::TrajectorySelector: launches a fan of predicted air trajectories when the skater leaves the ground,
/// scores them (landing surface, wall rides, grinds within reach) and keeps the winner, adjusted onto a grind when
/// one is targeted.
#include "physicstrajectoryselector.h"

#include "physics/systems/grindairadjust.h"
#include "physics/physdata.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_reckoning.h"
#include "generated/attribsys/classes/physics_trajectory.h"
#include "generated/attribsys/classes/physicsdeck.h"
#include "physics/collision/grinddata.h"
#include "physics/collision/grindprediction.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/physicsisland.h"
#include "physics/physicsutility.h"
#include "physics/physicsworld.h"
#include "physics/privatephysdata.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>
SK8_MOD_offboard(namespace Mods { namespace OffBoard { void MountTrajectoryStart(const Sk8::Physics::ProcessedPhysIn *ppi, const Sk8::Physics::TrajectoryLaunchInfo &launchInfo, rw::math::vpu::Vector3 &startTrajectoryPos, rw::math::vpu::Vector3 &startBoardPos); } })  // MOD(offboard) H38

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarBoolRef kbDebugDraw("Physics_Trajectory", "kbDebugDraw", "Debug Draw", false, NULL);
static cVarBoolRef kShowTrajectorySelect("Physics_Trajectory", "kShowTrajectorySelect", "Show Trajectory Info", false, NULL);
static cVarBoolRef kShowTrajectories("Physics_Trajectory", "kShowTrajectories", "Show Trajectories", false, NULL);
static cVarBoolRef kShowRawTrajectory("Physics_Trajectory", "kShowRawTrajectory", "Show Raw Trajectory", false, NULL);
static cVarBoolRef kShowAITrajInfo("Physics_Trajectory", "kShowAITrajInfo", "Show AI Traj Info", false, NULL);
static cVarBoolRef kSelectCentralTrajectory("Physics_Trajectory", "kSelectCentralTrajectory", "No Trajectory Help", false, NULL);
static cVarBoolRef kShowNormalCalculation("Physics_Trajectory", "kShowNormalCalculation", "Show Normal Info", false, NULL);
static cVarBoolRef kShowWallInfo("Physics_Trajectory", "kShowWallInfo", "Show Wall Info", false, NULL);
static cVarFloatRef kAiTrajectoryMinVelRatio("Physics_Trajectory_Ai", "kAiTrajectoryMinVelRatio", "kAiTrajectoryMinVelRatio", 0.333f, 0.0, 100.0, NULL);
static cVarFloatRef kAiTrajectoryMaxVelRatio("Physics_Trajectory_Ai", "kAiTrajectoryMaxVelRatio", "kAiTrajectoryMaxVelRatio", 3.0, 0.0, 100.0, NULL);

/**
  \brief Constructor: no trajectories yet, and the grind orientations allocated.
  \param owner            The skater entity.
  \param processedPhysIn  The processed physics input.
*/
// 0x82DE6600
#line 50
TrajectorySelector::TrajectorySelector(const Sk8::Entity *owner, const ProcessedPhysIn *processedPhysIn)
: mWinningResults(NULL),
  mLaunchInfo(),
  mInitialOffset(0.0f, 0.0f, 0.0f),
  mCOMPosLocalSpace(0.0f, 0.0f, 0.0f),
  mAIPath_COMPosLocalSpace(0.0f, 0.0f, 0.0f),
  mAIPath_TrajError(0.0f, 0.0f, 0.0f),
  mBoardPosLocalSpace(0.0f, 0.0f, 0.0f),
  mStartBoardPos(0.0f, 0.0f, 0.0f),
  mStartTrajectoryPos(0.0f, 0.0f, 0.0f),
  mSuggestedLandingNormal(0.0f, 1.0f, 0.0f),
  mGrindTestResultsValid(false),
  mOwner(owner),
  mProcessedPhysIn(processedPhysIn),
  mPossibleGrindOrientations(new (kMemCategory_Physics, "Grind Orientations", 1) PossibleGrindOrientations),
  mHighestWallRideCollPos(0.0f),
  mPass(0),
  mNumTrajectories(0),
  mBestTrajectory(0),
  mOnVert(false),
  mGrindBonusAwarded(false),
  mTargetingGrind(false),
  mSuggestedLandingNormalIsValid(false),
  mJustStartedQuery(false),
  mReady(false),
  mIsAITrajectoryFollowing(false),
  mHasJustChanged(false),
  mTargetingWallRide(false)
{
    for (int trajectory = 0; trajectory < MAX_NUM_TRAJECTORIES; ++trajectory)
    {
        mScores[trajectory] = 0.0f;
        mWallRideScore[trajectory] = 0.0f;
        mIsWallRide[trajectory] = false;
    }
}

/**
  \brief Destructor: frees the grind orientations.
*/
// 0x82DCFA58
#line 88
TrajectorySelector::~TrajectorySelector()
{
    delete mPossibleGrindOrientations;
}

/**
  \brief Drops the selection: not ready, no AI trajectory, no suggested landing normal, first pass, and no winning
         centre of mass trajectory.
*/
// 0x82DD1CF0
#line 93
void TrajectorySelector::Reset()
{
    mReady = false;
    mIsAITrajectoryFollowing = false;
    mSuggestedLandingNormalIsValid = false;
    mHasJustChanged = false;
    mPass = 0;
    mAIPath_TrajError = rw::math::vpu::GetVector3_Zero();
    mWinningTrajectoryCOM.Reset();
}

/**
  \brief Launches the second pass: the trajectories fan out from the first pass's winning velocity over the narrower
         second pass cone.
*/
// 0x82DE6970
#line 108
void TrajectorySelector::LaunchSecondPass()
{
    XCORE_PRINT("Physics", "Second Pass\n");
    mLaunchInfo.startVel = mWinningData.mTrajectoryVelocity;
    mLaunchInfo.coneAngleX = TheGlobalAttributeCollection::Get().physics_trajectory_default->ConeAngleXSecondPass();
    mLaunchInfo.coneAngleZ = TheGlobalAttributeCollection::Get().physics_trajectory_default->ConeAngleZSecondPass();
    Launch();
    mPass = 2;
}

/**
  \brief Fans the launch velocities out over the launch cone: trajectory 0 keeps the launch velocity, the others
         lie on an ellipse around it (cone angles X and Z, Z scaled by ConeAngleZVsSpeed), each no faster than the
         launch.
*/
// 0x82DD60E0
#line 123
void TrajectorySelector::InitTrajectoryInfo()
{
    mHighestWallRideCollPos = -1000000.0f;
    mNumTrajectories = mLaunchInfo.numTrajectories;
    mTrajectoryData[0].mTrajectoryVelocity = mLaunchInfo.startVel;

    // The cone's axes: sideways (horizontal, across the launch) and the one across both.
    rw::math::vpu::Vector3 xAxis = Math::NormalizeSafe(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), mLaunchInfo.startVel));
    rw::math::vpu::Vector3 zAxis = Math::NormalizeSafe(rw::math::vpu::Cross(xAxis, rw::math::vpu::GetVector3_YAxis()));

    // The cone widens with the speed before the jump (or the launch speed when the player did not jump).
    const rw::math::vpu::Vector3 startVel = mLaunchInfo.startVel;
    float speed = rw::math::vpu::Magnitude(mLaunchInfo.velBeforeJump);
    const float startSpeed = rw::math::vpu::Magnitude(startVel);
    if (!mLaunchInfo.playerJumped)
    {
        speed = startSpeed;
    }

    float xAngle = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(mLaunchInfo.coneAngleX));
    const float zAngleScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->ConeAngleZVsSpeed().Evaluate(speed * 0.05f);
    float zAngle = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(mLaunchInfo.coneAngleZ * zAngleScalar));

    const float speedFactor = rw::math::vpu::Clamp(speed, TheGlobalAttributeCollection::Get().physics_trajectory_default->SpeedFactorMin(), TheGlobalAttributeCollection::Get().physics_trajectory_default->SpeedFactorMax());
    xAxis = xAxis * (rw::math::vpu::Sin(rw::math::vpu::VecFloat(xAngle)) * speedFactor);
    zAxis = zAxis * (rw::math::vpu::Sin(rw::math::vpu::VecFloat(zAngle)) * speedFactor);

    const int numSteps = mNumTrajectories - 1;
    if (numSteps > 0)
    {
        // The other trajectories go round the ellipse in equal steps of a full turn (2 pi).
        const float angleStep = 6.2831855f / static_cast<float>(numSteps);
        float yRot = 0.0f;
        for (int trajectory = 1; trajectory < mNumTrajectories; ++trajectory)
        {
            rw::math::vpu::Vector3 tempVect = startVel + xAxis * rw::math::vpu::Sin(rw::math::vpu::VecFloat(yRot)) + zAxis * rw::math::vpu::Cos(rw::math::vpu::VecFloat(yRot));

            const float trajectorySpeed = rw::math::vpu::Min(static_cast<float>(rw::math::vpu::Magnitude(tempVect)), startSpeed);
            mTrajectoryData[trajectory].mTrajectoryVelocity = Math::NormalizeSafe(tempVect) * trajectorySpeed;
            yRot += angleStep;
        }
    }
}

/**
  \brief Starts a new selection from the launch information (unless a query is still running): the velocity is
         adjusted on verts and the first pass launched.
  \param launchInfo  The launch information.
*/
// 0x82DE6A88
#line 188
void TrajectorySelector::Launch(TrajectoryLaunchInfo &launchInfo)
{
    if (mJustStartedQuery)
    {



        XCORE_PRINT("Physics", "Can't launch query!");
    }
    else
    {
        mBestTrajectory = -1;
        mPass = 0;
        mLaunchInfo = launchInfo;
        mReady = false;
        mGrindBonusAwarded = false;
        AdjustStartingVelOnVerts();
        Launch();
    }
}

/**
  \brief Follows the AI's trajectory instead of a fan of predictions: records its offset from the launch and starts
         a single fake body prediction along it.
*/
// 0x82DD6678
#line 213
void TrajectorySelector::LaunchAIPath()
{
    XCORE_ASSERT(mProcessedPhysIn->mAIPhysicsInput.mValidTrajectory);


    const rw::math::vpu::Vector3 rawStart = mStartTrajectoryPos + mTrajectoryData[0].mTrajectoryVelocity * mLaunchInfo.timeDelta;



    const rw::math::vpu::Vector3 aIStart = mProcessedPhysIn->mAIPhysicsInput.mTrajectory.Get_p0();


    mAIPath_TrajError = rawStart - aIStart;
    mAIPath_COMPosLocalSpace = mProcessedPhysIn->mAIPhysicsInput.mTrajectoryOffset;

    if (kShowAITrajInfo)
    {
        PhysicsUtility::DebugDrawVector("AI Offset", mAIPath_COMPosLocalSpace, 500, 500, 60);
        PhysicsUtility::DebugDrawVector("Current Offset", mCOMPosLocalSpace, 500, 520, 60);
        PhysicsUtility::DebugDrawVector("AI  StartPos", aIStart, 500, 540, 60);
        PhysicsUtility::DebugDrawVector("raw StartPos", rawStart, 500, 560, 60);
        PhysicsUtility::DebugDrawVector("traj Error", mAIPath_TrajError, 500, 580, 60);
    }

    mNumTrajectories = 1;
    mIsAITrajectoryFollowing = true;
    TheSimulation::Get().GetPhysicsWorld().GetPredictor().SetupFakeBodyPrediction(mPhysicsPredictorQuery[0], mProcessedPhysIn->mAIPhysicsInput.mTrajectory, TheGlobalAttributeCollection::Get().physics_reckoning_default->TrajectoryRadius(), 4.0f, kShowTrajectories, 1.0f, 1.0f);
}

/**
  \brief Whether the AI's trajectory can stand in for the launch: it starts close to where the launch puts the
         centre of mass, points the same way, and its speed is within kAiTrajectoryMinVelRatio..kAiTrajectoryMaxVelRatio
         of the launch speed.
  \return True when the AI trajectory is usable.
*/
// 0x82DD1E70
#line 252
bool TrajectorySelector::AIPathIsUseable()
{
    const tTrajectory &aiTrajectory = mProcessedPhysIn->mAIPhysicsInput.mTrajectory;
    const rw::math::vpu::Vector3 &launchVel = mTrajectoryData[0].mTrajectoryVelocity;
    const float distSquared = rw::math::vpu::MagnitudeSquared(mStartTrajectoryPos + launchVel * mLaunchInfo.timeDelta - aiTrajectory.Get_p0());
    const bool closeEnough = distSquared < 1.5f;
    if (!closeEnough)
    {







        XCORE_PRINT("AiPath", "WARNING! AI Trajectory is not close enough distSquared = %f!\n", distSquared);
        return false;
    }

    const bool sameDirection = !(rw::math::vpu::Dot(launchVel, aiTrajectory.Get_v0()) < 0.0f);
    if (!sameDirection)
    {





        XCORE_PRINT("AiPath", "WARNING! AI Trajectory vel in opposite direction!\n");
        return false;
    }

    const float launchSpeed = rw::math::vpu::Magnitude(launchVel);
    if (launchSpeed > 0.0001f)
    {
        const float ratio = static_cast<float>(rw::math::vpu::Magnitude(aiTrajectory.Get_v0())) / launchSpeed;
        if (ratio < kAiTrajectoryMinVelRatio || ratio > kAiTrajectoryMaxVelRatio)
        {


            XCORE_PRINT("AiPath", "[AI] WARNING! AI Trajectory vel differs too much in size (ratio = %f)!\n", ratio);
            return false;
        }
    }
    return true;
}

/**
  \brief Adjusts the launch velocity on verts: a jump off a near vertical ramp that goes up steeply enough is turned
         towards straight up (VertJumpAlignFactor of the way, tilted along the ground normal by the transition input);
         a natural air off a vert (no jump, still on the ground) scales its velocity away from the ramp by
         NaturalAirOffVertsScalar.
*/
// 0x82DD6930
#line 305
void TrajectorySelector::AdjustStartingVelOnVerts()
{


    mOnVert = false;

    const rw::math::vpu::Vector3 groundNormal = mProcessedPhysIn->mGroundNormal;
    const Attrib::Gen::physics_reckoning *reckoning = TheGlobalAttributeCollection::Get().physics_reckoning_default;
    const float vertJumpAlignFactor = reckoning->VertJumpAlignFactor();
    const float vertJumpAlignMaxGroundNormalY = reckoning->VertJumpAlignMaxGroundNormalY();
    const float vertJumpAlignMinJumpDirY = reckoning->VertJumpAlignMinJumpDirY();

    const rw::math::vpu::Vector3 jumpVel = mLaunchInfo.startVel;
    const rw::math::vpu::Vector3 jumpDirection = Math::NormalizeSafe(jumpVel);

    // The jump's part across the ramp: its vertical part plus the horizontal part of its part along the ground normal.
    rw::math::vpu::Vector3 perpendicularJumpVel(0.0f, jumpVel.GetY(), 0.0f);





    rw::math::vpu::Vector3 normalVel = mProcessedPhysIn->mGroundNormal * rw::math::vpu::Dot(jumpVel, mProcessedPhysIn->mGroundNormal);
    normalVel.SetY(0.0f);
    perpendicularJumpVel = perpendicularJumpVel + normalVel;
    const rw::math::vpu::Vector3 perpendicularJumpDir = Math::NormalizeSafe(perpendicularJumpVel);

    // Straight up, tilted along the ground normal by the transition input, carrying the jump's speed across the
    // ramp; its part along the ramp is kept.
    const float perpendicularJumpDirY = perpendicularJumpDir.GetY();
    const float perpendicularJumpSpeed = rw::math::vpu::Magnitude(perpendicularJumpVel);
    const rw::math::vpu::Vector3 parallelJumpVel = jumpVel - perpendicularJumpVel;
    const float transitionScalar = rw::math::vpu::Clamp(mProcessedPhysIn->mTransitionInput - 0.25f, -1.0f, 1.0f);
    const rw::math::vpu::Vector3 newVelDirection = Math::NormalizeSafe(rw::math::vpu::GetVector3_YAxis() - mProcessedPhysIn->mGroundNormal * transitionScalar * TheGlobalAttributeCollection::Get().physics_reckoning_default->VertJumpAlignMaxAngle());
    const float groundNormalY = groundNormal.GetY();
    const rw::math::vpu::Vector3 alignedVel = newVelDirection * perpendicularJumpSpeed + parallelJumpVel;

    if (kShowTrajectorySelect)
    {
        if (groundNormalY > vertJumpAlignMaxGroundNormalY)
        {








            XCORE_PRINT("Physics", "VVV No adjust because ground normal wasn't vert enough\n");
        }
        if (perpendicularJumpDirY < vertJumpAlignMinJumpDirY)
        {

            XCORE_PRINT("Physics", "VVV No adjust because jump wasn't vert enough\n");
        }
    }

    if (groundNormalY < vertJumpAlignMaxGroundNormalY)
    {
        if (perpendicularJumpDirY > vertJumpAlignMinJumpDirY)
        {
            mOnVert = true;
            if (kShowTrajectorySelect)
            {


                XCORE_PRINT("Physics", "VVV Vertical aligning (transitionScalar=%f)!\n", transitionScalar);
            }
            const rw::math::vpu::Vector3 newVel = alignedVel * vertJumpAlignFactor + jumpDirection * (1.0f - vertJumpAlignFactor);
            mLaunchInfo.startVel = Math::NormalizeSafe(newVel) * rw::math::vpu::Magnitude(mLaunchInfo.startVel);
        }
        else if (!mLaunchInfo.playerJumped && mProcessedPhysIn->mPhysicsState != PHYSICS_STATE_PHYSICS_AIR)
        {
            // A natural air off a vert: scale the velocity away from the ramp.
            const rw::math::vpu::Vector3 normal = mProcessedPhysIn->mGroundNormal;
            const rw::math::vpu::Vector3 awayVel = normal * rw::math::vpu::Dot(mLaunchInfo.startVel, normal);
            const rw::math::vpu::Vector3 alongVel = mLaunchInfo.startVel - awayVel;
            const float scalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->NaturalAirOffVertsScalar();
            mLaunchInfo.startVel = awayVel * scalar + alongVel;
            TheDebugOverlay::Get().DrawText2DPersistent(400, 640, xcore::tRGBA::kWhite, true, 100, "vertical jump scalar = %f", scalar);
        }
    }
}

/**
  \brief Launches the trajectory predictions: fans out the launch velocities, places the start of the trajectories
         below the centre of mass (between the ground and the centre of mass, by the ground slope and the vertical
         speed), records the board and centre of mass in the reckoning frame, and starts one fake body prediction per
         trajectory (or follows the AI's trajectory when it is usable).
*/
// 0x82DD6FD0
#line 406
void TrajectorySelector::Launch()
{

    mTargetingWallRide = false;

    InitTrajectoryInfo();


    mStartBoardPos = mLaunchInfo.boardPos;

    // How far from the centre of mass the trajectories start: towards the full displacement on flat ground and at
    // speed, towards the ground otherwise.
    const float groundFraction = TheGlobalAttributeCollection::Get().physics_reckoning_default->TrajectoryDispVsGroundNorm().Evaluate(rw::math::vpu::Abs(mProcessedPhysIn->mGroundNormal.GetY()));
    const float speedFraction = TheGlobalAttributeCollection::Get().physics_reckoning_default->TrajectoryDispVsSpeed().Evaluate(static_cast<float>(mProcessedPhysIn->mVelocity.GetY()) * 0.1f);



    const float useCOMFraction = rw::math::vpu::Max(speedFraction, groundFraction);
    const float heightAboveGround = rw::math::vpu::Dot(mLaunchInfo.comPos - mProcessedPhysIn->mGroundPosAllStates, mLaunchInfo.reckoningOrient.yAxis);


    const float comDist = TheGlobalAttributeCollection::Get().physics_reckoning_default->TrajectoryDisplacement();
    const float groundDist = rw::math::vpu::Min(heightAboveGround - TheGlobalAttributeCollection::Get().physics_reckoning_default->TrajectoryRadius(), comDist);

    if (kShowTrajectorySelect)
    {
        XCORE_PRINT("Physics", "useCOMFraction = %f ground(%f) speed(%f)\n", useCOMFraction, groundFraction, speedFraction);
        XCORE_PRINT("Physics", "LAUNCH comDist=%f groundDist=%f\n", comDist, groundDist);
    }




    const float dist = (1.0f - useCOMFraction) * groundDist + comDist * useCOMFraction;
    mStartTrajectoryPos = mLaunchInfo.comPos - mLaunchInfo.reckoningOrient.yAxis * dist;
    SK8_MOD_offboard(::Mods::OffBoard::MountTrajectoryStart(mProcessedPhysIn, mLaunchInfo, mStartTrajectoryPos, mStartBoardPos);)  // MOD(offboard) H38







    mBoardPosLocalSpace = rw::math::vpu::TransformPoint(mLaunchInfo.boardPos - mStartTrajectoryPos, mLaunchInfo.reckoningOrientInverse);


    const rw::math::vpu::Vector3 tempstart = mLaunchInfo.comPos - mStartTrajectoryPos;
    mCOMPosLocalSpace = rw::math::vpu::TransformPoint(tempstart, mLaunchInfo.reckoningOrientInverse);
    mInitialOffset = tempstart;


    if (mProcessedPhysIn->mIsAIPathFollowing && AIPathIsUseable())
    {
        LaunchAIPath();
    }
    else
    {
        for (int i = 0; i < mNumTrajectories; ++i)
        {






            XCORE_ASSERT(Sk8::TheSimulation::Get().GetPhysicsWorld().GetPredictor().SetupFakeBodyPrediction(mPhysicsPredictorQuery[i], mStartTrajectoryPos + (mTrajectoryData[i].mTrajectoryVelocity * mLaunchInfo.timeDelta), mTrajectoryData[i].mTrajectoryVelocity , TheGlobalAttributeCollection::Get(). physics_reckoning_default -> TrajectoryRadius (), TheGlobalAttributeCollection::Get(). physics_trajectory_default -> TrajectoryMaxTime (), kShowTrajectories, TheGlobalAttributeCollection::Get(). physics_trajectory_default -> TrajectoryMaxErrorStart (), TheGlobalAttributeCollection::Get(). physics_trajectory_default -> TrajectoryMaxErrorEnd () ));
        }
    }

    mJustStartedQuery = true;

    if (kbDebugDraw)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        // The centre of mass and the board where the trajectories start from, the start, and the trajectories'
        // radius.
        overlay.DrawSphere(rw::math::vpu::TransformPoint(mCOMPosLocalSpace, mLaunchInfo.reckoningOrient) + mStartTrajectoryPos, 0.04f, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 120);
        overlay.DrawSphere(rw::math::vpu::TransformPoint(mBoardPosLocalSpace, mLaunchInfo.reckoningOrient) + mStartTrajectoryPos, 0.04f, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 120);
        overlay.DrawSphere(mStartTrajectoryPos, 0.01f, xcore::tRGBA(1.0f, 0.4f, 0.0f, 1.0f), xcore::tRGBA::kTransparent, 120);
        overlay.DrawSphere(mStartTrajectoryPos, TheGlobalAttributeCollection::Get().physics_reckoning_default->TrajectoryRadius(), xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 120);
    }
}

/**
  \brief Collects a finished query: scores the trajectories, picks the winner and, when it flies long enough, makes
         it the selection (launching the second pass when needed); a too short winner only suggests its landing
         normal.
  \return Whether a selection is ready.
*/
// 0x82DEF200
#line 496
bool TrajectorySelector::Update()
{


    mHasJustChanged = false;



    if (mJustStartedQuery && mPhysicsPredictorQuery[0].IsReady())
    {
        if (mPass == 2)
        {
            mHasJustChanged = true;
        }

        if (kShowRawTrajectory && mPass == 0)
        {
            DebugDrawTrajectory(mPhysicsPredictorQuery[0].GetResult());
        }



        mJustStartedQuery = false;



        ++mPass; mBestTrajectory = 0; mWinningResults = NULL; float bestScore = -100000000.0f; CalculateTrajectoryScores();
        AddWallRideScores();

        for (int i = 0; i < mNumTrajectories; ++i)
        {
            if (mScores[i] > bestScore)
            {
                bestScore = mScores[i];
                mBestTrajectory = i;
            }
        }


        XCORE_ASSERT(mBestTrajectory >= 0);

        mWinningResults = &mPhysicsPredictorQuery[mBestTrajectory].GetResult();
        mWinningData = mTrajectoryData[mBestTrajectory];

        mTargetingWallRide = mIsWallRide[mBestTrajectory];


        if (kShowTrajectorySelect)
        {

            XCORE_PRINT("Physics", "TimeToCollision(%f) index(%d)\n", mWinningResults->TimeToCollision(), mWinningResults->CollisionIndex());
        }

        const float minTime = TheGlobalAttributeCollection::Get().physics_trajectory_default->MinTimeForTrajectoryToBeValid();

        if (mWinningResults->TimeToCollision() < minTime)
        {
            // Too short to land on: stay in the air, but suggest the landing normal.
            mSuggestedLandingNormal = mWinningResults->mCollisionInfo.mCollisionNormal;


            mSuggestedLandingNormalIsValid = true;
            mReady = false;

            if (kShowTrajectorySelect)
            {
                XCORE_PRINT("Physics", "Predicted trajectory is too short(%f) - stay in PhysAir\n", mWinningResults->TimeToCollision());
                XCORE_PRINT("Physics", "LandingNorm = (%f, %f, %f)\n", static_cast<float>(mSuggestedLandingNormal.GetX()), static_cast<float>(mSuggestedLandingNormal.GetY()), static_cast<float>(mSuggestedLandingNormal.GetZ()));
            }
        }
        else
        {





            CalculateCOMTrajectory();

            const bool secondPassRequired = IsSecondPassRequired();

            if (kShowTrajectorySelect)
            {
                XCORE_PRINT("Physics", "--Trajectory %d selected\n", mBestTrajectory);
                const rw::math::vpu::Vector3 pos = GetWinningTrajectory().GetCollisionPosition();
                TheDebugOverlay::Get().DrawSphere(pos, 0.26f, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 180);

                for (int i = 0; i < mNumTrajectories; ++i)
                {



                    TheDebugOverlay::Get().DrawLine3D(mTrajectoryData[i].mTrajectoryLandingPos, mTrajectoryData[i].mTrajectoryLandingPos + mTrajectoryData[i].mTrajectoryLandingNormal, 1, xcore::tRGBA(0.0f, 1.0f, 1.0f, 1.0f), 180);
                }

                DebugDrawTrajectory(GetWinningTrajectory());
            }





            mReady = true;

            if (secondPassRequired)
            {
                LaunchSecondPass();
            }
            return mReady;
        }









        mHasJustChanged = false;
    }
    return mReady;
}

/**
  \brief Adds the wall ride bonus to the scores: a trajectory long enough (MinTrajectorySize frames) that collides
         above the highest wall ride collision gets a wall ride score of 2000 (unless it has one already).
*/
// 0x82DD7850
#line 613
void TrajectorySelector::AddWallRideScores()
{


    const int minTrajectorySize = TheGlobalAttributeCollection::Get().physics_reckoning_default->MinTrajectorySize();
    const rw::math::vpu::VecFloat highestWallRideCollPos(mHighestWallRideCollPos);



    for (int i = 0; i < mNumTrajectories; ++i)
    {
        PredictionResults &predRes = mPhysicsPredictorQuery[i].GetResult();
        if (predRes.CollisionIndex() >= minTrajectorySize && predRes.CollisionFound())
        {

            const rw::math::vpu::VecFloat collisionHeight = predRes.GetCollisionPosition().GetY();

            if (mWallRideScore[i] == 0.0f && collisionHeight > highestWallRideCollPos)
            {
                mWallRideScore[i] = 2000.0f;
            }


            mScores[i] += mWallRideScore[i];
        }
    }
}

/**
  \brief Whether the first pass's winner needs a second, narrower pass: not for AI trajectories, a targeted grind,
         a single trajectory, or a landing normal within MinNormalDeltaForSecondPass of the ground normal. Also sets
         whether a grind is targeted (the central trajectory got the grind bonus).
  \return True when a second pass is needed.
*/
// 0x82DD7A68
#line 643
bool TrajectorySelector::IsSecondPassRequired()
{
    if (mIsAITrajectoryFollowing)
    {
        return false;
    }

    const float minNormalDelta = TheGlobalAttributeCollection::Get().physics_trajectory_default->MinNormalDeltaForSecondPass();
    const float normalDelta = Math::AngleBetweenVectors(GetLandingNormal(), mProcessedPhysIn->mGroundNormal);
    mTargetingGrind = mGrindBonusAwarded && mBestTrajectory == 0;
    const bool grindTargeted = mBestTrajectory == 0 && mGrindBonusAwarded;
    const bool smallNormalChange = normalDelta < minNormalDelta;
    const bool tooFewTrajectories = mNumTrajectories < 2;
    const bool notFirstPass = mPass != 1;
    // The binary evaluates all four flags and ORs them bitwise (no short circuit).
    return !(notFirstPass | tooFewTrajectories | smallNormalChange | grindTargeted);
}

/**
  \brief Builds the winning centre of mass trajectory: the winning prediction moved to start at the centre of mass
         and bent to land offset from the landing point along the landing normal, by the launch height of the centre
         of mass above the trajectory start scaled by LandingComScalarVsSlope.
*/
// 0x82DE6B48
#line 668
void TrajectorySelector::CalculateCOMTrajectory()
{
    const float landingScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->LandingComScalarVsSlope().Evaluate(mWinningData.mTrajectoryLandingNormal.GetY());





    mWinningTrajectoryCOM = mWinningResults->mTrajectory;
    const rw::math::vpu::Vector3 startOffset = mLaunchInfo.comPos - mWinningTrajectoryCOM.Get_p0();

    const float endOffsetMag = rw::math::vpu::Abs(rw::math::vpu::Dot(mProcessedPhysIn->mUpVector, mStartTrajectoryPos - mLaunchInfo.comPos)) * landingScalar;
    const rw::math::vpu::Vector3 endOffset = mWinningData.mTrajectoryLandingNormal * endOffsetMag;
    mWinningTrajectoryCOM.AdjustTrajectory(startOffset, mWinningResults->CollisionIndex(), endOffset, TheGlobalAttributeCollection::Get().physics_trajectory_default->MaxTrajectoryAdjust());

    if (kShowWallInfo)
    {




        TheDebugOverlay::Get().DrawText2DPersistent(400, 440, xcore::tRGBA::kWhite, true, 100, "endOffsetMag = (%f) landingScalar = (%f)", endOffsetMag, landingScalar);
    }

    if (kShowTrajectories)
    {
        DebugDrawTrajectory(mWinningTrajectoryCOM, mWinningResults->CollisionIndex());
        TheDebugOverlay::Get().DrawSphere(mWinningTrajectoryCOM.Get_p0(), 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kRed, 60);
    }
}

/**
  \brief The prediction of the winning trajectory.
  \return The winning prediction results.
*/
// 0x82DCFA68
#line 700
PredictionResults &TrajectorySelector::GetTrajectoryResults() const
{
    XCORE_ASSERT(mBestTrajectory >= 0.0f);
    return *mWinningResults;
}

/**
  \brief The prediction of the winning trajectory.
  \return The winning prediction results.
*/
// 0x82DCFAF0
#line 706
PredictionResults &TrajectorySelector::GetWinningTrajectory() const
{
    XCORE_ASSERT(mBestTrajectory >= 0.0f);
    return *mWinningResults;
}

/**
  \brief Walks a trajectory a physics frame at a time while it gets closer to a position.
  \param traj    The trajectory.
  \param pos     The position.
  \param offset  Receives the position less the closest trajectory point.
  \return        The frame of the closest point (0 when the search gives up after 100 frames).
*/
// 0x82DD21F8
#line 713
static int _CalcClosestPointOnTrajectory(tTrajectory &traj, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 &offset)
{
    rw::math::vpu::Vector3 closestOffset(0.0f, 0.0f, 0.0f);
    float closestDistanceSquared = 100000000.0f;
    int frame = 0;
    for (;;)
    {
        const rw::math::vpu::Vector3 toPos = pos - traj.GetPositionAtT(rw::math::vpu::VecFloat(static_cast<float>(frame) * kUpdateTime));
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(toPos);
        if (distanceSquared > closestDistanceSquared)
        {
            break;
        }
        ++frame;
        closestOffset = toPos;
        closestDistanceSquared = distanceSquared;
        if (frame >= 100)
        {



            XCORE_ASSERT_MSG(false, "The maximum number of iterations of the search through the trajectory has occurred!");
            return 0;
        }
    }
    offset = closestOffset;
    return frame - 1;
}

/**
  \brief The frame of the winning centre of mass trajectory closest to a position.
  \param comPos                The position.
  \param reckoningOrientation  Unused.
  \param offset                Receives the position less the closest trajectory point.
  \return                      The frame.
*/
// 0x82DD2388
#line 743
int TrajectorySelector::GetClosestTrajectoryIndexToCOM(const rw::math::vpu::Vector3 &comPos, const rw::math::vpu::Matrix44Affine &reckoningOrientation, rw::math::vpu::Vector3 &offset)
{
    return _CalcClosestPointOnTrajectory(mWinningTrajectoryCOM, comPos, offset);
}

/**
  \brief The landing normal of the winning trajectory.
  \return The normal.
*/
// 0x82DD23D0
#line 754
rw::math::vpu::Vector3 TrajectorySelector::GetLandingNormal()
{
    XCORE_ASSERT(mBestTrajectory >= 0);
    return mWinningData.mTrajectoryLandingNormal;
}

/**
  \brief The landing position of the winning trajectory.
  \return The position.
*/
// 0x82DD2458
#line 761
rw::math::vpu::Vector3 TrajectorySelector::GetLandingPos()
{
    XCORE_ASSERT(mBestTrajectory >= 0);
    return mWinningData.mTrajectoryLandingPos;
}

/**
  \brief The landing velocity of the winning trajectory.
  \return The velocity.
*/
// 0x82DD24E0
#line 769
rw::math::vpu::Vector3 TrajectorySelector::GetLandingVel()
{
    XCORE_ASSERT(mBestTrajectory >= 0);
    return mWinningData.mTrajectoryLandingVel;
}

/**
  \brief The ground normal where a prediction lands, sampled from the physics island around the contact point
         (GroundSampleRadius) along the landing velocity.
  \param res  The prediction.
  \return     The landing normal, or straight up when the prediction found no collision.
*/
// 0x82DD7C18
#line 779
rw::math::vpu::Vector3 TrajectorySelector::CalculateLandingNormal(const PredictionResults &res)
{
    const float radius = TheGlobalAttributeCollection::Get().physics_trajectory_default->GroundSampleRadius();

    if (!res.CollisionFound())
    {
        return rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    }

    const rw::math::vpu::Vector3 pos = res.GetContactPosition();

    if (kShowNormalCalculation)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawSphere(pos, radius, xcore::tRGBA(0.65f, 0.0f, 0.1f, 1.0f), xcore::tRGBA(0.25f, 1.0f, 1.0f, 0.2f), 120);
    }

    const rw::math::vpu::Vector3 landingVel = res.mTrajectory.GetVelocityNFramesFromStart(res.CollisionIndex());

    return mOwner->GetPhysicsIsland().GetGroundNormal(pos, landingVel, radius);
}

/**
  \brief The velocity of a prediction at its collision.
  \param res  The prediction; it must have found a collision.
  \return     The velocity.
*/
// 0x82DD2568
#line 801
rw::math::vpu::Vector3 TrajectorySelector::CalculateLandingVel(const PredictionResults &res)
{
    XCORE_ASSERT(res.CollisionFound());
    return res.mTrajectory.GetVelocityNFramesFromStart(res.CollisionIndex());
}

/**
  \brief A point of the winning trajectory.
  \param index  The physics frame (at least 1).
  \return       The position.
*/
// 0x82DD2668
#line 812
rw::math::vpu::Vector3 TrajectorySelector::GetTrajPos(int index) const
{
    if (index < 1)
    {
        index = 1;
    }
    return GetWinningTrajectory().mTrajectory.GetPositionNFramesFromStart(index);
}

/**
  \brief Where the board should be at a frame of the winning centre of mass trajectory.
  \param index                 The physics frame (at least 1).
  \param boardWorld            Unused.
  \param comToDeckWorld        The offset from the board to the centre of mass.
  \param comWorld              Unused.
  \param reckoningOrientation  Unused.
  \return                      The board position.
*/
// 0x82DD7F38
#line 829
rw::math::vpu::Vector3 TrajectorySelector::GetBoardPos(int index, rw::math::vpu::Vector3 boardWorld, rw::math::vpu::Vector3 comToDeckWorld, rw::math::vpu::Vector3 comWorld, rw::math::vpu::Matrix44Affine reckoningOrientation)
{
    if (index < 1)
    {
        index = 1;
    }

    const rw::math::vpu::Vector3 whereComShouldBe = mWinningTrajectoryCOM.GetPositionNFramesFromStart(index);
    const rw::math::vpu::Vector3 boardPos = whereComShouldBe - comToDeckWorld;

    if (kbDebugDraw)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawSphere(whereComShouldBe, 0.04f, xcore::tRGBA::kTransparent, xcore::tRGBA::kWhite, 60);
        overlay.DrawSphere(boardPos, 0.01f, xcore::tRGBA(0.5f, 0.0f, 1.0f, 1.0f), xcore::tRGBA::kTransparent, 60);
    }
    return boardPos;
}

/**
  \brief The centre of mass position the trajectories were launched from, in a skater orientation.
  \param reckoningOrientation  The orientation.
  \return                      The position.
*/
// 0x82DD2790
#line 857
rw::math::vpu::Vector3 TrajectorySelector::GetLocalPosOfCOM(rw::math::vpu::Matrix44Affine reckoningOrientation) const
{
    return rw::math::vpu::TransformPoint(mCOMPosLocalSpace, reckoningOrientation);
}

/**
  \brief Scores every finished trajectory long enough to count (MinTrajectorySize frames, with a collision): landing
         angle and force against the landing normal, a bonus for the central trajectory, grind, wall ride, surface,
         transition (on verts) and landing time scores. Fills each trajectory's landing position, normal and velocity.
*/
// 0x82DEE108
#line 865
void TrajectorySelector::CalculateTrajectoryScores()
{

    Sk8::GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
    const Attrib::Gen::physics_trajectory *trajectoryAttributes = attributes.physics_trajectory_default;
    const float scoreMiddleBonus = trajectoryAttributes->ScoreMiddleBonus();
    const float scoreLandingDirection = trajectoryAttributes->ScoreLandingDirection();
    const float scoreLandingForce = trajectoryAttributes->ScoreLandingForce();
    const float minTimeAfterApexForTransition = trajectoryAttributes->MinTimeAfterApexForTransition();
    const float scoreTransition = trajectoryAttributes->ScoreTransition();
    const Sk8::PointNegGraphData8 &k_LandingTimeBonus = trajectoryAttributes->LandingTimeBonus();
    const int k_MinTrajectorySize = attributes.physics_reckoning_default->MinTrajectorySize();
    const rw::math::vpu::Vector3 upNormal(0.0f, 1.0f, 0.0f);

    for (int i = 0; i < mNumTrajectories; ++i)
    {




        mWallRideScore[i] = 0.0f;
        mScores[i] = 0.0f;
        mIsWallRide[i] = false;
        PredictionResults &predRes = mPhysicsPredictorQuery[i].GetResult();

        if (predRes.CollisionIndex() >= k_MinTrajectorySize && predRes.CollisionFound())
        {
            // The central trajectory of the first pass (the launch velocity itself) gets a bonus, and is the only
            // one tested for grinds.
            const bool isCentralTrajectory = i == 0 && mPass == 1;
            float middleBonus = (isCentralTrajectory && !mOnVert) ? scoreMiddleBonus : 0.0f;
            if (kSelectCentralTrajectory && i == 0)
            {
                middleBonus = 1000000.0f;
            }

            mTrajectoryData[i].mTrajectoryLandingPos = predRes.GetCollisionPosition();
            const rw::math::vpu::Vector3 landingNormal = CalculateLandingNormal(predRes);
            predRes.SetCollisionNormal(landingNormal);
            mTrajectoryData[i].mTrajectoryLandingNormal = landingNormal;
            mTrajectoryData[i].mTrajectoryLandingVel = CalculateLandingVel(predRes);
            const rw::math::vpu::Vector3 velDirection = Math::NormalizeSafe(mTrajectoryData[i].mTrajectoryLandingVel);

            // Landing straight into the ground (along the normal) and at an angle to it both cost, scaled by
            // LandingForceScalarVsDPVelNorm of the speed into the ground.
            const rw::math::vpu::VecFloat speedIntoGround = rw::math::vpu::Dot(mTrajectoryData[i].mTrajectoryLandingNormal, mTrajectoryData[i].mTrajectoryLandingVel);
            const rw::math::vpu::VecFloat landingAngleSine = rw::math::vpu::Magnitude(rw::math::vpu::Cross(mTrajectoryData[i].mTrajectoryLandingNormal, velDirection));
            const float forceScalar = trajectoryAttributes->LandingForceScalarVsDPVelNorm().Evaluate(rw::math::vpu::Abs(speedIntoGround));
            const float landingForceScore = static_cast<float>(speedIntoGround) * scoreLandingForce * forceScalar;
            const float landingAngleScore = static_cast<float>(landingAngleSine) * scoreLandingDirection * forceScalar;

            float grindScore = 0.0f;
            if (isCentralTrajectory)
            {
                // An AI following its own path only looks for grinds its trajectory enters.
                if (!mProcessedPhysIn->mIsAIPathFollowing || !mProcessedPhysIn->mAIPhysicsInput.mValidTrajectory || mProcessedPhysIn->mAIPhysicsInput.mTrajectoryEntersGrind)
                {
                    grindScore = CalculateGrindScore(predRes, mTrajectoryData[i].mTrajectoryLandingVel);
                }
            }

            if (mProcessedPhysIn->mLowEnergyJumpAvoidGrinds || grindScore == 0.0f)
            {
                grindScore = CalculateGrindPenalty(predRes);
            }

            if (grindScore <= 0.0f)
            {
                const bool nearGrind = grindScore < 0.0f;
                const float wallRideScore = CalculateWallRideScore(predRes, i, nearGrind);
                mWallRideScore[i] = wallRideScore;
                if (wallRideScore > 0.0f)
                {
                    mIsWallRide[i] = true;
                }
                else if (wallRideScore < 0.0f)
                {
                    predRes.SetCollisionNormal(upNormal);
                }
            }

            const float surfaceScore = CalculateSurfaceScore(predRes);
            mTrajectoryData[i].mTrajectoryLandingNormal = predRes.GetCollisionNormal();

            // On a vert the transition input picks landing back into the ramp or out of it.
            float transitionScore = 0.0f;
            if (mOnVert)
            {
                const float direction = (mProcessedPhysIn->mTransitionInput < 0.5f) ? -1.0f : 1.0f;
                if (grindScore > 0.0f && direction < 0.0f)
                {
                    mGrindBonusAwarded = false;
                    grindScore = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindPenaltyVsDistToGrind().Evaluate(0.0f);
                }

                const rw::math::vpu::VecFloat normScale(1.0f - static_cast<float>(rw::math::vpu::Abs(mProcessedPhysIn->mGroundNormal.GetY())));
                rw::math::vpu::Vector3 groundDir = mProcessedPhysIn->mGroundVelDamped;
                groundDir.SetY(0.0f);
                groundDir = Math::NormalizeSafe(groundDir);
                const float timeAfterApex = rw::math::vpu::Abs(rw::math::vpu::VecFloat(predRes.TimeToCollision() - static_cast<float>(predRes.mTrajectory.GetTimeToApex())));
                const float apexPenalty = (timeAfterApex < minTimeAfterApexForTransition) ? -500.0f : 0.0f;
                const rw::math::vpu::VecFloat dot = rw::math::vpu::Dot(mTrajectoryData[i].mTrajectoryLandingNormal, groundDir);
                transitionScore = rw::math::vpu::VecFloat(static_cast<float>(dot * (static_cast<float>(normScale) * direction * scoreTransition)) + apexPenalty);

                if (kShowTrajectorySelect)
                {
                    const rw::math::vpu::Vector3 normal = mTrajectoryData[i].mTrajectoryLandingNormal;























































                    XCORE_PRINT("Physics", "TRANSITION(%d):(input %f,norm %f) bonus=%f\n  --- normal(%f, %f, %f) dir(%f, %f, %f) dot(%f)", i, direction, static_cast<float>(normScale), transitionScore, static_cast<float>(normal.GetX()), static_cast<float>(normal.GetY()), static_cast<float>(normal.GetZ()), static_cast<float>(groundDir.GetX()), static_cast<float>(groundDir.GetY()), static_cast<float>(groundDir.GetZ()), static_cast<float>(dot));
                }
            }

            const float timeBonus = k_LandingTimeBonus.Evaluate(predRes.TimeToCollision());

            const float score = landingAngleScore + 1.0f + landingForceScore + middleBonus + grindScore + transitionScore + timeBonus + surfaceScore;

            if (kShowTrajectorySelect)
            {







                XCORE_PRINT("Physics", "\n  [%d] %f, landAng %f, landFrce %f, grind %f trans %f perf %f wall %f time %f surface %f\n", i, score, landingAngleScore, landingForceScore, grindScore, transitionScore, forceScalar, mWallRideScore[i], timeBonus, surfaceScore);
                XCORE_PRINT("Physics", "  landingspeed=%f\n", static_cast<float>(rw::math::vpu::Magnitude(mTrajectoryData[i].mTrajectoryLandingVel)));
            }

            mScores[i] = score;
        }
    }
}

/**
  \brief The landing surface score: unrideable and do-not-align surfaces (and stairs) score their attribute; on the
         first two the landing normal becomes the skater's up vector (the surface's own normal is not followed).
  \param predRes  The prediction.
  \return         The score (0 for other surfaces).
*/
// 0x82DD8140
#line 1053
float TrajectorySelector::CalculateSurfaceScore(PredictionResults &predRes)
{


    switch (pegasus::cSurfaceID::GetPhysicsSurface(static_cast<unsigned short>(predRes.GetCollisionSurfaceID())))
    {

    case pegasus::ePhysicsSurfaceType_DoNotAlign:
        {
            const float score = TheGlobalAttributeCollection::Get().physics_trajectory_default->ScoreSurface_DontAlign();
            predRes.SetCollisionNormal(mProcessedPhysIn->mUpVector);
            return score;
        }

    case pegasus::ePhysicsSurfaceType_Stair:
        return TheGlobalAttributeCollection::Get().physics_trajectory_default->ScoreSurface_DontAlign();

    case pegasus::ePhysicsSurfaceType_Unrideable:
        {
            const float score = TheGlobalAttributeCollection::Get().physics_trajectory_default->ScoreSurface_Unrideable();
            predRes.SetCollisionNormal(mProcessedPhysIn->mUpVector);
            return score;
        }

    default:
        return 0.0f;
    }
}

/**
  \brief The wall ride score of a trajectory that lands on a wall: a line cast straight down beside the wall finds
         the floor; landing high enough above it (and not too steeply from the jump) scores by the height and lifts
         the landing by WallRideBoost, anything else costs 1000.
  \param predRes    The prediction.
  \param index      The trajectory (debug text rows).
  \param nearGrind  Whether a grind is near the landing (wall rides then cost).
  \return           The score (0 when the landing is not on a wall or nothing is under it).
*/
// 0x82DE6F18
#line 1089
float TrajectorySelector::CalculateWallRideScore(PredictionResults &predRes, int index, bool nearGrind)
{




    float score = 0.0f;
    const float wallRidePenalty = -1000.0f;
    const float lineDepth = 10.0f;



    const float wallY = rw::math::vpu::Abs(predRes.GetCollisionNormal().GetY());
    const float wallRideMaxWallY = TheGlobalAttributeCollection::Get().physics_feet_default->WallRideMaxWallY();
    const float wallRideMaxDotFloorWall = TheGlobalAttributeCollection::Get().physics_feet_default->WallRideMaxDotFloorWall();
    const bool isWall = wallY < wallRideMaxWallY;
    if (isWall)
    {
        // Look for the floor below a point just off the wall.




        const rw::math::vpu::Vector3 startPos = predRes.GetContactPosition() + predRes.GetCollisionNormal() * TheGlobalAttributeCollection::Get().physics_trajectory_default->WallRideTestDist();




        const rw::math::vpu::Vector3 endPos = startPos + rw::math::vpu::Vector3(0.0f, -lineDepth, 0.0f);



        PhysicsUtility::CollTestResult collTestResult;
        PhysicsUtility::LineWorldCollisionTest(startPos, endPos, mOwner->GetPhysicsIsland(), &collTestResult);

        if (collTestResult.mHit)
        {



            const float scoreWallrideHeight = TheGlobalAttributeCollection::Get().physics_trajectory_default->ScoreWallrideHeight();
            const float dy = rw::math::vpu::Abs(collTestResult.mPosition.GetY() - startPos.GetY());
            const bool isWallOverFloor = rw::math::vpu::Dot(collTestResult.mNormal, predRes.GetCollisionNormal()) < wallRideMaxDotFloorWall;
            int reason = 0;

            if (isWallOverFloor)
            {


                if (nearGrind)
                {


                    score = dy * scoreWallrideHeight + wallRidePenalty;
                    reason = 3;
                }
                else
                {
                    // How steeply the jump comes in: the drop from the start to the landing over the distance.
                    rw::math::vpu::Vector3 posDelta = predRes.mTrajectory.Get_p0() - predRes.GetCollisionPosition();
                    const rw::math::vpu::VecFloat height = posDelta.GetY();
                    posDelta.SetY(0.0f);
                    const rw::math::vpu::VecFloat horizontalDist = rw::math::vpu::Magnitude(posDelta);
                    rw::math::vpu::VecFloat slope = height;
                    if (horizontalDist > rw::math::vpu::VecFloat(0.01f))
                    {
                        slope = height / horizontalDist;
                    }

                    if (static_cast<float>(slope) > TheGlobalAttributeCollection::Get().physics_trajectory_default->WallRideAngleToAllowLanding())
                    {
                        score = dy * scoreWallrideHeight + wallRidePenalty;
                        reason = 1;
                    }
                    else if (dy < TheGlobalAttributeCollection::Get().physics_trajectory_default->WallRideMinHeightFromGround())
                    {
                        // Binary quirk, kept: this penalty does not scale the height by ScoreWallrideHeight.
                        score = dy + wallRidePenalty;
                        reason = 2;
                    }
                    else
                    {
                        const float boost = TheGlobalAttributeCollection::Get().physics_trajectory_default->WallRideBoost().Evaluate(dy);
                        const rw::math::vpu::Vector3 adjust(0.0f, boost, 0.0f);






                        score = dy * scoreWallrideHeight;
                        // The highest wall ride landing so far (the landing position is evaluated again for the value).
                        mHighestWallRideCollPos = (predRes.GetCollisionPosition().GetY() > mHighestWallRideCollPos) ? static_cast<float>(predRes.GetCollisionPosition().GetY()) : mHighestWallRideCollPos;
                        AdjustTrajectory(predRes, predRes.CollisionIndex(), adjust);
                    }
                }
            }

            if (kShowWallInfo)
            {
                TheDebugOverlay::Get().DrawLine3D(startPos, collTestResult.mPosition, 3, xcore::tRGBA::kRed, 100);
                TheDebugOverlay::Get().DrawText2D(401, 301 + 12 * index, xcore::tRGBA::kBlack, true, "(%d) IsWall(%d) Dist = %f Score = %f (%d)", index, isWallOverFloor, dy, score, reason);
                TheDebugOverlay::Get().DrawText2D(400, 12 * (index + 25), xcore::tRGBA::kWhite, true, "(%d) IsWall(%d) Dist = %f Score = %f (%d)", index, isWallOverFloor, dy, score, reason);
            }
        }
        else if (kShowWallInfo)
        {
            TheDebugOverlay::Get().DrawLine3D(startPos, endPos, 3, xcore::tRGBA::kGreen, 100);
            TheDebugOverlay::Get().DrawText2D(401, 301 + 12 * index, xcore::tRGBA::kWhite, true, "(%d) Line didn't intersect", index);
        }
    }

    if (kShowWallInfo && !isWall)
    {
        TheDebugOverlay::Get().DrawText2D(401, 301 + 12 * index, xcore::tRGBA::kWhite, true, "(%d) Wall is not vertical enough %f g.t. %f", index, wallY, wallRideMaxWallY);
    }

    return score;
}

/**
  \brief The grind score of a trajectory: looks for grinds within GrindDetectionRadius of the landing point and, when
         the trajectory can be adjusted onto one, awards ScoreGrind.
  \param predRes     The prediction.
  \param landingVel  Its landing velocity.
  \return            ScoreGrind, or 0 when no grind is reachable.
*/
// 0x82DECC28
#line 1218
float TrajectorySelector::CalculateGrindScore(PredictionResults &predRes, const rw::math::vpu::Vector3 &landingVel)
{
    XCORE_ASSERT(predRes.CollisionFound());
    const rw::math::vpu::Vector3 pos = predRes.GetCollisionPosition();




    rw::math::vpu::Vector3 min = pos;
    rw::math::vpu::Vector3 max = pos;
    const float radius = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindDetectionRadius();
    mGrindTestResultsValid = false;
    const rw::math::vpu::Vector3 extent(radius, radius, radius);
    min = min - extent;
    max = max + extent;
    GrindData::TrajectoryBoxTest(min, max, &mGrindTestResults, mProcessedPhysIn->mDeckTransform.wAxis);

    if (mGrindTestResults.mNumResults <= 0)
    {
        return 0.0f;
    }
    mGrindTestResultsValid = true;
    if (AnalyzeAndAdjustTrajectory(predRes, mGrindTestResults, landingVel))
    {
        mGrindBonusAwarded = true;
        return TheGlobalAttributeCollection::Get().physics_trajectory_default->ScoreGrind();
    }
    return 0.0f;
}

/**
  \brief The penalty for landing near a grind that is not targeted: GrindPenaltyVsDistToGrind of the distance from
         the contact point to the closest grind found by the grind test (1000 when there is none).
  \param predRes  The prediction.
  \return         The penalty (0 or less).
*/
// 0x82DD8278
#line 1249
float TrajectorySelector::CalculateGrindPenalty(PredictionResults &predRes)
{

    rw::math::vpu::VecFloat minDistSquared(1000000.0f);


    float minDist = 1000.0f;
    if (mGrindTestResultsValid)
    {

        for (int i = 0; i < mGrindTestResults.mNumResults; ++i)
        {


            const rw::math::vpu::Vector3 grindStart = mGrindTestResults.mPrimitives[i].mStartPoint;
            const rw::math::vpu::Vector3 grindEnd = mGrindTestResults.mPrimitives[i].mEndPoint;
            const rw::math::vpu::Vector3 grindDir = Math::NormalizeSafe(grindEnd - grindStart);
            const rw::math::vpu::Vector3 pos = predRes.GetContactPosition();

            // The closest of the distance to the grind's line and to either end.
            const rw::math::vpu::Vector3 toStart = pos - grindStart;
            const rw::math::vpu::Vector3 toEnd = pos - grindEnd;
            const rw::math::vpu::Vector3 toLine = toStart - grindDir * rw::math::vpu::Dot(grindDir, toStart);
            minDistSquared = rw::math::vpu::Min(rw::math::vpu::Min(rw::math::vpu::Min(rw::math::vpu::MagnitudeSquared(toLine), rw::math::vpu::MagnitudeSquared(toStart)), rw::math::vpu::MagnitudeSquared(toEnd)), minDistSquared);
        }

        minDist = rw::math::vpu::Sqrt(minDistSquared);
    }

    const float retVal = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindPenaltyVsDistToGrind().Evaluate(minDist);







    XCORE_ASSERT(retVal <= 0.0f);

    return retVal;
}

#line 1293
static cVarBoolRef kRenderGrindLandings("Physics_Grinds", "kRenderGrindLandings", "Show Grind Landings", false, NULL);
static cVarBoolRef kRenderGrindLandingUp("Physics_Grinds", "kRenderGrindLandingUp", "Show Grind Landing Up", false, NULL);

/**
  \brief Picks the grind of a grind query the trajectory can be adjusted onto best: among grinds within
         GrindLockToCentreDist the one best aligned with the trajectory, otherwise the closest.
  \param predRes     The prediction.
  \param landingVel  Its landing velocity.
  \param res         The grind query result.
  \param outResults  Receives the chosen grind's results.
  \return            Whether a grind was chosen.
*/
// 0x82DE77D8
#line 1296
bool TrajectorySelector::FindBestGrind(PredictionResults &predRes, const rw::math::vpu::Vector3 &landingVel, const GrindDataQueryResult &res, TrajectorySelector::GrindTrajectoryResults *outResults)
{
    const float grindLockToCentreDist = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockToCentreDist();

    bool found = false;
    float bestDist = 1000.0f;
    float bestAlignment = -1.0f;


    for (int i = 0; i < res.mNumResults; ++i)
    {
        GrindTrajectoryResults results;



        if (ConsiderGrindPrimitive(predRes, res.mPrimitives[i], &results))
        {
            bool better = false;








            const float alignment = rw::math::vpu::Abs(rw::math::vpu::Dot(results.mTrajDirInPlaneOfGrind, results.mGrindDir));
            if (results.mDistToGrind < grindLockToCentreDist && alignment > bestAlignment)
            {
                // Close enough to lock on: the best aligned grind wins (and beats any farther one).
                bestDist = -1.0f;
                bestAlignment = alignment;
                better = true;
            }
            else if (results.mDistToGrind < bestDist)
            {
                bestDist = results.mDistToGrind;
                better = true;
            }

            if (better)
            {
                results.mGrindIndex = i;
                *outResults = results;
                found = true;
            }
        }
    }
    return found;
}

/**
  \brief Tests a trajectory against one grind: where it crosses the plane through the grind (raised by the trajectory
         radius and GrindOffset, facing up from the grind), and whether that point lies beside the grind (its ends
         extended by a tenth of its length).
  \param predRes     The prediction.
  \param primitive   The grind.
  \param outResults  Receives the crossing point, closest grind point, directions and distance.
  \return            Whether the trajectory crosses the plane beside the grind.
*/
// 0x82DD8548
#line 1359
bool TrajectorySelector::ConsiderGrindPrimitive(PredictionResults &predRes, const GrindPrimitive &primitive, TrajectorySelector::GrindTrajectoryResults *outResults)
{















    const bool showGrindAdjust = TheGlobalAttributeCollection::Get().physics_trajectory_default->ShowGrindAdjust();



    const rw::math::vpu::Vector3 grindStart = primitive.mStartPoint;
    const rw::math::vpu::Vector3 grindEnd = primitive.mEndPoint;
    const rw::math::vpu::Vector3 grindVec = grindEnd - grindStart;
    // The plane's normal: up, square to the grind.
    const rw::math::vpu::Vector3 ZAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(grindVec, rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), grindVec)));
    const rw::math::vpu::Vector3 pos = predRes.GetContactPosition();

    const float grindOffset = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindOffset();



    const float radius = predRes.mRadius;

    rw::math::vpu::VecFloat timeToCrossPlane(0.0f);
    const rw::math::vpu::Vector3 planeOffset = ZAxis * radius + ZAxis * grindOffset;
    if (!predRes.mTrajectory.CalcGreatestTimeToIntersectPlane(grindStart + planeOffset, ZAxis, timeToCrossPlane))
    {
        return false;
    }










    const rw::math::vpu::Vector3 collisionPoint = predRes.mTrajectory.GetPositionAtT(timeToCrossPlane) - planeOffset;

    const int grindplanepenetrationindex = static_cast<int>(static_cast<float>(timeToCrossPlane) * (1.0f / kUpdateTime));
    const rw::math::vpu::Vector3 trajDirInPlaneOfGrind = predRes.mTrajectory.Get_v0() - ZAxis * rw::math::vpu::Dot(ZAxis, predRes.mTrajectory.Get_v0());
    const rw::math::vpu::Vector3 extension = grindVec * rw::math::vpu::VecFloat(0.1f);
    const rw::math::vpu::Vector3 extendedStart = grindStart - extension;
    const rw::math::vpu::Vector3 extendedEnd = grindEnd + extension;
    const rw::math::vpu::Vector3 grindDir = Math::NormalizeSafe(grindVec);

    const rw::math::vpu::Vector3 toCollision = collisionPoint - grindStart;

    const rw::math::vpu::Vector3 closestPoint = grindStart + grindDir * rw::math::vpu::Dot(grindDir, toCollision);
    const float distToGrind = rw::math::vpu::Magnitude(rw::math::vpu::Cross(toCollision, grindDir));
    if (rw::math::vpu::Dot(closestPoint - extendedStart, closestPoint - extendedEnd) < 0.0f)
    {

        outResults->mIsValid = true;

        outResults->mGrindPlanePenetrationTime = timeToCrossPlane;
        outResults->mClosestPointOnPrimitive = closestPoint;
        outResults->mGrindPlanePenetrationIndex = grindplanepenetrationindex;
        outResults->mCollisionPoint = collisionPoint;
        outResults->mTrajDirInPlaneOfGrind = Math::NormalizeSafe(trajDirInPlaneOfGrind);

        outResults->mGrindDir = grindDir;
        outResults->mDistToGrind = distToGrind;
        if (showGrindAdjust)
        {

            XCORE_PRINT("Physics", "Line plane test success\n");
            XCORE_PRINT("Physics", "Dist to grind =%f\n", distToGrind);
            TheDebugOverlay::Get().DrawSphere(collisionPoint, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, 120);
            TheDebugOverlay::Get().DrawLine3D(collisionPoint, collisionPoint + rw::math::vpu::GetVector3_YAxis(), 3, xcore::tRGBA::kGreen, 100);
        }

        return true;
    }
    return false;
}

/**
  \brief Tries to put a trajectory onto a grind: picks the best grind of the query, rejects it when the skater comes
         down onto it or into it too fast or lands farther from it than the assist distance (smaller on top of a
         ledge), and otherwise bends the trajectory onto the grind (within GrindAdjustMaxAngle), making the grind the
         target and its landing normal the trajectory's.
  \param predRes     The prediction.
  \param res         The grind query result.
  \param landingVel  The landing velocity.
  \return            Whether the trajectory was adjusted onto a grind.
*/
// 0x82DE7A40
#line 1458
bool TrajectorySelector::AnalyzeAndAdjustTrajectory(PredictionResults &predRes, const GrindDataQueryResult &res, const rw::math::vpu::Vector3 &landingVel)
{
    const bool showGrindAdjust = TheGlobalAttributeCollection::Get().physics_trajectory_default->ShowGrindAdjust();




    if (showGrindAdjust)
    {
        DebugDrawTrajectory(predRes);
    }


    XCORE_ASSERT(predRes.CollisionFound());



    GrindTrajectoryResults grindTrajResults;



    if (!FindBestGrind(predRes, landingVel, res, &grindTrajResults))
    {
        return false;
    }



    const rw::math::vpu::Vector3 ChosenGrindableStartPoint = res.mPrimitives[grindTrajResults.mGrindIndex].mStartPoint;
    const rw::math::vpu::Vector3 ChosenGrindableEndPoint = res.mPrimitives[grindTrajResults.mGrindIndex].mEndPoint;
    mGrindPrimitive.mStartPoint = ChosenGrindableStartPoint;
    mGrindPrimitive.mEndPoint = ChosenGrindableEndPoint;






    float helpScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockToCentreDist();
    const float grindLockToTipDist = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockToTipDist();
    float assistDist = grindLockToTipDist + helpScalar;
    const rw::math::vpu::Vector3 pos = grindTrajResults.mCollisionPoint - grindTrajResults.mClosestPointOnPrimitive;







    const rw::math::vpu::Vector3 trajVel = predRes.mTrajectory.GetVelocityNFramesFromStart(grindTrajResults.mGrindPlanePenetrationIndex);
    const rw::math::vpu::Vector3 grindNormal = GrindPrediction::FindBestGrindUpVectorOnLanding(res.mPrimitives[grindTrajResults.mGrindIndex], mProcessedPhysIn->mDeckTransform.wAxis, grindTrajResults.mClosestPointOnPrimitive, trajVel, mProcessedPhysIn->mUpVector, mOwner->GetPhysicsIsland(), mPossibleGrindOrientations);







    // How fast the skater comes down onto the grind (the vertical speed across it, less on steep grinds) and into it.
    const float grindMaxSpeedDownOntoGrind = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindMaxSpeedDownOntoGrind();
    const rw::math::vpu::Vector3 grindDir = Math::NormalizeSafe(ChosenGrindableEndPoint - ChosenGrindableStartPoint);

    rw::math::vpu::Vector3 velIntoGrind = landingVel - grindDir * rw::math::vpu::Dot(grindDir, landingVel);

    const rw::math::vpu::VecFloat flatness(1.0f - static_cast<float>(rw::math::vpu::Abs(grindDir.GetY())));
    const float speedDown = velIntoGrind.GetY() * flatness;
    velIntoGrind.SetY(0.0f);


    const float speedSquared = rw::math::vpu::MagnitudeSquared(velIntoGrind);

    if (fabsf(speedDown) > grindMaxSpeedDownOntoGrind)
    {
        if (kShowTrajectorySelect)
        {
            TheDebugOverlay::Get().DrawText2DPersistent(400, 400, xcore::tRGBA::kBlue, false, 120, "Ignoring grind! speed down = (%f)", speedDown);
        }




        return false;
    }

    if (kShowTrajectorySelect)
    {
        TheDebugOverlay::Get().DrawText2DPersistent(400, 400, xcore::tRGBA::kBlue, false, 120, "Grind OK! speed down = (%f)", speedDown);
    }







    const float maxSpeedSquared = (mPossibleGrindOrientations->mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE) ? TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindMaxSpeedSqrIntoLedge() : TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindMaxSpeedSqrIntoGrind();



    if (speedSquared > maxSpeedSquared)
    {
        if (kShowTrajectorySelect)
        {
            TheDebugOverlay::Get().DrawText2DPersistent(400, 400, xcore::tRGBA::kBlue, false, 120, "Ignoring grind speed squared = (%f)", speedSquared);
        }

        return false;
    }

    // On a ledge the help depends on the side the trajectory lands on and the side the skater jumps from.
    if (mPossibleGrindOrientations->mGrindGeometryType == GRIND_GEOMETRY_TYPE_LEDGE)
    {
        const rw::math::vpu::Vector3 &com = mProcessedPhysIn->mCentreOfMass;


        const float landingSide = rw::math::vpu::Dot(pos, mPossibleGrindOrientations->mHighSideDir);
        const float jumpSide = rw::math::vpu::Dot(com - ChosenGrindableStartPoint, mPossibleGrindOrientations->mHighSideDir);
        if (showGrindAdjust)
        {
            TheDebugOverlay::Get().DrawLine3D(ChosenGrindableStartPoint, com, 1, xcore::tRGBA::kWhite, 10);
            TheDebugOverlay::Get().DrawLine3D(ChosenGrindableStartPoint, ChosenGrindableEndPoint, 1, xcore::tRGBA::kRed, 10);
            TheDebugOverlay::Get().DrawLine3D(ChosenGrindableStartPoint, ChosenGrindableStartPoint + mPossibleGrindOrientations->mHighSideDir, 1, xcore::tRGBA::kGreen, 10);



            const char *sideText = "Jumping from top side";
            if (jumpSide <= 0.0f)
            {

                sideText = "Jumping from low side";
            }
            TheDebugOverlay::Get().DrawText2DPersistent(400, 420, xcore::tRGBA::kBlue, false, 120, sideText);
        }

        if (landingSide > 0.0f)
        {
            float ledgeScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockLedgeScalar();
            if (jumpSide > 0.0f)
            {
                ledgeScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockLedgeScalar2();
            }
            helpScalar = ledgeScalar * helpScalar;

            assistDist = helpScalar;
            if (showGrindAdjust)
            {
                TheDebugOverlay::Get().DrawText2DPersistent(400, 400, xcore::tRGBA::kBlue, false, 120, "Top of ledge. REDUCING size of grind help. (%f)", ledgeScalar);
            }
        }
        else
        {
            float ledgeScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockLedgeLowSideScalar();
            if (jumpSide > 0.0f)
            {
                ledgeScalar = TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLockLedgeLowSideScalar2();
            }
            helpScalar = ledgeScalar * helpScalar;

            assistDist = grindLockToTipDist + helpScalar;
            if (showGrindAdjust)
            {
                TheDebugOverlay::Get().DrawText2DPersistent(400, 400, xcore::tRGBA::kBlue, false, 120, "Low Side of ledge (%f)", ledgeScalar);
            }
        }
    }

    if (showGrindAdjust)
    {
        TheDebugOverlay::Get().DrawText2DPersistent(400, 440, xcore::tRGBA::kBlue, false, 120, "Dist(%f) assistDist(%f)", grindTrajResults.mDistToGrind, assistDist);
    }

    if (grindTrajResults.mDistToGrind >= assistDist)
    {
        return false;
    }

    // The offset from the trajectory's crossing point to the grind's line; within helpScalar of the centre all of
    // it is applied, beyond that only enough to bring the board's tip (GrindTipScalar of half the deck) over it.
    const rw::math::vpu::Vector3 toCollision = grindTrajResults.mCollisionPoint - ChosenGrindableStartPoint;
    const rw::math::vpu::Vector3 toGrind = -(toCollision - grindTrajResults.mGrindDir * rw::math::vpu::Dot(grindTrajResults.mGrindDir, toCollision));
    const float offsetMagnitude = rw::math::vpu::Magnitude(toGrind);
    const float halfMidLength = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckMidLength() * 0.5f;
    const float halfDeckLength = TheGlobalAttributeCollection::Get().physicsdeck_default->DeckBackEndSize() * 0.5f + halfMidLength;
    rw::math::vpu::VecFloat adjustScalar(0.0f);
    xcore::tRGBA DebugSphereColour(1.0f, 1.0f, 1.0f, 1.0f);
    if (offsetMagnitude < helpScalar)
    {

        adjustScalar = rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f).GetX();
        DebugSphereColour = xcore::tRGBA(1.0f, 1.0f, 0.5f, 0.2f);
    }
    else
    {

        const float tipOffset = -(TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindTipScalar() * halfDeckLength - offsetMagnitude);

        XCORE_ASSERT(offsetMagnitude != 0.0f);
        adjustScalar = tipOffset / offsetMagnitude;
        DebugSphereColour = xcore::tRGBA::kBlue;
    }
    const rw::math::vpu::Vector3 adjust = toGrind * adjustScalar;

    // The new launch velocity must not turn more than GrindAdjustMaxAngle.
    const float maxAngleChange = rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindAdjustMaxAngle()));




    const rw::math::vpu::Vector3 trajVelStart = predRes.mTrajectory.Get_v0();
    const rw::math::vpu::Vector3 trajpos0 = predRes.mTrajectory.Get_p0();
    float angleChange = 0.0f;
    const rw::math::vpu::Vector3 trajVelNew = trajVelStart + adjust / grindTrajResults.mGrindPlanePenetrationTime;
    if (rw::math::vpu::MagnitudeSquared(trajVelStart) * rw::math::vpu::MagnitudeSquared(trajVelNew) > 0.0001f)
    {
        angleChange = Math::AngleBetweenVectors(trajVelStart, trajVelNew);
    }







    if (showGrindAdjust)
    {
        TheDebugOverlay::Get().DrawText2DPersistent(400, 460, xcore::tRGBA::kBlue, false, 120, "angleChange(%f) maxAngleChange(%f) rads", angleChange, maxAngleChange);
    }

    if (angleChange > maxAngleChange)
    {
        return false;
    }

    AdjustTrajectory(predRes, grindTrajResults.mGrindPlanePenetrationIndex, adjust);

    if (showGrindAdjust)
    {
        const rw::math::vpu::Vector3 pointOnGrind = grindTrajResults.mClosestPointOnPrimitive;
        TheDebugOverlay::Get().DrawSphere(pointOnGrind, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 120);
        const rw::math::vpu::Vector3 newPoint = grindTrajResults.mCollisionPoint + adjust;
        TheDebugOverlay::Get().DrawSphere(newPoint, 0.05f, xcore::tRGBA(1.0f, 1.0f, 0.5f, 0.2f), DebugSphereColour, 120);
        TheDebugOverlay::Get().DrawLine3D(pointOnGrind, pointOnGrind + toGrind, 3, xcore::tRGBA::kOrange, 100);
        TheDebugOverlay::Get().DrawSphere(trajpos0, 0.08f, xcore::tRGBA(1.0f, 1.0f, 1.0f, 0.4f), DebugSphereColour, 120);

        DebugDrawTrajectory(predRes);
    }

    // The trajectory now lands on the grind where it crosses the grind's plane.
    predRes.SetCollisionIndex(grindTrajResults.mGrindPlanePenetrationIndex);
    const rw::math::vpu::Vector3 velocityBasedLandingNormal = CalculateGrindLandingNormal(grindNormal, grindTrajResults.mGrindDir, trajVelStart, grindTrajResults.mClosestPointOnPrimitive);



    predRes.SetCollisionNormal(velocityBasedLandingNormal);
    if (kRenderGrindLandings && !mPossibleGrindOrientations->mIsGarbage)
    {
        const rw::math::vpu::Vector3 pointOnGrind = grindTrajResults.mClosestPointOnPrimitive;
        TheDebugOverlay::Get().DrawArrow(pointOnGrind, pointOnGrind + mPossibleGrindOrientations->mBoardslideDir, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, 1);
        TheDebugOverlay::Get().DrawArrow(pointOnGrind, pointOnGrind + mPossibleGrindOrientations->mTipslideDir, xcore::tRGBA::kRed, xcore::tRGBA::kBlack, 1);
        TheDebugOverlay::Get().DrawArrow(pointOnGrind, pointOnGrind + mPossibleGrindOrientations->mBackslashDir, xcore::tRGBA::kBlue, xcore::tRGBA::kBlack, 1);
    }

    return true;
}

/**
  \brief The landing normal for a grind: up, tilted against the trajectory's velocity across the grind
         (GrindLandingVelScalar), kept within GrindLandingMaxAngle of the grind's normal.
  \param grindNormal     The grind's normal.
  \param grindDirection  The grind's direction.
  \param trajectoryVel   The trajectory's velocity.
  \param posOnGrind      The landing point on the grind (debug arrows).
  \return                The landing normal.
*/
// 0x82DD8BD0
#line 1745
rw::math::vpu::Vector3 TrajectorySelector::CalculateGrindLandingNormal(const rw::math::vpu::Vector3 &grindNormal, const rw::math::vpu::Vector3 &grindDirection, const rw::math::vpu::Vector3 &trajectoryVel, const rw::math::vpu::Vector3 &posOnGrind)
{



    const rw::math::vpu::Vector3 velAcrossGrind = -(trajectoryVel - grindDirection * rw::math::vpu::Dot(grindDirection, trajectoryVel));



    const rw::math::vpu::Vector3 pos = posOnGrind;

    const rw::math::vpu::Vector3 targetNormal = rw::math::vpu::GetVector3_YAxis() + velAcrossGrind * TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLandingVelScalar();
    rw::math::vpu::Vector3 landingNormal = PhysicsUtility::ClampVectorWithinAngleRange(targetNormal, grindNormal, rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().physics_trajectory_default->GrindLandingMaxAngle())));

    landingNormal = Math::NormalizeSafe(landingNormal);

    if (kRenderGrindLandingUp)
    {
        TheDebugOverlay::Get().DrawArrow(pos, pos + grindNormal, xcore::tRGBA::kGreen, xcore::tRGBA::kPurple, 60);
        TheDebugOverlay::Get().DrawArrow(pos, pos + velAcrossGrind, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, 60);
        TheDebugOverlay::Get().DrawArrow(pos, pos + rw::math::vpu::Normalize(targetNormal), xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, 60);
        TheDebugOverlay::Get().DrawArrow(pos, pos + landingNormal, xcore::tRGBA::kGreen, xcore::tRGBA::kRed, 60);
    }

    return landingNormal;
}

/**
  \brief Moves a prediction's trajectory so that a frame moves by adjust (at most MaxTrajectoryAdjust).
  \param predRes  The prediction.
  \param index    The frame.
  \param adjust   The adjustment.
*/
// 0x82DD9030
#line 1800
void TrajectorySelector::AdjustTrajectory(PredictionResults &predRes, int index, rw::math::vpu::Vector3 adjust)
{
    predRes.mTrajectory.AdjustTrajectory(index, adjust, TheGlobalAttributeCollection::Get().physics_trajectory_default->MaxTrajectoryAdjust());
}

/**
  \brief The landing normal suggested by the selection (a grind's), or a default.
  \param defaultValue  The normal when none is suggested.
  \return              The normal.
*/
// 0x82DD2858
#line 1811
rw::math::vpu::Vector3 TrajectorySelector::GetSuggestedLandingNormal(const rw::math::vpu::Vector3 &defaultValue)
{
    return mSuggestedLandingNormalIsValid ? mSuggestedLandingNormal : defaultValue;
}

/**
  \brief Draws a trajectory frame by frame up to a frame.
  \param traj   The trajectory.
  \param index  The last frame.
*/
// 0x82DD90B8
#line 1822
void TrajectorySelector::DebugDrawTrajectory(tTrajectory &traj, int index)
{
    const int lastFrame = index - 1;
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    for (int i = 0; i < lastFrame; ++i)
    {


        const rw::math::vpu::Vector3 i_pos = traj.GetPositionNFramesFromStart(i);

        const rw::math::vpu::Vector3 i_plus1_pos = traj.GetPositionNFramesFromStart(i + 1);
        overlay.DrawLine3D(i_pos, i_plus1_pos, 1, xcore::tRGBA::kBlue, 200);
    }
}

/**
  \brief Writes whether a grind or a wall ride is targeted to the physics output.
  \param physOut  The physics output.
*/
// 0x82DCFB78
#line 1839
void TrajectorySelector::FillPhysOut(PhysOut *physOut) const
{
    physOut->GetAir()->SetIsTargetingGrind(mTargetingGrind);
    physOut->GetAir()->SetIsTargetingWallRide(mTargetingWallRide);
}

/**
  \brief Draws a prediction: its collision, the trajectory up to it and the same offset to the centre of mass, and
         prints the highest points of both.
  \param predRes  The prediction.
*/
// 0x82DD9280
#line 1850
void TrajectorySelector::DebugDrawTrajectory(PredictionResults &predRes)
{
    if (predRes.CollisionFound())
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();






        overlay.DrawSphere(predRes.GetCollisionPosition(), predRes.mRadius, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 100);


        const int collisionIndex = predRes.CollisionIndex();

        float highestPos = -1000.0f;
        float highestCom = -1000.0f;
        for (int i = 0; i <= collisionIndex - 1; ++i)
        {
            if (i > 0)
            {

                const rw::math::vpu::Vector3 i_pos = predRes.mTrajectory.GetPositionNFramesFromStart(i);

                const rw::math::vpu::Vector3 i_plus1_pos = predRes.mTrajectory.GetPositionNFramesFromStart(i + 1);
                overlay.DrawLine3D(i_pos, i_plus1_pos, 1, xcore::tRGBA::kBlue, 200);
                overlay.DrawLine3D(i_pos + mInitialOffset, i_plus1_pos + mInitialOffset, 1, xcore::tRGBA::kWhite, 200);

                highestPos = rw::math::vpu::Max(static_cast<float>(i_pos.GetY()), highestPos);
                highestCom = rw::math::vpu::Max(static_cast<float>(mInitialOffset.GetY()) + static_cast<float>(i_pos.GetY()), highestCom);
            }
        }

        XCORE_PRINT("Physics", "Trajectory: highestPos = %f, highestCom = %f\n", highestPos, highestCom);
    }
}

#define TRAJECTORYSELECTOR_SYNC_VALUE(name, value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, name, value))

/**
  \brief Adds the selector's state to the sync log (a "TrajectorySelector" table): the launch information, the
         offsets and flags, then a table per trajectory and per finished prediction.
  \param log  The sync log.
*/
// 0x82DD9658
#line 1887
void TrajectorySelector::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "TrajectorySelector", TableSyncToken::PUSH));

    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.boardPos", mLaunchInfo.boardPos);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.boardPosAnim ", mLaunchInfo.boardPosAnim);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.comPos", mLaunchInfo.comPos);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.comPosAnim", mLaunchInfo.comPosAnim);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.coneAngleX ", mLaunchInfo.coneAngleX);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.coneAngleZ", mLaunchInfo.coneAngleZ);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.numTrajectories", mLaunchInfo.numTrajectories);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.playerJumped", mLaunchInfo.playerJumped);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.reckoningOrient", mLaunchInfo.reckoningOrient);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.reckoningOrientInverse", mLaunchInfo.reckoningOrientInverse);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.startVel", mLaunchInfo.startVel);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.timeDelta", mLaunchInfo.timeDelta);
    TRAJECTORYSELECTOR_SYNC_VALUE("mLaunchInfo.velBeforeJump", mLaunchInfo.velBeforeJump);

    TRAJECTORYSELECTOR_SYNC_VALUE("mInitialOffset", mInitialOffset);
    TRAJECTORYSELECTOR_SYNC_VALUE("mCOMPosLocalSpace", mCOMPosLocalSpace);
    TRAJECTORYSELECTOR_SYNC_VALUE("mAIPath_COMPosLocalSpace", mAIPath_COMPosLocalSpace);
    TRAJECTORYSELECTOR_SYNC_VALUE("mAIPath_TrajError", mAIPath_TrajError);
    TRAJECTORYSELECTOR_SYNC_VALUE("mBoardPosLocalSpace", mBoardPosLocalSpace);
    TRAJECTORYSELECTOR_SYNC_VALUE("mStartBoardPos", mStartBoardPos);
    TRAJECTORYSELECTOR_SYNC_VALUE("mStartTrajectoryPos", mStartTrajectoryPos);
    TRAJECTORYSELECTOR_SYNC_VALUE("mSuggestedLandingNormal", mSuggestedLandingNormal);
    TRAJECTORYSELECTOR_SYNC_VALUE("mPass", mPass);
    TRAJECTORYSELECTOR_SYNC_VALUE("mNumTrajectories", mNumTrajectories);
    TRAJECTORYSELECTOR_SYNC_VALUE("mBestTrajectory", mBestTrajectory);
    TRAJECTORYSELECTOR_SYNC_VALUE("mOnVert", mOnVert);
    TRAJECTORYSELECTOR_SYNC_VALUE("mGrindBonusAwarded", mGrindBonusAwarded);
    TRAJECTORYSELECTOR_SYNC_VALUE("mTargetingGrind", mTargetingGrind);
    TRAJECTORYSELECTOR_SYNC_VALUE("mSuggestedLandingNormalIsValid", mSuggestedLandingNormalIsValid);
    TRAJECTORYSELECTOR_SYNC_VALUE("mJustStartedQuery", mJustStartedQuery);
    TRAJECTORYSELECTOR_SYNC_VALUE("mReady", mReady);
    TRAJECTORYSELECTOR_SYNC_VALUE("mIsAITrajectoryFollowing", mIsAITrajectoryFollowing);

    for (int i = 0; i < mNumTrajectories; ++i)
    {
        log.AddToken(MakeTableToken(log, "TrajectoryData", TableSyncToken::PUSH));
        TRAJECTORYSELECTOR_SYNC_VALUE("Index", i);
        TRAJECTORYSELECTOR_SYNC_VALUE("mTrajectoryLandingNormal", mTrajectoryData[i].mTrajectoryLandingNormal);
        TRAJECTORYSELECTOR_SYNC_VALUE("mTrajectoryLandingPos", mTrajectoryData[i].mTrajectoryLandingPos);
        TRAJECTORYSELECTOR_SYNC_VALUE("mTrajectoryLandingVel", mTrajectoryData[i].mTrajectoryLandingVel);
        TRAJECTORYSELECTOR_SYNC_VALUE("mTrajectoryVelocity", mTrajectoryData[i].mTrajectoryVelocity);
        log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
    }

    for (int i = 0; i < mNumTrajectories; ++i)
    {
        log.AddToken(MakeTableToken(log, "PredictionResults", TableSyncToken::PUSH));
        TRAJECTORYSELECTOR_SYNC_VALUE("Index", i);
        if (mPhysicsPredictorQuery[i].IsReady())
        {
            const PredictionResults &predRes = mPhysicsPredictorQuery[i].GetResult();
            TRAJECTORYSELECTOR_SYNC_VALUE("GetCollisionNormal", predRes.GetCollisionNormal());
            TRAJECTORYSELECTOR_SYNC_VALUE("CollisionFound", predRes.CollisionFound());
            TRAJECTORYSELECTOR_SYNC_VALUE("CollisionIndex", predRes.CollisionIndex());
            TRAJECTORYSELECTOR_SYNC_VALUE("GetCollisionPosition", predRes.GetCollisionPosition());
            TRAJECTORYSELECTOR_SYNC_VALUE("GetContactPosition", predRes.GetContactPosition());
            TRAJECTORYSELECTOR_SYNC_VALUE("mRadius", predRes.mRadius);
        }
        log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

} // namespace Physics
} // namespace Sk8
