// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EATest suite of the random number generator test.

#include "test_random.h"

#include "support.h"

#include <setjmp.h>

/// The EATest suite of TestRandom: one test, TestSimple, run on a TestRandom the suite creates in
/// Initialize and deletes in Uninitialize. Its members are defined in the class (the map marks
/// them inline).
class EATest_TestRandom : public EATest::TestSuite
{
    TestRandom *m_pTest;

public:
    /// Registers the suite's test and creates the TestRandom it runs on.
    // 0x8308E5B8
#line 8
    virtual void Initialize()
    {
        SuiteName("TestRandom");
        Register("TestSimple", new EATest::TestCase(this, "Test random number generator.", &EATest_TestRandom::TestSimple));

        TESTS_TRY(NULL)
        {
            m_pTest = new TestRandom();
        }
        TESTS_END_TRY;
    }

    /// Deletes the suite's TestRandom.
    // 0x8308ADC0
#line 20
    virtual void Uninitialize()
    {
        TESTS_TRY(NULL)
        {
            delete m_pTest;
        }
        TESTS_END_TRY;
    }

    /// The test "TestSimple": TestRandom::TestSimple, its asserts reported to this suite.
    // 0x8308C670
#line 30
    void TestSimple()
    {
        TESTS_TRY(this)
        {
            m_pTest->TestSimple();
        }
        TESTS_END_TRY;
    }
};

// 0x841F0D70: dynamic initializer
#line 41
EATest_TestRandom s_EATest_TestRandom;
