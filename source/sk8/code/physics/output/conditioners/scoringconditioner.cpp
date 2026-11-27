// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Scoring: feeds the skater's tricks to the score (ScoreManager, ScoreModule) and writes the
/// score output of the physics output (current trick, sequence and line events, banked points for the audio).

#include "scoringconditioner.h"

#include "physics/output/conditioners/externaldata.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xless.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_scoring.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_trick.h"
#include "physics/physdata.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "score/linescorer.h"
#include "score/score2/scoremodule.h"
#include "score/scoremanager.h"
#include "score/sequencescorer.h"
#include "score/trickentry.h"
#include "score/trickscoringsettings.h"

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

enum
{
    /// Updates the audio keeps reporting the last banked point change after the points stop.
    kAudioScoreHoldTicks = 4
};

/**
  \brief Creates the score manager, the score module and the last frame's trick data, and clears the trick
         measurements.
  \param physOut  The physics output the conditioner reads and writes.
*/
// 0x82D6C3D0
#line 28
PhysOutConditioner_Scoring::PhysOutConditioner_Scoring(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{
    mScoreManager = new (kMemCategory_Physics, "ScoreManager", EA::Allocator::MEM_PERM) Sk8::Score::ScoreManager();
    mLastFrameTrickData = new (kMemCategory_Physics, "AnimOutTrickData", EA::Allocator::MEM_PERM) AnimOutTrickData();
    mLastFrameTrickData->Reset();

    mScoreModule = new (kMemCategory_Physics, "Score::ScoreModule", EA::Allocator::MEM_PERM) Sk8::Score::ScoreModule(physOut);

    mTrickStartPos = rw::math::vpu::GetVector3_Zero();
    mLastFramePos = rw::math::vpu::GetVector3_Zero();
    mLastFrameBoardRoll = 0.0f;
    mLastFramePlayerYaw = 0.0f;
    mLastFramePlayerPitch = 0.0f;
    mTrickDistanceAccumulated = 0.0f;
    mAccumulatedBoardRoll = 0.0f;
    mAccumulatedPlayerYaw = 0.0f;
    mAccumulatedPlayerPitch = 0.0f;
    mTrickMaxHeight = 0.0f;
    mNumFramesInThisTrick = 0;
    mManualsAreTransitions = true;
    mScore = 0;
    mUpdateTick = 0;

    Reset();
}

/**
  \brief Deletes the score manager, the last frame's trick data and the score module.
*/
// 0x82D5A3E8
#line 65
PhysOutConditioner_Scoring::~PhysOutConditioner_Scoring()
{
    delete mScoreManager; mScoreManager = NULL;
    delete mLastFrameTrickData; mLastFrameTrickData = NULL;
    delete mScoreModule; mScoreModule = NULL;
}

/**
  \brief Resets the score module.
*/
// 0x82D55A90
#line 73
void PhysOutConditioner_Scoring::Reset()
{
    mScoreModule->Reset();
}

/**
  \brief Starts scoring a new trick: remembers where it started, takes the current board roll, player yaw and
         pitch as the reference for the accumulated angles, clears the measurements and hands the trick to the
         score manager.
  \param trickData  The trick that starts.
*/
// 0x82D5A488
#line 79
void PhysOutConditioner_Scoring::StartTrick(const AnimOutTrickData &trickData)
{
    const PhysOut *physOut = GetPhysOut();
    const rw::math::vpu::Matrix44Affine &skeletonRoot = physOut->GetSkeleton()->GetSkeletonRootMatrix();
    const rw::math::vpu::Matrix44Affine &boardTransform = physOut->GetSkateboardReckoning()->GetEffectiveTransform();
    const rw::math::vpu::Vector3 &deckPosition = physOut->GetSkateboardReckoning()->GetDeckPosition();

    mTrickStartPos = deckPosition;
    mLastFramePos = deckPosition;

    mLastFrameBoardRoll = Math::AngleBetweenVectors(boardTransform.yAxis, rw::math::vpu::GetVector3_YAxis(), boardTransform.zAxis);
    mLastFramePlayerYaw = Math::AngleBetweenVectors(skeletonRoot.zAxis, rw::math::vpu::GetVector3_ZAxis(), skeletonRoot.yAxis);
    mLastFramePlayerPitch = Math::AngleBetweenVectors(skeletonRoot.yAxis, rw::math::vpu::GetVector3_YAxis(), skeletonRoot.xAxis);

    mTrickDistanceAccumulated = 0.0f;
    mNumFramesInThisTrick = 0;
    mAccumulatedBoardRoll = 0.0f;
    mAccumulatedPlayerYaw = 0.0f;
    mAccumulatedPlayerPitch = 0.0f;
    mTrickMaxHeight = 0.0f;

    const bool startedSwitched = GetPhysOutVar(GetPhysOut(), Animation, IsRidingSwitch);

    mScoreManager->StartNewTrick(trickData, !mManualsAreTransitions, startedSwitched);
}

/**
  \brief The change from angle2 to angle1, brought into -pi..pi.
  \param angle1  The new angle, in radians.
  \param angle2  The old angle, in radians.
  \return        angle1 - angle2, wrapped by one turn when it is outside -pi..pi.
*/
// 0x82D55AA0
#line 105
float CalculateSmallestChangeInRadians(float angle1, float angle2)
{
    // The angles come from AngleBetweenVectors (-pi..pi), so their difference is at most one turn out.
    float change = angle1 - angle2;

    if (change > rw::math::fpu::PI)
    {
        change -= rw::math::fpu::TWO_PI;
    }
    else if (change < -rw::math::fpu::PI)
    {
        change += rw::math::fpu::TWO_PI;
    }
    return change;
}

/**
  \brief Measures the current trick while it is not scored yet and passes the measurements to it: distance
         travelled and overall, maximum height and step up, accumulated board roll, player yaw and pitch (in
         degrees) and time; then updates its reward.
*/
// 0x82D5D688
#line 132
void PhysOutConditioner_Scoring::UpdateTrickMeasurements()
{
    Sk8::Score::TrickEntry *trick = mScoreManager->GetSequenceScorer()->GetCurrentTrick();

    if (trick != NULL && !trick->HasBeenScored())
    {
        const PhysOut *physOut = GetPhysOut();
        const rw::math::vpu::Matrix44Affine &boardTransform = physOut->GetSkateboardReckoning()->GetEffectiveTransform();
        const rw::math::vpu::Vector3 &deckPosition = physOut->GetSkateboardReckoning()->GetDeckPosition();
        const rw::math::vpu::Matrix44Affine &skeletonRoot = physOut->GetSkeleton()->GetSkeletonRootMatrix();

        ++mNumFramesInThisTrick;

        mTrickDistanceAccumulated += rw::math::vpu::Magnitude(deckPosition - mLastFramePos);

        // The overall distance is measured from the board's position on the ground; the height offset used while
        // airborne is zero in this build (the binary subtracts a literal 0).
        rw::math::vpu::Vector3 predictedGroundPos = deckPosition;
        if (GetPhysOutVar(GetPhysOut(), Air, IsSkateboardAirborne))
        {
            predictedGroundPos.SetY(predictedGroundPos.GetY() - 0.0f);
        }
        const float distanceOverall = rw::math::vpu::Magnitude(predictedGroundPos - mTrickStartPos);

        const float boardRoll = Math::AngleBetweenVectors(boardTransform.yAxis, rw::math::vpu::GetVector3_YAxis(), boardTransform.zAxis);
        const float playerYaw = Math::AngleBetweenVectors(skeletonRoot.zAxis, rw::math::vpu::GetVector3_ZAxis(), skeletonRoot.yAxis);
        const float playerPitch = Math::AngleBetweenVectors(skeletonRoot.yAxis, rw::math::vpu::GetVector3_YAxis(), skeletonRoot.xAxis);

        mAccumulatedBoardRoll += CalculateSmallestChangeInRadians(boardRoll, mLastFrameBoardRoll) * rw::math::fpu::RADIANS_TO_DEGREES;
        mAccumulatedPlayerYaw += CalculateSmallestChangeInRadians(playerYaw, mLastFramePlayerYaw) * rw::math::fpu::RADIANS_TO_DEGREES;
        mAccumulatedPlayerPitch += CalculateSmallestChangeInRadians(playerPitch, mLastFramePlayerPitch) * rw::math::fpu::RADIANS_TO_DEGREES;

        const float stepUp = deckPosition.GetY() - mTrickStartPos.GetY();
        if (stepUp > mTrickMaxHeight)
        {
            mTrickMaxHeight = stepUp;
        }

        mLastFramePos = deckPosition;
        mLastFrameBoardRoll = boardRoll;
        mLastFramePlayerYaw = playerYaw;
        mLastFramePlayerPitch = playerPitch;

        // Frames of 1/60 second (a literal here, not physics/phystypes.h kUpdateTime).
        const float trickTime = mNumFramesInThisTrick * (1.0f / 60.0f);

        trick->UpdateMetric(Sk8::Score::eTrickMetricTypeDistanceAccumulated, mTrickDistanceAccumulated);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypeDistanceOverall, distanceOverall);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypeHeight, mTrickMaxHeight);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypeStepUp, stepUp);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypeBoardRoll, mAccumulatedBoardRoll);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypePlayerYaw, mAccumulatedPlayerYaw);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypePlayerPitch, mAccumulatedPlayerPitch);
        trick->UpdateMetric(Sk8::Score::eTrickMetricTypeTime, trickTime);
        trick->UpdateReward();
    }
}

