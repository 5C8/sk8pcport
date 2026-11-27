// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionSmallAlloc: the Lion library's small-block allocator (pages split into bins).
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef LIONSMALLALLOC_H
#define LIONSMALLALLOC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/maths/c/matrix_c.inl"  // cMatrix

/// Free functions of the small-block allocator.
namespace LionSmallAlloc
{

struct sLSABinItem;
struct sLSAPage;
struct sLSAMerge;

void DeInit();

void Flush();

sLSAPage *PageFind(void *);

void *BinBestAlloc(unsigned int);

void *BinSplitAlloc(unsigned int);

void DeAlloc(void *);

sLSAPage *PageCreate(unsigned int);

void Init(EA::Allocator::ITaggedAllocator *, unsigned int, unsigned int);

void *Alloc(unsigned int);

} // namespace LionSmallAlloc

#endif // LIONSMALLALLOC_H
