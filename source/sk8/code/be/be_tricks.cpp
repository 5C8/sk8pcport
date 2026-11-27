// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The tricks back end: the current trick, line and sequence, per-trick statistics, personal bests and the
/// medical bill / jacked overlay triggers.
#include "be_tricks.h"

#include "be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_medicalbill.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "entity/actor.h"
#include "fe/fe.h"
#include "generated/attribsys/classes/scoring2_general.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "main/pauseman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "score/score2/types/publictypes.h"
#include "score/trickdatabase.h"
#include "score/trickscoringsettings.h"
#include "util/globalattributecollection.h"

#include <ctype.h>
#include <string.h>

namespace Sk8 {
namespace BE {

/**
  \brief Clears the data, builds the trick statistics and reads the line timer and momentum settings.
*/
// 0x838660E0
void TricksBackEnd::Init()
{
    ClearData();
    InitTrickStatsMap();

    // Line timer multiplier thresholds and maximum points, from the scoring2_general attributes.
    mLineTimerFirstThresholdScore = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MomentumMeterFirstMultiplierPointThreshold();
    mLineTimerSecondThresholdScore = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MomentumMeterSecondMultiplierPointThreshold();
    mLineTimerThirdThresholdScore = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MomentumMeterThirdMultiplierPointThreshold();

    mLineTimerMaxPoints = (int)SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->LineTimerMaxPoints();
    mMomentumMaxPoints = (int)SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MomentumMeterMaxPoints();

    mLandedTrickIndex = -1;

    Reset();
}

/**
  \brief Clears the data and frees the trick statistics.
*/
// 0x838661D0
void TricksBackEnd::Purge()
{
    ClearData();
    PurgeTrickStatsMap();
}

/**
  \brief Ends the current air, line, sequence and chase.
*/
// 0x83866200
void TricksBackEnd::Reset()
{
    mbWipedOut = false;
    mCompletedTrickScore = 0;
    mbPersonalBestsRecorded = false;
    mbSequenceOn = false;
    mCurrentSequenceTime = 0.0f;
    mbLineScoreOn = false;
    mbAirOn = false;
    mCurrentLineTime = 0.0f;
    mbInChase = false;
}

/**
  \brief Starts or ends an air; ending one records the air time personal best.
  \param bEnable  True when the skater leaves the ground.
*/
// 0x83866288
void TricksBackEnd::EnableAir(bool bEnable)
{
    if (mbAirOn != bEnable)
    {
        if (bEnable)
        {
            mCurrentAirTime = 0.0f;
        }
        else
        {
            StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Longest_Air_Time);
        }
    }

    mbAirOn = bEnable;
}

/**
  \brief Per-frame update (not while the simulation is paused): advances the chase, air, line and sequence
         timers and feeds them to the personal bests and statistics.
  \param dT  Frame time (unused; the simulation's update rate is used).
*/
// 0x83866308
void TricksBackEnd::Update(unsigned int dT)
{
    if (SingletonHolder<PauseMan, DynamicMemorySingletonTypeTraits<PauseMan> >::Get().IsPaused(kPAUSE_FLAG_SIM))
        return;

    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));

    bool inChase = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLivingWorldManager().GetChaseManager().ChaseIsOn();

    if (mbInChase != inChase)
    {
        if (inChase == true)
        {
            mCurrentChaseTime = 0.0f;
        }
        else
        {
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Longest_Chase);
        }
    }

    mbInChase = inChase;

    if (mbInChase)
    {
        bool isChasePaused = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLivingWorldManager().GetChaseManager().ChaseIsPaused();
        if (!isChasePaused)
        {
            mCurrentChaseTime += SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetCurrentUpdateRate();
            statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Chase, mCurrentChaseTime);
        }
    }

    if (mbAirOn)
    {
        mCurrentAirTime += SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetCurrentUpdateRate();
        statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Air_Time, mCurrentAirTime);
        statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Air_Time, mCurrentAirTime, false);
    }
    else
    {
        // On the ground: count the body flips done since the last update as attempted, and as successful if
        // the trick was landed.
        float fNewBodyFlips = statsBackEnd->GetStatsData(StatsBackEnd::eStatistic_Number_of_Body_Flips) - statsBackEnd->GetStatsData(StatsBackEnd::eStatistic_Attempted_Body_Flips);
        if (fNewBodyFlips > 0.0f)
        {
            statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Attempted_Body_Flips, fNewBodyFlips, false);

            if (mTrickInfo.mTrickLanded == eTrickCompletionStatus_Success)
                statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Successful_Body_Flips, fNewBodyFlips, false);
        }
    }

    if (mbLineScoreOn)
    {
        if (mLineTimerPoints <= 0)
        {
            // The line timer ran out: the line is over.
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Highest_Line_Score);
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Longest_Line_Time);
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Most_Tricks_In_A_Line);
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Longest_Line_In_A_Chase);
            mbLineScoreOn = false;
        }
        else
        {
            mCurrentLineTime += SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetCurrentUpdateRate();
            statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Line_Time, mCurrentLineTime);

            if (mbInChase)
                statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Line_In_A_Chase, mCurrentLineTime);
        }
    }

    if (mbSequenceOn)
    {
        mCurrentSequenceTime += SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetCurrentUpdateRate();
        statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Sequence_Time, mCurrentSequenceTime);

        if (mbInChase)
            statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Sequence_In_A_Chase, mCurrentSequenceTime);
    }
}