/**
  \brief Writes the score, the current line, sequence (while in a sequence) and trick events to the physics
         output.
*/
// 0x82D55AF0
#line 207
void PhysOutConditioner_Scoring::OutputScoreInfo()
{
    Sk8::Score::ScoreManager *scoreManager = mScoreManager;
    PhysOut_Scoring *scoring = GetPhysOut()->GetScoring();
    const Sk8::Score::LineScorer *lineScorer = scoreManager->GetLineScorer();
    const Sk8::Score::SequenceScorer *sequenceScorer = scoreManager->GetSequenceScorer();

    scoring->mScore = scoreManager->GetScore();
    scoring->mCurrentLineEvent.Set(lineScorer);
    if (sequenceScorer->IsInTrickSequence())
    {
        scoring->mCurrentSequenceEvent.Set(sequenceScorer);
    }
    sequenceScorer->FillOutCurrentTrickData(&scoring->mCurrentTrickEvent);
}

/**
  \brief Applies the external input: whether manuals count as transitions, and a requested end of the trick
         sequence.
  \param externalInput  The conditioners' external input.
*/
// 0x82D65930
#line 226
void PhysOutConditioner_Scoring::ApplyExternalInput(const PhysOutConditionerExternalInput &externalInput)
{
    mManualsAreTransitions = externalInput.mManualsAreConnectors;

    if (externalInput.mResetSequence)
    {
        if (mScoreManager->GetSequenceScorer()->IsInTrickSequence())
        {
            mScoreManager->EndTrickSequence();
            mLastFrameTrickData->Reset();
        }
    }
}

