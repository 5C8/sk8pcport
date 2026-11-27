// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::EasterEggsBackEnd: buffers the buttons pressed while the easter eggs are active and
/// unlocks the table entry whose eight-button sequence they match.

#include "be_eastereggs.h"

#include "be_game.h"

namespace Sk8 {
namespace BE {

/// Length of every easter egg sequence (and of mButtonBuffer, a ring buffer).
enum { kEasterEggSequenceLength = 8 };

/// Pad ports whose input is queued.
enum { kEasterEggPortCount = 4 };

// 0x8385E058
/// Starts deactivated, with the easter egg table below (all entries locked).
EasterEggsBackEnd::EasterEggsBackEnd()
    : IBackEndModule(BE_MODULE_EASTEREGGS),
      mButtonsEnabled(false),
      mHaveUnlockMessage(false),
      mUnlockMessage(NULL),
      mUnlockTitle(NULL),
      mEasterEggsTable(NULL),
      mNumberOfEasterEggs(0),
      mNumberOfCurrentButtons(0),
      mCurrentStartButton(0),
      mActivated(false)
{
    // Sequence, item, unlock title and message, unlockables category and item, unlocked, enabled.
    static tEasterEggsData StaticEasterEggsTable[] =
    {
        { { UP, DN, LF, RT, SQ, R1, TR, L1 }, EASTER_EGG_PROMOTION, "ID_CHEAT_CAC_UNLOCK_TITLE", "ID_CHEAT_CAC_UNLOCK_DESC", UnlockablesBackEnd::eUNLOCK_CLOTHING, "generic_sv_promo", false, true },
        { { L1, L2, R1, R2, DN, DN, SQ, TR }, EASTER_FREESKATE_CHARACTERUNLOCK, "ID_CHEAT_FREESKATECHAR_UNLOCK_TITLE", "ID_CHEAT_FREESKATECHAR_UNLOCK_DESC", UnlockablesBackEnd::eUNLOCK_EGGS, "freeskatecharacters", false, true },
        { { L2, R2, L1, R1, UP, UP, TR, SQ }, EASTER_FREESKATE_LOCATIONSUNLOCK, "ID_CHEAT_FREESKATELOCATIONS_UNLOCK_TITLE", "ID_CHEAT_FREESKATELOCATIONS_UNLOCK_DESC", UnlockablesBackEnd::eUNLOCK_EGGS, "freeskateworld", false, true },
        { { L1, L1, L1, L1, SQ, SQ, SQ, SQ }, EASTER_FREESKATE_ALLUNLOCK, "ID_CHEAT_FREESKATEALL_UNLOCK_TITLE", "ID_CHEAT_FREESKATEALL_UNLOCK_DESC", UnlockablesBackEnd::eUNLOCK_EGGS, "freeskateall", false, false },
    };

    mEasterEggsTable = StaticEasterEggsTable;
    mNumberOfEasterEggs = sizeof(StaticEasterEggsTable) / sizeof(StaticEasterEggsTable[0]);
}

// 0x8385E140
/// Starts accepting buttons, with an empty buffer and no pending unlock message.
void EasterEggsBackEnd::Activate()
{
    if (mActivated)
        return;

    mActivated = true;
    mButtonsEnabled = true;
    mHaveUnlockMessage = false;
    mUnlockMessage = NULL;
    mUnlockTitle = NULL;
    ClearButtons();
}

// 0x8385E1B8
/// Stops accepting buttons and drops the buffer and any pending unlock message.
void EasterEggsBackEnd::DeActivate()
{
    if (!mActivated)
        return;

    mActivated = false;
    mButtonsEnabled = false;
    mHaveUnlockMessage = false;
    mUnlockMessage = NULL;
    mUnlockTitle = NULL;
    ClearButtons();
}

// 0x8385E230
/**
  \brief Queues a front-end input for HandleJoy: shoulder, face and d-pad presses as their
         sequence buttons; releases and stick moves are ignored; any other press is queued as XX,
         which matches no sequence.
  \param port    Pad port.
  \param button  Front-end input.
*/
void EasterEggsBackEnd::QueuePadInput(int port, Sk8::FE::eAptInput button)
{
    switch (button)
    {
    case Sk8::FE::eAptInput_AptOptionReleased:
        break;
    case Sk8::FE::eAptInput_AptOption:
        mEasterEggActionQ[port].push(TR);
        break;

    case Sk8::FE::eAptInput_AptMiscReleased:
        break;
    case Sk8::FE::eAptInput_AptMisc:
        mEasterEggActionQ[port].push(SQ);
        break;

    case Sk8::FE::eAptInput_AptRStickUReleased:
        break;
    case Sk8::FE::eAptInput_AptRStickUp:
        break;
    case Sk8::FE::eAptInput_AptDUpReleased:
        break;
    case Sk8::FE::eAptInput_AptDUp:
        break;
    case Sk8::FE::eAptInput_AptUpReleased:
        break;
    case Sk8::FE::eAptInput_AptUp:
        mEasterEggActionQ[port].push(UP);
        break;

    case Sk8::FE::eAptInput_AptRStickDReleased:
        break;
    case Sk8::FE::eAptInput_AptRStickDown:
        break;
    case Sk8::FE::eAptInput_AptDDownReleased:
        break;
    case Sk8::FE::eAptInput_AptDDown:
        break;
    case Sk8::FE::eAptInput_AptDownReleased:
        break;
    case Sk8::FE::eAptInput_AptDown:
        mEasterEggActionQ[port].push(DN);
        break;

    case Sk8::FE::eAptInput_AptRStickLReleased:
        break;
    case Sk8::FE::eAptInput_AptRStickLeft:
        break;
    case Sk8::FE::eAptInput_AptDLeftReleased:
        break;
    case Sk8::FE::eAptInput_AptDLeft:
        break;
    case Sk8::FE::eAptInput_AptLeftReleased:
        break;
    case Sk8::FE::eAptInput_AptLeft:
        mEasterEggActionQ[port].push(LF);
        break;

    case Sk8::FE::eAptInput_AptRStickRReleased:
        break;
    case Sk8::FE::eAptInput_AptRStickRight:
        break;
    case Sk8::FE::eAptInput_AptDRightReleased:
        break;
    case Sk8::FE::eAptInput_AptDRight:
        break;
    case Sk8::FE::eAptInput_AptRightReleased:
        break;
    case Sk8::FE::eAptInput_AptRight:
        mEasterEggActionQ[port].push(RT);
        break;

    case Sk8::FE::eAptInput_AptRShift1Released:
        break;
    case Sk8::FE::eAptInput_AptRShift1:
        mEasterEggActionQ[port].push(R1);
        break;

    case Sk8::FE::eAptInput_AptRShift2Released:
        break;
    case Sk8::FE::eAptInput_AptRShift2:
        mEasterEggActionQ[port].push(R2);
        break;

    case Sk8::FE::eAptInput_AptLShift1Released:
        break;
    case Sk8::FE::eAptInput_AptLShift1:
        mEasterEggActionQ[port].push(L1);
        break;

    case Sk8::FE::eAptInput_AptLShift2Released:
        break;
    case Sk8::FE::eAptInput_AptLShift2:
        mEasterEggActionQ[port].push(L2);
        break;

    default:
        mEasterEggActionQ[port].push(XX);
        break;
    }
}

// 0x8385E580
/**
  \brief Unlocks an enabled, still locked easter egg: its item through the unlockables back end,
         and its title and message for the front end (IsTimeForUnlockMessage). Clears the buffer.
  \param eggIndex  Index in the easter egg table.
*/
void EasterEggsBackEnd::ActivateEasterEgg(int eggIndex)
{
    ClearButtons();

    if (!mEasterEggsTable[eggIndex].enabled)
        return;
    if (mEasterEggsTable[eggIndex].unlocked)
        return;

    mHaveUnlockMessage = true;
    mUnlockMessage = const_cast<char *>(mEasterEggsTable[eggIndex].unlockMessage);
    mUnlockTitle = const_cast<char *>(mEasterEggsTable[eggIndex].unlockTitle);
    mEasterEggsTable[eggIndex].unlocked = true;

    UnlockablesBackEnd *unlockBackEnd = (UnlockablesBackEnd *)BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES);
    unlockBackEnd->Unlock(mEasterEggsTable[eggIndex].unlockCategory, UnlockablesBackEnd::GetStringHash(mEasterEggsTable[eggIndex].unlockItem));
}

// 0x8385E6A8
/**
  \brief Moves the queued buttons of every port into the ring buffer. Once it holds a full
         sequence, the matching easter egg is activated (which clears the buffer); with no match
         the oldest button is dropped.
*/
void EasterEggsBackEnd::HandleJoy()
{
    if (!mButtonsEnabled)
        return;

    for (int port = 0; port < kEasterEggPortCount; port++)
    {
        while (!mEasterEggActionQ[port].empty())
        {
            eEasterEggButtons input = mEasterEggActionQ[port].front();
            if (mNumberOfCurrentButtons < kEasterEggSequenceLength)
            {
                unsigned int buttonBufferIndex = (mCurrentStartButton + mNumberOfCurrentButtons) % kEasterEggSequenceLength;
                mButtonBuffer[buttonBufferIndex] = input;
                mNumberOfCurrentButtons++;

                if (mNumberOfCurrentButtons == kEasterEggSequenceLength)
                {
                    bool found = false;
                    for (unsigned int egg = 0; egg < mNumberOfEasterEggs; egg++)
                    {
                        found = true;
                        for (unsigned int button = 0; button < kEasterEggSequenceLength; button++)
                        {
                            buttonBufferIndex = (mCurrentStartButton + button) % kEasterEggSequenceLength;
                            if (mEasterEggsTable[egg].buttons[button] != mButtonBuffer[buttonBufferIndex])
                            {
                                found = false;
                                break;
                            }
                        }

                        if (found)
                        {
                            ActivateEasterEgg(egg);
                            break;
                        }
                    }

                    if (!found)
                    {
                        mCurrentStartButton = (mCurrentStartButton + 1) % kEasterEggSequenceLength;
                        mNumberOfCurrentButtons--;
                    }
                }
            }

            mEasterEggActionQ[port].pop();
        }
    }
}

// 0x8385E910
void EasterEggsBackEnd::ClearButtons()
{
    mNumberOfCurrentButtons = 0;
}

// 0x8385E928
/**
  \brief Whether an easter egg is unlocked.
  \param egg            Easter egg item.
  \param checkGameMode  Count it only in the free skate modes (with or without a profile).
  \return               True when the egg is unlocked (and, with checkGameMode, in free skate).
*/
bool EasterEggsBackEnd::IsEasterEggUnlocked(eEasterEggsItem egg, bool checkGameMode)
{
    bool checkEggSetting = false;

    if (checkGameMode == true)
    {
        GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
        switch (gameBackEnd->GetGameMode())
        {
        case CommonBackEnd::GM_NoProfileFreeSkate:
        case CommonBackEnd::GM_ProfileFreeSkate:
            checkEggSetting = true;
            break;
        default:
            checkEggSetting = false;
            break;
        }
    }
    else
    {
        checkEggSetting = true;
    }

    if (checkEggSetting == true)
    {
        for (unsigned int i = 0; i < mNumberOfEasterEggs; i++)
        {
            if (mEasterEggsTable[i].item == egg)
                return mEasterEggsTable[i].unlocked;
        }
    }

    return false;
}

// 0x8385EA38
/**
  \brief Finds an easter egg in the table.
  \param item  Easter egg item.
  \return      Its index, or -1.
*/
int EasterEggsBackEnd::GetEasterEggIndex(eEasterEggsItem item) const
{
    for (unsigned int egg = 0; egg < mNumberOfEasterEggs; egg++)
    {
        if (mEasterEggsTable[egg].item == item)
            return egg;
    }

    return -1;
}

// 0x8385EAA8
/// Locks every easter egg again (a new profile has its own).
void EasterEggsBackEnd::ProfileChanged()
{
    for (unsigned int i = 0; i < mNumberOfEasterEggs; i++)
    {
        mEasterEggsTable[i].unlocked = false;
    }
}

} // namespace BE
} // namespace Sk8
