// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare string helpers: formatted printing into allocated or caller buffers and a
/// case-insensitive substring search.

#ifndef RW_CORE_STRING_H
#define RW_CORE_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

#include "rw/core/debug/debug.h"

/**
  RwMemcpy copies nbytes bytes from src to dst and asserts if the buffers overlap (memmove copies
  buffers that may overlap). In this rwcore it is a macro, not a function: the binary has no
  RwMemcpy, and the assert strings in its callers are this expansion. uint8_t (EABase) must be
  defined where it is used.
*/
#define RwMemcpy(dst, src, nbytes)                                                                     \
    rwASSERT(((uint8_t *) (src) >= (((uint8_t *) (dst)) + (nbytes))) || ((((uint8_t *) (src)) + (nbytes)) <= (uint8_t *) (dst))); \
    memcpy((dst), (src), (nbytes))

char *rwGenericSprintf(const char *format, ...);

char *rwGenericSprintfVL(const char *format, char *args);

char *RwStristr(char *string1, const char *string2);

int rwSafeVsnprintf(char *buffer, unsigned int count, const char *format, char *args);

int RwSnprintf(char *buffer, unsigned int count, const char *format, ...);

#endif // RW_CORE_STRING_H
