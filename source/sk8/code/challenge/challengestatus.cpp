// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeStatus: the running challenge's status. Sets up the skaters (online
/// peers, or the local player and spawned AI opponents) and the race course (way points from the
/// start line over the check points to the finish line), tracks race times, laps, estimated
/// finishing times and rankings, shows the next race gates and their minimap icons, and
/// SkaterInfo's per-skater challenge start and stop.
/// Asserts and prints pass __LINE__: functions and those statements sit on their shipped lines
/// (a #line directive where the shipped file had no room for the comments; laid out by
/// Rewrite\_tests\game89_layout.py).

#include "challengestatus.h"

#include "locationmanager.h"
#include "progressionmanager.h"
#include "sk8challengesystem.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/aiskatermanager.h"
#include "ai/skater/behaviors/custombehavior.h"
#include "ai/skater/behaviors/racebehavior.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/map/be_mapmanager.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_spotracemission.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"
#include "EASTL/sort.h"
#include "EASTL/vector.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgloadingcomplete.h"
#include "net/NetUtil.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_state.h"
#include "scaffold/core/math/euler.h"
#include "sim/sim.h"
#include "pegasus/cmodeldata.h"
#include "trigger/triggervolumemanager.h"
#include "trigger/triggervolumeutils.h"

/// The speed (m/s) a racer is assumed to cover the rest of the course at (Update's estimated times).
static const float STD_SPLIT_SPPED = 9.0f;
/// How often (s) updatePassingMonitor checks the racers.
static const float PASSING_MONITOR_DELAY_TIME = 0.100000001f;
/// Squared distance (m^2) of a nearby racer (no code reads it).
static const float PASSING_MONITOR_NEARBY_DISTANCE_SQR = 256.0f;
/// Squared distance (m^2) beyond which another racer is too far away to be passing the local one.
static float PASSING_MONITOR_VISIBLE_DISTANCE_SQR = 256.0f;
/// Squared distance (m^2) under which another racer is close to the local one.
static const float PASSING_MONITOR_CLOSE_DISTANCE_SQR = 25.0f;
/// Squared distance (m^2) beyond which a close racer has dropped back or pulled away.
static const float PASSING_MONITOR_AHEADORBEHIND_DISTANCE_SQR = 100.0f;

