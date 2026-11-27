// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_FreeSkateOption: the free skate setup screen (character, location, traffic/pedestrian/security).

#include "bestate_freeskateoption.h"

#include "be/be_eastereggs.h"
#include "be/be_game.h"
#include "be/be_profile.h"
#include "be/be_unlockables.h"
#include "be/bestates/bestate_manager.h"
#include "be/cac/be_cac.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "recipes/marqueeskaterloader.h"

#include <string.h>

/// Length of the marquee skater name buffers handed to Schema::MarqueeSkaterLoader::GetSkaterName.
enum { kFreeSkateSkaterNameLength = 64 };

/// Number of entries in BackEndState_FreeSkateOption::mFreeSkateLocations.
enum { kFreeSkateNumLocations = 9 };

namespace {

cVarBoolRef kbUnlockFreeSkateSetting("FE", "kbUnlockFreeSkateSetting", "Unlock FreeSkate Setting", false, NULL);

}

namespace Sk8 {

const char *BackEndState_FreeSkateOption::xGamePreq1 = "fp_pe_bestrick01";
const char *BackEndState_FreeSkateOption::xGamePreq2 = "fp_pe_bestrick02";
const char *BackEndState_FreeSkateOption::lockedFileName = "locked";

BackEndState_FreeSkateOption::tCharacterItem BackEndState_FreeSkateOption::mCharacterTable[eCharacter_Total] =
{
    { "ID_COMMON_ALEX_CHALMERS",    "source/images/players/photo_pro_chalmers.swf",   Schema::eMarqueeRecipe_alex_chalmers },
    { "ID_COMMON_ALI_BOULALA",      "source/images/players/photo_pro_boulala.swf",    Schema::eMarqueeRecipe_ali_boulala },
    { "ID_COMMON_CHRIS_COLE",       "source/images/players/photo_pro_cole.swf",       Schema::eMarqueeRecipe_chris_cole },
    { "ID_COMMON_CHRIS_HASLAM",     "source/images/players/photo_pro_haslam.swf",     Schema::eMarqueeRecipe_chris_haslam },
    { "ID_COMMON_COLIN_MACKAY",     "source/images/players/photo_pro_mackay.swf",     Schema::eMarqueeRecipe_colin_mckay },
    { "ID_COMMON_DANNY_WAY",        "source/images/players/photo_pro_way.swf",        Schema::eMarqueeRecipe_danny_way },
    { "ID_COMMON_DENNIS_BUSENTIZ",  "source/images/players/photo_pro_busenitz.swf",   Schema::eMarqueeRecipe_dennis_busenitz },
    { "ID_COMMON_JASON_DILL",       "source/images/players/photo_pro_dill.swf",       Schema::eMarqueeRecipe_jason_dill },
    { "ID_COMMON_JERRY_HSU",        "source/images/players/photo_pro_hsu.swf",        Schema::eMarqueeRecipe_jerry_hsu },
    { "ID_COMMON_JOHN_RATTRAY",     "source/images/players/photo_pro_rattray.swf",    Schema::eMarqueeRecipe_john_rattray },
    { "ID_COMMON_GONZ",             "source/images/players/photo_pro_gonz.swf",       Schema::eMarqueeRecipe_mark_gonzales },
    { "ID_COMMON_MIKE_CARROLL",     "source/images/players/photo_pro_carroll.swf",    Schema::eMarqueeRecipe_mike_carroll },
    { "ID_COMMON_PAT_DUFFY",        "source/images/players/photo_pro_duffy.swf",      Schema::eMarqueeRecipe_pat_duffy },
    { "ID_COMMON_PAUL_RODRIGUEZ",   "source/images/players/photo_pro_rodriguez.swf",  Schema::eMarqueeRecipe_paul_rodriguez },
    { "ID_COMMON_PJ_LADD",          "source/images/players/photo_pro_ladd.swf",       Schema::eMarqueeRecipe_pj_ladd },
    { "ID_COMMON_ROB_DYRDEK",       "source/images/players/photo_pro_dyrdek.swf",     Schema::eMarqueeRecipe_rob_dyrdek },
    { "ID_COMMON_RYAN_GALLANT",     "source/images/players/photo_pro_gallant.swf",    Schema::eMarqueeRecipe_rhyan_gallant },
    { "ID_COMMON_RYAN_SMITH",       "source/images/players/photo_pro_smith.swf",      Schema::eMarqueeRecipe_ryan_smith },
    { "ID_COMMON_TERRY_KENNEDY",    "source/images/players/photo_pro_kennedy.swf",    Schema::eMarqueeRecipe_terry_kennedy },
    { "ID_MARQUEE_SHINGO",          "source/images/players/photo_pro_ip_shingo.swf",  Schema::eMarqueeRecipe_ip_shingo },
    { "ID_MARQUEE_ERIC",            "source/images/players/photo_pro_ip_eric.swf",    Schema::eMarqueeRecipe_ip_eric },
    { "ID_MARQUEE_JOEL",            "source/images/players/photo_pro_ip_joel.swf",    Schema::eMarqueeRecipe_ip_joel },
    { "ID_MARQUEE_FABIO",           "source/images/players/photo_pro_ip_fabio.swf",   Schema::eMarqueeRecipe_ip_fabio },
    { "ID_MARQUEE_FREEWAY",         "source/images/players/photo_pro_ip_freeway.swf", Schema::eMarqueeRecipe_ip_freeway },
    { "ID_MARQUEE_SAMMY",           "source/images/players/photo_pro_ip_sammy.swf",   Schema::eMarqueeRecipe_ip_sammy },
    { "ID_MARQUEE_MIKE",            "source/images/players/photo_pro_ip_mike.swf",    Schema::eMarqueeRecipe_ip_mike1 },
    { "ID_MARQUEE_SLAPPY",          "source/images/players/photo_pro_ip_slappy.swf",  Schema::eMarqueeRecipe_ip_slappy },
    { "ID_COMMON_DEM_BONES",        "source/images/players/photo_pro_dembonez.swf",   Schema::eMarqueeRecipe_dem_bones },
    { "ID_MARQUEE_CAC",             "source/images/players/photo_cac.swf",            Schema::eMarqueeRecipe_None }       // the player's created skater
};

BackEndState_FreeSkateOption::tCharacterItem BackEndState_FreeSkateOption::mFreeSkateCharacters[eCharacter_Total];
char BackEndState_FreeSkateOption::tempBuffer[64];

// Built at start-up by a dynamic initializer (tLocationItem has a const member).
BackEndState_FreeSkateOption::tLocationItem BackEndState_FreeSkateOption::mFreeSkateLocations[kFreeSkateNumLocations] =
{
    { "ID_LOCATION_LIBRARY",          "Z_Library",    "OPEN",                  "BAM", "source/images/locations/34_location_photo_library.swf",          Net::PD_Financial },
    { "ID_LOCATION_MP_HE_A1_SKATE02", "Z_SkatePlaza", "OPEN",                  "BAM", "source/images/locations/05_location_photo_loweroldtown.swf",     Net::PD_OldTown },
    { "ID_LOCATION_MATRIX_PLAZA",     "Z_Matrix",     "OPEN",                  "BAM", "source/images/locations/01_location_photo_matrixplaza.swf",      Net::PD_Financial },
    { "ID_LOCATION_PARKADE",          "Z_Parkade",    "OPEN",                  "BAM", "source/images/locations/03_location_photo_parkade.swf",          Net::PD_Financial },
    { "ID_LOCATION_X_GAMES",          "Z_XGames",     "fp_pe_stadiumfences01", "BAM", "source/images/locations/13_location_photo_xgames.swf",           Net::PD_Financial },
    { "ID_LOCATION_COMMUNITY_CENTER", "Z_Community",  "OPEN",                  "BAM", "source/images/locations/08_location_photo_communitycenter.swf",  Net::PD_Suburbs },
    { "ID_LOCATION_PJ_MANSION",       "Z_PJMansion",  "he_p3_mansionpool01",   "BAM", "source/images/locations/11_location_photo_pjmansion.swf",        Net::PD_Suburbs },
    { "ID_LOCATION_SCHOOL",           "Z_School",     "OPEN",                  "BAM", "source/images/locations/10_location_photo_elementaryschool.swf", Net::PD_Suburbs },
    { "ID_LOCATION_ART_GALLERY",      "Z_ArtGallery", "OPEN",                  "BAM", "source/images/locations/07_location_photo_artGallery.swf",       Net::PD_Urban }
};

/// Reads the current free skate settings from the game back end, rebuilds the character list and opens
/// the screen.
#line 41
// 0x838B5C90
void BackEndState_FreeSkateOption::OnEnter()
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);

    mTrafficSetting = gameBackEnd->GetTrafficSetting();
    mPedestrianSetting = gameBackEnd->GetPedestrianSetting();
    mSecuritySetting = gameBackEnd->GetSecuritySetting();

    mSelectedCharacterIndex = 0;
    mSelectedLocationIndex = 0;
    mLocationDistrict = Net::PD_NotAvailable;

    DoInitialUnlock();
    InitializeSkaters();

    gameBackEnd->SetCharacter(mFreeSkateCharacters[mSelectedCharacterIndex].mRecipe);
    gameBackEnd->SetLocationName(mFreeSkateLocations[mSelectedLocationIndex].mNameID);

    // The completed pro challenges are fetched but never read: whatever used them (lines 68-83 of the
    // original) is not in the binary. Security stays unlocked.
    eastl::vector<cImportedChallengeWrapper *> tempChallengeList;
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetCompletedChallenges(Challenge::eChallengeTypes_Pro, BE::eMapProgCategory_Hero, &tempChallengeList);

    mSecurityLocked = false;

    OpenScreen(FE::eSk8FEScreenState_FreeSkateOption, NULL);
}


















