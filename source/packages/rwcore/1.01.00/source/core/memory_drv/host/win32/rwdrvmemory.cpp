// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Dynamic memory allocation functions: the debug build's, on the CRT debug heap with the file and
/// line of the caller.

/*************************************************************************************************************
 Includes
 */
#include <crtdbg.h>

#include "rw/core/memory.h"

/*************************************************************************************************************
 Defines
 */

/// The CRT debug heap subtype of RenderWare's client blocks.
#define rw_CLIENT_TAG (0x0100)

/// The CRT debug heap block type of RenderWare's allocations: a client block of subtype
/// rw_CLIENT_TAG (0x01000004).
#define rw_BLOCK_TYPE (_CLIENT_BLOCK | ((rw_CLIENT_TAG) << 16))

/*************************************************************************************************************
 External Functions
 */

/**
  \brief Allocates memory on the CRT debug heap, recording where it was allocated.
  \param size      The number of bytes to allocate.
  \param filename  The source file of the allocation.
  \param line      The source line of the allocation.
  \return          The memory, or NULL on failure.
*/
// 0x833C01E8
#line 70
void *
RwMallocMemDebug(unsigned int size, const char *filename, int line)
{
    return _malloc_dbg(size, rw_BLOCK_TYPE, filename, line);
}

/**
  \brief Reallocates memory of the CRT debug heap, recording where it was reallocated.
  \param mem       The memory to reallocate.
  \param newSize   The new size in bytes.
  \param filename  The source file of the reallocation.
  \param line      The source line of the reallocation.
  \return          The memory, or NULL on failure.
*/
// 0x833C0200
#line 78
void *
RwReallocMemDebug(void *mem, unsigned int newSize, const char *filename, int line)
{
    return _realloc_dbg(mem, newSize, rw_BLOCK_TYPE, filename, line);
}

/**
  \brief Frees memory of the CRT debug heap.
  \param mem  The memory to free.
*/
// 0x833C0218
#line 86
void
RwFreeMemDebug(void *mem)
{
    _free_dbg(mem, rw_BLOCK_TYPE);
}
