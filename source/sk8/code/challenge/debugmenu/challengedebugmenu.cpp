// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cChallengeDebugMenu, the challenge system's debug menu, and the filters and sorter of the
/// challenge key lists its "Start ... Challenge" choices show.

#include "challengedebugmenu.h"

#include "challenge/sk8challengesystem.h"
#include "EASTL/sort.h"
#include "generated/eventsys/messages/cmsgabandonchallenge.h"
#include "generated/eventsys/messages/cmsgrestartchallenge.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "sim/sim.h"
#include "util/menu/menuitem/alphabetenum.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/// Attribute key of the challenges DebugName attribute (Attrib::StringToKey("DebugName")).
#define CHALLENGES_DEBUGNAME_KEY 0xFAA81EC4261FC04Cull

typedef eastl::vector<unsigned __int64,eastl::allocator> ChallengeKeyVector;

/**
  \brief Drops the challenges of global type eGlobalType_Full and the debug-only ones.
  \param vector  The challenge collection keys.
*/
// 0x829FAE00
void GlobalChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector)
{
    for (ChallengeKeyVector::iterator it = vector.begin(); it != vector.end(); )
    {
        Attrib::Gen::challenges challenge(*it, 0);
        if (challenge.Global() == eGlobalType_Full || challenge.DebugOnly())
        {
            it = vector.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Whether the first challenge sorts before the second by DebugName (case-insensitive); a
         challenge with no or an empty DebugName is named "Challenge<key>".
  \param idx1  Collection key of the first challenge.
  \param idx2  Collection key of the second challenge.
*/
// 0x829EABF0
bool SortByChallengeDebugName::operator()(const unsigned __int64 idx1, const unsigned __int64 idx2) const
{
    Attrib::Gen::challenges challenge1(idx1, 0);
    Attrib::Gen::challenges challenge2(idx2, 0);

    const char *name1 = challenge1.DebugName();
    const char *name2 = challenge2.DebugName();

    char InvalidChallengeName1[128];
    if (!challenge1.Contains(CHALLENGES_DEBUGNAME_KEY) || name1 == NULL || strlen(name1) == 0)
    {
        sprintf(InvalidChallengeName1, "Challenge%d", (int)idx1);
        name1 = InvalidChallengeName1;
    }

    char InvalidChallengeName2[128];
    if (!challenge2.Contains(CHALLENGES_DEBUGNAME_KEY) || name2 == NULL || strlen(name2) == 0)
    {
        sprintf(InvalidChallengeName2, "Challenge%d", (int)idx2);
        name2 = InvalidChallengeName2;
    }

    return stricmp(name1, name2) < 0;
}

/**
  \brief Sorts the challenge keys by DebugName.
  \param vector  The challenge collection keys.
*/
// 0x82A0AA30
void ChallengeDebugNameSorter(eastl::vector<unsigned __int64,eastl::allocator> &vector)
{
    eastl::quick_sort(vector.begin(), vector.end(), SortByChallengeDebugName());
}

/**
  \brief Keeps only the film challenges (eChallengeTypes_Film).
  \param vector  The challenge collection keys.
*/
// 0x829FAFB0
void FilmChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector)
{
    for (ChallengeKeyVector::iterator it = vector.begin(); it != vector.end(); )
    {
        Attrib::Gen::challenges challenge(*it, 0);
        if (challenge.ChallengeType() != eChallengeTypes_Film)
        {
            it = vector.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Keeps only the challenges available online.
  \param vector  The challenge collection keys.
*/
// 0x829FB118
void OnlineChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector)
{
    for (ChallengeKeyVector::iterator it = vector.begin(); it != vector.end(); )
    {
        Attrib::Gen::challenges challenge(*it, 0);
        if (!challenge.AvailableOnline())
        {
            it = vector.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Creates the menu items; RebuildChallengeMenu puts them in the menu.
*/
// 0x829FB280
cChallengeDebugMenu::cChallengeDebugMenu()
: TitleItem("Challenge Menu")
, SpaceItem(20)
, WinCurrentChallenge(kCMC_WinCurrentChallenge, "Win Current Challenge", 0)
, LoseCurrentChallenge(kCMC_LoseCurrentChallenge, "Lose Current Challenge", 0)
, ReplicaPauseMenuTitleItem("Debug Pause Menu")
, ResumeChallenge(kCMC_ResumeChallenge, "Resume Challenge", 0)
, RestartChallenge(kCMC_RestartChallenge, "Restart Challenge", 0)
, AbandonChallenge(kCMC_AbandonChallenge, "Abandon Main Challenge", 0)
, ExitChallenge(kCMC_ExitChallenge, "Exit Challenge", 0)
, RestartEvent(kCMC_RestartEvent, "Restart Event", 0)
, FilmHUDMenuTitleItem("Film HUD Debug")
{
}

// 0x829F6230
cChallengeDebugMenu::~cChallengeDebugMenu()
{
}

/**
  \brief Fills the menu: the "Start New Challenge" choice (every non-debug challenge that is not
         of global type eGlobalType_Full), win and lose, the debug pause menu commands and the
         "Start Film Challenge" choice. A choice is left out when it has no challenges.
*/
// 0x82A0AA78
void cChallengeDebugMenu::RebuildChallengeMenu()
{
    remAllItems();

    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);

    StartNewChallenge.ClassKey = Attrib::Gen::challenges::ClassKey();
    StartNewChallenge.NameKey = CHALLENGES_DEBUGNAME_KEY;
    // The key list starts empty (the shipped code copies an empty key range into it).
    StartNewChallenge.CollectionKeyVector.resize(0);
    memmove(StartNewChallenge.CollectionKeyVector.begin(), NULL, 0);
    StartNewChallenge.FilterCallback = GlobalChallengeFilter;
    StartNewChallenge.MenuID = kCMC_StartNewChallenge;
    StartNewChallenge.NameString = "(Missing DebugName) Challenge";
    StartNewChallenge.LeafCollectionsOnly = true;
    if (Sk8::MenuUtil::CreateCollectionEnumMenuItem("Start New Challenge", StartNewChallenge))
        addItem(StartNewChallenge.EnumMenuItem, -1);

    addItem(&WinCurrentChallenge, -1);
    addItem(&LoseCurrentChallenge, -1);
    addItem(&SpaceItem, -1);

    addItem(&ReplicaPauseMenuTitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&ResumeChallenge, -1);
    addItem(&RestartChallenge, -1);
    addItem(&ExitChallenge, -1);
    addItem(&AbandonChallenge, -1);
    addItem(&RestartEvent, -1);
    addItem(&SpaceItem, -1);

    addItem(&FilmHUDMenuTitleItem, -1);

    StartFilmChallenge.ClassKey = Attrib::Gen::challenges::ClassKey();
    StartFilmChallenge.NameKey = CHALLENGES_DEBUGNAME_KEY;
    StartFilmChallenge.FilterCallback = FilmChallengeFilter;
    StartFilmChallenge.MenuID = kCMC_StartFilmChallenge;
    StartFilmChallenge.NameString = "(Missing DebugName) Film Challenge";
    StartFilmChallenge.LeafCollectionsOnly = true;
    if (Sk8::MenuUtil::CreateCollectionEnumMenuItem("Start Film Challenge", StartFilmChallenge))
        addItem(StartFilmChallenge.EnumMenuItem, -1);
}

/**
  \brief Runs the command of the chosen item (an eChallengeMenuCommand).
  \param item  The chosen item.
  \param arg   Unused.
  \return      MIR_ExitMenu after a command that changes the challenge, MIR_Null otherwise.
*/
// 0x82A01E20
tMIR cChallengeDebugMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR rVal = MIR_Null;

    switch (item->getID())
    {
        case kCMC_StartNewChallenge:
        {
            const unsigned __int64 challengeKey = StartNewChallenge.CollectionKeyVector[StartNewChallenge.EnumValue];
            SimulationSingleton::Get().GetChallengeSys().GetActivityManager().StartMainChallenge(challengeKey);
            rVal = MIR_ExitMenu;
            break;
        }

        case kCMC_WinCurrentChallenge:
            SimulationSingleton::Get().GetChallengeSys().GetActivityManager().DebugWinMainChallenge(0);
            rVal = MIR_ExitMenu;
            break;

        case kCMC_LoseCurrentChallenge:
            SimulationSingleton::Get().GetChallengeSys().GetActivityManager().DebugLoseMainChallenge(0);
            rVal = MIR_ExitMenu;
            break;

        case kCMC_ResumeChallenge:
            rVal = MIR_ExitMenu;
            break;

        case kCMC_RestartChallenge:
            SimulationSingleton::Get().GetChallengeSys().GetActivityManager().RestartMainChallenge(0);
            rVal = MIR_ExitMenu;
            break;

        case kCMC_ExitChallenge:
            // Leaves for the debug front end; the flow takes the menu down.
            SK8App->GetFlowMan().SendMessage(new Sk8::Flow::StateMessage_EnterDebugFE());
            break;

        case kCMC_AbandonChallenge:
        {
            cMsgAbandonChallenge msg(false);
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            rVal = MIR_ExitMenu;
            break;
        }

        case kCMC_StartFilmChallenge:
        {
            const unsigned __int64 challengeKey = StartFilmChallenge.CollectionKeyVector[StartFilmChallenge.EnumValue];
            SimulationSingleton::Get().GetChallengeSys().GetActivityManager().StartMainChallenge(challengeKey);
            rVal = MIR_ExitMenu;
            break;
        }

        case kCMC_RestartEvent:
        {
            cMsgRestartChallenge msg(0);
            SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
            rVal = MIR_ExitMenu;
            break;
        }

        default:
#line 268
            XCORE_ASSERT(0);
            break;
    }

    return rVal;
}

} // namespace Challenge
} // namespace Sk8
