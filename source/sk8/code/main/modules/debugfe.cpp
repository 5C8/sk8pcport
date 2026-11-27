// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DebugFE: the debug front end app module: its main menu (world, location, character, camera and challenge
/// pickers, party play, game recording, the console variables) and its online submenu (play now, quick match and
/// the online tests); the choices are kept in data\debugfe.ini.

#include "debugfe.h"

#include "gamemodule.h"
#include "netchallenge.h"
#include "ai/skater/aiskatermanager.h"
#include "assets/gameassetmanager.h"
#include "audio/audioassetmanager.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_profile.h"
#include "challenge/debugmenu/challengedebugmenu.h"
#include "challenge/locationmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "debug/manager.h"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "generated/attribsys/classes/challenges.h"
#include "input/inputman.h"
#include "juice/skatejuiceextension.h"
#include "main/bigfileman.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/netoutputevent.h"
#include "netversion.h"
#include "net/nettest.h"
#include "net/NetUtil.h"
#include "render/font/font.h"
#include "render/framestats.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/recordedgameproxy.h"
#include "util/menu/enumtagparser.h"
#include "util/menu/menuitem/alphabetenum.h"

#include <string.h>

// The key of the challenges' DebugName attribute: the challenge pickers show it.
#define kChallengeDebugNameKey 0xFAA81EC4261FC04Cull

// The online environment picker: the normal servers or the development ones.
static const tCFMEnumTag kEnviromentTags[2] = { { "Normal", 0 }, { "Dev (for testing only!)", 1 } };
// The party play players' controllers.
static const tCFMEnumTag kControllerTags[5] = { { "Disabled", -1 }, { "Controller 1", 0 }, { "Controller 2", 1 }, { "Controller 3", 2 }, { "Controller 4", 3 } };
// The challenge type filter of the challenge picker (gChallengeFilter; the Challenge::eChallengeTypes values).
static const tCFMEnumTag kChallengeFilterTags[32] = {
    { "Any", -1 },
    { "Tutorial", 0 },
    { "PointContest", 1 },
    { "Demo", 2 },
    { "Risk", 3 },
    { "SKATE", 4 },
    { "SKATE_Multi", 5 },
    { "Photo", 6 },
    { "Film", 7 },
    { "BestTrick", 8 },
    { "OwnTheSpot", 9 },
    { "Slalom", 10 },
    { "Slide", 11 },
    { "Lap", 12 },
    { "Gate", 13 },
    { "Favour", 14 },
    { "Jam", 15 },
    { "Crash", 16 },
    { "Security", 17 },
    { "Point2PointRace", 18 },
    { "DeathRace", 19 },
    { "SpotRace", 20 },
    { "LastManStanding", 21 },
    { "OnlineFreeSkate", 22 },
    { "Follow", 23 },
    { "TrainStation", 24 },
    { "SkateShop", 25 },
    { "MegaRamp", 26 },
    { "StreetSkating", 27 },
    { "Pro", 28 },
    { "Teleporter", 29 },
    { "Goto", 30 }
};

namespace Sk8 {

const char *STRING_TRUE = "true";
const char *STRING_FALSE = "false";
const char *kPartyPlayCaptions[4] = { "Player 1", "Player 2", "Player 3", "Player 4" };
const char *kAny = "Any";
const char *kNone = "None";
const char *kCameraFolder = "data\\script\\camera";
const char *kCameraExt = "*.xml";
const char *kCACFolder = "data\\content\\recipe\\createacharacter";
const char *kCharacterFolder = "data\\content\\recipe\\marquee";
const char *kCharacterExt = "*.xml";
const char *kWorldStreamedFolder = "data\\content\\world\\stream";
const char *kWorldUnStreamedFolder = "data\\content\\world";
const char *kWorldStreamedExt = "*." ASSMANEX_STREAM_SPACE_EXT;
const char *kWorldUnStreamedExt = "*" ASSMANEX_ARENA_EXT;
const char *kRecordedGameFile = "data\\recordedgame.cmd";
const char *kTestGhostGameFile = "data\\test\\ghosttest.cmd";
const char *kDefaultOnlineWorld = "BAM";
const char *kDefaultOnlineCharacter = "jason_dill.xml";
const char *kBuildType = "Debug-Opt";

// The challenge type the challenge picker lists (-1: all).
int gChallengeFilter = -1;

} // namespace Sk8

// Set when the debug front end's menu was left for the game (the loading screen shows the time since).
bool gbGoingToGame;

namespace Sk8 {

// Debug console variables: go straight to the online submenu, record the game's commands.
#line 70
static cVarBoolRef kDebugFEGotoOnline("Debug", "kDebugFEGotoOnline", "Goto Online", false, NULL);
static cVarBoolRef kDebugFEAutoRecord("Debug", "kDebugFEAutoRecord", "Auto Record Commands", false, NULL);

/**
  \brief Whether a directory entry is a texture directory (name containing "_Textures" or "_Textures_def").
  \param entry  The entry.
  \return       True for a texture directory.
*/
// 0x82BEB658
#line 75
inline bool IsTextureEntry(rw::core::filesys::DirectoryEntry &entry)
{
    const char *name = entry.GetName();
    return strstr(name, "_Textures") != NULL || strstr(name, "_Textures_def") != NULL;
}

/**
  \brief File filter of the character pickers: every entry but the texture directories.
  \param data             The picker's data.
  \param directory_entry  The entry.
  \return                 True when the entry is listed.
*/
// 0x82BEB6D8
#line 83
bool ValidCharacterFile(const MenuUtil::tCreateFileEnumMenuData &data, rw::core::filesys::DirectoryEntry &directory_entry)
{
    return !IsTextureEntry(directory_entry);
}

/**
  \brief File filter of the world pickers: every entry but the texture directories.
  \param data             The picker's data.
  \param directory_entry  The entry.
  \return                 True when the entry is listed.
*/
// 0x82BEB768
#line 94
bool ValidWorldFile(const MenuUtil::tCreateFileEnumMenuData &data, rw::core::filesys::DirectoryEntry &directory_entry)
{
    return !IsTextureEntry(directory_entry);
}

/**
  \brief Copies a file name without its extension (from the first '.').
  \param fileName   The file name.
  \param finalName  Receives the name.
*/
// 0x82BEB7F8
#line 105
void GetFileNameWithoutExtension(const char *fileName, char *finalName)
{
    XCORE_ASSERT(finalName != NULL && finalName != NULL);  // (binary: finalName is tested twice, fileName not)
    const char *extension = strstr(fileName, ".");
    const unsigned int length = extension != NULL ? extension - fileName : strlen(fileName);
    strncpy(finalName, fileName, length);
    finalName[length] = 0;
}

// The online challenge type the online submenu starts with (Net::ChallengeType).
#line 140
static cVarIntRef kDefaultOnlineChallenge("Debug", "kDefaultOnlineChallenge", "Default DebugFE Online Challenge", 9, 0, 9, NULL);

/**
  \brief Filter of the challenge picker: drops the full global challenges and the debug-only ones, and keeps only
         the challenges of type gChallengeFilter (when it is set).
  \param vector  The challenge collection keys, filtered in place.
*/
// 0x82C07FC0
#line 170
void ChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector)
{
    eastl::vector<unsigned __int64,eastl::allocator>::iterator it = vector.begin();
    while (it != vector.end())
    {
        Attrib::Gen::challenges challenge(*it, 0);

        if (challenge.Global() == Challenge::eGlobalType_Full || challenge.DebugOnly())
        {
            it = vector.erase(it);
        }
        else if (gChallengeFilter < 0 || challenge.ChallengeType() == gChallengeFilter)
        {
            ++it;
        }
        else
        {
            it = vector.erase(it);
        }
    }
}

