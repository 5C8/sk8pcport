// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::EventLogCmdTranslator: the "EventLog" Apt command translator, which gives the online event log
/// screen the HUD manager's event count and its entries (text and state).

#include "eventlogcmdtranslator.h"

#include "aptvaluefactory.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the HUD manager and its online event log).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

AptNativeFunction *EventLogCmdTranslator::psMethod_GetNumEntries;
AptNativeFunction *EventLogCmdTranslator::psMethod_GetLogEntries;

// 0x83807E10
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void EventLogCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumEntries);
    APT_REGISTER_METHOD(GetLogEntries);
}

// 0x83807E98
/**
  \brief The number of events in the online event log.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *EventLogCmdTranslator::sMethod_GetNumEntries(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(SK8_ONLINE(Sk8Online::ChatLogCount)(TheFrontEndManager::Instance().GetHudManager().GetNumOnlineEvents()));   // PC: the chat prompt
}

// 0x83807ED0
/**
  \brief The entries of the online event log.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of 10 values: for each of the 5 events its text (string), then its state
                  (integer eEventLogState).
*/
AptValue *EventLogCmdTranslator::sMethod_GetLogEntries(AptValue *pThis, int nParams)
{
    const int size = 10;
    AptValue *detailsArray[size];

    OnlineEventLog &log = TheFrontEndManager::Instance().GetHudManager().GetOnlineEventLog();

    for (int i = 0; i < size / 2; ++i)
    {
        const char *text = log.GetEvent(i);
        int state = log.GetEventState(i);
        SK8_ONLINE(Sk8Online::ChatLogEntry(log, i, text, state);)   // PC: the open chat prompt is the log's newest line
        detailsArray[i * 2] = AptValueFactory::CreateString(text);
        detailsArray[i * 2 + 1] = AptValueFactory::CreateInteger(state);
    }

    return AptValueFactory::CreateArray(size, detailsArray);
}

} // namespace FE
} // namespace Sk8
