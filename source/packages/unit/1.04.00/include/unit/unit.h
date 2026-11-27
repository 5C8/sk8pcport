// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest unit test framework: test suites of member-function test cases, the allocator they use,
/// and the debug, output and test listener devices that report the results.

#ifndef UNIT_UNIT_H
#define UNIT_UNIT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EATest {

class IOutputDevice;
class TestSuite;

/// The allocator of the framework's objects (tests, test cases, test lists); SetAllocator installs
/// one, Allocate and DeAllocate go through it.
class Allocator
{
public:
    // 0x8308A590
    Allocator()
    {
    }

    // 0x8308A5A8
    virtual ~Allocator()
    {
    }

    virtual void *DoAlloc(unsigned int) = 0;

    virtual void DoFree(void *) = 0;

    static void *Allocate(unsigned int);

    static void DeAllocate(void *);

    static void SetAllocator(Allocator *);
};

/// A device that prints the framework's messages and its XML-like report (tags and attributes)
/// through an output device.
class IDebugDevice
{
public:
    // 0x831B88A0
    IDebugDevice()
    {
    }

    // 0x831B88B0
    virtual ~IDebugDevice()
    {
    }

    virtual void Initialize() = 0;

    virtual void Print(const char *) = 0;

    virtual void OpenTag(const char *) = 0;

    virtual void AddAttribute(const char *, const char *) = 0;

    virtual void CloseTag(const char *) = 0;

    virtual void SetOutputDevice(IOutputDevice *) = 0;

    // 0x831B88C0
    virtual void SetVerbose(bool verbose)
    {
    }
};

/// Where a debug device's text goes.
class IOutputDevice
{
public:
    // 0x831B8838
    IOutputDevice()
    {
    }

    // 0x831B8848
    virtual ~IOutputDevice()
    {
    }

    virtual void Open() = 0;

    virtual void Print(const char *) = 0;

    virtual void Close() = 0;
};

/// Receives the results of the tests (pass/fail with a message, values, benchmarks, raw data),
/// e.g. to send them to a test server.
class ITestListenerDevice
{
public:
    // 0x831BB5A8
    ITestListenerDevice()
    {
    }

    // 0x831BB5B8
    virtual ~ITestListenerDevice()
    {
    }

    virtual void Initialize() = 0;

    virtual void AddNewTestResult(char *, bool, char *) = 0;

    virtual void AddNewTestResult(char *, double) = 0;

    // 0x831BB5C8
    // By default a benchmark is reported as a plain value (the range is dropped).
    virtual void AddBenchmarkResult(const char *name, double value, double low, double high)
    {
        AddNewTestResult((char *)name, value);
    }

    // 0x831BB5D8
    virtual void AddRawData(const char *savename, void *data, unsigned int size)
    {
    }

    virtual void ReleaseTests() = 0;
};

/// A named test: runs (operator()) between Setup and Teardown, as part of its parent suite.
class Test
{
public:
    const char *mpName;

    // 0x8308A738
    Test(const char *name)
    : mpName(name)
    {
    }

    // 0x8308A758
    virtual ~Test()
    {
    }

    virtual void operator()() = 0;

    virtual void Setup() = 0;

    virtual void Teardown() = 0;

    virtual TestSuite *GetParentSuite() = 0;
};

/// A test that is a member function of a suite T (derived from TestSuite), with optional member
/// functions to set up and tear down around it.
template <typename T>
class Test_mfun : public Test
{
    typedef void (T::*mfp)();
    T *m_par;
    void (T::*m_fp)();
    void (T::*m_fpSetup)();
    void (T::*m_fpTeardown)();

public:
    // 0x8308B848: Test_mfun<EATest_TestTest>
    // 0x8308B900: Test_mfun<EATest_TestSmall>
    // 0x8308B9B8: Test_mfun<EATest_TestCOM>
    // 0x8308BA70: Test_mfun<EATest_TestAngle>
    // 0x8308BB28: Test_mfun<EATest_TestRandom>
    // 0x8308BBE0: Test_mfun<EATest_TestNet>
    Test_mfun(T *par, const char *name, void (T::*fp)(), void (T::*fpSetup)(), void (T::*fpTeardown)())
    : Test(name),
      m_par(par),
      m_fp(fp),
      m_fpSetup(fpSetup),
      m_fpTeardown(fpTeardown)
    {
    }

    // 0x8308B878: Test_mfun<EATest_TestTest>
    // 0x8308B930: Test_mfun<EATest_TestSmall>
    // 0x8308B9E8: Test_mfun<EATest_TestCOM>
    // 0x8308BAA0: Test_mfun<EATest_TestAngle>
    // 0x8308BB58: Test_mfun<EATest_TestRandom>
    // 0x8308BC10: Test_mfun<EATest_TestNet>
    virtual void operator()()
    {
        (m_par->*m_fp)();
    }

    // 0x8308B898: Test_mfun<EATest_TestTest>
    // 0x8308B950: Test_mfun<EATest_TestSmall>
    // 0x8308BA08: Test_mfun<EATest_TestCOM>
    // 0x8308BAC0: Test_mfun<EATest_TestAngle>
    // 0x8308BB78: Test_mfun<EATest_TestRandom>
    // 0x8308BC30: Test_mfun<EATest_TestNet>
    virtual TestSuite *GetParentSuite()
    {
        return m_par;
    }

    // 0x8308B8A8: Test_mfun<EATest_TestTest>
    // 0x8308B960: Test_mfun<EATest_TestSmall>
    // 0x8308BA18: Test_mfun<EATest_TestCOM>
    // 0x8308BAD0: Test_mfun<EATest_TestAngle>
    // 0x8308BB88: Test_mfun<EATest_TestRandom>
    // 0x8308BC40: Test_mfun<EATest_TestNet>
    virtual void Setup()
    {
        if (m_fpSetup)
            (m_par->*m_fpSetup)();
    }

