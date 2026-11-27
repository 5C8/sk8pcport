// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH library abort: formats the abort message and hands it to the game, or saves the event log and exits.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; local names
/// from the Skate 2 PDB, spch 3.21.00).

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "Spchlib.h"

/**
  \brief Aborts the library: the message (printf format), with the file and line set by the caller when it set
         them, goes to the game's abort hook; without one the event log is saved and the program exits.
  \param format  printf format of the message, or NULL.
*/
// 0x831B4E10
void SPCHDBG_abortmessage(char *format, ...)
{
    char message[512];
    char abortbuf[512];
    va_list val;

    if (format)
    {
        va_start(val, format);
        vsprintf(message, format, val);
    }
    else
    {
        message[0] = 0;
    }

    if (gAbortFile && gAbortLine)
    {
        sprintf(abortbuf, "%sFILE %s LINE %d\n", message, gAbortFile, gAbortLine);
    }
    else
    {
        sprintf(abortbuf, "%s", message);
    }

    if (gExtVecs.spchAbortMessage)
    {
        gExtVecs.spchAbortMessage(abortbuf);
    }
    else
    {
        SPCH_SaveEvlog();
        printf("\n******** SPCH LIBRARY ABORTED ********\n %s\n", abortbuf);
        exit(0);
    }
}