/**
  \brief Builds the online submenu: the status line, the play now and quick match commands, the environment,
         challenge type, privacy, ranking and challenge pickers, the online character and world pickers (starting on
         kDefaultOnlineCharacter and kDefaultOnlineWorld) and the online tests. Only the challenge types that have
         online challenges are offered.
*/
// 0x82C12E88
#line 193
DebugOnlineMenu::DebugOnlineMenu()
: cMenu(),
  mEnvironment(0),
  mTitleItem("Online"),
  mStatusItem(CMD_Status, "Status:", 0),
  mSpaceItem(10),
  mPlayNowItem(CMD_PlayNow, "Play Now!", 0),
  mQuickMatchItem(CMD_QuickMatch, "Quick Match!", 0),
  mPlayNowEnvironmentItem(CMD_PlayNowEnv, &mEnvironment, "Select Environment", 2, kEnviromentTags),
  mChallengeType(0),
  mChallengeTypeItem(CMD_Challenge, &mChallengeType, "Select Challenge Type", 0, NULL),
  mChallengeTypeCount(0),
  mIsPrivate(0),
  mIsPrivateItem(CMD_IsPrivate, &mIsPrivate, "Is Private? ", 0, NULL),
  mIsRanked(1),
  mIsRankedItem(CMD_IsRanked, &mIsRanked, "Is Ranked? ", 1, NULL),
  mChallengeKey(0),
  mChallengeKeyItem(CMD_ChallengeKey, &mChallengeKey, "Select Challenge", 0, NULL),
  mTest(0),
  mTestItem(CMD_Test, &mTest, "Execute Online Test", 0, NULL),
  mTestTitleItem("Tests"),
  mRefresh(false)
{
    mStatus[0] = 0;

    // The online character and world pickers.
    rw::core::stdc::MemClear(&mCharacterFileEnumMenuData, sizeof(mCharacterFileEnumMenuData));
    rw::core::stdc::MemClear(&mWorldFileEnumMenuData, sizeof(mWorldFileEnumMenuData));

    mCharacterFileEnumMenuData.directory_path = kCharacterFolder;
    mCharacterFileEnumMenuData.wild_card = kCharacterExt;
    mCharacterFileEnumMenuData.menu_id = CMD_Character;
    mCharacterFileEnumMenuData.validCallback = ValidCharacterFile;

    mWorldFileEnumMenuData.directory_path = kWorldStreamedFolder;
    mWorldFileEnumMenuData.wild_card = kWorldStreamedExt;
    mWorldFileEnumMenuData.menu_id = CMD_World;
    mWorldFileEnumMenuData.validCallback = ValidWorldFile;

    MenuUtil::CreateFileEnumMenuItem("Select Online Character", mCharacterFileEnumMenuData, 0);
    for (int i = 0; i < mCharacterFileEnumMenuData.num_files; ++i)
    {
        if (xcore::stricmp(mCharacterFileEnumMenuData.enum_tags[i].Text, kDefaultOnlineCharacter) == 0)
        {
            mCharacterFileEnumMenuData.enum_value = i;
            break;
        }
    }

    // The world names lose their 4-character extension (".xss").
    MenuUtil::CreateFileEnumMenuItem("Select Online World", mWorldFileEnumMenuData, 4);
    for (int i = 0; i < mWorldFileEnumMenuData.num_files; ++i)
    {
        if (xcore::stricmp(mWorldFileEnumMenuData.enum_tags[i].Text, kDefaultOnlineWorld) == 0)
        {
            mWorldFileEnumMenuData.enum_value = i;
            break;
        }
    }

    // Offer the challenge types that have online challenges.
    for (Net::ChallengeType type = Net::Challenge_SKATE; type < Net::Challenge_Count; type = static_cast<Net::ChallengeType>(type + 1))
    {
        const Challenge::eChallengeTypes sk8Type = Net::GetSk8ChallengeType(type);
        eastl::vector<unsigned __int64,eastl::allocator> valid;
        Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(sk8Type, valid);

        if (!valid.empty())
        {
            mChallengeTypeTags[mChallengeTypeCount].Text = Net::GetChallengeName(type);
            mChallengeTypeTags[mChallengeTypeCount++].Value = type;
            if (type == kDefaultOnlineChallenge)
                mChallengeType = type;
        }
    }

    mChallengeTypeItem.setEnumTags(mChallengeTypeCount, mChallengeTypeTags);

    mIsPrivateTags[0].Value = 0;
    mIsPrivateTags[0].Text = STRING_FALSE;
    mIsPrivateTags[1].Value = 1;
    mIsPrivateTags[1].Text = STRING_TRUE;
    mIsPrivateItem.setEnumTags(2, mIsPrivateTags);

    mIsRankedTags[0].Value = 0;
    mIsRankedTags[0].Text = STRING_FALSE;
    mIsRankedTags[1].Value = 1;
    mIsRankedTags[1].Text = STRING_TRUE;
    mIsRankedItem.setEnumTags(2, mIsRankedTags);

    InitTests();
    ResetItems();
}

