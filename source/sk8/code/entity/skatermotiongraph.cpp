// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Skater::SkaterMotionGraph: reset, the landing and heading queries the skater's motion graph
/// conditions use, the trick data handed to the physics, the trick debug display and the sync log.

#include "skatermotiongraph.h"

#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/physics_feet.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/confman/consolevar.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"
#include "util/globalattributecollection.h"
#include "util/pointgraph.h"
#include "util/synclog.h"

namespace Sk8 {
namespace Skater {

/// The global attribute collection (body tilt, in-air and feet tuning).
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributes;

/**
  \brief Clears the filtered intents, the motion graph attributes, the landing velocity, the grab,
         push and slide states, the kickturn timer and the flags (tricks allowed), then resets the
         base motion graph (its intents and transition override).
*/
// 0x82A47A28
void SkaterMotionGraph::SkaterMotionGraphReset()
#line 27
{
    mFilteredMotionGraphIntents.clear();
    ClearMgAttributes();

    mLastGoodLandingVelocity = 0.0f;
    mGrabState.Reset();
    mPushState.Reset();
    mSlidingState.Reset();
    mTimeSinceKickturn = 0.0f;

    mApplyingBodyTilt = 0;
    mIsAnticipating = 0;
    mIsLanding = 0;
    mIsManualing = 0;
    mIsDoingTrick = 0;
    mIsPowerSliding = 0;
    mAllowTrick = 1;




    MotionGraph::Reset();
}

/**
  \brief Whether the skater's lean is too large to prepare a landing: true when targeting a wall ride;
         else false when the landing surface is a wall (normal Y above WallRideMaxWallY); else whether
         the animation tilt (X) exceeds overide_preland_x while the centre of mass rises faster than
         overide_preland_velY.
*/
// 0x82A44150
bool SkaterMotionGraph::HasTiltToLargeForPreland(const StateGraph::Context &context) const
#line 52
{
    const Physics::IPhysical *physical;
    if (context.GetEntity()->QueryInterface(&physical))
    {

        if (physical->GetPhysOut()->GetAir()->GetIsTargetingWallRide())
            return true;


        const rw::math::vpu::Vector3 landingNormal = physical->GetPhysOut()->GetAir()->GetLandingNormal();


        if (landingNormal.GetY() > TheGlobalAttributes::Get().physics_feet_default->WallRideMaxWallY())
            return false;

        const rw::math::vpu::VecFloat tilt = rw::math::vpu::Abs(physical->GetPhysOut()->GetAnimation()->GetLastAnimTilt().GetX());

        const bool tiltTooLarge = tilt.GetFloat() > TheGlobalAttributes::Get().anim_motion_body_tilt->overide_preland_x();



        if (tiltTooLarge)
        {

            const rw::math::vpu::Vector3 comVel = physical->GetPhysOut()->GetSystemReckoning()->GetCentreOfMassVelocity();
            const float maxVelY = TheGlobalAttributes::Get().anim_motion_body_tilt->overide_preland_velY();


            return comVel.GetY().GetFloat() > maxVelY;
        }
    }



    return false;
}

/**
  \brief Whether the motion graph should start the pre-landing animation: falling with a valid
         trajectory, no transition override and no tilt too large, and the time to the trajectory's
         collision is below the time the centre of mass needs to reach its landing distance
         (preland_final_disttocom at preland_disttocom_vel), scaled by LandingDistanceScalarVsNormalY
         of the landing normal's Y.
*/
// 0x82A443A0
bool SkaterMotionGraph::IsTimeToPrepareLand(const StateGraph::Context &context) const
#line 90
{
    if (HasTiltToLargeForPreland(context))
        return false;

    const Physics::IPhysical *physical;
#line 94
    if (context.GetEntity()->QueryInterface(&physical))
    {
        const bool falling = physical->GetPhysOut()->GetSystemReckoning()->GetCentreOfMassVelocity().GetY().GetFloat() < 0.0f;
        if (falling && physical->GetPhysOut()->GetAir()->GetIsTrajValid())
        {
            const float finalDistToCom = TheGlobalAttributes::Get().anim_motion_inair_disttocog->preland_final_disttocom();
            const float distToComVel = TheGlobalAttributes::Get().anim_motion_inair_disttocog->preland_disttocom_vel();

            const float comToDeck = physical->GetPhysOut()->GetAnimation()->GetCentreOfMassToDeck();



            const float prepareTime = (finalDistToCom - comToDeck) / distToComVel;


            float scaledPrepareTime = prepareTime;
            const float trajCollisionTime = physical->GetPhysOut()->GetAir()->GetTrajCollisionTime();
            if (physical->GetPhysOut()->GetAir()->GetIsTrajValid())
            {
                // Flatter landings (normal Y towards 1) scale the time by the attribute graph.
#line 111
                const float normalY = rw::math::fpu::Clamp(physical->GetPhysOut()->GetAir()->GetTrajCollNormal().GetY().GetFloat(), 0.0f, 1.0f);
                scaledPrepareTime = TheGlobalAttributes::Get().animation_default->LandingDistanceScalarVsNormalY().Evaluate(normalY)
                    * prepareTime;
            }

            return trajCollisionTime < scaledPrepareTime;
        }
    }

#line 119
    return false;
}

/**
  \brief The cosine between the deck's direction of travel and the ground's forward axis (reversed when
         the board is flipped); 1 when the deck barely moves or the entity has no physics.
*/
// 0x82A40C08
float SkaterMotionGraph::GetGroundHeadingCosine(const StateGraph::Context &context) const
#line 123
{
    const Physics::IPhysical *physical;
#line 129
    if (context.GetEntity()->QueryInterface(&physical))
    {
        const rw::math::vpu::Vector3 deckVelocity = physical->GetPhysOut()->GetSkateboardMotion()->GetDeckVelocity();
        const rw::math::vpu::VecFloat magnitudeSqr = rw::math::vpu::MagnitudeSquared(deckVelocity);

        const float speedSqr = magnitudeSqr.GetFloat();
        if (speedSqr > 0.001f)
        {
#line 136
            const rw::math::vpu::Matrix44Affine ground = physical->GetPhysOut()->GetGround()->GetGroundTransform();

            const rw::math::vpu::Vector3 groundForward = physical->GetPhysOut()->GetSkateboardMotion()->GetSkateboardFlipped() ? -ground.GetZ() : ground.GetZ();

            return rw::math::vpu::Dot(deckVelocity / rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(speedSqr)), groundForward).GetFloat();
        }
    }

