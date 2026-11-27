// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CommonBackEnd: the state all back-end modules share (game info, world, location, CAC
/// file) and the loading and unloading of the player's character recipe.

#include "be_common.h"

#include "be_players.h"
#include "be/cac/be_cac.h"
#include "fe/fe.h"
#include "net/NetUtil.h"
#include "recipes/marqueeskaterloader.h"
#include "recipes/serializedrecipeloader.h"

#include <exception>

namespace Sk8 {
namespace BE {

bool CommonBackEnd::sWorldStreamingEnabled = true;
Schema::CharacterSchema::Category CommonBackEnd::sCharacterCategory;
CommonBackEnd::CommonData CommonBackEnd::sData;
bool CommonBackEnd::sGhostSystemEnabled;
bool CommonBackEnd::mLoadAfterUnload;
bool CommonBackEnd::sEnterMarqueePreviewMode;
unsigned int CommonBackEnd::sCharacterNameMod;
Schema::CharacterRecipeLoader *CommonBackEnd::mCharacterLoader;


CommonBackEnd::GameInfo CommonBackEnd::sGameInfo;


/// Recipe file the CAC (create-a-character) screens use by default.
const eastl::basic_string<char,eastl::allocator> CommonBackEnd::kDefaultCACMasterRecipe("big_cac");





/// Names of the selectable characters.
eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> CommonBackEnd::sCharacterList;





/// Base name of the alternate CAC files (swap_man00 to swap_man99), chosen by kCACDBNumber.
static eastl::basic_string<char,eastl::allocator> kAlternateCACBaseFilename("swap_man");
static cVarIntRef kCACDBNumber("FE_CAC", "kCACDBNumber", "Alternate CAC file (swap_man) number", 0, 0, 99, NULL);

// 0x8385D6B8
/// Resets the shared state: no character loaded, free skate without a profile, the tutorial
/// skater, the default (or the kCACDBNumber alternate) CAC file and the starting location.
CommonBackEnd::CommonBackEnd()
{
    mCharacterLoader = NULL;
    mLoadAfterUnload = false;
    sGameInfo.gameMode = GM_NoProfileFreeSkate;
    sGameInfo.syncLevel = SyncLog::SL_None;
    sGameInfo.worldFile[0] = 0;
    sData.mCharacterFile[0] = 0;
    sData.mCameraSet[0] = 0;
    sData.mCharacterID = Schema::eMarqueeRecipe_tutorial_skater;

    if (kCACDBNumber > 0)
    {
        char tmp[128];
        rw::core::stdc::Snprintf(tmp, sizeof(tmp), "%s%02d", kAlternateCACBaseFilename.c_str(), (int)kCACDBNumber);
        SetCACFile(tmp);
    }
    else
    {
        SetCACFile(kDefaultCACMasterRecipe.c_str());
    }

    SetInitialLocation();
    SetCharacter(sData.mCharacterID);
    SetCameraSet("Default");
}

// 0x8385D808
CommonBackEnd::~CommonBackEnd()
{
    UnloadCharacter();
}

// 0x8385D830
/// Sets the starting world and location: the demo's when kbEnableDownloadableDEMO is on, else BAM.
void CommonBackEnd::SetInitialLocation()
{
    SetWorldStreamingEnabled(true);
    if (kbEnableDownloadableDEMO)
    {
        SetWorldFile("DEMO");
        SetLocationName("StartingGuy");
    }
    else
    {
        SetWorldFile("BAM");
        SetLocationName("sp_u1_start");
    }
}

// 0x8385D8B8
/**
  \brief Selects the character to load by recipe file name (debug use; the recipe enum is the
         normal way). The extension and directories are stripped from the name.
  \param fn  Recipe file name.
*/
void CommonBackEnd::SetCharacterFile(const char *fn)
{

    XCORE_ASSERT_MSG(fn != NULL, "Character file being set to load is NULL - if you want to set a character file you must specify a file name!\n");

    if (fn != NULL)
    {
        XCORE_PRINT("FE", "DEBUG ONLY use of SetCharacterFile - should be using enum instead of name '%s'\n", fn);
        rw::core::stdc::StringnCopy(sData.mCharacterFile, fn, kMaxCharacterFileNameLength);
        sData.mCharacterFile[kMaxCharacterFileNameLength - 1] = 0;
        FixupCharacterFileName();
        sData.mCharacterID = Schema::MarqueeSkaterLoader::GetIDForName(sData.mCharacterFile);

        // Not a marquee skater: load the recipe by its file name.
        if (sData.mCharacterID == Schema::eMarqueeRecipe_None)
        {
            sData.mCharacterID = Schema::eMarqueeRecipe_by_filename;
        }
    }
}

// 0x8385D9C8
/// Selects the character to load by marquee recipe (clears the file name).
void CommonBackEnd::SetCharacter(Schema::eMarqueeRecipe characterID)
{
    sData.mCharacterFile[0] = 0;
    sData.mCharacterID = characterID;
}

// 0x8385D9F8
Schema::eMarqueeRecipe CommonBackEnd::GetCharacter() const
{
    return sData.mCharacterID;
}

// 0x8385DA10
/// True when no character loader exists or its load has finished.
bool CommonBackEnd::IsCharacterLoaded() const
{
    if (mCharacterLoader == NULL)
        return true;
    else
        return mCharacterLoader->IsLoaded();
}

// 0x8385DA60
bool CommonBackEnd::IsCharacterLoading() const
{
    return (mCharacterLoader != NULL) && mCharacterLoader->IsLoading();
}

// 0x8385DAD0
/// Unloads the current character, then loads the selected one (DoLoad, once the unload is done).
void CommonBackEnd::LoadCharacter()
{
    mLoadAfterUnload = true;
    UnloadCharacter();
}

// 0x8385DB08
/**
  \brief Creates the loader for the selected character and starts it loading: the player's CAC
         record for eMarqueeRecipe_None, the recipe file for eMarqueeRecipe_by_filename, else the
         marquee recipe. Offline, the character also becomes the local player's.
  Called by LoadCharacter once the previous character is unloaded.
*/
void CommonBackEnd::DoLoad()
{
    switch (sData.mCharacterID)
    {
    case Schema::eMarqueeRecipe_None:
    {
        // Each created-a-skater load registers its schema under a new name.
        char charactername[16];
        rw::core::stdc::Sprintf(charactername, "cacplayer%d", sCharacterNameMod);
        sCharacterNameMod++;
        CACBackEnd *cacbe = (CACBackEnd *)BackEndManager::GetInterface(BE_MODULE_CAC);
        const CACRecordData &data = cacbe->GetRecordData(PLAYER1);
        mCharacterLoader = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) Schema::SerializedRecipeLoader(charactername, data, true);
        break;
    }

    case Schema::eMarqueeRecipe_by_filename:
        // SetCharacterFile chose the recipe by name; GetIDForName did not know it, so the
        // loader opens the file itself.


        XCORE_ASSERT_MSG(rw::core::stdc::StringLength(sData.mCharacterFile) != 0, "Request to load a character by filename, with no filename specified!");
        mCharacterLoader = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) Schema::MarqueeSkaterLoader(sData.mCharacterFile);
        break;

