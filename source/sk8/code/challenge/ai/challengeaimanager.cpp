// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeAIManager: loads and filters the AI paths of the running challenge, picks
/// its AI characters (competitors) and answers questions about them (names, models, announcer and
/// megaramp data), and repositions AI skaters.

#include "challengeaimanager.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "be/be.h"
#include "be/be_players.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/challengestatus.h"
#include "challenge/locationmanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/stategraph/activity.h"
#include "entity/actor.h"
#include "entity/breadcrumbmanager.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/ai_character_groups.h"
#include "generated/attribsys/classes/ai_skater_profiles.h"
#include "generated/eventsys/messages/cmsglocalskaterchanged.h"
#include "generated/eventsys/messages/cmsgsetsessionmarker.h"
#include "generated/eventsys/messages/cmsgskatercreated.h"
#include "generated/eventsys/messages/cmsgskaterdestroyed.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "recipes/marqueeskaterloader.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/sim.h"
#include "xcore/impl/print.h"

#include <string.h>

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/// Number of AI characters a mission holds (BaseMissionBackEnd::mCharacterIDs).
enum { kMaxMissionAICharacters = 6 };

/// Path ID suffix that matches every suffix (Sk8::AIPath::AIPathID::mWildcardSuffix, private).
enum { kAIPathWildcardSuffix = 0xFFFF };

/// tCompetitorInfo::intRootCategory: how a challenge competitor is chosen.
enum
{
    kCompetitorNamedCharacter = 0,  ///< ProfileName names an ai_characters collection.
    kCompetitorRandomCharacter = 1, ///< ProfileName names an ai_character_groups collection to pick from.
};

/**
  \brief Creates the manager with the path filter off.
*/
// 0x829EB310
ChallengeAIManager::ChallengeAIManager()
: mIgnoreFilter(true)
{
}

/**
  \brief Registers the manager as an observer of the skater manager.
*/
// 0x82A0E7C0
void ChallengeAIManager::Init()
{
    SimulationSingleton::Get().GetSkaterManager().AddObserver(this);
}

/**
  \brief Unregisters the manager from the skater manager.
*/
// 0x829F67E8
void ChallengeAIManager::Deinit()
{
    SimulationSingleton::Get().GetSkaterManager().RmvObserver(this);
}

/**
  \brief The number of AI paths the path manager holds.
*/
// 0x829F0D18
int ChallengeAIManager::GetPathCount()
{
    return Sk8::AIPath::ThePathManager::Get().GetPathCount();
}

