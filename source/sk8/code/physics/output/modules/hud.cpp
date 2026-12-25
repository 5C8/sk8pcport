// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_Hud: feeds the local skater's score output to the tricks and stats back ends (HUD trick, sequence
/// and line readouts, personal bests, distance, wipeouts and the medical bill), and the line score debug text.

#include "hud.h"

#include "be/be.h"
#include "be/be_game.h"
#include "be/be_stats.h"
#include "be/be_tricks.h"
#include "be/missions/be_missionmanager.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skeleton.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

#line 37
static cVarBoolRef kDrawLineDebug("Debug_Scoring", "kDrawLineDebug", "Draw Line Debug Text", false, NULL);

/**
  \brief Prints the momentum meter, line timer, line, sequence and trick scores of a skater (kDrawLineDebug).
  \param physOut  The skater's physics output.
*/
// 0x82D5EF38
#line 39
void DebugDraw(const PhysOut *physOut)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    int textY = 370;
    const PhysOut_Scoring2 *scoring2 = physOut->GetScoring2();
    const float lineTimerSeconds = scoring2->GetLineTimerSeconds();
    const int lineTimerPoints = scoring2->GetLineTimerPoints();
    const int lineScore = scoring2->GetLineScore();
    const int trickScore = scoring2->GetTrickScore();
    const int sequenceScore = scoring2->GetSequenceScore();
    const int hudSequenceScore = scoring2->GetHUDSequenceScore();
    const int preMultipliedHUDSequenceScore = scoring2->GetPreMultipliedHUDSequenceScore();

    if (kDrawLineDebug)
    {
        overlay.PrintTextLine(60, textY, "Momentum Meter: %d points, %2.2f seconds, mult = x %2.2f", scoring2->GetMomentumMeterPoints(),
                              scoring2->GetMomentumMeterSeconds(), scoring2->GetMomentumMeterMultiplier());
        overlay.PrintTextLine(60, textY, "Line Timer: %2.2f seconds %d points", lineTimerSeconds, lineTimerPoints);
        overlay.PrintTextLine(60, textY, "Line Score: %d", lineScore);
        overlay.PrintTextLine(60, textY, "Sequence Score: %d (%d) (with mult %d)", sequenceScore, hudSequenceScore, preMultipliedHUDSequenceScore);
        overlay.PrintTextLine(60, textY, "Trick Score: %d", trickScore);
    }
}

/**
  \brief Empty in this build.
  \param newTrickScorable  The newly scored trick.
*/
// 0x82D564E8
#line 69
void PhysOutModule_Hud::UpdateTrickStats(const Sk8::Score::Scorable &newTrickScorable)
{
}