// 0x838B5DF0
void BackEndState_FreeSkateOption::OnLeave()
{
    CloseScreen(false);
}
/// Starts on the character page.
// 0x838B5E30
void BackEndState_FreeSkateOption::OnLoaded()
{
    mState = eFreeSkateOptionState_character;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, mState);
}

// 0x838B5E80
void BackEndState_FreeSkateOption::OnMenuSelect(int menuId, int index, const char *pItemText)
{
}

/// Next advances a page (from settings it starts free skate); previous goes back (from characters: main menu).
// 0x838B5E98
bool BackEndState_FreeSkateOption::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptNext)
    {
        if (mState == eFreeSkateOptionState_location || mState == eFreeSkateOptionState_character)
        {
            GotoNextState();
            FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_ADVANCE);
        }
        else
        {
            // Settings page: start free skate.
            mLocationDistrict = mFreeSkateLocations[mSelectedLocationIndex].mDistrict;
            UpdateGameSettings();

            BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
            gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_ProfileFreeSkate);

            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            fe.StartGameModule();

            return true;
        }
    }
    else if (keycode == FE::eAptInput_AptPrevious)
    {
        if (mState == eFreeSkateOptionState_location || mState == eFreeSkateOptionState_settings)
        {
            GotoPreviousState();
            FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_BACK);
        }
        else
        {
            StateManagerBackEnd &beState = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            beState.SetState(FE::eSk8HUDState_MainMenu, -1);
            return true;
        }
    }

    return false;
}







