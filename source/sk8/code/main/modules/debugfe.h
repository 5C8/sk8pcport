// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::DebugFE: the debug front end app module and its menus (main menu, online submenu).

#ifndef MAIN_MODULES_DEBUGFE_H
#define MAIN_MODULES_DEBUGFE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/confman/consolevar.h"   // tCFMEnumTag
#include "main/debugmenus/consolevarmenu.h"
#include "net/netinterfaces.h"   // Net::IEventListener, IOnlineTest, Ptr, Message
#include "rw/core/stdc/string.h"
#include "scaffold/core/appman/appman.h"
#include "scaffold/core/confman/inifile.h"
#include "util/menu/menuitem/bool.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/enum.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"
#include "util/menu/menuitem/submenu.h"
#include "util/menu/menuutil.h"

namespace Sk8 {
namespace Net {

class OutputEvent;

} // namespace Net
} // namespace Sk8
namespace Sk8 { namespace Flow { class StateDebugMenu; } }
class cMenuItem;
namespace rw {
namespace core {
namespace filesys {

class DirectoryEntry;

} // namespace filesys
} // namespace core
} // namespace rw

/// Predicate for eastl::find_if over location names: true for the name equal to the one it was made with.
struct FindLocation
{
private:
    const char *mLocation;

public:
    FindLocation(const char *location);

    bool operator()(const eastl::basic_string<char,eastl::allocator> *loc) const;
};

namespace Sk8 {

/// The debug front end's online submenu: status line, play now and quick match (with the environment), the
/// challenge settings (type, private, ranked, challenge key), character and world files, and the online tests;
/// listens to the network for the status (OnEvent).
class DebugOnlineMenu : public cMenu, private Net::IEventListener
{
public:
    /// The submenu's commands (onCommand arguments).
    enum
    {
        CMD_PlayNow = 0,
        CMD_QuickMatch = 1,
        CMD_PlayNowEnv = 2,
        CMD_Challenge = 3,
        CMD_IsPrivate = 4,
        CMD_IsRanked = 5,
        CMD_ChallengeKey = 6,
        CMD_Character = 7,
        CMD_Status = 8,
        CMD_World = 9,
        CMD_Test = 10,
        CMD_Count = 11,
    };

    typedef eastl::vector<tCFMEnumTag,eastl::allocator> EnumTags;
private:
    int mEnvironment;
    cNullMenuItem mTitleItem;
    cCommandMenuItem mStatusItem;
    cSpaceMenuItem mSpaceItem;
    char mStatus[256];
    cCommandMenuItem mPlayNowItem;
    cCommandMenuItem mQuickMatchItem;
    cEnumMenuItem mPlayNowEnvironmentItem;
    int mChallengeType;
    cEnumMenuItem mChallengeTypeItem;
    tCFMEnumTag mChallengeTypeTags[10];
    int mChallengeTypeCount;
    int mIsPrivate;
    cEnumMenuItem mIsPrivateItem;
    tCFMEnumTag mIsPrivateTags[2];
    int mIsRanked;
    cEnumMenuItem mIsRankedItem;
    tCFMEnumTag mIsRankedTags[2];
    int mChallengeKey;
    cEnumMenuItem mChallengeKeyItem;
    tCFMEnumTag mChallengeKeyTags[40];
    eastl::vector<unsigned __int64,eastl::allocator> mChallengeKeys;
    MenuUtil::tCreateFileEnumMenuData mCharacterFileEnumMenuData;
    MenuUtil::tCreateFileEnumMenuData mWorldFileEnumMenuData;
    int mTest;
    eastl::vector<Net::Ptr<Net::IOnlineTest>,eastl::allocator> mTests;
    cEnumMenuItem mTestItem;
    cNullMenuItem mTestTitleItem;
    eastl::vector<tCFMEnumTag,eastl::allocator> mTestTags;
    bool mRefresh;

public:
    DebugOnlineMenu();

    virtual ~DebugOnlineMenu();

    /**
      \brief Shows a text in the status line of the menu.
      \param status  The text (truncated to the status buffer).
    */
    // 0x82C1B968
    void SetOnlineStatus(const char *status)
    {
        rw::core::stdc::StringnCopy(mStatus, status, sizeof(mStatus));
        mStatusItem.setStateText(mStatus);
    }

protected:
    virtual void render();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    virtual void onGainFocus(cMenuSys *parent);

    virtual void onLoseFocus();

    virtual void OnEvent(const Net::OutputEvent &event);

    // 0x82BFE2D0
    virtual void OnMessage(const Net::Ptr<Net::Message> &message, __int64 srcId) {}

private:
    void ResetItems();

    void InitTests();
};

/// The debug front end's main menu: world, character, location, camera and mission pickers, ghost and AI skater
/// count, world streaming, party play, game recording and playback, console variables and the online submenu;
/// the settings are kept in an ini file (saveSettings, LoadSettingsFromIniFile).
class cDebugFEMenu : public cMenu
{
public:
    /// The menu's commands (onCommand arguments); kMC_PartyPlay1 to kMC_PartyPlayEnd are the four party players.
    enum eDebugFEMenuCommands
    {
        kMC_WorldSelect = 0,
        kMC_CharacterSelect = 1,
        kMC_AiSkaterCountSelect = 2,
        kMC_LocationSelect = 3,
        kMC_CameraSelect = 4,
        kMC_MissionSelect = 5,
        kMC_MissionFilter = 6,
        kMC_Game = 7,
        kMC_Ghost = 8,
        kMC_MarqueePreview = 9,
        kMC_WorldStreaming = 10,
        kMC_MainMenu = 11,
        kMC_PartyPlayEnable = 12,
        kMC_PartyPlay1 = 13,
        kMC_PartyPlayEnd = 17,
        kMC_RecordGame = 18,
        kMC_PlayRecordedGame = 19,
        kMC_TestGhost = 20,
    };

