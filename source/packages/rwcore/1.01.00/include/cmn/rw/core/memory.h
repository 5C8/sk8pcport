// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Memory interface: the generic allocation functions, which go to the C runtime heap.

#ifndef RW_CORE_MEMORY_H
#define RW_CORE_MEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/drvmemory.h"   // forward-include host-specific memory functions

// A host's drvmemory.h may define these names as macros (to malloc, realloc and free in builds
// without the debug parameters); the functions are declared only where it does not. This build
// passes the file and line of every request, so they are functions here.

#ifndef RwMallocGeneric
/**
  \brief Allocates a block of memory from the C runtime heap (malloc).
  \param nSize     Size of the block in bytes.
  \param filename  Source file of the request (not used by this implementation).
  \param line      Source line of the request (not used by this implementation).
  \return          The block, or NULL when there is not enough memory.
*/
extern void *RwMallocGeneric(unsigned int nSize, const char *filename, int line);
#endif // RwMallocGeneric

#ifndef RwReallocGeneric
/**
  \brief Resizes a block from RwMallocGeneric (realloc).
  \param pUserData  The block, or NULL to allocate a new one.
  \param nNewSize   New size of the block in bytes.
  \param filename   Source file of the request (not used by this implementation).
  \param line       Source line of the request (not used by this implementation).
  \return           The block, which may have moved, or NULL when there is not enough memory.
*/
extern void *RwReallocGeneric(void *pUserData, unsigned int nNewSize, const char *filename, int line);
#endif // RwReallocGeneric

#ifndef RwFreeGeneric
/**
  \brief Frees a block from RwMallocGeneric or RwReallocGeneric (free).
  \param pUserData  The block (NULL is ignored).
*/
extern void RwFreeGeneric(void *pUserData);
#endif // RwFreeGeneric

#endif // RW_CORE_MEMORY_H
