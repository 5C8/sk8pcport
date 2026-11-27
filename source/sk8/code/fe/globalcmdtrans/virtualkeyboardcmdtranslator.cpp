// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::VirtualKeyboardCmdTranslator: the "VirtualKeyboard" Apt command translator, which gives the on-screen
/// keyboard screen its title, message, key characters, highlight and cursor, and passes accept/cancel back to the
/// caller of the virtual keyboard back-end state.

#include "virtualkeyboardcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/virtualkeyboard/bestate_virtualkeyboard.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the virtual keyboard state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

enum
{
    // (The grid sizes are FE::VKB_NUM_COLS / VKB_NUM_ROWS, from vkb_enums.h.)

    kVKBKeyCaps = 1,      ///< Character code GetKeyChar gives for the caps-lock key.
};

AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_OnEnterPressed;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_PopState;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetTitle;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetMessage;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetKeyChar;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetRowIndex;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetCursorPos;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetColIndex;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetMaxColumns;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_GetMaxRows;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_IsCapsEnabled;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_IsSpecialEnabled;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_IsSpaceEnabled;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_IsMultiLine;
AptNativeFunction *VirtualKeyboardCmdTranslator::psMethod_IsKeyEnabled;

// 0x837C34B0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void VirtualKeyboardCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(OnEnterPressed);
    APT_REGISTER_METHOD(PopState);
    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetMessage);
    APT_REGISTER_METHOD(GetKeyChar);
    APT_REGISTER_METHOD(GetRowIndex);
    APT_REGISTER_METHOD(GetColIndex);
    APT_REGISTER_METHOD(GetCursorPos);
    APT_REGISTER_METHOD(GetMaxColumns);
    APT_REGISTER_METHOD(GetMaxRows);
    APT_REGISTER_METHOD(IsCapsEnabled);
    APT_REGISTER_METHOD(IsSpecialEnabled);
    APT_REGISTER_METHOD(IsSpaceEnabled);
    APT_REGISTER_METHOD(IsKeyEnabled);
    APT_REGISTER_METHOD(IsMultiLine);
}

// 0x837C37E0
/**
  \brief Closes the keyboard and hands the typed text to the caller's accept callback.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the screen id, param 1 the typed text.
  \return         Undefined.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_OnEnterPressed(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();

    int screenId = GetIntParam(0);
    eastl::basic_string<char, eastl::allocator> buffer(GetStringParam(1));

    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    void (*callback)(int, const char *) = be_vkb->GetAcceptCallback();

    if (callback != NULL)
        callback(screenId, buffer.c_str());

    return AptValueFactory::CreateUndefined();
}

// 0x837C3888
/**
  \brief Closes the keyboard and calls the caller's cancel callback.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_PopState(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();

    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    void (*callback)() = be_vkb->GetCancelCallback();

    if (callback != NULL)
        callback();

    return AptValueFactory::CreateUndefined();
}

// 0x837C38F0
/**
  \brief The keyboard's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateString(be_vkb->GetTitle());
}

// 0x837C3930
/**
  \brief The message typed so far.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The message as a string.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetMessage(AptValue *pThis, int nParams)
{
    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateString(be_vkb->GetMessage());
}

// 0x837C3970
/**
  \brief The label of one key: a localization id for the special keys, else "#" and the key's character.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the row, param 1 the column.
  \return         The label as a string, or undefined for a key without a character.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetKeyChar(AptValue *pThis, int nParams)
{
    int row = GetIntParam(0);
    int col = GetIntParam(1);

    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    char key = be_vkb->GetKeyChar(row, col);

    if (key == '\b')
    {
        return AptValueFactory::CreateString("ID_KEYBOARD_BACKSPACE");
    }
    else if (key == ' ')
    {
        return AptValueFactory::CreateString("ID_KEYBOARD_SPACE");
    }
    else if (key == kVKBKeyCaps)
    {
        return AptValueFactory::CreateString("ID_KEYBOARD_CAPS");
    }
    else if (key == '\n')
    {
        return AptValueFactory::CreateString("ID_KEYBOARD_ENTER");
    }
    else if (key == '\0')
    {
        return AptValueFactory::CreateUndefined();
    }

    // A plain character key: the '#' prefix tells the screen the text is literal, not a localization id.
    char buf[3];
    buf[0] = '#';
    buf[1] = key;
    buf[2] = '\0';

    return AptValueFactory::CreateString(buf);
}

// 0x837C3A88
/**
  \brief The row of the highlighted key.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The row index as an integer.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetRowIndex(AptValue *pThis, int nParams)
{
    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateInteger(be_vkb->GetRowIndex());
}

// 0x837C3AC8
/**
  \brief The cursor position in the message.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cursor position as an integer.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetCursorPos(AptValue *pThis, int nParams)
{
    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateInteger(be_vkb->GetCursorPosition());
}

// 0x837C3B08
/**
  \brief The column of the highlighted key.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The column index as an integer.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetColIndex(AptValue *pThis, int nParams)
{
    BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateInteger(be_vkb->GetColIndex());
}

// 0x837C3B48
/**
  \brief The number of keys per row.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The column count as an integer.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetMaxColumns(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(VKB_NUM_COLS);
}

// 0x837C3B78
/**
  \brief The number of key rows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The row count as an integer.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_GetMaxRows(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(VKB_NUM_ROWS);
}

// 0x837C3BA8
/**
  \brief Whether caps lock is on.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_IsCapsEnabled(AptValue *pThis, int nParams)
{
    const BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateBoolean(be_vkb->IsCapsEnabled());
}

// 0x837C3BE8
/**
  \brief Whether the special-character keys are shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_IsSpecialEnabled(AptValue *pThis, int nParams)
{
    const BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateBoolean(be_vkb->IsSpecialEnabled());
}

// 0x837C3C28
/**
  \brief Whether the space key is allowed by the current character mask.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_IsSpaceEnabled(AptValue *pThis, int nParams)
{
    const BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateBoolean(be_vkb->IsSpaceEnabled());
}

// 0x837C3C68
/**
  \brief Whether the message may span several lines.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_IsMultiLine(AptValue *pThis, int nParams)
{
    const BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateBoolean(be_vkb->IsMultiLine());
}

// 0x837C3CA8
/**
  \brief Whether one key can be pressed under the current character mask.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the row, param 1 the column.
  \return         The result as a boolean.
*/
AptValue *VirtualKeyboardCmdTranslator::sMethod_IsKeyEnabled(AptValue *pThis, int nParams)
{
    int row = GetIntParam(0);
    int col = GetIntParam(1);

    const BackEndState_VirtualKeyboard *be_vkb = static_cast<BackEndState_VirtualKeyboard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_VirtualKeyboard));
    return AptValueFactory::CreateBoolean(be_vkb->IsKeyEnabled(row, col));
}

} // namespace FE
} // namespace Sk8