/**
  \brief Builds the per-trick statistics (keyed by GetHash of the trick name) for every trick in the trick
         database and counts the trick book tricks; basic tricks start unlocked.
*/
// 0x83866630
void TricksBackEnd::InitTrickStatsMap()
{
    mTrickStatsMap.clear();
    mMaxTrickBookTricks = 0;
    mMaxTrickBookFlipTricks = 0;

    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();
    for (unsigned int i = 0; i < numTricks; ++i)
    {
        Score::TrickScoringSettings trick(i);
        const char *key = trick.GetTrickName();

        tTrickStatInfo *statsNode = new (kMemCategory_BE, "BE-TRICKS", EA::Allocator::MEM_PERM) tTrickStatInfo();
        statsNode->Default();
        if (trick.GetDifficulty() == Score::eTrickDifficultyBasic)
        {
            statsNode->mLocked = false;
        }

        if (trick.GetDifficulty() != Score::eTrickDifficultyNone)
        {
            ++mMaxTrickBookTricks;
            if (trick.GetTrickTutorialType() == Score::eTrickTypeFlip)
            {
                ++mMaxTrickBookFlipTricks;
            }
        }

        mTrickStatsMap[GetHash(key)] = statsNode;
    }
}

/**
  \brief Empties the trick statistics map.
*/
// 0x838667B8
void TricksBackEnd::PurgeTrickStatsMap()
{
    mTrickStatsMap.clear();
}

/**
  \brief Starts a trick: remembers its index and starts the trick display.
  \param trickIndex  Index of the trick in the trick database.
*/
// 0x838667E8
void TricksBackEnd::SetCurrentTrick(int trickIndex)
{
    mTrickInfo.mTrickIndex = trickIndex;
    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    FE::TrickDisplayManager *tdm = &fe->GetTrickDisplayManager();

    tdm->SetState(eTrickUpdate_Start);
}

/**
  \brief Index of the current trick.
*/
// 0x83866840
int TricksBackEnd::GetCurrentTrick()
{
    return mTrickInfo.mTrickIndex;
}

/**
  \brief Tells the trick display that the air is over.
*/
// 0x83866850
void TricksBackEnd::AirFinished()
{
    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    FE::TrickDisplayManager *tdm = &fe->GetTrickDisplayManager();
    tdm->AirFinished();
}

/**
  \brief Ends the current trick: updates its attempt/success/wipeout counts (single player only), the challenge
         counts (local skater only), the late flip and trick statistics and the line and sequence trick counts.
  \param wipeout  How the trick ended.
*/
// 0x83866890
#line 259
void TricksBackEnd::SetTrickLanded(eTrickCompletionStatus wipeout)
{

    mTrickInfo.mTrickLanded = wipeout;


    Score::TrickScoringSettings trickSettings(mTrickInfo.mTrickIndex);
    if (trickSettings.IsValid())
    {
        const char *key = trickSettings.GetTrickName();
        tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(key)];

        XCORE_ASSERT(statsNode);

        bool isSinglePlayer = MissionBackEndManager::IsSinglePlayerMission();
        const bool isLocal = Challenge::ChallengeOnlineManager::GetLocalPlayerIndex() == SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager().GetLocalSimIndex();

        if (isSinglePlayer)
            ++statsNode->mAttemptCount;
        if (isLocal)
            ++mChallengeInfo.mAttemptCount;

        StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
        Score::EScorableID scorableId = trickSettings.GetScorableID();
        Score::EScorableID baseScorableId = Score::eScorableID_INVALID;
        bool bIsALateFlipTrick = false;

        // A late flip is an ollie variant (its base scorable is the ollie).
        if (Score::IsValidScorableID(scorableId))
        {
            baseScorableId = Score::GetBaseScorableID(scorableId);
            bIsALateFlipTrick = baseScorableId != scorableId && baseScorableId == Score::eScorableID_ollie;
        }

        if (bIsALateFlipTrick)
        {
            statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Attempted_Late_Flips, 1.0f, false);
        }

        if (wipeout == eTrickCompletionStatus_Success)
        {
            if (bIsALateFlipTrick)
            {
                statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Successful_Late_Flips, 1.0f, false);
            }

            if (isSinglePlayer)
                ++statsNode->mSuccessCount;

            // Trick book tricks: the first landing counts as a new trick (and flip trick).
            if (trickSettings.GetDifficulty() != Score::eTrickDifficultyNone)
            {
                if (statsNode->mSuccessCount == 1)
                {
                    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Do_A_Trick, 1.0f, false);
                    if (trickSettings.GetTrickTutorialType() == Score::eTrickTypeFlip)
                    {
                        statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Do_A_FlipTrick, 1.0f, false);
                    }
                }
                else
                {
                    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Number_of_Flip_Tricks, 1.0f, false);
                }
            }

            if (isSinglePlayer)
                statsNode->mLocked = false;

            if (mTrickInfo.mTotalTricksCount < 0xFFFFFFFF)
            {
                ++mTrickInfo.mTotalTricksCount;
            }

            if (isLocal)
                ++mChallengeInfo.mSuccessCount;

            mLandedTrickIndex = mTrickInfo.mTrickIndex;

            if (mbLineScoreOn)
            {
                ++mNumCurrentLineTricks;
                statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Most_Tricks_In_A_Line, (float)mNumCurrentLineTricks);
            }

            ++mNumCurrentTricks;
            if (mbSequenceOn)
            {
                statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Most_Tricks_In_A_Sequence, (float)mNumCurrentTricks);
            }
        }
        else
        {
            if (isLocal)
                ++mChallengeInfo.mWipeoutCount;

            if (isSinglePlayer)
                ++statsNode->mWipeoutCount;

            mLandedTrickIndex = -1;

            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            FE::TrickDisplayManager *tdm = &fe->GetTrickDisplayManager();
            tdm->SetState(eTrickUpdate_Landed);
        }
    }
}

