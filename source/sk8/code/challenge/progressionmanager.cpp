// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The career progression manager: loads the challenge table (data\progression\progress.sp), opens
/// challenges as the player progresses, closes the ones won and runs the actions completing a
/// challenge triggers (unlocks, cellphone calls, sponsorships, cameraman moments, ROP movies).
/// Asserts and prints pass __LINE__: functions and those statements sit on their shipped lines.

#include "progressionmanager.h"

#include "activitymanager.h"
#include "locationmanager.h"
#include "progressiondata.h"
#include "audio/audiosystem.h"
#include "challenge/sk8challengesystem.h"
#include "be/be.h"
#include "be/be_common.h"
#include "be/be_eastereggs.h"
#include "be/be_fe.h"
#include "be/be_profile.h"
#include "be/be_stats.h"
#include "be/be_unlockables.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_unlock.h"
#include "be/bestates/online/bestate_adidaspromotion.h"
#include "be/map/be_mapmanager.h"
#include "challenge/stategraph/activity.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "entity/SkaterManager.h"
#include "entity/actor.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/ihudcomponent.h"
#include "generated/eventsys/messages/cmsgopenunlockcoverageoverlay.h"
#include "generated/eventsys/messages/cmsgopenunlockoverlay.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "generated/eventsys/messages/cmsgprogressdoboardsponsor.h"
#include "juice/juiceskatefemanager.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "main/sk8appman.h"
#include "rw/core/stdc/string.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/core/math/math.h"
#include "sim/nismanager.h"
#include "sim/sim.h"
#include "xcore/impl/fileloader.h"
#include "be/be_game.h"
#include <stdio.h>
#include <string.h>

using Sk8::BE::BackEndManager;
using Sk8::BE::CommonBackEnd;
using Sk8::BE::EasterEggsBackEnd;
using Sk8::BE::MapBackEndManager;
using Sk8::BE::ProfileBackEnd;
using Sk8::BE::StatsBackEnd;
using Sk8::BE::UnlockablesBackEnd;

typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerSingleton;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > JuiceSkateFEManagerSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;

#define SKATE_SHOPS_COLLECTION_KEY  0xE58158BBDB505754ull   // Attrib::StringToKey("skate_shops"): the skate shops' parent
#define TELEPORTERS_COLLECTION_KEY  0x7FE75C3527A2BE63ull   // Attrib::StringToKey("teleporters"): the teleporters' parent
#define JAM_CHALLENGE_KEY           0x1975901C72687AA1ull   // Attrib::StringToKey("fp_pe_jam01"): the last challenge

enum
{
    kChallengeNameLength = 32,      ///< Size of the name fields (mName, mPool, ...) of cImportedChallengeWrapper.
    kSponsorFlowDelay = 30,         ///< Frames between two queued sponsor challenges (Update).
    kDefaultCoveragePoints = 200,   ///< Coverage moment threshold of a challenge without required points.
    kNISLookupCount = 15,           ///< Entries of mNISLookupTable (ROP moments).
    kProChallengeCount = 10,        ///< Entries of mProChallenges (the pro pool).
    kProSkateMatchCount = 15,       ///< Entries of kProSkateMatchs.
    kBoardBrandCount = 10           ///< Entries of kBoardBrands.
};

const Sk8::Audio::eSk8Characters CAMERAMANCHARACTER = Sk8::Audio::eSk8Character_CameraMan;
const Sk8::Audio::eSk8Characters PHOTOGRAPHERCHARACTER = Sk8::Audio::eSk8Character_Photographer1;
const Sk8::Audio::eSk8Characters ANNOUNCERCHARACTER = Sk8::Audio::eSk8Character_Announcer;
const int RACEPASSING_SPEECH_EVENTID = 312;
const int RACEPASSED_SPEECH_EVENTID = 313;

/// The NIS of each ROP (rite of passage) moment, by DoROP index: the cutscene, or the movie to play
/// when it is an FMV.
cProgressionManager::tNIS_Lookup cProgressionManager::mNISLookupTable[kNISLookupCount] =
{
    { "", Sk8::FE::eMovie_Unknown, false }, { "", Sk8::FE::eMovie_Unknown, false },
    { "NIS_ROP_2002_shingo_S01_0", Sk8::FE::eMovie_Unknown, false }, { "ROP_2003", Sk8::FE::eMovie_ROP_2003, true },
    { "ROP_2004", Sk8::FE::eMovie_ROP_2004, true }, { "", Sk8::FE::eMovie_Unknown, true },
    { "ROP_2006", Sk8::FE::eMovie_ROP_2006, true }, { "ROP_2007", Sk8::FE::eMovie_ROP_2007, true },
    { "", Sk8::FE::eMovie_Unknown, true }, { "NIS_ROP_2009_MIKE_S01_0", Sk8::FE::eMovie_Unknown, false },
    { "NIS_ROP_2010_MIKE_S01_0", Sk8::FE::eMovie_Unknown, false }, { "ROP_2011", Sk8::FE::eMovie_ROP_2011, true },
    { "ROP_2012", Sk8::FE::eMovie_ROP_2012, true }, { "ROP_2013", Sk8::FE::eMovie_ROP_2013, true },
    { "ROP_2014", Sk8::FE::eMovie_ROP_2014, true }
};

/// The pro of each pro challenge and the speech event he plays for it (PlaySponsorSpeech).
cProgressionManager::tProChallengeSpeech cProgressionManager::mProChallenges[kProChallengeCount] =
{
    { "fp_a2_prochallenge01", Sk8::Audio::eSk8Character_Smith, 5008 }, { "fp_a2_prochallenge02", Sk8::Audio::eSk8Character_Rodriquez, 5021 },
    { "fp_a2_prochallenge03", Sk8::Audio::eSk8Character_Busenitz, 5019 }, { "fp_a2_prochallenge04", Sk8::Audio::eSk8Character_Cole, 5008 },
    { "fp_a2_prochallenge05", Sk8::Audio::eSk8Character_Boulala, 5017 }, { "fp_a2_prochallenge06", Sk8::Audio::eSk8Character_Kennedy, 5008 },
    { "fp_a2_prochallenge07", Sk8::Audio::eSk8Character_Caroll, 5007 }, { "fp_a2_prochallenge08", Sk8::Audio::eSk8Character_Hsu, 5013 },
    { "fp_a2_prochallenge09", Sk8::Audio::eSk8Character_Dill, 5020 }, { "fp_a2_prochallenge10", Sk8::Audio::eSk8Character_Haslam, 5006 }
};
/// The board sponsors (the names DoSponsorship and the sponsor flow use).
static const char *kBoardBrands[kBoardBrandCount] = { "planb", "mystery", "zero", "baker", "flip", "real", "alien", "almost", "girl", "enjoi" };
/// Hero / anti-hero points of each coverage moment (filled in by PopulateMetaData).
cProgressionManager::tLimit cProgressionManager::mCoverageMomentThresholds[cProgressionManager::eCoverageMoment_Total];

/// The pro skate challenges (fp_p1_skate01-15) and the pro each one is against; IncludeInCount says
/// whether GetNumberOfAvailableProSkateChallenges counts it.
tProSkateInfo kProSkateMatchs[kProSkateMatchCount] =
{
    { "john_rattray", "fp_p1_skate01", Attrib::StringToKey("fp_p1_skate01"), true }, { "Invalid", "fp_p1_skate02", Attrib::StringToKey("fp_p1_skate02"), false },
    { "Chris_haslam", "fp_p1_skate03", Attrib::StringToKey("fp_p1_skate03"), true }, { "jason_dill", "fp_p1_skate04", Attrib::StringToKey("fp_p1_skate04"), true },
    { "mike_carroll", "fp_p1_skate05", Attrib::StringToKey("fp_p1_skate05"), true }, { "rob_dyrdek", "fp_p1_skate06", Attrib::StringToKey("fp_p1_skate06"), true },
    { "ryan_smith", "fp_p1_skate07", Attrib::StringToKey("fp_p1_skate07"), true }, { "pj_ladd", "fp_p1_skate08", Attrib::StringToKey("fp_p1_skate08"), true },
    { "pat_duffy", "fp_p1_skate09", Attrib::StringToKey("fp_p1_skate09"), true }, { "rhyan_gallant", "fp_p1_skate10", Attrib::StringToKey("fp_p1_skate10"), true },
    { "Colin_Mckay", "fp_p1_skate11", Attrib::StringToKey("fp_p1_skate11"), true }, { "terry_kennedy", "fp_p1_skate12", Attrib::StringToKey("fp_p1_skate12"), true },
    { "Chris_Cole", "fp_p1_skate13", Attrib::StringToKey("fp_p1_skate13"), true }, { "Jerry_Hsu", "fp_p1_skate14", Attrib::StringToKey("fp_p1_skate14"), true },
    { "Dennis_busenitz", "fp_p1_skate15", Attrib::StringToKey("fp_p1_skate15"), true }

};  // 0x84142278: its dynamic initializer (the keys)

static cVarBoolRef kEnableNotifications("Challenge_Progression", "kEnableNotifications", "Enable t-mobile", true, NULL);
static cVarBoolRef kEnableROP("Challenge_Progression", "kEnableROP", "Enable ROP", true, NULL);
static cVarBoolRef kUseHeroPath("Challenge_Progression", "kUseHeroPath", "Use Hero Path", true, NULL);
static cVarCallbackRef __AdvanceNextChallenge("Challenge_Progression", "AdvanceNextChallenge", "Advance to Next Challenge", AdvanceNextChallenge, NULL);
/// Debug console command: advances the career to the first open challenge of the hero path (with
/// kUseHeroPath) or the anti-hero path (else to the first open challenge). \param ptr Unused.
// 0x82A153E0
void AdvanceNextChallenge(void *ptr)
{
    cProgressionManager::tImportedChallengeVector list;
    ProgressionManagerSingleton::Get().GetOpenChallenges(&list);

    if (list.size() != 0)
    {
        // The first open challenge of the hero or anti-hero path, else the first open one.
        unsigned int next = 0;
        for (unsigned int i = 0; i < list.size(); ++i)
        {
            if ((kUseHeroPath && list[i]->mPath == Sk8::BE::eMapProgCategory_Hero) || list[i]->mPath == Sk8::BE::eMapProgCategory_AntiHero)
            {
                next = i;
                break;
            }
        }
        ProgressionManagerSingleton::Get().AdvanceToChallenge(list[next]->mKey);
    }
}




/// Debug console command: advances the career to the skateboarder pro pool (he_a2_photo01).
// 0x82A15598
void AdvanceSkaterboardProPool(void *ptr)
{
    ProgressionManagerSingleton::Get().AdvanceToChallenge(Attrib::StringToKey("he_a2_photo01"));
}
/// Debug console command: advances the career to the Thrasher pro pool (ah_a2_photo01).
// 0x82A15630
void AdvanceThrasherProPool(void *ptr)
{
    ProgressionManagerSingleton::Get().AdvanceToChallenge(Attrib::StringToKey("ah_a2_photo01"));
}





/// Makes the manager without a career loaded (LoadBinaryData loads one): builds the sorted lists
/// of the unlockable free-skate locations, the skate shops and the teleporters.
// 0x82A0B050
cProgressionManager::cProgressionManager()
    : mFileHead(NULL), mCachedAllChallengeCount(0), mCachedCompleteChallengeIndex(-1), mChallengeIndex(-1)
    , mActionIndex(-1), mActionType(eActionType_None), mState(eStateNormal)
{
    const char *kUnlockableLocations[9] =
    {
        "he_u5_regspark01", "he_a4_planbwarehouse01", "he_p3_mansionpool01", "he_p5_artgallery01",
        "ah_u4_diypark01", "ah_p3_spillwaypark01", "ah_p5_matrixelevator01", "fp_pe_megacompound01",
        "fp_pe_stadiumfences01"
    };

    for (int i = 0; i < 9; ++i)
        mUnlockableLocations.push_back(UnlockablesBackEnd::GetStringHash(kUnlockableLocations[i]));
    eastl::sort(mUnlockableLocations.begin(), mUnlockableLocations.end());   // ShouldLocationBeOpen searches it

    // The skate shops and teleporters (the debug-only ones left out): always open in free skate.
    eastl::vector<unsigned __int64> shopKeys;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), SKATE_SHOPS_COLLECTION_KEY, shopKeys);
    for (eastl::vector<unsigned __int64>::iterator it = shopKeys.begin(); it != shopKeys.end(); ++it)
    {
        Attrib::Gen::challenges shopChallenge(*it, 0);
        if (!shopChallenge.DebugOnly())
            mShopChallenges.push_back(*it);
    }
    eastl::sort(mShopChallenges.begin(), mShopChallenges.end());

    eastl::vector<unsigned __int64> teleporterKeys;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), TELEPORTERS_COLLECTION_KEY, teleporterKeys);
    for (eastl::vector<unsigned __int64>::iterator it = teleporterKeys.begin(); it != teleporterKeys.end(); ++it)
    {
        Attrib::Gen::challenges teleporterChallenge(*it, 0);
        if (!teleporterChallenge.DebugOnly())
            mTeleporterChallenges.push_back(*it);
    }
    eastl::sort(mTeleporterChallenges.begin(), mTeleporterChallenges.end());
}



























/// Unloads the challenge table.
// 0x829FB6F8
cProgressionManager::~cProgressionManager()
{
    UnloadBinaryData();
}
/// Per frame: wins the next sponsor challenge queued by the sponsor flow, unless paused.
// 0x82A144C8
void cProgressionManager::Update()
{
    static int frameCount = 0;

    if (PauseManSingleton::Get().IsPaused(Sk8::kPAUSE_FLAG_ALL))
    {
        frameCount = 0;
        return;
    }

    // One queued sponsor challenge at a time: none while an action runs, and kSponsorFlowDelay
    // frames after the previous one.
    ++frameCount;
    if (mSponsorFlowQueue.size() != 0 && mActionType == eActionType_None && frameCount > kSponsorFlowDelay)
    {
        int index = mSponsorFlowQueue.front();
        frameCount = 0;
        mSponsorFlowQueue.pop();

        ProgressionManagerSingleton::Get().WinChallenge(mAllChallenges[index]->mName);
        ProgressionManagerSingleton::Get().CloseChallenge();
    }
}

/// Debug: wins the open challenges in order until the challenge key (Attrib::StringToKey of its
/// name) is open, then wins it too.
// 0x82A14658
void cProgressionManager::AdvanceToChallenge(unsigned __int64 key)
{
    while (!ShouldBeOpen(key) && mOpenChallenges.size() != 0)
    {
        WinChallenge(mOpenChallenges[0]->mName);
        CloseChallenge();
    }

    if (ShouldBeOpen(key))
    {
        WinChallenge(mAllChallenges[FindIndex(key)]->mName);
        CloseChallenge();
    }
}



/// The number of challenges in the table.
// 0x829E7D38
int cProgressionManager::HowManyChallenges()
{
    return mCachedAllChallengeCount;
}
/// Whether every challenge of the table is completed.
// 0x829F7CD0
bool cProgressionManager::IsProgressionCompleted()
{
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (!IsChallengeCompleted(mAllChallenges[i]->mName))
            return false;
    }
    return true;
}