namespace Sk8 {
namespace Challenge {

cChallengeStatus *SkaterInfo::status;

} // namespace Challenge

#line 33
static cVarBoolRef kShowCheckPointTrigger("Challenge_TriggerVolumes", "kShowCheckPointTrigger", "Show all active CheckPoint", false, NULL);
static cVarBoolRef kSetNumOfOpponents("Challenge_Status", "kSetNumOfOpponents", "Set Number of Opponents", false, NULL);
static cVarIntRef kNumOfOpponents("Challenge_Status", "kNumOfOpponents", "Number of Opponents [0-7]", 3, 0, 7, NULL);
static cVarBoolRef kEnableMinimapRaceGate("Challenge_Status", "kEnableMinimapRaceGate", "Show Race Gate on Minimap", true, NULL);
static cVarBoolRef kShowGateTime("Challenge_Status", "kShowGateTime", "Show Gate Time", false, NULL);

namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;
typedef SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> > AISkaterManagerSingleton;

/// The capacity of cChallengeStatus::mWayPoint.
static const unsigned int MAXWAYPOINTS_COUNT = 40;
/// The capacity of cChallengeStatus::mVisibleGates: the next race gates shown.
static const unsigned int MAXVISIBLEGATES_COUNT = 5;

/**
  \brief Orders player indices by score: valid, connected skaters first, higher scores first.
  \param idx1  The first player index.
  \param idx2  The second player index.
  \return      True when idx1 ranks before idx2.
*/
// 0x829C0000
#line 50
bool SortByScore::operator()(const int idx1, const int idx2) const
{
    if (idx1 == idx2)
        return false;

    cChallengeStatus &status = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus();
    SkaterInfo &skater1 = status.GetSkaterInfo(idx1);
    SkaterInfo &skater2 = status.GetSkaterInfo(idx2);

    if (!skater1.GetIsValid())
        return false;
    if (!skater2.GetIsValid())
        return true;
    if (skater2.GetIsDisconnected())
        return true;
    if (skater1.GetIsDisconnected())
        return false;

    return skater1.GetScore() > skater2.GetScore();
}
















































/**
  \brief Orders player indices by race time: valid skaters first, then those still racing or
         finished before those out of the race (did not finish, disqualified, disconnected); a
         finished skater's time is his race time, a racing one's the challenge time plus his
         estimated time to the finish.
  \param idx1  The first player index.
  \param idx2  The second player index.
  \return      True when idx1 ranks before idx2.
*/
// 0x829C0150
bool SortByRaceTime::operator()(const int idx1, const int idx2) const
{
    if (idx1 == idx2)
        return false;

    cChallengeStatus &status = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus();
    SkaterInfo &skater1 = status.GetSkaterInfo(idx1);
    SkaterInfo &skater2 = status.GetSkaterInfo(idx2);

    if (!skater1.GetIsValid())
        return false;
    if (!skater2.GetIsValid())
        return true;

    if (skater1.GetIsDNF() || skater1.GetIsDQF() || skater1.GetIsDisconnected())
    {
        // Both out of the race: by the time they had (larger first).
        if (skater2.GetIsDNF() || skater2.GetIsDQF() || skater2.GetIsDisconnected())
            return skater1.GetChallengeTime() > skater2.GetChallengeTime();
        return false;
    }
    if (skater2.GetIsDNF() || skater2.GetIsDQF() || skater2.GetIsDisconnected())
        return true;

    const float time1 = skater1.GetIsFinished() ? skater1.GetChallengeTime() : status.GetChallengeTime() + skater1.GetEstimatedTimeToFinish();
    const float time2 = skater2.GetIsFinished() ? skater2.GetChallengeTime() : status.GetChallengeTime() + skater2.GetEstimatedTimeToFinish();
    return time1 < time2;
}













/**
  \brief Creates an empty status: no skaters, no way points, no timers, not initialized.
*/
// 0x829C03B8
cChallengeStatus::cChallengeStatus()
    : mTurnBased(false),
      mNumSkater(0),
      mRankingDF(true),
      mRaceLength(0.0f),
      mNumLaps(0),
      mMasterTimerID(-1),
      mExpiringTimerID(-1),
      mPlayMode(kPlayMode_Invalid),
      mNumWayPoints(0),
      mLocalPlayerID(0),
      mInitialized(false),
      mIsRaceChallenge(false),
      mCurrentRound(0),
      mNumVisibleGates(0),
      mPassingMonitorTimer(0.0f),
      mLastGateTimeBonus(0.0f),
      mTimeManager(NULL),
      mGameInfo(NULL)
{
    ResetData();
}






/**
  \brief Clears the skaters, rankings, way points and race data (the master timer is kept).
*/
// 0x829B9FC0
void cChallengeStatus::ResetData()
{
    mTurnBased = false;
    mNumSkater = 0;
    for (int i = 0; i < PLAYER_COUNT; ++i)
    {
        mSkaterRanks[i] = 0;
        mSkaterInfo[i].InitData();
    }

    mRaceLength = 0.0f;
    mRankingDF = true;
    mExpiringTimerID = -1;
    mPlayMode = kPlayMode_Invalid;
    mNumLaps = 0;
    mNumWayPoints = 0;
    for (int i = 0; i < (int)MAXWAYPOINTS_COUNT; ++i)
        mWayPoint[i].InitData();

    mPassingMonitorTimer = 0.0f;
    mLocalPlayerID = 0;
    mLastGateTimeBonus = 0.0f;
    mIsRaceChallenge = false;
    mCurrentRound = 0;
    mNumVisibleGates = 0;
}

/**
  \brief The key of the game's current challenge (the game info's).
  \return  The challenge's collection key.
*/
// 0x829B3A20
#line 234
unsigned __int64 cChallengeStatus::GetChallengeKey() const
{
    return mGameInfo->challengeKey;
}

/**
  \brief The running main challenge.
  \return  The activity manager's main challenge, NULL when none runs.
*/
// 0x829C06F0
#line 239
ChallengeRuntime::cActivity *cChallengeStatus::GetChallengeActivity() const
{
    return SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
}

/**
  \brief Sets up the main challenge: its race flag and mission type, the active start location,
         the skaters (the online peers, or the local player and the AI opponents spawned for him)
         and, for races, the course, the AI paths and the skater observer.
*/
// 0x829DCC70
#line 244
void cChallengeStatus::SetupChallenge()
{
    mNumSkater = 0;

    ChallengeRuntime::cActivity *activity = GetChallengeActivity();
    if (activity == NULL)
    {


        XCORE_SPAM("A online or party play challenge is triggered as local mission! Sent the debug output to challenge SEs!\n");
        XCORE_ASSERT_MSG(false, "challenge is null!\n");
        return;
    }

    mIsRaceChallenge = activity->ChallengeType() == eChallengeTypes_DeathRace
        || activity->ChallengeType() == eChallengeTypes_Point2PointRace
        || activity->ChallengeType() == eChallengeTypes_SpotRace;
    BE::MissionBackEndManager::SetActiveMissionType(activity->ChallengeType());

    // The challenge starts at its start location, else at its location.
    cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();
    const char *startLocation = activity->StartLocation().LocationName;
    if (startLocation == NULL || startLocation[0] == '\0' || startLocation[0] == ' ')
        startLocation = activity->Location().LocationName;
    locationManager.SetActiveLocation(startLocation, false);

    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    if (SimulationSingleton::Get().IsNetworkGame())
    {
        // Online: one skater per connected peer.
        for (int i = 0; i < Net::MAX_GAME_PLAYERS; ++i)
        {
            SkaterInfo &skater = mSkaterInfo[i];
            if (players->GetPlayerPeerID(i) != -1)
            {
                skater.mPlayerIndex = i;
                skater.mValidSkater = true;
                rw::core::stdc::Snprintf(skater.mNameBuf, 255, "%s", Net::GetPeerName(players->GetPlayerPeerID(i)));
                mSkaterRanks[mNumSkater] = mNumSkater;
                ++mNumSkater;
            }
            else
            {
                skater.mPlayerIndex = -1;
                skater.mValidSkater = false;
            }
        }
        mLocalPlayerID = ChallengeOnlineManager::GetLocalPlayerIndex();
    }
    else
    {
        // Offline: the local player plus the challenge's AI opponents in the next player slots.
        mLocalPlayerID = SimulationSingleton::Get().GetSkaterManager().GetLocalSimIndex();

        ChallengeAIManager &aiManager = SimulationSingleton::Get().GetChallengeSys().GetAIManager();
        aiManager.SelectCharacters(GetChallengeActivity(), false);

        int numOpponents = activity->Num_Competitors();
        if (kSetNumOfOpponents)
            numOpponents = kNumOfOpponents;

        for (int i = 0; i < numOpponents; ++i)
        {
            const int aiID = (i + mLocalPlayerID + 1) % Net::MAX_GAME_PLAYERS;









            XCORE_ASSERT(aiID != this->mLocalPlayerID);
            AISkaterManagerSingleton::Get().SpawnAISkater(locationManager.GetSpawnLocation(aiID), aiID, AI::AC_CHALLENGE, aiManager.GetCharacterProfile(aiID), Schema::eMarqueeRecipe_None);
        }

        for (int i = 0; i < Net::MAX_GAME_PLAYERS; ++i)
        {
            SkaterInfo &skater = mSkaterInfo[i];
            if (players->GetPlayerType(i) != BE::PT_None)
            {
                skater.mPlayerIndex = i;
                skater.mValidSkater = true;
                mSkaterRanks[mNumSkater] = mNumSkater;
                ++mNumSkater;
            }
            else
            {
                skater.mPlayerIndex = -1;
                skater.mValidSkater = false;
            }
        }
    }

    if (mIsRaceChallenge)
    {
        // The course: the start line, the check points and the finish line (a looping race
        // starts and finishes on its start line) with their distances from the start.
        mNumLaps = 1;
        const bool isLooping = activity->IsLooping();
        if (isLooping)
            mNumLaps = activity->NumLaps();

        float distance = 0.0f;
        const unsigned __int64 startLineID = activity->StartLine().VolumeID;
        const unsigned __int64 finishLineID = isLooping ? activity->StartLine().VolumeID : activity->FinishLine().VolumeID;
        const unsigned int numCheckPoints = activity->Num_CheckPoints();

        ClearWayPoints();
        AddWayPoint(startLineID, isLooping ? WayPoint::kWayPointType_StartAndFinishLine : WayPoint::kWayPointType_StartLine, 0.0f);

        for (unsigned int i = 0; i < numCheckPoints; ++i)
        {
            const unsigned __int64 checkPointID = activity->CheckPoints(i).VolumeID;
            if (i == 0)
            {
                if (startLineID != 0)
                    distance += DistBetweenTR(startLineID, checkPointID);
            }
            else
            {
                distance += DistBetweenTR(activity->CheckPoints(i - 1).VolumeID, checkPointID);
            }
            AddWayPoint(checkPointID, WayPoint::kWayPointType_CheckPoint, distance);

            if (i + 1 >= numCheckPoints && checkPointID != 0 && finishLineID != 0)
                distance += DistBetweenTR(checkPointID, finishLineID);
        }

        mLapLength = distance;
        if (isLooping)
        {
            // The start line is also the finish line, a full lap from the start.
            mWayPoint[0].SetDistToStart(distance);
            mRaceLength = mNumLaps * distance;
        }
        else
        {
            mRaceLength = distance;
            AddWayPoint(finishLineID, WayPoint::kWayPointType_FinishLine, distance);
        }

        if (mIsRaceChallenge && !SimulationSingleton::Get().IsNetworkGame())
            SimulationSingleton::Get().GetChallengeSys().GetAIManager().LoadPaths(GetChallengeActivity(), false);

        // ActorObserver sends the loading complete message once every AI skater exists.
        SimulationSingleton::Get().GetSkaterManager().AddObserver(this);
        players->PreparePlayersForChallenge();
    }
}






















/**
  \brief Ends the challenge: clears the progress, removes the AI opponents, their race paths, the
         way points and the skaters.
*/
// 0x829CFF30
void cChallengeStatus::PurgeChallenge()
{
    ResetProgress();

    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    AI::AISkaterManager &aiSkaterManager = AISkaterManagerSingleton::Get();
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; ++i)
    {
        if (players->GetPlayerType(i) == BE::PT_AI_Challenge)
            aiSkaterManager.UnspawnAISkater(i);
    }

    if (mIsRaceChallenge && !SimulationSingleton::Get().IsNetworkGame())
        SimulationSingleton::Get().GetChallengeSys().GetAIManager().UnloadPaths();

    ClearWayPoints();
    ClearSkaters();
}







/**
  \brief Removes the way points, the race gate indicators and the challenge's map icons.
*/
// 0x829CBDC8
void cChallengeStatus::ClearWayPoints()
{
    cVisualIndicatorManager &visualIndicatorManager = SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager();
    if (mIsRaceChallenge)
    {
        visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_SpotFinish);
        visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_RaceFinish);
        visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_SpotNextGates);
        visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_RaceNextGate);
        visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_SpotGates);
        visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_RaceGates);
    }

    for (int i = 0; i < mNumWayPoints; ++i)
        mWayPoint[i].InitData();
    mNumWayPoints = 0;

    static_cast<BE::MapBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MAP))->RemoveAllChallengeIcon(GetChallengeActivity());
}

