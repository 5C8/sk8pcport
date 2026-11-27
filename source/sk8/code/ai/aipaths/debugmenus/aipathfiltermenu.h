// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIPathFilterMenu: the AI path debug menu ("Filter Menu") that edits an AI path ID field by field.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHFILTERMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHFILTERMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathid.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/enum.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"
#include "util/menu/menuitem/text.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu ("Filter Menu") that builds an AI path ID from its fields (progression path, rank and
/// step, challenge type and index, test index, a 10-character user part). MenuType is what the menu
/// was opened for (store a path as, rename, filter settings, load for a challenge); MenuCommand ids
/// its items.
class AIPathFilterMenu : public cMenu
{
public:
    enum MenuType
    {
        MT_StoreAs = 0,
        MT_Rename = 1,
        MT_FilterSettings = 2,
        MT_LoadForChallenge = 3,
    };

    enum MenuCommand
    {
        MC_ProgressionPath = 0,
        MC_ProgressionRank = 1,
        MC_ProgressionStep = 2,
        MC_ChallengeType = 3,
        MC_ChallengeIndex = 4,
        MC_TestIndex = 5,
        MC_UserItem = 6,
        MC_OK = 7,
    };

private:
    AIPathFilterMenu::MenuType mMenuType;
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cNullMenuItem mFilterNameItem;
    cEnumMenuItem mProgressionPathItem;
    cEnumMenuItem mProgressionRankItem;
    cIntMenuItem mProgressionStepItem;
    cEnumMenuItem mChallengeTypeItem;
    cIntMenuItem mChallengeIndexItem;
    cIntMenuItem mTestIndexItem;
    cTextMenuItem mUserItem;
    cCommandMenuItem mOKItem;
    int mProgressionPath;
    int mProgressionRank;
    int mProgressionStep;
    int mChallengeType;
    int mChallengeIndex;
    int mTestIndex;
    AIPathID mPathID;
    AIPathID mOriginalPathID;
    char mPathFriendlyName[128];

public:
    AIPathFilterMenu(AIPathFilterMenu::MenuType menuType);

    virtual ~AIPathFilterMenu();

    virtual void onChange(cMenuItem *item);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onGainFocus(cMenuSys *parent);

    // 0x827F70F8
    const AIPathID &GetPathID()
    {
        return mPathID;
    }

    void SetPathID(const AIPathID &id);

    // 0x827F7108
    const char *GetPathIDFriendlyName()
    {
        return mPathFriendlyName;
    }

    void Setup();

    // 0x827F7118
    void SetTitleCaption(const char *caption)
    {
        mTitleItem.setCaption(caption);
    }

private:
    void RebuildPathID();

    tMIR onOKPressed();

    bool AllowWildcards() const;

    void UpdateItemLocks();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHFILTERMENU_H