/// The table index of the challenge challengeName, or -1.
// 0x829F24E0
int cProgressionManager::FindIndex(const char *challengeName)
{
    return FindIndex(Attrib::StringToKey(challengeName));
}

/// The table index of the challenge key, or -1.
// 0x829EC390
int cProgressionManager::FindIndex(unsigned __int64 key)
{
    int index = -1;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (key == mAllChallenges[i]->mKey)
        {
            index = i;
            break;
        }
    }
    return (index < mCachedAllChallengeCount) ? index : -1;
}
/// Whether the challenge key is open: in free skate the shops and the unlocked teleporters, in the
/// career the open challenges (ShouldBeOpen(int)); any challenge at an unlocked location
/// (ShouldLocationBeOpen) is open as well.
// 0x829FB848
bool cProgressionManager::ShouldBeOpen(unsigned __int64 key)
{
    bool isOpen;
    if (static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_NoProfileFreeSkate || static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_ProfileFreeSkate)
        isOpen = ShouldBeOpenFreeskate(key);
    else
        isOpen = ShouldBeOpen(FindIndex(key));

    if (!isOpen)
    {
        Attrib::Gen::challenges challenge(key, 0);
        return ShouldLocationBeOpen(challenge.Name());
    }
    return isOpen;
}















/// Whether the challenge challengeName is open (see ShouldBeOpen(unsigned __int64)).
// 0x829FB960
bool cProgressionManager::ShouldBeOpen(const char *challengeName)
{
    return ShouldBeOpen(Attrib::StringToKey(challengeName));
}
/// Whether the challenge at challenge_index of the table is open in the career (see the body).
/// Everything is with the unlock-all cheats.
// 0x829F2530
bool cProgressionManager::ShouldBeOpen(const int challenge_index)
{
    // It must be in the open list and not completed (an own-the-spot challenge stays open when
    // completed).
    if (challenge_index < 0 || challenge_index >= mCachedAllChallengeCount)
        return false;
    if (kBEUnlockAll || JuiceSkateFEManagerSingleton::Get().GetUnlockAll())
        return true;

    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        cImportedChallengeWrapper *challenge = mOpenChallenges[i];
        bool isCompleted = IsChallengeCompleted(challenge_index);
        if (challenge->mKey == mAllChallenges[challenge_index]->mKey)
        {
            if (challenge->mType == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
                return true;
            return !isCompleted;
        }
    }
    return false;
}


















/**
  \brief Whether the challenges at the free-skate location name are open: the location must be one
         of the unlockable locations and be unlocked (or the free-skate unlock easter eggs on).
  \param name  The location's challenge name.
  \return      True when it is open.
*/
// 0x829F7DD8
bool cProgressionManager::ShouldLocationBeOpen(const char *name)
{
    if (name == NULL)
        return false;

    const unsigned int hash = UnlockablesBackEnd::GetStringHash(name);
    tUnlockableLocations::iterator it = eastl::lower_bound(mUnlockableLocations.begin(), mUnlockableLocations.end(), hash);
    const bool isUnlockable = (it != mUnlockableLocations.end()) && (*it == hash);
    if (!isUnlockable)
        return false;

    EasterEggsBackEnd *easterEggs = static_cast<EasterEggsBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_EASTEREGGS));
    return easterEggs->IsEasterEggUnlocked(EASTER_FREESKATE_LOCATIONSUNLOCK, true)
        || easterEggs->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, true)
        || static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES))->IsUnlocked(UnlockablesBackEnd::eUNLOCK_LOCATIONS, hash);
}










/**
  \brief Whether a challenge is open in free skate: the skate shops always; the teleporters when
         unlocked (or the free-skate unlock easter eggs on); nothing else.
  \param challengeKey  The challenge (Attrib::StringToKey of its name).
  \return              True when it is open.
*/
// 0x829F7F28
bool cProgressionManager::ShouldBeOpenFreeskate(unsigned __int64 challengeKey)
{
    eastl::vector<unsigned __int64>::iterator it = eastl::lower_bound(mShopChallenges.begin(), mShopChallenges.end(), challengeKey);
    const bool isShop = (it != mShopChallenges.end()) && (*it == challengeKey);
    if (isShop)
        return true;

    // (The shipped code tests the teleporter search against the end of the shop list.)
    it = eastl::lower_bound(mTeleporterChallenges.begin(), mTeleporterChallenges.end(), challengeKey);
    const bool isTeleporter = (it != mShopChallenges.end()) && (*it == challengeKey);
    if (!isTeleporter)
        return false;

    EasterEggsBackEnd *easterEggs = static_cast<EasterEggsBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_EASTEREGGS));
    if (easterEggs->IsEasterEggUnlocked(EASTER_FREESKATE_LOCATIONSUNLOCK, true) || easterEggs->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, true))
        return true;

    Attrib::Gen::challenges challenge(challengeKey, 0);
    return static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES))->IsUnlocked(UnlockablesBackEnd::eUNLOCK_CHALLENGES, UnlockablesBackEnd::GetStringHash(challenge.Name()));
}










/// Whether the challenge at challenge_index belongs to the pool s1 (neither name empty).
// 0x829EC460
bool cProgressionManager::IsChallengePool(const char *s1, int challenge_index)
{
    const char *s2 = mAllChallenges[challenge_index]->mPool;
    if (s1 == NULL || s1[0] == '\0' || s2 == NULL || s2[0] == '\0')
        return false;
    return strncmp(s1, s2, kChallengeNameLength) == 0;
}


/// The challenge that ends the basic tutorial flow (the same in the demo).
// 0x829E7D48
const char *cProgressionManager::GetLastBasicTutorialFlowChallenge()
{
    if (kbEnableDownloadableDEMO)
        return "he_u1_film01";
    else
        return "he_u1_film01";
}





/// The current challenge was lost: no challenge is current any more.
// 0x82A11380
void cProgressionManager::LoseChallenge(const char *challengeName)
{
    mChallengeIndex = -1;
    UpdateMiniMapIcons();
}




/// Adds the hero / anti-hero reward points of the current challenge to the profile; the unlock
/// overlay gets the points from before.
// 0x829F8130
void cProgressionManager::WinChallenge_UpdateProgressionPoints()
{
    ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

    XCORE_ASSERT(profileBackEnd);
    int heroPoints = profileBackEnd->GetHeroPoints();
    int antiHeroPoints = profileBackEnd->GetAntiHeroPoints();

    Sk8::BackEndState_Unlock *unlockOverlay = static_cast<Sk8::BackEndState_Unlock *>(StateManagerSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_UnlockOverlay));
    unlockOverlay->SetOldHeroPoints(heroPoints);
    unlockOverlay->SetOldAntiHeroPoints(antiHeroPoints);

    profileBackEnd->SetHeroPoints(heroPoints + mAllChallenges[mChallengeIndex]->mRewardHeroPoints);
    profileBackEnd->SetAntiHeroPoints(antiHeroPoints + mAllChallenges[mChallengeIndex]->mRewardAntiHeroPoints);
}


/// The challenge challengeName was won: makes it current, pays its reward cash and, the first time,
/// its points (own-the-spot challenges are completed here, the others by CloseChallenge). A
/// challenge won again only updates the open list.
// 0x82A13188
void cProgressionManager::WinChallenge(const char *challengeName)
{
    if (mCachedAllChallengeCount == 0)
        return;

    // The open challenges are not new any more.
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
        unlockables->ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_CHALLENGES, UnlockablesBackEnd::GetStringHash(mOpenChallenges[i]->mName));

    mChallengeIndex = FindIndex(challengeName);
    if (mChallengeIndex < 0)
        return;

    static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->AddToCash(GetRewardCash(mAllChallenges[mChallengeIndex]->mKey));

    if (IsChallengeCompleted(mChallengeIndex))
    {
        UpdateOpenChallenges();
        return;
    }

    if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
    {
        ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        StatsBackEnd *stats = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_STATS));
        if (!profile->IsChallengeCompleted(mChallengeIndex))
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Own_A_Spot, 1.0f, false);
        profile->MarkChallengeCompleted(mChallengeIndex, true);
        stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Completed, 1.0f, false);
        UpdateOwnTheSpotRewardActions(challengeName);

        if (mOpenChallenges.size() != 0)
        {
            mCachedCompleteChallengeIndex = mChallengeIndex;
            if (mCachedCompleteChallengeIndex >= 0)
                DoCompletionAction();
        }
    }

    WinChallenge_UpdateProgressionPoints();
    UpdateProBoardRewardActions(challengeName);
}























/**
  \brief Ends the current challenge. A challenge won for the first time is marked completed, counted
         in the statistics (not in the tutorial game mode), its minimap icon removed (own-the-spot
         challenges keep theirs) and its completion actions started; otherwise only the minimap
         icons are updated.
*/
// 0x82A13470
void cProgressionManager::CloseChallenge()
{
    if (mCachedAllChallengeCount == 0)
        return;

    if (mChallengeIndex < 0 || IsChallengeCompleted(mChallengeIndex))
    {
        UpdateMiniMapIcons();
        return;
    }

    static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->MarkChallengeCompleted(mChallengeIndex, true);

    const bool isTutorial = static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_Tutorial;





















    XCORE_PRINT("FE", "mAllChallenges[mChallengeIndex]->mType = %d", mAllChallenges[mChallengeIndex]->mType);
    if (mAllChallenges[mChallengeIndex]->mType >= Sk8::Challenge::eChallengeTypes_Tutorial && !isTutorial)
    {
        StatsBackEnd *stats = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_STATS));
        stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Completed, 1.0f, false);
        if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_Film)
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Film_Completed, 1.0f, false);
        if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_Photo)
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Photo_Completed, 1.0f, false);
        if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_Pro)
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Pro_Completed, 1.0f, false);
        if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_Tutorial)
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Tutorial, 1.0f, false);
        if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_DeathRace)
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Race_Completed, 1.0f, false);
        if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_BestTrick
            || mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_Jam
            || mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_MegaRamp
            || mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_StreetSkating)
        {
            stats->UpdateStats(StatsBackEnd::eStatistic_Challenge_Contest_Completed, 1.0f, false);
        }
    }

    EvaluateProChallengeState();

    if (mAllChallenges[mChallengeIndex]->mType != Sk8::Challenge::eChallengeTypes_OwnTheSpot)
        static_cast<MapBackEndManager *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP))->RemoveChallengeIcon(mAllChallenges[mChallengeIndex]->mKey);

    if (mOpenChallenges.size() != 0)
    {
        mCachedCompleteChallengeIndex = mChallengeIndex;
        if (mCachedCompleteChallengeIndex >= 0)
            DoCompletionAction();
    }
}













/**
  \brief Opens the pro challenges of the pool when the player qualifies for them: the open list
         becomes the challenges of the pool whose points and prerequisites are met.
  \param pool  The pool's name (the "x..." pool of a pro challenge).
  \return      True when the pool was opened; false when the pro pool was passed before, a challenge
               of the pool is completed already, or none qualifies.
*/
// 0x82A05818
bool cProgressionManager::DoProChallengeState(const char *pool)
{
    tImportedChallengeVector prochallenges;
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (profile->HasPassedProPool())
        return false;

    int heroPoints = 0;
    int antiHeroPoints = 0;
    if (profile != NULL)
    {
        heroPoints = profile->GetHeroPoints();
        antiHeroPoints = profile->GetAntiHeroPoints();
    }

    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *challenge = mAllChallenges[i];

        XCORE_ASSERT_MSG(challenge != NULL, "wtf - null challenge pointer");

        // Either path's points qualify for the pool.
        bool hasPoints = heroPoints >= challenge->mRequiredHeroPoints || antiHeroPoints >= challenge->mRequiredAntiHeroPoints;
        bool prereqsPassed = ArePrereqsPassed(i);
        if (IsChallengePool(pool, i) && hasPoints && prereqsPassed)
        {
            if (IsChallengeCompleted(i))
                return false;
            prochallenges.push_back(challenge);
        }
    }

    if (prochallenges.size() == 0)
        return false;

    mOpenChallenges.clear();
    mOpenChallenges = prochallenges;
    return true;
}





/// Passes the pro pool (the board sponsor choice comes next) once one of its challenges is completed.
// 0x82A0B5D8
void cProgressionManager::EvaluateProChallengeState()
{
    tImportedChallengeVector proChallenges;
    GetOpenChallenges(Sk8::BE::eMapProgCategory_Pro, &proChallenges);

    if (proChallenges.size() != 0)
    {
        ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        for (unsigned int i = 0; i < proChallenges.size(); ++i)
        {
            if (profile->IsChallengeCompleted(FindIndex(proChallenges[i]->mName)))
            {
                profile->SetPassedProPool(true);
                mState = eStateBoardSponsor;
                break;
            }
        }
    }
}

/**
  \brief Rebuilds the open list for the progression state UpdateOpenChallenges_normal picks: the pro
         pool, a sponsor challenge (the non-path challenges stay open meanwhile) or the end game;
         the available pro skate challenge is added and every open challenge unlocked.
*/
// 0x82A11390
void cProgressionManager::UpdateOpenChallenges()
{
    mState = eStateNormal;
    UpdateOpenChallenges_normal();

    switch (mState)
    {
    case eStateNormal:
        break;

    case eStateProChallenge:
    case eStateBoardSponsor:
        UpdateOpenChallenges_prochallenge();
        break;

    case eStateShoeSponsor:
    {
        UpdateOpenChallenges_SponsorPinchPoint();
        int index = FindIndex("xx_shoe_sponsorship");





        XCORE_ASSERT(index != -1);
        mOpenChallenges.push_back(mAllChallenges[index]);
        break;
    }

    case eStateWheelSponsor:
    {
        UpdateOpenChallenges_SponsorPinchPoint();
        int index = FindIndex("xx_wheel_sponsorship");

        XCORE_ASSERT(index != -1);
        mOpenChallenges.push_back(mAllChallenges[index]);
        break;
    }

    case eStateTruckSponsor:
    {
        UpdateOpenChallenges_SponsorPinchPoint();
        int index = FindIndex("xx_truck_sponsorship");

        XCORE_ASSERT(index != -1);
        mOpenChallenges.push_back(mAllChallenges[index]);
        break;
    }

    case eStateGameComplete:
        UpdateOpenChallenges_GameComplete();
        break;

    default:



        XCORE_ASSERT_MSG(false, "no state.. bad news");
        break;
    }

    UpdateOpenChallenges_proskatechallenge();
    PrintOpenChallenges();

    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CHALLENGES, UnlockablesBackEnd::GetStringHash(mOpenChallenges[i]->mName));
}