    // 0x8308B8D0: Test_mfun<EATest_TestTest>
    // 0x8308B988: Test_mfun<EATest_TestSmall>
    // 0x8308BA40: Test_mfun<EATest_TestCOM>
    // 0x8308BAF8: Test_mfun<EATest_TestAngle>
    // 0x8308BBB0: Test_mfun<EATest_TestRandom>
    // 0x8308BC68: Test_mfun<EATest_TestNet>
    virtual void Teardown()
    {
        if (m_fpTeardown)
            (m_par->*m_fpTeardown)();
    }

    // 0x8308B8F8: Test_mfun<EATest_TestTest>
    // 0x8308B9B0: Test_mfun<EATest_TestSmall>
    // 0x8308BA68: Test_mfun<EATest_TestCOM>
    // 0x8308BB20: Test_mfun<EATest_TestAngle>
    // 0x8308BBD8: Test_mfun<EATest_TestRandom>
    // 0x8308BC90: Test_mfun<EATest_TestNet>
    static void *operator new(unsigned int size)
    {
        return Allocator::Allocate(size);
    }

    // 0x8308BD28: Test_mfun<EATest_TestTest>
    // 0x8308BD30: Test_mfun<EATest_TestSmall>
    // 0x8308BD38: Test_mfun<EATest_TestCOM>
    // 0x8308BD40: Test_mfun<EATest_TestAngle>
    // 0x8308BD48: Test_mfun<EATest_TestRandom>
    // 0x8308BD50: Test_mfun<EATest_TestNet>
    static void operator delete(void *ptr)
    {
        Allocator::DeAllocate(ptr);
    }
};

/// A suite's registered test: owns a Test_mfun built from the suite's member function.
class TestCase
{
public:
    Test *tst;

    // 0x8308CFA0: TestCase<EATest_TestTest>
    // 0x8308D180: TestCase<EATest_TestSmall>
    // 0x8308D230: TestCase<EATest_TestCOM>
    // 0x8308D2E0: TestCase<EATest_TestAngle>
    // 0x8308D390: TestCase<EATest_TestRandom>
    // 0x8308D440: TestCase<EATest_TestNet>
    // Setup and teardown default to none: every test of the game passes 0 for both, which a
    // template argument could not be deduced from.
    template <typename T>
    TestCase(T *par, const char *name, void (T::*fp)(), void (T::*fpSetup)() = 0, void (T::*fpTeardown)() = 0)
    {
        tst = new Test_mfun<T>(par, name, fp, fpSetup, fpTeardown);
    }

    // 0x8308D050
    virtual ~TestCase()
    {
        // The test was made by Test_mfun's operator new, through the framework's allocator.
        tst->~Test();
        Allocator::DeAllocate(tst);
    }

    // 0x8308D0C0
    virtual void operator()()
    {
        (*tst)();
    }

    TestSuite *GetParentSuite();

    // 0x831B8910
    void Setup()
    {
        tst->Setup();
    }

    // 0x831B8928
    void Teardown()
    {
        tst->Teardown();
    }

    // 0x8308A7D0
    static void *operator new(unsigned int size)
    {
        return Allocator::Allocate(size);
    }

    // 0x8308D0E0
    static void operator delete(void *ptr)
    {
        Allocator::DeAllocate(ptr);
    }
};

/// A suite of tests: Initialize registers the suite's test cases; the static functions run all
/// suites (up to 200), one suite or one test, reporting errors and results through the devices.
class TestSuite
{
public:
    /// One registered test, with the error it reported (message, file, line).
    struct TestList
    {
        TestCase *mpTest;
        const char *mpName;
        const char *mpError;
        const char *mpErrorFile;
        int mErrorLine;
        TestSuite::TestList *mpNextTest;

        // 0x831B98A8 (emitted in unit.cpp, which inlines Allocator::Allocate into it)
        static void *operator new(unsigned int size)
        {
            return Allocator::Allocate(size);
        }

        // not in the binary
        static void operator delete(void *ptr)
        {
            Allocator::DeAllocate(ptr);
        }
    };

private:
    const char *mpName;
    TestSuite::TestList *mpFirstTest;
    TestSuite::TestList *mpCurrentRunningTest;
    static TestSuite *TestArray[200];
    static int TestCount;

protected:
    TestSuite();

public:
    virtual void Initialize() = 0;

    virtual void Uninitialize();

    virtual ~TestSuite();

    // 0x8308A7D8
    void SuiteName(const char *name)
    {
        mpName = name;
    }

    // 0x8308A7E8
    virtual void Setup()
    {
    }

    // 0x8308A7F0
    virtual void Teardown()
    {
    }

    void Register(const char *, TestCase *);

    void SignalError(const char *, int, const char *);

    void EATESTSendBenchmark(const char *, double, double, double);

    void EATESTSendBenchmark(char *, double);

    void EATESTSendRawData(const char *, void *, unsigned int);

    static int RunAllTests();

    static int RunSingleSuite(const char *);

    static int RunSingleTest(const char *, const char *);

    static void PrintAllTests();

    void EATEST_print(const char *);

private:
    static int RunTests(const char *, const char *);
};

void ReplaceDebugDevice(IDebugDevice *);

void ReplaceOutputDevice(IOutputDevice *);

void SetTestListenerDevice(ITestListenerDevice *);

int DoTests(int, char **);

} // namespace EATest

#endif // UNIT_UNIT_H
