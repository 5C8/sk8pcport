// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_MissionSystem: the physics output module that reports the skaters' scoring events
/// (wipeouts, finished grinds, airs, manuals, powerslides, tricks, sequences, points, broken bones,
/// line timer, pushes, pumps, teleports) to the challenge system.

#include "missionsystem.h"

#include "be/be.h"
#include "be/be_game.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/challengestatus.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgaircompleted.h"
#include "generated/eventsys/messages/cmsgbonesbroken.h"
#include "generated/eventsys/messages/cmsggrindcompleted.h"
#include "generated/eventsys/messages/cmsglinetimerexpired.h"
#include "generated/eventsys/messages/cmsglinetimerstarted.h"
#include "generated/eventsys/messages/cmsgmanualcompleted.h"
#include "generated/eventsys/messages/cmsgpointsawarded.h"
#include "generated/eventsys/messages/cmsgpowerslidecompleted.h"
#include "generated/eventsys/messages/cmsgsequencecomplete.h"
#include "generated/eventsys/messages/cmsgskaterautopumped.h"
#include "generated/eventsys/messages/cmsgskaterpushed.h"
#include "generated/eventsys/messages/cmsgskaterteleportcomplete.h"
#include "generated/eventsys/messages/cmsgtrickcomplete.h"
#include "generated/eventsys/messages/cmsgwipeout.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_intents.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_state.h"
#include "physics/skeleton/physicsskeletondata.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Physics {

/// Frames to wait after a cMsgSkaterPushed before the next one may be sent.
enum { kPushMessageDelayFrames = 60 };

/**
  \brief Constructs the module with no push pending and no broken bones remembered for any skater.
*/
// 0x82D56368
#line 45
PhysOutModule_MissionSystem::PhysOutModule_MissionSystem()
    : mPushMessageDelay(0), mPushAttemptsSinceLastMessage(0), mPushedLastFrame(false)
{
    for (int i = 0; i < 7; ++i)
    {
        mLastBonesBroken[i] = 0;
    }
}

/**
  \brief Hides the first trick of an air from the challenges in a single player SKATE challenge when it
         is a variation of the ollie (a fakie, switch or nollie ollie): the challenge sees no initial trick.
  \param scorableId  The air's initial trick.
  \return            eScorableID_INVALID for such a variation, else scorableId.
*/
// 0x82D563D0
#line 54
Sk8::Score::EScorableID FixupInitialAirScorableIdForChallenges(Sk8::Score::EScorableID scorableId)
{
    // Only the single player SKATE challenge counts ollies this way.
    const bool isSkateChallenge = BE::MissionBackEndManager::GetActiveMissionType() == Challenge::eChallengeTypes_SKATE;
    const bool isSinglePlayer = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer;
    if (isSkateChallenge && isSinglePlayer && Score::IsValidScorableID(scorableId))
    {
        const Score::EScorableID baseScorableId = Score::GetBaseScorableID(scorableId);
        const bool isOllieVariation = baseScorableId != scorableId && baseScorableId == Score::eScorableID_ollie;
        if (isOllieVariation)
        {
            return Score::eScorableID_INVALID;
        }
    }
    return scorableId;
}

