// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathFilterMenu: debug menu that builds an AI path ID (store as, rename, filter settings, load for a challenge).

#include "aipathfiltermenu.h"

#include "ai/aipaths/aipathmanager.h"
#include "challenge/challengestatus.h"
#include "scaffold/core/confman/consolevar.h"

/// Enumeration tags of the menu fields; the last tag of each is the wildcard, shown only in the filter settings.
static const tCFMEnumTag gProgressionPathTags[6] = { { "Ambient", 0 }, { "Hero", 1 }, { "Anti-hero", 2 }, { "Test", 3 }, { "Free play", 4 }, { "(all paths)", 6 } };
static const tCFMEnumTag gProgressionRankTags[6] = { { "Unknown", 0 }, { "Amateur", 1 }, { "Pro", 2 }, { "None", 3 }, { "PathEnd", 4 }, { "(all ranks)", 6 } };
static const tCFMEnumTag gChallengeTypeTags[15] = {
    { "Best trick", 0 },
    { "Death race", 1 },
    { "Demo", 2 },
    { "Film", 3 },
    { "Follow leader", 4 },
    { "Jam", 5 },
    { "Photo", 6 },
    { "Point Contest", 7 },
    { "Point-to-point", 8 },
    { "Security", 9 },
    { "Pro challenge", 10 },
    { "Own-the-spot", 11 },
    { "Tutorial", 12 },
    { "SKATE", 13 },
    { "(all challenges)", 16 }
};

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items for the given use and lays the menu out.

    In the filter settings the enumerations get one more tag (the "(all ...)" wildcard) and the
    numeric fields may be 0 (any).
    \param menuType  What the menu is opened for.
*/
// 0x828291F0
AIPathFilterMenu::AIPathFilterMenu(AIPathFilterMenu::MenuType menuType)
    : mMenuType(menuType),
      mTitleItem("Filter Menu"),
      mSpaceItem(10),
      mFilterNameItem(""),
      mProgressionPathItem(MC_ProgressionPath, &mProgressionPath, "Progression Path:", AllowWildcards() + 5, gProgressionPathTags),
      mProgressionRankItem(MC_ProgressionRank, &mProgressionRank, "Progression Rank:", AllowWildcards() + 5, gProgressionRankTags),
      mProgressionStepItem(MC_ProgressionStep, &mProgressionStep, !AllowWildcards(), 15, "Progression Step:"),
      mChallengeTypeItem(MC_ChallengeType, &mChallengeType, "Challenge Type:", AllowWildcards() + 15, gChallengeTypeTags),
      mChallengeIndexItem(MC_ChallengeIndex, &mChallengeIndex, !AllowWildcards(), 255, "Challenge index:"),
      mTestIndexItem(MC_TestIndex, &mTestIndex, !AllowWildcards(), 255, "Test index:"),
      mUserItem("User (10 chars):", ""),
      mOKItem(MC_OK, "OK", 0),
      mProgressionPath(Sk8::Challenge::PP_AMBIENT),
      mProgressionRank(Sk8::Challenge::PR_AMATEUR),
      mProgressionStep(1),
      mChallengeType(0),
      mChallengeIndex(1),
      mTestIndex(1)
{
    Setup();
}

// 0x827F7180
AIPathFilterMenu::~AIPathFilterMenu()
{
}

/**
    \brief Adds the items the menu type uses, ids the user item, refreshes the locks and the path ID
    and shows the path's friendly name as the filter name item.
*/
// 0x828200F8
void AIPathFilterMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);

    switch (mMenuType)
    {
    case MT_StoreAs:
    case MT_Rename:
        addItem(&mFilterNameItem, -1);
        addItem(&mProgressionPathItem, -1);
        addItem(&mProgressionRankItem, -1);
        addItem(&mProgressionStepItem, -1);
        addItem(&mChallengeTypeItem, -1);
        addItem(&mChallengeIndexItem, -1);
        addItem(&mTestIndexItem, -1);
        addItem(&mUserItem, -1);
        addItem(&mOKItem, -1);
        break;

    case MT_FilterSettings:
        addItem(&mFilterNameItem, -1);
        addItem(&mProgressionPathItem, -1);
        addItem(&mProgressionRankItem, -1);
        addItem(&mProgressionStepItem, -1);
        addItem(&mChallengeTypeItem, -1);
        addItem(&mChallengeIndexItem, -1);
        break;

    case MT_LoadForChallenge:
        addItem(&mFilterNameItem, -1);
        addItem(&mProgressionPathItem, -1);
        addItem(&mProgressionRankItem, -1);
        addItem(&mProgressionStepItem, -1);
        addItem(&mChallengeTypeItem, -1);
        addItem(&mChallengeIndexItem, -1);
        addItem(&mOKItem, -1);
        break;
    }

    mUserItem.setID(MC_UserItem);
    UpdateItemLocks();
    RebuildPathID();
    mFilterNameItem.setCaption(mPathFriendlyName);
}

/**
    \brief Rebuilds the path ID after a field changed.

    Changing any field other than the progression path makes an ambient ID a hero path first
    (ambient IDs have no challenge fields).
    \param item  The changed item.
*/
// 0x82820350
void AIPathFilterMenu::onChange(cMenuItem *item)
{
    switch (item->getID())
    {
    case MC_ProgressionRank:
    case MC_ProgressionStep:
    case MC_ChallengeType:
    case MC_ChallengeIndex:
    case MC_TestIndex:
    case MC_UserItem:
        if (mProgressionPath == Sk8::Challenge::PP_AMBIENT)
            mProgressionPath = Sk8::Challenge::PP_HERO;
        // fall through
    case MC_ProgressionPath:
        RebuildPathID();
        break;
    }

    UpdateItemLocks();
}

