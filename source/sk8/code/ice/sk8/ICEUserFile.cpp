// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE::User file and text output functions the game provides to the ICE library (files open on the d: drive).

#include "iceuserfile.h"

#include "scaffold/util/fixfilepath.h"   // FIXFOPEN_PATH (PC port)
#include "xcore/impl/assert.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace ICE {
namespace User {

/// Size of the FilePrintf line buffer.
static const int FILE_PRINTF_BUFF = 128;

/**
  \brief Opens a file on the d: drive.
  \param filename  File name, relative to d:\.
  \param flags     fopen mode.
  \return          The file, NULL on failure.
*/
// 0x82A68EC0
#line 17
_iobuf *FileOpen(const char *filename, const char *flags)
{
    char pathname[256] = "";

    XCORE_ASSERT(strlen(filename)+4 < sizeof(pathname));
    strcat(pathname, "d:\\");
    strcat(pathname, filename);
    return fopen(FIXFOPEN_PATH(pathname), flags);
}

/**
  \brief Closes a file opened with FileOpen.
  \param f  The file.
*/
// 0x82A68FF8
void FileClose(_iobuf *f)
{
    fclose(f);
}

/**
  \brief Formats a line into a buffer of FILE_PRINTF_BUFF characters and writes it to a file.
  \param f    The file.
  \param fmt  printf format.
  \return     Number of characters formatted.
*/
// 0x82A69000
#line 32
int FilePrintf(_iobuf *f, const char *fmt, ...)
{
    char buf[FILE_PRINTF_BUFF];
    va_list argList;
    va_start(argList, fmt);
    int n_printed = vsprintf(buf, fmt, argList);
    va_end(argList);

    XCORE_ASSERT(n_printed <= ICE::User::FILE_PRINTF_BUFF);
    // The formatted line is passed as the format string, as the binary does.
    fprintf(f, buf);
    return n_printed;
}

/**
  \brief Prints text to the debug output.
  \param fmt  printf format.
*/
// 0x82A690C0
void Print(const char *fmt, ...)
{
    // The binary calls printf with fmt alone; the arguments are not forwarded.
    printf(fmt);
}

/**
  \brief Formats text into a buffer.
  \param buf  Receives the text.
  \param fmt  printf format.
*/
// 0x82A69110
void StringPrintf(char *buf, const char *fmt, ...)
{
    va_list argList;
    va_start(argList, fmt);
    vsprintf(buf, fmt, argList);
    va_end(argList);
}

/**
  \brief Formats text into a buffer from an argument list.
  \param buf      Receives the text.
  \param fmt      printf format.
  \param argList  The arguments (a va_list).
*/
// 0x82A69170
void StringPrintfArg(char *buf, const char *fmt, char *argList)
{
    vsprintf(buf, fmt, argList);
}

} // namespace User
} // namespace ICE
