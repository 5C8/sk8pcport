// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CheatsBackEnd: the cheats back-end module (the cheat table, unlocking and activating cheats).

#ifndef BE_BE_CHEATS_H
#define BE_BE_CHEATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"

namespace Sk8 {
namespace BE {

/// Cheats back-end module: one static table entry per cheat (category, lock/unlock/description string ids,
/// activated and unlocked flags), with counts per category.
class CheatsBackEnd : public IBackEndModule
{
public:
    /// Category (menu page) of a cheat.
    enum eCheatsCategory
    {
        eCheatsCategory_ProSkaters = 0,
        eCheatsCategory_World = 1,
        eCheatsCategory_Skating = 2,
        eCheatsCategory_Camera = 3,
        eCheatsCategory_Character = 4,
        eCheatsCategory_Audio = 5,
        eCheatsCategory_GamePlay = 6,
        eCheatsCategory_Total = 7,
    };

    /// Every cheat, in table order.
    enum eCheatItem
    {
        eCheatItem_ProSkater01 = 0,
        eCheatItem_ProSkater02 = 1,
        eCheatItem_ProSkater03 = 2,
        eCheatItem_ProSkater04 = 3,
        eCheatItem_ProSkater05 = 4,
        eCheatItem_ProSkater06 = 5,
        eCheatItem_ProSkater07 = 6,
        eCheatItem_ProSkater08 = 7,
        eCheatItem_ProSkater09 = 8,
        eCheatItem_ProSkater10 = 9,
        eCheatItem_ProSkater11 = 10,
        eCheatItem_ProSkater12 = 11,
        eCheatItem_ProSkater13 = 12,
        eCheatItem_ProSkater14 = 13,
        eCheatItem_ProSkater15 = 14,
        eCheatItem_ProSkater16 = 15,
        eCheatItem_ProSkater17 = 16,
        eCheatItem_ProSkater18 = 17,
        eCheatItem_ProSkater19 = 18,
        eCheatItem_World_BackPainPandemic = 19,
        eCheatItem_World_RoadRage = 20,
        eCheatItem_World_PlanetOfSkaters = 21,
        eCheatItem_World_Mental = 22,
        eCheatItem_Skating_SlowMotion = 23,
        eCheatItem_Skating_Celebration = 24,
        eCheatItem_Skating_WipeOutButton = 25,
        eCheatItem_Skating_FloatingFreezeFrame = 26,
        eCheatItem_Skating_OnYourOwn = 27,
        eCheatItem_Skating_RawSlide = 28,
        eCheatItem_Skating_Camera1 = 29,
        eCheatItem_Skating_Camera2 = 30,
        eCheatItem_Skating_Camera3 = 31,
        eCheatItem_Skating_Camera4 = 32,
        eCheatItem_Skating_Camera5 = 33,
        eCheatItem_Skating_InvisibleBoard = 34,
        eCheatItem_Skating_BlueBoxMan = 35,
        eCheatItem_Skating_BigHeadMode = 36,
        eCheatItem_Skating_SpecialCharacter1 = 37,
        eCheatItem_Skating_SpecialCharacter2 = 38,
        eCheatItem_Skating_SpecialCharacter3 = 39,
        eCheatItem_Skating_ScreamingRails = 40,
        eCheatItem_Skating_Clowned = 41,
        eCheatItem_Skating_FreeSkateScoring = 42,
        eCheatItem_Skating_NoHUD = 43,
        eCheatItem_Total = 44,
    };

    /// One entry of the cheat table.
    struct tCheatInfo
    {
        CheatsBackEnd::eCheatItem mItem;
        CheatsBackEnd::eCheatsCategory mCategory;
        char *mLockID;
        char *mUnlockID;
        char *mDescID;
        bool mActivated;
        bool mUnlocked;
    };

private:
    static CheatsBackEnd::tCheatInfo mCheatInfo[44];

public:
    CheatsBackEnd();

    // 0x838E5DC8
    virtual ~CheatsBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    bool AreThereCheatsActivated() const;

    // 0x83837868
    bool IsCheatActivated(CheatsBackEnd::eCheatItem item) const
    {
        return mCheatInfo[item].mActivated;
    }

    void ActivateCheat(CheatsBackEnd::eCheatItem item);

    // 0x838EE518
    void DeactivateCheat(CheatsBackEnd::eCheatItem item)
    {
        mCheatInfo[item].mActivated = false;
    }

    void DeactivateAllCheats();

    CheatsBackEnd::eCheatItem GetFirstItem(CheatsBackEnd::eCheatsCategory category) const;

    int GetItemCount(CheatsBackEnd::eCheatsCategory category) const;

    int GetUnlockCount() const;

    int GetUnlockCount(CheatsBackEnd::eCheatsCategory category) const;

    // 0x838EE540
    CheatsBackEnd::tCheatInfo *GetCheat(CheatsBackEnd::eCheatItem item) const
    {
        return &mCheatInfo[item];
    }
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_CHEATS_H
