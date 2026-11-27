// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox2-specific default memory allocation: the debug allocation functions, which take the
/// file and line of the caller.

#ifndef RW_CORE_DRVMEMORY_H
#define RW_CORE_DRVMEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

void *RwMallocMemDebug(unsigned int size, const char *filename, int line);

void *RwReallocMemDebug(void *mem, unsigned int newSize, const char *filename, int line);

void RwFreeMemDebug(void *mem);

#endif // RW_CORE_DRVMEMORY_H