/**
  \brief Rebuilds the minimap's challenge icons: the train stations (not in the demo), the open
         challenges (own-the-spot challenges once their spot is found) and the skate shops; pinch
         points (the last open challenge of a path, the pro challenges while the pro pool is open,
         the jam) are marked.
*/
// 0x82A0B700
void cProgressionManager::UpdateMiniMapIcons()
{
    eastl::vector<unsigned __int64> keys;
    MapBackEndManager *map = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_MAP));

    if (!kbEnableDownloadableDEMO)
    {
        AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), Attrib::StringToKey("train_stations"), keys);
        for (eastl::vector<unsigned __int64>::iterator it = keys.begin(); it != keys.end(); ++it)
        {
            unsigned __int64 key = *it;
            map->AddChallengeIcon(SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(key), false);
        }
    }

    if (mCachedAllChallengeCount == 0)
        return;

    for (int i = 0; i < mCachedAllChallengeCount; ++i)
        map->RemoveChallengeIcon(mAllChallenges[i]->mKey);

    tImportedChallengeVector heroChallenges;
    tImportedChallengeVector antiHeroChallenges;
    GetOpenChallenges(Sk8::BE::eMapProgCategory_Hero, &heroChallenges);
    GetOpenChallenges(Sk8::BE::eMapProgCategory_AntiHero, &antiHeroChallenges);

    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        ChallengeRuntime::cActivity *activity = SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(mOpenChallenges[i]->mKey);
        UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
        if (activity == NULL)
            continue;

        bool isPinchPoint = false;
        if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
        {
            if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT, UnlockablesBackEnd::GetStringHash(mOpenChallenges[i]->mName)))
                continue;
        }
        else
        {
            if (heroChallenges.size() == 1 && mOpenChallenges[i]->mKey == heroChallenges[0]->mKey)
                isPinchPoint = true;
            if (antiHeroChallenges.size() == 1 && mOpenChallenges[i]->mKey == antiHeroChallenges[0]->mKey)
                isPinchPoint = true;
            if (IsProPoolOpen() && activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro)
                isPinchPoint = true;
            if (activity->GetBase().GetCollection() == JAM_CHALLENGE_KEY)
                isPinchPoint = true;
        }
        map->AddChallengeIcon(activity, isPinchPoint);
    }

    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), Attrib::StringToKey("skate_shops"), keys);
    for (eastl::vector<unsigned __int64>::iterator it = keys.begin(); it != keys.end(); ++it)
    {
        unsigned __int64 key = *it;
        ChallengeRuntime::cActivity *activity = SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
        map->AddChallengeIcon(activity, IsChallengePinchPoint(key));
    }

    FrontEndManagerSingleton::Get().GetHudManager().RefreshMiniMap();   // 10/10 (HUD2): FrontEndManagerSingleton::Get().GetHUDManager2().GetHUD(Sk8::HUD::eHUDComponent_MiniMap).Refresh();
}





























/// Open list while the pro pool is open: the uncompleted pro challenges ("x..." pools), and the
/// challenges off the hero and anti-hero paths whose points and prerequisites are met (own-the-spot
/// challenges always).
// 0x82A05B00
void cProgressionManager::UpdateOpenChallenges_prochallenge()
{
    mOpenChallenges.clear();

    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *challenge = mAllChallenges[i];
        if (!IsChallengeCompleted(i) && challenge->IsProChallenge())
        {
            mOpenChallenges.push_back(challenge);
        }
        else if (challenge->mPath != Sk8::BE::eMapProgCategory_Hero && challenge->mPath != Sk8::BE::eMapProgCategory_AntiHero)
        {
            ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            int heroPoints = profile->GetHeroPoints();
            int antiHeroPoints = profile->GetAntiHeroPoints();
            bool prereqsPassed = ArePrereqsPassed(i);
            bool hasPoints = heroPoints >= challenge->mRequiredHeroPoints && antiHeroPoints >= challenge->mRequiredAntiHeroPoints;
            if ((!IsChallengeCompleted(i) && hasPoints && prereqsPassed) || mAllChallenges[i]->mType == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
                mOpenChallenges.push_back(challenge);
        }
    }
}





/**
  \brief Rebuilds the open list in the normal progression state and picks the next state: a sponsor
         choice when one is unlocked and not picked (board after the pro pool, then shoe, truck,
         wheel), the end game once the jam is completed, the pro pool when a pro challenge
         qualifies; otherwise every uncompleted challenge whose points and prerequisites are met
         (and the own-the-spot challenges) opens. Not in the tutorial game mode.
*/
// 0x82A0BEA0
void cProgressionManager::UpdateOpenChallenges_normal()
{
    tImportedChallengeVector old_list(mOpenChallenges);
    mOpenChallenges.clear();

    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    const bool isTutorial = static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_Tutorial;
    const int heroPoints = profile->GetHeroPoints();
    const int antiHeroPoints = profile->GetAntiHeroPoints();
    const bool hasPassedProPool = profile->HasPassedProPool();
    const bool boardUnlocked = unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Board"));
    const bool boardPicked = profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Board);
    const bool shoeUnlocked = unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Shoe"));
    const bool shoePicked = profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Shoe);
    const bool truckUnlocked = unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Truck"));
    const bool truckPicked = profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Truck);
    const bool wheelUnlocked = unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Wheel"));
    const bool wheelPicked = profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Wheel);
    const bool isJamCompleted = IsChallengeCompleted("fp_pe_jam01");

    if (hasPassedProPool && boardUnlocked && !boardPicked && !isTutorial)
        mState = eStateBoardSponsor;
    else if (shoeUnlocked && !shoePicked && !isTutorial)
        mState = eStateShoeSponsor;
    else if (truckUnlocked && !truckPicked && !isTutorial)
        mState = eStateTruckSponsor;
    else if (wheelUnlocked && !wheelPicked && !isTutorial)
        mState = eStateWheelSponsor;
    else if (isJamCompleted && !isTutorial)
        mState = eStateGameComplete;
    else
    {
        for (int i = 0; i < mCachedAllChallengeCount; ++i)
        {
            cImportedChallengeWrapper *challenge = mAllChallenges[i];


















            XCORE_ASSERT_MSG(challenge != NULL, "wtf - null challenge pointer");
            bool prereqsPassed = ArePrereqsPassed(i);
            bool hasPoints = heroPoints >= challenge->mRequiredHeroPoints && antiHeroPoints >= challenge->mRequiredAntiHeroPoints;

            // A qualifying pro challenge opens the pro pool instead (once).
            bool openProPool = false;
            if (challenge->IsProChallenge() && !hasPassedProPool && hasPoints && prereqsPassed && !IsChallengeCompleted(i))
                openProPool = DoProChallengeState(challenge->mPool);
            if (openProPool)
            {
                mState = eStateProChallenge;



                XCORE_PRINT("ChallengePrereq", "opening pro pool\n ");
                break;
            }

            if (!IsChallengeCompleted(i) && hasPoints && prereqsPassed)
            {
                mOpenChallenges.push_back(challenge);


                XCORE_PRINT("ChallengePrereq", "opening: %s \t\tprereq %s points %s\n ", challenge->mName, "PASS", "PASS");
            }
            else if (mAllChallenges[i]->mType == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
            {
                mOpenChallenges.push_back(challenge);

                XCORE_PRINT("ChallengePrereq", "opening: %s \t\tprereq %s points %s\n ", challenge->mName, prereqsPassed ? "PASS" : "FAIL", hasPoints ? "PASS" : "FAIL");
            }
        }
    }

    FilterOpenChallengesBy_ExclusionPool();
    FilterOpenChallengesBy_Rank();

    XCORE_PRINT("ChallengePrereq", "Opened : %d challenges\n ", mOpenChallenges.size());
}
// 0x82A05D50
void cProgressionManager::UpdateOpenChallenges_SponsorPinchPoint()
{
    // Open list while a sponsor is chosen: the challenges off the hero and anti-hero paths whose
    // points and prerequisites are met (own-the-spot challenges always).
    mOpenChallenges.clear();

    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *challenge = mAllChallenges[i];
        if (challenge->mPath != Sk8::BE::eMapProgCategory_Hero && challenge->mPath != Sk8::BE::eMapProgCategory_AntiHero)
        {
            ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            int heroPoints = profile->GetHeroPoints();
            int antiHeroPoints = profile->GetAntiHeroPoints();
            bool prereqsPassed = ArePrereqsPassed(i);
            bool hasPoints = heroPoints >= challenge->mRequiredHeroPoints && antiHeroPoints >= challenge->mRequiredAntiHeroPoints;
            if ((!IsChallengeCompleted(i) && hasPoints && prereqsPassed) || mAllChallenges[i]->mType == Sk8::Challenge::eChallengeTypes_OwnTheSpot)
                mOpenChallenges.push_back(challenge);
        }
    }
}






/// Open list once the game is complete: every uncompleted challenge (and own-the-spot challenge)
/// whose points and prerequisites are met, except the pro skate challenges.
// 0x82A05F58
void cProgressionManager::UpdateOpenChallenges_GameComplete()
{
    mOpenChallenges.clear();

    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *challenge = mAllChallenges[i];

        XCORE_ASSERT(challenge != 0);
        if ((!IsChallengeCompleted(i) || challenge->mType == Sk8::Challenge::eChallengeTypes_OwnTheSpot) && !IsProSkateChallenge(challenge))
        {
            ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            int heroPoints = profile->GetHeroPoints();
            int antiHeroPoints = profile->GetAntiHeroPoints();
            bool prereqsPassed = ArePrereqsPassed(i);
            bool hasPoints = heroPoints >= challenge->mRequiredHeroPoints && antiHeroPoints >= challenge->mRequiredAntiHeroPoints;
            if (prereqsPassed && hasPoints)
                mOpenChallenges.push_back(challenge);
        }
    }
}



















/// Keeps the open hero (anti-hero) path challenges only at the player's hero (anti-hero) rank; the
/// other paths' challenges stay. Not once the game is complete.
// 0x82A06190
void cProgressionManager::FilterOpenChallengesBy_Rank()
{
    if (mState == eStateGameComplete)
        return;

    tImportedChallengeVector old_open(mOpenChallenges);
    mOpenChallenges.clear();

    ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));




    XCORE_ASSERT(profileBackEnd);
    ProfileBackEnd::eProgressionRank heroRank = profileBackEnd->GetHeroRank();
    ProfileBackEnd::eProgressionRank antiHeroRank = profileBackEnd->GetAntiHeroRank();

    for (unsigned int i = 0; i < old_open.size(); ++i)
    {
        bool isHero = old_open[i]->mPath == Sk8::BE::eMapProgCategory_Hero;
        bool isAntiHero = old_open[i]->mPath == Sk8::BE::eMapProgCategory_AntiHero;
        bool isHeroRank = old_open[i]->mRank == heroRank;
        bool isAntiHeroRank = old_open[i]->mRank == antiHeroRank;
        if (isHero && isHeroRank)
            mOpenChallenges.push_back(old_open[i]);
        else if ((isAntiHero && isAntiHeroRank) || (!isHero && !isAntiHero))
            mOpenChallenges.push_back(old_open[i]);
    }
}










/// Drops the open challenges whose pool another open challenge excludes (mExcludesPool).
// 0x82A06428
void cProgressionManager::FilterOpenChallengesBy_ExclusionPool()
{
    char exclusions[5][kChallengeNameLength];
    int exclusionCount = 0;
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        if (strlen(mOpenChallenges[i]->mExcludesPool) != 0)
        {
            sprintf(exclusions[exclusionCount], "%s", mOpenChallenges[i]->mExcludesPool);
            ++exclusionCount;
        }
    }

    if (exclusionCount != 0)
    {
        tImportedChallengeVector new_open;
        for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
        {
            bool isIncluded = true;
            for (int j = 0; j < exclusionCount; ++j)
            {
                if (strncmp(mOpenChallenges[i]->mPool, exclusions[j], kChallengeNameLength) == 0)
                    isIncluded = false;
            }
            if (isIncluded)
                new_open.push_back(mOpenChallenges[i]);
        }

        mOpenChallenges.clear();
        mOpenChallenges = new_open;
    }
}













/// Whether the challenge key is completed (by its name's table index).
// 0x829F26A0
bool cProgressionManager::IsChallengeCompleted(unsigned __int64 key)
{
    Attrib::Gen::challenges activity(key, 0);
    return IsChallengeCompleted(activity.Name());
}








/// Whether the challenge challenge_name is completed.
// 0x829F27D0
bool cProgressionManager::IsChallengeCompleted(const char *challenge_name)
{
    return IsChallengeCompleted(FindIndex(challenge_name));
}








/// Whether the challenge at index of the table is completed in the profile.
// 0x829E7D88
bool cProgressionManager::IsChallengeCompleted(int index)
{
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    return profile != NULL && index >= 0 && profile->IsChallengeCompleted(index);
}





/**
  \brief Whether the prerequisites of the challenge at index are completed: its prerequisite or its
         "or" prerequisite (when it has either), and its "and" prerequisite (when it has one).
*/
// 0x829F2870
bool cProgressionManager::ArePrereqsPassed(int index)
{
    cImportedChallengeWrapper *challenge = mAllChallenges[index];
    int prereqIndex = FindIndex(challenge->mPrereqChallenge);
    int orPrereqIndex = FindIndex(challenge->mOrPrereqChallenge);
    int andPrereqIndex = FindIndex(challenge->mAndPrereqChallenge);

    bool hasNoPrereq = prereqIndex < 0 && orPrereqIndex < 0;
    bool prereqPassed = prereqIndex >= 0 && IsChallengeCompleted(prereqIndex);
    bool orPrereqPassed = orPrereqIndex >= 0 && IsChallengeCompleted(orPrereqIndex);
    bool andPrereqPassed = andPrereqIndex < 0 || IsChallengeCompleted(andPrereqIndex);

    return (hasNoPrereq || prereqPassed || orPrereqPassed) && andPrereqPassed;
}

/// Loads the challenge table of the game mode, registers the message handlers and opens the first
/// challenges.
// 0x82A12888
void cProgressionManager::LoadBinaryData()
{
    // The table: tutorial_progress.sp in the tutorial, progress.sp (demo_progress.sp in the demo)
    // in single player; nothing in the other modes.
    UnloadBinaryData();

    mMsgActionDoneHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &cProgressionManager::ReceiveActionDoneMessage, 0);
    mMsgSponsorFlowHandler = SimulationSingleton::Get().GetBroadcaster().AddHandler(this, &cProgressionManager::ReceiveSponsorFlowMessage, 0);
    mAllChallenges.reserve(ProfileBackEnd::NUM_CHALLENGES);

    char fullPath[512];
    if (static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_Tutorial)
        rw::core::stdc::Sprintf(fullPath, "data\\progression\\tutorial_progress.sp");
    else if (static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_SinglePlayer)
        rw::core::stdc::Sprintf(fullPath, kbEnableDownloadableDEMO ? "data\\progression\\demo_progress.sp" : "data\\progression\\progress.sp");
    else
        return;

    // The file: the challenge count and the record size, then one cImportedChallengeWrapper per
    // challenge; the table points into it.
    mFileHead = static_cast<char *>(FileLoaderSingleton::Get().SyncLoad(fullPath, NULL, 1, 16, &XAllocatorSingleton::Get().GetCoreAllocator(kMemCategory_Challenge)));
    const int challengeCount = reinterpret_cast<const int *>(mFileHead)[0];
    const int recordSize = reinterpret_cast<const int *>(mFileHead)[1];

























    XCORE_ASSERT_MSG(challengeCount <= ProfileBackEnd::NUM_CHALLENGES, "player profile does not have enough space to store completed challenges - NUM_CHALLENGES in update be_profile.h.");
    XCORE_ASSERT_MSG(recordSize == sizeof(cImportedChallengeWrapper), "wrong size of record <%d> vs data <%d>.. fckup", sizeof(cImportedChallengeWrapper), recordSize);

    for (int i = 0; i < challengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = reinterpret_cast<cImportedChallengeWrapper *>(mFileHead + 2 * sizeof(int) + i * sizeof(cImportedChallengeWrapper));
        mAllChallenges.push_back(icw);
    }

    if (mCachedAllChallengeCount == 0)
        mCachedAllChallengeCount = mAllChallenges.size();
    PopulateMetaData();
    UpdateOpenChallenges();
    UpdateMiniMapIcons();

    // What is open at load is not new.
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
        static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES))->ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_CHALLENGES, UnlockablesBackEnd::GetStringHash(mOpenChallenges[i]->mName));
}







