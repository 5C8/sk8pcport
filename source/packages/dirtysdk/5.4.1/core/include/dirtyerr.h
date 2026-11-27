// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock DirtyErr (C linkage): debug names for system-specific error codes.

#ifndef DIRTYERR_H
#define DIRTYERR_H

#if defined _MSC_VER
    #pragma once
#endif

/// One entry of an error name table: a system error code and the name of its define.
typedef struct DirtyErrT
{
    unsigned int uError;
    const char *pErrorName;
} DirtyErrT;

#ifdef __cplusplus
extern "C" {
#endif

// take a system-specific error code, and either resolve it to its define name or format it as a hex number
void DirtyErrName(char *pBuffer, int iBufSize, unsigned int uError);

// same as DirtyErrName, except a pointer is returned
const char *DirtyErrGetName(unsigned int uError);

#ifdef __cplusplus
}
#endif

#endif // DIRTYERR_H
