// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cChallengeDebugMenu: debug menu of the challenge system.

#ifndef CHALLENGE_DEBUGMENU_CHALLENGEDEBUGMENU_H
#define CHALLENGE_DEBUGMENU_CHALLENGEDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"
#include "util/menu/menuutil.h"

class cMenuItem;

namespace Sk8 {
namespace Challenge {

/// Sort predicate on challenge keys: compares the DebugName attributes of the two challenges case-insensitively
/// (stricmp), a missing or empty name counting as "Challenge<N>"; ChallengeDebugNameSorter sorts the key list of the
/// menu with it.
struct SortByChallengeDebugName
{
    bool operator()(const unsigned __int64 idx1, const unsigned __int64 idx2) const;
};

/// Debug menu of the challenge system ("Challenge Menu"): a "Start New Challenge" choice of the challenge collections
/// (named by their DebugName attribute), win and lose the current challenge, a "Debug Pause Menu" section (resume,
/// restart, exit, abandon the main challenge, restart the event) and a "Film HUD Debug" section with a "Start Film
/// Challenge" choice; RebuildChallengeMenu fills the menu and its two choices, onCommand runs the eChallengeMenuCommand
/// of the chosen item (start or abandon a challenge through the challenge system's activity manager, restart through
/// cMsgRestartChallenge, exit through a debug front end flow message).
class cChallengeDebugMenu : public cMenu
{
public:
    /// Ids of the menu items; onCommand switches on them and asserts on any other.
    enum eChallengeMenuCommand
    {
        kCMC_StartNewChallenge = 0,
        kCMC_WinCurrentChallenge = 1,
        kCMC_LoseCurrentChallenge = 2,
        kCMC_ResumeChallenge = 3,
        kCMC_RestartChallenge = 4,
        kCMC_ExitChallenge = 5,
        kCMC_AbandonChallenge = 6,
        kCMC_StartFilmChallenge = 7,
        kCMC_RestartEvent = 8,
    };

private:
    cNullMenuItem TitleItem;
    cSpaceMenuItem SpaceItem;
    cCommandMenuItem WinCurrentChallenge;
    cCommandMenuItem LoseCurrentChallenge;
    Sk8::MenuUtil::tCollectionEnumMenuData StartNewChallenge;
    cNullMenuItem ReplicaPauseMenuTitleItem;
    cCommandMenuItem ResumeChallenge;
    cCommandMenuItem RestartChallenge;
    cCommandMenuItem AbandonChallenge;
    cCommandMenuItem ExitChallenge;
    cCommandMenuItem RestartEvent;
    cNullMenuItem FilmHUDMenuTitleItem;
    Sk8::MenuUtil::tCollectionEnumMenuData StartFilmChallenge;

public:
    cChallengeDebugMenu();

    virtual ~cChallengeDebugMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    void RebuildChallengeMenu();
};

/// Filters and sorter of challenge key lists (the menu's two choices use the global and the film filter):
/// GlobalChallengeFilter drops the challenges of global type eGlobalType_Full and the DebugOnly ones,
/// FilmChallengeFilter keeps only the eChallengeTypes_Film ones, OnlineChallengeFilter keeps only the
/// AvailableOnline ones and ChallengeDebugNameSorter sorts the keys with SortByChallengeDebugName.
void GlobalChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector);

void ChallengeDebugNameSorter(eastl::vector<unsigned __int64,eastl::allocator> &vector);

void FilmChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector);

void OnlineChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector);

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_DEBUGMENU_CHALLENGEDEBUGMENU_H