/**
  \brief Loads the static AI paths of a challenge: the path ID is built from the challenge's
         progression path and rank (major theme and its hero or anti-hero level), progression step,
         challenge type and challenge index.
  \param activity       The challenge.
  \param SKATEProPaths  Load the S.K.A.T.E. paths of the pro challenge instead (hero, pro, step 1,
                        index 2).
*/
// 0x829F0DA0
void ChallengeAIManager::LoadPaths(ChallengeRuntime::cActivity *activity, bool SKATEProPaths)
{
    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();

    ProgressionPath path = PP_AMBIENT;
    ProgressionRank rank = PR_UNKNOWN;
    unsigned char step = activity->ProgressionStep();
    ChallengeType type = CT_WILDCARD;
    unsigned char challengeIndex = activity->Challenge_Index();

    if (SKATEProPaths)
    {
        path = PP_HERO;
        rank = PR_PRO;
        type = CT_SKATE;
        step = 1;
        challengeIndex = 2;
    }
    else
    {
        const ChallengePrereq::eChallengePath theme = activity->MajorTheme();
        if (theme == ChallengePrereq::eChallengePath_Hero)
        {
            const ChallengePrereq::eChallengeLevel level = activity->HeroLevel();
            path = PP_HERO;
            if (level == ChallengePrereq::eChallengeLevel_Amateur)
                rank = PR_AMATEUR;
            else if (level == ChallengePrereq::eChallengeLevel_Pro)
                rank = PR_PRO;
        }
        else if (theme == ChallengePrereq::eChallengePath_AntiHero)
        {
            const ChallengePrereq::eChallengeLevel level = activity->AntiHeroLevel();
            path = PP_ANTIHERO;
            if (level == ChallengePrereq::eChallengeLevel_Amateur)
                rank = PR_AMATEUR;
            else if (level == ChallengePrereq::eChallengeLevel_Pro)
                rank = PR_PRO;
        }

        if (activity->ChallengeType() == eChallengeTypes_BestTrick)
        {
            type = CT_BESTTRICK;
        }
        else if (activity->ChallengeType() == eChallengeTypes_DeathRace)
        {
            type = CT_DEATHRACE;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Demo)
        {
            type = CT_DEMO;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Film)
        {
            type = CT_FILM;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Follow)
        {
            type = CT_FOLLOWLEADER;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Jam)
        {
            type = CT_JAM;
            // Jams outside the progression use the free play pro paths.
            if (activity->MajorTheme() == ChallengePrereq::eChallengePath_ProgressionFree)
            {
                path = PP_FREEPLAY;
                rank = PR_PRO;
            }
        }
        else if (activity->ChallengeType() == eChallengeTypes_Photo)
        {
            type = CT_PHOTO;
        }
        else if (activity->ChallengeType() == eChallengeTypes_PointContest)
        {
            type = CT_POINTCONTEST;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Point2PointRace)
        {
            type = CT_POINTTOPOINT;
        }
        else if (activity->ChallengeType() == eChallengeTypes_OwnTheSpot)
        {
            type = CT_OWNSPOT;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Tutorial)
        {
            type = CT_TUTORIAL;
            path = PP_FREEPLAY;
            rank = PR_UNKNOWN;
        }
        else if (activity->ChallengeType() == eChallengeTypes_SKATE)
        {
            type = CT_SKATE;
        }
        else if (activity->ChallengeType() == eChallengeTypes_StreetSkating
              || activity->ChallengeType() == eChallengeTypes_MegaRamp)
        {
            // The X Games events use the free play best trick paths.
            type = CT_BESTTRICK;
            path = PP_FREEPLAY;
            rank = PR_PATHEND;
        }
        else if (activity->ChallengeType() == eChallengeTypes_Pro)
        {
            type = CT_PROCHALLENGE;
        }
    }

    mAIPathID.SetProgressionPath(path);
    mAIPathID.SetProgressionRank(rank);
    mAIPathID.SetProgressionStep(step);
    mAIPathID.SetChallengeType(type);
    mAIPathID.SetChallengeIndex(challengeIndex);
    mAIPathID.SetDescription("*");
    mAIPathID.SetSuffix(kAIPathWildcardSuffix);
    pathManager.LoadStaticChallengePaths(path, rank, step, type, challengeIndex);
}

/**
  \brief Turns the path filter off and lets every path through again.
*/
// 0x829E7668
void ChallengeAIManager::IgnoreFilter()
{
    mIgnoreFilter = true;
    mMultiFilter.ResetAllPaths();
}

/**
  \brief The path filter.
*/
// 0x829E7688
Sk8::AIPath::MultipleFilter *ChallengeAIManager::GetFilter()
{
    return &mMultiFilter;
}

/**
  \brief Sets the path filter of a round: every non-empty path name of the round is added to the
         filter, unless the round disables the filter.
  \param roundPathFilter  The round's paths.
*/
// 0x829E7698
void ChallengeAIManager::SetFilter(tRoundPaths *roundPathFilter)
{
    mIgnoreFilter = false;
    if (roundPathFilter->intFilterDisabled == 1)
    {
        mIgnoreFilter = true;
        return;
    }

    mRoundPathFilter.intAllowDynamic = roundPathFilter->intAllowDynamic;
    for (int i = 0; i < sizeof(roundPathFilter->PathSubset) / sizeof(roundPathFilter->PathSubset[0]); ++i)
    {
        if (strlen(roundPathFilter->PathSubset[i]) != 0)
        {
            Sk8::AIPath::AIPathID newPath(roundPathFilter->PathSubset[i]);
            mMultiFilter.AddPathID(newPath);
        }
    }
}

/**
  \brief Whether the path filter is on.
*/
// 0x829E7760
bool ChallengeAIManager::isFilterActive()
{
    return !mIgnoreFilter;
}

/**
  \brief Whether the round lets the AI pick its tricks dynamically.
*/
// 0x829E7778
bool ChallengeAIManager::isDynamicTrickSelection()
{
    return mRoundPathFilter.intAllowDynamic > 0;
}