/// Forgets the challenge table and frees the file it points into.
// 0x829F2A88
void cProgressionManager::UnloadBinaryData()
{
    mCachedAllChallengeCount = 0;
    mPlayableChallenges.clear();
    mChallengeIndex = -1;
    mCachedCompleteChallengeIndex = -1;
    mAllChallenges.clear();
    mOpenChallenges.clear();
    if (mFileHead != NULL)
    {
        delete[] mFileHead;
        mFileHead = NULL;
    }
}
/// Marks every challenge not completed in the profile.
// 0x829E7DC0
void cProgressionManager::ResetCareerData()
{
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
        profile->MarkChallengeCompleted(i, false);
}




/// Completes the table from the challenge database (keys, types, coverage moment thresholds,
/// playable challenges).
// 0x82A06720
void cProgressionManager::PopulateMetaData()
{
    // Each table challenge gets its key and type from its collection (matched by name; the others
    // get the key of their name and type -1); the coverage moment thresholds come from the
    // "s=cover" actions of the hero and anti-hero path challenges (sorted ascending); the playable
    // challenges (no shops, teleporters or uncounted pro skate challenges) are listed.
    eastl::vector<unsigned __int64> activityKeyList;
    mPlayableChallenges.clear();
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), activityKeyList);

    bool found[ProfileBackEnd::NUM_CHALLENGES];
    memset(found, 0, sizeof(found));

    int heroMoments = 0;
    int antiHeroMoments = 0;
    for (unsigned int i = 0; i < activityKeyList.size(); ++i)
    {
        const unsigned __int64 key = activityKeyList[i];
        Attrib::Gen::challenges activity(key, 0);
        if (!activity.GetBase().IsValid())
            return;

        int index = -1;
        for (int j = 0; j < mCachedAllChallengeCount; ++j)
        {
            if (rw::core::stdc::StringCompare(mAllChallenges[j]->mName, activity.Name()) == 0)
            {
                index = j;
                break;
            }
        }

        if (activity.Name() == NULL)





            XCORE_PRINT("ChallengePrereq", "%d size <%d> PopulateMeta::Looking for <null::wtf>\n", i, activity.Name());
        else


            XCORE_PRINT("ChallengePrereq", "%d PopulateMeta::Looking for <%s>\n", i, activity.Name());

        if (index < 0 || index >= mCachedAllChallengeCount)
            continue;

        XCORE_ASSERT_MSG(Attrib::StringToKey(activity.Name()) == key, "KEYS DONT MATCH!!!\n");
        XCORE_ASSERT_MSG(rw::core::stdc::StringCompare(activity.Name(), mAllChallenges[index]->mName) == 0, "NAMES DONT MATCH!!!\n");
        mAllChallenges[index]->mKey = key;
        mAllChallenges[index]->mType = activity.ChallengeType();

        XCORE_PRINT("ChallengePrereq", "Assigning type <%d> to <%s>\n", activity.ChallengeType(), activity.Name());
        found[index] = true;

        // Each "s=cover" action of a hero (anti-hero) path challenge is the next coverage moment of
        // that path, at the challenge's required points (kDefaultCoveragePoints when it has none).
        if (mAllChallenges[index]->mPath == Sk8::BE::eMapProgCategory_Hero || mAllChallenges[index]->mPath == Sk8::BE::eMapProgCategory_AntiHero)
        {
            for (int action = 0; action < cImportedChallengeWrapper::NUM_ACTIONS; ++action)
            {
                const char *actionString = mAllChallenges[index]->mActions[action];
                if (actionString == NULL || rw::core::stdc::StringnCompare(actionString, "s=cover", 7) != 0)
                    continue;

                if (mAllChallenges[index]->mPath == Sk8::BE::eMapProgCategory_Hero)
                {
                    if (heroMoments < eCoverageMoment_Total)
                    {
                        if (mAllChallenges[index]->mRequiredHeroPoints != 0)
                            mCoverageMomentThresholds[heroMoments].mHeroPoints = mAllChallenges[index]->mRequiredHeroPoints;
                        else
                            mCoverageMomentThresholds[heroMoments].mHeroPoints = kDefaultCoveragePoints;
                        ++heroMoments;
                    }
                }
                else if (antiHeroMoments < eCoverageMoment_Total)
                {
                    if (mAllChallenges[index]->mRequiredAntiHeroPoints != 0)
                        mCoverageMomentThresholds[antiHeroMoments].mAntiHeroPoints = mAllChallenges[index]->mRequiredAntiHeroPoints;
                    else
                        mCoverageMomentThresholds[antiHeroMoments].mAntiHeroPoints = kDefaultCoveragePoints;
                    ++antiHeroMoments;
                }
            }
        }

        // Teleporters, skate shops and the pro skate challenges not counted are not playable.
        bool isPlayable = true;
        if (activity.ChallengeType() == Sk8::Challenge::eChallengeTypes_Teleporter || activity.ChallengeType() == Sk8::Challenge::eChallengeTypes_SkateShop)
            isPlayable = false;
        for (int match = 0; match < kProSkateMatchCount; ++match)
        {
            if (activity.GetBase().GetCollection() == kProSkateMatchs[match].ChallengeKey && !kProSkateMatchs[match].IncludeInCount)
                isPlayable = false;
        }
        if (isPlayable)
        {
            mPlayableChallenges.push_back(activity.GetBase().GetCollection());









            XCORE_PRINT("ChallengePrereq", "Adding %s as Playable Challenge\n", activity.Name());
        }
    }

    eastl::sort(mPlayableChallenges.begin(), mPlayableChallenges.end());   // IsPlayableChallenge searches it



    XCORE_PRINT("ChallengePrereq", "%d Playable Challenges in the Game\n", mPlayableChallenges.size());

    for (int i = 0; i < eCoverageMoment_Total; ++i)
    {
        for (int j = i + 1; j < eCoverageMoment_Total; ++j)
        {
            if (mCoverageMomentThresholds[i].mHeroPoints > mCoverageMomentThresholds[j].mHeroPoints)
            {
                int points = mCoverageMomentThresholds[i].mHeroPoints;
                mCoverageMomentThresholds[i].mHeroPoints = mCoverageMomentThresholds[j].mHeroPoints;
                mCoverageMomentThresholds[j].mHeroPoints = points;
            }
        }
    }
    for (int i = 0; i < eCoverageMoment_Total; ++i)
    {
        for (int j = i + 1; j < eCoverageMoment_Total; ++j)
        {
            if (mCoverageMomentThresholds[i].mAntiHeroPoints > mCoverageMomentThresholds[j].mAntiHeroPoints)
            {
                int points = mCoverageMomentThresholds[i].mAntiHeroPoints;
                mCoverageMomentThresholds[i].mAntiHeroPoints = mCoverageMomentThresholds[j].mAntiHeroPoints;
                mCoverageMomentThresholds[j].mAntiHeroPoints = points;
            }
        }
    }

    // The table challenges the database does not have keep the key of their name.
    int notAssignedCount = 0;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (!found[i] && mAllChallenges[i] != NULL)
        {
            mAllChallenges[i]->mKey = Attrib::StringToKey(mAllChallenges[i]->mName);
            mAllChallenges[i]->mType = -1;



            XCORE_PRINT("ChallengePrereq", "%d key NOT assigned to <%s>\n", i, mAllChallenges[i]->mName);
            ++notAssignedCount;
        }
    }

    int assignedCount = 0;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (found[i] && mAllChallenges[i] != NULL)
        {


            XCORE_PRINT("ChallengePrereq", "%d key assigned to <%s> type <%d>\n", i, mAllChallenges[i]->mName, mAllChallenges[i]->mType);
            ++assignedCount;
        }
    }

    XCORE_PRINT("ChallengePrereq", "%d keys assigned vs %d keys NOT assigned. \n", assignedCount, notAssignedCount);
}
// 0x829F8268
bool cProgressionManager::IsPlayableChallenge(unsigned __int64 challengeKey) const
{
    // Whether the challenge counts as playable (mPlayableChallenges is sorted).
    eastl::vector<unsigned __int64>::const_iterator it = eastl::lower_bound(mPlayableChallenges.begin(), mPlayableChallenges.end(), challengeKey);
    if (it == mPlayableChallenges.end())
        return false;
    return *it == challengeKey;
}




/// Debug: prints the open challenges.
// 0x829EC528
void cProgressionManager::PrintOpenChallenges()
{
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {

        XCORE_PRINT("ChallengePrereq", "OPEN CHALLENGE: %s \n", mOpenChallenges[i]->mName);
    }
    XCORE_PRINT("ChallengePrereq", "PrintOpenChallenges: %d challenges open \n", mOpenChallenges.size());
}
/// The number of challenges of the type (all paths).
// 0x829EC648
int cProgressionManager::GetChallengeCount(Sk8::Challenge::eChallengeTypes type)
{
    int count = 0;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (mAllChallenges[i]->mType == type)
            ++count;
    }
    return count;
}


/// The number of challenges of the type on the path.
// 0x829EC700
int cProgressionManager::GetChallengeCount(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path)
{
    int count = 0;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (mAllChallenges[i]->mType == type && mAllChallenges[i]->mPath == path)
            ++count;
    }
    return count;
}


/// The number of open challenges of the type on the path.
// 0x829F2B18
int cProgressionManager::GetOpenChallengeCount(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path)
{
    int count = 0;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (mAllChallenges[i]->mType == type && mAllChallenges[i]->mPath == path && ShouldBeOpen(i))
            ++count;
    }
    return count;
}


/// The number of completed challenges of the type on the path.
// 0x829EC7F8
int cProgressionManager::GetCompletedChallengeCount(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path)
{
    int count = 0;
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        if (mAllChallenges[i]->mType == type && mAllChallenges[i]->mPath == path && IsChallengeCompleted(i))
            ++count;
    }
    return count;
}


/// Starts the completion flow of the challenge just completed (mCachedCompleteChallengeIndex).
// 0x82A12D00
void cProgressionManager::DoCompletionAction()
{
    // The game pauses, the challenges reopen, the on-open actions of the open challenges are
    // appended to the completed challenge's actions (at most one cellphone call and one cameraman
    // moment, and only valid ones; none once the game is complete) and the actions run.
    if (PauseManSingleton::IsValid())
        PauseManSingleton::Get().Push(Sk8::kPAUSE_STATE_PROGRESSION_FLOW);

    UpdateOpenChallenges();

    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        UpdateOnOpenAction();

        cImportedChallengeWrapper *openChallenge = mOpenChallenges[i];
        if (openChallenge->mOnOpenAction[0] == '\0')
            continue;

        // The completed challenge's actions so far, and whether it calls / has a cameraman moment.
        cImportedChallengeWrapper *completed = mAllChallenges[mCachedCompleteChallengeIndex];
        int actionCount = 0;
        bool hasCellCall = false;
        bool hasCameramanMoment = false;
        while (completed->mActions[actionCount][0] != '\0')
        {
            if (completed->mActions[actionCount][0] == 'c')
                hasCellCall = true;
            else if (completed->mActions[actionCount][0] == 'm')
                hasCameramanMoment = true;
            ++actionCount;
        }
        if (mState == eStateGameComplete)
        {
            hasCellCall = true;
            hasCameramanMoment = true;
        }

        if (actionCount >= cImportedChallengeWrapper::NUM_ACTIONS)
            continue;

        // On-open actions are "<type>=<id>".
        switch (openChallenge->mOnOpenAction[0])
        {
        case 'c':
            if (!hasCellCall && ValidCellPhoneMoment(&openChallenge->mOnOpenAction[2], false))
                rw::core::stdc::StringCopy(completed->mActions[actionCount], openChallenge->mOnOpenAction);
            break;

        case 'm':
            if (!hasCameramanMoment && ValidCameramanSpeech(&openChallenge->mOnOpenAction[2], false))
                rw::core::stdc::StringCopy(completed->mActions[actionCount], openChallenge->mOnOpenAction);
            break;

        default:
            rw::core::stdc::StringCopy(completed->mActions[actionCount], openChallenge->mOnOpenAction);
            break;
        }
    }




































    XCORE_ASSERT_MSG(mActionIndex < 0, "Previous Actions did not complete!!!\n");
    mActionType = eActionType_None;
    mActionIndex = 0;
    ProcessActions();
}
/// Action "p=1": offers the adidas promotion for the pro challenges (once per profile).
// 0x82A029B8
bool cProgressionManager::Completion1_AdidasPromo()
{
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (profile->IsProAdidasPromoSent())
        return false;

    static_cast<Sk8::BackEndState_AdidasPromotion *>(StateManagerSingleton::Get().GetBackEndState(Sk8::FE::eSk8HUDState_AdidasPromotion))->SetChallengeType(Sk8::Challenge::eChallengeTypes_Pro);
    Sk8::Flow::Manager &flowMan = Sk8::SK8App->GetFlowMan();
    flowMan.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(new (kMemCategory_System, "FlowMessage", 0) Sk8::Flow::StateMessage_AdidasOffer(0)));
    profile->MarkProAdidasPromoSent();
    return true;
}







/// Action "p=2": offers the adidas promotion for Gonz's (follow) challenges (once per profile).
// 0x82A02BB8
bool cProgressionManager::Completion2_AdidasPromo()
{
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (profile->IsGonzAdidasPromoSent())
        return false;

    static_cast<Sk8::BackEndState_AdidasPromotion *>(StateManagerSingleton::Get().GetBackEndState(Sk8::FE::eSk8HUDState_AdidasPromotion))->SetChallengeType(Sk8::Challenge::eChallengeTypes_Follow);
    Sk8::Flow::Manager &flowMan = Sk8::SK8App->GetFlowMan();
    flowMan.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(new (kMemCategory_System, "FlowMessage", 0) Sk8::Flow::StateMessage_AdidasOffer(1)));
    profile->MarkGonzAdidasPromoSent();
    return true;
}





/**
  \brief Lists the challenges of a path.
  \param path      The path.
  \param ret_list  Gets the challenges (cleared first).
*/
// 0x82A07548
void cProgressionManager::GetAllChallenges(Sk8::BE::eMapProgCategory path, tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        if (icw->mPath == path)
            ret_list->push_back(icw);
    }
}



/// The path of the challenge key (eMapProgCategory_MAX when there is none).
// 0x829EC938
Sk8::BE::eMapProgCategory cProgressionManager::GetChallengePath(unsigned __int64 key)
{
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *challenge = mAllChallenges[i];
        if (challenge->mKey == key)
            return static_cast<Sk8::BE::eMapProgCategory>(challenge->mPath);
    }
    return Sk8::BE::eMapProgCategory_MAX;
}



