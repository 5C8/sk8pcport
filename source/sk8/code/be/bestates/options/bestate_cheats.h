// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Cheats: back-end state of the cheats menu.

#ifndef BE_BESTATES_OPTIONS_BESTATE_CHEATS_H
#define BE_BESTATES_OPTIONS_BESTATE_CHEATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_cheats.h"
#include "be/bestates/bestate.h"
#include "net/netinterfaces.h"

namespace Sk8 {

/// Back-end state of the cheats menu: a start page listing the cheat categories, one page per
/// category listing its cheats (with check boxes and description texts), and the cheat-code unlock.
class BackEndState_Cheats : public BackEndState
{
public:
    /// The menu pages: the start page, then one page per cheat category.
    enum eCheatsMenu
    {
        eCheatsMenu_Start = 0,
        eCheatsMenu_ProSkaters = 1,
        eCheatsMenu_Characters = 2,
        eCheatsMenu_World = 3,
        eCheatsMenu_Audio = 4,
        eCheatsMenu_Skating = 5,
        eCheatsMenu_Cameras = 6,
        eCheatsMenu_GamePlay = 7,
        eCheatsMenu_Total = 8,
    };

    /// One row of the start page (mMenuItems): the page it opens, its cheat category and the
    /// string IDs of its item text, description title and description.
    struct tMenuItem
    {
        BackEndState_Cheats::eCheatsMenu mItem;
        BE::CheatsBackEnd::eCheatsCategory mCategory;
        const char *mTextID;
        const char *mDescTitleID;
        const char *mDescID;
    };

private:
    int mFirstItem;
    int mIndex;
    int mItemCount;
    BackEndState_Cheats::eCheatsMenu mMenu;
    Net::Ptr<Net::IPresenceHandle> mPresenceHandler;
    char mCheatsUnlock[128];
    char mCheatsCategories[8][128];
    static BackEndState_Cheats::tMenuItem mMenuItems[8];

public:
    // 0x838EB3C0
    BackEndState_Cheats()
        : mMenu(eCheatsMenu_Start)
    {
        SetupEnumerator();
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int screenid, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    virtual bool OnMenuGetItemCheckBoxEnabled(int menuId, int index);

    virtual bool OnMenuGetItemCheckBoxState(int menuId, int index);

    virtual bool OnMenuRefresh(int menuId);

    void SetupEnumerator();

    const char *GetCheatDescText(int index) const;

    const char *GetCheatDescTitleText(int index) const;

    const char *GetCheatItemText(int index) const;

    // 0x83835270
    const char *GetCheatUnlockText() const
    {
        return mCheatsUnlock;
    }

    // 0x83835260
    int GetNumCheatItems() const
    {
        return mItemCount;
    }

    virtual void OnLoaded();

private:
    void UpdateProSkater();

    static void CheatWarningPopupCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_OPTIONS_BESTATE_CHEATS_H
