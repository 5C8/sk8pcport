// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock library helpers (C linkage): idle callback list, string hash and the diagnostic print routines.

#ifndef DIRTYLIB_H
#define DIRTYLIB_H

#if defined _MSC_VER
    #pragma once
#endif

#ifdef __cplusplus
extern "C" {
#endif

void NetIdleReset(void);

void NetIdleAdd(void (*pProc)(void *), void *pRef);

void NetIdleDel(void (*pProc)(void *), void *pRef);

void NetIdleDone(void);

void NetIdleCall(void);

int NetHash(const char *pString);

void NetPrintfVerboseCode(int iVerbosityLevel, int iCheckLevel, const char *pFormat, ...);

void NetPrintWrapCode(const char *pString, int iWrapCol);

void NetPrintMemCode(const void *pMem, int iSize, const char *pTitle);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // DIRTYLIB_H
