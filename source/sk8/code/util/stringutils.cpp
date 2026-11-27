// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::StringUtils: printf-style output into a buffer that advances with each call.

#include "stringutils.h"

#include "rw/core/stdc/string.h"

#include <stdarg.h>

namespace Sk8 {
namespace StringUtils {

/**
  \brief Formats fmt and its arguments at outString (vsnprintf style, at most outStringMaxLength
         characters with the terminator), then advances outString past the text and shortens
         outStringMaxLength by the same count, so the next call appends.
  \param outString           The write position; advanced.
  \param outStringMaxLength  The space left at outString; reduced.
  \param fmt                 The printf format.
  \return                    The count of characters written: 0 on a format error, at most
                             outStringMaxLength - 1 when the text was truncated.
*/
// 0x830A4040
unsigned int SequentialStringOutput(char *&outString, unsigned int &outStringMaxLength, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int formatted = rw::core::stdc::Vsnprintf(outString, outStringMaxLength, fmt, args);
    va_end(args);

    unsigned int written = 0;
    if (formatted >= 0)
    {
        written = formatted;
        if (written >= outStringMaxLength)
            written = outStringMaxLength - 1;
    }

    outString += written;
    outStringMaxLength -= written;
    return written;
}

} // namespace StringUtils
} // namespace Sk8