/**
  \brief How the last trick ended.
*/
// 0x83866CC8
eTrickCompletionStatus TricksBackEnd::GetTrickLanded()
{
    return mTrickInfo.mTrickLanded;
}

/**
  \brief Index of the last landed trick, or -1 after a wipeout.
*/
// 0x83866CD8
int TricksBackEnd::GetTrickLandedIndex()
{
    return mLandedTrickIndex;
}

/**
  \brief Sets the score of the current line and feeds it to the personal bests and statistics.
  \param linescore  The line score.
*/
// 0x83866CE8
void TricksBackEnd::SetLineScore(const unsigned int linescore)
{
    mCurrentLineScore = linescore;

    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
    statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Highest_Line_Score, (float)mCurrentLineScore);
    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Point_Line, (float)mCurrentLineScore, false);
}

/**
  \brief Score of the current line.
*/
// 0x83866D78
unsigned int TricksBackEnd::GetLineScore()
{
    return mCurrentLineScore;
}

/**
  \brief Adds to the trick score.
  \param scoreInc  Points to add.
*/
// 0x83866D88
void TricksBackEnd::IncrementScore(unsigned int scoreInc)
{
    mTrickInfo.mScore += scoreInc;
}

/**
  \brief The trick score.
*/
// 0x83866DB0
unsigned int TricksBackEnd::GetScore()
{
    return mTrickInfo.mScore;
}

/**
  \brief Time spent in the current line.
*/
// 0x83866DC0
float TricksBackEnd::GetCurrentLineTime() const
{
    return mCurrentLineTime;
}

/**
  \brief Time spent in the current sequence.
*/
// 0x83866DD0
float TricksBackEnd::GetCurrentSequenceTime() const
{
    return mCurrentSequenceTime;
}

/**
  \brief Whether a chase is on.
*/
// 0x83866DE0
bool TricksBackEnd::IsInChase() const
{
    return mbInChase;
}

/**
  \brief Time spent in the current chase.
*/
// 0x83866DF0
float TricksBackEnd::GetCurrentChaseTime() const
{
    return mCurrentChaseTime;
}

/**
  \brief Sets the time left on the line timer.
  \param secondsLeft  Seconds left.
*/
// 0x83866E00
void TricksBackEnd::SetLineTimeLeft(float secondsLeft)
{
    mTrickInfo.mLineSeconds = secondsLeft;
}

/**
  \brief Time left on the line timer.
*/
// 0x83866E18
float TricksBackEnd::GetLineTimeLeft()
{
    return mTrickInfo.mLineSeconds;
}

/**
  \brief Sets the line timer points; positive points start a line if none is on.
  \param points  The line timer points.
*/
// 0x83866E28
void TricksBackEnd::SetLineTimePoints(int points)
{
    mLineTimerPoints = points;

    if (points > 0)
    {
        if (!mbLineScoreOn)
        {
            mNumCurrentLineTricks = 0;
            mNumCurrentTricks = 0;
            mCurrentLineTime = 0.0f;
        }

        mbLineScoreOn = true;
    }
}

/**
  \brief The line timer points.
*/
// 0x83866E98
int TricksBackEnd::GetLineTimerPoints()
{
    return mLineTimerPoints;
}

/**
  \brief Resets the trick, sequence and line data.
*/
// 0x83866EA8
void TricksBackEnd::ClearData()
{
    mTrickInfo.Default();
    mMultiplier = 0.0f;
    mSequenceScore = 0;
    mSequenceSketchy = false;

    mCurrentLineScore = 0;
    mCurrentPowerSlideLength = 0.0f;
    mCurrentDropHeight = 0.0f;
    mCurrentAirTime = 0.0f;
    mCurrentManualLength = 0.0f;
    mbLineScoreOn = false;
    mNumCurrentTricks = 0;
    mNumCurrentLineTricks = 0;
    mCurrentChaseTime = 0.0f;
    mbConvertedTrick = false;
}

/**
  \brief Sets the current powerslide length and feeds it to the personal bests.
  \param powerslidelen  The length.
*/
// 0x83866FA0
void TricksBackEnd::SetPowerSlideLength(float powerslidelen)
{
    mCurrentPowerSlideLength = powerslidelen;

    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
    statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Powerslide, mCurrentPowerSlideLength);
}

/**
  \brief The current powerslide length.
*/
// 0x83866FF0
float TricksBackEnd::GetPowerSlideLength()
{
    return mCurrentPowerSlideLength;
}

/**
  \brief Sets the height of the current drop.
  \param drop  The height.
*/
// 0x83867000
void TricksBackEnd::SetDrop(float drop)
{
    mCurrentDropHeight = drop;
}

/**
  \brief Height of the current drop.
*/
// 0x83867018
float TricksBackEnd::GetDrop()
{
    return mCurrentDropHeight;
}

