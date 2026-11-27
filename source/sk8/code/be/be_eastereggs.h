// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The easter egg (cheat code) back end: button sequences entered on the pad that unlock items.

#ifndef BE_BE_EASTEREGGS_H
#define BE_BE_EASTEREGGS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_unlockables.h"
#include "EASTL/queue.h"
#include "fe/fe_thumbnail.h"

/// The easter eggs a sequence can unlock: the promotion, and the free skate characters, locations or
/// both.
enum eEasterEggsItem
{
    EASTER_EGG_PROMOTION = 0,
    EASTER_FREESKATE_CHARACTERUNLOCK = 1,
    EASTER_FREESKATE_LOCATIONSUNLOCK = 2,
    EASTER_FREESKATE_ALLUNLOCK = 3,
};

namespace Sk8 {
namespace BE {

/// Back end module of the easter eggs: while activated it buffers the last eight buttons pressed
/// (QueuePadInput, then HandleJoy each update) and, when they match an enabled sequence of its table,
/// unlocks that entry's item through the unlockables back end and keeps its title and message for
/// the front end to show.
class EasterEggsBackEnd : public IBackEndModule
{
public:
    /// The buttons a sequence is made of: shoulders, face buttons, d-pad.
    enum eEasterEggButtons
    {
        L1 = 0,
        L2 = 1,
        R1 = 2,
        R2 = 3,
        SQ = 4,
        TR = 5,
        UP = 6,
        DN = 7,
        LF = 8,
        RT = 9,
        XX = 10,
    };

    /// One easter egg of the table: its button sequence, the item, the unlock title and message,
    /// the unlockables category and item it unlocks, and whether it is unlocked and enabled.
    struct tEasterEggsData
    {
        EasterEggsBackEnd::eEasterEggButtons buttons[8];
        eEasterEggsItem item;
        const char *unlockTitle;
        const char *unlockMessage;
        UnlockablesBackEnd::eUNLOCK_CATEGORY unlockCategory;
        const char *unlockItem;
        bool unlocked;
        bool enabled;
    };

private:
    bool mButtonsEnabled;
    bool mHaveUnlockMessage;
    char *mUnlockMessage;
    char *mUnlockTitle;
    EasterEggsBackEnd::tEasterEggsData *mEasterEggsTable;
    unsigned int mNumberOfEasterEggs;
    EasterEggsBackEnd::eEasterEggButtons mButtonBuffer[8];
    unsigned int mNumberOfCurrentButtons;
    unsigned int mCurrentStartButton;
    bool mActivated;
    eastl::queue<enum EasterEggsBackEnd::eEasterEggButtons,eastl::deque<enum EasterEggsBackEnd::eEasterEggButtons,eastl::allocator,64> > mEasterEggActionQ[4];

public:
    EasterEggsBackEnd();

    // 0x838E5ED0
    virtual ~EasterEggsBackEnd()
    {
    }

    // 0x838E5E50
    virtual void Init()
    {
    }

    // 0x838E5E58
    virtual void Purge()
    {
    }

    // 0x838E5E60
    virtual void SimUpdate()
    {
        HandleJoy();
    }

    void Activate();

    void DeActivate();

    void QueuePadInput(int port, Sk8::FE::eAptInput button);

    bool AreButtonsEnabled();

    void ClearNonPersistent();

    bool IsActivated() const;

    void ClearButtons();

    // 0x838EDFA0
    bool IsTimeForUnlockMessage()
    {
        return mHaveUnlockMessage;
    }

    // 0x838EDFB0
    const char *GetUnlockMessage()
    {
        mHaveUnlockMessage = false;
        return mUnlockMessage;
    }

    // 0x838EDFD0
    const char *GetUnlockTitle()
    {
        mHaveUnlockMessage = false;
        return mUnlockTitle;
    }

    void PrintEasterEggsTable();

    bool IsEasterEggUnlocked(eEasterEggsItem egg, bool checkGameMode);

    void ProfileChanged();

private:
    void HandleJoy();

    int GetEasterEggIndex(eEasterEggsItem item) const;

    void ActivateEasterEgg(int eggIndex);
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_EASTEREGGS_H