/**
  \brief Unloads the static AI paths.
*/
// 0x829F1250
void ChallengeAIManager::UnloadPaths()
{
    Sk8::AIPath::ThePathManager::Get().UnloadStaticPaths();
}

/**
  \brief Picks the AI characters of a challenge into the active mission: first the competitors
         named by profile, then the random ones picked from their groups; then the mission's
         characters are shuffled and the AI skater manager enters the AI challenge (and loads the
         characters' assets). Does nothing once the challenge assets were requested.
  \param activity         The challenge.
  \param boolNoAssetLoad  Do not load the characters' assets.
*/
// 0x82A0E860
void ChallengeAIManager::SelectCharacters(ChallengeRuntime::cActivity *activity, bool boolNoAssetLoad)
{
    Sk8::AI::AISkaterManager &aiSkaterManager = Sk8::AI::TheAISkaterManager::Get();
    if (aiSkaterManager.HasChallengeAssetRequestOccured())
        return;

    Sk8::BE::MissionBackEndManager::GetActiveMission()->ResetCharacterIDs();

    eastl::vector<unsigned __int64> allCharacters;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::ai_characters::ClassKey(), Attrib::StringToKey("default"), allCharacters);
    eastl::vector<unsigned __int64> allCharacterGroups;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::ai_character_groups::ClassKey(), Attrib::StringToKey("default"), allCharacterGroups);

    // Mission character 0 is the player; the competitors take the slots from 1 on.
    int characterIndex = 0;
    const int competitorCount = activity->Num_Competitors();
    for (int i = 0; i < competitorCount; ++i)
    {
        const tCompetitorInfo compInfo = activity->Competitors(i);
        if (compInfo.intRootCategory == kCompetitorNamedCharacter)
        {
            const unsigned __int64 charKey = GetCharacterID(allCharacters, compInfo.ProfileName);
            ++characterIndex;
            Sk8::BE::MissionBackEndManager::GetActiveMission()->SetCharacterID(characterIndex, charKey);
        }
    }

    for (int i = 0; i < competitorCount; ++i)
    {
        const tCompetitorInfo compInfo = activity->Competitors(i);
        if (compInfo.intRootCategory == kCompetitorRandomCharacter)
        {
            const unsigned __int64 charKey = GetRandomCharacterID(activity, allCharacters, allCharacterGroups, compInfo.ProfileName);
            ++characterIndex;
            Sk8::BE::MissionBackEndManager::GetActiveMission()->SetCharacterID(characterIndex, charKey);
        }
    }

#if defined(SK8_PC)
    for (int i = 0; i < competitorCount; ++i)
    {
        const tCompetitorInfo compInfo = activity->Competitors(i);
        const unsigned __int64 id = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(i + 1);
        XCORE_PRINT("Default", "[challenge ai] competitor %d: category %d profile '%s' -> slot %d character %08x%08x\n", i,
                    (int)compInfo.intRootCategory, compInfo.ProfileName != NULL ? compInfo.ProfileName : "(null)", i + 1,
                    (unsigned int)(id >> 32), (unsigned int)id);
    }
#endif
    Sk8::BE::MissionBackEndManager::GetActiveMission()->ShuffleCharacterIDs(competitorCount + 1);
    aiSkaterManager.EnterAiBasedChallenge();

    if (!boolNoAssetLoad)
        aiSkaterManager.LoadAIChallengeAssets(GetChallengeRecipeVector());
}

/**
  \brief Shuffles the active mission's characters (the challenge's competitors).
  \param activity  The challenge.
*/
// 0x829E77A0
void ChallengeAIManager::ShuffleCharacters(ChallengeRuntime::cActivity *activity)
{
    const int competitorCount = activity->Num_Competitors();
    Sk8::BE::MissionBackEndManager::GetActiveMission()->ShuffleCharacterIDs(competitorCount);
}