/** \brief Frees the online character and world pickers' tags (the members free the rest). */
// 0x82BFE178
#line 297
DebugOnlineMenu::~DebugOnlineMenu()
{
    MenuUtil::DestroyFileEnumMenuItem(mCharacterFileEnumMenuData);
    MenuUtil::DestroyFileEnumMenuItem(mWorldFileEnumMenuData);
}

/** \brief Makes the online tests (Net::RegisterTests) and the test picker's tags (one per test, by name). */
// 0x82C0DC70
#line 305
void DebugOnlineMenu::InitTests()
{
    mTests.clear();
    Net::RegisterTests(mTests);

    mTest = 0;
    mTestTags.resize(mTests.size());
    for (unsigned int i = 0; i < mTests.size(); ++i)
    {
        mTestTags[i].Value = i;
        mTestTags[i].Text = mTests[i]->GetName();
    }

    mTestItem.setEnumTags(mTestTags.size(), &mTestTags[0]);
}

/** \brief Fills the submenu: the title and status lines, and, once connected to the online service, the pickers,
    the play commands and the online tests. */
// 0x82BF3928
#line 324
void DebugOnlineMenu::ResetItems()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mStatusItem, -1);
    addItem(&mSpaceItem, -1);

    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
    {
        addItem(&mChallengeTypeItem, -1);
        addItem(&mChallengeKeyItem, -1);
        addItem(mWorldFileEnumMenuData.enum_menu_item, -1);
        addItem(&mPlayNowEnvironmentItem, -1);
        addItem(mCharacterFileEnumMenuData.enum_menu_item, -1);
        addItem(&mIsPrivateItem, -1);
        addItem(&mIsRankedItem, -1);
        addItem(&mPlayNowItem, -1);
        addItem(&mQuickMatchItem, -1);
        addItem(&mSpaceItem, -1);
        addItem(&mTestTitleItem, -1);

        if (!mTests.empty())
            addItem(&mTestItem, -1);

        // Fill the challenge picker for the current type.
        onChange(&mChallengeTypeItem);
    }
}

/** \brief Draws the menu and, centred above it, the online protocol version, the game version and the build
    type. */
// 0x82BF3AD8
#line 359
void DebugOnlineMenu::render()
{
    cMenu::render();

    Render::cFont &font = MenuSys->getFont();
    font.SetColor(xcore::tRGBA::kWhite);
    font.CenterTextf(640.0f, 50.0f, 1.0f, 1.0f, "Online Protocol Version: %d", Net::GetVersion());
    font.CenterTextf(640.0f, 70.0f, 1.0f, 1.0f, "Game Version: %s", GetGameVersionString());
    font.CenterTextf(640.0f, 90.0f, 1.0f, 1.0f, "Build Type: %s", kBuildType);
}

/**
  \brief Play now and quick match enter the online game with the picked character, world, challenge type,
         challenge, environment, privacy and ranking; the test command runs the picked online test (when it is not
         running already).
  \param item  The command's menu item.
  \param arg   The command's argument.
  \return      MIR_Null.
*/
// 0x82C0DE80
#line 382
tMIR DebugOnlineMenu::onCommand(cMenuItem *item, int arg)
{
    if (item->getID() == CMD_PlayNow || item->getID() == CMD_QuickMatch)
    {
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

        char characterFile[256];
        _snprintf(characterFile, sizeof(characterFile), "%s\\%s", kCharacterFolder, mCharacterFileEnumMenuData.enum_tags[mCharacterFileEnumMenuData.enum_value].Text);
        gameBackEnd->SetCharacterFile(characterFile);

        Flow::Manager &flowMan = SK8App->GetFlowMan();

        // The front end's core components are needed in the game; the first controller plays.
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().LoadCoreComponents();
        XenonSystemHudMonitor::SetUserIndex(0);

        Flow::StateMessage_EnterOnlineGame *enterOnlineGame = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_EnterOnlineGame();




#line 410
        XCORE_ASSERT(mChallengeKey < (int)mChallengeKeys.size());
        enterOnlineGame->mChallengeKey = mChallengeKeys[mChallengeKey];
        enterOnlineGame->mChallengeType = static_cast<Net::ChallengeType>(mChallengeType);
        enterOnlineGame->mDevVersion = mEnvironment == 1;
        enterOnlineGame->mWorldFile = mWorldFileEnumMenuData.enum_tags[mWorldFileEnumMenuData.enum_value].Text;
        enterOnlineGame->mIsQuickMatch = item->getID() == CMD_QuickMatch;
        enterOnlineGame->mIsPrivate = mIsPrivate == 1;
        enterOnlineGame->mIsRanked = mIsRanked == 1;
        flowMan.SendMessage(enterOnlineGame);
    }
    else if (item->getID() == CMD_Test)
    {
        Net::Ptr<Net::IOnlineTest> test = mTests[mTest];
        if (!test->IsActive())
        {
            // The test reports to this menu (OnEvent).








#line 435
            XCORE_SPAM("Starting online test: %s\n", test->GetName());
            test->Execute(this);
        }
    }

    return MIR_Null;
}

} // namespace Sk8

/**
  \brief Makes the predicate.
  \param location  The location name looked for.
*/
// 0x82BEB8B8
#line 447
FindLocation::FindLocation(const char *location)
: mLocation(location)
{
}

/**
  \brief Whether a location name is the one looked for.
  \param loc  The location name.
  \return     True when equal.
*/
// 0x82BF8D68
#line 451
bool FindLocation::operator()(const eastl::basic_string<char,eastl::allocator> *loc) const
{
    return *loc == mLocation;
}

