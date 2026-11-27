// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Dynamic aligned memory allocation functions: wrappers of the CRT's _aligned_malloc family (the
/// MemDebug ones of its debug heap variants, which record the file and line of the caller).

/*************************************************************************************************************
 Includes
 */
#include <crtdbg.h>
#include <malloc.h>

#include "rw/core/drvmemoryaligned.h"

/*************************************************************************************************************
 External Functions
 */

/**
  \brief Allocates aligned memory with _aligned_malloc. The file and line are not used.
  \param size   The number of bytes to allocate.
  \param align  The alignment, a power of 2.
  \return       The memory, or NULL on failure.
*/
// 0x833C0228
#line 73
void *
RwWinMallocAlignedGeneric(unsigned int size, unsigned int align,
                          const char * /* f_name */, int /* line_n */)
{
    return _aligned_malloc(size, align);
}

/**
  \brief Reallocates aligned memory with _aligned_realloc. The file and line are not used.
  \param memblock  The memory to reallocate.
  \param size      The new size in bytes.
  \param align     The alignment, a power of 2.
  \return          The memory, or NULL on failure.
*/
// 0x833C0230
#line 88
void *
RwWinReallocAlignedGeneric(void *memblock, unsigned int size, unsigned int align,
                           const char * /* f_name */, int /* line_n */)
{
    return _aligned_realloc(memblock, size, align);
}

/**
  \brief Frees aligned memory with _aligned_free.
  \param memblock  The memory to free.
*/
// 0x833C0238
#line 97
void
RwWinFreeAlignedGeneric(void *mem)
{
    _aligned_free(mem);
}

/**
  \brief Allocates aligned memory on the CRT debug heap, recording where it was allocated.
  \param size    The number of bytes to allocate.
  \param align   The alignment, a power of 2.
  \param f_name  The source file of the allocation.
  \param line_n  The source line of the allocation.
  \return        The memory, or NULL on failure.
*/
// 0x833C0240
#line 109
void *
RwMallocAlignedMemDebug(unsigned int size, unsigned int alignment, const char *filename, int line)
{
    return _aligned_malloc_dbg(size, alignment, filename, line);
}

/**
  \brief Reallocates aligned memory of the CRT debug heap, recording where it was reallocated.
  \param memblock  The memory to reallocate.
  \param size      The new size in bytes.
  \param align     The alignment, a power of 2.
  \param f_name    The source file of the reallocation.
  \param line_n    The source line of the reallocation.
  \return          The memory, or NULL on failure.
*/
// 0x833C0248
#line 117
void *
RwReallocAlignedMemDebug(void *mem, unsigned int newSize, unsigned int alignment,
                         const char *filename, int line)
{
    return _aligned_realloc_dbg(mem, newSize, alignment, filename, line);
}

/**
  \brief Frees aligned memory of the CRT debug heap.
  \param memblock  The memory to free.
*/
// 0x833C0250
#line 126
void
RwFreeAlignedMemDebug(void *mem)
{
    _aligned_free_dbg(mem);
}