/**
  \brief Finds the character of a profile name.
  \param allCharacters  Keys of the ai_characters collections to search.
  \param ProfileName    The character's name attribute.
  \return               Key of the (last) character with that name, 0 if none.
*/
// 0x829EB378
unsigned __int64 ChallengeAIManager::GetCharacterID(eastl::vector<unsigned __int64,eastl::allocator> &allCharacters, const char *ProfileName)
{
    unsigned __int64 characterID = 0;

    for (unsigned __int64 *it = allCharacters.begin(); it != allCharacters.end(); ++it)
    {
        Attrib::Gen::ai_characters characterObject(*it, 0);
        const char *name = "";
        characterObject.name(name);
        if (strcmp(name, ProfileName) == 0)
            characterID = characterObject.GetBase().GetCollection();
    }

    return characterID;
}

/**
  \brief Whether a character takes part in a challenge of this type (its do_* attribute; types
         without one accept every character).
  \param activity        The challenge.
  \param groupCharacter  The character.
*/
// 0x829E7818
bool ChallengeAIManager::CheckCharacterValidity(ChallengeRuntime::cActivity *activity, Attrib::Gen::ai_characters groupCharacter)
{
    bool valid = true;

    if (activity->ChallengeType() == eChallengeTypes_BestTrick)
    {
        if (!groupCharacter.do_best_trick())
            valid = false;
    }
    else if (activity->ChallengeType() == eChallengeTypes_DeathRace)
    {
        if (!groupCharacter.do_deathrace())
            valid = false;
    }
    else if (activity->ChallengeType() == eChallengeTypes_Demo)
    {
        if (!groupCharacter.do_demo())
            valid = false;
    }
    else if (activity->ChallengeType() == eChallengeTypes_Jam)
    {
        if (!groupCharacter.do_jam())
            valid = false;
    }
    else if (activity->ChallengeType() == eChallengeTypes_SKATE)
    {
        if (!groupCharacter.do_skate())
            valid = false;
    }
    else if (activity->ChallengeType() == eChallengeTypes_StreetSkating)
    {
        if (!groupCharacter.do_xgames_streetskating())
            valid = false;
    }
    else if (activity->ChallengeType() == eChallengeTypes_MegaRamp)
    {
        if (!groupCharacter.do_xgames_megaramp())
            valid = false;
    }

    return valid;
}

/**
  \brief Collects the characters of a character group that may take part in the challenge and
         are not yet in the active mission.
  \param activity            The challenge.
  \param allCharacterGroups  Keys of the ai_character_groups collections.
  \param ProfileName         Name of the group.
  \param groupCharacters     Receives the characters' keys.
*/
// 0x82A04E70
void ChallengeAIManager::GetCharactersFromGroup(ChallengeRuntime::cActivity *activity, eastl::vector<unsigned __int64,eastl::allocator> &allCharacterGroups, const char *ProfileName, eastl::vector<unsigned __int64,eastl::allocator> &groupCharacters)
{
    Attrib::Gen::ai_character_groups group;
    for (unsigned __int64 *it = allCharacterGroups.begin(); it != allCharacterGroups.end(); ++it)
    {
        Attrib::Gen::ai_character_groups candidate(*it, 0);
        const char *name = "";
        candidate.name(name);
        if (strcmp(name, ProfileName) == 0)
            group = candidate;
    }

    for (unsigned int i = 0; i < group.Num_Characters(); ++i)
    {
        Attrib::Gen::ai_characters groupCharacter(group.Characters(i), 0);
        const unsigned __int64 intCharacterID = groupCharacter.GetBase().GetCollection();
        if (CheckCharacterValidity(activity, groupCharacter)
            && Sk8::BE::MissionBackEndManager::GetActiveMission()->CharacterNotInMission(intCharacterID))
        {
            groupCharacters.push_back(intCharacterID);
        }
    }
}

/**
  \brief Collects the characters of the default character group (the group whose defaultGroup
         attribute is set) that are not yet in the active mission.
  \param allCharacterGroups  Keys of the ai_character_groups collections.
  \param groupCharacters     Receives the characters' keys.
*/
// 0x82A05158
void ChallengeAIManager::GetCharactersFromDefaultGroup(eastl::vector<unsigned __int64,eastl::allocator> &allCharacterGroups, eastl::vector<unsigned __int64,eastl::allocator> &groupCharacters)
{
    Attrib::Gen::ai_character_groups group;
    for (unsigned __int64 *it = allCharacterGroups.begin(); it != allCharacterGroups.end(); ++it)
    {
        Attrib::Gen::ai_character_groups candidate(*it, 0);
        bool isDefaultGroup = false;
        candidate.defaultGroup(isDefaultGroup);
        if (isDefaultGroup)
            group = candidate;
    }

    for (unsigned int i = 0; i < group.Num_Characters(); ++i)
    {
        Attrib::Gen::ai_characters groupCharacter(group.Characters(i), 0);
        const unsigned __int64 intCharacterID = groupCharacter.GetBase().GetCollection();
        if (Sk8::BE::MissionBackEndManager::GetActiveMission()->CharacterNotInMission(intCharacterID))
            groupCharacters.push_back(intCharacterID);
    }
}

