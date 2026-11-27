// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SmallObjectAllocator, a pool of objects of one type: a ppmalloc FixedAllocator whose core memory
/// comes from an EA::Allocator::ICoreAllocator.
///
/// Init's assert passes __LINE__ to xcore::FailAssert and the binary has that number: the #line
/// directive puts it on its line of the original file (53).

#ifndef SCAFFOLD_CORE_MEMORY_SMALLOBJECTALLOCATOR_H
#define SCAFFOLD_CORE_MEMORY_SMALLOBJECTALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator.h"
#include "ppmalloc/eafixedallocator.h"
#include "scaffold/core/memory/fixedallocmem.h"
#include "xcore/impl/assert.h"

/// Alignment of the core block SmallObjectAllocator::Init allocates, whatever the objects' alignment.
enum { kSmallObjectAllocatorCoreAlignment = 16 };

/// game types.
enum eSmallObjectAllocatorGrowOnFullOption
{
    kSmallObjectAllocatorDoNotGrowOnFull = 0,
    kSmallObjectAllocatorGrowOnFull = 1,
};

/**
  \brief A pool of objects of type T, aligned as T (SmallObject<T> allocates its instances from it).

  Init takes the initial core block from an ICoreAllocator. With kSmallObjectAllocatorGrowOnFull a
  full pool adds core blocks of the same number of objects through FixedAllocatorAlloc (from the
  same ICoreAllocator); with kSmallObjectAllocatorDoNotGrowOnFull allocating from a full pool fails.
*/
template <typename T>
class SmallObjectAllocator : public EA::Allocator::FixedAllocator<T, __alignof(T)>
{
    typedef EA::Allocator::FixedAllocator<T, __alignof(T)> FixedBase;

public:
    // 0x830A4C58: SmallObjectAllocator<Sk8::Inventory::Resource>
    ~SmallObjectAllocator()
    {
        FixedBase::Shutdown();
    }

    /**
      \brief Allocates the pool's initial core block and initializes the pool with it.
      \param NumberOfObjects  Number of objects the core block (and each block added later) holds.
      \param core_allocator   Allocator of the core memory; also the context of the core functions.
      \param growonfull       Whether the pool adds core blocks when it is full.
    */
    // 0x82A1FDA0: SmallObjectAllocator<Sk8::Debug::Line3D>
    // 0x82A1FF20: SmallObjectAllocator<Sk8::Debug::Line2D>
    // 0x82A200A0: SmallObjectAllocator<Sk8::Debug::Sphere>
    // 0x82A20220: SmallObjectAllocator<Sk8::Debug::QuarterSphere>
    // 0x82A203A0: SmallObjectAllocator<Sk8::Debug::Circle>
    // 0x82A20520: SmallObjectAllocator<Sk8::Debug::Box>
    // 0x82A206A0: SmallObjectAllocator<Sk8::Debug::NonUniformBox>
    // 0x82A20820: SmallObjectAllocator<Sk8::Debug::Rectangle>
    // 0x82A209A0: SmallObjectAllocator<Sk8::Debug::Arrow>
    // 0x82A20B20: SmallObjectAllocator<Sk8::Debug::Cylinder>
    // 0x82A20CA0: SmallObjectAllocator<Sk8::Debug::Capsule>
    // 0x82A20E20: SmallObjectAllocator<Sk8::Debug::Axes>
    // 0x82A20F98: SmallObjectAllocator<Sk8::Debug::Triangle>
    // 0x82A21110: SmallObjectAllocator<Sk8::Debug::Text2D>
    // 0x82A21288: SmallObjectAllocator<Sk8::Debug::Text2DOutlined>
    // 0x82A21400: SmallObjectAllocator<Sk8::Debug::Text3D>
    // 0x82A21578: SmallObjectAllocator<Sk8::Debug::Line3D_Screen_01>
    // 0x82A216F8: SmallObjectAllocator<Sk8::Debug::Triangle3D_Screen_01>
    // 0x8308CC20: SmallObjectAllocator<MySmallObject>
    // 0x830B4388: SmallObjectAllocator<Sk8::Inventory::Resource>
    void Init(unsigned int NumberOfObjects, EA::Allocator::ICoreAllocator &core_allocator, eSmallObjectAllocatorGrowOnFullOption growonfull)
    {
        // Room for one object more than asked for, plus 4 bytes: FixedAllocatorBase takes its
        // core block header and the alignment padding from the block.
        const unsigned int size = (NumberOfObjects + 1) * sizeof(T) + 4;
        void *const memory = core_allocator.Alloc(size, "FixedAllocator", EA::Allocator::MEM_TEMP,
                                                  kSmallObjectAllocatorCoreAlignment, 0);
#line 53
        XCORE_ASSERT_MSG(memory != NULL, "Allocator failed to allocate %d bytes\n", size);

        bool initialized = false;
        switch (growonfull)
        {
            case kSmallObjectAllocatorDoNotGrowOnFull:
                initialized = FixedBase::Init(NumberOfObjects, memory, size, EA::Allocator::NULLFixedAllocationFunction,
                                              FixedAllocatorFree, &core_allocator);
                break;

            case kSmallObjectAllocatorGrowOnFull:
                initialized = FixedBase::Init(NumberOfObjects, memory, size, FixedAllocatorAlloc, FixedAllocatorFree,
                                              &core_allocator);
                break;
        }

        if (!initialized)
            core_allocator.Free(memory, 0);
    }
};

#endif // SCAFFOLD_CORE_MEMORY_SMALLOBJECTALLOCATOR_H