/**
  \brief Appends a way point to the course.
  \param triggerID     The trigger volume that marks it.
  \param waypointType  Check point, start or finish line.
  \param distToStart   Its distance from the start along the course.
*/
// 0x829B3A30
#line 476
void cChallengeStatus::AddWayPoint(unsigned __int64 triggerID, WayPoint::eWayPointType waypointType, float distToStart)
{
    XCORE_ASSERT(this->mNumWayPoints < (int)MAXWAYPOINTS_COUNT);
    mWayPoint[mNumWayPoints].SetTriggerID(triggerID);
    mWayPoint[mNumWayPoints].SetType(waypointType);
    mWayPoint[mNumWayPoints].SetDistToStart(distToStart);
    mWayPoint[mNumWayPoints].SetState(WayPoint::kWayPointState_Invalid);
    ++mNumWayPoints;
}

















/**
  \brief Restarts the challenge's progress: way point states, visible gates, rankings, the skaters'
         times and scores, the master timer (reset and paused), the round and the AI behaviors.
*/
// 0x829C6D40
void cChallengeStatus::ResetProgress()
{
    for (int i = 0; i < mNumWayPoints; ++i)
        mWayPoint[i].ResetState();

    mNumVisibleGates = 0;
    for (int i = 0; i < (int)MAXVISIBLEGATES_COUNT; ++i)
    {
        mVisibleGates[i].IsFinishLine = false;
        mVisibleGates[i].TriggerInstance = NULL;
    }

    for (int i = 0; i < mNumSkater; ++i)
    {
        mSkaterRanks[i] = i;
        mSkaterInfo[i].ResetChallengeProgress();
        mSkaterInfo[i].SetRanking(i);
    }

    mTimeManager->ResetCountupTimer(mMasterTimerID, 0.0f);
    mTimeManager->PauseCountupTimer(mMasterTimerID);
    mLastGateTimeBonus = 0.0f;
    mCurrentRound = 1;
    mExpiringTimerID = -1;
    ClearAllAIBehavior();
}


/**
  \brief Adds an online player as a skater, when the player has a peer.
  \param playerIndex  The player index.
*/
// 0x829B3B50
void cChallengeStatus::AddSkater(int playerIndex)
{
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    XCORE_ASSERT(playerIndex < Net::MAX_GAME_PLAYERS);
    if (players->GetPlayerPeerID(playerIndex) != -1)
    {
        SkaterInfo &skater = mSkaterInfo[playerIndex];
        skater.mPlayerIndex = playerIndex;
        skater.mValidSkater = true;
        ++mNumSkater;
    }
}

/**
  \brief Removes all skaters.
*/
// 0x829BA120
#line 554
void cChallengeStatus::ClearSkaters()
{
    for (int i = 0; i < mNumSkater; ++i)
        mSkaterInfo[i].InitData();
    mNumSkater = 0;
}

/**
  \brief Sets a skater's score; in a spot race, the local player's objective then shows the points
         still missing at the current spot.
  \param playerIndex  The player index.
  \param score        The score.
*/
// 0x829C07B8
#line 564
void cChallengeStatus::SetSkaterScore(int playerIndex, int score)
{
    XCORE_ASSERT(playerIndex < Net::MAX_GAME_PLAYERS && playerIndex > -1);
    XCORE_ASSERT(this->GetChallengeActivity() != NULL);
    ChallengeRuntime::cActivity *activity = GetChallengeActivity();

    SkaterInfo &skater = mSkaterInfo[playerIndex];
    skater.SetScore(score);

    if (playerIndex == mLocalPlayerID && activity->ChallengeType() == eChallengeTypes_SpotRace)
    {
        // The spot the skater is at is the one before his next way point.
        const int spotIndex = skater.GetNextWayPoint() - 1;
        if (spotIndex > -1)
        {
            const int pointsMissing = GetChallengeActivity()->SpotSeqRequiredPoints(spotIndex) - score;
            if (pointsMissing > 0)
                BE::MissionBackEndManager::GetSpotRaceMission()->SetObjective(Score::eTrickTypeNone, pointsMissing);
        }
    }
}

/**
  \brief A skater was created (skater observer).
  \param actor  The skater.
*/
// 0x829CBFA8
#line 585
void cChallengeStatus::OnSkaterCreated(const Sk8::Actor *actor)
{
    ActorObserver(actor);
}

/**
  \brief Once every AI opponent of the challenge has been spawned, stops observing the skaters and
         tells the challenge system that loading is complete.
  \param actor  The skater created.
*/
// 0x829C6F20
#line 593
void cChallengeStatus::ActorObserver(const Sk8::Actor *actor)
{
    bool aiSkaterMissing = false;
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    for (int i = 0; i < mNumSkater; ++i)
    {
        if (players->GetPlayerType(i) == BE::PT_AI_Challenge && skaterManager.FindByIndex(i) == NULL)
        {
            aiSkaterMissing = true;
            break;
        }
    }

    if (!aiSkaterMissing)
    {
        SimulationSingleton::Get().GetSkaterManager().RmvObserver(this);

        cMsgLoadingComplete msg;
        SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
    }
}








/**
  \brief Gives a skater his race behavior (does nothing in this build).
  \param actor  The skater.
*/
// 0x829B3BF0
void cChallengeStatus::SetRaceBehavior(Sk8::Actor *actor)
{
}







/**
  \brief Clears the behaviors of the skaters' AI controllers.
*/
// 0x829C0940
void cChallengeStatus::ClearAllAIBehavior()
{
    for (int i = 0; i < mNumSkater; ++i)
    {
        Actor *actor = SimulationSingleton::Get().GetSkaterManager().FindByIndex(mSkaterInfo[i].GetPlayerIndex());
        if (actor != NULL && actor->GetAIController() != NULL)
            actor->GetAIController()->ClearBehavior();
    }
}


/**
  \brief Stops a skater in a race (an AI stop move; the local player is put under AI control for
         it) or lets him go again (back to player control for a human).
  \param actor  The skater.
  \param onoff  True to stop him, false to release him.
*/
// 0x829BA210
void cChallengeStatus::ForceSkaterStop(Sk8::Actor *actor, bool onoff)
{
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

    XCORE_ASSERT_MSG(actor != NULL, "actor is null!\n");
    if (!mIsRaceChallenge)
        return;

    if (onoff)
    {
        if (actor->GetAIController() == NULL && actor->GetPlayerID() == mLocalPlayerID)
            ForceAIControlPlayer(actor, true);
        if (actor->GetAIController() != NULL)
            static_cast<AI::CustomBehavior *>(actor->GetAIController()->SetBehavior<AI::CustomBehavior>())->PushMove<AI::StopMove>();
    }
    else if (actor->GetAIController() != NULL)
    {
        static_cast<AI::CustomBehavior *>(actor->GetAIController()->SetBehavior<AI::CustomBehavior>())->PopMove();
        if (players->GetPlayerType(actor->GetPlayerID()) == BE::PT_Human)
            ForceAIControlPlayer(actor, false);
    }
}









/**
  \brief Stops or releases a skater by player index.
  \param playerIndex  The player index.
  \param onoff        True to stop him, false to release him.
*/
// 0x829C0A48
void cChallengeStatus::ForceSkaterStop(int playerIndex, bool onoff)
{
    ForceSkaterStop(SimulationSingleton::Get().GetSkaterManager().FindByIndex(playerIndex), onoff);
}

/**
  \brief Puts a skater under AI control in a race (an AI player controller) or back under player
         control.
  \param actor  The skater.
  \param onoff  True for AI control, false for player control.
*/
// 0x829B3BF8
#line 706
void cChallengeStatus::ForceAIControlPlayer(Sk8::Actor *actor, bool onoff)
{
    XCORE_ASSERT_MSG(actor != NULL, "actor is null!\n");
    if (onoff)
    {
        if (mIsRaceChallenge && actor->GetAIController() == NULL)
            actor->CreateAiController(AI::AC_PLAYER, NULL);
    }
    else if (mIsRaceChallenge && actor->GetAIController() != NULL)
    {
        actor->DestroyAiController();
    }
}









