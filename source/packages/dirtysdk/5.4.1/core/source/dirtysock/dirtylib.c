// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock platform-independent library routines: the idle callback list, string hashing and
/// debug output helpers (verbosity-filtered printf, line wrapping and memory dumps).

#include "dirtydefs.h"
#include "dirtylib.h"
#include "platform/platform.h"

#include <ctype.h>
#include <stdarg.h>
#include <string.h>

/*** Variables ********************************************************************************/

//! replaceable log output (declared in platform/platform.h); starts out as NetPrintfCode
int (*_Platform_pLogPrintf)(const char *pFormat, ...) = NetPrintfCode;

//! idle task list
static struct
{
    void (*pProc)(void *pRef);
    void *pRef;
} _NetLib_IdleList[32];

//! number of installed idle task handlers
static int _NetLib_iIdleSize;

//! idle critical section (defined with the platform part of the library, dirtylibwin.c)
extern NetCritT *_NetLib_pIdleCrit;

/*** Public Functions *************************************************************************/

/**
  \brief Reset the idle function count.
*/
// 0x8320F950
void NetIdleReset(void)
{
    _NetLib_iIdleSize = 0;
}

/**
  \brief Add a function to the idle callback list. The functions are called whenever NetIdleCall()
         is called.
  \param pProc  Callback function.
  \param pRef   Function specific parameter.
*/
// 0x8320F980
void NetIdleAdd(void (*pProc)(void *), void *pRef)
{
    // make sure proc is valid
    if (pProc == NULL)
    {
        NetPrintfCode("dirtylib: attempt to add an invalid idle function\n");
        return;
    }

    // add item to list
    _NetLib_IdleList[_NetLib_iIdleSize].pProc = pProc;
    _NetLib_IdleList[_NetLib_iIdleSize].pRef = pRef;
    _NetLib_iIdleSize += 1;
}

/**
  \brief Remove a function from the idle callback list (the entry is only marked deleted here;
         NetIdleCall removes it from the list).
  \param pProc  Callback function.
  \param pRef   Function specific parameter.
*/
// 0x8320FA20
void NetIdleDel(void (*pProc)(void *), void *pRef)
{
    int iProc;

    // make sure proc is valid
    if (pProc == NULL)
    {
        NetPrintfCode("dirtylib: attempt to delete an invalid idle function\n");
        return;
    }

    // mark item as deleted
    for (iProc = 0; iProc < _NetLib_iIdleSize; ++iProc)
    {
        if ((_NetLib_IdleList[iProc].pProc == pProc) && (_NetLib_IdleList[iProc].pRef == pRef))
        {
            _NetLib_IdleList[iProc].pProc = NULL;
            _NetLib_IdleList[iProc].pRef = NULL;
            break;
        }
    }
}

/**
  \brief Make sure all idle calls have completed (waits for the idle critical section).
*/
// 0x8320FB20
void NetIdleDone(void)
{
    NetCritEnter(_NetLib_pIdleCrit);
    NetCritLeave(_NetLib_pIdleCrit);
}

/**
  \brief Call all of the functions in the idle list (skipped while another thread is calling them).
*/
// 0x8320FB60
void NetIdleCall(void)
{
    int iProc;

    // only do idle call if we have control
    if (NetCritTry(_NetLib_pIdleCrit))
    {
        // walk the table calling routines
        for (iProc = 0; iProc < _NetLib_iIdleSize; ++iProc)
        {
            // get pProc pointer
            void (*pProc)(void *pRef) = _NetLib_IdleList[iProc].pProc;
            void *pRef = _NetLib_IdleList[iProc].pRef;

            /* if pProc is deleted, handle removal here (this
               helps prevent corrupting table in race condition) */
            if (pProc == NULL)
            {
                // swap with final element
                _NetLib_IdleList[iProc].pProc = _NetLib_IdleList[_NetLib_iIdleSize-1].pProc;
                _NetLib_IdleList[iProc].pRef = _NetLib_IdleList[_NetLib_iIdleSize-1].pRef;
                _NetLib_IdleList[_NetLib_iIdleSize-1].pProc = NULL;
                _NetLib_IdleList[_NetLib_iIdleSize-1].pRef = NULL;

                // drop the item count
                _NetLib_iIdleSize -= 1;

                // restart the loop at new current element
                --iProc;
                continue;
            }
            // perform the idle call
            (*pProc)(pRef);
        }
        // done with critical section
        NetCritLeave(_NetLib_pIdleCrit);
    }
}

/**
  \brief Calculate a 32-bit hash of a string.
  \param pString  String to hash.
  \return         The hash.
*/
// 0x8320FD28
int NetHash(const char *pString)
{
    int iChar;
    int iHash;
    int iHigh;

    for (iChar = 0, iHash = 0; pString[iChar] != 0; ++iChar)
    {
        /* shift the hash left five bits and XOR the five bits shifted out back into the bottom
           (iHigh is signed: when bit 31 was set, the arithmetic shift also inverts bits 5 to 31),
           then mix in the character (sign-extended) */
        iHigh = iHash & 0xf8000000;
        iHash <<= 5;
        iHash ^= iHigh >> 27;
        iHash ^= pString[iChar];
    }
    return(iHash);
}

