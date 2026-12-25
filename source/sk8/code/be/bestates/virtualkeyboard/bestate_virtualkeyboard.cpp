// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_VirtualKeyboard: the on-screen keyboard used to type names and messages with the pad.

#include "bestate_virtualkeyboard.h"

#include "be/bestates/main/bestate_mainmenu.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "fe/localize/languagemanager.h"

namespace Sk8 {

// Key codes with a meaning of their own in the key rows (other keys are the UCS-2 character they type); the
// names are reconstructions.
enum
{
    kVKBKey_None = 0,           ///< No key at this position.
    kVKBKey_Caps = 1,           ///< Caps lock.
    kVKBKey_Backspace = '\b',
    kVKBKey_Enter = '\n',
    kVKBKey_Escape = 0x1B,      ///< Typed escape (ReceiveChar): ignored (PC: cancels).
    kVKBKey_Space = ' ',
    kVKBMaxMessageLength = 128  ///< Characters of mMessage / mMessagePacked.
};

// The key rows of each layout: row 0 digits, rows 1-3 letters (English QWERTY, German QWERTZ, French AZERTY)
// with caps lock, row 4 backspace, space and enter; the special rows hold accented letters and punctuation
// (Special_0_U has 0xC2, 0xC4 where Special_0_L has 0xE4, 0xE2: swapped in the shipped data).
unsigned short BackEndState_VirtualKeyboard::sRow_Standard_0[FE::VKB_NUM_COLS] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0' };
unsigned short BackEndState_VirtualKeyboard::sRow_English_1_U[FE::VKB_NUM_COLS] = { 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P' };
unsigned short BackEndState_VirtualKeyboard::sRow_English_1_L[FE::VKB_NUM_COLS] = { 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p' };
unsigned short BackEndState_VirtualKeyboard::sRow_English_2_U[FE::VKB_NUM_COLS] = { 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L' };
unsigned short BackEndState_VirtualKeyboard::sRow_English_2_L[FE::VKB_NUM_COLS] = { 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l' };
unsigned short BackEndState_VirtualKeyboard::sRow_English_3_U[FE::VKB_NUM_COLS] = { 'Z', 'X', 'C', 'V', 'B', 'N', 'M', kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_English_3_L[FE::VKB_NUM_COLS] = { 'z', 'x', 'c', 'v', 'b', 'n', 'm', kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_German_1_U[FE::VKB_NUM_COLS] = { 'Q', 'W', 'E', 'R', 'T', 'Z', 'U', 'I', 'O', 'P' };
unsigned short BackEndState_VirtualKeyboard::sRow_German_1_L[FE::VKB_NUM_COLS] = { 'q', 'w', 'e', 'r', 't', 'z', 'u', 'i', 'o', 'p' };
unsigned short BackEndState_VirtualKeyboard::sRow_German_2_U[FE::VKB_NUM_COLS] = { 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L' };
unsigned short BackEndState_VirtualKeyboard::sRow_German_2_L[FE::VKB_NUM_COLS] = { 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l' };
unsigned short BackEndState_VirtualKeyboard::sRow_German_3_U[FE::VKB_NUM_COLS] = { 'Y', 'X', 'C', 'V', 'B', 'N', 'M', kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_German_3_L[FE::VKB_NUM_COLS] = { 'y', 'x', 'c', 'v', 'b', 'n', 'm', kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_French_1_U[FE::VKB_NUM_COLS] = { 'A', 'Z', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P' };
unsigned short BackEndState_VirtualKeyboard::sRow_French_1_L[FE::VKB_NUM_COLS] = { 'a', 'z', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p' };
unsigned short BackEndState_VirtualKeyboard::sRow_French_2_U[FE::VKB_NUM_COLS] = { 'Q', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'M' };
unsigned short BackEndState_VirtualKeyboard::sRow_French_2_L[FE::VKB_NUM_COLS] = { 'q', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'm' };
unsigned short BackEndState_VirtualKeyboard::sRow_French_3_U[FE::VKB_NUM_COLS] = { 'W', 'X', 'C', 'V', 'B', 'N', kVKBKey_None, kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_French_3_L[FE::VKB_NUM_COLS] = { 'w', 'x', 'c', 'v', 'b', 'n', kVKBKey_None, kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_Standard_4[FE::VKB_NUM_COLS] = { kVKBKey_Backspace, kVKBKey_None, kVKBKey_None, kVKBKey_Space, kVKBKey_None, kVKBKey_None, kVKBKey_Enter, kVKBKey_None, kVKBKey_None, kVKBKey_None };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_0_U[FE::VKB_NUM_COLS] = { 0xC1, 0xC0, 0xC2, 0xC4, 0xC6, 0xC7, 0xC9, 0xC8, 0xCB, 0xCA };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_1_U[FE::VKB_NUM_COLS] = { 0xCD, 0xCC, 0xCF, 0xCE, 0xD1, 0xD3, 0xD2, 0xD6, 0xD4, 0x152 };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_2_U[FE::VKB_NUM_COLS] = { 0xDA, 0xD9, 0xDC, 0xDB, 0xDF, ';', '(', ')', 0xA1, 0xBF };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_3_U[FE::VKB_NUM_COLS] = { ':', '<', '>', '?', ',', '.', '!', kVKBKey_Caps };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_0_L[FE::VKB_NUM_COLS] = { 0xE1, 0xE0, 0xE4, 0xE2, 0xE6, 0xE7, 0xE9, 0xE8, 0xEB, 0xEA };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_1_L[FE::VKB_NUM_COLS] = { 0xED, 0xEC, 0xEF, 0xEE, 0xF1, 0xF3, 0xF2, 0xF6, 0xF4, 0x153 };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_2_L[FE::VKB_NUM_COLS] = { 0xFA, 0xF9, 0xFC, 0xFB, 0xDF, ';', '(', ')', 0xA1, 0xBF };
unsigned short BackEndState_VirtualKeyboard::sRow_Special_3_L[FE::VKB_NUM_COLS] = { ':', '<', '>', '?', ',', '.', '!', kVKBKey_Caps };

// The character masks other than eVKBMask_None: id, allowed characters, caps by default, space/caps/special
// keys enabled.
#define SK8_VKB_MASK_LIST(X) \
    X(eVKBMask_Email, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz01234567890@.-_", false, false, true, false) \
    X(eVKBMask_Char, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz", false, true, true, false) \
    X(eVKBMask_Xbox360File, "ABCDEFGHIJKLMNOPQRSTUVWXYZ01234567890", true, true, false, false) \
    X(eVKBMask_PS3File, "ABCDEFGHIJKLMNOPQRSTUVWXYZ01234567890", true, false, false, false)

#line 17
// 0x838A82F0
BackEndState_VirtualKeyboard::BackEndState_VirtualKeyboard() : mAcceptCallback(NULL), mCancelCallback(NULL)
{
    mMaxLength = kVKBMaxMessageLength;
    mMask = eVKBMask_None;
    mMessage[0] = 0;
    mTitle[0] = 0;
    mMessagePacked[0] = 0;
    mEmptyStringPopup = FE::eSk8FEPopup_Unknown;
    mIsCaps = false;
    mIsSpecial = false;
    mIsMultiLine = true;
    mHudOn = false;

    // Fill mMaskInfo in eVKBMask order.
    int i = 0;
#define VKB_ADD_MASK(maskId, chars, defaultToCaps, space, caps, special) \
    mMaskInfo[i].mMaskId = maskId; \
    rw::core::stdc::Snprintf(mMaskInfo[i].mChars, sizeof(mMaskInfo[i].mChars), "%s", chars); \
    mMaskInfo[i].mbDefaultToCaps = defaultToCaps; \
    mMaskInfo[i].mbSpace = space; \
    mMaskInfo[i].mbCaps = caps; \
    mMaskInfo[i].mbSpecial = special; \
    i++;
    SK8_VKB_MASK_LIST(VKB_ADD_MASK)
#undef VKB_ADD_MASK
#undef SK8_VKB_MASK_LIST
    // Anything goes: every key enabled.
    mMaskInfo[i].mMaskId = eVKBMask_None;
    rw::core::stdc::Snprintf(mMaskInfo[i].mChars, sizeof(mMaskInfo[i].mChars), "%s", "");
    mMaskInfo[i].mbDefaultToCaps = false;
    mMaskInfo[i].mbSpace = true;
    mMaskInfo[i].mbCaps = true;
    mMaskInfo[i++].mbSpecial = true;
#if defined(SK8_ONLINE_ON)
    // PC online (port/online/game/name.cpp): an online name, in either case (the caps key and a PC keyboard's case work).
    mMaskInfo[i].mMaskId = eVKBMask_OnlineName;
    rw::core::stdc::Snprintf(mMaskInfo[i].mChars, sizeof(mMaskInfo[i].mChars), "%s",
                             "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'");
    mMaskInfo[i].mbDefaultToCaps = false;
    mMaskInfo[i].mbSpace = true;
    mMaskInfo[i].mbCaps = true;
    mMaskInfo[i++].mbSpecial = false;
#endif

    XCORE_ASSERT(i == eVKBMask_Max);

    Setup();
}
/// Locks input until the screen is in, hides the HUD while typing and lets the main menu refresh its profile.
// 0x838A87C8
void BackEndState_VirtualKeyboard::OnEnter()
{
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    be.LockInput();
    OpenScreen(FE::eSk8FEScreenState_VirtualKeyboard, NULL);


    mHudOn = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().IsVisible();
    if (mHudOn)
    {
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().Show(false);
    }

    Setup();

    if (be.IsStateInStack(FE::eSk8HUDState_MainMenu))
    {
        BackEndState_MainMenu *be_mm = (BackEndState_MainMenu *)be.GetBackEndState(FE::eSk8HUDState_MainMenu);
        be_mm->ProfileChanged();
    }
}

// 0x838A8888
void BackEndState_VirtualKeyboard::OnLeave()
{
    CloseScreen(false);







}
/// Gives the HUD back if it was shown and unlocks input.
// 0x838A88C8
void BackEndState_VirtualKeyboard::OnOutroDone()
{
    if (mHudOn)
    {
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetHudManager().Show(true);
    }
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get().UnlockInput();
}

// 0x838A8918
bool BackEndState_VirtualKeyboard::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptPrevious:
        {
            Escape();
        }
        break;

    case FE::eAptInput_AptNext:
        {
            if (mKeys_U[mRowIndex][mColIndex] == kVKBKey_Enter)
            {
                Enter();
            }
            else if (mKeys_U[mRowIndex][mColIndex] == kVKBKey_Backspace)
            {
                Backspace();
            }
            else if (mKeys_U[mRowIndex][mColIndex] == kVKBKey_Caps)
            {
                Caps();
            }
            else if (mKeys_U[mRowIndex][mColIndex] == kVKBKey_Space)
            {
                Space();
            }
            else if (mKeys_U[mRowIndex][mColIndex] == kVKBKey_None)
            {
                break;
            }


            else if (mIsCaps)
                Append(mKeys_U[mRowIndex][mColIndex]);
            else
                Append(mKeys_L[mRowIndex][mColIndex]);
        }

        break;

    case FE::eAptInput_AptUp:
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_SCROLLUP);
            UpdateHighlight(eVKBDir_Up);
        }
        break;
    case FE::eAptInput_AptDown:
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_SCROLLDOWN);
            UpdateHighlight(eVKBDir_Down);
        }
        break;
    case FE::eAptInput_AptLeft:
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_SCROLLDOWN);
            UpdateHighlight(eVKBDir_Left);
        }
        break;
    case FE::eAptInput_AptRight:
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_SIDEKICK_SCROLLUP);
            UpdateHighlight(eVKBDir_Right);
        }
        break;
    case FE::eAptInput_AptRShift3:
        {
            Special();
        }
        break;
    case FE::eAptInput_AptStart:
        {
            Enter();
        }
        break;
    case FE::eAptInput_AptMisc:
        {
            Backspace();
        }
        break;
    case FE::eAptInput_AptOption:
        {
            Space();
        }
        break;
    }

    return false;
}

// 0x838A8BF0
void BackEndState_VirtualKeyboard::OnUpdate(unsigned int dT)
{
}

// 0x838A8C00
void BackEndState_VirtualKeyboard::ReceiveChar(int keyCode, bool capsOn)
{
    if (keyCode > 0)
    {
        switch (keyCode)
        {
        case kVKBKey_Enter:
            {
                Enter();
            }
            break;
        case kVKBKey_Backspace:
            {
                Backspace();
            }
            break;
        case kVKBKey_Space:
            {
                Space();
            }
            break;
        case kVKBKey_Escape:
#if defined(SK8_PC)
            Escape();   // PC: Esc cancels like the pad's B (the console build ignores a typed escape)
#endif

            break;

        default:
            {
                Append((unsigned short)keyCode);
            }
            break;
        }


        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
    }

    if (capsOn != mIsCaps)
    {
        Caps();
    }
}

// 0x838A8D48
void BackEndState_VirtualKeyboard::SetData(const char *title, const char *message, void (*onAcceptCallback)(int, const char *), void (*onCancelCallback)(), BackEndState_VirtualKeyboard::eVKBMask mask, int msgLength, FE::eSk8FEPopup emptyStringPopup)
{
    rw::core::stdc::Snprintf(mTitle, sizeof(mTitle), "%s", title);
    mEmptyStringPopup = emptyStringPopup;

    EA::Localizer::LocalizerManager::PackedToUCS2(mMessage, kVKBMaxMessageLength, message);


    EA::Localizer::LocalizerManager::UCS2ToPacked(mMessagePacked, kVKBMaxMessageLength, mMessage);

    mAcceptCallback = onAcceptCallback;
    mCancelCallback = onCancelCallback;
    mMask = mask;
    if (msgLength < kVKBMaxMessageLength)
    {
        mMaxLength = msgLength;
    }
    else
    {
        mMaxLength = kVKBMaxMessageLength;
    }

    // Only free text may span several lines.

    if (mMask == eVKBMask_None)
        mIsMultiLine = true;
    else
        mIsMultiLine = false;
}
/// The character on key (row, col) of the current case, packed.
// 0x838A8E50
char BackEndState_VirtualKeyboard::GetKeyChar(int row, int col) const
{
    XCORE_ASSERT(row >= 0 && row < (int)Sk8::FE::VKB_NUM_ROWS);
    XCORE_ASSERT(col >= 0 && col < (int)Sk8::FE::VKB_NUM_COLS);

    char keyChar;

    if (mIsCaps)
    {
        EA::Localizer::LocalizerManager::UCS2ToPacked(&keyChar, 1, &mKeys_U[row][col]);
        return keyChar;
    }
    else
    {
        EA::Localizer::LocalizerManager::UCS2ToPacked(&keyChar, 1, &mKeys_L[row][col]);
        return keyChar;
    }
}
/// Back to the first key, in the mask's default case, with the cursor after the message.
// 0x838A8F58
void BackEndState_VirtualKeyboard::Setup()
{
    mIsSpecial = false;
    mIsCaps = mMaskInfo[mMask].mbDefaultToCaps;
    mRowIndex = 0;
    mColIndex = 0;
    SetupKeys();


    mCursor = EA::Localizer::LocalizerManager::StringLength(mMessage);
}

// 0x838A8FE0
void BackEndState_VirtualKeyboard::SetupKeys()
{

    if (mIsSpecial)
    {
        mKeys_U[0] = sRow_Special_0_U;
        mKeys_L[0] = sRow_Special_0_L;
        mKeys_L[1] = sRow_Special_1_L;
        mKeys_U[1] = sRow_Special_1_U;
        mKeys_L[2] = sRow_Special_2_L;
        mKeys_U[2] = sRow_Special_2_U;
        mKeys_L[3] = sRow_Special_3_L;
        mKeys_U[3] = sRow_Special_3_U;
        mKeys_L[4] = sRow_Standard_4;
        mKeys_U[4] = sRow_Standard_4;
    }
    else if (FE::LanguageManager::GetCurrentLanguage() == FE::LanguageManager::eLANGUAGE_FRENCH)
    {
        mKeys_U[0] = sRow_Standard_0;
        mKeys_L[0] = sRow_Standard_0;
        mKeys_L[1] = sRow_French_1_L;
        mKeys_U[1] = sRow_French_1_U;
        mKeys_L[2] = sRow_French_2_L;
        mKeys_U[2] = sRow_French_2_U;
        mKeys_L[3] = sRow_French_3_L;
        mKeys_U[3] = sRow_French_3_U;
        mKeys_L[4] = sRow_Standard_4;
        mKeys_U[4] = sRow_Standard_4;
    }
    else if (FE::LanguageManager::GetCurrentLanguage() == FE::LanguageManager::eLANGUAGE_GERMAN)
    {
        mKeys_U[0] = sRow_Standard_0;
        mKeys_L[0] = sRow_Standard_0;
        mKeys_L[1] = sRow_German_1_L;
        mKeys_U[1] = sRow_German_1_U;
        mKeys_L[2] = sRow_German_2_L;
        mKeys_U[2] = sRow_German_2_U;
        mKeys_L[3] = sRow_German_3_L;
        mKeys_U[3] = sRow_German_3_U;
        mKeys_L[4] = sRow_Standard_4;
        mKeys_U[4] = sRow_Standard_4;
    }
    else
    {
        mKeys_U[0] = sRow_Standard_0;
        mKeys_L[0] = sRow_Standard_0;
        mKeys_L[1] = sRow_English_1_L;
        mKeys_U[1] = sRow_English_1_U;
        mKeys_L[2] = sRow_English_2_L;
        mKeys_U[2] = sRow_English_2_U;
        mKeys_L[3] = sRow_English_3_L;
        mKeys_U[3] = sRow_English_3_U;
        mKeys_L[4] = sRow_Standard_4;
        mKeys_U[4] = sRow_Standard_4;
    }

    unsigned short key;


    if (mIsCaps)
        key = mKeys_U[mRowIndex][mColIndex];
    else
        key = mKeys_L[mRowIndex][mColIndex];

    if (key == kVKBKey_None)
        UpdateHighlight(eVKBDir_Right);
}

// 0x838A9338
void BackEndState_VirtualKeyboard::Append(unsigned short str)
{

    if (!mMaskInfo[mMask].mbCaps)
    {
        unsigned short ucs2Char[2];
        ucs2Char[0] = str;
        ucs2Char[1] = 0;
        char correctCase[2];
        char packedChar[2];
        EA::Localizer::LocalizerManager::UCS2ToPacked(packedChar, 2, ucs2Char);

        if (mMaskInfo[mMask].mbDefaultToCaps)
        {

            rw::core::stdc::StringToUpperCase(correctCase, packedChar);
        }
        else
        {

            rw::core::stdc::StringToLowerCase(correctCase, packedChar);
        }
        EA::Localizer::LocalizerManager::PackedToUCS2(ucs2Char, 2, correctCase);
        str = ucs2Char[0];
    }

    if ((int)EA::Localizer::LocalizerManager::StringLength(mMessage) < mMaxLength - 1 && IsValidChar(str))
    {
        mMessage[mCursor] = str;
        if (mCursor + 1 < kVKBMaxMessageLength)
            mMessage[mCursor + 1] = 0;
        mCursor++;
        EA::Localizer::LocalizerManager::UCS2ToPacked(mMessagePacked, kVKBMaxMessageLength, mMessage);

        FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_SELECTLETTER);


        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
    }
    else
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_CAC_ERROR);
    }
}
/// Types a space if the message has room and the mask allows spaces.
// 0x838A94E0
void BackEndState_VirtualKeyboard::Space()
{
    if ((int)EA::Localizer::LocalizerManager::StringLength(mMessage) < mMaxLength - 1 && mMaskInfo[mMask].mbSpace)
    {
        mMessage[mCursor] = kVKBKey_Space;
        if (mCursor + 1 < kVKBMaxMessageLength)
            mMessage[mCursor + 1] = 0;
        mCursor++;
        EA::Localizer::LocalizerManager::UCS2ToPacked(mMessagePacked, kVKBMaxMessageLength, mMessage);
        FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_SELECTLETTER);


        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
    }
}
/// Deletes the character before the cursor.
// 0x838A95E8
void BackEndState_VirtualKeyboard::Backspace()
{
    if ((int)EA::Localizer::LocalizerManager::StringLength(mMessage) > 0)
    {
        mMessage[mCursor - 1] = 0;
        mCursor--;
        EA::Localizer::LocalizerManager::UCS2ToPacked(mMessagePacked, kVKBMaxMessageLength, mMessage);
        FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_SELECTLETTER);


        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
    }
}
/// Toggles caps lock when the mask has a caps key.
// 0x838A9690
void BackEndState_VirtualKeyboard::Caps()
{
    if (mMaskInfo[mMask].mbCaps)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_CAPS);
        mIsCaps = !mIsCaps;


        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 0);
    }
}
/// Toggles the special (accented) rows when the mask has a special key.
// 0x838A9718
void BackEndState_VirtualKeyboard::Special()
{
    if (mMaskInfo[mMask].mbSpecial)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_CAPS);
        mIsSpecial = !mIsSpecial;


        SetupKeys();
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 0);
    }
}