/**
  \brief Sorts the skaters into their rankings (by race time in races, else by score) when they
         changed; own the spot challenges push the scores and ranks to the players back end.
*/
// 0x829DD720
void cChallengeStatus::CalculateRankings()
{
    if (mNumSkater > 0 && mRankingDF)
    {
        if (mIsRaceChallenge)
            eastl::quick_sort(mSkaterRanks, mSkaterRanks + mNumSkater, SortByRaceTime());
        else
            eastl::quick_sort(mSkaterRanks, mSkaterRanks + mNumSkater, SortByScore());

        for (int rank = 0; rank < mNumSkater; ++rank)
            GetSkaterInfoByRank(rank).SetRanking(rank);

        if (GetChallengeActivity()->ChallengeType() == eChallengeTypes_OwnTheSpot)
            PushPlayerDataToBE();

        mRankingDF = false;
    }
}

/// Debug names of the trick types (TrickTypeToString).
static const char *sTrickTypeNames[] =
{
    "eTrickTypeNone",
    "eTrickTypeAir",
    "eTrickTypeFlip",
    "eTrickTypeGap",
    "eTrickTypeGrab",
    "eTrickTypeGrind",
    "eTrickTypeInvert",
    "eTrickTypeLip",
    "eTrickTypeManual",
    "eTrickTypeSlide",
    "eTrickTypeSpin",
    "eTrickTypeRevert",
    "eTrickTypeMax",
};

/**
  \brief The debug name of a trick type.
  \param trickType  The trick type.
  \return           Its enumerator's name, "Undefined" when out of range.
*/
// 0x829B3CC0
#line 765
const char *TrickTypeToString(Sk8::Score::ETrickType trickType)
{
    if ((unsigned int)trickType <= Score::eTrickTypeMax)
        return sTrickTypeNames[trickType];
    return "Undefined";
}







/**
  \brief Per frame: draws the way points when asked (kShowCheckPointTrigger); in a running race,
         updates every racer's distance to his next way point, lap time and estimated time to the
         finish, the rankings, the split times to the leader and the passing speech; other
         challenges only update the rankings.
  \param dT  The frame time.
*/
// 0x829DD898
void cChallengeStatus::Update(float dT)
{
    Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Always);

    if (kShowCheckPointTrigger)
    {
        char buffer[128] = { 0 };
        ChallengeRuntime::cActivity *activity = GetChallengeActivity();
        for (int i = 0; i < mNumWayPoints; ++i)
        {
            rw::core::stdc::Sprintf(buffer, "");

            // The first target shows its spot's trick or required points in a spot race.
            xcore::tRGBA colour = xcore::tRGBA::kPurple;
            switch (mWayPoint[i].GetState())
            {
            case WayPoint::kWayPointState_FirstTarget:
                if (activity->ChallengeType() == eChallengeTypes_SpotRace)
                {
                    const int spotIndex = i - 1;
                    if (spotIndex > -1 && spotIndex < (int)activity->Num_SpotTrickTypes())
                    {
                        const Score::ETrickType trickType = activity->SpotTrickTypes(spotIndex);
                        const int requiredPoints = activity->SpotSeqRequiredPoints(spotIndex);
                        if (requiredPoints > 0)
                            rw::core::stdc::Sprintf(buffer, "%d Points", requiredPoints);
                        else
                            rw::core::stdc::Sprintf(buffer, "%s", Challenge::TrickTypeToString(trickType));
                    }
                }
                colour = xcore::tRGBA::kBlue;
                break;
            case WayPoint::kWayPointState_SecondTarget:
                colour = xcore::tRGBA::kGreen;
                break;
            case WayPoint::kWayPointState_Active:
                colour = xcore::tRGBA::kYellow;
                break;
            case WayPoint::kWayPointState_Inactive:
                colour = xcore::tRGBA::kGray;
                break;
            }
            colour.Alpha() = 0.5f;

            DebugDrawWayPoint(mWayPoint[i].GetTriggerID(), colour, buffer[0] != '\0' ? buffer : NULL);
        }
    }

    if (mPlayMode == kPlayMode_Challenging)
    {
        if (mIsRaceChallenge)
        {
            const float challengeTime = GetChallengeTime();
            if (challengeTime > 0.001f)
            {
                const SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
                for (int i = 0; i < mNumSkater; ++i)
                {
                    SkaterInfo &skater = mSkaterInfo[i];
                    if (!skater.GetIsInChallenge() || skater.GetIsFinished() || skater.GetIsDNF() || skater.GetIsDQF() || skater.GetIsDisconnected())
                        continue;

                    // Course distance at the skater's next way point, then the straight distance to it.
                    const WayPoint &nextWayPoint = mWayPoint[skater.GetNextWayPoint()];
                    const float distanceAtNextWayPoint = skater.GetLapsCompleted() * mLapLength + nextWayPoint.GetDistToStart();
                    const Actor *actor = skaterManager.FindByIndex(i);
                    if (actor != NULL)
                    {
                        const rw::math::vpu::Vector3 deckPosition = actor->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();
                        const pegasus::tTriggerInstance *trigger = SimulationSingleton::Get().GetTriggerVolumeManager().GetTriggerInstanceFromLocalAssetID(mWayPoint[skater.GetNextWayPoint()].GetTriggerID());
                        if (trigger != NULL)
                            skater.mDistanceToNWP = rw::math::vpu::Magnitude(deckPosition - (rw::math::vpu::GetXYZ(trigger->m_BBox.m_Min) + rw::math::vpu::GetXYZ(trigger->m_BBox.m_Max)) / 2.0f);
                    }

                    // The rest of the course at the standard split speed, plus the penalties.
                    skater.SetLapTime(challengeTime - skater.GetLapStartTime());
                    skater.mEstimatedTimeToFinish = ((mRaceLength - distanceAtNextWayPoint) + skater.mDistanceToNWP) * (1.0f / STD_SPLIT_SPPED) + skater.GetPenaltyTime();
                }

                mRankingDF = true;
                CalculateRankings();

                if (mNumSkater > 1)
                {
                    // Split times: each skater's (estimated) finishing time behind the leader's.
                    const SkaterInfo &leader = GetSkaterInfoByRank(0);
                    const float leaderTime = leader.GetIsFinished() ? leader.GetChallengeTime() : leader.GetEstimatedTimeToFinish() + challengeTime;
                    for (int rank = 0; rank < mNumSkater; ++rank)
                    {
                        SkaterInfo &skater = GetSkaterInfoByRank(rank);
                        if (skater.GetIsFinished())
                            skater.SetSplitTime(skater.GetChallengeTime() - leaderTime);
                        else if (!skater.GetIsInChallenge() || skater.GetIsDNF() || skater.GetIsDQF() || skater.GetIsDisconnected())
                            skater.SetSplitTime(0.0f);
                        else
                            skater.SetSplitTime(skater.GetEstimatedTimeToFinish() + challengeTime - leaderTime);
                    }
                }

                if (!SimulationSingleton::Get().IsNetworkGame())
                    updatePassingMonitor(dT);

                if (kShowGateTime && mExpiringTimerID >= 0)
                {
                    char buffer[128];
                    rw::core::stdc::Sprintf(buffer, "Gate Timer : %6.2f seconds", GetExpiringTime());
                    DebugOverlaySingleton::Get().DrawText2D(500, 400, xcore::tRGBA::kYellow, true, buffer);
                }
            }
        }
        else
        {
            CalculateRankings();
        }
    }
}





























