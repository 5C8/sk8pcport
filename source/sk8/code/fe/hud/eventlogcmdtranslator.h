// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::EventLogCmdTranslator: the "EventLog" Apt command translator.

#ifndef FE_HUD_EVENTLOGCMDTRANSLATOR_H
#define FE_HUD_EVENTLOGCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the online event log HUD: number of entries and the entries themselves.
class EventLogCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumEntries;
    static AptNativeFunction *psMethod_GetLogEntries;

    EventLogCmdTranslator()
    : AptBaseCmdTranslator("EventLog")
    {
    }

    virtual ~EventLogCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumEntries(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLogEntries(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_EVENTLOGCMDTRANSLATOR_H
