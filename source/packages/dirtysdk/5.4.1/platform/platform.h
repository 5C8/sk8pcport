// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock platform helpers (C linkage): debug printf, bounded string copy/compare/concatenate
/// and time conversion.

#ifndef PLATFORM_PLATFORM_H
#define PLATFORM_PLATFORM_H

#if defined _MSC_VER
    #pragma once
#endif

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

// Replaceable log output (defined in dirtylib.c; it starts out as NetPrintfCode).
extern int (*_Platform_pLogPrintf)(const char *pFormat, ...);

int NetPrintfCode(const char *pFormat, ...);

int ds_vsnzprintf(char *pBuffer, int iLength, const char *pFormat, char *Args);

int ds_snzprintf(char *pBuffer, int iLength, const char *pFormat, ...);

char *ds_stristr(const char *pHaystack, const char *pNeedle);

int ds_stricmp(const char *pString1, const char *pString2);

int ds_strnicmp(const char *pString1, const char *pString2, unsigned int uCount);

char *ds_strnzcpy(char *pDest, const char *pSource, int iCount);

int ds_strsubzcpy(char *pDst, int iDstLen, const char *pSrc, int iSrcLen);

int ds_strnzcat(char *pDst, const char *pSrc, int iDstLen);

int ds_strsubzcat(char *pDst, int iDstLen, const char *pSrc, int iSrcLen);

unsigned int ds_timeinsecs(void);

unsigned int ds_timezone(void);

struct tm *ds_secstotime(struct tm *tm, unsigned int elap);

unsigned int ds_timetosecs(const struct tm *tm);

unsigned int ds_strtotime(const char *pStr);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // PLATFORM_PLATFORM_H
