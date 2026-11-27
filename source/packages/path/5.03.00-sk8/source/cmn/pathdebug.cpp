// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Debugging: the debug channels, the abort, print and log messages (through the game's functions on
/// the real-time interface), and the .nam file that names a map's events, parts and defines.

#include "pathi.h"
#include "path/ipathtoreal.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// How PATHI_SetDebuggingChannels changes the channels (names reconstructed).
enum
{
    kPathChannelsClear = 0,     ///< turn the given channels off
    kPathChannelsAdd = 1,       ///< turn the given channels on
    kPathChannelsSet = 2        ///< enable exactly the given channels
};

/// The kinds of names in a .nam file (PATHI_findnamstring; names reconstructed).
enum
{
    kPathNamEvent = 0,
    kPathNamPart = 1,
    kPathNamDefine = 2
};

/// PATHI_findnamstring's result when the current project has no .nam file.
enum
{
    kPathNoNamFile = 0xDEADBABE
};

/**
  \brief Turns debug channels (kPathDebug* bits) on or off.
  \param mode      kPathChannelsClear, kPathChannelsAdd or kPathChannelsSet; other values change nothing.
  \param channels  The channels.
*/
// 0x8374D900
void PATHI_SetDebuggingChannels(int mode, int channels)
{
    switch (mode)
    {
        case kPathChannelsClear:
            Path::debugchannels &= ~channels;
            break;
        case kPathChannelsAdd:
            Path::debugchannels |= channels;
            break;
        case kPathChannelsSet:
            Path::debugchannels = channels;
            break;
    }
}

/**
  \brief Returns the enabled debug channels.
*/
// 0x8374D948
int PATHI_GetDebuggingChannels()
{
    return Path::debugchannels;
}

/**
  \brief Reports a fatal error: formats the message, adds the file and line an assert recorded, and
         passes it to the game's abort function; without a real-time interface prints it and exits.
  \param format  printf format of the message, or NULL.
*/
// 0x8374D958
void PATHI_abortmessage(char *format, ...)
{
    char msgbuf[512];
    char abortbuf[512];
    va_list val;

    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);
    else
        msgbuf[0] = '\0';
    va_end(val);

    if (Path::IPathToReal::assertfilename != NULL && Path::IPathToReal::assertfileline != 0)
    {
        sprintf(abortbuf, "%sFILE %s LINE %d\n", msgbuf, Path::IPathToReal::assertfilename, Path::IPathToReal::assertfileline);
        Path::IPathToReal::assertfilename = NULL;
        Path::IPathToReal::assertfileline = 0;
    }
    else
    {
        sprintf(abortbuf, "%s", msgbuf);
    }

    if (Path::IPathToReal::realimp != NULL)
    {
        Path::IPathToReal::realimp->AbortMessage(abortbuf);
    }
    else
    {
        printf("\n******** PATHFINDER LIBRARY ABORTED ********\n %s\n", abortbuf);
        exit(0);
    }
}

/**
  \brief Prints a debug message: formats it, adds the file and line an assert recorded, and passes it
         to the game's log function (with the code "PF_mg") or debug print function; without a
         real-time interface prints it.
  \param format  printf format of the message, or NULL.
*/
// 0x8374DA58
void PATHI_printf(char *format, ...)
{
    char assertbuf[512];
    char msgbuf[512];
    va_list val;

    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);
    else
        msgbuf[0] = '\0';
    va_end(val);

    if (Path::IPathToReal::assertfilename != NULL && Path::IPathToReal::assertfileline != 0)
    {
        sprintf(assertbuf, "%sFILE %s LINE %d\n", msgbuf, Path::IPathToReal::assertfilename, Path::IPathToReal::assertfileline);
        Path::IPathToReal::assertfilename = NULL;
        Path::IPathToReal::assertfileline = 0;
    }
    else
    {
        sprintf(assertbuf, "%s", msgbuf);
    }

    if (Path::IPathToReal::realimp != NULL)
        Path::IPathToReal::realimp->LogMessage(assertbuf, "PF_mg");
    else if (assertbuf[0] != '\0')
        printf("%s", assertbuf);
}

/**
  \brief Writes a log message to the game's log function (or debug print function).
  \param format  printf format of the message, or NULL.
*/
// 0x8374DB90
void PATHI_logf(char *format, ...)
{
    char msgbuf[512];
    va_list val;

    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);
    else
        msgbuf[0] = '\0';
    va_end(val);

    if (Path::IPathToReal::realimp != NULL)
        Path::IPathToReal::realimp->LogMessage(msgbuf, NULL);
}