/// Lists every challenge of the table (ret_list is cleared first).
// 0x82A07670
void cProgressionManager::GetAllChallenges(tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (unsigned int i = 0; i < mAllChallenges.size(); ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        ret_list->push_back(icw);
    }
}
/// Lists the open challenges (ret_list is cleared first).
// 0x82A07798
void cProgressionManager::GetOpenChallenges(tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[FindIndex(mOpenChallenges[i]->mName)];
        ret_list->push_back(icw);
    }
}


/// Lists the open challenges of a path (ret_list is cleared first).
// 0x82A07910
void cProgressionManager::GetOpenChallenges(Sk8::BE::eMapProgCategory path, tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        int index = FindIndex(mOpenChallenges[i]->mName);
        if (index >= 0)
        {
            cImportedChallengeWrapper *icw = mAllChallenges[index];
            if (icw->mPath == path)
                ret_list->push_back(icw);
        }
        else
        {


            XCORE_PRINT("ChallengePrereq", "Challenge not found by key: %s\n ", mOpenChallenges[i]->mName);
        }
    }
}
/// The key of the challenge just completed (0 when there is none).
// 0x829EC9F8
unsigned __int64 cProgressionManager::GetLastCompletedChallenge() const
{
    if (mCachedCompleteChallengeIndex < 0 || mCachedCompleteChallengeIndex >= static_cast<int>(mAllChallenges.size()))
        return 0;
    return mAllChallenges[mCachedCompleteChallengeIndex]->mKey;
}

/// Lists the open challenges of the path not seen yet (see the body; ret_list is cleared first).
// 0x82A07B10
void cProgressionManager::GetAllNewUnlockedChallenges(Sk8::BE::eMapProgCategory path, tImportedChallengeVector *ret_list, bool includeGenericPaths)
{
    XCORE_ASSERT(ret_list);
    // New unlocks only, and no teleporters, skate shops or goto challenges. With
    // includeGenericPaths every path but the other career path (hero / anti-hero) is listed.
    ret_list->clear();
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));

    Sk8::BE::eMapProgCategory otherPath = Sk8::BE::eMapProgCategory_MAX;
    if (path == Sk8::BE::eMapProgCategory_Hero)
        otherPath = Sk8::BE::eMapProgCategory_AntiHero;
    else if (path == Sk8::BE::eMapProgCategory_AntiHero)
        otherPath = Sk8::BE::eMapProgCategory_Hero;

    for (unsigned int i = 0; i < mOpenChallenges.size(); ++i)
    {
        if (mOpenChallenges[i]->mType == Sk8::Challenge::eChallengeTypes_Teleporter
            || mOpenChallenges[i]->mType == Sk8::Challenge::eChallengeTypes_SkateShop
            || mOpenChallenges[i]->mType == Sk8::Challenge::eChallengeTypes_Goto)
        {
            continue;
        }

        int index = FindIndex(mOpenChallenges[i]->mName);
        if (index >= 0)
        {
            cImportedChallengeWrapper *icw = mAllChallenges[index];
            if (includeGenericPaths)
            {
                if (icw->mPath != otherPath && unlockables->IsNewUnlock(UnlockablesBackEnd::eUNLOCK_CHALLENGES, UnlockablesBackEnd::GetStringHash(icw->mName)))
                    ret_list->push_back(icw);
            }
            else if (icw->mPath == path && unlockables->IsNewUnlock(UnlockablesBackEnd::eUNLOCK_CHALLENGES, UnlockablesBackEnd::GetStringHash(icw->mName)))
            {
                ret_list->push_back(icw);
            }
        }
        else
        {










            XCORE_PRINT("ChallengePrereq", "Challenge not found by key: %s\n ", mOpenChallenges[i]->mName);
        }
    }
}

/// Lists the open challenges of the type on the path (ret_list is cleared first).
// 0x82A07E78
void cProgressionManager::GetOpenChallenges(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path, tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        if (ShouldBeOpen(i) && icw->mPath == path && icw->mType == type)
            ret_list->push_back(icw);
    }
}



/// Lists the completed challenges of a path (ret_list is cleared first).
// 0x82A07FD0
void cProgressionManager::GetCompletedChallenges(Sk8::BE::eMapProgCategory path, tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        if (IsChallengeCompleted(i) && icw->mPath == path)
            ret_list->push_back(icw);
    }
}



/// Lists the completed challenges of the type (ret_list is cleared first).
// 0x82A08138
void cProgressionManager::GetCompletedChallenges(Sk8::Challenge::eChallengeTypes type, tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        if (IsChallengeCompleted(i) && icw->mType == type)
            ret_list->push_back(icw);
    }
}



/// Lists the completed challenges of the type on the path (ret_list is cleared first).
// 0x82A082A0
void cProgressionManager::GetCompletedChallenges(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path, tImportedChallengeVector *ret_list)
{
    XCORE_ASSERT(ret_list);
    ret_list->clear();
    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        if (IsChallengeCompleted(i) && icw->mPath == path && icw->mType == type)
            ret_list->push_back(icw);
    }
}



/// Lists the owned spots: the completed own-the-spot challenges (ret_list is cleared first).
// 0x82A08420
void cProgressionManager::GetOwnedSpots(tImportedChallengeVector *ret_list)
{


    XCORE_ASSERT(ret_list);
    ret_list->clear();
    ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    XCORE_ASSERT(profileBackEnd);

    for (int i = 0; i < mCachedAllChallengeCount; ++i)
    {
        cImportedChallengeWrapper *icw = mAllChallenges[i];
        if (icw->mPath == Sk8::BE::eMapProgCategory_OwnTheSpot && profileBackEnd->IsChallengeCompleted(i))
            ret_list->push_back(icw);
    }
}




/// How far (0 to 1) the player's points on the path (hero points for the hero path, anti-hero
/// points otherwise) are from the previous coverage moment to moment.
// 0x829E7E30
float cProgressionManager::GetProgressionTowardsCoverage(Sk8::BE::eMapProgCategory path, cProgressionManager::eCoverageMoment moment)
{
    const bool isHero = path == Sk8::BE::eMapProgCategory_Hero;
    if (moment >= eCoverageMoment_Total)
    {
        XCORE_ASSERT_MSG(false, "please specifiy a valid coverage moment.");
        return 0.0f;
    }

    int heroPoints = 0;
    int antiHeroPoints = 0;
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (profile != NULL)
    {
        heroPoints = profile->GetHeroPoints();
        antiHeroPoints = profile->GetAntiHeroPoints();
    }

    const int target = isHero ? mCoverageMomentThresholds[moment].mHeroPoints : mCoverageMomentThresholds[moment].mAntiHeroPoints;
    const int points = isHero ? heroPoints : antiHeroPoints;
    int previous = 0;
    if (moment > eCoverageMoment_1)
        previous = isHero ? mCoverageMomentThresholds[moment - 1].mHeroPoints : mCoverageMomentThresholds[moment - 1].mAntiHeroPoints;

    const float progress = static_cast<float>(points - previous) / static_cast<float>(target - previous);
    if (progress <= 0.0f)
        return 0.0f;
    if (progress >= 1.0f)
        return 1.0f;
    return progress;
}










/// The next coverage moment of the path: the first whose threshold the player's points have not
/// passed (eCoverageMoment_7 when all are).
// 0x829E7FB8
cProgressionManager::eCoverageMoment cProgressionManager::GetCoverageMomentIndex(Sk8::BE::eMapProgCategory path)
{
    const bool isHero = path == Sk8::BE::eMapProgCategory_Hero;
    int points = 0;
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    if (profile != NULL)
        points = isHero ? profile->GetHeroPoints() : profile->GetAntiHeroPoints();

    eCoverageMoment index = eCoverageMoment_7;
    for (int moment = eCoverageMoment_1; moment < eCoverageMoment_Total; ++moment)
    {
        if (points <= (isHero ? mCoverageMomentThresholds[moment].mHeroPoints : mCoverageMomentThresholds[moment].mAntiHeroPoints))
        {
            index = static_cast<eCoverageMoment>(moment);
            break;
        }
    }
    return index;
}








/// How far the player is towards the next coverage moment of the path (0 to 1).
// 0x829E80A8
float cProgressionManager::GetProgressionTowardsNextCoverage(Sk8::BE::eMapProgCategory path)
{
    return GetProgressionTowardsCoverage(path, GetCoverageMomentIndex(path));
}

/// How far (0 to 1) the points are towards the next coverage moment of the path.
// 0x829E8108
float cProgressionManager::GetProgressionTowardsNextCoverage(Sk8::BE::eMapProgCategory path, int points)
{
    eCoverageMoment moment = eCoverageMoment_7;
    const bool isHero = path == Sk8::BE::eMapProgCategory_Hero;
    for (int i = eCoverageMoment_1; i < eCoverageMoment_Total; ++i)
    {
        if (points <= (isHero ? mCoverageMomentThresholds[i].mHeroPoints : mCoverageMomentThresholds[i].mAntiHeroPoints))
        {
            moment = static_cast<eCoverageMoment>(i);
            break;
        }
    }

    if (moment >= eCoverageMoment_Total)
    {




        XCORE_ASSERT_MSG(false, "please specifiy a valid coverage moment.");
        return 0.0f;
    }

    const int target = isHero ? mCoverageMomentThresholds[moment].mHeroPoints : mCoverageMomentThresholds[moment].mAntiHeroPoints;
    int previous = 0;
    if (moment > eCoverageMoment_1)
        previous = isHero ? mCoverageMomentThresholds[moment - 1].mHeroPoints : mCoverageMomentThresholds[moment - 1].mAntiHeroPoints;

    const float progress = static_cast<float>(points - previous) / static_cast<float>(target - previous);
    if (progress <= 0.0f)
        return 0.0f;
    if (progress >= 1.0f)
        return 1.0f;
    return progress;
}








/**
  \brief Action "r=<n>": plays ROP (rite of passage) moment n: its movie (FMV) or its NIS.
  \param index  The moment (index into mNISLookupTable; 0 plays nothing).
*/
// 0x829F82F0
void cProgressionManager::DoROP(int index)
{
    if (!kEnableROP)
        return;


    XCORE_ASSERT_MSG(mChallengeIndex < mCachedAllChallengeCount, "what.. ROP for non existent challenge??");
    if (index != 0 && index < kNISLookupCount)
    {
        if (mNISLookupTable[index].mIsFMV)
        {
            Sk8::sBEStateInfo beInfo;
            beInfo.mSubState = mNISLookupTable[index].mMovieEnum;
            StateManagerSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_MoviePlayerROP, beInfo);
        }
        else
        {
            SimulationSingleton::Get().GetNISManager().RunBasicNIS(mNISLookupTable[index].mName, Sk8::TRANSITION_TYPE_NONE);
        }
    }
}





/**
  \brief Action "x=<sponsor>": unlocks the next sponsorship of the kind ("Board/Shoe": the board
         sponsor, then the shoe sponsor; "Truck"; "Wheel") on the path of the challenge completed.
  \param sponsor  The kind of sponsor.
*/
// 0x829ECA78
void cProgressionManager::DoSponsorship(const char *sponsor)
{
    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    profile->SetInSponsorShipFlow(true);



    XCORE_ASSERT( ( mCachedCompleteChallengeIndex >= 0 ) && ( mCachedCompleteChallengeIndex < static_cast<int>( mAllChallenges.size() ) ) );
    cImportedChallengeWrapper *challenge = mAllChallenges[mCachedCompleteChallengeIndex];
    XCORE_ASSERT(challenge != 0);
    const Sk8::BE::eMapProgCategory path = static_cast<Sk8::BE::eMapProgCategory>(challenge->mPath);
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));

    if (rw::core::stdc::StringCompare(sponsor, "Board/Shoe") == 0)
    {
        if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Board")))
        {
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Board"));
            profile->SetSponsorPath(ProfileBackEnd::eSponsorType_Board, path);
        }
        else if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Shoe")))
        {
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Shoe"));
            profile->SetSponsorPath(ProfileBackEnd::eSponsorType_Shoe, path);
        }
    }
    else if (rw::core::stdc::StringCompare(sponsor, "Truck") == 0)
    {
        if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Truck")))
        {
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Truck"));
            profile->SetSponsorPath(ProfileBackEnd::eSponsorType_Truck, path);
        }
    }
    else if (rw::core::stdc::StringCompare(sponsor, "Wheel") == 0)
    {
        if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Wheel")))
        {
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_SPONSORSHIP, UnlockablesBackEnd::GetStringHash("Wheel"));
            profile->SetSponsorPath(ProfileBackEnd::eSponsorType_Wheel, path);
        }
    }
}

/**
  \brief Whether the cameraman speech audioTag may play: the single-play speeches only once (and
         only when not played yet).
  \param audioTag   The speech id, as text.
  \param addToList  True to record a single-play speech as played.
*/
// 0x82A0C558
bool cProgressionManager::ValidCameramanSpeech(const char *audioTag, bool addToList)
{
    int audioID = rw::core::stdc::ConvertAToI(audioTag);
    const int kSinglePlayInstances[3] = { 2917, 2936, 2934 };

    bool isSinglePlay = false;
    for (int i = 0; i < 3; ++i)
    {
        if (audioID == kSinglePlayInstances[i])
        {
            isSinglePlay = true;
            break;
        }
    }

    if (isSinglePlay)
    {
        if (eastl::find(mTriggeredSingleInstanceCameramanSpeech.begin(), mTriggeredSingleInstanceCameramanSpeech.end(), audioID) != mTriggeredSingleInstanceCameramanSpeech.end())
            return false;
        if (addToList)
            mTriggeredSingleInstanceCameramanSpeech.push_back(audioID);
    }
    return true;
}






















/// Action "m=<id>": plays the cameraman speech audioTag, when valid.
// 0x82A0C6C0
bool cProgressionManager::DoCameramanMoment(const char *audioTag)
{
    bool valid = ValidCameramanSpeech(audioTag, true);
    if (valid)
        AudioSystemSingleton::Get().PlayMissionSpeech(CAMERAMANCHARACTER, rw::core::stdc::ConvertAToI(audioTag), 0);
    return valid;
}


