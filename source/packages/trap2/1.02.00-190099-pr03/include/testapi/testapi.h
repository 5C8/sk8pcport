// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TRAP test API: reports test results, benchmarks, messages and raw data to the TRAP server.

#ifndef TESTAPI_TESTAPI_H
#define TESTAPI_TESTAPI_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Trap {

/// Collects the results of a test run (test results, benchmarks, short messages, raw data) and
/// sends them to the TRAP server; the implementation (PrivateClass) is in the trap2 library.
class TestAPI
{
public:
    /// The hooks the test API allocates, prints and asserts through; the defaults use operator
    /// new/delete, print the formatted text, and print the message and exit on a failed assert.
    class ITestAPIOverrider
    {
    public:
        virtual ~ITestAPIOverrider()
        {
        }

        virtual void *Alloc(unsigned int size, const char *name);

        virtual void Free(void *p);

        virtual void Print(const char *format, ...);

        virtual void Assert(bool condition, const char *message);
    };

    class PrivateClass;
private:
    TestAPI::PrivateClass *mPrivateImpl;

public:
    TestAPI(int &, char **&);

    TestAPI();

    ~TestAPI();

    void SetParameters(const int, const char *, const int);

    void AddNewTestResult(const char *, const int, const char *);

    void Release(int);

    bool ConnectAndSendTestResults(int, const char *);

    void AddNewBenchMark(const char *, double, const char *, double, double);

    void AddShortMsg(const char *, const int);

    bool SendBackData(const void *, const unsigned int, const char *);

    static void SetTestAPIOverrider(TestAPI::ITestAPIOverrider *);

    static TestAPI::ITestAPIOverrider *GetTestAPIOverrider();

    static void *operator new(unsigned int);

    static void operator delete(void *);
};

} // namespace Trap

#endif // TESTAPI_TESTAPI_H
