// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EATest suite of the Sk8::Net::Ptr (the network reference-counted pointer) test.

#include "test_net.h"

#include "support.h"

#include <setjmp.h>

/// The EATest suite of TestNet: one test, TestNetPtr, run on a TestNet the suite creates in
/// Initialize and deletes in Uninitialize. Its members are defined in the class (the map marks
/// them inline).
class EATest_TestNet : public EATest::TestSuite
{
    TestNet *m_pTest;

public:
    /// Registers the suite's test and creates the TestNet it runs on.
    // 0x8308F3A0
#line 8
    virtual void Initialize()
    {
        SuiteName("TestNet");
        Register("TestNetPtr", new EATest::TestCase(this, "TestNetPtr", &EATest_TestNet::TestNetPtr));

        TESTS_TRY(NULL)
        {
            m_pTest = new TestNet();
        }
        TESTS_END_TRY;
    }

    /// Deletes the suite's TestNet.
    // 0x8308AF20
#line 20
    virtual void Uninitialize()
    {
        TESTS_TRY(NULL)
        {
            delete m_pTest;
        }
        TESTS_END_TRY;
    }

    /// The test "TestNetPtr": TestNet::TestNetPtr, its asserts reported to this suite.
    // 0x8308F2C8
#line 30
    void TestNetPtr()
    {
        TESTS_TRY(this)
        {
            m_pTest->TestNetPtr();
        }
        TESTS_END_TRY;
    }
};

// 0x841F0DD0: dynamic initializer
#line 41
EATest_TestNet s_EATest_TestNet;