/**
  \brief Picks a random character of a character group for the challenge (from the default group
         when the named group has none left).
  \param activity            The challenge.
  \param allCharacters       Keys of the ai_characters collections.
  \param allCharacterGroups  Keys of the ai_character_groups collections.
  \param ProfileName         Name of the group.
  \return                    Key of the character, 0 if there is none.
*/
// 0x82A053C0
unsigned __int64 ChallengeAIManager::GetRandomCharacterID(ChallengeRuntime::cActivity *activity, eastl::vector<unsigned __int64,eastl::allocator> &allCharacters, eastl::vector<unsigned __int64,eastl::allocator> &allCharacterGroups, const char *ProfileName)
{
    int characterCount = 0;
    unsigned __int64 characterID = 0;
    eastl::vector<unsigned __int64> groupCharacters;

    GetCharactersFromGroup(activity, allCharacterGroups, ProfileName, groupCharacters);
    for (unsigned __int64 *it = groupCharacters.begin(); it != groupCharacters.end(); ++it)
        ++characterCount;

    if (characterCount == 0)
    {
        GetCharactersFromDefaultGroup(allCharacterGroups, groupCharacters);
        for (unsigned __int64 *it = groupCharacters.begin(); it != groupCharacters.end(); ++it)
            ++characterCount;
    }

    // GetRandomNumber returns 1..characterCount: the characterObject at that position is picked.
    int countdown = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus().GetRandomNumber(characterCount);
    for (unsigned __int64 *it = groupCharacters.begin(); it != groupCharacters.end(); ++it)
    {
        if (--countdown == 0)
        {
            Attrib::Gen::ai_characters characterObject(*it, 0);
            characterID = characterObject.GetBase().GetCollection();
        }
    }

    return characterID;
}

/**
  \brief Collects the keys of all ai_characters collections.
  \param keyVector  Receives the keys.
*/
// 0x829E7A68
void ChallengeAIManager::GetAllCharacters(eastl::vector<unsigned __int64,eastl::allocator> &keyVector)
{
    AttribSysUtils::GetLeafCollections(Attrib::Gen::ai_characters::ClassKey(), Attrib::StringToKey("default"), keyVector);
}

/**
  \brief Collects the keys of all ai_character_groups collections.
  \param keyVector  Receives the keys.
*/
// 0x829E7AD8
void ChallengeAIManager::GetAllCharacterGroups(eastl::vector<unsigned __int64,eastl::allocator> &keyVector)
{
    AttribSysUtils::GetLeafCollections(Attrib::Gen::ai_character_groups::ClassKey(), Attrib::StringToKey("default"), keyVector);
}

