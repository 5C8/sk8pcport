// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The test of the test framework itself: a test that only prints that it ran.

#ifndef TESTS_TEST_TEST_H
#define TESTS_TEST_TEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unit/unit.h"
#include "xcore/impl/print.h"

/// The framework test (no state).
class TestTest
{
public:
    /// A test that passes: it prints that it ran.
    // 0x8308BD80
#line 8
    void TestPass()
    {
        XCORE_PRINT("Tests", "TestSimple::TestPass - run\n");
    }
};

#endif // TESTS_TEST_TEST_H