/**
  \brief Sends the challenge system the scoring events of an actor's physics output of this update:
         wipeout, finished grind, air, manual and powerslide, each ended trick, line timer expiry,
         completed sequence, banked points, a change of the number of broken bones and a started line
         timer.
  \param actor             The skater.
  \param mLastBonesBroken  The number of broken bones last reported for this skater; updated.
*/
// 0x82D69F90
#line 83
void GenerateScoringMessages(const Sk8::Actor *actor, int &mLastBonesBroken)
{
    const PhysOut *physOut = actor->GetPhysOut();

    if (GetPhysOutVar(physOut, Scoring2, JustWipedOut))
    {
        cMsgWipeout wipeout(actor->GetPlayerID());

        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(wipeout);
    }

    if (GetPhysOutVar(physOut, Scoring2, JustFinishedGrind))
    {
        // The finished grind's length; the skater cannot have wiped out on a finished grind.
        cMsgGrindCompleted grindCompleteMsg(actor->GetPlayerID(), 0, GetPhysOutVar(physOut, Scoring2, FinishedGrindLength));
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(grindCompleteMsg);
    }

    if (GetPhysOutVar(physOut, Scoring2, AirFinished))
    {
        // Whether the air ended in a wipeout, and its first trick (see
        // FixupInitialAirScorableIdForChallenges).
        const Score::AirPeriodData &airData = GetPhysOutVar(physOut, Scoring2, AirFinishedData);
        const int wipedOut = airData.mWipedOut ? 1 : 0;
        const Score::EScorableID initialScorableId = airData.mInitialTrick.GetTrickScoringSettings().GetScorableID();
        cMsgAirCompleted airCompleteMsg(actor->GetPlayerID(), wipedOut, FixupInitialAirScorableIdForChallenges(initialScorableId));
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(airCompleteMsg);
    }

    if (GetPhysOutVar(physOut, Scoring2, JustFinishedManual))
    {
        // The PDB names this message and the powerslide one airCompleteMsg as well.
        cMsgManualCompleted airCompleteMsg(actor->GetPlayerID(), 0, GetPhysOutVar(physOut, Scoring2, FinishedManualLength));
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(airCompleteMsg);
    }

    if (GetPhysOutVar(physOut, Scoring2, JustFinishedPowerslide))
    {
        cMsgPowerslideCompleted airCompleteMsg(actor->GetPlayerID(), 0, GetPhysOutVar(physOut, Scoring2, FinishedPowerslideLength));
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(airCompleteMsg);
    }

    // Each trick that ended this update, except tap tricks.
    const Sk8::Quicklist<Score::Scorable, 4> &tricksEnded = GetPhysOutVar(physOut, Scoring2, TricksEnded);
    for (int i = 0; i < tricksEnded.GetNumEntries(); ++i)
    {
        const Score::Scorable &trick = tricksEnded.GetByIndex(i);
        if (trick.GetTrickScoringSettings().IsValid() && !trick.WasATapTrick())
        {
            Util::FastString<36> trickName(trick.GetTrickScoringSettings().GetTrickName());
            // The trick counts as reversed when it started switched in regular stance, or not
            // switched in goofy stance.
            const int trickScore = static_cast<int>(trick.GetScore());
            bool startedSwitched = trick.StartedSwitched();
            if (!GetPhysOutVar(physOut, Animation, IsRegularStance))
            {
                startedSwitched = !startedSwitched;
            }
            const int trickReversed = startedSwitched ? 1 : 0;
            cMsgTrickComplete trickComplete(trickName, trick.GetTrickIndex(), trick.GetTrickScoringSettings().GetTrickType(), actor->GetPlayerID(), trickScore, trickReversed, i);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(trickComplete);
        }
    }

    if (GetPhysOutVar(physOut, Scoring2, LineTimerFinished))
    {
        cMsgLineTimerExpired lineTimerExpired(actor->GetPlayerID());
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(lineTimerExpired);
    }

    if (GetPhysOutVar(physOut, Scoring2, SequenceCompleted))
    {
        // The sequence counts as wiped out when a wipeout interrupted its trick or just happened.
        const unsigned int sequenceScore = GetPhysOutVar(physOut, Scoring2, FinishedSequenceScore);
        const unsigned int startVisualGameTick = GetPhysOutVar(physOut, Scoring2, FinishedSequenceStartVisualGameTick);
        const unsigned int replayStartFrameNumber = GetPhysOutVar(physOut, Scoring2, FinishedSequenceReplayStartFrameNumber);
        const unsigned int trickCount = GetPhysOutVar(physOut, Scoring2, FinishedSequenceTrickCount);
        const unsigned int storedTrickCount = GetPhysOutVar(physOut, Scoring2, FinishedSequenceStoredTrickCount);
        const bool wipedOut = GetPhysOutVar(physOut, Scoring2, WipeoutInterruptedTrick) || GetPhysOutVar(physOut, Scoring2, JustWipedOut);
        cMsgSequenceComplete sequenceComplete(actor->GetPlayerID(), sequenceScore, startVisualGameTick, replayStartFrameNumber, trickCount, storedTrickCount, wipedOut, GetPhysOutVar(physOut, Scoring2, FinishedSequenceStartSimGameTick));
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(sequenceComplete);
    }

    const int bankedPointChange = GetPhysOutVar(physOut, Scoring2, BankedPointChangeThisFrame);
    if (bankedPointChange > 0)
    {
        cMsgPointsAwarded pointsRewardedMsg(actor->GetPlayerID(), bankedPointChange);
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(pointsRewardedMsg);
    }

    // Count the broken bones.
    const SkeletonCollisionInfo info = GetPhysOutVar(actor->GetPhysOut(), Collision, SkeletonCollisionInfo);
    int brokenBoneCount = 0;
    for (SkeletonData::PartIndex index = SkeletonData::FIRST_PART_INDEX; index < SkeletonData::NUM_PART_INDEX; ++index)
    {
        if (info.GetPartDamageLevel(index) == eDAMAGELEVEL_BROKEN)
            ++brokenBoneCount;
    }

    // Report a change: a new count of broken bones, or none left broken.
    if (mLastBonesBroken != brokenBoneCount)
    {
        if (brokenBoneCount > 0)
        {
            cMsgBonesBroken brokenBones(actor->GetPlayerID(), brokenBoneCount);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(brokenBones);
        }
        else if (mLastBonesBroken > 0)
        {
            cMsgBonesBroken brokenBones(actor->GetPlayerID(), brokenBoneCount);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(brokenBones);
        }
        mLastBonesBroken = brokenBoneCount;
    }

    if (GetPhysOutVar(physOut, Scoring2, JustStartedLineTimer))
    {
        cMsgLineTimerStarted lineTimerStarted(actor->GetPlayerID());
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(lineTimerStarted);
    }
}