/**
  \brief Ten times a second, plays the passing speech for racers on the local player's leg of the
         course: a racer that came close (under 5 m) and is now 5-10 m away has been passed or has
         passed the local player, by their distances to the next way point.
  \param dT  The frame time.
*/
// 0x829C0B08
void cChallengeStatus::updatePassingMonitor(float dT)
{
    mPassingMonitorTimer += dT;
    if (mPassingMonitorTimer <= PASSING_MONITOR_DELAY_TIME)
        return;
    mPassingMonitorTimer = 0.0f;

    const SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    const Actor *localActor = skaterManager.GetLocal();
#line 946
    XCORE_ASSERT(localActor != NULL);
    const rw::math::vpu::Vector3 localPosition = localActor->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();

    const SkaterInfo &localSkater = mSkaterInfo[mLocalPlayerID];
    for (int i = 0; i < mNumSkater; ++i)
    {
        if (i == mLocalPlayerID)
            continue;

        SkaterInfo &skater = mSkaterInfo[i];
        if (!skater.GetIsInChallenge() || skater.GetIsFinished() || skater.GetIsDNF() || skater.GetIsDQF() || skater.GetIsDisconnected())
            continue;
        if (skater.GetNextWayPoint() != localSkater.GetNextWayPoint())
            continue;

        const Actor *actor = skaterManager.FindByIndex(i);
        if (actor == NULL || actor->GetPhysOut()->GetState()->GetIsWipingOut())
            continue;

        const float distanceSqr = rw::math::vpu::MagnitudeSquared(actor->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition() - localPosition);
        if (distanceSqr >= PASSING_MONITOR_VISIBLE_DISTANCE_SQR)
        {
            skater.mCloseToPlayer = false;
        }
        else if (distanceSqr < PASSING_MONITOR_CLOSE_DISTANCE_SQR)
        {
            skater.mCloseToPlayer = true;
        }
        else if (distanceSqr > PASSING_MONITOR_AHEADORBEHIND_DISTANCE_SQR)
        {
            skater.mCloseToPlayer = false;
        }
        else if (skater.mCloseToPlayer)
        {
            // Was close, now 5-10 m apart along the course: one of them passed the other.
            const float aheadDistance = localSkater.mDistanceToNWP - skater.mDistanceToNWP;
            const float aheadDistanceSqr = aheadDistance * aheadDistance;
            if (aheadDistanceSqr > PASSING_MONITOR_CLOSE_DISTANCE_SQR && aheadDistanceSqr < PASSING_MONITOR_AHEADORBEHIND_DISTANCE_SQR)
            {
                ChallengeAudioManager &audioManager = SimulationSingleton::Get().GetChallengeSys().GetAudioManager();
                if (aheadDistance > 0.0f)
                {
                    audioManager.PlaySkaterSpeech(i, RACEPASSED_SPEECH_EVENTID);

                    XCORE_PRINT("Challenge", "player is passed by skater %i \n", i);
                }
                else
                {
                    audioManager.PlaySkaterSpeech(i, RACEPASSING_SPEECH_EVENTID);


                    XCORE_PRINT("Challenge", "player is passing skater %i \n", i);
                }
                skater.mCloseToPlayer = false;
            }
        }
    }
}







/**
  \brief Draws a way point's trigger volume, and a label at its centre.
  \param assetid  The way point's trigger volume.
  \param color    The volume's colour.
  \param label    The label, NULL for none.
*/
// 0x829C0EB0
void cChallengeStatus::DebugDrawWayPoint(unsigned __int64 assetid, xcore::tRGBA color, const char *label) const
{
    const pegasus::tTriggerInstance *trigger = SimulationSingleton::Get().GetTriggerVolumeManager().GetTriggerInstanceFromLocalAssetID(assetid);
    if (trigger == NULL)
        return;

    Debug::DebugOverlay &debugOverlay = DebugOverlaySingleton::Get();
    const rw::math::vpu::Vector3 boxCenter = (rw::math::vpu::GetXYZ(trigger->m_BBox.m_Max) + rw::math::vpu::GetXYZ(trigger->m_BBox.m_Min)) * 0.5f;
    debugOverlay.DrawPhysicsVolume(trigger->m_TransformMatrix, *trigger->m_pCModel->m_BoundingVolume.m_pVolume, color, color, 1);
    if (label != NULL)
        debugOverlay.DrawText3D(boxCenter, 200.0f, xcore::tRGBA::kRed, label);
}












/**
  \brief The time since the challenge started (the master count-up timer).
  \return  The time in seconds.
*/
// 0x829BA368
float cChallengeStatus::GetChallengeTime() const
{
    float time = mTimeManager->GetCountupTime(mMasterTimerID);
    SK8_ONLINE(Sk8Online::ScriptAnswerTimer(Sk8Online::kScriptCountupTime, mMasterTimerID, time);)   // online: a racer's own clock
    return time;
}

/**
  \brief The time left on the expiring (gate) timer.
  \return  The time in seconds.
*/
// 0x829BA378
#line 1050
float cChallengeStatus::GetExpiringTime() const
{
    return mTimeManager->GetCountdownTime(mExpiringTimerID);
}

/**
  \brief Starts the challenge: restarts the master timer, starts every skater and ranks them.
*/
// 0x829DE228
#line 1053
void cChallengeStatus::ChallengeStart()
{
    mPlayMode = kPlayMode_Challenging;
    mTimeManager->ResetCountupTimer(mMasterTimerID, 0.0f);
    mTimeManager->UnPauseCountupTimer(mMasterTimerID);

    for (int i = 0; i < mNumSkater; ++i)
        mSkaterInfo[i].StartChallenge();

    mRankingDF = true;
    CalculateRankings();
}

/**
  \brief Stops the challenge: back to free skating, the master timer paused, every skater stopped.
*/
// 0x829C71B8
#line 1069
void cChallengeStatus::ChallengeStop()
{
    mPlayMode = kPlayMode_FreeSkating;
    mTimeManager->PauseCountupTimer(mMasterTimerID);

    for (int i = 0; i < mNumSkater; ++i)
        mSkaterInfo[i].StopChallenge();
}

/**
  \brief Initializes the status: the challenge system's timer manager with a new, paused master
         timer, free skating, the game info and the random seed.
*/
// 0x829D2A08
#line 1079
void cChallengeStatus::Init()
{
    mInitialized = true;
    SkaterInfo::status = this;
    mTimeManager = &SimulationSingleton::Get().GetChallengeSys().GetTimerManager();

    if (mMasterTimerID != -1)
        mTimeManager->RemoveCountupTimer(mMasterTimerID);
    mMasterTimerID = mTimeManager->AddCountupTimer();
    mTimeManager->PauseCountupTimer(mMasterTimerID);

    mPlayMode = kPlayMode_FreeSkating;
    mGameInfo = &static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
    mRandom.SetSeed(0);
}

/**
  \brief Shuts the status down: removes the master timer and forgets the timer manager and game
         info.
*/
// 0x829BA388
#line 1097
void cChallengeStatus::DeInit()
{
    mPlayMode = kPlayMode_Invalid;
    mInitialized = false;
    SkaterInfo::status = NULL;
    mTimeManager->RemoveCountupTimer(mMasterTimerID);
    mTimeManager = NULL;
    mGameInfo = NULL;
    mMasterTimerID = -1;
}

/**
  \brief Gameplay started: free skating.
*/
// 0x829B3CF8
#line 1108
void cChallengeStatus::GameplayStart()
{
    mPlayMode = kPlayMode_FreeSkating;
}

/**
  \brief Gameplay stopped.
*/
// 0x829B3D08
#line 1113
void cChallengeStatus::GameplayStop()
{
    mPlayMode = kPlayMode_Invalid;
}

/**
  \brief A player hit a way point now.
  \param playerID     The player index.
  \param wayPointIdx  The way point.
*/
// 0x829E3538
#line 1118
void cChallengeStatus::PlayerHitWayPoint(int playerID, int wayPointIdx)
{
    PlayerHitWayPoint(playerID, wayPointIdx, GetChallengeTime());
}

