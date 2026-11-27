// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EATest suite of the Math::Angle test.

#include "test_angle.h"

#include <setjmp.h>

/// The EATest suite of TestAngle: one test, TestSimple, run on a TestAngle the suite creates in
/// Initialize and deletes in Uninitialize. Its members are defined in the class (the map marks
/// them inline).
class EATest_TestAngle : public EATest::TestSuite
{
    TestAngle *m_pTest;

public:
    /// Registers the suite's test and creates the TestAngle it runs on.
    // 0x8308EE08
#line 8
    virtual void Initialize()
    {
        SuiteName("TestAngle");
        Register("TestSimple", new EATest::TestCase(this, "Test angles.", &EATest_TestAngle::TestSimple));

        TESTS_TRY(NULL)
        {
            m_pTest = new TestAngle();
        }
        TESTS_END_TRY;
    }

    /// Deletes the suite's TestAngle.
    // 0x8308AC70
#line 20
    virtual void Uninitialize()
    {
        TESTS_TRY(NULL)
        {
            delete m_pTest;
        }
        TESTS_END_TRY;
    }

    /// The test "TestSimple": TestAngle::TestSimple, its asserts reported to this suite.
    // 0x8308E530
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

// 0x841F0D10: dynamic initializer
#line 41
EATest_TestAngle s_EATest_TestAngle;
