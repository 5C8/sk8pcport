// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScoreManager: feeds tricks to the sequence scorer and banks finished sequences into the line and total score.

#include "scoremanager.h"

#include "linescorer.h"
#include "sequencescorer.h"
#include "trickentry.h"
#include "trickscoringsettings.h"
#include "physics/output/data/physout_scoring.h"

namespace Sk8 {
namespace Score {

/**
  \brief Creates the manager with a zero score and its own sequence and line scorers.
*/
// 0x82F88E48
ScoreManager::ScoreManager()
: mScore(0)
{
    mSequenceScorer = new (kMemCategory_Physics, "SequenceScorer", EA::Allocator::MEM_PERM) SequenceScorer();
    mLineScorer = new (kMemCategory_Physics, "LineScorer", EA::Allocator::MEM_PERM) LineScorer();
}

/**
  \brief Destroys both scorers.
*/
// 0x82F85BB0
ScoreManager::~ScoreManager()
{
    delete mSequenceScorer;
    mSequenceScorer = NULL;

    delete mLineScorer;
    mLineScorer = NULL;
}

/**
  \brief Clears the total score, the current sequence and the current line.
*/
// 0x82F849B0
void ScoreManager::Reset()
{
    mScore = 0;
    mSequenceScorer->Reset();
    mLineScorer->Reset();
}

/**
  \brief Points both scorers at this frame's scoring output.
  \param outScoringData  Scoring output the scorers write their events to.
*/
// 0x82F820C8
void ScoreManager::StartUpdate(Sk8::Physics::PhysOut_Scoring *outScoringData)
{
    mLineScorer->StartUpdate(outScoringData);
    mSequenceScorer->StartUpdate(outScoringData);
}

/**
  \brief Detaches both scorers from the scoring output at the end of the frame.
*/
// 0x82F820E8
void ScoreManager::EndUpdate()
{
    mLineScorer->EndUpdate();
    mSequenceScorer->EndUpdate();
}

/**
  \brief Starts a new trick in the current sequence.
  \param trickData                          Animation output naming the trick.
  \param disableManualsForTrickTransitions  When set, a manual started inside a sequence ends that
                                            sequence first, so it begins a new one.
  \param startedSwitched                    Whether the trick was started in switch stance.
*/
// 0x82F89358
void ScoreManager::StartNewTrick(const Sk8::Physics::AnimOutTrickData &trickData, bool disableManualsForTrickTransitions, bool startedSwitched)
{
    TrickScoringSettings trickScoreSettings(trickData.mName);

    if (mSequenceScorer->IsInTrickSequence()
        && disableManualsForTrickTransitions
        && trickScoreSettings.IsValid()
        && trickScoreSettings.GetTrickType() == eTrickTypeManual)
    {
        EndTrickSequence();
    }

    mSequenceScorer->StartNewTrick(trickData, trickScoreSettings, startedSwitched);
}

/**
  \brief Lands the current trick, scoring it if it could be landed.
*/
// 0x82F88F20
void ScoreManager::LandTrick()
{
    mSequenceScorer->LandTrick();
}

/**
  \brief Banks a finished sequence into the line and the total score.
  \param sequenceScore  Score of the finished sequence.
*/
// 0x82F84A20
void ScoreManager::AddSequence(int sequenceScore)
{
    mLineScorer->AddSequence(sequenceScore);
    mScore += sequenceScore;
}

/**
  \brief Ends the current trick sequence and banks its score.
*/
// 0x82F88F98
void ScoreManager::EndTrickSequence()
{
    AddSequence(mSequenceScorer->EndTrickSequence());
}

/**
  \brief Called each tick the skater is not tricking: ends any open sequence and runs the line timer
         down by one tick.
*/
// 0x82F89008
void ScoreManager::NotTricking()
{
    if (mSequenceScorer->IsInTrickSequence())
    {
        EndTrickSequence();
    }

    mLineScorer->CountdownTimer(1);
}

/**
  \brief A wipeout ends the open sequence (banking what it scores on a wipeout) and the line.
*/
// 0x82F890C8
void ScoreManager::Wipeout()
{
    if (mSequenceScorer->IsInTrickSequence())
    {
        AddSequence(mSequenceScorer->Wipeout());
    }

    mLineScorer->Wipeout();
}

} // namespace Score
} // namespace Sk8