/**
  \brief Whether the cellphone call cellid may come in: the single-play calls only once, and Sal's
         call not after a best trick contest at the park is won.
  \param cellid     The call's code.
  \param addToList  True to record a single-play call as received.
*/
// 0x82A0C760
bool cProgressionManager::ValidCellPhoneMoment(const char *cellid, bool addToList)
{
    Sk8::FE::eIncomingCalls incomingCall = Sk8::FE::GetCallIdFromCode(cellid);
    bool isValid = true;
    const Sk8::FE::eIncomingCalls kSinglePlayInstances[35] =
    {
        Sk8::FE::eIncomingCalls_seb01, Sk8::FE::eIncomingCalls_seb02, Sk8::FE::eIncomingCalls_seb03, Sk8::FE::eIncomingCalls_seb04,
        Sk8::FE::eIncomingCalls_joel02, Sk8::FE::eIncomingCalls_joel03, Sk8::FE::eIncomingCalls_seb05, Sk8::FE::eIncomingCalls_sal01,
        Sk8::FE::eIncomingCalls_way01, Sk8::FE::eIncomingCalls_mikef07, Sk8::FE::eIncomingCalls_mikef02, Sk8::FE::eIncomingCalls_mikef03,
        Sk8::FE::eIncomingCalls_mikef04, Sk8::FE::eIncomingCalls_mikef05, Sk8::FE::eIncomingCalls_mikef06,
        Sk8::FE::eIncomingCalls_teamfilm_zero, Sk8::FE::eIncomingCalls_teamfilm_alien, Sk8::FE::eIncomingCalls_teamfilm_girl,
        Sk8::FE::eIncomingCalls_teamfilm_planb, Sk8::FE::eIncomingCalls_teamfilm_almost, Sk8::FE::eIncomingCalls_teamfilm_mystery,
        Sk8::FE::eIncomingCalls_teamfilm_baker, Sk8::FE::eIncomingCalls_teamfilm_enjoi, Sk8::FE::eIncomingCalls_teamfilm_flip,
        Sk8::FE::eIncomingCalls_teamfilm_real,
        Sk8::FE::eIncomingCalls_teamfilm02_zero, Sk8::FE::eIncomingCalls_teamfilm02_alien, Sk8::FE::eIncomingCalls_teamfilm02_girl,
        Sk8::FE::eIncomingCalls_teamfilm02_planb, Sk8::FE::eIncomingCalls_teamfilm02_almost, Sk8::FE::eIncomingCalls_teamfilm02_mystery,
        Sk8::FE::eIncomingCalls_teamfilm02_baker, Sk8::FE::eIncomingCalls_teamfilm02_enjoi, Sk8::FE::eIncomingCalls_teamfilm02_flip,
        Sk8::FE::eIncomingCalls_teamfilm02_real
    };

    bool isSinglePlay = false;
    for (int i = 0; i < 35; ++i)
    {
        if (incomingCall == kSinglePlayInstances[i])
        {
            isSinglePlay = true;
            break;
        }
    }

    if (IsChallengeCompleted("fp_pe_besttrick01") || IsChallengeCompleted("fp_pe_besttrick02"))
    {
        if (incomingCall == Sk8::FE::eIncomingCalls_sal01)
            isValid = false;
    }

    if (!isSinglePlay || !isValid)
        return isValid;

    if (eastl::find(mTriggeredSingleInstanceCellPhoneCalls.begin(), mTriggeredSingleInstanceCellPhoneCalls.end(), incomingCall) != mTriggeredSingleInstanceCellPhoneCalls.end())
        return false;
    if (addToList)
        mTriggeredSingleInstanceCellPhoneCalls.push_back(incomingCall);
    return true;
}









































/// Action "c=<call>": the cellphone call cellid comes in, when valid.
// 0x82A0CAE0
bool cProgressionManager::DoCellPhoneMoment(const char *cellid)
{
    bool valid = ValidCellPhoneMoment(cellid, true);
    if (valid)
    {
        Sk8::FE::eIncomingCalls incomingCall = Sk8::FE::GetCallIdFromCode(cellid);
        Sk8::FE::ReceiveIncomingCall(cellid);
        FrontEndManagerSingleton::Get().GetIncomingCallManager()->PlayCall(incomingCall);
    }
    return valid;
}











/// The own-the-spot challenge challenge_name was found: its spot is unlocked (and not new).
// 0x829F2C30
void cProgressionManager::SpotFound(const char *challenge_name)
{
    int index = FindIndex(challenge_name);
    // (Always true: the shipped code tests with || rather than &&.)
    if (index >= 0 || index < mCachedAllChallengeCount)
    {
        UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT, UnlockablesBackEnd::GetStringHash(challenge_name));
        unlockables->ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT, UnlockablesBackEnd::GetStringHash(challenge_name));
    }
}



/// The state of the spot of the own-the-spot challenge key: owned when completed, else found or not.
// 0x829ECD60
Sk8::BE::eSpotStatus cProgressionManager::GetSpotStatus(unsigned __int64 key)
{
    int index = FindIndex(key);
    if (index < 0)
        return Sk8::BE::eSpotStatus_None;

    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    XCORE_ASSERT_MSG(profile != NULL, "no BE??");
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    bool isFound = unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT, UnlockablesBackEnd::GetStringHash(mAllChallenges[index]->mName));
    if (profile->IsChallengeCompleted(index))
        return Sk8::BE::eSpotStatus_Owned;
    return isFound ? Sk8::BE::eSpotStatus_Found : Sk8::BE::eSpotStatus_NotFound;
}











/**
  \brief The cash winning the challenge key pays: its win cash the first time, plus the bonus of
         each happy sponsor (the pro board bonus once the player is a pro on either path).
*/
// 0x829F2CF0
int cProgressionManager::GetRewardCash(unsigned __int64 key)
{
    int winCash = 0;
    int index = FindIndex(key);
    if (index < 0)
        return winCash;

    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    const bool isPro = profile->GetHeroRank() >= ProfileBackEnd::eProgressionRank_Pro || profile->GetAntiHeroRank() >= ProfileBackEnd::eProgressionRank_Pro;
    cImportedChallengeWrapper *challenge = mAllChallenges[index];
    if (!IsChallengeCompleted(key))
        winCash = challenge->mWinCash;

    if (profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Board) && profile->GetSponsorStatus(ProfileBackEnd::eSponsorType_Board) == ProfileBackEnd::eSponsorHappiness_Happy)
        winCash += isPro ? challenge->mProBoardCash : challenge->mBoardCash;
    if (profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Shoe) && profile->GetSponsorStatus(ProfileBackEnd::eSponsorType_Shoe) == ProfileBackEnd::eSponsorHappiness_Happy)
        winCash += challenge->mShoeCash;
    if (profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Truck) && profile->GetSponsorStatus(ProfileBackEnd::eSponsorType_Truck) == ProfileBackEnd::eSponsorHappiness_Happy)
        winCash += challenge->mTruckCash;
    if (profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Wheel) && profile->GetSponsorStatus(ProfileBackEnd::eSponsorType_Wheel) == ProfileBackEnd::eSponsorHappiness_Happy)
        winCash += challenge->mWheelCash;
    return winCash;
}























/// The win cash of the challenge key, while it is not completed (0 after).
// 0x829F2EE0
int cProgressionManager::GetEventCash(unsigned __int64 key)
{
    int index = FindIndex(key);
    if (index < 0)
        return 0;

    cImportedChallengeWrapper *challenge = mAllChallenges[index];
    if (IsChallengeCompleted(key))
        return 0;
    return challenge->mWinCash;
}



/// The bonus of the sponsor sponsorType for the challenge key, when that sponsor is picked and
/// happy (the pro board bonus for a board sponsor once the player is a pro on either path).
// 0x829ECE60
int cProgressionManager::GetSponsorCash(unsigned __int64 key, Sk8::BE::ProfileBackEnd::eSponsorType sponsorType)
{
    int cash = 0;
    int index = FindIndex(key);
    if (index < 0)
        return cash;

    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    const bool isPro = profile->GetHeroRank() >= ProfileBackEnd::eProgressionRank_Pro || profile->GetAntiHeroRank() >= ProfileBackEnd::eProgressionRank_Pro;
    cImportedChallengeWrapper *challenge = mAllChallenges[index];
    if (!profile->IsSponsorPicked(sponsorType) || profile->GetSponsorStatus(sponsorType) != ProfileBackEnd::eSponsorHappiness_Happy)
        return cash;

    switch (sponsorType)
    {
    case ProfileBackEnd::eSponsorType_Board:
        return isPro ? challenge->mProBoardCash : challenge->mBoardCash;
    case ProfileBackEnd::eSponsorType_Shoe:
        return challenge->mShoeCash;
    case ProfileBackEnd::eSponsorType_Truck:
        return challenge->mTruckCash;
    case ProfileBackEnd::eSponsorType_Wheel:
        return challenge->mWheelCash;
    default:
        return cash;
    }
}
























/// The player's best score (first place) at the owned spot of the challenge key (0 when not owned).
// 0x829ECFD8
int cProgressionManager::GetSpotABD(unsigned __int64 key)
{
    int intReturn = 0;
    int index = FindIndex(key);
    if (index < 0)
        return intReturn;

    ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    XCORE_ASSERT_MSG(profile != NULL, "wtf - no BE??");
    if (!profile->IsChallengeCompleted(index))
        return intReturn;

    float place_1st = 0.0f;
    float place_2nd = 0.0f;
    float place_3rd = 0.0f;
    profile->GetBestScores(index, place_1st, place_2nd, place_3rd);
    intReturn = static_cast<int>(place_1st);
    return intReturn;
}






/// Records fltNewABD as the best score of the spot of the challenge key and marks the spot owned.
// 0x829ED0D0
void cProgressionManager::SetSpotABD(unsigned __int64 key, float fltNewABD)
{
    int index = FindIndex(key);
    if (index >= 0)
    {
        ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        XCORE_ASSERT_MSG(profile != NULL, "wtf - no BE??");
        UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT_OWNED, UnlockablesBackEnd::GetStringHash(mAllChallenges[index]->mName));
        profile->SetBestScores(index, fltNewABD, 0.0f, 0.0f);
    }
}










/// The three best scores of the challenge key (unchanged when it is not in the table).
// 0x829ED1A8
void cProgressionManager::GetBestScore(unsigned __int64 key, float &place_1st, float &place_2nd, float &place_3rd)
{
    int index = FindIndex(key);
    if (index >= 0)
    {
        ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        XCORE_ASSERT_MSG(profile != NULL, "wtf - no BE??");
        profile->GetBestScores(index, place_1st, place_2nd, place_3rd);
    }
}
/// Action "u=...": runs the unlock codes of unlockString and the unlocks the progression brings.
// 0x829F8428
void cProgressionManager::DoUnlocks(const char *unlockString)
{
    // The codes are "u=<category>:<name>;" (categories: c character, f security setting, g
    // clothing, l location, m movie, s skate shop, x board accessory). Then: the mega compound once
    // both p7 photo challenges are completed, every board sponsor's pro models once the game is
    // complete, the stadium (X Games) once both best trick contests are won.
    if (unlockString == NULL)
        return;

    // Each code "u=X:name" (up to ';' or the end) is copied as "X:name".
    char unlocks[8][64];
    int unlockCount = 0;
    for (const char *cursor = unlockString; *cursor != '\0'; ++cursor)
    {
        if (cursor[0] == 'u' && cursor[1] == '=')
        {
            cursor += 2;
            const char *start = cursor;
            if (cursor[1] == ':')
            {
                while (*cursor != ';' && *cursor != '\0')
                    ++cursor;
                int length = cursor - start;
                rw::core::stdc::StringnCopy(unlocks[unlockCount], start, length);
                unlocks[unlockCount][length] = '\0';
                ++unlockCount;
            }
        }
    }

    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    for (int i = 0; i < unlockCount; ++i)
    {
        const char *name = &unlocks[i][2];
        switch (unlocks[i][0])
        {
        case 'c':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CHARACTERS, UnlockablesBackEnd::GetStringHash(name));
            break;
        case 'f':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_SECURITY_SETTING, UnlockablesBackEnd::GetStringHash(name));
            break;
        case 'g':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, UnlockablesBackEnd::GetStringHash(name));
            break;
        case 'l':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_LOCATIONS, UnlockablesBackEnd::GetStringHash(name));
            break;
        case 'm':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_FMV, UnlockablesBackEnd::GetStringHash(name));
            break;
        case 's':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_SKATE_SHOPS, UnlockablesBackEnd::GetStringHash(name));
            break;
        case 'x':
            unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_BOARDACCESSORIES, UnlockablesBackEnd::GetStringHash(name));
            break;
        default:












            XCORE_ASSERT_MSG(false, "Invlid unlock code");
            break;
        }
    }

    if (IsMegaCompoundAvailable())
    {
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_LOCATIONS, UnlockablesBackEnd::GetStringHash("fp_pe_megacompound01"));
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT_OWNED, UnlockablesBackEnd::GetStringHash("mp_spotbattle_outskirts_megapark"));
    }

    if (mState == eStateGameComplete)
    {
        const char *kModelTypes[3] = { "_sponsor_board", "_promodel1", "_promodel2" };
        char unlockName[64];
        for (int type = 0; type < 3; ++type)
        {
            for (int brand = 0; brand < kBoardBrandCount; ++brand)
            {
                rw::core::stdc::Snprintf(unlockName, sizeof(unlockName), "%s%s", kBoardBrands[brand], kModelTypes[type]);
                unsigned int hash = UnlockablesBackEnd::GetStringHash(unlockName);
                unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, hash);
                unlockables->ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, hash);
            }
        }
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, UnlockablesBackEnd::kAllProModelUnlockID);
    }

    // (The shipped code runs the same unlocks a second time.)
    if (mState == eStateGameComplete)
    {
        const char *kModelTypes[3] = { "_sponsor_board", "_promodel1", "_promodel2" };
        char unlockName[64];
        for (int type = 0; type < 3; ++type)
        {
            for (int brand = 0; brand < kBoardBrandCount; ++brand)
            {
                rw::core::stdc::Snprintf(unlockName, sizeof(unlockName), "%s%s", kBoardBrands[brand], kModelTypes[type]);
                unsigned int hash = UnlockablesBackEnd::GetStringHash(unlockName);
                unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, hash);
                unlockables->ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, hash);
            }
        }
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_CLOTHING, UnlockablesBackEnd::kAllProModelUnlockID);
    }

    if (IsXGamesComplete())
    {
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_LOCATIONS, UnlockablesBackEnd::GetStringHash("fp_pe_stadiumfences01"));
        unlockables->Unlock(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT_OWNED, UnlockablesBackEnd::GetStringHash("mp_spotbattle_financial_xgames"));
    }
}

















/// Whether the mega compound is open: both p7 photo challenges (hero and anti-hero) are completed.
// 0x829F2F68
bool cProgressionManager::IsMegaCompoundAvailable()
{
    return IsChallengeCompleted("he_p7_photo01") && IsChallengeCompleted("ah_p7_photo01");
}
/// Whether the X Games are complete: both best trick contests are won.
// 0x829F2FF8
bool cProgressionManager::IsXGamesComplete()
{
    return IsChallengeCompleted("fp_pe_besttrick01") && IsChallengeCompleted("fp_pe_besttrick02");
}
/// Plays the speech of the pro whose pro challenge was just completed (mProChallenges).
// 0x829F3088
void cProgressionManager::PlaySponsorSpeech()
{
    static int proChallengesCount = sizeof(mProChallenges) / sizeof(mProChallenges[0]);

    for (int i = 0; i < proChallengesCount; ++i)
    {
        if (GetLastCompletedChallenge() == Attrib::StringToKey(mProChallenges[i].challengeName))
        {
            if (mProChallenges[i].eventId != 0)
                AudioSystemSingleton::Get().PlayMissionSpeech(mProChallenges[i].character, mProChallenges[i].eventId, 0);
            return;
        }
    }
}