    case Schema::eMarqueeRecipe_MAX:

        XCORE_ASSERT_MSG(false, "Request to load marquee character with out-of-range marquee recipe ID.\n");
        break;

    default:
        mCharacterLoader = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) Schema::MarqueeSkaterLoader(sData.mCharacterID);
        break;
    }

    // Offline: the local player (else the first player without a peer) gets the character.
    if (!sGameInfo.isNetworkGame)
    {
        PlayersBackEnd *playerBackEnd = (PlayersBackEnd *)BackEndManager::GetInterface(BE_MODULE_PLAYERS);
        int localPeerSkaterId = playerBackEnd->GetActivePlayerIndexByPeerID(Sk8::Net::GetLocalPeerID());

        int playerSkaterId = (localPeerSkaterId >= 0) ? localPeerSkaterId : playerBackEnd->GetActivePlayerIndexByPeerID(-1);
        XCORE_ASSERT(playerSkaterId >= 0);
        playerBackEnd->SetPlayerCharacter(playerSkaterId, sData.mCharacterID);
    }

    mCharacterLoader->LoadAndRegister(-1);
    mLoadAfterUnload = false;
}

// 0x8385DE10
/**
  \brief Applies the loaded character's attributes to a player (and to the ghost skater when the
         ghost system is on).
  \param PlayerID  Player slot.
*/
void CommonBackEnd::ApplyAttributes(int PlayerID)
{
    if (mCharacterLoader != NULL)
    {
        mCharacterLoader->ApplyAttributes(PlayerID);
        if (sGhostSystemEnabled)
        {
            mCharacterLoader->ApplyAttributes(PLAYER_GHOST);
        }
    }
}

// 0x8385DE88
/// Starts unloading the character (CharacterUnloadNotification follows); with no loader, goes
/// straight to a pending load.
void CommonBackEnd::UnloadCharacter()
{
    if (mCharacterLoader != NULL)
    {
        mCharacterLoader->Unload(CharacterUnloadNotification);
    }
    else if (mLoadAfterUnload)
    {
        DoLoad();
    }
}

// 0x8385DEF0
/// Unload callback: deletes the loader and starts a pending load.
void CommonBackEnd::CharacterUnloadNotification()
{
    delete mCharacterLoader;
    mCharacterLoader = NULL;
    if (mLoadAfterUnload)
    {
        DoLoad();
    }
}

// 0x8385DF88
/// Strips the extension and the directories from sData.mCharacterFile.
void CommonBackEnd::FixupCharacterFileName()
{
    char fileName[256];
    sprintf(fileName, "%s", GetCharacterFile());

    // Cut at the first '.', keeping what follows the last '\' before it.
    int k = 0;
    char *new_filename = fileName;
    while ((fileName[k] != 0) && (fileName[k] != '.'))
    {
        k++;
        if (fileName[k] == '\\')
        {
            new_filename = &fileName[k] + 1;
        }
    }

    fileName[k] = 0;
    strcpy(sData.mCharacterFile, new_filename);
}

} // namespace BE
} // namespace Sk8