/**
  \brief Draws the trick's name and the number of wheels on the ground on the debug overlay.
  \param trickData  The trick to show.
  \param physOut    The skater's physics output.
*/
// 0x82D659C8
#line 243
void DebugDraw(const AnimOutTrickData &trickData, PhysOut *physOut)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    char trickName[Util::FastString<36>::MAX_SIZE];
    trickData.mName.ToUpperString(trickName);

    char outputText[128];
    const int textLength = rw::core::stdc::Snprintf(outputText, sizeof(outputText), "%s (Wheels on ground: %d)", trickName,
                                                    GetPhysOutVar(physOut, Collision, NumWheelsInContact));
    // Ends the text at x = 640 (4 pixels per character).
    overlay.DrawText2DOutlined((160 - textLength) * 4, 625, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, outputText);
}

/**
  \brief Tells the score manager the skater is not tricking, unless a trick sequence is running and the board
         is not on all four wheels.
*/
// 0x82D55BA0
#line 259
void PhysOutConditioner_Scoring::NotTricking()
{
    Sk8::Score::ScoreManager *scoreManager = mScoreManager;

    if (scoreManager->GetSequenceScorer()->IsInTrickSequence())
    {
        if (GetPhysOutVar(GetPhysOut(), Collision, NumWheelsInContact) == 4)
        {
            scoreManager->NotTricking();
        }
    }
    else
    {
        scoreManager->NotTricking();
    }
}

