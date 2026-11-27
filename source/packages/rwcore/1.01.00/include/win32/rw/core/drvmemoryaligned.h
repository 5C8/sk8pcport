// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Xbox2-specific aligned memory allocation: thin wrappers of the CRT's _aligned_malloc family
/// (the MemDebug ones of its _dbg variants, which record the file name and line).

#ifndef RW_CORE_DRVMEMORYALIGNED_H
#define RW_CORE_DRVMEMORYALIGNED_H

#if defined _MSC_VER
    #pragma once
#endif

void *RwWinMallocAlignedGeneric(unsigned int size, unsigned int align, const char *f_name, int line_n);

void *RwWinReallocAlignedGeneric(void *memblock, unsigned int size, unsigned int align, const char *f_name, int line_n);

void RwWinFreeAlignedGeneric(void *memblock);

void *RwMallocAlignedMemDebug(unsigned int size, unsigned int align, const char *f_name, int line_n);

void *RwReallocAlignedMemDebug(void *memblock, unsigned int size, unsigned int align, const char *f_name, int line_n);

void RwFreeAlignedMemDebug(void *memblock);

#endif // RW_CORE_DRVMEMORYALIGNED_H
