// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::debug::Print, the debug output of the rwmovie library.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary.

#include "rwmovie/private/debug.h"
#include <stdarg.h>
#include <stdio.h>

namespace rw {
namespace movie {
namespace debug {

/**
  \brief Formats a message and prints it with a "RwMovie - " prefix.
  \param format  printf format of the message (NULL prints the prefix alone).
*/
// 0x839D4A90
void Print(const char *format, ...)
{
    char buffer[512];
    va_list args;

    va_start(args, format);
    if (format != NULL)
        vsprintf(buffer, format, args);
    else
        buffer[0] = '\0';
    va_end(args);

    printf("RwMovie - %s", buffer);
}

} // namespace debug
} // namespace movie
} // namespace rw