namespace Sk8 {

/**
  \brief A new challenge type or world rebuilds the challenge picker: the online challenges of the type that take
         place at one of the world's locations, by name, then "Any" (or "None" when there is none), which stands
         for the extra key 0xFFFFFFFFFFFFFFFF. The first challenge (else "Any") is picked.
  \param item  The changed menu item.
*/
// 0x82C0E2E0
#line 462
void DebugOnlineMenu::onChange(cMenuItem *item)
{
    if (item->getID() == CMD_Challenge || item->getID() == CMD_World)
    {
        // The online challenges of the type.
        const Challenge::eChallengeTypes sk8Type = Net::GetSk8ChallengeType(static_cast<Net::ChallengeType>(mChallengeType));





#line 471
        XCORE_ASSERT(sk8Type != Challenge::eChallengeTypes_Unknown);
        mChallengeKeys.clear();
        Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(sk8Type, mChallengeKeys);

#line 475
        XCORE_ASSERT(mChallengeKeys.size() < xLENGTHOF(mChallengeKeyTags)-1);

        // The world's locations.
        eastl::basic_string<char,eastl::allocator> locationFile;
        cLocationManager::GenerateLocationFileName(locationFile, mWorldFileEnumMenuData.enum_tags[mWorldFileEnumMenuData.enum_value].Text);
        eastl::vector<eastl::basic_string<char,eastl::allocator> *,eastl::allocator> locations;
        MenuUtil::cEnumTagParser<eastl::basic_string<char,eastl::allocator> > parser(locationFile.c_str(), "LocationTable", "Location", locations);

        // One tag per challenge at one of the locations.
        int numTags = 0;
        tCFMEnumTag *tag = mChallengeKeyTags;
        mChallengeKey = -1;
        for (unsigned int i = 0; i < mChallengeKeys.size(); ++i)
        {
            Attrib::Gen::challenges challenge(mChallengeKeys[i], 0);
            if (eastl::find_if(locations.begin(), locations.end(), FindLocation(challenge.Location().LocationName)) != locations.end())
            {
                tag->Value = i;
                tag->Text = EA::Localizer::LocalizerManager::GetPackedString(const_cast<char *>(challenge.LocationID()), true);
                ++numTags;
                ++tag;

                if (mChallengeKey == -1)
                    mChallengeKey = i;
            }
        }

        eastl::for_each(locations.begin(), locations.end(), xcore::DeleteItem());

        // The last tag is "Any" (key 0xFFFFFFFFFFFFFFFF: any challenge of the type).
        mChallengeKeys.push_back((unsigned __int64)-1);
        mChallengeKeyTags[numTags].Text = numTags != 0 ? kAny : kNone;
        mChallengeKeyTags[numTags].Value = mChallengeKeys.size() - 1;
        if (mChallengeKey == -1)
            mChallengeKey = mChallengeKeys.size() - 1;

        mChallengeKeyItem.setEnumTags(numTags + 1, mChallengeKeyTags);
    }
}

/**
  \brief Opening the submenu: it listens to the network for the status and signs in to the online service.
  \param parent  The menu system.
*/
// 0x82C0E6F0
#line 527
void DebugOnlineMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);
    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().RegisterListener(this);
    ResetItems();

    // Sign in to the online service.
    Flow::Manager &flowMan = SK8App->GetFlowMan();
    flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_EnterOnline());
}

/** \brief Leaving the submenu: it stops listening to the network. */
// 0x82BF8D80
#line 543
void DebugOnlineMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().UnregisterListener(this);
}

/**
  \brief A connection rebuilds the submenu with the play now command focused, a disconnection rebuilds it; every
         running online test gets the event.
  \param event  The network event.
*/
// 0x82BF3CB0
#line 552
void DebugOnlineMenu::OnEvent(const Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Net::OE_Connected:
            ResetItems();
            setFocus(&mPlayNowItem);
            break;

        case Net::OE_Disconnected:
            ResetItems();
            break;
    }

    for (eastl::vector<Net::Ptr<Net::IOnlineTest>,eastl::allocator>::iterator it = mTests.begin(), end = mTests.end(); it != end; ++it)
    {
        if ((*it)->IsActive())
        {
            (*it)->OnEvent(event);
        }
    }
}

