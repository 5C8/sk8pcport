// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The random number generator test: prints the first 100 numbers of rw::math::Random.

#ifndef TESTS_TEST_RANDOM_H
#define TESTS_TEST_RANDOM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unit/unit.h"
#include "rw/math/random.h"
#include "xcore/impl/print.h"

/// The rw::math::Random test (no state).
class TestRandom
{
public:
    /// Prints 100 random numbers (nothing is checked).
    // 0x8308C5F0
#line 7
    void TestSimple()
    {
        for (int i = 0; i < 100; ++i)
        {
            const unsigned int number = rw::math::Random();

            // The number in decimal (as an int) and in hex.
            XCORE_SPAM("random number %d = %d (%08x)\n", i, number, number);
        }
    }
};

#endif // TESTS_TEST_RANDOM_H
