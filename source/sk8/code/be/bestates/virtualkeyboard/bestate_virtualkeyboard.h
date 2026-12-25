// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_VirtualKeyboard: back-end state of the on-screen (virtual) keyboard.

#ifndef BE_BESTATES_VIRTUALKEYBOARD_BESTATE_VIRTUALKEYBOARD_H
#define BE_BESTATES_VIRTUALKEYBOARD_BESTATE_VIRTUALKEYBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/virtualkeyboard/vkb_enums.h"
namespace Sk8 {

/// Back-end state of the virtual keyboard screen: holds the title, the message being typed, the key
/// rows of the current language and character mask, and the accept/cancel callbacks of its caller.
class BackEndState_VirtualKeyboard : public BackEndState
{
public:
    /// Character set the keyboard allows (e-mail address, plain text, Xbox 360 or PS3 file name, any).
    enum eVKBMask
    {
        eVKBMask_Email = 0,
        eVKBMask_Char = 1,
        eVKBMask_Xbox360File = 2,
        eVKBMask_PS3File = 3,
        eVKBMask_None = 4,
#if defined(SK8_ONLINE_ON)
        eVKBMask_OnlineName = 5,    ///< PC online: an online name (letters of either case, digits, spaces, - _ ')
        eVKBMask_Max = 6,
#else
        eVKBMask_Max = 5,
#endif
    };

    /// Direction of a highlight move.
    enum eVKBDir
    {
        eVKBDir_Up = 0,
        eVKBDir_Down = 1,
        eVKBDir_Left = 2,
        eVKBDir_Right = 3,
    };

    /// Allowed characters and enabled special keys of one eVKBMask.
    struct MaskInfo
    {
        BackEndState_VirtualKeyboard::eVKBMask mMaskId;
        char mChars[128];
        bool mbDefaultToCaps;
        bool mbSpace;
        bool mbCaps;
        bool mbSpecial;
    };

private:
    char mTitle[128];
    unsigned short mMessage[128];
    char mMessagePacked[128];
    void (*mAcceptCallback)(int, const char *);
    void (*mCancelCallback)();
    FE::eSk8FEPopup mEmptyStringPopup;
    int mRowIndex;
    int mColIndex;
    int mCursor;
    bool mIsCaps;
    bool mIsSpecial;
    bool mIsMultiLine;
    int mMaxLength;
    bool mHudOn;
    unsigned short *mKeys_U[5];
    unsigned short *mKeys_L[5];
    BackEndState_VirtualKeyboard::eVKBMask mMask;
    BackEndState_VirtualKeyboard::MaskInfo mMaskInfo[eVKBMask_Max];
    static unsigned short sRow_Standard_0[];
    static unsigned short sRow_English_1_U[];
    static unsigned short sRow_English_1_L[];
    static unsigned short sRow_English_2_U[];
    static unsigned short sRow_English_2_L[];
    static unsigned short sRow_English_3_U[];
    static unsigned short sRow_English_3_L[];
    static unsigned short sRow_German_1_U[];
    static unsigned short sRow_German_1_L[];
    static unsigned short sRow_German_2_U[];
    static unsigned short sRow_German_2_L[];
    static unsigned short sRow_German_3_U[];
    static unsigned short sRow_German_3_L[];
    static unsigned short sRow_French_1_U[];
    static unsigned short sRow_French_1_L[];
    static unsigned short sRow_French_2_U[];
    static unsigned short sRow_French_2_L[];
    static unsigned short sRow_French_3_U[];
    static unsigned short sRow_French_3_L[];
    static unsigned short sRow_Standard_4[];
    static unsigned short sRow_Special_0_U[];
    static unsigned short sRow_Special_1_U[];
    static unsigned short sRow_Special_2_U[];
    static unsigned short sRow_Special_3_U[];
    static unsigned short sRow_Special_0_L[];
    static unsigned short sRow_Special_1_L[];
    static unsigned short sRow_Special_2_L[];
    static unsigned short sRow_Special_3_L[];

public:
    BackEndState_VirtualKeyboard();

    // 0x838ED628
    virtual ~BackEndState_VirtualKeyboard()
    {
    }

    // 0x838ED5A0
    virtual void Initialise()
    {
    }

    // 0x838ED5A8
    virtual void Shutdown()
    {
    }

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    void ReceiveChar(int keyCode, bool capsOn);

    // 0x838ED5B0
    virtual void OnIntroDone()
    {
        SingletonHolder<StateManagerBackEnd,DynamicMemorySingletonTypeTraits<StateManagerBackEnd>>::Get().UnlockInput();
    }

    virtual void OnOutroDone();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void SetData(const char *title, const char *message, void (*acceptCallback)(int, const char *), void (*cancelCallback)(), BackEndState_VirtualKeyboard::eVKBMask mask, int maxLength, FE::eSk8FEPopup emptyStringPopup);

    // 0x83834BD0
    const char *GetTitle() const
    {
        return mTitle;
    }

    const char *GetMessage() const;

    char GetKeyChar(int row, int col) const;

    BackEndState_VirtualKeyboard::eVKBMask GetMask() const;

    // 0x83834BE0
    int GetRowIndex() const
    {
        return mRowIndex;
    }

    // 0x83834C00
    int GetColIndex() const
    {
        return mColIndex;
    }

    // 0x83834BF0
    int GetCursorPosition() const
    {
        return mCursor;
    }

    bool IsCapsEnabled() const;

    bool IsSpaceEnabled() const;

    bool IsSpecialEnabled() const;

    bool IsKeyEnabled(int row, int col) const;

    bool IsMultiLine() const;

    // 0x83834BB0
    void (*GetAcceptCallback() const)(int, const char *)
    {
        return mAcceptCallback;
    }

    // 0x83834BC0
    void (*GetCancelCallback() const)()
    {
        return mCancelCallback;
    }

private:
    void Setup();

    void SetupKeys();

    void UpdateHighlight(BackEndState_VirtualKeyboard::eVKBDir dir);

    void Append(unsigned short str);

    void Space();

    void Backspace();

    void Caps();

    void Special();

    void Enter();

    void Escape();

    bool IsValidChar(unsigned short chr) const;
};

} // namespace Sk8

#endif // BE_BESTATES_VIRTUALKEYBOARD_BESTATE_VIRTUALKEYBOARD_H
