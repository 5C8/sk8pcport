// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock platform string functions: always-terminated versions of the standard C formatting,
/// copy and concatenate functions, and case-insensitive compare and search.

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "platform.h"

/*** Public Functions *************************************************************************/

/**
  \brief Replacement for vsnprintf that always includes a terminator at the end of the string.
  \param pBuffer  Output buffer.
  \param iLength  Size of output buffer.
  \param pFormat  Format string.
  \param Args     Variable argument list.
  \return         Number of characters formatted; 0 (and an empty string) if the output did not fit.
*/
// 0x8320EAD8
int ds_vsnzprintf(char *pBuffer, int iLength, const char *pFormat, va_list Args)
{
    int iResult;

    // reserve room for the terminator
    if (--iLength < 0)
    {
        return(0);
    }

    // format the text; an overflow (a count beyond the buffer, or -1 from the Microsoft CRT) leaves an empty string
    iResult = vsnprintf(pBuffer, iLength, pFormat, Args);
    if (iResult > iLength)
    {
        iResult = 0;
    }
    else if (iResult < 0)
    {
        iResult = 0;
    }

    // terminate the string
    pBuffer[iResult] = '\0';
    return(iResult);
}

/**
  \brief Replacement for snprintf that always includes a terminator at the end of the string.
  \param pBuffer  Output buffer.
  \param iLength  Size of output buffer.
  \param pFormat  Format string.
  \return         Number of characters formatted; 0 (and an empty string) if the output did not fit.
*/
// 0x8320EB98
int ds_snzprintf(char *pBuffer, int iLength, const char *pFormat, ...)
{
    int iResult;
    va_list args;

    // reserve room for the terminator
    if (--iLength < 0)
    {
        return(0);
    }

    // format the text; an overflow (a count beyond the buffer, or -1 from the Microsoft CRT) leaves an empty string
    va_start(args, pFormat);
    iResult = vsnprintf(pBuffer, iLength, pFormat, args);
    va_end(args);
    if (iResult > iLength)
    {
        iResult = 0;
    }
    else if (iResult < 0)
    {
        iResult = 0;
    }

    // terminate the string
    pBuffer[iResult] = '\0';
    return(iResult);
}

/**
  \brief Case insensitive substring search.
  \param pHaystack  String to search in.
  \param pNeedle    String to search for.
  \return           Pointer to the first match in pHaystack, or NULL.
*/
// 0x8320ECA0
char *ds_stristr(const char *pHaystack, const char *pNeedle)
{
    int iFirst;
    int iIndex;
    char *pMatch = NULL;

    // make sure strings are valid
    if ((pHaystack != NULL) && (*pHaystack != 0) && (pNeedle != NULL) && (*pNeedle != 0))
    {
        iFirst = tolower((unsigned char)*pNeedle);
        for (; *pHaystack != 0; ++pHaystack)
        {
            // small optimization on first character search
            if (tolower((unsigned char)*pHaystack) == iFirst)
            {
                for (iIndex = 1;; ++iIndex)
                {
                    if (pNeedle[iIndex] == 0)
                    {
                        // found: point the search at an empty string to end it (the outer loop's
                        // increment moves past its terminator onto the zero padding that follows)
                        pMatch = (char *)pHaystack;
                        pHaystack = "";
                        break;
                    }
                    if (pHaystack[iIndex] == 0)
                    {
                        break;
                    }
                    if (tolower((unsigned char)pHaystack[iIndex]) != tolower((unsigned char)pNeedle[iIndex]))
                    {
                        break;
                    }
                }
            }
        }
    }
    return(pMatch);
}

/**
  \brief Case insensitive string compare.
  \param pString1  See stricmp.
  \param pString2  See stricmp.
  \return          See stricmp.
*/
// 0x8320EE18
int ds_stricmp(const char *pString1, const char *pString2)
{
    int r;
    char c1, c2;

    do {
        c1 = *pString1++;
        if ((c1 >= 'A') && (c1 <= 'Z'))
            c1 ^= 32;
        c2 = *pString2++;
        if ((c2 >= 'A') && (c2 <= 'Z'))
            c2 ^= 32;
        r = c1-c2;
    } while ((c1 != 0) && (r == 0));

    return(r);
}