/**
  \brief The ai_character_name of one of the active mission's characters ("" if it has none).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EB4A8
const char *ChallengeAIManager::GetCharacterName(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    const char *name = "";
    characterObject.ai_character_name(name);
    return name;
}

/**
  \brief The long name string ID (Name_HALID_Long) of one of the active mission's characters ("" if
         it has none).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EB570
const char *ChallengeAIManager::GetCharacterLongHAL(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    const char *name = "";
    characterObject.Name_HALID_Long(name);
    return name;
}

/**
  \brief Whether one of the active mission's characters goes by a generic name: its short name
         string ID is empty or "###GENERIC###" (also true when no mission is active).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EB638
bool ChallengeAIManager::CheckGenericPlayerName(int intAIID)
{
    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return true;

    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    const char *characterName = "";
    characterObject.Name_HALID_Short(characterName);
    if (strlen(characterName) == 0)
        return true;

    return strcmp(characterName, "###GENERIC###") == 0;
}

/**
  \brief The short name string ID (Name_HALID_Short) of one of the active mission's characters (""
         if it has none).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EB798
const char *ChallengeAIManager::GetCharacterShortHAL(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    const char *name = "";
    characterObject.Name_HALID_Short(name);
    return name;
}

/**
  \brief The model name of one of the active mission's characters ("" for an empty slot or a
         character without one).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EB860
const char *ChallengeAIManager::GetCharacterModel(int intAIID)
{
    const unsigned __int64 characterID = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID);
    Attrib::Gen::ai_characters characterObject(characterID, 0);
    if (characterID == 0)
        return "";

    tModelInfo characterModel;
    characterModel.ModelName = "";
    characterObject.ai_character_model(characterModel);
    return characterModel.ModelName;
}

/**
  \brief The marquee recipe of one of the active mission's characters (from its model name).
  \param intAIID  Index of the character in the mission.
  \return         The recipe, eMarqueeRecipe_None for an empty slot.
*/
// 0x829EB948
Schema::eMarqueeRecipe ChallengeAIManager::GetCharacterRecipe(int intAIID)
{
    const unsigned __int64 characterID = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID);
    if (characterID == 0)
        return Schema::eMarqueeRecipe_None;

    Attrib::Gen::ai_characters characterObject(characterID, 0);
    tModelInfo characterModel;
    characterModel.ModelName = "";
    characterObject.ai_character_model(characterModel);
    return Schema::MarqueeSkaterLoader::GetIDForName(characterModel.ModelName);
}

/**
  \brief The AI skater profile name of one of the active mission's characters.
  \param intAIID  Index of the character in the mission.
  \return         The name of its ai_skater_profiles collection, "default" for an empty slot.
*/
// 0x829EBA20
const char *ChallengeAIManager::GetCharacterProfile(int intAIID)
{
    const unsigned __int64 characterID = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID);
    if (characterID == 0)
        return "default";

    Attrib::Gen::ai_characters characterObject(characterID, 0);
    Attrib::Gen::ai_skater_profiles charProfile(characterObject.ai_character_profile(), 0);
#if defined(SK8_PC)
    // PC: a character whose ai_character_profile names a collection the vault does not have (ambient_skater05 ->
    // 2ba0edbf04a1c6e4, referenced once and absent from the collection table) gave NULL here, and PlayerUI's
    // cMsgSpawnAi handler ran strlen on it (he_p1_besttrick03 from the debug menu: the 'pro' group had no best trick
    // character left, the default group picked ambient_skater05). Such a character gets the empty slot's profile.
    if (charProfile.name() == NULL)
    {
        const char *characterName = "";
        characterObject.name(characterName);
        const unsigned __int64 profileKey = characterObject.ai_character_profile().GetCollectionKey();
        XCORE_PRINT("Default", "[challenge ai] character %d (%08x%08x '%s'): profile %08x%08x missing, using default\n", intAIID,
                    (unsigned int)(characterID >> 32), (unsigned int)characterID, characterName != NULL ? characterName : "(null)",
                    (unsigned int)(profileKey >> 32), (unsigned int)profileKey);
        return "default";
    }
#endif
    return charProfile.name();
}

/**
  \brief A random announcer speech for one of the active mission's characters winning (one of its
         AudioAnnouncerCAIisLeader entries).
  \param intAIID  Index of the character in the mission.
  \return         The speech ID, 0 if the character has none.
*/
// 0x829F12C0
int ChallengeAIManager::GetCharacterAnnounceWinning(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    if (characterObject.Num_AudioAnnouncerCAIisLeader() == 0)
        return 0;

    const int index = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus().GetRandomNumber(characterObject.Num_AudioAnnouncerCAIisLeader()) - 1;
    // The binary zero-extends the speech ID (lhz).
    return static_cast<unsigned short>(characterObject.AudioAnnouncerCAIisLeader(index));
}

