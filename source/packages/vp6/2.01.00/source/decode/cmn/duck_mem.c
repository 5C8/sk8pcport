// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The codec's memory and string helpers: allocation through the vp6 allocator (vp6::Alloc / vp6::Free), aligned
/// allocation, and wrappers of the C library's memory functions.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's where it has them; the Skate 2 and Skate It versions of the file give the order of the allocation
/// functions).

#include "duck_mem.h"

#include <string.h>

#include "allocator.h"
#include "vp6/type_aliases.h"

/**
  \brief memmove.
  \param dest    Destination.
  \param src     Source (may overlap dest).
  \param length  Byte count.
  \return        dest.
*/
// 0x83CCF0A0
void *duck_memmove(void *dest, const void *src, unsigned int length)
{
    return memmove(dest, src, length);
}

/**
  \brief Allocates a block from the vp6 allocator.
  \param blocksize  Size in bytes.
  \param foo        Kind of memory (unused).
  \return           The block.
*/
// 0x83CCF0A8
void *duck_malloc(unsigned int blocksize, tmemtype foo)
{
    void *temp = vp6::Alloc(blocksize);
    return temp;
}

/**
  \brief Allocates a block aligned to a power of two; the pointer vp6::Alloc returned is kept in the word before
         the aligned block, for duck_freeAlign.
  \param blocksize  Size in bytes.
  \param alignment  Alignment (a power of two).
  \param foo        Kind of memory (unused).
  \return           The aligned block (not checked for a failed allocation).
*/
// 0x83CCF0B0
void *duck_mallocAlign(unsigned int blocksize, unsigned int alignment, tmemtype foo)
{
    void *orig = vp6::Alloc(blocksize + alignment + sizeof(void *));

    // Leave room for the original pointer, then round up to the alignment.
    void *aligned = (void *)(((unsigned int)orig + alignment + sizeof(void *)) & ~(alignment - 1));
    ((void **)aligned)[-1] = orig;

    return aligned;
}

/**
  \brief Frees a block duck_malloc returned.
  \param old_blk  The block.
*/
// 0x83CCF100
void duck_free(void *old_blk)
{
    vp6::Free(old_blk);
}

/**
  \brief Frees a block duck_mallocAlign returned.
  \param old_blk  The aligned block (not NULL).
*/
// 0x83CCF108
void duck_freeAlign(void *old_blk)
{
    vp6::Free(((void **)old_blk)[-1]);
}

/**
  \brief memset.
  \param dest    Destination.
  \param value   Byte value.
  \param length  Byte count.
  \return        dest.
*/
// 0x83CCF110
void *duck_memset(void *dest, int value, unsigned int length)
{
    return memset(dest, value, length);
}

/**
  \brief memcpy.
  \param dest    Destination.
  \param src     Source.
  \param length  Byte count.
  \return        dest.
*/
// 0x83CCF118
void *duck_memcpy(void *dest, const void *src, unsigned int length)
{
    return memcpy(dest, src, length);
}

/**
  \brief Compares two strings as unsigned bytes.
  \param one  First string.
  \param two  Second string.
  \return     The difference of the first differing bytes (or of the first string's terminator and the other
              string's byte), 0 when equal.
*/
// 0x83CCF120
int duck_strcmp(const char *one, const char *two)
{
    int diff;
    do
    {
        int c = (unsigned char)*one;
        diff = c - (unsigned char)*two;
        if (c == 0)
        {
            break;
        }

        one++;
        two++;
    } while (diff == 0);

    return diff;
}

/**
  \brief Allocates a zeroed array from the vp6 allocator.
  \param count  Element count.
  \param size   Element size.
  \param foo    Kind of memory (unused).
  \return       The block, or NULL when the allocation failed.
*/
// 0x83CCF150
void *duck_calloc(unsigned int count, unsigned int size, tmemtype foo)
{
    unsigned int bytes = count * size;

    void *block = vp6::Alloc(bytes);
    if (block)
    {
        memset(block, 0, bytes);
    }

    return block;
}
