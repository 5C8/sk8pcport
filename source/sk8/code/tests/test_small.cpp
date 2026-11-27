// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EATest suite of the small object allocator test.

#include "test_small.h"

#include "support.h"

#include <setjmp.h>

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84472BB4
template <>
const char *SingletonHolder<SmallObjectAllocator<MySmallObject>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<MySmallObject>> >::sName = "TheMySmallObjectAllocator";

/// The EATest suite of TestSmall: one test, TestSimple, run on a TestSmall the suite creates in
/// Initialize and deletes in Uninitialize. Its members are defined in the class (the map marks
/// them inline).
class EATest_TestSmall : public EATest::TestSuite
{
    TestSmall *m_pTest;

public:
    /// Registers the suite's test and creates the TestSmall it runs on.
    // 0x8308F7A8
#line 8
    virtual void Initialize()
    {
        SuiteName("TestSmall");
        Register("TestSimple", new EATest::TestCase(this, "Test small block allocator.", &EATest_TestSmall::TestSimple));

        TESTS_TRY(NULL)
        {
            m_pTest = new TestSmall();
        }
        TESTS_END_TRY;
    }

    /// Deletes the suite's TestSmall.
    // 0x8308A990
#line 20
    virtual void Uninitialize()
    {
        TESTS_TRY(NULL)
        {
            delete m_pTest;
        }
        TESTS_END_TRY;
    }

    /// The test "TestSimple": TestSmall::TestSimple, its asserts reported to this suite.
    // 0x8308F720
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

// 0x841F0C50: dynamic initializer
#line 41
EATest_TestSmall s_EATest_TestSmall;