/// Moves on from the character page or the location page when the selection is unlocked, and shows the page.
// 0x838B5FD0
void BackEndState_FreeSkateOption::GotoNextState()
{
    switch (mState)
    {
        case eFreeSkateOptionState_settings:    // UNPROVEN enumerator: an empty case group the binary keeps
            break;
        case eFreeSkateOptionState_character:
            if (IsCharacterUnlocked(mSelectedCharacterIndex))
                mState = eFreeSkateOptionState_location;
            break;
        case eFreeSkateOptionState_location:
            if (IsLocationUnlocked(mSelectedLocationIndex))
                mState = eFreeSkateOptionState_settings;
            break;
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, mState);
}
/// Goes back from the settings page or the location page and shows the page.
// 0x838B6098
void BackEndState_FreeSkateOption::GotoPreviousState()
{
    switch (mState)
    {
        case eFreeSkateOptionState_settings:
            mState = eFreeSkateOptionState_location;
            break;
        case eFreeSkateOptionState_character:   // UNPROVEN enumerator: an empty case group the binary keeps
            break;
        case eFreeSkateOptionState_location:
            mState = eFreeSkateOptionState_character;
            break;
    }

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, mState);
}



// 0x838B6120
void BackEndState_FreeSkateOption::MoreTraffic()
{
    mTrafficSetting += 0.05f;
    if (mTrafficSetting > 1.0f)
        mTrafficSetting = 1.0f;
}

// 0x838B6178
void BackEndState_FreeSkateOption::LessTraffic()
{
    mTrafficSetting -= 0.05f;
    if (mTrafficSetting < 0.0f)
        mTrafficSetting = 0.0f;
}

// 0x838B61D0
float BackEndState_FreeSkateOption::GetTrafficSetting()
{
    return mTrafficSetting;
}

// 0x838B61E0
void BackEndState_FreeSkateOption::MorePedestrian()
{
    mPedestrianSetting += 0.05f;
    if (mPedestrianSetting > 1.0f)
        mPedestrianSetting = 1.0f;
}