/**
  \brief The announcer ID of one of the active mission's characters (AudioAnnouncerID).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EBB58
Sk8::Audio::eSk8Spch_Announcer_ID ChallengeAIManager::GetAnnouncerCharacterWinningId(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    return characterObject.AudioAnnouncerID();
}

/**
  \brief A random X Games announcer speech for one of the active mission's characters winning (one
         of its AudioXGamesCAIisLeader entries).
  \param intAIID  Index of the character in the mission.
  \return         The speech ID, 0 if the character has none.
*/
// 0x829F14A0
int ChallengeAIManager::GetCharacterXGamesWinning(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    if (characterObject.Num_AudioXGamesCAIisLeader() == 0)
        return 0;

    const int index = SimulationSingleton::Get().GetChallengeSys().GetChallengeStatus().GetRandomNumber(characterObject.Num_AudioXGamesCAIisLeader()) - 1;
    // The binary zero-extends the speech ID (lhz).
    return static_cast<unsigned short>(characterObject.AudioXGamesCAIisLeader(index));
}

/**
  \brief The megaramp wipe-out chance of one of the active mission's characters (0 if it has none).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EBC28
int ChallengeAIManager::GetCharacterMegarampWipeoutChance(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    unsigned char wipeOutChance = 0;
    characterObject.Megaramp_WipeOutChance(wipeOutChance);
    return wipeOutChance;
}

/**
  \brief The highest megaramp score of one of the active mission's characters (0 if it has none).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EBCF0
float ChallengeAIManager::GetCharacterMegarampScoreMax(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    float score = 0.0f;
    characterObject.Megaramp_Score_Max(score);
    return score;
}

/**
  \brief The lowest megaramp score of one of the active mission's characters (0 if it has none).
  \param intAIID  Index of the character in the mission.
*/
// 0x829EBDC8
float ChallengeAIManager::GetCharacterMegarampScoreMin(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    float score = 0.0f;
    characterObject.Megaramp_Score_Min(score);
    return score;
}

/**
  \brief How likely (percent) one of the active mission's characters is to do an ABD trick.
  \param intAIID  Index of the character in the mission.
*/
// 0x829EBEA0
int ChallengeAIManager::GetPercentageWillDoABDTrick(int intAIID)
{
    Attrib::Gen::ai_characters characterObject(Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID), 0);
    return characterObject.PercentageWillDoABDTrick();
}

/**
  \brief The marquee recipes the challenge's AI characters need, each once. Without an active
         mission: a_hero_skater and jason_dill.
*/
// 0x82A0AD40
eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> ChallengeAIManager::GetChallengeRecipeVector()
{
    eastl::vector<Schema::eMarqueeRecipe> recipes;

    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
    {
        recipes.push_back(Schema::eMarqueeRecipe_a_hero_skater);
        recipes.push_back(Schema::eMarqueeRecipe_jason_dill);
        return recipes;
    }

    for (int i = 0; i < kMaxMissionAICharacters; ++i)
    {
        const Schema::eMarqueeRecipe curAIRecipe = GetCharacterRecipe(i);

        bool isNewRecipe = true;
        for (Schema::eMarqueeRecipe *it = recipes.begin(); it != recipes.end(); ++it)
        {
            if (*it == curAIRecipe)
                isNewRecipe = false;
        }
        if (curAIRecipe == Schema::eMarqueeRecipe_None)
            isNewRecipe = false;

        if (isNewRecipe)
            recipes.push_back(curAIRecipe);
    }

    return recipes;
}

/**
  \brief Sends the AI skaters back to the ambient world (leaves the AI challenge).
*/
// 0x829F1680
void ChallengeAIManager::CAIBackToAmbient()
{
    Sk8::AI::TheAISkaterManager::Get().ExitAiBasedChallenge(false);
}

/**
  \brief The speech character (aud_character) of one of the active mission's characters.
  \param intAIID  Index of the character in the mission.
  \return         The character, eSk8Character_Unknown for an empty slot or an unknown character.
*/
// 0x829EBF70
Sk8::Audio::eSk8Characters ChallengeAIManager::GetAudioCharacter(int intAIID)
{
    const unsigned __int64 characterID = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCharacterID(intAIID);
    if (characterID != 0)
    {
        Attrib::Gen::ai_characters characterObject(characterID, 0);
        if (characterObject.GetBase().IsValid())
            return characterObject.aud_character();
    }

    return Sk8::Audio::eSk8Character_Unknown;
}