/**
  \brief For each skater in the update mask: for the local skater, counts push attempts and reports them
         in a cMsgSkaterPushed when the board is pushed (at most every kPushMessageDelayFrames frames)
         and reports a new auto pump; then sends the skater's scoring messages (GenerateScoringMessages)
         and reports a finished teleport.
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D6B9F0
#line 258
void PhysOutModule_MissionSystem::Update(Sk8::SimulationFlags updateMask)
{
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    for (unsigned int i = 0; i < skaterManager.GetCount(); ++i)
    {
        const Actor *actor = skaterManager.GetActor(i);
        if (actor->GetFlags() & updateMask)
        {
            const PhysOut *physOut = actor->GetPhysOut();
            if (skaterManager.GetLocal() == actor)
            {
                // A push attempt is the start of a push intent.
                if (GetPhysOutVar(physOut, Intents, IsPushing))
                {
                    if (!mPushedLastFrame)
                    {
                        ++mPushAttemptsSinceLastMessage;
                    }
                    mPushedLastFrame = true;
                }
                else
                {
                    mPushedLastFrame = false;
                }

                if (mPushMessageDelay == 0 && GetPhysOutVar(physOut, SkateboardMotion, IsPhysicallyPushing))
                {
                    mPushMessageDelay = kPushMessageDelayFrames;
                    cMsgSkaterPushed skaterPushed(actor->GetPlayerID(), mPushAttemptsSinceLastMessage);
                    TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(skaterPushed);
                    mPushAttemptsSinceLastMessage = 0;
                }

                int pushMessageDelay = mPushMessageDelay - 1;
                if (pushMessageDelay < 0)
                {
                    pushMessageDelay = 0;
                }
                mPushMessageDelay = pushMessageDelay;

                if (GetPhysOutVar(physOut, Intents, IsNewAutoPump))
                {
                    cMsgSkaterAutoPumped skaterAutoPumped(actor->GetPlayerID());
                    TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(skaterAutoPumped);
                }
            }

            GenerateScoringMessages(actor, mLastBonesBroken[actor->GetPlayerID()]);

            if (GetPhysOutVar(physOut, State, IsTeleportFinished))
            {
                cMsgSkaterTeleportComplete teleportComplete(actor->GetPlayerID());
                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(teleportComplete);
            }
        }
    }
}

} // namespace Physics
} // namespace Sk8