/**
  \brief Attaches a .nam file to the loaded project of a map: finds its events, parts and defines
         sections ("numevents N" and so on, each followed by N lines).
  \param pmap      The map the project was loaded from.
  \param pnamfile  The .nam file's text.
  \return          0 if a project of the map was found, kPathErrorNoTrack if not, kPathErrorLocked if
                   the lock failed.
*/
// 0x8375A750
int PATH_addnamfile(char *pmap, char *pnamfile)
{
    if (!PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        return kPathErrorLocked;

    int result = kPathErrorNoTrack;

    for (int project = 0; project < kPathMaxProjects; ++project)
    {
        if (!PATHI_switchproject((unsigned char)project, -1) || (char *)Path::pfstate->pmap != pmap)
            continue;

        Path::pfstate->pnamfile = pnamfile;
        result = 0;

        char *parts = PATHI_readnamsection(pnamfile, "events", &Path::pfstate->namevents);
        Path::pfstate->nameventoffset = 0;
        char *defines = PATHI_readnamsection(parts, "parts", &Path::pfstate->namparts);
        Path::pfstate->nampartoffset = parts - pnamfile;
        char *end = PATHI_readnamsection(defines, "defines", &Path::pfstate->namdefines);
        Path::pfstate->namdefineoffset = defines - pnamfile;
        Path::pfstate->namend = end - pnamfile;
    }

    PATHI_unlock();
    return result;
}

/**
  \brief Reads the count line of a .nam file section ("num<typestr> <count>") and skips its lines.
  \param p        Start of the section.
  \param typestr  The section's name.
  \param count    Receives the count.
  \return         The start of the next section, or p if it does not start with the count line.
*/
// 0x83751CA8
char *PATHI_readnamsection(char *p, char *typestr, int *count)
{
    char scanstr[40];

    sprintf(scanstr, "num%s %s", typestr, "%d");
    if (sscanf(p, scanstr, count) > 0)
    {
        p = PATHI_nexttextline(p);
        for (int line = 0; line < *count; ++line)
            p = PATHI_nexttextline(p);
    }

    return p;
}

/**
  \brief Skips to the start of the next line of a text.
  \param p  A position in a line.
  \return   The first character after the line's end of line characters.
*/
// 0x8374DC48
char *PATHI_nexttextline(char *p)
{
    while (*p != '\n' && *p != '\r')
        ++p;
    while (*p == '\n' || *p == '\r')
        ++p;
    return p;
}

/**
  \brief Looks up the name of an event, part or define in the current project's .nam file.
  \param outstr  Receives the name.
  \param kind    kPathNamEvent, kPathNamPart or kPathNamDefine.
  \param value   The event ID (events also match on its low 24 bits), part or define value.
  \return        0 if found, kPathErrorInvalid if not, kPathNoNamFile without a .nam file.
*/
// 0x8374DC98
int PATHI_findnamstring(char *outstr, int kind, int value)
{
    PATHFINDERSTATE *state = Path::pfstate;
    if (state->pnamfile == NULL)
        return kPathNoNamFile;

    char *p = state->pnamfile;
    char scanstr[32] = "%s";
    char namstr[256] = "";
    int count = 0;
    int intval;

    // Each section's lines: "name:ID" for events, "name= value" for parts, "name value" (hex) for defines.
    switch (kind)
    {
        case kPathNamEvent:
            p += state->nameventoffset;
            count = state->namevents;
            sprintf(scanstr, "%s", "%[^:]:%d");
            break;
        case kPathNamPart:
            p += state->nampartoffset;
            count = state->namparts;
            sprintf(scanstr, "%s", "%[^=]= %d");
            break;
        case kPathNamDefine:
            p += state->namdefineoffset;
            count = state->namdefines;
            sprintf(scanstr, "%s", "%[^ ] %X");
            break;
    }

    // Skip the section's count line.
    p = PATHI_nexttextline(p);

    while (count != 0)
    {
        --count;
        if (sscanf(p, scanstr, namstr, &intval) == 2)
        {
            bool found = value == intval;
            if (!found && kind == kPathNamEvent)
                found = ((intval ^ value) & 0xFFFFFF) == 0;
            if (found)
            {
                strcpy(outstr, namstr);
                return 0;
            }
        }

        p = PATHI_nexttextline(p);
    }

    return kPathErrorInvalid;
}