/**
  \brief Moves a skater to a spawn position: an AI skater is placed there directly, any other is
         teleported by a cMsgTeleport (only the local player's in an online game), optionally with
         its session marker set there too.
  \param aiID              Player index of the skater.
  \param locationID        Location to make active first, or NULL for the active one.
  \param posID             Spawn position in the location.
  \param repositionMarker  Also set the session marker (cMsgSetSessionMarker).
*/
// 0x829F6888
void ChallengeAIManager::RepositionAI(int aiID, const tLocationID *locationID, int posID, bool repositionMarker)
{
    Sk8::BE::PlayersBackEnd *playersBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    if (playersBackEnd->GetPlayerType(aiID) == Sk8::BE::PT_None)
        return;

    Sk8::cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();
    if (locationID != NULL)
        locationManager.SetActiveLocation(locationID->LocationName, false);
    const rw::math::vpu::Matrix44Affine spawnPos = locationManager.GetSpawnLocation(posID);

    ChallengeOnlineManager &onlineManager = SimulationSingleton::Get().GetChallengeSys().GetOnlineManager();
    Sk8::Actor *actor = SimulationSingleton::Get().GetSkaterManager().FindByIndex(aiID);
    if (actor == NULL)
    {
        // Online, the remote players' skaters may not exist here yet: they are still teleported.
        if (!onlineManager.GetIsOnlineMode())
        {
#line 753
            XCORE_PRINT("Challenge", "Warning actor is Null for Player %d \n", aiID);
            return;
        }
    }
    else if (actor->GetAIController() != NULL)
    {
        actor->SetTransform(spawnPos);
        return;
    }

    if (aiID == onlineManager.GetLocalPlayerIndex() || !onlineManager.GetIsOnlineMode())
    {
        GameSimulationBroadcaster &broadcaster = SimulationSingleton::Get().GetBroadcaster();

        cMsgTeleport msg(spawnPos);
        broadcaster.SendMsg(msg);

        if (repositionMarker)
        {
            cMsgSetSessionMarker msg2(spawnPos, actor->GetLastSetFootForward());
            broadcaster.SendMsg(msg2);
        }
    }
}

/**
  \brief Sets the respawn position of a skater's bread crumbs to a spawn position.
  \param intAIID     Player index of the skater (also the spawn position in the location).
  \param locationID  Location to make active first, or NULL for the active one.
*/
// 0x829F16F8
void ChallengeAIManager::SetAIBreadCrumbLocation(int intAIID, tLocationID *locationID)
{
    Sk8::Actor *actor = SimulationSingleton::Get().GetSkaterManager().FindByIndex(intAIID);

    Sk8::cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();
    if (locationID != NULL)
        locationManager.SetActiveLocation(locationID->LocationName, false);
    const rw::math::vpu::Matrix44Affine spawnPos = locationManager.GetSpawnLocation(intAIID);

    if (actor != NULL)
        actor->GetBreadCrumbSystem()->SetRespawnPosition(spawnPos);
}

/**
  \brief ISkaterObserver: tells the challenge system that a skater was created (cMsgSkaterCreated).
  \param actor  The skater.
*/
// 0x829F6CB8
void ChallengeAIManager::OnSkaterCreated(const Sk8::Actor *actor)
{
#line 804
    XCORE_ASSERT(actor != 0);
    cMsgSkaterCreated skaterCreated(actor->GetPlayerID());
    SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(skaterCreated);
}

/**
  \brief ISkaterObserver: tells the challenge system that a skater was destroyed
         (cMsgSkaterDestroyed).
  \param actor  The skater.
*/
// 0x829F6DF0
void ChallengeAIManager::OnSkaterDestroyed(const Sk8::Actor *actor)
{
#line 812
    XCORE_ASSERT(actor != 0);
    cMsgSkaterDestroyed skaterDestroyed(actor->GetPlayerID());
    SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(skaterDestroyed);
}

/**
  \brief ISkaterObserver: tells the challenge system that the local skater changed
         (cMsgLocalSkaterChanged, player -1 for none).
  \param actor  The new local skater, or NULL.
*/
// 0x829F6F28
void ChallengeAIManager::OnLocalSkaterChanged(const Sk8::Actor *actor)
{
    cMsgLocalSkaterChanged localSkaterChanged(actor != NULL ? actor->GetPlayerID() : -1);
    SimulationSingleton::Get().GetChallengeSys().GetBroadcaster().SendMsg(localSkaterChanged);
}

} // namespace Challenge
} // namespace Sk8