/**
  \brief Format text and print it if the verbosity level is above the check level.
  \param iVerbosityLevel  Current verbosity level.
  \param iCheckLevel      Level to check against.
  \param pFormat          Format string, followed by its arguments.
*/
// 0x8320FDE8
void NetPrintfVerboseCode(int iVerbosityLevel, int iCheckLevel, const char *pFormat, ...)
{
    va_list Args;
    char strText[1024];

    // this version formats the text before checking the level
    va_start(Args, pFormat);
    ds_vsnzprintf(strText, sizeof(strText), pFormat, Args);
    va_end(Args);

    if (iVerbosityLevel > iCheckLevel)
    {
        NetPrintfCode("%s", strText);
    }
}

/**
  \brief Print a string wrapped to a column width (lines break at the last whitespace, else at the
         last equal sign, within the width), each line indented by three spaces.
  \param pString   String to print.
  \param iWrapCol  Number of columns to wrap at.
*/
// 0x8320FE98
void NetPrintWrapCode(const char *pString, int iWrapCol)
{
    const char *pTemp, *pEnd, *pEqual, *pSpace;
    char strTemp[256] = "   ";
    unsigned int bDone;
    int iLen;

    // loop through whole string
    for (bDone = FALSE; bDone == FALSE; )
    {
        // scan forward, tracking whitespace, linefeeds, and equal signs
        for (pTemp=pString, pEnd=pTemp+iWrapCol, pSpace=NULL, pEqual=NULL; (pTemp < pEnd); pTemp++)
        {
            // remember most recent whitespace
            if ((*pTemp == ' ') || (*pTemp == '\t'))
            {
                pSpace = pTemp;
            }

            // remember most recent equal sign
            if (*pTemp == '=')
            {
                pEqual = pTemp;
            }

            // if eol or eos, break here
            if ((*pTemp == '\n') || (*pTemp == '\0'))
            {
                break;
            }
        }

        // scanned an entire line?
        if (pTemp == pEnd)
        {
            // see if we have whitespace to break on
            if (pSpace != NULL)
            {
                pTemp = pSpace;
            }
            // see if we have an equals to break on
            else if (pEqual != NULL)
            {
                pTemp = pEqual;
            }
        }

        // format string for output
        iLen = (int)(pTemp - pString + 1);
        strncpy(strTemp + 3, pString, iLen);
        if (*pTemp == '\0')
        {
            strTemp[iLen+2] = '\n';
            strTemp[iLen+3] = '\0';
            bDone = TRUE;
        }
        else if ((*pTemp != '\n') && (*pTemp != '\r'))
        {
            strTemp[iLen+3] = '\n';
            strTemp[iLen+4] = '\0';
        }
        else
        {
            strTemp[iLen+3] = '\0';
        }

        // print it out
        NetPrintfCode("%s", strTemp);

        // increment to next line
        pString += iLen;
    }
}

/**
  \brief Dump memory to debug output: 16 bytes per line in hex (grouped by four), followed by the
         same bytes as characters ('.' for unprintable ones).
  \param pMem    Memory to dump.
  \param iSize   Size of the memory block.
  \param pTitle  Title of the memory block.
*/
// 0x83210108
void NetPrintMemCode(const void *pMem, int iSize, const char *pTitle)
{
    static const char _hex[] = "0123456789ABCDEF";
    char strOutput[128];
    int iBytes, iOutput = 2;

    memset(strOutput, ' ', sizeof(strOutput)-1);
    strOutput[sizeof(strOutput)-1] = '\0';

    NetPrintfCode("dirtylib: dumping memory for object %s (%d bytes)\n", pTitle, iSize);

    for (iBytes = 0; iBytes < iSize; iBytes++, iOutput += 2)
    {
        unsigned char cByte = ((unsigned char *)pMem)[iBytes];
        strOutput[iOutput]   = _hex[cByte>>4];
        strOutput[iOutput+1] = _hex[cByte&0xf];
        strOutput[(iOutput/2)+40] = isprint(cByte) ? cByte : '.';
        if (iBytes > 0)
        {
            if (((iBytes+1) % 16) == 0)
            {
                strOutput[(iOutput/2)+40+1] = '\0';
                NetPrintfCode("%s\n", strOutput);
                memset(strOutput, ' ', sizeof(strOutput)-1);
                strOutput[sizeof(strOutput)-1] = '\0';
                iOutput = 0;
            }
            else if (((iBytes+1) % 4) == 0)
            {
                iOutput++;
            }
        }
    }

    if ((iBytes % 16) != 0)
    {
        strOutput[(iOutput/2)+40+1] = '\0';
        NetPrintfCode("%s\n", strOutput);
    }
}