/**
  \brief Passes the local skater's score output of this update to the tricks and stats back ends: started,
         converted and landed tricks, sequences, line timer and scores, air, manual, grind and powerslide figures,
         spin and flip counts, personal bests, distance travelled, pushes, wipeouts and the medical bill.
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D61D20
#line 81
void PhysOutModule_Hud::Update(Sk8::SimulationFlags updateMask)
{
    SK8_ONLINE(Sk8Online::HudUpdate(updateMask);)   // online: the trick HUD out with the frames; a watched player's in
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const Actor *localSkater = skaterManager.GetLocal();

    if (localSkater != NULL && (localSkater->GetFlags() & updateMask))
    {
        BE::StatsBackEnd *statsBackEnd = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
        BE::TricksBackEnd *tricksBackEnd = static_cast<BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS));
        statsBackEnd->ClearPersonalBestFlags();

        // What the tricks completed this update set, reported once the HUD has been updated.
        bool trickCompleted_ManualLength_Set = false;
        bool trickCompleted_GrindLength_Set = false;
        float trickCompleted_GrindLength = 0.0f;
        bool trickCompleted_PowerslideLength_Set = false;
        bool trickCompleted_Height_Set = false;
        bool trickCompleted_AirGrabTime_Set = false;
        float trickCompleted_AirGrabTime = 0.0f;
        int trickCompleted_Score = 0;

        // The spin and flip counts of the current air.
        bool trickInProgress_BoardRolls_Set = false;
        bool trickInProgress_Spins_Set = false;
        int trickInProgress_Spins = 0;
        bool trickInProgress_Flips_Set = false;
        int trickInProgress_Flips = 0;

        int trickIndex = -1;
        const PhysOut *physOut = localSkater->GetPhysOut();

        const PhysOut_Scoring2 *scoring2 = physOut->GetScoring2();
        const bool wipeoutInterruptedTrick = scoring2->GetWipeoutInterruptedTrick();
        const Quicklist<Sk8::Score::Scorable, 4> *newTricks = &scoring2->GetTricksBegun();
        bool newTrick = newTricks->GetNumEntries() > 0;

        if (GetPhysOutVar(physOut, Animation, PushMongo))
        {
            statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Number_of_Mongo_Pushes, 1.0f, false);
        }
        if (GetPhysOutVar(physOut, Animation, PushRegular))
        {
            statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Number_of_Pushes, 1.0f, false);
        }

        if (newTrick)
        {
            tricksBackEnd->SetSequenceSketchy(false);
            tricksBackEnd->SetConvertedTrick(false);
            mbActiveSpin = true;
        }
        else
        {
            // No new trick: a trick converted into another one counts as the new trick.
            newTricks = &GetPhysOutVar(physOut, Scoring2, TricksConvertedTo);
            newTrick = newTricks->GetNumEntries() > 0;
            if (newTrick)
            {
                tricksBackEnd->SetConvertedTrick(true);
            }
        }
        if (newTrick)
        {
            trickIndex = newTricks->GetByIndex(0).GetTrickIndex();
        }

        const bool sequenceBegun = GetPhysOutVar(physOut, Scoring2, SequenceBegun);
        const bool isInAir = GetPhysOutVar(physOut, Scoring2, IsInState_Air);
        if (sequenceBegun)
        {
            mbActiveSpin = false;
            tricksBackEnd->NewSequenceStarted();
        }

        const bool sequenceCompleted = GetPhysOutVar(physOut, Scoring2, SequenceCompleted);
        if (sequenceCompleted)
        {
            tricksBackEnd->NewSequenceJustEnded();
        }

        tricksBackEnd->SetLineTimeLeft(GetPhysOutVar(physOut, Scoring2, LineTimerSeconds));
        tricksBackEnd->SetLineTimePoints(GetPhysOutVar(physOut, Scoring2, LineTimerPoints));
        tricksBackEnd->SetSequenceScoreMultiplier(GetPhysOutVar(physOut, Scoring2, MomentumMeterMultiplier));
        tricksBackEnd->SetSequenceScore(GetPhysOutVar(physOut, Scoring2, PreMultipliedHUDSequenceScore), false);
        tricksBackEnd->SetMomentumScore(GetPhysOutVar(physOut, Scoring2, MomentumMeterPoints));
        tricksBackEnd->SetLineScore(GetPhysOutVar(physOut, Scoring2, LineScore));
        tricksBackEnd->SetAirDistance(GetPhysOutVar(physOut, Scoring2, AirHorizontalDistance));
        tricksBackEnd->SetAirHeight(GetPhysOutVar(physOut, Scoring2, AirHeightToPeak));
        tricksBackEnd->SetAirStepHeight(GetPhysOutVar(physOut, Scoring2, AirTotalHeightGain));
        tricksBackEnd->EnableAerialTrick(isInAir);
        tricksBackEnd->SetTrickStarted(newTrick);
        tricksBackEnd->SetManualLength(GetPhysOutVar(physOut, Scoring2, ManualLength));
        tricksBackEnd->SetGrindDistance(GetPhysOutVar(physOut, Scoring2, CurrentGrindLength));
        tricksBackEnd->SetPowerSlideLength(GetPhysOutVar(physOut, Scoring2, PowerslideLength));

        // The distance statistic counts whole units.
        mfCurrentDistance += GetPhysOutVar(physOut, Scoring2, DistanceTravelledThisFrame);
        if (mfCurrentDistance >= 1.0f)
        {
            mfCurrentDistance -= 1.0f;
            statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Distance_Travelled, 1.0f, false);
        }

        BE::eTrickStance stance = BE::eTrickStance_Switch;
        if (!GetPhysOutVar(physOut, Animation, IsRidingSwitch))
        {
            stance = BE::eTrickStance_Regular;
        }
        tricksBackEnd->SetCurrentStance(stance);
        tricksBackEnd->SetIsFakie(GetPhysOutVar(physOut, Animation, IsRidingFakie));

        if (isInAir)
        {
            tricksBackEnd->EnableAir(true);
            trickInProgress_Flips_Set = true;
            trickInProgress_Spins_Set = true;
            trickInProgress_BoardRolls_Set = true;
            trickInProgress_Flips = GetPhysOutVar(physOut, Scoring2, AirPlayerNumFlips);
            trickInProgress_Spins = GetPhysOutVar(physOut, Scoring2, AirPlayerSpin180Count);
        }

        if (GetPhysOutVar(physOut, Scoring2, AirFinished))
        {
            const Sk8::Score::AirPeriodData &airFinishedData = GetPhysOutVar(physOut, Scoring2, AirFinishedData);
            if (airFinishedData.mJustLanded)
            {
                tricksBackEnd->SetSequenceSketchy(airFinishedData.mLandingWasSketchy);
            }
            tricksBackEnd->EnableAir(false);
        }

        if (GetPhysOutVar(physOut, Scoring2, JustFinishedManual))
        {
            trickCompleted_ManualLength_Set = true;
        }
        if (GetPhysOutVar(physOut, Scoring2, JustFinishedGrind))
        {
            trickCompleted_GrindLength = GetPhysOutVar(physOut, Scoring2, FinishedGrindLength);
            trickCompleted_GrindLength_Set = true;
        }
        if (GetPhysOutVar(physOut, Scoring2, JustFinishedPowerslide))
        {
            trickCompleted_PowerslideLength_Set = true;
        }
        if (GetPhysOutVar(physOut, Scoring2, AirFinished))
        {
            const float totalHeightGain = GetPhysOutVar(physOut, Scoring2, AirFinishedData).mTotalHeightGain;
            const float grabTime = GetPhysOutVar(physOut, Scoring2, AirFinishedData).mGrabTime;
            if (totalHeightGain < 0.0f)
            {
                // Landed lower than the take-off: a drop.
                tricksBackEnd->SetDrop(-totalHeightGain);
            }
            trickCompleted_Height_Set = true;
            if (grabTime > 0.0f)
            {
                trickCompleted_AirGrabTime = grabTime;
                trickCompleted_AirGrabTime_Set = true;
            }
            tricksBackEnd->AirFinished();
        }

        const bool trickEnded = scoring2->GetTricksEnded().GetNumEntries() > 0;
        if (trickEnded)
        {
            trickCompleted_Score = GetPhysOutVar(physOut, Scoring2, TrickScore);
        }

        if (wipeoutInterruptedTrick)
        {
            tricksBackEnd->SetTrickLanded(BE::eTrickCompletionStatus_Wipeout);
            mScoringTweaks.RefreshTweaks();
        }
        else
        {
            if (newTrick)
            {
                tricksBackEnd->SetCurrentTrick(trickIndex);
                if (sequenceBegun)
                {
                    tricksBackEnd->SetNewCurrentSequenceID();
                }
            }

            if (isInAir)
            {
                // The first half turn of a spin with no trick shows as a trick of its own.
                if (!mbActiveSpin && trickInProgress_Spins != 0)
                {
                    mbActiveSpin = true;
                    tricksBackEnd->SetCurrentTrick(-1);
                }
                if (trickInProgress_BoardRolls_Set)
                {
                    tricksBackEnd->SetBoardRollCount(0);
                }
                if (trickInProgress_Spins_Set)
                {
                    tricksBackEnd->SetSkater180Count(trickInProgress_Spins);
                }
                if (trickInProgress_Flips_Set)
                {
                    tricksBackEnd->SetSkaterFlipCount(trickInProgress_Flips);
                }
            }

            if (trickEnded)
            {
                tricksBackEnd->SetTrickLanded(BE::eTrickCompletionStatus_Success);
                tricksBackEnd->IncrementScore(trickCompleted_Score);
            }

            if (sequenceCompleted)
            {
                const unsigned int finishedSequenceTrickCount = GetPhysOutVar(physOut, Scoring2, FinishedSequenceTrickCount);
                const unsigned int finishedSequenceTappedTrickCount = GetPhysOutVar(physOut, Scoring2, FinishedSequenceTappedTrickCount);
#line 429
                XCORE_ASSERT(finishedSequenceTrickCount >= finishedSequenceTappedTrickCount);
                tricksBackEnd->SetSequenceScore(GetPhysOutVar(physOut, Scoring2, FinishedSequenceScore), true);
                tricksBackEnd->NewSequenceEnded();
                mbActiveSpin = false;
                // Tapped tricks do not count.
                tricksBackEnd->SetTricksInSequence(finishedSequenceTrickCount - finishedSequenceTappedTrickCount);
            }

            if (trickEnded)
            {
                if (trickCompleted_ManualLength_Set)
                {
                    static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS))->RecordPersonalBests(BE::StatsBackEnd::ePersonalBests_Longest_Manual);
                }
                if (trickCompleted_GrindLength_Set)
                {
                    BE::StatsBackEnd *stats = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
                    stats->UpdateStats(BE::StatsBackEnd::eStatistic_Total_Grind_Distance, trickCompleted_GrindLength, false);
                    stats->RecordPersonalBests(BE::StatsBackEnd::ePersonalBests_Longest_Grind);
                }
                if (trickCompleted_PowerslideLength_Set)
                {
                    static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS))->RecordPersonalBests(BE::StatsBackEnd::ePersonalBests_Longest_Powerslide);
                }
                if (trickCompleted_Height_Set)
                {
                    static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS))->RecordPersonalBests(BE::StatsBackEnd::ePersonalBests_Highest_Launch);
                }
            }

            if (trickCompleted_AirGrabTime_Set)
            {
                statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Total_Air_Grab_Time, trickCompleted_AirGrabTime, false);
            }
        }

        DebugDraw(localSkater->GetPhysOut());

        const bool justReactivatedScoring = GetPhysOutVar(localSkater->GetPhysOut(), Scoring2, JustReactivatedScoring);
        const bool justWipedOut = GetPhysOutVar(localSkater->GetPhysOut(), Scoring2, JustWipedOut);
        const bool isWipeoutOver = GetPhysOutVar(localSkater->GetPhysOut(), Skeleton, IsWipeoutOver);

        if (justReactivatedScoring == true)
        {
            BE::eTrickStance stance = BE::eTrickStance_Switch;
            if (!GetPhysOutVar(physOut, Animation, IsRidingSwitch))
            {
                stance = BE::eTrickStance_Regular;
            }
            tricksBackEnd->SetCurrentStance(stance);
            tricksBackEnd->SetIsFakie(GetPhysOutVar(physOut, Animation, IsRidingFakie));
        }

        if (justWipedOut)
        {
            tricksBackEnd->SetWipedOut(justWipedOut);
        }

        if (isWipeoutOver && !tricksBackEnd->GetIsWipeoutOver())
        {
            static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS))->UpdateStats(BE::StatsBackEnd::eStatistic_Number_Of_Wipeouts, 1.0f, false);
            tricksBackEnd->SetIsWipeoutOver(true);
            tricksBackEnd->SetNumBonesBroken(GetPhysOutVar(localSkater->GetPhysOut(), Collision, SkeletonCollisionInfo).GetNumBrokenBones());

            // The medical bill only shows in single player, outside missions.
            const bool showMedicalBill = BE::MissionBackEndManager::IsMissionInactive() &&
                                         static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer;
            tricksBackEnd->SetShouldShowMedicalBill(showMedicalBill);
        }

        if (tricksBackEnd->GetIsWipeoutOver() == true)
        {
            tricksBackEnd->UpdateMedicalBill();
            tricksBackEnd->UpdateJackedOverlay();
            if (GetPhysOutVar(localSkater->GetPhysOut(), Filtered, FilteredPhysicsState) == FILTERED_PHYSICS_STATE_GROUND)
            {
                tricksBackEnd->SetIsWipeoutOver(false);
            }
        }

        if (justReactivatedScoring)
        {
            tricksBackEnd->SetReadyToScore(true);
        }
    }
}

} // namespace Physics
} // namespace Sk8
