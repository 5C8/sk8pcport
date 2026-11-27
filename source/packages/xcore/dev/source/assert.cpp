// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore assertion support: the assert callback, failure reports and assert message formatting.

#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

#include <stdarg.h>
#include <stdio.h>

namespace xcore {

void *xAssertCallbackData = NULL;
void (*xAssertCallback)(void *data, const char *header, const char *msg, const char *file, int line) = NULL;

/**
  \brief Sets the function FailAssert calls after it has printed a failure.
  \param callback  The callback (NULL: none).
  \param data      First argument of every call.
*/
// 0x839102C8
void SetAssertCallback(void (*callback)(void *, const char *, const char *, const char *, int), void *data)
{
    xAssertCallbackData = data;
    xAssertCallback = callback;
}

/**
  \brief Prints a failed assertion, flushes the print manager and calls the assert callback.
  \param msg   The asserted expression, or the formatted message.
  \param file  Source file of the assert.
  \param line  Line of the assert.
*/
// 0x839102E0
// (#line: the shipped file has this function on line 21, the print on line 23.)
#line 20
void FailAssert(const char *msg, const char *file, int line)
{

    XCORE_SPAM("%s(%d) : Assertion '%s' failed.\n", file, line, msg);
    // Inlined across files (the binary loads print.cpp's spPrintManager directly).
#if defined(SK8_PC)
    // PC: an assert in a dynamic initializer runs before main's UseDefaultPrintManager (the
    // game's static FastString "DANGERZONE!" in physicsskeleton.cpp asserts on '!').
    if (GetPrintManager() != NULL)
#endif
    GetPrintManager()->Flush();

    if (xAssertCallback != NULL)
        xAssertCallback(xAssertCallbackData, "Assertion Failed", msg, file, line);
}

/**
  \brief Formats an assert message into a static 2048-character buffer.
  \param format  printf-style format, followed by its arguments.
  \return        The buffer, which the next call overwrites.
*/
// 0x83910388
const char *FmtAssertMessage(const char *format, ...)
{
    static char buf[2048];

    va_list args;
    va_start(args, format);
    vsprintf(buf, format, args);
    va_end(args);
    return buf;
}

} // namespace xcore