// 0x838A97A8
void BackEndState_VirtualKeyboard::Enter()
{
    if (mMessagePacked[0] == '\0')
    {
        if (mEmptyStringPopup != FE::eSk8FEPopup_Unknown)
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().OpenPopup(mEmptyStringPopup);

        FE::GlobalFEPlaySound(FE::FE_SOUND_REPLAY_MARKER_IN);
    }
    else
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_ADVANCE);

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get().LockInput();
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get().PopState();

        if (mAcceptCallback != NULL)
        {
            mAcceptCallback(mScreenId, mMessagePacked);
        }
    }
}
/// Cancels: closes the keyboard and calls the cancel callback.
// 0x838A9860
void BackEndState_VirtualKeyboard::Escape()
{
    FE::GlobalFEPlaySound(FE::FE_SOUND_KEYBOARD_BACK);

    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get().LockInput();
    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();

    if (mCancelCallback != NULL)
    {
        mCancelCallback();
    }
}
/// Whether the mask allows chr (compared packed against the mask's character list).
// 0x838A98C0
bool BackEndState_VirtualKeyboard::IsValidChar(unsigned short chr) const
{

    if (mMask == eVKBMask_None)
        return true;

    unsigned short ucs2Char[2];
    ucs2Char[0] = chr;
    ucs2Char[1] = 0;
    char packedChar[2];


    int len = rw::core::stdc::StringLength(mMaskInfo[mMask].mChars);
    for (int i = 0; i < len; i++)
    {
        EA::Localizer::LocalizerManager::UCS2ToPacked(packedChar, 2, ucs2Char);
        if (packedChar[0] == mMaskInfo[mMask].mChars[i])
            return true;
    }

    return false;
}