// 0x838B6238
void BackEndState_FreeSkateOption::LessPedestrian()
{
    mPedestrianSetting -= 0.05f;
    if (mPedestrianSetting < 0.0f)
        mPedestrianSetting = 0.0f;
}

// 0x838B6290
float BackEndState_FreeSkateOption::GetPedestrianSetting()
{
    return mPedestrianSetting;
}


// 0x838B62A0
void BackEndState_FreeSkateOption::ToggleSecuritySetting()
{
    if (!mSecurityLocked)
        mSecuritySetting = !mSecuritySetting;
}

// 0x838B62D8
bool BackEndState_FreeSkateOption::GetSecuritySetting()
{
    return mSecuritySetting;
}
/// Name of the selected character: its string id, or for the created skater the profile name ('#' prefix).
// 0x838B62E8
const char *BackEndState_FreeSkateOption::GetCharacterName()
{
    if (mFreeSkateCharacters[mSelectedCharacterIndex].mRecipe == Schema::eMarqueeRecipe_None)
    {
        rw::core::stdc::Snprintf(tempBuffer, sizeof(tempBuffer), "#%s", GetCACSkaterName());
        return tempBuffer;
    }
    return mFreeSkateCharacters[mSelectedCharacterIndex].mName;
}

// 0x838B6378
const char *BackEndState_FreeSkateOption::GetCharacterName(int index)
{
    XCORE_ASSERT(index >= 0 && index < eCharacter_Total);

    return mCharacterTable[index].mName;
}

// 0x838B63E8
void BackEndState_FreeSkateOption::GetCharacterRecipeName(char *name, int index)
{
    XCORE_ASSERT(index >= 0 && index < eCharacter_Total);

    Schema::MarqueeSkaterLoader::GetSkaterName(name, kFreeSkateSkaterNameLength, mCharacterTable[index].mRecipe);
}

// 0x838B6468
bool BackEndState_FreeSkateOption::IsSecurityLocked()
{
    return mSecurityLocked;
}
/// Portrait of the selected character, or the locked image.
// 0x838B6478
const char *BackEndState_FreeSkateOption::GetCharacterImageFile()
{
    if (IsCharacterUnlocked(mSelectedCharacterIndex))
    {
        return mFreeSkateCharacters[mSelectedCharacterIndex].mFlashPortrait;
    }
    else
    {
        return lockedFileName;
    }
}

// 0x838B64E8
void BackEndState_FreeSkateOption::NextCharacter()
{
    ++mSelectedCharacterIndex;
    if (mSelectedCharacterIndex >= mNumCharacters)
    {
        mSelectedCharacterIndex = 0;
    }
}


// 0x838B6528
void BackEndState_FreeSkateOption::PreviousCharacter()
{
    --mSelectedCharacterIndex;
    if (mSelectedCharacterIndex < 0)
    {
        mSelectedCharacterIndex = mNumCharacters - 1;
    }
}


// 0x838B6568
const char *BackEndState_FreeSkateOption::GetLocationName()
{
    return mFreeSkateLocations[mSelectedLocationIndex].mHALID;
}
/// Image of the selected location, or the locked image.
// 0x838B6588
const char *BackEndState_FreeSkateOption::GetLocationImageFile()
{
    if (IsLocationUnlocked(mSelectedLocationIndex))
    {
        return mFreeSkateLocations[mSelectedLocationIndex].mFlashImage;
    }
    else
    {
        return lockedFileName;
    }
}


// 0x838B65F8
void BackEndState_FreeSkateOption::NextLocation()
{
    ++mSelectedLocationIndex;
    if (mSelectedLocationIndex >= kFreeSkateNumLocations)
    {
        mSelectedLocationIndex = 0;
    }
}


// 0x838B6630
void BackEndState_FreeSkateOption::PreviousLocation()
{
    --mSelectedLocationIndex;
    if (mSelectedLocationIndex < 0)
    {
        mSelectedLocationIndex = kFreeSkateNumLocations - 1;
    }
}

/// Hands the chosen location, character and settings to the game back end.
// 0x838B6668
void BackEndState_FreeSkateOption::UpdateGameSettings()
{
    BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
    gameBackEnd->SetLocationName(mFreeSkateLocations[mSelectedLocationIndex].mNameID);
    gameBackEnd->SetCharacter(mFreeSkateCharacters[mSelectedCharacterIndex].mRecipe);
    gameBackEnd->SetTrafficSetting(mTrafficSetting);
    gameBackEnd->SetPedestrianSetting(mPedestrianSetting);
    gameBackEnd->SetSecuritySetting(mSecuritySetting);
}