/**
  \brief A player hit a way point. For the local player the next race gates are shown: up to five
         following way points (in a non-network game only the finish lines and the check points
         that give bonus time), the first two as targets (the visible gates), the next two as
         active gates in races, with their indicators and minimap icons; in a spot race the first
         target's spot sets the objective. The skater's last way point and time are kept; the
         start line starts a new lap.
  \param playerID     The player index.
  \param wayPointIdx  The way point.
  \param time         The challenge time it was hit at.
*/
// 0x829E1EA0
#line 1123
void cChallengeStatus::PlayerHitWayPoint(int playerID, int wayPointIdx, float time)
{
    BE::MapBackEndManager *mapManager = static_cast<BE::MapBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MAP));
    ChallengeRuntime::cActivity *challenge = GetChallengeActivity();
    XCORE_ASSERT(challenge != NULL);
    const bool isLapRace = challenge->IsLooping();
    const bool isSpotRace = challenge->ChallengeType() == eChallengeTypes_SpotRace;

    if (playerID == mLocalPlayerID)
    {
        cTriggerVolumeManager &triggerVolumeManager = SimulationSingleton::Get().GetTriggerVolumeManager();
        cVisualIndicatorManager &visualIndicatorManager = SimulationSingleton::Get().GetChallengeSys().GetVisualIndicatorManager();

        for (int i = 0; i < (int)MAXVISIBLEGATES_COUNT; ++i)
        {
            mVisibleGates[i].IsFinishLine = false;
            mVisibleGates[i].TriggerInstance = NULL;
        }

        if (kEnableMinimapRaceGate)
            mapManager->RemoveAllChallengeIcon(GetChallengeActivity());

        if (isSpotRace)
        {
            visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_SpotFinish);
            visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_SpotNextGates);
            visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_SpotGates);
        }
        else
        {
            visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_RaceFinish);
            visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_RaceNextGate);
            visualIndicatorManager.ClearByType(eSk8ChallengeIndicators_RaceGates);
        }

        // The way points that follow, up to the number of visible gates.
        eastl::vector<int> wayPointList;
        mWayPoint[wayPointIdx].SetState(WayPoint::kWayPointState_Inactive);
        for (int count = 0; count < mNumWayPoints; ++count)
        {
            int index = wayPointIdx + 1 + count;
            if (isLapRace)
                index %= mNumWayPoints;
            else if (index >= mNumWayPoints)
                break;

            // Offline, only check points that give bonus time count as gates.
            bool isGate = SimulationSingleton::Get().IsNetworkGame();
            if (!isGate)
            {
                const WayPoint::eWayPointType type = mWayPoint[index].GetType();
                const bool isFinishLine = type == WayPoint::kWayPointType_StartAndFinishLine || type == WayPoint::kWayPointType_FinishLine;
                if (!isFinishLine)
                {
                    const int bonusTime = (int)GetChallengeActivity()->CheckPointBonusTime(index);
                    isGate = bonusTime > 0.0f;
                }
                else
                {
                    isGate = true;
                }
            }

            if (isGate)
            {
                wayPointList.push_back(index);
                if (wayPointList.size() >= MAXVISIBLEGATES_COUNT)
                    break;
            }
        }

        int gateNumber = 0;
        for (eastl::vector<int>::iterator it = wayPointList.begin(); it != wayPointList.end(); ++it)
        {
            const int onWayPoint = *it;
            ++gateNumber;

            const pegasus::tTriggerInstance *trigger = triggerVolumeManager.GetTriggerInstanceFromLocalAssetID(mWayPoint[onWayPoint].GetTriggerID());
            const WayPoint::eWayPointType type = mWayPoint[onWayPoint].GetType();
            const bool isFinishLine = type == WayPoint::kWayPointType_StartAndFinishLine || type == WayPoint::kWayPointType_FinishLine;

            // Gates already passed on the last lap stay inactive.
            WayPoint::eWayPointState state = WayPoint::kWayPointState_Inactive;
            const int lapsLeft = mNumLaps - mSkaterInfo[mLocalPlayerID].GetLapsCompleted();
            if (onWayPoint == wayPointIdx
                || lapsLeft < 1
                || (lapsLeft == 1 && !isLapRace && onWayPoint < wayPointIdx)
                || (lapsLeft == 1 && isLapRace && (onWayPoint < wayPointIdx || wayPointIdx == 0) && onWayPoint > 0))
            {
                state = WayPoint::kWayPointState_Inactive;
            }
            else if (gateNumber == 1)
            {
                mVisibleGates[0].IsFinishLine = isFinishLine;
                mVisibleGates[0].TriggerInstance = trigger;
                state = WayPoint::kWayPointState_FirstTarget;

                if (isSpotRace)
                {
                    // The spot before the target: its trick and required points, or none after the last spot.
                    const int spotIndex = onWayPoint - 1;
                    const int numSpots = challenge->Num_SpotTrickTypes();
                    if (spotIndex > -1 && spotIndex < numSpots)
                    {
                        const Score::ETrickType trickType = challenge->SpotTrickTypes(spotIndex);
                        const int requiredPoints = challenge->SpotSeqRequiredPoints(spotIndex);
                        BE::MissionBackEndManager::GetSpotRaceMission()->SetObjective(trickType, requiredPoints);
                    }
                    else if (spotIndex == numSpots)
                    {
                        BE::MissionBackEndManager::GetSpotRaceMission()->SetObjective(Score::eTrickTypeNone, 0);
                    }
                }
            }
            else if (gateNumber == 2)
            {
                state = WayPoint::kWayPointState_SecondTarget;
                mVisibleGates[1].IsFinishLine = isFinishLine;
                mVisibleGates[1].TriggerInstance = trigger;
            }
            else if (!isSpotRace && (gateNumber == 3 || gateNumber == 4))
            {
                state = WayPoint::kWayPointState_Active;
            }
            mWayPoint[onWayPoint].SetState(state);

            eSk8ChallengeIndicators indicator = eSk8ChallengeIndicators_None;
            if (state == WayPoint::kWayPointState_FirstTarget)
                indicator = isSpotRace ? eSk8ChallengeIndicators_SpotNextGates : eSk8ChallengeIndicators_RaceNextGate;
            else if (state == WayPoint::kWayPointState_SecondTarget)
                indicator = isSpotRace ? eSk8ChallengeIndicators_SpotGates : eSk8ChallengeIndicators_RaceGates;
            else if (state == WayPoint::kWayPointState_Active && !isSpotRace)
                indicator = eSk8ChallengeIndicators_RaceGates;
            if (indicator != eSk8ChallengeIndicators_None && isFinishLine)
                indicator = isSpotRace ? eSk8ChallengeIndicators_SpotFinish : eSk8ChallengeIndicators_RaceFinish;

            const float volumeID = TriggerVolumeUtils::ConvertTriggerIDtoVolumeID(mWayPoint[onWayPoint].GetTriggerID());
            if (indicator != eSk8ChallengeIndicators_None)
                visualIndicatorManager.AddIndicator(volumeID, indicator, (int)GetChallengeActivity()->CheckPointBonusTime(onWayPoint));
            else
                visualIndicatorManager.RemoveIndicator(volumeID);

            // The two targets on the minimap.
            BE::eMapIconType iconType = (BE::eMapIconType)0;
            if (state == WayPoint::kWayPointState_FirstTarget || state == WayPoint::kWayPointState_SecondTarget)
            {
                iconType = state == WayPoint::kWayPointState_FirstTarget ? BE::eMapIconType_NextCheckpoint : BE::eMapIconType_Checkpoint;
                if (mWayPoint[onWayPoint].GetType() == WayPoint::kWayPointType_StartLine)
                    iconType = BE::eMapIconType_StartLine;
                else if (mWayPoint[onWayPoint].GetType() == WayPoint::kWayPointType_FinishLine || mWayPoint[onWayPoint].GetType() == WayPoint::kWayPointType_StartAndFinishLine)
                    iconType = BE::eMapIconType_FinishLine;

                if (kEnableMinimapRaceGate)
                {
                    const unsigned __int64 triggerID = mWayPoint[onWayPoint].GetTriggerID();
                    mapManager->AddChallengeObjectIcon(GetChallengeActivity()->GetBase().GetCollection(), onWayPoint, iconType, GetPostionFromTR(triggerID), GetRotationFromTR(triggerID));
                }
            }

















































































            XCORE_PRINT("Challenge", "onWayPoint-%d, wp-%d, state-%d,vd-%d, map-%d \n", onWayPoint, gateNumber, state, indicator, iconType);
        }

        // The visible gates are the targets up to the last one set.
        mNumVisibleGates = MAXVISIBLEGATES_COUNT;
        for (int i = MAXVISIBLEGATES_COUNT - 1; i >= 0; --i)
        {
            if (mVisibleGates[i].TriggerInstance != NULL)
                break;
            mNumVisibleGates = i;
        }

        if (kEnableMinimapRaceGate)
        {



            XCORE_PRINT("Challenge", "---------------HUD Icons--------------\n");
            mapManager->ResetHUDIconIterator();
            while (mapManager->notHUDEnd())
            {
                const BE::MapIconData *icon = mapManager->GetNextHUDIcon();
                const rw::math::vpu::Vector3 position = icon->GetPosition();





                XCORE_PRINT("Challenge", "Icon Type: %d  Position: (%0.2f, %0.2f) challengekey : (%d) objidx:(%d)\n", icon->GetIconType(), (float)position.GetX(), (float)position.GetZ(), icon->GetChallengeID(), icon->GetChallengeItemNumber());
            }
        }
    }

    SkaterInfo &skater = GetSkaterInfo(playerID);
    skater.HitWayPoint(wayPointIdx, time);
    if (wayPointIdx == 0)
    {
        // Back on the start line: a new lap.
        skater.SetLastLapTime(skater.GetLapTime());
        skater.SetLapStartTime(time);
    }
}

