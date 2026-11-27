// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::VirtualKeyboardCmdTranslator: the "VirtualKeyboard" Apt command translator (on-screen keyboard screen).

#ifndef FE_GLOBALCMDTRANS_VIRTUALKEYBOARDCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_VIRTUALKEYBOARDCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash virtual keyboard screen calls for its title, message, key labels, highlight and
/// cursor, the enabled keys of the current character mask, and to accept or cancel the input.
class VirtualKeyboardCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_OnEnterPressed;
    static AptNativeFunction *psMethod_PopState;
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetMessage;
    static AptNativeFunction *psMethod_GetKeyChar;
    static AptNativeFunction *psMethod_GetRowIndex;
    static AptNativeFunction *psMethod_GetColIndex;
    static AptNativeFunction *psMethod_GetCursorPos;
    static AptNativeFunction *psMethod_GetMaxColumns;
    static AptNativeFunction *psMethod_GetMaxRows;
    static AptNativeFunction *psMethod_IsCapsEnabled;
    static AptNativeFunction *psMethod_IsSpecialEnabled;
    static AptNativeFunction *psMethod_IsSpaceEnabled;
    static AptNativeFunction *psMethod_IsKeyEnabled;
    static AptNativeFunction *psMethod_IsMultiLine;

    VirtualKeyboardCmdTranslator()
    : AptBaseCmdTranslator("VirtualKeyboard")
    {
    }

    virtual ~VirtualKeyboardCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_OnEnterPressed(AptValue *pThis, int nParams);

    static AptValue *sMethod_PopState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMessage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetKeyChar(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRowIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetColIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCursorPos(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxColumns(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxRows(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsCapsEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSpecialEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsSpaceEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsKeyEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsMultiLine(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_VIRTUALKEYBOARDCMDTRANSLATOR_H