/**
  \brief Sets the number of tricks in the current sequence.
  \param trickCount  The count.
*/
// 0x83867028
void TricksBackEnd::SetTricksInSequence(unsigned short trickCount)
{
    mCurrentTrickCount = trickCount;
}

/**
  \brief Number of tricks in the current sequence.
*/
// 0x83867040
unsigned short TricksBackEnd::GetTricksInSequence()
{
    return mCurrentTrickCount;
}

/**
  \brief Sets the current manual length and feeds it to the personal bests.
  \param manualLen  The length.
*/
// 0x83867050
void TricksBackEnd::SetManualLength(float manualLen)
{
    mCurrentManualLength = manualLen;
    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
    statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Manual, mCurrentManualLength);
}

/**
  \brief The current manual length.
*/
// 0x838670A0
float TricksBackEnd::GetManualLength()
{
    return mCurrentManualLength;
}

/**
  \brief Pauses or resumes the line timer.
  \param isPaused  True to pause.
*/
// 0x838670B0
void TricksBackEnd::SetLineTimerPauseState(bool isPaused)
{
    mTrickInfo.mLineTimerPaused = isPaused;
}

/**
  \brief Whether the line timer is paused.
*/
// 0x838670C8
bool TricksBackEnd::GetLineTimerPauseState()
{
    return mTrickInfo.mLineTimerPaused;
}

/**
  \brief Sets the skater's stance for the current trick.
  \param stance  The stance.
*/
// 0x838670D8
void TricksBackEnd::SetCurrentStance(eTrickStance stance)
{
    mTrickInfo.mTrickStance = stance;
}

/**
  \brief The skater's stance for the current trick.
*/
// 0x838670F0
eTrickStance TricksBackEnd::GetCurrentStance()
{
    return mTrickInfo.mTrickStance;
}

/**
  \brief Sets whether the skater rides fakie.
  \param bFakie  True for fakie.
*/
// 0x83867100
void TricksBackEnd::SetIsFakie(bool bFakie)
{
    mTrickInfo.mbFakie = bFakie;
}

/**
  \brief Whether the skater rides fakie.
*/
// 0x83867118
bool TricksBackEnd::GetIsFakie()
{
    return mTrickInfo.mbFakie;
}

/**
  \brief Sets the number of board rolls of the current trick.
  \param rolls  The count.
*/
// 0x83867128
void TricksBackEnd::SetBoardRollCount(unsigned int rolls)
{
    mTrickInfo.mBoardRolls = rolls;
}

/**
  \brief Number of board rolls of the current trick.
*/
// 0x83867140
unsigned int TricksBackEnd::GetBoardRollCount()
{
    return mTrickInfo.mBoardRolls;
}

/**
  \brief Sets the number of skater 180s of the current trick.
  \param num180s  The count.
*/
// 0x83867150
void TricksBackEnd::SetSkater180Count(int num180s)
{
    mTrickInfo.mSkater180s = num180s;
}

/**
  \brief Number of skater 180s of the current trick.
*/
// 0x83867168
int TricksBackEnd::GetSkater180Count()
{
    return mTrickInfo.mSkater180s;
}

/**
  \brief Sets the number of body flips of the current trick; a new non-zero count adds a body flip to the
         statistics.
  \param flips  The count.
*/
// 0x83867178
void TricksBackEnd::SetSkaterFlipCount(int flips)
{
    if (flips != mTrickInfo.mSkaterFlips && flips != 0)
    {
        StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
        statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Number_of_Body_Flips, 1.0f, false);
    }

    mTrickInfo.mSkaterFlips = flips;
}

/**
  \brief Number of body flips of the current trick.
*/
// 0x838671F0
int TricksBackEnd::GetSkaterFlipCount()
{
    return mTrickInfo.mSkaterFlips;
}

/**
  \brief Starts a new sequence id.
*/
// 0x83867200
void TricksBackEnd::SetNewCurrentSequenceID()
{
    mTrickInfo.mSequenceID++;
}

/**
  \brief Id of the current sequence.
*/
// 0x83867220
unsigned int TricksBackEnd::GetCurrentSequenceID()
{
    return mTrickInfo.mSequenceID;
}

/**
  \brief Number of attempts of a trick.
  \param trickName  The trick's name.
  \return           The count.
*/
// 0x83867230
#line 657
unsigned int TricksBackEnd::GetTrickAttemptCount(const char *trickName)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

    XCORE_ASSERT(statsNode);

    return statsNode->mAttemptCount;
}

/**
  \brief Number of landings of a trick.
*/
// 0x838672B0
#line 667
unsigned int TricksBackEnd::GetTrickSuccessCount(const char *trickName)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

    XCORE_ASSERT(statsNode);

    return statsNode->mSuccessCount;
}

/**
  \brief Number of wipeouts on a trick.
*/
// 0x83867330
#line 677
unsigned int TricksBackEnd::GetTrickWipeoutCount(const char *trickName)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

    XCORE_ASSERT(statsNode);

    return statsNode->mWipeoutCount;
}

/**
  \brief Whether a trick is still locked in the trick book.
*/
// 0x838673B0
#line 687
bool TricksBackEnd::GetTrickLocked(const char *trickName)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

#line 694
    XCORE_ASSERT(statsNode);

    return statsNode->mLocked;
}

