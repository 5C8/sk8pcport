// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cFilmManager: the list of film challenges the player can start, and whether the
/// skater is in a no skate zone (security guard area of the world painter).
/// Asserts pass __LINE__: their statements sit on the shipped lines (#line directives).

#include "filmmanager.h"

#include "activitymanagerdebugdumper.h"
#include "activityutils.h"
#include "progressiondata.h"
#include "progressionmanager.h"
#include "sk8challengesystem.h"
#include "challenge/challengedebugdumper.h"
#include "challenge/stategraph/activity.h"
#include "be/be_game.h"
#include "EASTL/sort.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgsecurityenternoskate.h"
#include "generated/eventsys/messages/cmsgsecurityexitnoskate.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"

#include <string.h>
#include <utility>

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;

/// A list of activities (the type of the film activity lists and the prerequisite results).
typedef eastl::fixed_vector<ChallengeRuntime::cActivity *, 128, true> tActivityList;

static cVarBoolRef kShowAvailableFilmChallenges("Challenge_ActivityManager", "kShowAvailableFilmChallenges", "Show Available Film Challenges", false, NULL);

/**
  \brief Constructs the manager, outside any no skate zone and with no film challenges.
  \param activityController  The activity manager, which finds and starts the challenges.
*/
// 0x829CA9C0
cFilmManager::cFilmManager(ActivityUtils::IActivityController &activityController)
    : IsInNoSkateZone(false),
      ActivityController(activityController)
{
}

/**
  \brief Destroys the lists and the world painter handler registration.
*/
// 0x829C5ED0
cFilmManager::~cFilmManager()
{
}

/**
  \brief Starts listening to world painter key changes and keeps the level's film activities.
  \param filmVector  The film activities of the level.
*/
// 0x829D78D0
void cFilmManager::Init(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &filmVector)
{
    WorldPainterMessageHandler = SimulationSingleton::Get().GetWorldPainter().GetBroadcaster().AddHandler(this, &cFilmManager::WorldPainterKeyChangeMessageHandler, 0);

    AvailableFilmChallengeKeys.clear();

    AllFilmActivities.resize(filmVector.size());
    eastl::copy(filmVector.begin(), filmVector.end(), AllFilmActivities.begin());
}

/**
  \brief Stops listening to world painter key changes and forgets the film activities.
*/
// 0x829BED98
void cFilmManager::DeInit()
{
    AvailableFilmChallengeKeys.clear();
    WorldPainterMessageHandler.Release();
    AllFilmActivities.clear();
}

/**
  \brief Rebuilds the list of available film challenges and says whether one can be started.
  \return  True in single player mode with at least one film challenge available.
*/
// 0x829D7A08
bool cFilmManager::CanStartFilmChallenge()
{
    ResetFilmChallengeList();
    return static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer
        && !AvailableFilmChallengeKeys.empty();
}

/**
  \brief Says whether an anti-hero film challenge can be started: as CanStartFilmChallenge, and the
         skater must be in a no skate zone.
  \return  True when a film challenge can be started and the skater is in a no skate zone.
*/
// 0x829D7A78
bool cFilmManager::CanStartAntiHeroFilmChallenge()
{
    return CanStartFilmChallenge() && IsInNoSkateZone;
}

/**
  \brief Rebuilds AvailableFilmChallengeKeys: with the new progression, the open film challenges
         of the hero path then those of the anti-hero path; otherwise every film challenge
         collection of the attribute database.
  \return  The number of film challenges available.
*/
// 0x829D4D50
unsigned int cFilmManager::ResetFilmChallengeList()
{
    AvailableFilmChallengeKeys.clear();

    if (ActivityUtils::UseNewProgression())
    {
        eastl::vector<cImportedChallengeWrapper *> hero_film;
        ProgressionManagerSingleton::Get().GetOpenChallenges(eChallengeTypes_Film, Sk8::BE::eMapProgCategory_Hero, &hero_film);
        eastl::vector<cImportedChallengeWrapper *> anti_hero_film;
        ProgressionManagerSingleton::Get().GetOpenChallenges(eChallengeTypes_Film, Sk8::BE::eMapProgCategory_AntiHero, &anti_hero_film);

        const unsigned int heroCount = hero_film.size();
        const unsigned int antiHeroCount = anti_hero_film.size();

        for (unsigned int i = 0; i < heroCount; ++i)
            AvailableFilmChallengeKeys.push_back(hero_film[i]->mKey);

        for (unsigned int i = 0; i < antiHeroCount; ++i)
            AvailableFilmChallengeKeys.push_back(anti_hero_film[i]->mKey);
    }
    else
    {
        eastl::vector<unsigned __int64> allFilmChallenges;
        AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), allFilmChallenges);
        ActivityUtils::ChallengeTypeFilter(allFilmChallenges, eChallengeTypes_Film);
        AvailableFilmChallengeKeys = allFilmChallenges;
    }

    return AvailableFilmChallengeKeys.size();
}