    return 1.0f;
}

/**
  \brief A foot's position relative to the deck, in the board's frame: (along the board's Z axis,
         reversed when flipped; along its Y axis). (0, 0) when the entity has no physics.
  \param context    The motion graph context (its entity).
  \param rightFoot  The right foot, else the left one.
*/
// 0x82A40E50
rw::math::vpu::Vector2 SkaterMotionGraph::GetFootPos(const StateGraph::Context &context, bool rightFoot) const
#line 148
{
    rw::math::vpu::Vector2 footPos(0.0f, 0.0f);
    const Physics::IPhysical *physical;

    if (context.GetEntity()->QueryInterface(&physical))
    {


        const rw::math::vpu::Vector3 foot = rightFoot ? physical->GetPhysOut()->GetSkeleton()->GetSkeletonFootRightPos() : physical->GetPhysOut()->GetSkeleton()->GetSkeletonFootLeftPos();

        const rw::math::vpu::Vector3 deckPosition

            = physical->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();
        const rw::math::vpu::Vector3 skateBoardZ = physical->GetPhysOut()->GetSkateboardReckoning()->GetTransform().GetZ();
        const rw::math::vpu::Vector3 boardForward = physical->GetPhysOut()->GetSkateboardMotion()->GetSkateboardFlipped() ? -skateBoardZ : skateBoardZ;
        const rw::math::vpu::Vector3 &skateBoardY = physical->GetPhysOut()->GetSkateboardReckoning()->GetTransform().GetY();

        const rw::math::vpu::Vector3 offset = foot - deckPosition;


        footPos = rw::math::vpu::Vector2(rw::math::vpu::Dot(offset, boardForward), rw::math::vpu::Dot(offset, skateBoardY));
    }

    return footPos;
#line 169
}

/**
  \brief Records a trick augmentation for the physics: sets its bit in the trick data and, except for
         reverts, its scoring name.
*/
// 0x82A4BFC8
void SkaterMotionGraph::SetTrickDataAug(kTrickAug augmentation)
#line 174
{
    switch (augmentation)
    {
        case kTrickAug_FSRevert:
#line 177
            mTrickData.mAnimTrickBits.mIsFSRevert = 1;
            break;

        case kTrickAug_BSRevert:
            mTrickData.mAnimTrickBits.mIsBSRevert = 1;
            break;

        case kTrickAug_FSPowerslide:
            mTrickData.mName = Physics::ScoreFSPowerslide;
            mTrickData.mAnimTrickBits.mIsFSPowerslide = 1;
            break;

        case kTrickAug_BSPowerslide:
            mTrickData.mName = Physics::ScoreBSPowerslide;
            mTrickData.mAnimTrickBits.mIsBSPowerslide = 1;
            break;

        case kTrickAug_NoseManual:
            mTrickData.mName = Physics::ScoreNosemanual;
            mTrickData.mAnimTrickBits.mIsNoseManual = 1;
            break;

        case kTrickAug_TailManual:
            mTrickData.mName = Physics::ScoreTailmanual;
            mTrickData.mAnimTrickBits.mIsTailManual = 1;
            break;

        case kTrickAug_Wipeout:
            mTrickData.mName = Physics::ScoreWipeout;
            mTrickData.mAnimTrickBits.mIsWipeout = 1;
            break;

        case kTrickAug_Landing:
            mTrickData.mName = Physics::ScoreLand;
            mTrickData.mAnimTrickBits.mIsLanding = 1;
            break;

        case kTrickAug_RideIdle:
            mTrickData.mName = Physics::ScoreRidingidle;
            mTrickData.mAnimTrickBits.mIsRideIdle = 1;
            break;

        case kTrickAug_Switching:
            mTrickData.mName = Physics::ScoreSwitching;
            mTrickData.mAnimTrickBits.mIsSwitching = 1;
            break;
    }


}

/**
  \brief Hands the trick data to the physics and clears it for the next frame.
*/
// 0x82A506B0
void SkaterMotionGraph::GetPhysUpdateData(Sk8::Physics::AnimOutPhysIn &data, const float timeDelta)
#line 229
{
    data.mTrickData = mTrickData;
    mTrickData.Reset();
}

/// Debug: shows the trick data handed to the physics (DebugDraw).
#line 234
static cVarBoolRef kAnimScoreDebug("Animation", "kAnimScoreDebug", "Anim Score Debug", false, NULL);

/**
  \brief With kAnimScoreDebug on, lists the trick data as text from (500, 500): the trick's name and
         a grab's tweak, then one line per augmentation bit. x and y are not used (shipped as is).
*/
// 0x82A4C510
void SkaterMotionGraph::DebugDraw(int x, int y) const
#line 236
{

    if (kAnimScoreDebug)
    {
        Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

        const Physics::AnimOutTrickData::AnimTrickBits &bits = mTrickData.mAnimTrickBits;


        int textY = 500;
        if (bits.mIsGrabbing || bits.mIsTrick)
        {
            char temp[37];
#line 248
            mTrickData.mName2.ToUpperString(temp);
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "%s", temp);
            textY += 20;
            if (bits.mIsGrabbing)
            {
                debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "X: %.3f", mTrickData.mTweakX);
                debugOverlay.DrawText2D(580, textY, xcore::tRGBA::kWhite, true, "Y: %.3f", mTrickData.mTweakY);
                textY += 20;
            }
        }