/**
  \brief Restores a trick's attempt count (memory card load).
*/
// 0x83867430
#line 700
void TricksBackEnd::LoadTrickAttemptCount(const char *trickName, unsigned int count)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

    XCORE_ASSERT(statsNode);

    statsNode->mAttemptCount = count;
}

/**
  \brief Restores a trick's landing count (memory card load).
*/
// 0x838674B8
#line 710
void TricksBackEnd::LoadTrickSuccessCount(const char *trickName, unsigned int count)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

    XCORE_ASSERT(statsNode);

    statsNode->mSuccessCount = count;
}

/**
  \brief Restores a trick's wipeout count (memory card load).
*/
// 0x83867540
#line 720
void TricksBackEnd::LoadTrickWipeoutCount(const char *trickName, unsigned int count)
{
    tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];

    XCORE_ASSERT(statsNode);

    statsNode->mWipeoutCount = count;
}

/**
  \brief Whether a difficulty of a trick type is still locked: it is while any trick of that type and a lower
         difficulty has never been landed (basic is never locked).
  \param category    The trick type.
  \param difficulty  The difficulty.
  \return            True if locked.
*/
// 0x838675C8
bool TricksBackEnd::GetDifficultyLocked(Sk8::Score::ETrickType category, Sk8::Score::ETrickDifficulty difficulty)
{
    if (difficulty == Score::eTrickDifficultyBasic)
        return false;

    Score::TrickScoringSettings trickAttributes;
    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();
    bool isLocked = false;

    for (unsigned int i = 0; i < numTricks; ++i)
    {
        trickAttributes.Set(i);
        if (trickAttributes.GetTrickTutorialType() == category && trickAttributes.GetDifficulty() < difficulty)
        {
            const char *trickName = trickAttributes.GetTrickName();
            tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];
            if (statsNode->mSuccessCount <= 0)
                return true;
        }
    }

    return isLocked;
}

/**
  \brief Sets the number of bones broken in the current wipeout.
  \param numBonesBroken  The count.
*/
// 0x83867708
void TricksBackEnd::SetNumBonesBroken(int numBonesBroken)
{
    mMedicalBillInfo.mNumBonesBroken = numBonesBroken;
}

/**
  \brief Number of bones broken in the current wipeout.
*/
// 0x83867720
int TricksBackEnd::GetNumBonesBroken()
{
    return mMedicalBillInfo.mNumBonesBroken;
}

/**
  \brief Marks the wipeout as over or started; a new wipeout makes the medical bill showable again.
  \param mIsOver  True when the wipeout is over.
*/
// 0x83867730
void TricksBackEnd::SetIsWipeoutOver(bool mIsOver)
{
    if (mIsOver != mMedicalBillInfo.mIsWipeoutOver)
    {
        mMedicalBillInfo.mIsWipeoutOver = mIsOver;

        mMedicalBillInfo.mHasShownBill = !mIsOver;
    }
}

/**
  \brief Whether the wipeout is over.
*/
// 0x83867778
bool TricksBackEnd::GetIsWipeoutOver()
{
    return mMedicalBillInfo.mIsWipeoutOver;
}

/**
  \brief Whether the medical bill was shown for this wipeout.
*/
// 0x83867788
bool TricksBackEnd::GetHasShownMedicalBill()
{
    return mMedicalBillInfo.mHasShownBill;
}

/**
  \brief Sets whether the medical bill was shown for this wipeout.
  \param shown  True if shown.
*/
// 0x83867798
void TricksBackEnd::SetHasShownMedicalBill(bool shown)
{
    mMedicalBillInfo.mHasShownBill = shown;
}

/**
  \brief Whether the medical bill should be shown.
*/
// 0x838677B0
bool TricksBackEnd::GetShouldShowMedicalBill()
{
    return mMedicalBillInfo.mShouldShowBill;
}

/**
  \brief Sets whether the medical bill should be shown.
  \param flag  True to show it.
*/
// 0x838677C0
void TricksBackEnd::SetShouldShowMedicalBill(bool flag)
{
    mMedicalBillInfo.mShouldShowBill = flag;
}

/**
  \brief Broken bones of the local skater as the medical bill counts them: each broken part the bill does not
         ignore counts one, and the first broken spine part three more (the ribs).
  \return  The count (0 without a local skater or medical bill state).
*/
// 0x838677D8
int TricksBackEnd::GetFEBrokenBonesCount()
{
    SkaterManager *skateManager = &SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    const Actor *actor = skateManager->GetLocal();
    if (actor == NULL)
    {
        return 0;
    }

    Physics::SkeletonCollisionInfo info = actor->GetPhysOut()->GetCollision()->GetSkeletonCollisionInfo();
    BackEndState_MedicalBill *medicalBillBE = static_cast<BackEndState_MedicalBill *>(SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_MedicalBill));
    if (medicalBillBE == NULL)
    {
        return 0;
    }

    int count = 0;
    bool ribsCheckDone = false;
    for (Physics::SkeletonData::PartIndex index = Physics::SkeletonData::FIRST_PART_INDEX; index < Physics::SkeletonData::NUM_PART_INDEX; ++index)
    {
        if (!medicalBillBE->IsPartIgnored(index) && info.GetPartDamageLevel(index) == Physics::eDAMAGELEVEL_BROKEN)
        {
            count++;

            if (index == Physics::SkeletonData::PART_SPINE3 || index == Physics::SkeletonData::PART_SPINE2 || index == Physics::SkeletonData::PART_SPINE1 || index == Physics::SkeletonData::PART_SPINE)
            {
                if (!ribsCheckDone)
                {
                    count += 3;
                    ribsCheckDone = true;
                }
            }
        }
    }

