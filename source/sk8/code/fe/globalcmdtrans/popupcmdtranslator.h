// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::PopupCmdTranslator: the "Popup" Apt command translator (texts and options of the open popup).

#ifndef FE_GLOBALCMDTRANS_POPUPCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_POPUPCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash popup screens call for the open popup's title, description and options,
/// whether it can be cancelled, its default selection, and the teleporter popup's texts.
class PopupCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetDescription;
    static AptNativeFunction *psMethod_GetNumOptions;
    static AptNativeFunction *psMethod_GetOption;
    static AptNativeFunction *psMethod_IsPopupCancelable;
    static AptNativeFunction *psMethod_GetDefaultSelection;
    static AptNativeFunction *psMethod_GetTeleporterPopupTitle;
    static AptNativeFunction *psMethod_GetTeleporterPopupDescription;

    PopupCmdTranslator()
    : AptBaseCmdTranslator("Popup")
    {
    }

    virtual ~PopupCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsPopupCancelable(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDefaultSelection(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTeleporterPopupTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTeleporterPopupDescription(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_POPUPCMDTRANSLATOR_H