/**
  \brief Case insensitive compare of the first N characters of two strings.
  \param pString1  See strnicmp.
  \param pString2  See strnicmp.
  \param uCount    See strnicmp.
  \return          See strnicmp.
*/
// 0x8320EF20
int ds_strnicmp(const char *pString1, const char *pString2, unsigned int uCount)
{
    int r;
    char c1, c2;
    unsigned int uPos;

    if (uCount == 0)
        return(0);

    uPos = 0;
    do {
        c1 = *pString1++;
        if ((c1 >= 'A') && (c1 <= 'Z'))
            c1 ^= 32;
        c2 = *pString2++;
        if ((c2 >= 'A') && (c2 <= 'Z'))
            c2 ^= 32;
        r = c1-c2;
        uPos++;
    } while ((c1 != 0) && (r == 0) && (uPos < uCount));

    return(r);
}

/**
  \brief Always terminated strncpy.
  \param pDest    [out] Output for the new string.
  \param pSource  String to copy from.
  \param iCount   Size of the output buffer.
  \return         pDest.
*/
// 0x8320F068
char *ds_strnzcpy(char *pDest, const char *pSource, int iCount)
{
    strncpy(pDest, pSource, iCount);
    pDest[iCount-1] = '\0';
    return(pDest);
}

/**
  \brief Copy a substring from pSrc into the output buffer; the output string is always terminated.
  \param pDst     [out] Output for the new string.
  \param iDstLen  Size of the output buffer.
  \param pSrc     String to copy from.
  \param iSrcLen  Number of characters to copy from pSrc.
  \return         Number of characters written, excluding the terminator.
*/
// 0x8320F0C0
int ds_strsubzcpy(char *pDst, int iDstLen, const char *pSrc, int iSrcLen)
{
    int iIndex;

    // make sure buffer has enough room
    if (--iDstLen < 0)
    {
        return(0);
    }

    // copy the string
    for (iIndex = 0; (iIndex < iSrcLen) && (iIndex < iDstLen) && (pSrc[iIndex] != '\0'); iIndex++)
    {
        pDst[iIndex] = pSrc[iIndex];
    }

    // write null terminator and return number of bytes written
    pDst[iIndex] = '\0';
    return(iIndex);
}

/**
  \brief Append pSrc to the string in pDst; at most iDstLen-1 characters end up in pDst and the
         result is always terminated.
  \param pDst     [out] String to append to.
  \param pSrc     String to append.
  \param iDstLen  Size of the output buffer.
  \return         Number of characters in pDst, excluding the terminator.
*/
// 0x8320F1A0
int ds_strnzcat(char *pDst, const char *pSrc, int iDstLen)
{
    int iDst, iSrc;

    // make sure buffer has enough room
    if (--iDstLen < 0)
    {
        return(0);
    }

    // find end of string
    for (iDst = 0; (iDst < iDstLen) && (pDst[iDst] != '\0'); iDst++)
        ;

    // copy the string
    for (iSrc = 0; (iDst < iDstLen) && (pSrc[iSrc] != '\0'); iSrc++, iDst++)
    {
        pDst[iDst] = pSrc[iSrc];
    }

    // write null terminator and return updated length of string
    pDst[iDst] = '\0';
    return(iDst);
}

/**
  \brief Append at most iSrcLen characters of pSrc to the string in pDst; at most iDstLen-1
         characters end up in pDst and the result is always terminated.
  \param pDst     [out] String to append to.
  \param iDstLen  Size of the output buffer.
  \param pSrc     String to append.
  \param iSrcLen  Maximum number of characters to take from pSrc.
  \return         Number of characters in pDst, excluding the terminator.
*/
// 0x8320F2B8
int ds_strsubzcat(char *pDst, int iDstLen, const char *pSrc, int iSrcLen)
{
    int iDst, iSrc;

    // make sure buffer has enough room
    if (--iDstLen < 0)
    {
        return(0);
    }

    // find end of string
    for (iDst = 0; (iDst < iDstLen) && (pDst[iDst] != '\0'); iDst++)
        ;

    // copy the string
    for (iSrc = 0; (iDst < iDstLen) && (iSrc < iSrcLen) && (pSrc[iSrc] != '\0'); iSrc++, iDst++)
    {
        pDst[iDst] = pSrc[iSrc];
    }

    // write null terminator and return updated length of string
    pDst[iDst] = '\0';
    return(iDst);
}
