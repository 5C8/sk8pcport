// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The unlockables back end: the list of unlocked items, their new flags, memory card data and display names.
#include "be_unlockables.h"

#include "be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_freeskateoption.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_ownthespotmission.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "fe/fe_movieplayer.h"
#include "juice/juiceskatefemanager.h"
#include "Localizer/localizer.hpp"

#include <ctype.h>

namespace Sk8 {
namespace BE {

enum
{
    kNumCharacters = 28,                ///< Characters GetUnlockableName checks (BackEndState_FreeSkateOption's table).
    kLocIdUnlockablePro = 0xFD5E9F86,   ///< "Pro <name>" unlock text (the HAL id's name is not in the binary).
    kLocIdUnlockableAdidas = 0xEB7BCB10 ///< ID_UNLOCKABLE_ADIDAS: "adidas <name>" unlock text.
};

unsigned int UnlockablesBackEnd::kAllProModelUnlockID = UnlockablesBackEnd::GetStringHash("AllProSponsorBoards");

/**
  \brief Constructs the module with no unlocks, the location names and which categories are shown as rewards.
*/
// 0x838720B8
UnlockablesBackEnd::UnlockablesBackEnd()
    : IBackEndModule(BE_MODULE_UNLOCKABLES), IMemcardSavable("UNLOCKABLES"), mUnlockableCount(0)
{
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_u5_regspark01].mName = "he_u5_regspark01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_u5_regspark01].mHALID = "ID_LOCATION_HE_U5_REGSPARK01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_a4_planbwarehouse01].mName = "he_a4_planbwarehouse01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_a4_planbwarehouse01].mHALID = "ID_LOCATION_HE_A4_PLANBWAREHOUSE01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_p3_mansionpool01].mName = "he_p3_mansionpool01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_p3_mansionpool01].mHALID = "ID_LOCATION_HE_P3_MANSIONPOOL01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_p5_artgallery01].mName = "he_p5_artgallery01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_he_p5_artgallery01].mHALID = "ID_LOCATION_HE_P5_ARTGALLERY01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_ah_u4_diypark01].mName = "ah_u4_diypark01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_ah_u4_diypark01].mHALID = "ID_LOCATION_AH_U4_DIYPARK01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_ah_p3_spillwaypark01].mName = "ah_p3_spillwaypark01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_ah_p3_spillwaypark01].mHALID = "ID_LOCATION_AH_P3_SPILLWAYPARK01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_ah_p5_matrixelevator01].mName = "ah_p5_matrixelevator01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_ah_p5_matrixelevator01].mHALID = "ID_LOCATION_AH_P5_MATRIXELEVATOR01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_fp_pe_megacompound01].mName = "fp_pe_megacompound01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_fp_pe_megacompound01].mHALID = "ID_LOCATION_FP_PE_MEGACOMPOUND01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_fp_pe_stadiumfences01].mName = "fp_pe_stadiumfences01";
    mUnlockLocationTable[eUNLOCK_LOCATIONTYPE_fp_pe_stadiumfences01].mHALID = "ID_UNLOCK_LOCATION_XGAMES";

    // One flag per category, in eUNLOCK_CATEGORY order.
    int i = 0;
    mUnlockShownAsReward[i++] = true;   // eUNLOCK_CLOTHING
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_BOARDACCESSORIES
    mUnlockShownAsReward[i++] = true;   // eUNLOCK_LOCATIONS
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_CHALLENGES
    mUnlockShownAsReward[i++] = true;   // eUNLOCK_CHARACTERS
    mUnlockShownAsReward[i++] = true;   // eUNLOCK_FMV
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_COVERAGE
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_SPONSORSHIP
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_OWN_THE_SPOT
    mUnlockShownAsReward[i++] = true;   // eUNLOCK_OWN_THE_SPOT_OWNED
    mUnlockShownAsReward[i++] = true;   // eUNLOCK_SKATE_SHOPS
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_REPLAY
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_EGGS
    mUnlockShownAsReward[i++] = false;  // eUNLOCK_SECURITY_SETTING
}