/**
  \brief Action "s=101:<screen>": opens the 101 (explanation) screen of that name, unless it does
         not apply any more (the X Games opportunity once the mega compound is open).
  \param screenString  The screen's name.
  \return              True when the screen was opened.
*/
// 0x829F8AA8
bool cProgressionManager::Do101(const char *screenString)
{
    Sk8::sBEStateInfo beInfo;
    bool show = true;

    if (rw::core::stdc::StringNoCaseCompare(screenString, "NewChallenge") == 0)
        beInfo.mSubState = Sk8::eChallenge101_NewChallenge;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "SequenceScoring") == 0)
        beInfo.mSubState = Sk8::eChallenge101_SequenceScoring;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "FilmMenu") == 0)
        beInfo.mSubState = Sk8::eChallenge101_FilmMenu;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "TrainStation") == 0)
        beInfo.mSubState = Sk8::eChallenge101_TrainStation;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "Coverage") == 0)
        beInfo.mSubState = Sk8::eChallenge101_Coverage;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "ChallengePools") == 0)
        beInfo.mSubState = Sk8::eChallenge101_ChallengePools;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "SponsorshipChallenge") == 0)
        beInfo.mSubState = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->IsSponsorPicked(ProfileBackEnd::eSponsorType_Board) ? Sk8::eChallenge101_ShoeSponsor : Sk8::eChallenge101_SponsorshipChallenge;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "PickSponsor") == 0)
    {
        beInfo.mSubState = Sk8::eChallenge101_PickSponsor;
        PlaySponsorSpeech();
    }
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "ChangeSponsor") == 0)
    {
        beInfo.mSubState = Sk8::eChallenge101_ChangeSponsor;
        PlaySponsorSpeech();
    }
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "SponsorPicked") == 0)
        beInfo.mSubState = Sk8::eChallenge101_SponsorPicked;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "XGamesOpportunity") == 0)
    {
        if (!IsMegaCompoundAvailable())
            beInfo.mSubState = Sk8::eChallenge101_XGamesOpportunity;
        else
            show = false;
    }
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "PastChallenges") == 0)
        beInfo.mSubState = Sk8::eChallenge101_ReplayingPastChallenges;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "ShoeSponsor") == 0)
        beInfo.mSubState = Sk8::eChallenge101_ShoeSponsor;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "WheelSponsor") == 0)
        beInfo.mSubState = Sk8::eChallenge101_WheelSponsor;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "TruckSponsor") == 0)
        beInfo.mSubState = Sk8::eChallenge101_TruckSponsor;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "SecondBoardSponsor") == 0)
        beInfo.mSubState = Sk8::eChallenge101_SecondBoardSponsor;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "ProModelBoard") == 0)
        beInfo.mSubState = Sk8::eChallenge101_ProModelBoard;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "1stBeatenOTS") == 0)
        beInfo.mSubState = Sk8::eChallenge101_1stBeatenOTS;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "DEMOComplete") == 0)
        beInfo.mSubState = Sk8::eChallenge101_DEMOComplete;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "XGamesStreetSkate") == 0)
        beInfo.mSubState = IsXGamesComplete() ? Sk8::eChallenge101_XGamesComplete : Sk8::eChallenge101_XGamesStreetSkate;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "XGamesMegaRamp") == 0)
        beInfo.mSubState = IsXGamesComplete() ? Sk8::eChallenge101_XGamesComplete : Sk8::eChallenge101_XGamesMegaRamp;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "GameComplete") == 0)
        beInfo.mSubState = Sk8::eChallenge101_GameComplete;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "SKATEProLadderOpen") == 0)
        beInfo.mSubState = Sk8::eChallenge101_SkateProLadderOpen;
    else if (rw::core::stdc::StringNoCaseCompare(screenString, "SKATEProLadderContinue") == 0)
    {
        int available = GetNumberOfAvailableProSkateChallenges();
        if (available == -1)
            beInfo.mSubState = Sk8::eChallenge101_SkateProLadderComplete;
        else
            beInfo.mSubState = (available == 0) ? Sk8::eChallenge101_SkateProLadderNoMoreAvailable : Sk8::eChallenge101_SkateProLadderMoreAvailable;
    }

    if (show)
        StateManagerSingleton::Instance().PushState(Sk8::FE::eSk8HUDState_Challenge101, beInfo);
    return show;
}

























































































/// Action "s=shop:...": opens the skate shop's sponsor screen.
// 0x829F3200
void cProgressionManager::DoSkateShop(const char *skateShopString)
{
    StateManagerSingleton::Get().PushState(Sk8::FE::eSk8HUDState_SkateShopSponsers);
}

/// Whether the basic tutorials are completed (the last challenge of their flow).
// 0x829F3278
bool cProgressionManager::IsBasicTutorialsCompleted()
{
    return IsChallengeCompleted(GetLastBasicTutorialFlowChallenge());
}

/// Whether the challenge key is a pinch point (marked so on the minimap).
// 0x82A08598
bool cProgressionManager::IsChallengePinchPoint(unsigned __int64 key)
{
    // Pinch points: the last open challenge of the hero or anti-hero path, a pro challenge while the
    // pro pool is open, the skate shop of the path of the sponsor being chosen (the urban
    // residential shop for the hero path, Slappy's in old town for the anti-hero path) and the jam.
    tImportedChallengeVector heroChallenges;
    tImportedChallengeVector antiHeroChallenges;
    GetOpenChallenges(Sk8::BE::eMapProgCategory_Hero, &heroChallenges);
    GetOpenChallenges(Sk8::BE::eMapProgCategory_AntiHero, &antiHeroChallenges);

    bool isPinchPoint = false;
    if (heroChallenges.size() == 1 && heroChallenges[0]->mKey == key)
        isPinchPoint = true;
    if (antiHeroChallenges.size() == 1 && antiHeroChallenges[0]->mKey == key)
        isPinchPoint = true;

    ChallengeRuntime::cActivity *activity = SimulationSingleton::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
    if (activity != NULL)
    {
        if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_Pro && IsProPoolOpen())
            isPinchPoint = true;

        if (activity->ChallengeType() == Sk8::Challenge::eChallengeTypes_SkateShop)
        {
            Sk8::BE::eMapProgCategory sponsorPath = Sk8::BE::eMapProgCategory_MAX;
            ProfileBackEnd *profile = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            switch (mState)
            {
            case eStateBoardSponsor:
                sponsorPath = profile->GetSponsorPath(ProfileBackEnd::eSponsorType_Board);
                break;
            case eStateShoeSponsor:
                sponsorPath = profile->GetSponsorPath(ProfileBackEnd::eSponsorType_Shoe);
                break;
            case eStateWheelSponsor:
                sponsorPath = profile->GetSponsorPath(ProfileBackEnd::eSponsorType_Wheel);
                break;
            case eStateTruckSponsor:
                sponsorPath = profile->GetSponsorPath(ProfileBackEnd::eSponsorType_Truck);
                break;
            default:
                break;
            }

            static unsigned __int64 kRegChallengeKey = Attrib::StringToKey("dist_urbanres_skateshop");
            static unsigned __int64 kSlappyChallengeKey = Attrib::StringToKey("old_town_skateshop");
            if (key == kRegChallengeKey && sponsorPath == Sk8::BE::eMapProgCategory_Hero)
                isPinchPoint = true;
            else if (key == kSlappyChallengeKey && sponsorPath == Sk8::BE::eMapProgCategory_AntiHero)
                isPinchPoint = true;
        }
    }

    if (key == JAM_CHALLENGE_KEY)
        isPinchPoint = true;
    return isPinchPoint;
}























/**
  \brief Runs the actions of the challenge just completed (mActions of mCachedCompleteChallengeIndex)
         from mActionIndex on: each "<type>=<value>" action either waits for its
         cMsgProgressActionDone (ReceiveActionDoneMessage runs the next one) or runs the next one at
         once. After the last action the completion flow ends: the challenges and the minimap are
         updated, the end of the tutorial or of the demo is shown, and the game is unpaused.
*/
// 0x82A11CD8
void cProgressionManager::ProcessActions()
{
    if (mActionIndex < cImportedChallengeWrapper::NUM_ACTIONS)
    {
        const char *action = mAllChallenges[mCachedCompleteChallengeIndex]->mActions[mActionIndex];
        if (action != NULL && action[0] != '\0')
        {
            ++mActionIndex;
            switch (action[0])
            {
            case 'u':   // "u=...": unlocks
            {
                // The cellphone calls still to come are marked received (the unlock screen lists them).
                for (int i = mActionIndex; i < cImportedChallengeWrapper::NUM_ACTIONS; ++i)
                {
                    const char *nextAction = mAllChallenges[mCachedCompleteChallengeIndex]->mActions[i];
                    if (nextAction == NULL || nextAction[0] == '\0')
                        break;
                    if (nextAction[0] == 'c')
                        Sk8::FE::MarkReceiveIncomingCall(&nextAction[2]);
                }

                DoUnlocks(mAllChallenges[mCachedCompleteChallengeIndex]->mCompletionAction);
                DoUnlocks(action);
                UpdateOpenChallenges();
                UpdateClosestTrainStation();

                cMsgOpenUnlockOverlay msg;
                FrontEndManagerSingleton::Get().GetBroadcaster().SendMsg(msg);
                mActionType = eActionType_Unlock;
                break;
            }

            case 's':   // "s=101:<screen>", "s=shop:...", "s=cover": a screen
                if (rw::core::stdc::StringnCompare(&action[2], "101:", 4) == 0)
                {
                    // A pro challenge won before the board sponsor is picked opens the sponsor
                    // choice instead (PickSponsor for the first pro challenge won).
                    if (mAllChallenges[mChallengeIndex]->mType == Sk8::Challenge::eChallengeTypes_Pro && mAllChallenges[mChallengeIndex]->mPath == Sk8::BE::eMapProgCategory_Pro)
                    {
                        if (!static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->IsSponsorPicked(ProfileBackEnd::eSponsorType_Board))
                            Do101(GetOpenChallengeCount(Sk8::Challenge::eChallengeTypes_Pro, Sk8::BE::eMapProgCategory_Pro) == kProChallengeCount - 1 ? "PickSponsor" : "ChangeSponsor");
                        ProcessActions();
                    }
                    else
                    {
                        bool shown = Do101(&action[6]);
                        mActionType = eActionType_Screen;
                        if (!shown)
                            ProcessActions();
                    }
                }
                else if (rw::core::stdc::StringnCompare(&action[2], "shop:", 5) == 0)
                {
                    DoSkateShop(&action[7]);
                    mActionType = eActionType_Screen;
                }
                else if (rw::core::stdc::StringnCompare(&action[2], "cover", 5) == 0)
                {
                    cMsgOpenUnlockCoverageOverlay msg;
                    FrontEndManagerSingleton::Get().GetBroadcaster().SendMsg(msg);
                    mActionType = eActionType_Screen;
                }
                else
                {
                    ProcessActions();
                }
                break;

            case 'a':   // "a=<rank>": anti-hero rank up
                static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetAntiHeroRank(static_cast<ProfileBackEnd::eProgressionRank>(action[2] - '0'));
                mActionType = eActionType_AntiHeroLevelUp;
                ProcessActions();
                break;

            case 'c':   // "c=<call>": cellphone call
            {
                bool calling = DoCellPhoneMoment(&action[2]);
                mActionType = eActionType_CellCall;
                if (!calling)
                    ProcessActions();
                break;
            }

            case 'h':   // "h=<rank>": hero rank up
                static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetHeroRank(static_cast<ProfileBackEnd::eProgressionRank>(action[2] - '0'));
                mActionType = eActionType_HeroLevelUp;
                ProcessActions();
                break;

            case 'm':   // "m=<speech>": cameraman moment
                DoCameramanMoment(&action[2]);
                mActionType = eActionType_CameramanMoment;
                ProcessActions();
                break;

            case 'p':   // "p=1" / "p=2": adidas promotion
            {
                bool offered = false;
                if (action[2] == '1')
                    offered = Completion1_AdidasPromo();
                else if (action[2] == '2')
                    offered = Completion2_AdidasPromo();
                mActionType = eActionType_Promotion;
                if (!offered)
                    ProcessActions();
                break;
            }

            case 'r':   // "r=<n>": ROP moment n (one or two digits)
            {
                int length = rw::core::stdc::StringLength(action);
                int index = 0;
                if (length == 3)
                    index = action[2] - '0';
                else if (length == 4)
                    index = (action[2] - '0') * 10 + (action[3] - '0');
                else

                    XCORE_ASSERT_MSG(false, "bad rop data in excel sheet");
                DoROP(index);
                mActionType = eActionType_ROP;
                break;
            }

            case 'x':   // "x=<sponsor>": sponsorship
                DoSponsorship(&action[2]);
                mActionType = eActionType_Sponsorship;
                ProcessActions();
                break;

            default:
                ProcessActions();
                break;
            }
            return;
        }
    }

    UpdateOpenChallenges();
    UpdateMiniMapIcons();

    // The last basic tutorial challenge brings the minimap and the trick display back.
    int tutorialIndex = FindIndex(GetLastBasicTutorialFlowChallenge());
    SimulationSingleton::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
    if (tutorialIndex == mChallengeIndex && IsChallengeCompleted(tutorialIndex))
    {
        Sk8::FE::FrontEndManager &frontEnd = FrontEndManagerSingleton::Get();
        frontEnd.GetHudManager().RefreshMiniMap();   // 10/10 (HUD2): frontEnd.GetHUDManager2().GetHUD(Sk8::HUD::eHUDComponent_MiniMap).Refresh();
        frontEnd.GetHudManager().ShowTrickDisplay(true);
    }

    if (IsProgressionCompleted() && static_cast<Sk8::BE::GameBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGameMode() == CommonBackEnd::GM_Tutorial)
    {
        FrontEndManagerSingleton::Instance().OpenPopup(Sk8::FE::eSk8FEPopup_TutorialCompleted, this, cProgressionManager::OnTutorialCompletedSelect);
        StateManagerSingleton::Instance().SetDisableBackpackAndPauseMenu(true);
    }
    else if (IsChallengeCompleted("he_u4_besttrick01"))
    {
        if (FindIndex("he_u4_besttrick01") == mChallengeIndex && kbEnableDownloadableDEMO)
            Do101("DEMOComplete");
    }

    mActionIndex = -1;
    mChallengeIndex = -1;
    mCachedCompleteChallengeIndex = -1;
    mActionType = eActionType_None;
    if (PauseManSingleton::IsValid())
        PauseManSingleton::Get().Pull(Sk8::kPAUSE_STATE_PROGRESSION_FLOW);
}









































































/// The action that was waited for is done: runs the next one.
// 0x82A125E8
void cProgressionManager::ReceiveActionDoneMessage(const cMsgProgressActionDone &msg)
{
    if (mActionType == msg.GetType() && mCachedCompleteChallengeIndex >= 0)
        ProcessActions();
}