/**
  \brief Builds the main menu: the world, location (of the world, starting on the game's location), character,
         camera set (starting on "default"), challenge filter and challenge pickers, the NPC skater count, ghost,
         marquee viewer and party play items, the online submenu, the start commands and the console variables;
         then the settings of data\debugfe.ini are picked and the party play players set up (player 1 on
         controller 1).
*/
// 0x82C133B0
#line 586
cDebugFEMenu::cDebugFEMenu()
: cMenu(),
  mTitleItem("Debug Frontend Menu"),
  mSpaceItem(20),
  mGameItem(kMC_Game, "Start Game", 0),
  mCharacterPreviewItem(kMC_MarqueePreview, &mCharacterPreviewKey, "Marquee Character Viewer", 0, NULL),
  mOnlineMenu(),
  mOnlineItem(&mOnlineMenu, "Online"),
  mGhostItem(kMC_Ghost, &mGhostEnabled, "Ghost System", "Enabled", "Disabled"),
  mAiSkaterCountItem(kMC_AiSkaterCountSelect, &mAiSkaterCount, 0, 5, "Spawn NPC Skaters"),
  mAiSkaterCount(0),
  mLocationEnumMenuData(),
  mMissionEnumMenuData(),
  mMissionFilterItem(kMC_MissionFilter, &gChallengeFilter, "Filter Challenges", 32, kChallengeFilterTags),
  mConsoleVarMenu(),
  mConsoleVarItem(&mConsoleVarMenu, "Config Variables"),
  mMainMenuItem(kMC_MainMenu, "Main FE", 0),
  mRecordGameItem(kMC_RecordGame, "Record Game", 0),
  mPlayRecordedGameItem(kMC_PlayRecordedGame, "Play Recorded Game", 0),
  mTestGhostItem(kMC_TestGhost, "Test The Ghost System", 0),
  mIniFile(),
  mStartAsStandard(false),
  mPartyPlay(false),
  mPartyPlayItem(kMC_PartyPlayEnable, &mPartyPlay, "Party Play!", "On", "Off")
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);

    mGhostEnabled = gameBackEnd->GetGhostSystemEnabled();
    mWorldStreamingEnabled = gameBackEnd->GetWorldStreamingEnabled();

    // The world, character and camera set pickers.
    rw::core::stdc::MemClear(&mWorldFileEnumMenuData, sizeof(mWorldFileEnumMenuData));
    rw::core::stdc::MemClear(&mCharacterFileEnumMenuData, sizeof(mCharacterFileEnumMenuData));
    rw::core::stdc::MemClear(&mCameraFileEnumMenuData, sizeof(mCameraFileEnumMenuData));

    mWorldFileEnumMenuData.directory_path = kWorldStreamedFolder;
    mWorldFileEnumMenuData.wild_card = kWorldStreamedExt;
    mCharacterFileEnumMenuData.directory_path = kCharacterFolder;
    mCharacterFileEnumMenuData.wild_card = kCharacterExt;
    mCameraFileEnumMenuData.directory_path = kCameraFolder;
    mCameraFileEnumMenuData.wild_card = kCameraExt;
    mWorldFileEnumMenuData.menu_id = kMC_WorldSelect;
    mCharacterFileEnumMenuData.menu_id = kMC_CharacterSelect;
    mCameraFileEnumMenuData.menu_id = kMC_CameraSelect;
    mWorldFileEnumMenuData.validCallback = ValidWorldFile;
    mCharacterFileEnumMenuData.validCallback = ValidCharacterFile;

    if (MenuUtil::CreateFileEnumMenuItem("Select World", mWorldFileEnumMenuData, 0))
        addItem(mWorldFileEnumMenuData.enum_menu_item, -1);

    // The locations of the picked world, starting on the game's location.
    cLocationManager::GenerateLocationFileName(mLocationEnumMenuData.FileName, mWorldFileEnumMenuData.enum_tags[mWorldFileEnumMenuData.enum_value].Text);
    mLocationEnumMenuData.MenuID = kMC_LocationSelect;
    if (MenuUtil::CreateLocationEnumMenuItem("Select Location", mLocationEnumMenuData))
    {
        addItem(mLocationEnumMenuData.EnumMenuItem, -1);
        for (int i = 0; i < mLocationEnumMenuData.NumEnums; ++i)
        {
            if (xcore::stricmp(mLocationEnumMenuData.EnumTags[i].Text, gameBackEnd->GetGameInfo().locationName) == 0)
            {
                mLocationEnumMenuData.EnumValue = i;
                break;
            }
        }
    }

    if (MenuUtil::CreateFileEnumMenuItem("Select Character", mCharacterFileEnumMenuData, 0))
        addItem(mCharacterFileEnumMenuData.enum_menu_item, -1);

    // The camera set names lose their 16-character tail; "default" is picked.
    if (MenuUtil::CreateFileEnumMenuItem("Select Camera Set", mCameraFileEnumMenuData, 16))
    {
        addItem(mCameraFileEnumMenuData.enum_menu_item, -1);
        for (int i = 0; i < mCameraFileEnumMenuData.num_files; ++i)
        {
            if (xcore::stricmp(mCameraFileEnumMenuData.enum_tags[i].Text, "default") == 0)
            {
                mCameraFileEnumMenuData.enum_value = i;
                break;
            }
        }
    }

    // The marquee viewer's character categories (Schema::CharacterSchema::Category).
    mCharacterPreviewKey = 0;
    mCharacterPreviewTags[0].Value = 0;
    mCharacterPreviewTags[1].Value = 1;
    mCharacterPreviewTags[0].Text = "marquee";
    mCharacterPreviewTags[1].Text = "livingworld";
    mCharacterPreviewTags[2].Text = "test";
    mCharacterPreviewTags[2].Value = 5;
    mCharacterPreviewItem.setEnumTags(3, mCharacterPreviewTags);

    // The challenge picker: the leaf challenges ChallengeFilter keeps, sorted by debug name.
    addItem(&mMissionFilterItem, -1);
    mMissionEnumMenuData.MenuID = kMC_MissionSelect;
    mMissionEnumMenuData.ClassKey = Attrib::Gen::challenges::ClassKey();
    mMissionEnumMenuData.SortCallback = Challenge::ChallengeDebugNameSorter;
    mMissionEnumMenuData.NameKey = kChallengeDebugNameKey;
    mMissionEnumMenuData.FilterCallback = ChallengeFilter;
    mMissionEnumMenuData.NameString = "Challenge";
    mMissionEnumMenuData.LeafCollectionsOnly = true;
    if (MenuUtil::CreateCollectionEnumMenuItem("Select Challenge", mMissionEnumMenuData))
        addItem(mMissionEnumMenuData.EnumMenuItem, -1);

    // Hand the default choices to the back end.
    saveSettings();

    addItem(&mAiSkaterCountItem, -1);
    addItem(&mGhostItem, -1);
    addItem(&mCharacterPreviewItem, -1);
    addItem(&mPartyPlayItem, -1);
    addItem(&mOnlineItem, -1);
    addItem(&mGameItem, -1);
    if (ValidateRecordedGameFile(kTestGhostGameFile, false))
        addItem(&mTestGhostItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mConsoleVarItem, -1);
    addItem(&mMainMenuItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mRecordGameItem, -1);
    if (ValidateRecordedGameFile(kRecordedGameFile, false))
        addItem(&mPlayRecordedGameItem, -1);

    LoadSettingsFromIniFile();

    // The party play players (added to the menu while party play is on, onChange): player 1 on controller 1.
    for (int i = 0; i < 4; ++i)
    {
        PartyPlayInfo &info = mPartyPlayInfo[i];
        info.index = i;
        info.item.setID(kMC_PartyPlay1 + i);
        info.value = i == 0 ? 0 : -1;
        info.item.setEnum(&info.value);
        info.item.setCaption(kPartyPlayCaptions[i]);
        info.item.setEnumTags(5, kControllerTags);
    }
}

/** \brief Frees the pickers' tags and writes the ini file back (the members free the rest). */
// 0x82C030E0
#line 805
cDebugFEMenu::~cDebugFEMenu()
{
    MenuUtil::DestroyFileEnumMenuItem(mWorldFileEnumMenuData);
    MenuUtil::DestroyFileEnumMenuItem(mCharacterFileEnumMenuData);
    MenuUtil::DestroyFileEnumMenuItem(mCameraFileEnumMenuData);
    MenuUtil::DestroyCollectionEnumMenuItem(mMissionEnumMenuData);
    MenuUtil::DestroyLocationEnumMenuItem(mLocationEnumMenuData);
    mIniFile.Flush();
}

/** \brief Picks the choices data\debugfe.ini names: world (by name prefix; its locations are rebuilt), location,
    character (by name without extension), camera set, challenge (which makes the game an online challenge), NPC
    skater count, start as standard (straight into the game) and the marquee viewer mode. */