#line 860
    XCORE_PRINT("FE", "GetFEBrokenBonesCount() - count = %d\n", count);
    return count;
}

/**
  \brief Unlocks the tricks of a type and difficulty once every trick of that type one difficulty lower has
         been landed (basic tricks always).
  \param category    The trick type.
  \param difficulty  The difficulty to unlock.
  \return            True if the tricks were unlocked.
*/
// 0x83867978
bool TricksBackEnd::UnlockTricks(Sk8::Score::ETrickType category, Sk8::Score::ETrickDifficulty difficulty)
{
    bool shouldBeUnlocked = true;
    Score::TrickScoringSettings trickAttributes;
    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();

    if (difficulty == Score::eTrickDifficultyBasic)
    {
        shouldBeUnlocked = true;
    }
    else
    {
        Score::ETrickDifficulty prevDifficulty = (Score::ETrickDifficulty)(difficulty - 1);
        for (unsigned int i = 0; i < numTricks; ++i)
        {
            trickAttributes.Set(i);
            if (trickAttributes.GetTrickTutorialType() == category && trickAttributes.GetDifficulty() == prevDifficulty)
            {
                const char *trickName = trickAttributes.GetTrickName();
                tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];
                if (statsNode->mSuccessCount == 0)
                {
                    shouldBeUnlocked = false;
                    return shouldBeUnlocked;
                }
            }
        }
    }

    if (shouldBeUnlocked)
    {
        for (unsigned int i = 0; i < numTricks; ++i)
        {
            trickAttributes.Set(i);
            if (trickAttributes.GetTrickTutorialType() == category && trickAttributes.GetDifficulty() == difficulty)
            {
                const char *trickName = trickAttributes.GetTrickName();
                tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];
                statsNode->mLocked = false;
            }
        }
    }

    return shouldBeUnlocked;
}

/**
  \brief Marks every never-landed trick of a type and difficulty as attempted, landed and unlocked, then
         unlocks the next difficulty.
  \param category    The trick type.
  \param difficulty  The difficulty.
*/
// 0x83867B90
void TricksBackEnd::PerformAllTricks(Sk8::Score::ETrickType category, Sk8::Score::ETrickDifficulty difficulty)
{
    Score::TrickScoringSettings trickAttributes;
    unsigned int numTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();

    for (unsigned int i = 0; i < numTricks; ++i)
    {
        trickAttributes.Set(i);
        if (trickAttributes.GetTrickTutorialType() == category && trickAttributes.GetDifficulty() == difficulty)
        {
            const char *trickName = trickAttributes.GetTrickName();
            tTrickStatInfo *statsNode = mTrickStatsMap[GetHash(trickName)];
            if (statsNode->mSuccessCount == 0)
            {
                statsNode->mAttemptCount++;
                statsNode->mSuccessCount++;
                statsNode->mLocked = false;
            }
        }
    }

    if (difficulty < Score::eTrickDifficultyHard)
    {
        UnlockTricks(category, (Score::ETrickDifficulty)(difficulty + 1));
    }
}

/**
  \brief Sets the sequence score (while a sequence is on, or when forced) and feeds it to the personal bests.
  \param seqscore  The score.
  \param bForce    Set it even without a sequence.
*/
// 0x83867CE8
void TricksBackEnd::SetSequenceScore(unsigned int seqscore, bool bForce)
{
    if (mbSequenceOn || bForce)
    {
        mSequenceScore = seqscore;
        StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
        statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Highest_Sequence_Score, (float)mSequenceScore);
    }
}

/**
  \brief The sequence score.
*/
// 0x83867D70
unsigned int TricksBackEnd::GetSequenceScore()
{
    return mSequenceScore;
}

/**
  \brief Sets the momentum score.
  \param momoscore  The score.
*/
// 0x83867D80
void TricksBackEnd::SetMomentumScore(int momoscore)
{
    mMomentumScore = momoscore;
}

/**
  \brief The momentum score.
*/
// 0x83867D98
int TricksBackEnd::GetMomentumScore()
{
    return mMomentumScore;
}

/**
  \brief Maximum momentum points (scoring2_general MomentumMeterMaxPoints).
*/
// 0x83867DA8
int TricksBackEnd::GetMomentumMaxPoints()
{
    return mMomentumMaxPoints;
}

/**
  \brief Starts a sequence: resets its trick count and time and starts the trick display's sequence.
*/
// 0x83867DB8
void TricksBackEnd::NewSequenceStarted()
{
    mNumCurrentTricks = 0;
    mbSequenceOn = true;
    mCurrentSequenceTime = 0.0f;

    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    FE::TrickDisplayManager *tdm = &fe->GetTrickDisplayManager();
    tdm->StartSequence();
}

/**
  \brief Marks the sequence as over.
*/
// 0x83867E28
void TricksBackEnd::NewSequenceJustEnded()
{
    mbSequenceOn = false;
}

