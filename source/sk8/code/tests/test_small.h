// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The small object allocator test: objects allocated from a fixed pool of SmallObjectAllocator.

#ifndef TESTS_TEST_SMALL_H
#define TESTS_TEST_SMALL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/memory/SmallObject.h"
#include "unit/unit.h"
#include "xcore/impl/print.h"
#include "coreallocator/icoreallocator_interface.h"

/// A pool-allocated object of the test: prints its construction and destruction.
class MySmallObject : public SmallObject<MySmallObject>
{
    int mVal;

public:
    // 0x8308BE90
#line 7
    MySmallObject()
        : mVal(4)
    {
        XCORE_SPAM("MySmallObject()\n");
    }

    // 0x8308BF18
#line 12
    virtual ~MySmallObject()
    {
        XCORE_SPAM("~MySmallObject()\n");
    }
};

/// The small object allocator test (no state).
class TestSmall
{
public:
    /**
      \brief Makes a pool of 60 MySmallObjects that may not grow, allocates 57 of them, deletes two
             and shuts the pool down.
    */
    // 0x8308F548
#line 29
    void TestSimple()
    {
        SingletonHolder<SmallObjectAllocator<MySmallObject>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<MySmallObject> > >::Instance().Init(60, *EA::Allocator::ICoreAllocator::GetDefaultAllocator(), kSmallObjectAllocatorDoNotGrowOnFull);

        MySmallObject *first = new MySmallObject();
        MySmallObject *second = new MySmallObject();

        // 55 more, never deleted.
        for (int i = 0; i < 55; ++i)
        {
            new MySmallObject();
        }

        delete second;
        delete first;

        SingletonHolder<SmallObjectAllocator<MySmallObject>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<MySmallObject> > >::Instance().Shutdown();
    }
};

#endif // TESTS_TEST_SMALL_H
