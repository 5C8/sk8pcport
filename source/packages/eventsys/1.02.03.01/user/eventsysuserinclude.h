// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's EventSys user configuration: EventSys prints through EventSysPrint.

#ifndef USER_EVENTSYSUSERINCLUDE_H
#define USER_EVENTSYSUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/print.h"

#include <stdarg.h>
#include <stdio.h>

namespace Sk8 {

/// Prints a printf-style message on the "EventSys" channel. (The body sits on its original
/// lines: XCORE_PRINT reports line 36.)
// 0x827A6710
inline void EventSysPrint(const char *formatMessage, ...)
{
    char message[2048];
    va_list args;

    // Formatted here; XCORE_PRINT gets the finished text as its format.
    va_start(args, formatMessage);

    vsprintf(message, formatMessage, args);

    va_end(args);


    XCORE_PRINT("EventSys", message);
}

} // namespace Sk8

#endif // USER_EVENTSYSUSERINCLUDE_H