// 0x838A99A8
const char *BackEndState_VirtualKeyboard::GetMessage() const
{
    return mMessagePacked;
}

// 0x838A99B8
void BackEndState_VirtualKeyboard::UpdateHighlight(BackEndState_VirtualKeyboard::eVKBDir dir)
{
    for (;;)
    {
        switch (dir)
        {
        case eVKBDir_Up:
            mRowIndex--;
            break;
        case eVKBDir_Down:
            mRowIndex++;
            break;
        case eVKBDir_Left:
            mColIndex--;
            break;
        case eVKBDir_Right:
            mColIndex++;
            break;
        }

        if (mRowIndex < 0)
            mRowIndex = FE::VKB_NUM_ROWS - 1;

        if (mRowIndex >= (int)FE::VKB_NUM_ROWS)
            mRowIndex = 0;

        if (mColIndex < 0)
            mColIndex = FE::VKB_NUM_COLS - 1;

        if (mColIndex >= (int)FE::VKB_NUM_COLS)
            mColIndex = 0;


        if (dir == eVKBDir_Up || dir == eVKBDir_Down)
        {
            if (mRowIndex == (int)FE::VKB_NUM_ROWS - 1)
            {
                if (mColIndex < 3)
                    mColIndex = 0;
                else if (mColIndex < 6)
                    mColIndex = 3;
                else
                    mColIndex = 6;
            }
        }

        unsigned short key;

        if (mIsCaps)
            key = mKeys_U[mRowIndex][mColIndex];
        else
            key = mKeys_L[mRowIndex][mColIndex];

        if (key != kVKBKey_None && IsKeyEnabled(mRowIndex, mColIndex))
            break;

        // Keep moving, sideways once a vertical move hit an empty or disabled key.
        if (dir == eVKBDir_Down)
        {
            dir = eVKBDir_Left;
        }
        else if (dir == eVKBDir_Up)
        {
            dir = eVKBDir_Right;
        }
    }


    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 1);
}