// 0x82BEB920
#line 816
void cDebugFEMenu::LoadSettingsFromIniFile()
{
    if (mIniFile.Read("data\\debugfe.ini"))
    {
        const char *world = mIniFile.GetString("DebugFe", "World");
        if (world != NULL)
        {
            for (int i = 0; i < mWorldFileEnumMenuData.num_files; ++i)
            {
                if (xcore::strnicmp(mWorldFileEnumMenuData.enum_tags[i].Text, world, strlen(world)) == 0)
                {
                    mWorldFileEnumMenuData.enum_value = i;
                    cLocationManager::GenerateLocationFileName(mLocationEnumMenuData.FileName, mWorldFileEnumMenuData.enum_tags[i].Text);
                    MenuUtil::RebuildLocationEnumMenuItem(mLocationEnumMenuData);
                    break;
                }
            }
        }

        const char *location = mIniFile.GetString("DebugFe", "Location");
        if (location != NULL)
        {
            for (int i = 0; i < mLocationEnumMenuData.NumEnums; ++i)
            {
                if (xcore::stricmp(mLocationEnumMenuData.EnumTags[i].Text, location) == 0)
                {
                    mLocationEnumMenuData.EnumValue = i;
                    break;
                }
            }
        }

        const char *character = mIniFile.GetString("DebugFe", "Character");
        if (character != NULL)
        {
            for (int i = 0; i < mCharacterFileEnumMenuData.num_files; ++i)
            {
                // The ini file names the character without the extension.
                const char *extension = strstr(mCharacterFileEnumMenuData.enum_tags[i].Text, ".");
                const char *name = mCharacterFileEnumMenuData.enum_tags[i].Text;
                const int length = extension != NULL ? extension - name : strlen(name);
                if (xcore::strnicmp(name, character, length) == 0)
                {
                    mCharacterFileEnumMenuData.enum_value = i;
                    break;
                }
            }
        }

        const char *cameraSet = mIniFile.GetString("DebugFe", "CameraSet");
        if (cameraSet != NULL)
        {
            for (int i = 0; i < mCameraFileEnumMenuData.num_files; ++i)
            {
                if (xcore::stricmp(mCameraFileEnumMenuData.enum_tags[i].Text, cameraSet) == 0)
                {
                    mCameraFileEnumMenuData.enum_value = i;
                    break;
                }
            }
        }

        const char *challenge = mIniFile.GetString("DebugFe", "Challenge");
        if (challenge != NULL)
        {
            for (int i = 0; i < mMissionEnumMenuData.NumEnums; ++i)
            {
                if (xcore::stricmp(mMissionEnumMenuData.EnumTags[i].Text, challenge) == 0)
                {
                    mMissionEnumMenuData.EnumValue = i;
                    static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetGameMode(BE::CommonBackEnd::GM_OnlineChallenge);
                    break;
                }
            }
#if defined(SK8_PC)
            // PC: an unknown name lists the picker's names (challenge sweeps take them from the log).
            bool found = false;
            for (int i = 0; i < mMissionEnumMenuData.NumEnums; ++i)
                found = found || xcore::stricmp(mMissionEnumMenuData.EnumTags[i].Text, challenge) == 0;
            if (!found)
            {
                for (int i = 0; i < mMissionEnumMenuData.NumEnums; ++i)
                    XCORE_PRINT("Default", "[debugfe] challenge %d: %s\n", i, mMissionEnumMenuData.EnumTags[i].Text);
            }
#endif
        }

        int spawnNPCSkaters = 0;
        if (mIniFile.GetInt("DebugFe", "SpawnNPCSkaters", spawnNPCSkaters))
            mAiSkaterCount = spawnNPCSkaters;

        bool startAsStandard = false;
        if (mIniFile.GetBool("Startup", "StartAsStandard", startAsStandard))
            mStartAsStandard = startAsStandard;

        // A viewer mode starts the marquee viewer on its category. (Binary logic, kept: the test passes for every
        // name, as no name starts with both "marquee" and "livingworld".)
        const char *viewerMode = mIniFile.GetString("Startup", "ViewerMode");
        if (viewerMode != NULL && (xcore::strnicmp(viewerMode, "marquee", 8) != 0 || xcore::strnicmp(viewerMode, "livingworld", 12) != 0))
        {
            static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetEnterMarqueePreviewMode(true);
            for (int i = 0; i < 2; ++i)
            {
                if (xcore::strnicmp(mCharacterPreviewTags[i].Text, viewerMode, strlen(viewerMode)) == 0)
                {
                    mCharacterPreviewKey = i;
                    break;
                }
            }
        }

        mIniFile.Flush();
    }
}

/**
  \brief A new world rebuilds the location picker; a new challenge filter rebuilds the challenge picker (after the
         filter item), and a new challenge picks its location; the ghost item sets the back end's ghost system,
         and party play adds or removes the players' items (after the focused item).
  \param item  The changed menu item.
*/
// 0x82C08250
#line 941
void cDebugFEMenu::onChange(cMenuItem *item)
{
    switch (item->getID())
    {
        case kMC_WorldSelect:
            cLocationManager::GenerateLocationFileName(mLocationEnumMenuData.FileName, mWorldFileEnumMenuData.enum_tags[mWorldFileEnumMenuData.enum_value].Text);
            MenuUtil::RebuildLocationEnumMenuItem(mLocationEnumMenuData);
            break;

        case kMC_Ghost:
            static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->SetGhostSystemEnabled(mGhostEnabled);
            break;

        case kMC_PartyPlayEnable:
            if (mPartyPlay)
            {
                int position = getFocus();
                for (int i = 0; i < 4; ++i)
                    addItem(&mPartyPlayInfo[i].item, position++);
            }
            else
            {
                for (int i = 0; i < 4; ++i)
                    remItem(&mPartyPlayInfo[i].item);
            }
            break;

        case kMC_MissionFilter:
        {
            if (mMissionEnumMenuData.EnumMenuItem != NULL)
            {
                remItem(mMissionEnumMenuData.EnumMenuItem);
                MenuUtil::DestroyCollectionEnumMenuItem(mMissionEnumMenuData);
            }

            mMissionEnumMenuData.ClassKey = Attrib::Gen::challenges::ClassKey();
            mMissionEnumMenuData.NameKey = kChallengeDebugNameKey;
            mMissionEnumMenuData.FilterCallback = ChallengeFilter;
            mMissionEnumMenuData.SortCallback = Challenge::ChallengeDebugNameSorter;
            mMissionEnumMenuData.MenuID = kMC_MissionSelect;
            mMissionEnumMenuData.NameString = "Challenge";
            mMissionEnumMenuData.LeafCollectionsOnly = true;
            if (!MenuUtil::CreateCollectionEnumMenuItem("Select Challenge", mMissionEnumMenuData))
                break;

            // The picker goes right after the filter item.
            int position = -1;
            for (int i = 0; i < NumItems; ++i)
            {
                if (Items[i] == &mMissionFilterItem)
                {
                    position = i + 1;
                    break;
                }
            }
            addItem(mMissionEnumMenuData.EnumMenuItem, position);
        }
        // Fall through: the picked challenge picks its location.

        case kMC_MissionSelect:
        {
            const int challengeIndex = mMissionEnumMenuData.EnumValue;
            if (challengeIndex >= 0 && challengeIndex < (int)mMissionEnumMenuData.CollectionKeyVector.size())
            {
                Attrib::Gen::challenges challenge(mMissionEnumMenuData.CollectionKeyVector[challengeIndex], 0);
                if (challenge.IsValid())
                {
                    const char *location = challenge.Location().LocationName;
                    for (int i = 0; i < mLocationEnumMenuData.NumEnums; ++i)
                    {
                        if (xcore::stricmp(location, mLocationEnumMenuData.EnumTags[i].Text) == 0)
                        {
                            mLocationEnumMenuData.EnumValue = i;
                            break;
                        }
                    }
                }
            }
            break;
        }
    }
}

