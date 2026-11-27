// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EATest suite of the UCOM (scaffold's COM-style interfaces) test.

#include "test_com.h"

#include "support.h"

#include <setjmp.h>

/// The EATest suite of TestCOM: one test, TestSimple, run on a TestCOM the suite creates in
/// Initialize and deletes in Uninitialize. Its members are defined in the class (the map marks
/// them inline).
class EATest_TestCOM : public EATest::TestSuite
{
    TestCOM *m_pTest;

public:
    /// Registers the suite's test and creates the TestCOM it runs on.
    // 0x8308ECE0
#line 8
    virtual void Initialize()
    {
        SuiteName("TestCOM");
        Register("TestSimple", new EATest::TestCase(this, "Test COM support.", &EATest_TestCOM::TestSimple));

        TESTS_TRY(NULL)
        {
            m_pTest = new TestCOM();
        }
        TESTS_END_TRY;
    }

    /// Deletes the suite's TestCOM.
    // 0x8308AB18
#line 20
    virtual void Uninitialize()
    {
        TESTS_TRY(NULL)
        {
            delete m_pTest;
        }
        TESTS_END_TRY;
    }

    /// The test "TestSimple": TestCOM::TestSimple, its asserts reported to this suite.
    // 0x8308DEB0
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

// 0x841F0CB0: dynamic initializer
#line 41
EATest_TestCOM s_EATest_TestCOM;