// 0x838A9C50
bool BackEndState_VirtualKeyboard::IsCapsEnabled() const
{
    XCORE_ASSERT(mMask >= 0 && mMask <= eVKBMask_Max);
    return mMaskInfo[mMask].mbCaps;
}
// 0x838A9CC8
bool BackEndState_VirtualKeyboard::IsSpaceEnabled() const
{
    XCORE_ASSERT(mMask >= 0 && mMask <= eVKBMask_Max);
    return mMaskInfo[mMask].mbSpace;
}
// 0x838A9D40
bool BackEndState_VirtualKeyboard::IsSpecialEnabled() const
{
    XCORE_ASSERT(mMask >= 0 && mMask <= eVKBMask_Max);
    return mMaskInfo[mMask].mbSpecial;
}
// 0x838A9DB8
bool BackEndState_VirtualKeyboard::IsMultiLine() const
{
    return mIsMultiLine;
}
// 0x838A9DC8
bool BackEndState_VirtualKeyboard::IsKeyEnabled(int row, int col) const
{
    unsigned short key;
    if (mIsCaps)
        key = mKeys_U[row][col];
    else
        key = mKeys_L[row][col];

    if (key == kVKBKey_Caps && !IsCapsEnabled())
    {
        return false;
    }
    else if (key == kVKBKey_Space && !IsSpaceEnabled())
    {
        return false;
    }


    return true;
}

} // namespace Sk8