/**
  \brief Ends a sequence: a landed last trick records the sequence personal bests; then the sequence data
         is reset and the trick display's sequence ended.
*/
// 0x83867E40
void TricksBackEnd::NewSequenceEnded()
{
    // (This declaration order gives the binary's /Od stack slots.)
    Score::TrickScoringSettings trickSettings(mTrickInfo.mTrickIndex);
    FE::TrickDisplayManager *tdm;
    FE::FrontEndManager *fe;


    if (trickSettings.IsValid())
    {
        if (mTrickInfo.mTrickLanded == eTrickCompletionStatus_Success)
        {
            StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
            statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Biggest_Drop, mCurrentDropHeight);
            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Biggest_Drop);

            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Highest_Sequence_Score);

            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Most_Tricks_In_A_Sequence);


            statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Longest_Sequence_Time);

            if (mbInChase)
            {
                statsBackEnd->RecordPersonalBests(StatsBackEnd::ePersonalBests_Longest_Sequence_In_A_Chase);
            }
        }
    }

    mNumCurrentTricks = 0;
    mbConvertedTrick = false;

    fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    tdm = &fe->GetTrickDisplayManager();
    tdm->EndSequence();

    mCurrentDropHeight = 0.0f;
    mSequenceScore = 0;
}

/**
  \brief Sets whether the sequence is sketchy.
  \param bSketchy  True if sketchy.
*/
// 0x83867F60
void TricksBackEnd::SetSequenceSketchy(bool bSketchy)
{
    mSequenceSketchy = bSketchy;
}

/**
  \brief Whether the sequence is sketchy.
*/
// 0x83867F78
bool TricksBackEnd::GetSequenceSketchy()
{
    return mSequenceSketchy;
}

/**
  \brief Sets the sequence score multiplier.
  \param scoremultiplier  The multiplier.
*/
// 0x83867F88
void TricksBackEnd::SetSequenceScoreMultiplier(float scoremultiplier)
{
    mMultiplier = scoremultiplier;
}

/**
  \brief The sequence score multiplier.
*/
// 0x83867FA0
float TricksBackEnd::GetSequenceScoreMultiplier()
{
    return mMultiplier;
}

/**
  \brief Score of the line timer's first multiplier threshold.
*/
// 0x83867FB0
float TricksBackEnd::GetLineTimerFirstThreshold()
{
    return mLineTimerFirstThresholdScore;
}

/**
  \brief Score of the line timer's second multiplier threshold.
*/
// 0x83867FC0
float TricksBackEnd::GetLineTimerSecondThreshold()
{
    return mLineTimerSecondThresholdScore;
}

/**
  \brief Score of the line timer's third multiplier threshold.
*/
// 0x83867FD0
float TricksBackEnd::GetLineTimerThirdThreshold()
{
    return mLineTimerThirdThresholdScore;
}

/**
  \brief Sets the horizontal distance of the current air.
  \param airdistance  The distance.
*/
// 0x83867FE0
void TricksBackEnd::SetAirDistance(float airdistance)
{
    mTrickInfo.mAirDistance = airdistance;
}

/**
  \brief Horizontal distance of the current air.
*/
// 0x83867FF8
float TricksBackEnd::GetAirDistance()
{
    return mTrickInfo.mAirDistance;
}

/**
  \brief Maximum air distance (scoring2_general MaxAirHorizontalDistance).
*/
// 0x83868008
float TricksBackEnd::GetMaxAirDistance()
{
    float maxAirHorizontalDistance = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MaxAirHorizontalDistance();
    return maxAirHorizontalDistance;
}

/**
  \brief Maximum air height (scoring2_general MaxAirHeight).
*/
// 0x83868048
float TricksBackEnd::GetMaxAirHeight()
{
    float maxAirHeight = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MaxAirHeight();
    return maxAirHeight;
}

/**
  \brief Sets the height of the current air and feeds it to the personal bests.
  \param airheight  The height.
*/
// 0x83868088
void TricksBackEnd::SetAirHeight(float airheight)
{
    mTrickInfo.mAirHeight = airheight;
    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
    statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Highest_Launch, airheight);
}

/**
  \brief Height of the current air.
*/
// 0x838680D8
float TricksBackEnd::GetAirHeight()
{
    return mTrickInfo.mAirHeight;
}

/**
  \brief Maximum air step height (scoring2_general MaxAirStepHeight).
*/
// 0x838680E8
float TricksBackEnd::GetMaxAirStepHeight()
{
    float maxAirStepHeight = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MaxAirStepHeight();
    return maxAirStepHeight;
}

/**
  \brief Sets the step height of the current air.
  \param airheight  The height.
*/
// 0x83868128
void TricksBackEnd::SetAirStepHeight(float airheight)
{
    mTrickInfo.mAirStep = airheight;
}

/**
  \brief Step height of the current air.
*/
// 0x83868140
float TricksBackEnd::GetAirStepHeight()
{
    return mTrickInfo.mAirStep;
}

/**
  \brief Sets the length of the current grind and feeds it to the personal bests.
  \param grindlength  The length.
*/
// 0x83868150
void TricksBackEnd::SetGrindDistance(float grindlength)
{
    mTrickInfo.mGrindDistance = grindlength;
    StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
    statsBackEnd->UpdatePersonalBests(StatsBackEnd::ePersonalBests_Longest_Grind, grindlength);
}

/**
  \brief Length of the current grind.
*/
// 0x838681A0
float TricksBackEnd::GetGrindDistance()
{
    return mTrickInfo.mGrindDistance;
}

/**
  \brief Maximum grind distance (scoring2_general MaxGrindDistance).
*/
// 0x838681B0
float TricksBackEnd::GetMaxGrindDistance()
{
    float maxGrindDistance = SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> >::Get().scoring2_general_default->MaxGrindDistance();
    return maxGrindDistance;
}