/**
  \brief Starts with the default unlocks.
*/
// 0x83872430
void UnlockablesBackEnd::Init()
{
    ResetUnlocks();
}

/**
  \brief Nothing to release.
*/
// 0x83872458
void UnlockablesBackEnd::Purge()
{
}

/**
  \brief Whether an item is unlocked (always, with the Unlock All console variable or Juice setting).
  \param category  Category of the item.
  \param id        Item id (GetStringHash of its name).
  \return          True if unlocked.
*/
// 0x83872460
bool UnlockablesBackEnd::IsUnlocked(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id)
{
    if (kBEUnlockAll)
        return true;
    if (SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >::Get().GetUnlockAll())
        return true;

    bool answer = FindUnlockable(category, id) != NULL;
    return answer;
}

/**
  \brief Whether an item is unlocked and not yet seen (never, while everything is unlocked).
  \param category  Category of the item.
  \param id        Item id.
  \return          True if the unlock is new.
*/
// 0x838724F0
bool UnlockablesBackEnd::IsNewUnlock(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id)
{
    if (kBEUnlockAll)
        return false;
    if (SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >::Get().GetUnlockAll())
        return false;

    UnlockableItem *unlockable = FindUnlockable(category, id);
    if (unlockable != NULL)
        return unlockable->mIsNew;
    else
        return false;
}

/**
  \brief Unlocks an item (as new) unless it already is; a location unlock also counts in the stats.
  \param category  Category of the item.
  \param id        Item id.
*/
// 0x83872590
void UnlockablesBackEnd::Unlock(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id)
{
    if (FindUnlockable(category, id) == NULL)
    {
        mUnlockedUnlockables[mUnlockableCount].mCategory = category;
        mUnlockedUnlockables[mUnlockableCount].mId = id;
        mUnlockedUnlockables[mUnlockableCount++].mIsNew = true;

        StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));
        switch (category)
        {
            case eUNLOCK_LOCATIONS:
                statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_UnlockLocation, 1.0f, false);
                break;
            default:
                break;
        }
    }
}

/**
  \brief Marks an unlocked item as seen.
  \param category  Category of the item.
  \param id        Item id.
*/
// 0x83872680
void UnlockablesBackEnd::ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id)
{
    UnlockableItem *unlockable = FindUnlockable(category, id);
    if (unlockable != NULL)
        unlockable->mIsNew = false;
}

/**
  \brief Marks every unlocked item as seen.
*/
// 0x838726D8
void UnlockablesBackEnd::ResetAllNewUnlocks()
{
    for (int i = 0; i < mUnlockableCount; ++i)
        mUnlockedUnlockables[i].mIsNew = false;
}

/**
  \brief Clears the unlocks and adds the default ones.
*/
// 0x83872730
void UnlockablesBackEnd::ResetUnlocks()
{
    ClearUnlockables();
    AddDefaultUnlocks();
}

/**
  \brief Unlocks what a new profile starts with (intro and viral videos, two skate shops, four characters, the
         security setting), none of it marked new.
*/
// 0x83872760
void UnlockablesBackEnd::AddDefaultUnlocks()
{
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_God_Intro1)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_God_Intro3)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_Cole)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_Hsu)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_Dill)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_PJ)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_Busenitz)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_Gonz)));
    Unlock(eUNLOCK_FMV, GetStringHash(FE::FEMoviePlayer::GetMovieName(FE::eMovie_Viral_Carroll)));
    Unlock(eUNLOCK_SKATE_SHOPS, GetStringHash("dist_financial_skateshop"));
    Unlock(eUNLOCK_SKATE_SHOPS, GetStringHash("dist_urbanres_skateshop"));
    Unlock(eUNLOCK_CHARACTERS, GetStringHash("ip_eric"));
    Unlock(eUNLOCK_CHARACTERS, GetStringHash("IP_joel"));
    Unlock(eUNLOCK_CHARACTERS, GetStringHash("ip_fabio"));
    Unlock(eUNLOCK_CHARACTERS, GetStringHash("IP_shingo"));
    Unlock(eUNLOCK_SECURITY_SETTING, GetStringHash("security_setting"));
    ResetAllNewUnlocks();
}