/**
  \brief With start as standard set (data\debugfe.ini) the menu is skipped at once: the settings go to the back end
         and the game starts; otherwise the menu takes the input.
  \param inputIndex  The input.
  \return            MIR_PopMenu when the game starts, else the menu's answer.
*/
// 0x82C0E8F8
#line 1087
tMIR cDebugFEMenu::input(int inputIndex)
{
    if (mStartAsStandard)
    {
        saveSettings();
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().LoadCoreComponents();
        XenonSystemHudMonitor::SetUserIndex(0);
        SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterGame());
        return MIR_PopMenu;
    }

    return cMenu::input(inputIndex);
}

/**
  \brief The menu's commands: the recording and playback commands set the back end's recorded game file (the
         ghost test plays the ghost test file with the ghost system on); the start commands (all but the ghost
         toggle and the main front end) hand the settings to the back end and enter the game (a challenge as an
         online challenge, the marquee viewer in its preview mode); the main front end command leaves for the boot
         flow.
  \param item  The command's menu item.
  \param arg   The command's argument.
  \return      MIR_PopMenu when the menu is left, else MIR_Null.
*/
// 0x82C0EAE8
#line 1110
tMIR cDebugFEMenu::onCommand(cMenuItem *item, int arg)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    if (item->getID() == kMC_MarqueePreview)
        gameBackEnd->SetEnterMarqueePreviewMode(true);

    if (item->getID() == kMC_PlayRecordedGame || item->getID() == kMC_RecordGame)
    {
        gameBackEnd->SetRecordedGameFile(kRecordedGameFile);
        gameBackEnd->SetPlayRecordedGame(item->getID() == kMC_PlayRecordedGame);
    }
    else if (item->getID() == kMC_TestGhost)
    {
        gameBackEnd->SetRecordedGameFile(kTestGhostGameFile);
        gameBackEnd->SetPlayRecordedGame(true);
        gameBackEnd->SetGhostSystemEnabled(true);
    }

    tMIR result;
    switch (item->getID())
    {
        case kMC_MissionSelect:
            gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_OnlineChallenge);
            // Fall through.
        case kMC_WorldSelect:
        case kMC_CharacterSelect:
        case kMC_AiSkaterCountSelect:
        case kMC_LocationSelect:
        case kMC_CameraSelect:
        case kMC_Game:
        case kMC_MarqueePreview:
        case kMC_WorldStreaming:
        case kMC_RecordGame:
        case kMC_PlayRecordedGame:
        case kMC_TestGhost:
        {
            // The debug front end's game is no new career profile.
            static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE))->ClearNewProfileFlag();

            char characterFile[160];
            sprintf(characterFile, "%s\\%s", kCharacterFolder, mCharacterFileEnumMenuData.enum_tags[mCharacterFileEnumMenuData.enum_value].Text);
            gameBackEnd->SetCharacterFile(characterFile);

            saveSettings();
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().LoadCoreComponents();
            XenonSystemHudMonitor::SetUserIndex(0);
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterGame());
            result = MIR_PopMenu;
            break;
        }

        case kMC_Ghost:
            mGhostEnabled = !mGhostEnabled;
            result = MIR_Null;
            break;

        case kMC_MainMenu:
            saveSettings();
            SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_EnterBootFlow(true));
            result = MIR_PopMenu;
            break;

        default:
#line 1191
            XCORE_ASSERT(0);
            result = MIR_Null;
            break;
    }

    return result;
}

/** \brief Hands the menu's choices to the back end: the world file, location, challenge, camera set and NPC skater
    count, the players (party play: one per controller picked, else one on controller 1), the marquee viewer's
    category, and the recorded game file (auto recording, or the playback of a valid recorded game with one local
    player). */
