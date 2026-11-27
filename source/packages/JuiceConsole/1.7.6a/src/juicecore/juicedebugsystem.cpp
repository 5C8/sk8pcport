// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DebugSystem: Juice's debug output (per platform), fatal message warnings and debugger breaks.

#include "juicecore/juicedebugsystem.h"

#include "error/juiceerrormanager.h"
#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"

#include <stdarg.h>
#include <stdio.h>
#include <xtl.h>

namespace Juice {

/**
  \brief The PS3 output: prints a formatted message to stdout while printing is enabled.

  The argument list is passed to printf itself (not vprintf), so on this platform the format's
  arguments are not printed correctly; nothing on Xenon calls it.

  \param format  printf-style format, followed by its arguments.
*/
// 0x83712B18
void DebugSystem::Ps3Print(const char *format, ...)
{
    if (gIsPrintEnabled)
    {
        va_list arglist;

        va_start(arglist, format);
        printf(format, arglist);
        va_end(arglist);
    }
}

/**
  \brief Reports a message Juice cannot handle and shuts Juice off.

  The warning is logged as a failed assert (condition "false") through JuiceHook::AssertLog; then
  the server is told that the console is shutting Juice off (SYSTEM_FATAL_SHUTOFF) and Juice is
  disabled.

  \param line     Source line of the report.
  \param func     Function of the report.
  \param file     Source file of the report.
  \param message  The message (Command) that could not be handled.
  \param warning  printf-style text with one %d for message.
*/
// 0x83712B88
void DebugSystem::WarningOnMsg(const int line, const char *func, const char *file, int message, const char *warning)
{
    char buff[1000];

    sprintf(buff, warning, message);
    JuiceHook::Instance()->AssertLog(line, func, file, "false", buff);

    cJuiceCom *const juicy = JuiceHook::Instance()->GetJuiceCom();
    juicy->NewMsg(SYSTEM_FATAL_SHUTOFF);
    juicy->PutInt(1);
    juicy->EndMsg();
    juicy->Send();

    JuiceHook::Instance()->DisableJuice();
}

/**
  \brief The Windows/Xenon output: formats a message and sends it to the debugger output while
         printing is enabled.
  \param format  printf-style format, followed by its arguments (at most 4095 characters
                 formatted).
*/
// 0x83712C60
void DebugSystem::WinPrint(const char *format, ...)
{
    if (gIsPrintEnabled)
    {
        char tempstr[4096];
        va_list arglist;

        va_start(arglist, format);
        vsprintf(tempstr, format, arglist);
        va_end(arglist);
        OutputDebugStringA(tempstr);
    }
}

/**
  \brief The debug simulator output: prints nothing in this build.
  \param format  printf-style format, followed by its arguments.
*/
// 0x83712CE0
void DebugSystem::DebugSimPrint(const char *format, ...)
{
}

/**
  \brief Breaks into the debugger.
*/
// 0x83712D08
void DebugSystem::Break()
{
    DebugBreak();
}

} // namespace Juice