/**
  \brief A player missed way points: they count as missed and cost the challenge's penalty time
         each.
  \param playerID  The player index.
  \param count     The number of way points missed.
*/
// 0x829C10A0
#line 1405
void cChallengeStatus::PlayerMissedWayPoints(int playerID, int count)
{
    ChallengeRuntime::cActivity *activity = GetChallengeActivity();
    SkaterInfo &skater = GetSkaterInfo(playerID);
    skater.SetWayPointMissed(count);
    skater.SetPenaltyTime(count * activity->PenaltyPerMissedGate());
}

/**
  \brief Whether every human skater is out of the race or has finished it.
  \return  False while a human skater still races.
*/
// 0x829B3D18
#line 1413
bool cChallengeStatus::GetAllHumanFinished()
{
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    for (int i = 0; i < mNumSkater; ++i)
    {
        const SkaterInfo &skater = mSkaterInfo[i];
        if (players->GetPlayerType(i) == BE::PT_Human && !skater.GetIsFinished() && !skater.GetIsDisconnected() && !skater.GetIsDNF() && !skater.GetIsDQF())
            return false;
    }
    return true;
}

/**
  \brief Whether the local player won: first and finished, not out of the race.
  \return  True when he won.
*/
// 0x829B3DE0
bool cChallengeStatus::GetIsLocalPlayerWon() const
{
    const SkaterInfo &skater = GetSkaterInfo(mLocalPlayerID);
    return skater.GetRanking() == 0 && skater.GetIsFinished() && !skater.GetIsDNF() && !skater.GetIsDQF() && !skater.GetIsDisconnected();
}

/**
  \brief A random number from the challenge's generator.
  \param intMaxNumber  The largest number.
  \return              A number from 1 to intMaxNumber.
*/
// 0x829B3EC0
#line 1436
int cChallengeStatus::GetRandomNumber(int intMaxNumber)
{
    Random::Unlock();
    const int intReturn = (int)mRandom.RandRange(1, intMaxNumber + 1);
    Random::Lock();
    return intReturn;
}

/**
  \brief A random number in a range from the challenge's generator.
  \param intMinNumber  The smallest number.
  \param intMaxNumber  The largest number.
  \return              A number from intMinNumber to intMaxNumber.
*/
// 0x829B3F90
#line 1449
int cChallengeStatus::GetRandomNumberRange(int intMinNumber, int intMaxNumber)
{
    Random::Unlock();
    const int intReturn = (int)mRandom.RandRange(intMinNumber, intMaxNumber + 1);
    Random::Lock();
    return intReturn;
}

/**
  \brief The distance between two trigger volumes (their boxes' minimum corners).
  \param triggerA  The first trigger volume.
  \param triggerB  The second trigger volume.
  \return          The distance, 0 when either is unknown.
*/
// 0x829C1180
#line 1463
float cChallengeStatus::DistBetweenTR(unsigned __int64 triggerA, unsigned __int64 triggerB)
{
    float distance = 0.0f;
    cTriggerVolumeManager &triggerVolumeManager = SimulationSingleton::Get().GetTriggerVolumeManager();
    const pegasus::tTriggerInstance *instanceA = triggerVolumeManager.GetTriggerInstanceFromLocalAssetID(triggerA);
    if (instanceA != NULL)
    {
        const rw::math::vpu::Vector3 positionA = rw::math::vpu::GetXYZ(instanceA->m_BBox.m_Min);
        const pegasus::tTriggerInstance *instanceB = triggerVolumeManager.GetTriggerInstanceFromLocalAssetID(triggerB);
        if (instanceB != NULL)
            distance = rw::math::vpu::Magnitude(positionA - rw::math::vpu::GetXYZ(instanceB->m_BBox.m_Min));
    }
    return distance;
}

/**
  \brief The centre of a trigger volume's box.
  \param trigger  The trigger volume.
  \return         Its centre, the origin when unknown.
*/
// 0x829C1328
#line 1483
rw::math::vpu::Vector3 cChallengeStatus::GetPostionFromTR(unsigned __int64 trigger)
{
    rw::math::vpu::Vector3 position(0.0f, 0.0f, 0.0f);
    const pegasus::tTriggerInstance *instance = SimulationSingleton::Get().GetTriggerVolumeManager().GetTriggerInstanceFromLocalAssetID(trigger);
    if (instance != NULL)
        position = (rw::math::vpu::GetXYZ(instance->m_BBox.m_Min) + rw::math::vpu::GetXYZ(instance->m_BBox.m_Max)) / 2.0f;
    return position;
}


/**
  \brief The heading of a trigger volume (of its z axis).
  \param trigger  The trigger volume.
  \return         The heading, 0 when unknown.
*/
// 0x829C14A0
float cChallengeStatus::GetRotationFromTR(unsigned __int64 trigger)
{
    float rotation = 0.0f;
    const pegasus::tTriggerInstance *instance = SimulationSingleton::Get().GetTriggerVolumeManager().GetTriggerInstanceFromLocalAssetID(trigger);
    if (instance != NULL)
    {
        const rw::math::vpu::Vector3 zAxis = instance->m_TransformMatrix.ZAxis();
        rotation = Math::EulerXYZFromNormalizedVector(zAxis, 0.0f).GetY();
    }
    return rotation;
}

/**
  \brief Settles the results: in an offline race the AI skaters still racing finish with their
         estimated times; in own the spot, skaters without points did not finish. Then the final
         rankings are printed.
*/
// 0x829DE330
#line 1513
void cChallengeStatus::FinalizeResult()
{
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    if (mIsRaceChallenge)
    {
        if (!SimulationSingleton::Get().IsNetworkGame())
        {
            for (int i = 0; i < mNumSkater; ++i)
            {
                SkaterInfo &skater = mSkaterInfo[i];
                if (players->GetPlayerType(i) == BE::PT_AI_Challenge && !skater.GetIsFinished() && !skater.GetIsDNF() && !skater.GetIsDQF())
                {
                    skater.SetIsFinished(true);
                    skater.SetRawChallengeTime(GetChallengeTime() + skater.GetEstimatedTimeToFinish() - skater.GetPenaltyTime());
                }
                skater.mEstimatedTimeToFinish = 0.0f;
            }
        }
    }
    else
    {
        ChallengeRuntime::cActivity *challenge = GetChallengeActivity();





        XCORE_ASSERT(challenge != NULL);
        if (challenge->ChallengeType() == eChallengeTypes_OwnTheSpot)
        {
            for (int i = 0; i < mNumSkater; ++i)
            {
                SkaterInfo &skater = mSkaterInfo[i];
                if (skater.GetScore() <= 0)
                    skater.SetIsDNF(true);
            }
        }
    }

    mRankingDF = true;
    CalculateRankings();

    for (int rank = 0; rank < mNumSkater; ++rank)
    {
        const SkaterInfo &skater = GetSkaterInfoByRank(rank);













        XCORE_PRINT("Challenge", "Rank: #%d-%d-finished:%d-dnf:%d-dqf:%d-dced:%d-score:%d-ettl:%f-penalty:%f-racetime:%f-challengetime:%f\n", rank, skater.GetPlayerIndex(), skater.GetIsFinished() != 0, skater.GetIsDNF() != 0, skater.GetIsDQF() != 0, skater.GetIsDisconnected() != 0, skater.GetScore(), skater.GetEstimatedTimeToFinish(), skater.GetPenaltyTime(), skater.GetRawChallengeTime(), skater.GetChallengeTime());
    }
}

