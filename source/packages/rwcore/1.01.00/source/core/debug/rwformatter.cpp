// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Formatter class implementation: the default formatter of debug messages.

#include "rw/core/debug/formatter.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/debug/channel.h"

#include <string.h>
#include <stdio.h>
#include <time.h>

// internal helper function: appends s and a comma separator to buffer
// 0x833BBCC0
#line 13
static void AddStringToBuffer(char *buffer, const char *s)
{
    strcat(buffer, s);
    strcat(buffer, ",");
}

namespace rw {
namespace core {
namespace debug {

/**
  \brief printf style formatting: the parts of the message the channel's print options ask for
  (name, file, line, date, time, each followed by a comma), then the formatted message and, if asked
  for, a newline.
  \param buffer destination of formatted string
  \param bufLen max size of formatted string
  \param channel printopts to use in formatting
  \param format printf style format string
  \param args variable length argument list
  \return true.
*/
// 0x833BBD30
#line 34
bool Formatter::Format(char *buffer, unsigned int bufLen, Channel *channel, const char *format, va_list args)
{
    const unsigned int TEMPBUFSIZE = 32;
    PrintOpts opts = channel->GetPrintOpts();
    bool haveInfo = channel->HaveInfo();

    *buffer = '\0';

    // check for formatting options
    if(opts.mName)
        AddStringToBuffer(buffer, channel->GetName());

    if(haveInfo && opts.mFile)
        AddStringToBuffer(buffer, channel->GetFileName());

    if(haveInfo && opts.mLine)
    {
        char lineNo[TEMPBUFSIZE];
        _snprintf(lineNo, TEMPBUFSIZE, "%d", channel->GetLine());
        AddStringToBuffer(buffer, lineNo);
    }

    if(opts.mDate)
    {
        char tmpBuf[TEMPBUFSIZE];
        _strdate(tmpBuf);
        AddStringToBuffer(buffer, tmpBuf);
    }

    if(opts.mTime)
    {
        char tmpBuf[TEMPBUFSIZE];
        _strtime(tmpBuf);
        AddStringToBuffer(buffer, tmpBuf);
    }

    size_t len = strlen(buffer);
    vsnprintf(buffer+len, bufLen-len, format, args);

    if (opts.mNewLine)
        strcat(buffer, "\n");

    return true;
}

} // namespace debug
} // namespace core
} // namespace rw