// 0x838B6720
bool BackEndState_FreeSkateOption::IsCharacterUnlocked(int index)
{
    return IsCharacterUnlocked(mFreeSkateCharacters[index].mRecipe);
}
/// Unlocked: console variable, easter egg, the created skater, or the unlockables back end has the name.
// 0x838B6768
bool BackEndState_FreeSkateOption::IsCharacterUnlocked(Schema::eMarqueeRecipe recipe)
{
    if (kbUnlockFreeSkateSetting)
        return true;

    BE::EasterEggsBackEnd *easterEggsBackEnd = (BE::EasterEggsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS);
    if (easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_CHARACTERUNLOCK, false) || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, false))
    {
        return true;
    }

    if (recipe == Schema::eMarqueeRecipe_None)
    {
        return true;
    }

    char name[kFreeSkateSkaterNameLength];
    Schema::MarqueeSkaterLoader::GetSkaterName(name, sizeof(name), recipe);

    BE::UnlockablesBackEnd *unlockBackEnd = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);
    return unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name));
}
/// Unlocked: console variable, easter egg, an "OPEN" location, or the unlockables back end has its challenge.
// 0x838B6840
bool BackEndState_FreeSkateOption::IsLocationUnlocked(int index)
{
    if (kbUnlockFreeSkateSetting)
        return true;

    BE::EasterEggsBackEnd *easterEggsBackEnd = (BE::EasterEggsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS);
    if (easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_LOCATIONSUNLOCK, false) || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, false))
    {
        return true;
    }

    const char *bogusChallengeName = mFreeSkateLocations[index].mUnlockChallengeID;

    if (strcmp(bogusChallengeName, "OPEN") == 0)
    {
        return true;
    }
    else
    {
        BE::UnlockablesBackEnd *unlockBackEnd = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);
        return unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_LOCATIONS, BE::UnlockablesBackEnd::GetStringHash(bogusChallengeName));
    }
}

// 0x838B6938
void BackEndState_FreeSkateOption::DoInitialUnlock()
{
}
/// Whether next may be pressed: the selection on the character or location page must be unlocked.
// 0x838B6940
bool BackEndState_FreeSkateOption::IsProceedEnabled()
{
    switch (mState)
    {
        case eFreeSkateOptionState_settings:
            return true;
        case eFreeSkateOptionState_character:
            return IsCharacterUnlocked(mSelectedCharacterIndex);
        case eFreeSkateOptionState_location:
            return IsLocationUnlocked(mSelectedLocationIndex);
    }
    return true;
}


/// Profile name of the created skater.
// 0x838B69D0
const char *BackEndState_FreeSkateOption::GetCACSkaterName()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return profileBackEnd->GetProfileName();
}
/// Builds mFreeSkateCharacters from mCharacterTable: the unlocked characters first (the created skater only
/// when player 1 has one), then the locked ones, and counts them in mNumCharacters.
// 0x838B6A08
void BackEndState_FreeSkateOption::InitializeSkaters()
{
    mNumCharacters = 0;
    int next = 0;

    BE::CACBackEnd *cacBackEnd = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);

    // Unlocked characters.
    for (int i = 0; i < eCharacter_Total; ++i)
    {
        if (mCharacterTable[i].mRecipe == Schema::eMarqueeRecipe_None && !cacBackEnd->IsCharacterValid(BE::PLAYER1))
            continue;

        if (IsCharacterUnlocked(mCharacterTable[i].mRecipe))
        {

            XCORE_ASSERT(next < eCharacter_Total);
            mFreeSkateCharacters[next].mName = mCharacterTable[i].mName;
            mFreeSkateCharacters[next].mRecipe = mCharacterTable[i].mRecipe;
            mFreeSkateCharacters[next].mFlashPortrait = mCharacterTable[i].mFlashPortrait;
            ++next;
        }
    }

    // Locked characters after them.
    for (int i = 0; i < eCharacter_Total; ++i)
    {
        if (!IsCharacterUnlocked(mCharacterTable[i].mRecipe))
        {
            XCORE_ASSERT(next < eCharacter_Total);
            mFreeSkateCharacters[next].mName = mCharacterTable[i].mName;
            mFreeSkateCharacters[next].mRecipe = mCharacterTable[i].mRecipe;
            mFreeSkateCharacters[next].mFlashPortrait = mCharacterTable[i].mFlashPortrait;
            ++next;
        }
    }

    mNumCharacters = next;
}

} // namespace Sk8
