// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The codec's memory and string helpers (duck_*: from On2's former name, The Duck Corporation): allocation through
/// the vp6 allocator, aligned allocation, and wrappers of the C library's memory functions.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (vp6
/// 2.02.01 duck_mem.cpp, frameini.cpp, pb_globals.cpp include it); tmemtype and the parameter names of the
/// allocation functions are Skate 2's, the other parameter names are reconstructions. The functions have C linkage
/// (unmangled in the binary).

#ifndef VP6_DUCK_MEM_H
#define VP6_DUCK_MEM_H

#if defined _MSC_VER
    #pragma once
#endif

/// Kind of memory an allocation is for; this version ignores it (every block comes from vp6::Alloc).
enum tmemtype
{
    DMEM_GENERAL = 0,
    DMEM_TEMP = 1,
    DMEM_CDBUFF = 2,
    DMEM_FRAMEBUFF = 3,
};

#ifdef __cplusplus
extern "C" {
#endif

void *duck_memmove(void *dest, const void *src, unsigned int length);

void *duck_malloc(unsigned int blocksize, tmemtype foo);
void *duck_mallocAlign(unsigned int blocksize, unsigned int alignment, tmemtype foo);
void duck_free(void *old_blk);
void duck_freeAlign(void *old_blk);

void *duck_memset(void *dest, int value, unsigned int length);
void *duck_memcpy(void *dest, const void *src, unsigned int length);
int duck_strcmp(const char *one, const char *two);
void *duck_calloc(unsigned int count, unsigned int size, tmemtype foo);

#ifdef __cplusplus
}
#endif

#endif // VP6_DUCK_MEM_H