        if (bits.mIsBSPowerslide)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "BS Powerslide");
            textY += 20;
        }
        if (bits.mIsFSPowerslide)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "FS Powerslide");
            textY += 20;
        }
        if (bits.mIsFSRevert)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "FS Revert");
            textY += 20;
        }
        if (bits.mIsBSRevert)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "BS Revert");
            textY += 20;
        }
        if (bits.mIsNoseManual)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "Nose Manual");
            textY += 20;
        }
        if (bits.mIsTailManual)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "Tail Manual");
            textY += 20;
        }
        if (bits.mIsRideIdle)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "Ride Idle");
            textY += 20;
        }
        if (bits.mIsLanding)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "Landing");
            textY += 20;
        }
        if (bits.mIsWipeout)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "Wipeout");
            textY += 20;
        }
        if (bits.mIsSwitching)
        {
            debugOverlay.DrawText2D(500, textY, xcore::tRGBA::kWhite, true, "Switching");
        }
    }


}

/**
  \brief Adds the filtered intents, the motion graph attributes, the grab and push states and the
         random generator's index to the sync log and its checksum.
*/
// 0x82A55540
void SkaterMotionGraph::GetSyncLog(Sk8::SyncLog &log) const
#line 318
{
    log.AddToken(MakeTableToken(log, "SkaterMotionGraph", TableSyncToken::PUSH));

    mFilteredMotionGraphIntents.GetSyncLog(log);

    for (MgAttributes::const_iterator it = mMgAttributes.begin(), itEnd = mMgAttributes.end();
         it != itEnd; ++it)
    {
        DoCRC(log, it->mName); log.AddToken(MakeValueToken(log, "mName", it->mName));
        DoCRC(log, it->mVal); log.AddToken(MakeValueToken(log, "mValue", it->mVal));
    }

    DoCRC(log, mGrabState.mBsHandBusy); log.AddToken(MakeValueToken(log, "mBsHandBusy", mGrabState.mBsHandBusy));
    DoCRC(log, mGrabState.mFsHandBusy); log.AddToken(MakeValueToken(log, "mFsHandBusy", mGrabState.mFsHandBusy));

    DoCRC(log, (bool)mPushState.mContinuePush); log.AddToken(MakeValueToken(log, "mContinuePush", (bool)mPushState.mContinuePush));
    DoCRC(log, mPushState.mCurrHStrPushSpeedCoef); log.AddToken(MakeValueToken(log, "mCurrHStrPushSpeedCoef", mPushState.mCurrHStrPushSpeedCoef));
    DoCRC(log, mPushState.mCurrLStrPushSpeedCoef); log.AddToken(MakeValueToken(log, "mCurrLStrPushSpeedCoef", mPushState.mCurrLStrPushSpeedCoef));
    DoCRC(log, mPushState.mCurrPushDv); log.AddToken(MakeValueToken(log, "mCurrPushDv", mPushState.mCurrPushDv));
    DoCRC(log, mPushState.mCurrPushSpeedCoef); log.AddToken(MakeValueToken(log, "mCurrPushSpeedCoef", mPushState.mCurrPushSpeedCoef));
    DoCRC(log, mPushState.mOutFactor); log.AddToken(MakeValueToken(log, "mOutFactor", mPushState.mOutFactor));

    DoCRC(log, mPushState.mTargetHStrPushSpeedCoef); log.AddToken(MakeValueToken(log, "mTargetHStrPushSpeedCoef", mPushState.mTargetHStrPushSpeedCoef));
    DoCRC(log, mPushState.mTargetLStrPushSpeedCoef); log.AddToken(MakeValueToken(log, "mTargetLStrPushSpeedCoef", mPushState.mTargetLStrPushSpeedCoef));
    DoCRC(log, mPushState.mTargetPushSpeedCoef); log.AddToken(MakeValueToken(log, "mTargetPushSpeedCoef", mPushState.mTargetPushSpeedCoef));

    DoCRC(log, mRand.GetIndex()); log.AddToken(MakeValueToken(log, "RandomIndex", mRand.GetIndex()));


    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

} // namespace Skater
} // namespace Sk8