/**
    \brief Runs the menu's action when OK is pressed.
    \param item  The command item.
    \param arg   Unused.
    \return      What onOKPressed returns, else MIR_Null.
*/
// 0x8283A530
tMIR AIPathFilterMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR result = MIR_Null;

    if (item->getID() == MC_OK)
        result = onOKPressed();

    return result;
}

/**
    \brief Stores the recorded path under the built ID, renames the path, or loads the static paths
    of the built challenge, depending on the menu type.
    \return  MIR_PopMenu after storing or renaming, MIR_ExitMenu after loading challenge paths,
             else MIR_Null.
*/
// 0x82837168
tMIR AIPathFilterMenu::onOKPressed()
{
    PathManager &pathManager = ThePathManager::Get();

    switch (mMenuType)
    {
    case MT_StoreAs:
        // An ambient path gets a fresh unique ID each time it is stored.
        if (mPathID.GetProgressionPath() == Sk8::Challenge::PP_AMBIENT)
            mPathID.SetProgressionPath(Sk8::Challenge::PP_AMBIENT);
        pathManager.StorePath(mPathID);
        return MIR_PopMenu;

    case MT_Rename:
        pathManager.ChangeAIPathID(mOriginalPathID, mPathID);
        return MIR_PopMenu;

    case MT_LoadForChallenge:
        if (mPathID.IsChallengeID())
        {
            pathManager.LoadStaticChallengePaths(mPathID.GetProgressionPath(), mPathID.GetProgressionRank(),
                                                 mPathID.GetProgressionStep(), mPathID.GetChallengeType(),
                                                 mPathID.GetChallengeIndex());
            return MIR_ExitMenu;
        }
        return MIR_Null;
    }

    return MIR_Null;
}

/**
    \brief Gives a path stored as a new path a fresh ambient ID, then rebuilds the path ID.
    \param parent  The menu system.
*/
// 0x828203C8
void AIPathFilterMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);

    if (mMenuType == MT_StoreAs)
        mPathID.SetProgressionPath(Sk8::Challenge::PP_AMBIENT);

    RebuildPathID();
}

/**
    \brief Builds mPathID from the menu fields (an ambient ID keeps its unique ID; challenge and test
    IDs get the user text and a free suffix) and its friendly name.
*/
// 0x82814A58
void AIPathFilterMenu::RebuildPathID()
{
    const PathManager &pathManager = ThePathManager::Get();

    mPathID.SetProgressionPath(static_cast<Sk8::Challenge::ProgressionPath>(mProgressionPath));

    if (mProgressionPath != Sk8::Challenge::PP_AMBIENT)
    {
        if (mProgressionPath == Sk8::Challenge::PP_TEST)
        {
            mPathID.SetTestIndex(mTestIndex);
        }
        else
        {
            mPathID.SetProgressionRank(static_cast<Sk8::Challenge::ProgressionRank>(mProgressionRank));
            mPathID.SetProgressionStep(static_cast<unsigned char>(mProgressionStep));
            mPathID.SetChallengeType(static_cast<Sk8::Challenge::ChallengeType>(mChallengeType));
            mPathID.SetChallengeIndex(static_cast<unsigned char>(mChallengeIndex));
        }

        mPathID.SetDescription(mUserItem.gettext());
        mPathID.SetSuffix(pathManager.GenerateUniquePathIDSuffix(mPathID));
    }

    mPathID.GetFriendlyString(mPathFriendlyName, sizeof(mPathFriendlyName), false);
}

/// Whether the fields may be wildcards ("(all ...)" tags, 0 = any): only in the filter settings.
// 0x827F7240
bool AIPathFilterMenu::AllowWildcards() const
{
    return mMenuType == MT_FilterSettings;
}

/**
    \brief Sets the path the menu starts from (and renames), and copies its fields into the items.
    \param id  The path ID.
*/
// 0x827F7260
void AIPathFilterMenu::SetPathID(const AIPathID &id)
{
    mOriginalPathID = id;
    mPathID = id;
    mProgressionPath = mPathID.GetProgressionPath();

    if (mProgressionPath != Sk8::Challenge::PP_AMBIENT)
    {
        mProgressionRank = mPathID.GetProgressionRank();
        mProgressionStep = mPathID.GetProgressionStep();
        mChallengeType = mPathID.GetChallengeType();
        mChallengeIndex = mPathID.GetChallengeIndex();
        mUserItem.settext(mPathID.GetDescription());
    }

    mPathID.GetFriendlyString(mPathFriendlyName, sizeof(mPathFriendlyName), false);
}

/**
    \brief Locks the fields the current progression path does not use: ambient and test IDs have no
    challenge fields, only test IDs a test index, and ambient IDs no user text.
*/
// 0x827F7368
void AIPathFilterMenu::UpdateItemLocks()
{
    const Sk8::Challenge::ProgressionPath progressionPath = mPathID.GetProgressionPath();
    const bool hasNoChallengeFields = progressionPath == Sk8::Challenge::PP_AMBIENT || progressionPath == Sk8::Challenge::PP_TEST;

    mProgressionRankItem.lock(hasNoChallengeFields);
    mProgressionStepItem.lock(hasNoChallengeFields);
    mChallengeTypeItem.lock(hasNoChallengeFields);
    mChallengeIndexItem.lock(hasNoChallengeFields);
    mTestIndexItem.lock(progressionPath != Sk8::Challenge::PP_TEST);
    mUserItem.lock(progressionPath == Sk8::Challenge::PP_AMBIENT);
}

} // namespace AIPath
} // namespace Sk8