/**
  \brief Forgets every unlock.
*/
// 0x83872948
void UnlockablesBackEnd::ClearUnlockables()
{
    mUnlockableCount = 0;
}

/**
  \brief Finds an unlocked item.
  \param category  Category of the item.
  \param id        Item id.
  \return          The item, or NULL if it is not unlocked.
*/
// 0x83872960
UnlockablesBackEnd::UnlockableItem *UnlockablesBackEnd::FindUnlockable(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id)
{
    for (int i = 0; i < mUnlockableCount; ++i)
    {
        if (category == mUnlockedUnlockables[i].mCategory && id == mUnlockedUnlockables[i].mId)
            return &mUnlockedUnlockables[i];
    }

    return NULL;
}

/**
  \brief Reads the unlocks from the memory card chunk: the count, then category, id and new flag of every slot.
*/
// 0x83872A00
void UnlockablesBackEnd::LoadData()
{
    if (ReadHashSkipUnknownHashValues("mUnlockableCount"))
    {
        ReadInt(mUnlockableCount, true);
        for (unsigned int i = 0; i < MAX_UNLOCKABLES; ++i)
        {
            if (ReadHashSkipUnknownHashValues(eCATEGORY))
                ReadInt((int &)mUnlockedUnlockables[i].mCategory, true);
            if (ReadHashSkipUnknownHashValues(eID))
                ReadInt((int &)mUnlockedUnlockables[i].mId, true);
            if (ReadHashSkipUnknownHashValues(eISNEW))
                ReadBool(mUnlockedUnlockables[i].mIsNew, true);
        }
    }
}

/**
  \brief Writes the unlocks to the memory card chunk (all MAX_UNLOCKABLES slots, used or not).
*/
// 0x83872B78
void UnlockablesBackEnd::SaveData()
{
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("mUnlockableCount"), mUnlockableCount);
    for (unsigned int i = 0; i < MAX_UNLOCKABLES; ++i)
    {
        WriteIntToChunk(eCATEGORY, mUnlockedUnlockables[i].mCategory);
        WriteIntToChunk(eID, mUnlockedUnlockables[i].mId);
        WriteBoolToChunk(eISNEW, mUnlockedUnlockables[i].mIsNew);
    }
}

/**
  \brief Default data when the memory card has none: the default unlocks.
*/
// 0x83872C80
void UnlockablesBackEnd::DefaultData()
{
    ResetUnlocks();
}

/**
  \brief Lists the new unlocks.
  \param unlockList  Receives the new items (cleared first).
*/
// 0x83872CB0
void UnlockablesBackEnd::GetAllNewUnlocks(eastl::vector<UnlockablesBackEnd::UnlockableItem *,eastl::allocator> &unlockList)
{
    unlockList.clear();
    for (int i = 0; i < mUnlockableCount; ++i)
    {
        if (mUnlockedUnlockables[i].mIsNew)
            unlockList.push_back(&mUnlockedUnlockables[i]);
    }
}

/**
  \brief Lists the new unlocks of one category.
  \param category    The category.
  \param unlockList  Receives the new items (cleared first).
*/
// 0x83872D50
void UnlockablesBackEnd::GetAllNewUnlocks(UnlockablesBackEnd::eUNLOCK_CATEGORY category, eastl::vector<UnlockablesBackEnd::UnlockableItem *,eastl::allocator> &unlockList)
{
    unlockList.clear();
    for (int i = 0; i < mUnlockableCount; ++i)
    {
        if (mUnlockedUnlockables[i].mIsNew && mUnlockedUnlockables[i].mCategory == category)
            unlockList.push_back(&mUnlockedUnlockables[i]);
    }
}