/**
  \brief Scores grinds under the skating grind name: while grinding the trick name becomes that name; otherwise
         a grind trick name left in the animation data (one that is not a special name) becomes idle.
  \param trickData  The trick data to adjust.
*/
// 0x82D6D450
#line 279
void PhysOutConditioner_Scoring::AdjustTrickDataForGrinds(AnimOutTrickData &trickData)
{
    const PhysOut_Grinds *grinds = GetPhysOut()->GetGrinds();
    if (grinds->GetIsGrinding())
    {
        trickData.mName = grinds->GetSkatingGrindName();
    }
    else if (!(trickData.mName == ANIM_NAME_IDLE || trickData.mName == ANIM_NAME_WIPEOUT || trickData.mName == ANIM_NAME_SWITCHING ||
               trickData.mName == ANIM_NAME_LAND || trickData.mName == AnimOutTrickData::kInvalidTrick || trickData.mName == ANIM_NAME_UP ||
               trickData.mName == ANIM_NAME_DOWN || trickData.mName == ANIM_NAME_LEFT || trickData.mName == ANIM_NAME_RIGHT))
    {
        Sk8::Score::TrickScoringSettings trickScoreSettings(trickData.mName);
        if (trickScoreSettings.IsValid() && trickScoreSettings.GetTrickType() == Sk8::Score::eTrickTypeGrind)
        {
            trickData.mName = ANIM_NAME_IDLE;
        }
    }
}

/**
  \brief Runs the score for one update: the score module, the audio score, the trick measurements and the
         external input, then starts, lands, wipes out or ends the trick when the animation's trick changes,
         and writes the score output.
  \param externalInput  The conditioners' external input.
*/
// 0x82D6DCF8
#line 320
void PhysOutConditioner_Scoring::Update(const PhysOutConditionerExternalInput &externalInput)
{
    mScoreModule->Update(externalInput);
    UpdateAudioScore();

    mScoreManager->StartUpdate(GetPhysOut()->GetScoring());

    AnimOutTrickData trickData(GetPhysOut()->GetTrick()->GetCurrentAnimData());
    AdjustTrickDataForGrinds(trickData);

    const bool isIdle = trickData.mName == ANIM_NAME_IDLE;
    const bool isWipeout = trickData.mName == ANIM_NAME_WIPEOUT;
    const bool isSwitching = trickData.mName == ANIM_NAME_SWITCHING;
    const bool isLanding = trickData.mName == ANIM_NAME_LAND;
    const bool isInvalid = trickData.mName == AnimOutTrickData::kInvalidTrick;

    bool notTricking = isIdle || isInvalid || isWipeout || isSwitching || isLanding;

    UpdateTrickMeasurements();
    ApplyExternalInput(externalInput);

    if (mLastFrameTrickData->mName != trickData.mName)
    {
        // The animation's trick changed this update.
        if (isWipeout)
        {
            mScoreManager->Wipeout();
        }
        else if (isLanding)
        {
            mScoreManager->LandTrick();
        }
        else if (notTricking)
        {
            NotTricking();
        }
        else if (!(trickData.mName == ANIM_NAME_UP || trickData.mName == ANIM_NAME_DOWN || trickData.mName == ANIM_NAME_LEFT ||
                   trickData.mName == ANIM_NAME_RIGHT))
        {
            // The steering animations (up, down, left, right) do not start a trick.
            StartTrick(trickData);
        }
    }
    else if (notTricking)
    {
        NotTricking();
    }

    *mLastFrameTrickData = trickData;
    OutputScoreInfo();
    mScoreManager->EndUpdate();
}

/**
  \brief Reports the banked point change of this update to the audio, holding the last nonzero change for
         kAudioScoreHoldTicks more updates.
*/
// 0x82D55C00
#line 391
void PhysOutConditioner_Scoring::UpdateAudioScore()
{
    PhysOut *physOut = GetPhysOut();
    const int bankedChangeThisFrame = GetPhysOutVar(physOut, Scoring2, BankedPointChangeThisFrame);

    if (bankedChangeThisFrame > 0)
    {
        mScore = bankedChangeThisFrame;
        mUpdateTick = kAudioScoreHoldTicks;
    }
    else if (mUpdateTick > 0)
    {
        --mUpdateTick;
    }
    else
    {
        mScore = 0;
    }
    physOut->GetScoring2()->SetAudioBankedPointChange(mScore);
}

} // namespace Physics
} // namespace Sk8
