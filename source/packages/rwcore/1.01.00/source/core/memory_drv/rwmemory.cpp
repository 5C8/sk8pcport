// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Dynamic memory allocation functions: the generic ones, on the C runtime heap.

/*************************************************************************************************************
 Includes
 */
#include <stdlib.h>

#include "rw/core/memory.h"

/*************************************************************************************************************
 External Functions
 */

#ifndef RwMallocGeneric

/**
  \brief Allocates memory with malloc. The file and line are not used.
  \param nSize  The number of bytes to allocate.
  \return       The memory, or NULL on failure.
*/
// 0x833BC7B8
#line 72
void *
RwMallocGeneric(unsigned int nSize,
                const char * /* filename */, int /* line */)
{
    return malloc(nSize);
}

#endif // RwMallocGeneric

#ifndef RwReallocGeneric

/**
  \brief Reallocates memory with realloc. The file and line are not used.
  \param pUserData  The memory to reallocate.
  \param nNewSize   The new size in bytes.
  \return           The memory, or NULL on failure.
*/
// 0x833BC7C0
#line 100
void *
RwReallocGeneric(void *pUserData, unsigned int nNewSize,
                 const char * /* filename */, int /* line */)
{
    return realloc(pUserData, nNewSize);
}

#endif // RwReallocGeneric

#ifndef RwFreeGeneric

/**
  \brief Frees memory with free.
  \param pUserData  The memory to free.
*/
// 0x833BC7C8
#line 117
void
RwFreeGeneric(void *mem)
{
    free(mem);
}

#endif // RwFreeGeneric