    /// A party play player slot: its index, the value picked and its menu item.
    struct PartyPlayInfo
    {
        int index;
        int value;
        cEnumMenuItem item;
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cCommandMenuItem mGameItem;
    int mCharacterPreviewKey;
    cEnumMenuItem mCharacterPreviewItem;
    tCFMEnumTag mCharacterPreviewTags[3];
    DebugOnlineMenu mOnlineMenu;
    cSubMenuItem mOnlineItem;
    cBoolMenuItem mGhostItem;
    bool mGhostEnabled;
    cIntMenuItem mAiSkaterCountItem;
    int mAiSkaterCount;
    bool mWorldStreamingEnabled;
    MenuUtil::tCreateFileEnumMenuData mWorldFileEnumMenuData;
    MenuUtil::tCreateFileEnumMenuData mCharacterFileEnumMenuData;
    MenuUtil::tCreateLocationEnumMenuData mLocationEnumMenuData;
    MenuUtil::tCreateFileEnumMenuData mCameraFileEnumMenuData;
    MenuUtil::tCollectionEnumMenuData mMissionEnumMenuData;
    cEnumMenuItem mMissionFilterItem;
    cConsoleVarMenu mConsoleVarMenu;
    cSubMenuItem mConsoleVarItem;
    cCommandMenuItem mMainMenuItem;
    cCommandMenuItem mRecordGameItem;
    cCommandMenuItem mPlayRecordedGameItem;
    cCommandMenuItem mTestGhostItem;
    cIniFile mIniFile;
    bool mStartAsStandard;
    eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> mCharacterList;
    int mDemoWorldIndex;
    int mDemoLocationIndex;
    bool mPartyPlay;
    cBoolMenuItem mPartyPlayItem;
    cDebugFEMenu::PartyPlayInfo mPartyPlayInfo[4];

public:
    cDebugFEMenu();

    virtual ~cDebugFEMenu();

    virtual tMIR input(int inputIndex);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    virtual void onGainFocus(cMenuSys *parent);

    virtual void onLoseFocus();

    /**
      \brief Shows a text in the status line of the online submenu.
      \param status  The text.
    */
    // 0x82C1B9C0
    void SetOnlineStatus(const char *status)
    {
        mOnlineMenu.SetOnlineStatus(status);
    }

private:
    void createWorldFileMenuItem();

    void destroyWorldFileMenuItem();

    void createCameraFileMenuItem();

    void destroyCameraFileMenuItem();

    void saveSettings();

    void LoadSettingsFromIniFile();
};

/// The debug front end app module (MODULE_TYPE 3): runs cDebugFEMenu in its menu system, shows the loading
/// progress and passes the online status to the online submenu.
class DebugFE : public AppModule
{
public:
    enum
    {
        MODULE_TYPE = 3,
    };

private:
    cMenuSys *mMenuSys;
    cDebugFEMenu *mMenu;
    bool mbGoingToGame;
    float mfLoadTime;

public:
    // 0x82BEBEC0
    virtual int GetType() const
    {
        return MODULE_TYPE;
    }

private:
    DebugFE();
    friend class Flow::StateDebugMenu;  // makes one (private ctor)
    virtual ~DebugFE();

public:
    void DisplayLoadingProgress();

    // Shows a text in the status line of the online submenu (the binary's assert reports line 255 of the
    // original header).
    // 0x82C1BA18
#line 255
    void SetOnlineStatus(const char *status) { XCORE_ASSERT(mMenu); mMenu->SetOnlineStatus(status); }

protected:
    virtual void Load();

    virtual void Purge();

    virtual void GainFocus();

    virtual bool LoseFocus();

    virtual void Update();

    virtual bool Render(float dT);
};

bool IsTextureEntry(rw::core::filesys::DirectoryEntry &entry);

bool ValidCharacterFile(const MenuUtil::tCreateFileEnumMenuData &data, rw::core::filesys::DirectoryEntry &directory_entry);

bool ValidWorldFile(const MenuUtil::tCreateFileEnumMenuData &data, rw::core::filesys::DirectoryEntry &directory_entry);

void GetFileNameWithoutExtension(const char *fileName, char *finalName);

void ChallengeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector);

extern const char *kWorldStreamedFolder;
extern const char *kWorldStreamedExt;

} // namespace Sk8

extern bool gbGoingToGame;
namespace Sk8 {

extern const char *STRING_TRUE;
extern const char *STRING_FALSE;
extern const char *kPartyPlayCaptions[4];
extern const char *kAny;
extern const char *kNone;
extern const char *kCameraFolder;
extern const char *kCameraExt;
extern const char *kCharacterFolder;
extern const char *kCharacterExt;
extern const char *kRecordedGameFile;
extern const char *kTestGhostGameFile;
extern const char *kDefaultOnlineWorld;
extern const char *kDefaultOnlineCharacter;
extern const char *kBuildType;
extern int gChallengeFilter;

} // namespace Sk8

#endif // MAIN_MODULES_DEBUGFE_H