/**
  \brief The sponsor flow picked a sponsor: queues the sponsorship challenge of that sponsor (for the
         board sponsor, the one of the picked brand), running its unlocks; Update wins it.
  \param msg  The kind of sponsor (ProfileBackEnd::eSponsorType).
*/
// 0x829FF458
void cProgressionManager::ReceiveSponsorFlowMessage(const cMsgProgressDoBoardSponsor &msg)
{
    const int sponsorType = msg.GetType();
    if (sponsorType == ProfileBackEnd::eSponsorType_Board)
    {
        // The board sponsorship challenge of each brand of kBoardBrands.
        const char *boardChallenge[10] =
        {
            "xx_board_sponsorship02", "xx_board_sponsorship01", "xx_board_sponsorship04", "xx_board_sponsorship06",
            "xx_board_sponsorship05", "xx_board_sponsorship03", "xx_board_sponsorship09", "xx_board_sponsorship10",
            "xx_board_sponsorship07", "xx_board_sponsorship08"
        };
        const char *sponsor = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->GetSponsor(ProfileBackEnd::eSponsorType_Board);
        for (int brand = 0; brand < kBoardBrandCount; ++brand)
        {
            if (rw::core::stdc::StringCompare(kBoardBrands[brand], sponsor) == 0)
            {
                int index = FindIndex(boardChallenge[brand]);
                if (index > 0)
                    DoUnlocks(mAllChallenges[index]->mCompletionAction);
                mSponsorFlowQueue.push(index);
                return;
            }
        }
    }
    else if (sponsorType == ProfileBackEnd::eSponsorType_Shoe)
    {
        int index = FindIndex("xx_shoe_sponsorship");
        if (index > 0)
            DoUnlocks(mAllChallenges[index]->mCompletionAction);
        mSponsorFlowQueue.push(index);
    }
    else if (sponsorType == ProfileBackEnd::eSponsorType_Truck)
    {
        int index = FindIndex("xx_truck_sponsorship");
        mSponsorFlowQueue.push(index);
    }
    else if (sponsorType == ProfileBackEnd::eSponsorType_Wheel)
    {
        int index = FindIndex("xx_wheel_sponsorship");
        mSponsorFlowQueue.push(index);
    }
}


















/// Makes the train station closest to the local skater (within 5000 units) the profile's starting
/// location.
// 0x829F32B8
void cProgressionManager::UpdateClosestTrainStation()
{
    Sk8::SkaterManager &skaterManager = SimulationSingleton::Get().GetSkaterManager();
    rw::math::vpu::Vector3 userLocation = skaterManager.GetActor(skaterManager.GetLocalIndex())->GetPosition();
    float closestDistance = 5000.0f;    // farther stations are not picked
    unsigned __int64 closestKey = 0;

    eastl::vector<unsigned __int64> trainStationKeys;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), Attrib::StringToKey("train_stations"), trainStationKeys);
    for (eastl::vector<unsigned __int64>::iterator it = trainStationKeys.begin(); it != trainStationKeys.end(); ++it)
    {
        const unsigned __int64 key = *it;
        Attrib::Gen::challenges activity(key, 0);
        if (!activity.DebugOnly() && activity.Location().LocationName != NULL)
        {
            const rw::math::vpu::Matrix44Affine &streamerLocation = SimulationSingleton::Get().GetLocationManager().GetStreamerLocation(activity.Location().LocationName);
            float distance = Math::Distance(userLocation, streamerLocation.GetW());
            if (distance < closestDistance)
            {
                closestDistance = distance;
                closestKey = key;
            }
        }
    }

    Attrib::Gen::challenges activity(closestKey, 0);
    if (activity.GetBase().IsValid())
    {







        XCORE_PRINT("ChallengePrereq", "CLOSEST TRAIN STATION: %s\n ", activity.Location().LocationName);
        static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->SetStartingLocation(activity.Location().LocationName);
    }
}

/// The own-the-spot challenge challengeName was won: the first spot owned adds the 101 screen to its
/// actions; owning every spot adds the krooked board unlock and Gonz's call.
// 0x82A089C8
void cProgressionManager::UpdateOwnTheSpotRewardActions(const char *challengeName)
{
    int actionIndex = 0;
    tImportedChallengeVector completed;
    GetCompletedChallenges(Sk8::Challenge::eChallengeTypes_OwnTheSpot, &completed);
    unsigned int spotCount = GetChallengeCount(Sk8::Challenge::eChallengeTypes_OwnTheSpot);

    if (completed.size() == 1)
    {
        while (mAllChallenges[mChallengeIndex]->mActions[actionIndex][0] != '\0')
            ++actionIndex;
        rw::core::stdc::StringCopy(mAllChallenges[mChallengeIndex]->mActions[actionIndex], "s=101:1stBeatenOTS");
    }
    else if (spotCount == completed.size())
    {
        rw::core::stdc::StringCopy(mAllChallenges[mChallengeIndex]->mCompletionAction, "u=g:krooked_board");
        // (The shipped code tests the address of the first action, which is never NULL, so the call
        // always goes into the second action.)
        if (mAllChallenges[mChallengeIndex]->mActions[0] != NULL)
            actionIndex = 1;
        rw::core::stdc::StringCopy(mAllChallenges[mChallengeIndex]->mActions[actionIndex], "c=gonz01");
    }
}















/// Whether completing the challenge key is a coverage moment (a magazine cover): the photo
/// challenges below and the test photo challenge.
// 0x829ED248
bool cProgressionManager::IsChallengeCoverageMoment(unsigned __int64 key) const
{
    static const char *coverageChallenges[14] =
    {
        "he_u2_photo01", "he_a2_photo01", "he_a3_photo01", "he_a5_photo01", "he_p2_photo01", "he_p4_photo01", "he_p7_photo01",
        "ah_u1_photo01", "ah_a2_photo01", "ah_a3_photo01", "ah_a5_photo01", "ah_p2_photo01", "ah_p4_photo01", "ah_p7_photo01"
    };

    Attrib::Gen::challenges activity(key, 0);
    for (int i = 0; i < 14; ++i)
    {
        if (rw::core::stdc::StringCompare(activity.Name(), coverageChallenges[i]) == 0)
            return true;
    }
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (0x82A8FDF8 returns 0 after the loop) */
    return rw::core::stdc::StringCompare(activity.Name(), "jw_test_photo") == 0;
#else
    return false;
#endif
}



/**
  \brief The a6 film challenge challengeName (hero or anti-hero) was won: while the other one is
         not won yet, its actions become the rank up, the ROP moment, the unlock screen and the pro
         model board of the board sponsor (the first or the second, with the sponsor's call).
*/
// 0x829F36C8
void cProgressionManager::UpdateProBoardRewardActions(const char *challengeName)
{
    if (rw::core::stdc::StringCompare("he_a6_film01", challengeName) != 0 && rw::core::stdc::StringCompare("ah_a6_film01", challengeName) != 0)
        return;

    int completedFilms = 2;
    if (!IsChallengeCompleted("he_a6_film01"))
        --completedFilms;
    if (!IsChallengeCompleted("ah_a6_film01"))
        --completedFilms;
    if (completedFilms >= 2)
        return;

    const char *sponsor = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->GetSponsor(ProfileBackEnd::eSponsorType_Board);
    if (sponsor[0] == '\0')
        return;

    int index = FindIndex(challengeName);
    if (challengeName[0] == 'h')
    {
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[0], "h=2");
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[1], "r=6");
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[2], "u=unlock");
    }
    else
    {
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[0], "a=2");
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[1], "r=13");
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[2], "u=unlock");
    }

    if (completedFilms == 0)
    {
        rw::core::stdc::Sprintf(mAllChallenges[index]->mCompletionAction, "u=g:r_shipment1;u=g:%s_promodel1", sponsor);
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[3], "s=101:ProModelBoard");
        rw::core::stdc::Sprintf(mAllChallenges[index]->mActions[4], "c=procongrats_%s", sponsor);
    }
    else if (completedFilms == 1)
    {
        rw::core::stdc::Sprintf(mAllChallenges[index]->mCompletionAction, "u=g:r_shipment1;u=g:%s_promodel2", sponsor);
        rw::core::stdc::StringCopy(mAllChallenges[index]->mActions[3], "s=101:SecondBoardSponsor");
        rw::core::stdc::Sprintf(mAllChallenges[index]->mActions[4], "c=promodel2_%s", sponsor);
    }
}







































/// Sets the on-open action of the open p6 / a6 film challenge (the one path's of the pair that is
/// open, while neither is completed) to the board sponsor team's film call.
// 0x829FB9B0
void cProgressionManager::UpdateOnOpenAction()
{
    // Hero challenge, anti-hero challenge, on-open action format (the sponsor's name goes in).
    const char *challenges[2][3] =
    {
        { "he_p6_film01", "ah_p6_film01", "c=teamfilm02_%s" },
        { "he_a6_film01", "ah_a6_film01", "c=teamfilm_%s" }
    };

    for (int i = 0; i < 2; ++i)
    {
        const char *heroChallenge = challenges[i][0];
        const char *antiHeroChallenge = challenges[i][1];
        if ((ShouldBeOpen(heroChallenge) && !ShouldBeOpen(antiHeroChallenge)) || (!ShouldBeOpen(heroChallenge) && ShouldBeOpen(antiHeroChallenge)))
        {
            if (!IsChallengeCompleted(heroChallenge) && !IsChallengeCompleted(antiHeroChallenge))
            {
                const char *sponsor = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->GetSponsor(ProfileBackEnd::eSponsorType_Board);
                if (ShouldBeOpen(heroChallenge) && sponsor != NULL)
                    rw::core::stdc::Sprintf(mAllChallenges[FindIndex(heroChallenge)]->mOnOpenAction, challenges[i][2], sponsor);
                else if (ShouldBeOpen(antiHeroChallenge) && sponsor != NULL)
                    rw::core::stdc::Sprintf(mAllChallenges[FindIndex(antiHeroChallenge)]->mOnOpenAction, challenges[i][2], sponsor);
            }
        }
    }
}




/**
  \brief Answer to the "tutorial completed" popup: continue in the career (the tutorial progression
         is cleared) or leave for the front end.
  \param popupId  The popup.
  \param result   0 continue, 1 exit.
  \param pObject  The progression manager.
*/
// 0x82A11728
void cProgressionManager::OnTutorialCompletedSelect(int popupId, int result, void *pObject)
{
    switch (result)
    {
    case 0:
        static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE))->ClearTutorialProgression();
        static_cast<cProgressionManager *>(pObject)->UpdateOpenChallenges();
        SimulationSingleton::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
        break;

    case 1:
        static_cast<Sk8::BE::FEBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE))->SetFEState(Sk8::BE::FEBackEnd::eFE_STATE_EXIT_GAME);
        Sk8::SK8App->EnterFE();
        break;
    }
    StateManagerSingleton::Instance().SetDisableBackpackAndPauseMenu(false);
}








/// Whether the skate shop activity is available: unlocked, and either open or not bound to the
/// career's prerequisites (IgnorePrereqForGlobalStart).
// 0x829FBC20
bool cProgressionManager::IsShopAvailable(const Attrib::Gen::challenges *activity)
{
    XCORE_ASSERT(activity != 0);
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_SKATE_SHOPS, UnlockablesBackEnd::GetStringHash(activity->Name())))
        return false;
    if (activity->IgnorePrereqForGlobalStart())
        return true;
    return ShouldBeOpen(activity->Name());
}




/// Whether a challenge (by name, table index or entry) is a pro skate challenge (kProSkateMatchs).
// 0x829F3A60
bool cProgressionManager::IsProSkateChallenge(const char *challengeName)
{
    return IsProSkateChallenge(FindIndex(challengeName));
}

// 0x829ED388
bool cProgressionManager::IsProSkateChallenge(int index)
{
    XCORE_ASSERT( ( index >= 0 ) && ( index < static_cast<int>( mAllChallenges.size() ) ) );
    return IsProSkateChallenge(mAllChallenges[index]);
}
// 0x829E82A8
bool cProgressionManager::IsProSkateChallenge(cImportedChallengeWrapper *challenge)
{
    for (int i = 0; i < kProSkateMatchCount; ++i)
    {
        if (challenge->mKey == kProSkateMatchs[i].ChallengeKey)
            return true;
    }
    return false;
}









/// Opens the next pro skate challenge once he_p1_skate02 is completed: the first whose pro is
/// unlocked and which is not won yet.
// 0x82A08B68
void cProgressionManager::UpdateOpenChallenges_proskatechallenge()
{
    if (!IsChallengeCompleted("he_p1_skate02"))
        return;

    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    for (int i = 0; i < kProSkateMatchCount; ++i)
    {
        unsigned int proHash = UnlockablesBackEnd::GetStringHash(kProSkateMatchs[i].ProCharacterName);
        int index = FindIndex(kProSkateMatchs[i].ChallengeName);
        if (unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_CHARACTERS, proHash) && !IsChallengeCompleted(index))
        {
            cImportedChallengeWrapper *challenge = mAllChallenges[index];
            mOpenChallenges.push_back(challenge);
            return;
        }
    }
}








/// The number of counted pro skate challenges whose pro is unlocked and which are not won yet; -1
/// when every one is unlocked and won.
// 0x829F3AC0
int cProgressionManager::GetNumberOfAvailableProSkateChallenges()
{
    bool isLadderComplete = true;
    int available = 0;
    UnlockablesBackEnd *unlockables = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    for (int i = 0; i < kProSkateMatchCount; ++i)
    {
        unsigned int proHash = UnlockablesBackEnd::GetStringHash(kProSkateMatchs[i].ProCharacterName);
        int index = FindIndex(kProSkateMatchs[i].ChallengeName);
        if (kProSkateMatchs[i].IncludeInCount)
        {
            if (!unlockables->IsUnlocked(UnlockablesBackEnd::eUNLOCK_CHARACTERS, proHash))
            {
                isLadderComplete = false;
            }
            else if (!IsChallengeCompleted(index))
            {
                ++available;
                isLadderComplete = false;
            }
        }
    }

    int result = -1;
    if (!isLadderComplete)
        result = available;
    return result;
}




/// Whether the Thrasher (anti-hero) path is open: he_u6_film01 is completed.
// 0x829F3BE0
bool cProgressionManager::IsThrasherPathOpen()
{
    return IsChallengeCompleted("he_u6_film01");
}
/// Whether the hero or anti-hero path is completed (its p7 photo challenge); false for the others.
// 0x829F3BF0
bool cProgressionManager::IsPathCompleted(Sk8::BE::eMapProgCategory path)
{
    if (path == Sk8::BE::eMapProgCategory_Hero)
        return IsChallengeCompleted("he_p7_photo01");
    if (path == Sk8::BE::eMapProgCategory_AntiHero)
        return IsChallengeCompleted("ah_p7_photo01");
    return false;
}





/// Another profile is loaded: forgets the single-play speeches and calls played.
// 0x829F3C38
void cProgressionManager::ProfileChanged()
{
    mTriggeredSingleInstanceCameramanSpeech.clear();
    mTriggeredSingleInstanceCellPhoneCalls.clear();
}
/// Whether the player is choosing a sponsor of the kind sponsor (the state for it, and not picked yet).
// 0x829E82F8
bool cProgressionManager::IsWaitingForSponsorChoice(Sk8::BE::ProfileBackEnd::eSponsorType sponsor) const
{
    const ProfileBackEnd *profile = static_cast<const ProfileBackEnd *>(BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    switch (sponsor)
    {
    case ProfileBackEnd::eSponsorType_Board:
        return mState == eStateBoardSponsor && !profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Board);
    case ProfileBackEnd::eSponsorType_Shoe:
        return mState == eStateShoeSponsor && !profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Shoe);
    case ProfileBackEnd::eSponsorType_Truck:
        return mState == eStateTruckSponsor && !profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Truck);
    case ProfileBackEnd::eSponsorType_Wheel:
        return mState == eStateWheelSponsor && !profile->IsSponsorPicked(ProfileBackEnd::eSponsorType_Wheel);
    default:
        return false;
    }
}