// 0x82BF8E90
#line 1197
void cDebugFEMenu::saveSettings()
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

    char worldFile[128];
    sprintf(worldFile, "content\\world\\%s", mWorldFileEnumMenuData.enum_tags[mWorldFileEnumMenuData.enum_value].Text);
    gameBackEnd->SetWorldFile(worldFile);

    if (mLocationEnumMenuData.EnumValue == MenuUtil::tCreateLocationEnumMenuData::kInvalidLocation)
        gameBackEnd->SetLocationName("");
    else
        gameBackEnd->SetLocationName(mLocationEnumMenuData.EnumTags[mLocationEnumMenuData.EnumValue].Text);

    gameBackEnd->SetChallengeKey(mMissionEnumMenuData.CollectionKeyVector[mMissionEnumMenuData.EnumValue]);
    gameBackEnd->SetCameraSet(mCameraFileEnumMenuData.enum_tags[mCameraFileEnumMenuData.enum_value].Text);

    SingletonHolder<AI::AISkaterManager, DynamicMemorySingletonTypeTraits<AI::AISkaterManager> >::Get().SetTestAICount(mAiSkaterCount);

    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    players->ResetPlayers();
    if (mPartyPlay)
    {
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_PartyPlay);
        for (int i = 0; i < 4; ++i)
        {
            if (mPartyPlayInfo[i].value != -1)
            {
                players->CreatePlayer(i, BE::PT_Human, -1);
                players->SetPlayerControllerIndex(i, mPartyPlayInfo[i].value);
            }
        }
    }
    else
    {
        // (The binary walks six player slots and makes only the first.)
        for (int i = 0; i < 6; ++i)
        {
            if (i == 0)
            {
                players->CreatePlayer(0, BE::PT_Human, -1);
                players->SetPlayerControllerIndex(0, 0);
            }
        }
        gameBackEnd->SetGameMode(BE::CommonBackEnd::GM_NoProfileFreeSkate);
    }

    if (gameBackEnd->GetEnterMarqueePreviewMode())
    {
        gameBackEnd->SetCharacter(Schema::eMarqueeRecipe_a_hero_skater);
        gameBackEnd->SetCharacterCategory(static_cast<Schema::CharacterSchema::Category>(mCharacterPreviewTags[mCharacterPreviewKey].Value));
    }

    if (kDebugFEAutoRecord && gameBackEnd->GetGameInfo().recordedGameFile[0] == 0)
        gameBackEnd->SetRecordedGameFile(kRecordedGameFile);

    if (gameBackEnd->GetPlayRecordedGame())
    {
        // The recorded game is played by the local user alone.
        const bool valid = ValidateRecordedGameFile(gameBackEnd->GetGameInfo().recordedGameFile, true);
        if (valid)
        {
#line 1275
            XCORE_SPAM("Playing recorded game: %s\n", gameBackEnd->GetGameInfo().recordedGameFile);
            players->ResetPlayers();
            Fesl::PlasmaUser *localUser = Net::GetLocalUser();
            players->CreatePlayer(0, BE::PT_Human, localUser != NULL ? localUser->GetUserId() : -1);
        }
        gameBackEnd->SetPlayRecordedGame(valid);
    }
}

/**
  \brief Opening the menu goes on into the online submenu once when kDebugFEGotoOnline is set.
  \param parent  The menu system.
*/
// 0x82BEBE00
#line 1284
void cDebugFEMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);

    static bool gotoOnline = kDebugFEGotoOnline;
    if (gotoOnline)
    {
        parent->pushMenu(&mOnlineMenu);
        gotoOnline = false;
    }
}

/** \brief Leaving the menu. */
// 0x82BEBEA0
#line 1297
void cDebugFEMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}

/** \brief Makes the module; Load makes its menu system and menu. */
// 0x82BEBEA8
#line 1304
DebugFE::DebugFE()
{
}

/** \brief Destroys the module (Purge frees its menus). */
// 0x82BEBED0
#line 1308
DebugFE::~DebugFE()
{
}

/** \brief Loading the module: mounts the character and load big files and makes the menu system (debug font, the
    screen's size) and the main menu. */
// 0x82C13CE8
#line 1313
void DebugFE::Load()
{
    SK8App->GetBigFileMan().MountBigFileGroup(BigFileMan::kMount_Group_Characters);
    SK8App->GetBigFileMan().MountBigFileGroup(BigFileMan::kMount_Group_Load);

    mMenuSys = new (kMemCategory_Debug, "cMenuSys", 1) cMenuSys();
    mMenuSys->setFont(Render::GfxMan->fontMan->GetDebugFont());
    mMenuSys->setBoxTexture(-1);
    mMenuSys->SetDisplayWidthHeight(Render::GfxMan->GetScreenWidth(), Render::GfxMan->GetScreenHeight());

    mMenu = new (kMemCategory_Debug, "cDebugFEMenu", 1) cDebugFEMenu();
}

/** \brief Purging the module frees the main menu and the menu system. */
// 0x82BF3E48
#line 1330
void DebugFE::Purge()
{
    delete mMenu;
    delete mMenuSys;
}

/** \brief The module gains the focus: the menu system takes the first controller's input and runs the main menu. */
// 0x82BEBF50
#line 1336
void DebugFE::GainFocus()
{
    gbGoingToGame = false;
    mfLoadTime = 0.0f;

    mMenuSys->setInput(SK8App->GetInputManager() != NULL ? SK8App->GetInputManager()->GetInput(Input::kINPUT_SIM, 0) : NULL);
    mMenuSys->pushMenu(mMenu);
    mMenuSys->activate(1);
}

/**
  \brief The module loses the focus: the menus close.
  \return  True (the focus may go).
*/
// 0x82BEC038
#line 1347
bool DebugFE::LoseFocus()
{
    mMenuSys->popAll();
    return true;
}

/** \brief Runs the menu system's input; once the menus are left for the game the loading time counts up. Updates the
    audio assets. */
// 0x82BF9288
#line 1354
void DebugFE::Update()
{
    if (mMenuSys->isActive())
    {
        mMenuSys->input();
        if (!mMenuSys->isActive())
        {
            gbGoingToGame = true;
            mfLoadTime = 0.0f;
        }
    }

    if (gbGoingToGame)
        mfLoadTime += kUpdateTime;

    SingletonHolder<Audio::AudioAssetManager, DynamicMemorySingletonTypeTraits<Audio::AudioAssetManager> >::Get().Update();
}

/**
  \brief Draws a frame: the menus, the free memory, the game version, the Juice session and, once the game loads,
         the loading time.
  \param dT  The frame time.
  \return    True.
*/
// 0x82C032E0
#line 1380
bool DebugFE::Render(float dT)
{
    SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::Get().Update();
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UpdateArenaRelease();

    Render::GfxMan->SetClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    Render::GfxMan->BeginFrame(true);
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

    if (mMenuSys->isActive())
        mMenuSys->render();

    const float width = (float)Render::GfxMan->GetScreenWidth();
    const float height = (float)Render::GfxMan->GetScreenHeight();
    Render::DisplayMemAvail(width * 0.6f, height * 0.9f, false);
    Render::DisplayGameVersion(width * 0.5f, height * 0.1f, true, true);
    SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> >::Get().DisplayJuiceSessionId();

    if (gbGoingToGame)
    {
        const unsigned int screenWidth = Render::GfxMan->GetScreenWidth();
        const unsigned int screenHeight = Render::GfxMan->GetScreenHeight();
        Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kWhite);
        font->CenterTextf((float)screenWidth * 0.5f, (float)screenHeight * 0.5f, "Loading... %.1f", mfLoadTime);
    }

    Render::GfxMan->EndFrame();
    return true;
}

} // namespace Sk8