/**
  \brief The key of an available film challenge.
  \param index  Index into the available film challenges.
  \return       The challenge's collection key.
*/
// 0x829B9610
unsigned __int64 cFilmManager::GetFilmChallenge(unsigned int index)
{
#line 118
    XCORE_ASSERT_MSG(index < AvailableFilmChallengeKeys.size(), "trying to play %d of %d", index, AvailableFilmChallengeKeys.size());
    return AvailableFilmChallengeKeys[index];
}

/**
  \brief The debug name of an available film challenge.
  \param name   Receives the name.
  \param index  Index into the available film challenges.
*/
// 0x829CAAC8
void cFilmManager::GetFilmChallengeName(eastl::basic_string<char,eastl::allocator> &name, unsigned int index)
{
#line 127
    XCORE_ASSERT(index < this->AvailableFilmChallengeKeys.size());

    const unsigned __int64 filmChallengeKey = AvailableFilmChallengeKeys[index];
    const ChallengeRuntime::cActivity *filmActivity = ActivityController.GetChallenge(filmChallengeKey);

#line 134
    XCORE_ASSERT(filmActivity != 0);
    name = filmActivity->DebugName();
}

/**
  \brief Starts an available film challenge as the main challenge, when one can be started.
  \param index  Index into the available film challenges.
*/
// 0x829B96D0
void cFilmManager::StartFilmChallenge(unsigned int index)
{
#line 143
    XCORE_ASSERT(index < this->AvailableFilmChallengeKeys.size());

    if (ActivityController.CanStartMainChallenge())
        ActivityController.StartMainChallenge(AvailableFilmChallengeKeys[index]);
}

/**
  \brief Follows the security guard areas layer of the world painter: when the local skater
         enters or leaves a no skate zone, posts cMsgSecurityEnterNoSkate / cMsgSecurityExitNoSkate
         to the challenge port.
  \param msg  The key change: a non-zero key means the skater is inside a security guard area.
*/
// 0x829C5F90
void cFilmManager::WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg)
{
    if (msg.GetLayerID() == WorldPainter::eSecurityGuardAreas)
    {
        Actor *localSkater = SimulationSingleton::Get().GetSkaterManager().FindByIndex(SimulationSingleton::Get().GetSkaterManager().GetLocalIndex());

        if (msg.GetKey() != 0)
        {
            if (!IsInNoSkateZone)
            {
                cMsgSecurityEnterNoSkate enterNoSkateZone(localSkater->GetPlayerID());
                SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(enterNoSkateZone);
                IsInNoSkateZone = true;
            }
        }
        else if (IsInNoSkateZone == true)
        {
            cMsgSecurityExitNoSkate exitNoSkateZone(localSkater->GetPlayerID());
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(exitNoSkateZone);
            IsInNoSkateZone = false;
        }
    }
}

/**
  \brief Whether the local skater is in a no skate zone.
  \return  True inside a security guard area.
*/
// 0x829B2C90
bool cFilmManager::SkaterIsInNoSkateZone()
{
    return IsInNoSkateZone;
}

/**
  \brief Debug display (kShowAvailableFilmChallenges): the film activities that passed their
         prerequisites, sorted by name.
*/
// 0x829DEF70
void cFilmManager::Update()
{
    if (kShowAvailableFilmChallenges == true)
    {
        cActivityManagerDebugDumper dumper(1000, 320, 0.9f);

        tActivityList alphabeticalFilmList(FilmActivitiesPassedPrereq);
        eastl::quick_sort(alphabeticalFilmList.begin(), alphabeticalFilmList.end(), ActivityUtils::SortByChallengeName());

        dumper.DrawText(0, "Film Activities: %d", alphabeticalFilmList.size());
        for (tActivityList::const_iterator iter = alphabeticalFilmList.begin(); iter != alphabeticalFilmList.end(); ++iter)
            (*iter)->DebugDump(1, dumper);
    }
}

/**
  \brief Reevaluates the prerequisites of the film activities: FilmActivitiesPassedPrereq becomes
         the ones that pass them now.
*/
// 0x829D93A8
void cFilmManager::ReevaluateFilmActivties()
{
    tActivityList passedPrereqs;
    tActivityList newlyPassedPrereqs;
    tActivityList newlyFailedPrereqs;
    ActivityUtils::EvaluateActivitiesForPrereqs(AllFilmActivities, FilmActivitiesPassedPrereq, passedPrereqs, newlyPassedPrereqs, newlyFailedPrereqs, NULL);

    FilmActivitiesPassedPrereq.resize(passedPrereqs.size());
    eastl::copy(passedPrereqs.begin(), passedPrereqs.end(), FilmActivitiesPassedPrereq.begin());
}

} // namespace Challenge
} // namespace Sk8
