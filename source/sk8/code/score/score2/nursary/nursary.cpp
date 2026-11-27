// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Nursary: base of the score2 collectors (anim analysis of the current trick, starting scorables).

#include "nursary.h"

#include "globalmetrics.h"
#include "scoreholder.h"
#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_trick.h"
#include "score/score2/types/publictypes.h"
#include "score/score2/types/scorable.h"

/// Key of the "default" attribute collection the score2 tunables are read from.
#define SCORING2_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Score {

/**
  \brief Creates a collector bound to the skater's physics output and score holder.
*/
// 0x82F967B0
Nursary::Nursary(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder)
: mPhysOut(physOut), mGlobalMetrics(globalMetrics), mScoreHolder(scoreHolder),
  mScoring2_states(SCORING2_COLLECTION_DEFAULT, 0), mScoring2_general(SCORING2_COLLECTION_DEFAULT, 0)
{
}

// 0x82F8A978
Nursary::~Nursary()
{
}

// 0x82F8A9D0
void Nursary::Reset()
{
    mAnimAnalysis.Reset();
}

/**
  \brief Restarts the collector's sequence: exits (scoring the tricks in progress) and enters again.
*/
// 0x82F8A9F0
void Nursary::ResetSequence()
{
    Exit(true);
    Enter();
}

// 0x82F98F98
void Nursary::Update1_Common()
{
    ProcessAnimData();
}

/**
  \brief Copies this frame's animation trick data and finds the scorable it names.
  Ground grabs (backside, double and frontside grab) do not count as grabbing here: their grab bit
  is cleared, so they are scored only when the animation also flags a trick.
*/
// 0x82F97A68
void Nursary::ProcessAnimData()
{
    mAnimAnalysis.Reset();
    mAnimAnalysis.mAnimTrickData = GetPhysOutVar(mPhysOut, Trick, CurrentAnimData);

    Sk8::Physics::AnimOutTrickData::AnimTrickBits animTrickBits = mAnimAnalysis.mAnimTrickData.mAnimTrickBits;
    if (animTrickBits.mIsGrabbing)
    {
        const EScorableID grabScorableId = AnimNameToScorableID(mAnimAnalysis.mAnimTrickData.mName);
        if (grabScorableId == eScorableID_gnd_bsgrab || grabScorableId == eScorableID_gnd_dblgrab || grabScorableId == eScorableID_gnd_fsgrab)
        {
            animTrickBits.mIsGrabbing = 0;
            mAnimAnalysis.mAnimTrickData.mAnimTrickBits = animTrickBits;
        }
    }

    if (mAnimAnalysis.mAnimTrickData.mAnimTrickBits.mIsTrick || mAnimAnalysis.mAnimTrickData.mAnimTrickBits.mIsGrabbing)
        mAnimAnalysis.mScorableID = AnimNameToScorableID(mAnimAnalysis.mAnimTrickData.mName);
    else
        mAnimAnalysis.mScorableID = eScorableID_INVALID;
}

/// Starts scorable_outArg as the named scorable, its points scaled by pointScalar and by the
/// repeat penalty of id.
// 0x82F90430
void Nursary::StartScorable(const char *name, EScorableID id, float pointScalar, Scorable *scorable_outArg, unsigned int startTick, float additionalMinTrickTime) const
{
    XCORE_ASSERT(scorable_outArg);
    // Repeated scorables earn less: the holder's penalty scales the points.
    const float pointPenalty = mScoreHolder->CalcPointPenalty(id);
    scorable_outArg->Init(name, pointPenalty * pointScalar, mPhysOut, startTick, additionalMinTrickTime);
}

/**
  \brief Starts a scorable named by an animation name (decoded to text first).
*/
// 0x82F93A60
void Nursary::StartScorable(const Util::FastString<36> &animName, EScorableID id, float pointScalar, Scorable *scorable_outArg, unsigned int startTick, float additionalMinTrickTime) const
{
    char nameString[Util::FastString<36>::MAX_SIZE];
    animName.ToUpperString(nameString);
    StartScorable(nameString, id, pointScalar, scorable_outArg, startTick, additionalMinTrickTime);
}

/**
  \brief Starts a scorable named by a grind name (decoded to text first).
*/
// 0x82F93070
void Nursary::StartScorable(const Util::FastString<30> &grindName, EScorableID id, float pointScalar, Scorable *scorable_outArg, unsigned int startTick, float additionalMinTrickTime) const
{
    char nameString[Util::FastString<30>::MAX_SIZE];
    grindName.ToUpperString(nameString);
    StartScorable(nameString, id, pointScalar, scorable_outArg, startTick, additionalMinTrickTime);
}

// 0x82F8AA58
void Nursary::Enter()
{
    mAnimAnalysis.Reset();
}

// 0x82F8AA78
void Nursary::Exit(bool scoreTricksInProgress)
{
}

// 0x82F8AA80
void Nursary::FillPhysOut()
{
}

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/// Prints one animation trick bit when it is set.
#define PRINT_ANIM_TRICK_BIT(bit) \
    if (animData.mAnimTrickBits.bit) \
        overlay.PrintTextLine(textX, outTextY, #bit " = %d", animData.mAnimTrickBits.bit)

/**
  \brief Prints the analysed animation data (names, tweak and the set trick bits) on the debug
         overlay, for the player selected for debug rendering only.
  \param textX     Column of the text.
  \param outTextY  Row of the text; advanced by each line printed.
*/
// 0x82F93DF0
void Nursary::AnimAnalysisDebugDraw(int textX, int &outTextY) const
{
    if (GetPhysOutVar(mPhysOut, State, IsDebugRenderPlayer))
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        const Sk8::Physics::AnimOutTrickData &animData = mAnimAnalysis.mAnimTrickData;
        char nameString[Util::FastString<36>::MAX_SIZE];

        animData.mName.ToUpperString(nameString);
        overlay.PrintTextLine(textX, outTextY, "AnimName : %s", nameString);
        animData.mName2.ToUpperString(nameString);
        overlay.PrintTextLine(textX, outTextY, "AnimName2 : %s", nameString);
        overlay.PrintTextLine(textX, outTextY, "Tweak : %2.3f, %2.3f", animData.mTweakX, animData.mTweakY);

        PRINT_ANIM_TRICK_BIT(mIsFSPowerslide);
        PRINT_ANIM_TRICK_BIT(mIsBSPowerslide);
        PRINT_ANIM_TRICK_BIT(mIsFSRevert);
        PRINT_ANIM_TRICK_BIT(mIsBSRevert);
        PRINT_ANIM_TRICK_BIT(mIsNoseManual);
        PRINT_ANIM_TRICK_BIT(mIsTailManual);
        PRINT_ANIM_TRICK_BIT(mIsGrabbing);
        PRINT_ANIM_TRICK_BIT(mIsTrick);
        PRINT_ANIM_TRICK_BIT(mIsWipeout);
        PRINT_ANIM_TRICK_BIT(mIsRideIdle);
        PRINT_ANIM_TRICK_BIT(mIsLanding);
        PRINT_ANIM_TRICK_BIT(mIsSwitching);
    }
}

#undef PRINT_ANIM_TRICK_BIT

} // namespace Score
} // namespace Sk8