/**
  \brief Lists the new unlocks of the categories shown as rewards (mUnlockShownAsReward).
  \param unlockList  Receives the new items (cleared first).
*/
// 0x83872E18
void UnlockablesBackEnd::GetAllNewUnlocksFiltered(eastl::vector<UnlockablesBackEnd::UnlockableItem *,eastl::allocator> &unlockList)
{
    unlockList.clear();
    for (int i = 0; i < mUnlockableCount; ++i)
    {
        if (!mUnlockShownAsReward[mUnlockedUnlockables[i].mCategory])
            continue;

        if (mUnlockedUnlockables[i].mIsNew)
            unlockList.push_back(&mUnlockedUnlockables[i]);
    }
}

/**
  \brief Counts the new unlocks per category (own-the-spot and sponsorship unlocks left out).
  \param unlockMap  Count of new unlocks by category; counts are added to what it holds.
*/
// 0x83872EE8
void UnlockablesBackEnd::GetAllNewUnlockMap(UnlockablesBackEnd::tUnlockCollection &unlockMap)
{
    for (int i = 0; i < mUnlockableCount; ++i)
    {
        if (mUnlockedUnlockables[i].mCategory == eUNLOCK_OWN_THE_SPOT || mUnlockedUnlockables[i].mCategory == eUNLOCK_SPONSORSHIP)
            continue;

        if (mUnlockedUnlockables[i].mIsNew)
        {
            tUnlockCollection::iterator iter = unlockMap.find(mUnlockedUnlockables[i].mCategory);
            if (iter == unlockMap.end())
                unlockMap[mUnlockedUnlockables[i].mCategory] = 1;
            else
                (*iter).second = (*iter).second + 1;
        }
    }
}

/**
  \brief Hash of an unlock name, case-insensitive: hash = hash * 33 + tolower(c), starting from 0xFFFFFFFF.
  \param id_string  The name.
  \return           The unlock id.
*/
// 0x83873028
unsigned int UnlockablesBackEnd::GetStringHash(const char *id_string)
{
    unsigned int hash = (unsigned int)~0;
    while (*id_string)
    {
        hash = (hash << 5) + hash;
        int lower = tolower(*id_string);
        hash += lower;
        id_string++;
    }
    return hash;
}

/**
  \brief Lists the ids of the unlocked items of one category.
  \param unlockHashes  Receives the ids (appended).
  \param category      The category.
*/
// 0x838730B0
void UnlockablesBackEnd::GetAllUnlockedHashes(eastl::vector<unsigned int,eastl::allocator> &unlockHashes, UnlockablesBackEnd::eUNLOCK_CATEGORY category) const
{
    for (int i = 0; i < mUnlockableCount; ++i)
    {
        if (category == mUnlockedUnlockables[i].mCategory)
            unlockHashes.push_back(mUnlockedUnlockables[i].mId);
    }
}