/**
  \brief Maximum line timer points (scoring2_general LineTimerMaxPoints).
*/
// 0x838681F0
int TricksBackEnd::GetLineTimerMaxPoints()
{
    return mLineTimerMaxPoints;
}

/**
  \brief Sets whether an aerial trick is in progress.
  \param bEnable  True if in progress.
*/
// 0x83868200
void TricksBackEnd::EnableAerialTrick(bool bEnable)
{
    mTrickInfo.mbAerialTrick = bEnable;
}

/**
  \brief Whether an aerial trick is in progress.
*/
// 0x83868218
bool TricksBackEnd::IsInAerialTrick()
{
    return mTrickInfo.mbAerialTrick;
}

/**
  \brief Sets whether a trick has started.
  \param bStarted  True if started.
*/
// 0x83868228
void TricksBackEnd::SetTrickStarted(bool bStarted)
{
    mTrickInfo.mbTrickStarted = bStarted;
}

/**
  \brief Whether a trick has started.
*/
// 0x83868240
bool TricksBackEnd::IsTrickStarted()
{
    return mTrickInfo.mbTrickStarted;
}

/**
  \brief Sets whether the skater wiped out.
  \param bWipedOut  True after a wipeout.
*/
// 0x83868250
void TricksBackEnd::SetWipedOut(bool bWipedOut)
{
    mbWipedOut = bWipedOut;
}

/**
  \brief Whether the skater wiped out.
*/
// 0x83868268
bool TricksBackEnd::GetWipedOut()
{
    return mbWipedOut;
}

/**
  \brief When scoring starts, resets the trick display and shows it on the HUD.
  \param bScore  True when ready to score.
*/
// 0x83868278
void TricksBackEnd::SetReadyToScore(bool bScore)
{
    if (bScore)
    {
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        FE::TrickDisplayManager *tdm = &fe->GetTrickDisplayManager();
        tdm->Reset();
        fe->GetHudManager().ShowTrickDisplay(true);
    }
}

/**
  \brief Whether the skater was jacked (knocked down by a pedestrian or car).
*/
// 0x838682D8
bool TricksBackEnd::GetIsJacked()
{
    return mJackedInfo.mIsJacked;
}

/**
  \brief Sets whether the skater was jacked.
  \param jacked  True if jacked.
*/
// 0x838682E8
void TricksBackEnd::SetIsJacked(bool jacked)
{
    mJackedInfo.mIsJacked = jacked;
}

/**
  \brief Whether the jacked overlay may be shown.
*/
// 0x83868300
bool TricksBackEnd::GetCanShowJackedOverlay()
{
    return mJackedInfo.mCanShowJackedOverlay;
}

/**
  \brief Sets whether the jacked overlay may be shown.
  \param shown  True to allow it.
*/
// 0x83868310
void TricksBackEnd::SetCanShowJackedOverlay(bool shown)
{
    mJackedInfo.mCanShowJackedOverlay = shown;
}

/**
  \brief Case-insensitive hash of a trick name: hash = hash * 33 + tolower(c), starting from 0xFFFFFFFF.
  \param label  The name.
  \return       The key of mTrickStatsMap.
*/
// 0x83868328
unsigned int TricksBackEnd::GetHash(const char *label)
{

    unsigned int hash = (unsigned int)~0;
    while (*label)
    {
        hash = (hash << 5) + hash;
        int lower = tolower(*label);
        hash += lower;
        label++;
    }
    return hash;
}

/**
  \brief Sets whether the current trick is a converted trick.
  \param bConverted  True if converted.
*/
// 0x838683B0
void TricksBackEnd::SetConvertedTrick(bool bConverted)
{
    mbConvertedTrick = bConverted;
}

/**
  \brief Whether the current trick is a converted trick.
*/
// 0x838683C8
bool TricksBackEnd::IsConvertedTrick()
{
    return mbConvertedTrick;
}

/**
  \brief Shows the medical bill once a wipeout broke bones (unless disabled, in the demo, or the skater was
         jacked); otherwise drops the pending request.
*/
// 0x838683D8
void TricksBackEnd::UpdateMedicalBill()
{
    if (!FE::TrickDisplayManager::GetShowMedicalBillConfVar())
    {
        SetShouldShowMedicalBill(false);
        return;
    }

    if (kbEnableDownloadableDEMO)
    {
        SetShouldShowMedicalBill(false);
        return;
    }

    if (GetShouldShowMedicalBill())
    {
        if (GetFEBrokenBonesCount() <= 0)
        {
            SetShouldShowMedicalBill(false);
            return;
        }

        // A jacked skater gets the jacked overlay instead.
        if (GetIsJacked())
            return;

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_MedicalBill);
        SetHasShownMedicalBill(true);
        SetShouldShowMedicalBill(false);
    }
}

/**
  \brief Shows the jacked overlay (if enabled) once after the skater was jacked.
*/
// 0x838684B0
void TricksBackEnd::UpdateJackedOverlay()
{
    if (GetIsJacked() && GetCanShowJackedOverlay())
    {
        if (FE::TrickDisplayManager::GetShowJackedOverlayConfVar())
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_JackedOverlay);
        }

        SetIsJacked(false);
        SetCanShowJackedOverlay(false);
    }
}

} // namespace BE
} // namespace Sk8
