// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MessengerCmdTranslator: the "messenger" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_MESSENGERCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_MESSENGERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the messenger (friends list) screen: list entries, buddy info, expanding entries and the
/// menu of actions on the selected entry.
class MessengerCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_NotifyMenuButtonPress;
    static AptNativeFunction *psMethod_NotifyListSelectChange;
    static AptNativeFunction *psMethod_NotifyMenuSelectChange;
    static AptNativeFunction *psMethod_GetNumListEntries;
    static AptNativeFunction *psMethod_GetBuddyInfo;
    static AptNativeFunction *psMethod_ToggleExpand;
    static AptNativeFunction *psMethod_NotifyScreenOpen;
    static AptNativeFunction *psMethod_NotifyScreenClosed;
    static AptNativeFunction *psMethod_GetMenuItems;
    static AptNativeFunction *psMethod_NotifyMenuOpenState;

    MessengerCmdTranslator()
    : AptBaseCmdTranslator("messenger")
    {
    }

    virtual ~MessengerCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_NotifyMenuButtonPress(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyListSelectChange(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyMenuSelectChange(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumListEntries(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetBuddyInfo(AptValue *pThis, int nParams);

    static AptValue *sMethod_ToggleExpand(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyScreenOpen(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyScreenClosed(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMenuItems(AptValue *pThis, int nParams);

    static AptValue *sMethod_NotifyMenuOpenState(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_MESSENGERCMDTRANSLATOR_H