/**
  \brief The display text (a HAL id or localized text) of an unlocked item, found by trying every name the
         category can have until one hashes to the id.
  \param category    Category of the item.
  \param id          Item id.
  \param unlockName  Receives the text (64 characters).
*/
// 0x83873148
void UnlockablesBackEnd::GetUnlockableName(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id, char *unlockName)
{
    bool found = false;
    const int kMaxUnlockNameSize = 64;

    switch (category)
    {
        case eUNLOCK_CHARACTERS:
        {
            BackEndState_FreeSkateOption *be_fso = static_cast<BackEndState_FreeSkateOption *>(
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_FreeSkateOption));
            char recipeName[64];
            for (int i = 0; i < kNumCharacters; ++i)
            {
                be_fso->GetCharacterRecipeName(recipeName, i);
                if (GetStringHash(recipeName) == id)
                {
                    rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", be_fso->GetCharacterName(i));
                    found = true;
                    break;
                }
            }
            break;
        }

        case eUNLOCK_LOCATIONS:
            for (int i = 0; i < eUNLOCK_LOCATIONTYPE_TOTAL; ++i)
            {
                if (GetStringHash(mUnlockLocationTable[i].mName) == id)
                {
                    rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", mUnlockLocationTable[i].mHALID);
                    found = true;
                    break;
                }
            }
            break;

        case eUNLOCK_FMV:
            for (int i = 0; i < FE::eMovie_Max; ++i)
            {
                if (GetStringHash(FE::FEMoviePlayer::GetMovieName((FE::eMovie)i)) == id)
                {
                    rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", FE::FEMoviePlayer::GetMovieHALID((FE::eMovie)i));
                    found = true;
                    break;
                }
            }
            break;

        case eUNLOCK_CLOTHING:
        {
            // Clothing ids are names built from several parts; try every combination in turn.
            // (The declaration order here reproduces the binary's /Od stack slots.)
            const ProfileBackEnd *profileBackEnd;
            static const char *challengeClothing[] = { "band", "mag" };
            BackEndState_FreeSkateOption *be_fso;
            char recipeName[64];
            const int numNoParamClothing = 4;
            static const char *noParamClothing[] = { "Krooked_board", "generic_sv_promo", "regs", "slappys" };
            char sponsorNames[ProfileBackEnd::eSponsorType_Total][64];

            // Fixed items.
            for (int i = 0; i < numNoParamClothing; ++i)
            {
                if (GetStringHash(noParamClothing[i]) == id)
                {
                    char upper[32];
                    rw::core::stdc::StringToUpperCase(upper, noParamClothing[i]);
                    rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_%s", upper);
                    found = true;
                    break;
                }
            }
            if (found)
                break;

            // Challenge rewards: "<band|mag>_<challenge name>".
            eastl::vector<cImportedChallengeWrapper *> challenges;
            SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetAllChallenges(&challenges);
            for (unsigned int i = 0; i < challenges.size(); ++i)
            {
                char unlockId[32];
                for (int j = 0; j < 2; ++j)
                {
                    rw::core::stdc::Snprintf(unlockId, sizeof(unlockId), "%s_%s", challengeClothing[j], challenges[i]->mName);
                    if (GetStringHash(unlockId) == id)
                    {
                        char upper[16];
                        rw::core::stdc::StringToUpperCase(upper, challengeClothing[j]);
                        rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_%s", upper);
                        found = true;
                        break;
                    }
                }
                if (found)
                    break;
            }
            if (found)
                break;

            if (GetStringHash("r_shipment1") == id || GetStringHash("r_firstunlock") == id || GetStringHash("r_progressionstart") == id)
            {
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_R");
                found = true;
                break;
            }
            if (GetStringHash("s_shoes") == id)
            {
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_S");
                found = true;
                break;
            }

            // Sponsor products and pro models: "<sponsor>_<product>", "<sponsor>_promodel1/2".
            profileBackEnd = static_cast<const ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
            rw::core::stdc::Snprintf(sponsorNames[0], kMaxUnlockNameSize, "%s", profileBackEnd->GetSponsor(ProfileBackEnd::eSponsorType_Board));
            rw::core::stdc::Snprintf(sponsorNames[1], kMaxUnlockNameSize, "%s", profileBackEnd->GetSponsor(ProfileBackEnd::eSponsorType_Wheel));
            rw::core::stdc::Snprintf(sponsorNames[2], kMaxUnlockNameSize, "%s", profileBackEnd->GetSponsor(ProfileBackEnd::eSponsorType_Truck));
            rw::core::stdc::Snprintf(sponsorNames[3], kMaxUnlockNameSize, "%s", profileBackEnd->GetSponsor(ProfileBackEnd::eSponsorType_Shoe));
            for (int i = 0; i < ProfileBackEnd::eSponsorType_Total; ++i)
            {
                static const char *sponsorClothing[] = { "sponsor_board", "sponsor_shoe", "sponsor_truck", "sponsor_wheel" };
                char unlockId[64];
                for (int j = 0; j < 4; ++j)
                {
                    rw::core::stdc::Snprintf(unlockId, kMaxUnlockNameSize, "%s_%s", sponsorNames[i], sponsorClothing[j]);
                    if (GetStringHash(unlockId) == id)
                    {
                        rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_SPONSOR_PRODUCT");
                        found = true;
                        break;
                    }
                }

                rw::core::stdc::Snprintf(unlockId, kMaxUnlockNameSize, "%s_promodel1", sponsorNames[i]);
                if (GetStringHash(unlockId) == id)
                {
                    rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_PROMODEL1");
                    found = true;
                    break;
                }
                rw::core::stdc::Snprintf(unlockId, kMaxUnlockNameSize, "%s_promodel2", sponsorNames[i]);
                if (GetStringHash(unlockId) == id)
                {
                    rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_PROMODEL2");
                    found = true;
                    break;
                }
                if (found)
                    break;
            }

            if (kAllProModelUnlockID == id)
            {
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "ID_UNLOCKABLE_ALLBOARDS");
                found = true;
                break;
            }

            // Pro and adidas outfits of the characters: "pro_<recipe>", "adidas_<recipe>".
            be_fso = static_cast<BackEndState_FreeSkateOption *>(
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_FreeSkateOption));
            for (int i = 0; i < kNumCharacters; ++i)
            {
                be_fso->GetCharacterRecipeName(recipeName, i);

                char unlockId[128];
                rw::core::stdc::Snprintf(unlockId, sizeof(unlockId), "pro_%s", recipeName);
                if (GetStringHash(unlockId) == id)
                {
                    // The character's localized name goes into unlockId, then into the unlock text; the text
                    // starts after the first character.
                    unsigned int charId = EA::Localizer::LocalizerManager::StringHash(be_fso->GetCharacterName(i));
                    EA::Localizer::LocalizerManager::FormatString(unlockId, charId);
                    EA::Localizer::LocalizerManager::FormatString(unlockName, kLocIdUnlockablePro, unlockId + 1);
                    found = true;
                    break;
                }

                rw::core::stdc::Snprintf(unlockId, sizeof(unlockId), "adidas_%s", recipeName);
                if (GetStringHash(unlockId) == id)
                {
                    unsigned int charId = EA::Localizer::LocalizerManager::StringHash(be_fso->GetCharacterName(i));
                    EA::Localizer::LocalizerManager::FormatString(unlockId, charId);
                    EA::Localizer::LocalizerManager::FormatString(unlockName, kLocIdUnlockableAdidas, unlockId + 1);
                    found = true;
                    break;
                }
            }

            if (GetStringHash("pro_Big_black") == id)
            {
                char unlockId[64];
                unsigned int charId = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_BIG_BLACK");
                EA::Localizer::LocalizerManager::FormatString(unlockId, charId);
                EA::Localizer::LocalizerManager::FormatString(unlockName, kLocIdUnlockablePro, unlockId + 1);
                found = true;
                break;
            }
            break;
        }

        case eUNLOCK_SKATE_SHOPS:
            found = true;
            rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", "ID_UNLOCK_SKATESHOP_SLAPPYS");
            break;

        case eUNLOCK_OWN_THE_SPOT_OWNED:
            found = true;
            if (GetStringHash("mp_spotbattle_outskirts_megapark") == id)
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", "ID_LOCATION_MP_SPOTBATTLE_URBANRES_MEGAPARK");
            else if (GetStringHash("mp_spotbattle_financial_xgames") == id)
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", "ID_LOCATION_MP_SPOTBATTLE_FINANCIAL_XGAMES");
            else if (!MissionBackEndManager::IsMissionInactive())
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", MissionBackEndManager::GetOwnTheSpotMission()->GetTitle());
            else
                rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", "#Unknown Unlock Type - this is bad.");
            break;

        default:
            rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", "#Unknown Unlock Type - this is bad.");
            break;
    }

    if (!found)
        rw::core::stdc::Snprintf(unlockName, kMaxUnlockNameSize, "%s", "#Unknown Unlock - this isn't really that bad.");
}

} // namespace BE
} // namespace Sk8
