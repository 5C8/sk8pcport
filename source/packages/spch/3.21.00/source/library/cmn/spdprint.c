// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH debug print: formats a message and hands it to the game's print vector, or prints it.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; local names
/// from the Skate 2 PDB, spch 3.21.00).

#include <stdarg.h>
#include <stdio.h>

#include "Spchlib.h"

/**
  \brief Prints a message (printf format) through the game's print vector, or with printf without one.
  \param format  printf format of the message, or NULL for an empty one.
*/
// 0x831B8278
void SPCHDBG_print(char *format, ...)
{
    char msgbuf[512];
    va_list val;

    if (format)
    {
        va_start(val, format);
        vsprintf(msgbuf, format, val);
    }
    else
    {
        msgbuf[0] = 0;
    }

    if (gExtVecs.spchPrint)
    {
        gExtVecs.spchPrint(msgbuf);
    }
    else
    {
        printf("%s", msgbuf);
    }
}