/**
  \brief Pushes the skaters' scores and ranks (from 1) to the players back end.
*/
// 0x829B4078
#line 1577
void cChallengeStatus::PushPlayerDataToBE()
{
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    for (int i = 0; i < mNumSkater; ++i)
    {
        players->SetPlayerScore(i, mSkaterInfo[i].GetScore());
        players->SetPlayerRank(i, mSkaterInfo[i].GetRanking() + 1);
    }
}

/**
  \brief A visible race gate.
  \param index  The gate, from 0 (the first target).
  \return       The gate.
*/
// 0x829B4108
#line 1590
const tRaceGateInfo &cChallengeStatus::GetRaceGate(unsigned int index) const
{
    XCORE_ASSERT(index < this->mNumVisibleGates);
    return mVisibleGates[index];
}

/**
  \brief The main challenge's number of rounds.
  \return  The number of rounds.
*/
// 0x829C15A8
#line 1597
int cChallengeStatus::GetNumRounds() const
{
    ChallengeRuntime::cActivity *challenge = GetChallengeActivity();
    XCORE_ASSERT(challenge != NULL);
    return challenge->NumRounds();
}

/**
  \brief A trigger volume was added: a target gate's visible gate gets it.
  \param instance  The trigger volume.
*/
// 0x829BA420
#line 1605
void cChallengeStatus::AddTriggerVolume(const pegasus::tTriggerInstance *instance)
{
    UpdateTriggerVolume(instance, true);
}

/**
  \brief A trigger volume was removed: a target gate's visible gate loses it.
  \param instance  The trigger volume.
*/
// 0x829BA430
#line 1610
void cChallengeStatus::RemoveTriggerVolume(const pegasus::tTriggerInstance *instance)
{
    UpdateTriggerVolume(instance, false);
}

/**
  \brief Sets or clears the trigger volume of the visible gate (first or second target) whose way
         point it marks, in a running challenge, and recounts the visible gates.
  \param instance  The trigger volume.
  \param isAdding  True when it was added, false when removed.
*/
// 0x829B4188
#line 1615
void cChallengeStatus::UpdateTriggerVolume(const pegasus::tTriggerInstance *instance, bool isAdding)
{
    if (mPlayMode != kPlayMode_Challenging || instance == NULL)
        return;

    for (int i = 0; i < mNumWayPoints; ++i)
    {
        if (instance->m_uiGuidLocal != mWayPoint[i].GetTriggerID())
            continue;

        int gateIndex;
        if (mWayPoint[i].GetState() == WayPoint::kWayPointState_SecondTarget)
            gateIndex = 1;
        else if (mWayPoint[i].GetState() == WayPoint::kWayPointState_FirstTarget)
            gateIndex = 0;
        else
            continue;

        if (isAdding)
            mVisibleGates[gateIndex].TriggerInstance = instance;
        else
            mVisibleGates[gateIndex].TriggerInstance = NULL;
    }

    mNumVisibleGates = MAXVISIBLEGATES_COUNT;
    for (int i = MAXVISIBLEGATES_COUNT - 1; i >= 0; --i)
    {
        if (mVisibleGates[i].TriggerInstance != NULL)
            break;
        mNumVisibleGates = i;
    }
}

/**
  \brief A player left the online game: his skater counts as disconnected in a running challenge.
  \param playerIndex  The player index.
*/
// 0x829B4288
void cChallengeStatus::SkaterLeaveOnlineGame(int playerIndex)
{
    XCORE_ASSERT(0<=playerIndex);
    if (mPlayMode == kPlayMode_Challenging && playerIndex < mNumSkater)
        GetSkaterInfo(playerIndex).SetIsDisconnected(true);
}

/**
  \brief A player joined the online game (nothing to do).
  \param playerIndex  The player index.
*/
// 0x829B4328
#line 1664
void cChallengeStatus::SkaterJoinOnlineGame(int playerIndex)
{
    XCORE_ASSERT(0<=playerIndex);
}

/**
  \brief The local player was disconnected from the online game (nothing to do).
*/
// 0x829B4378
#line 1670
void cChallengeStatus::PlayerDisconnectOnlineGame()
{
}

/**
  \brief How many gates a racer may miss.
  \return  The race's MaxAllowedGateMissing, 0 for other challenges.
*/
// 0x829C1648
#line 1674
int cChallengeStatus::GetMaxAllowedGateMissing() const
{
    if (mIsRaceChallenge)
    {
        ChallengeRuntime::cActivity *challenge = GetChallengeActivity();
        XCORE_ASSERT(challenge != NULL);
        return challenge->MaxAllowedGateMissing();
    }
    return 0;
}

/**
  \brief Whether the missed gate message is off.
  \return  The race's DisableGateMissingMsg, true for other challenges.
*/
// 0x829C1718
#line 1688
bool cChallengeStatus::GetIsGatesMissingDisabled() const
{
    if (mIsRaceChallenge)
    {
        ChallengeRuntime::cActivity *challenge = GetChallengeActivity();
        XCORE_ASSERT(challenge != NULL);
        return challenge->DisableGateMissingMsg();
    }
    return true;
}


/**
  \brief The skater's name (online: his peer's).
  \return  The name.
*/
// 0x829B4380
const char *SkaterInfo::GetName()
{
    return mNameBuf;
}

/**
  \brief The challenge starts: an AI racer gets his race behavior on the challenge's race path
         and starts racing.
*/
// 0x829C17E8
#line 1710
void SkaterInfo::StartChallenge()
{
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    if (!status->mIsRaceChallenge)
        return;

    Actor *actor = SimulationSingleton::Get().GetSkaterManager().FindByIndex(mPlayerIndex);
    if (actor != NULL && players->GetPlayerType(mPlayerIndex) == BE::PT_AI_Challenge)
    {
        AI::RaceBehavior *raceBehavior = static_cast<AI::RaceBehavior *>(actor->GetAIController()->SetBehavior<AI::RaceBehavior>());
        raceBehavior->SetPathID(SimulationSingleton::Get().GetChallengeSys().GetAIManager().GetAIPathID());
        raceBehavior->SetRaceState(AI::RaceBehavior::eRaceState_StartLine);
        raceBehavior->SetRaceState(AI::RaceBehavior::eRaceState_Racing);
    }
}















/**
  \brief The challenge stops: online, a skater still racing did not finish; offline, an AI racer's
         race ends.
*/
// 0x829C1928
void SkaterInfo::StopChallenge()
{
    if (SimulationSingleton::Get().IsNetworkGame())
    {
        if (!mFinished && !mDNF && !mDQF && !mDisconnected)
            mDNF = true;
    }
    else if (static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->GetPlayerType(mPlayerIndex) == BE::PT_AI_Challenge)
    {
        Actor *actor = SimulationSingleton::Get().GetSkaterManager().FindByIndex(mPlayerIndex);
        if (actor != NULL && status->mIsRaceChallenge)
        {
            AI::RaceBehavior *raceBehavior = static_cast<AI::RaceBehavior *>(actor->GetAIController()->GetBehavior());
            if (raceBehavior != NULL)
                raceBehavior->SetRaceState(AI::RaceBehavior::eRaceState_Ended);
        }
    }
}






/**
  \brief A new lap starts (nothing to do).
*/
// 0x829B4390
void SkaterInfo::StartLap()
{
}

} // namespace Challenge
} // namespace Sk8
