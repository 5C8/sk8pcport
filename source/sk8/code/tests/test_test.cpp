// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EATest suite of the test framework test.

#include "test_test.h"

#include "support.h"

#include <setjmp.h>

/// The EATest suite of TestTest: one test, TestPass, run on a TestTest the suite creates in
/// Initialize and deletes in Uninitialize. Its members are defined in the class (the map marks
/// them inline).
class EATest_TestTest : public EATest::TestSuite
{
    TestTest *m_pTest;

public:
    /// Registers the suite's test and creates the TestTest it runs on.
    // 0x8308DB58
#line 8
    virtual void Initialize()
    {
        SuiteName("TestTest");
        Register("TestPass", new EATest::TestCase(this, "Test pass works.", &EATest_TestTest::TestPass));

        TESTS_TRY(NULL)
        {
            m_pTest = new TestTest();
        }
        TESTS_END_TRY;
    }

    /// Deletes the suite's TestTest.
    // 0x8308A828
#line 20
    virtual void Uninitialize()
    {
        TESTS_TRY(NULL)
        {
            delete m_pTest;
        }
        TESTS_END_TRY;
    }

    /// The test "TestPass": TestTest::TestPass, its asserts reported to this suite.
    // 0x8308BDE0
#line 30
    void TestPass()
    {
        TESTS_TRY(this)
        {
            m_pTest->TestPass();
        }
        TESTS_END_TRY;
    }
};

// 0x841F0BF0: dynamic initializer
#line 41
EATest_TestTest s_EATest_TestTest;
