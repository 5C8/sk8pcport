// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::TestApiDevice: the EATest result listener that reports through the TRAP test API.

#ifndef TESTAPI_TESTAPIDEVICE_H
#define TESTAPI_TESTAPIDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unit/unit.h"

namespace Trap {

class TestAPI;

} // namespace Trap

namespace EATest {

/// Passes the unit test framework's results (test results, benchmarks, raw data) on to a
/// Trap::TestAPI, counting the failed tests (mNumOfFailures); built from the program's arguments.
class TestApiDevice : public ITestListenerDevice
{
    static int mNumOfFailures;
    Trap::TestAPI *mTestApi;

public:
    TestApiDevice(int &, char **&);

    TestApiDevice();

    virtual ~TestApiDevice();

    virtual void Initialize();

    void InitializeParameters(int, char *, int);

    virtual void AddNewTestResult(char *, bool, char *);

    virtual void AddNewTestResult(char *, double);

    virtual void AddBenchmarkResult(const char *, double, double, double);

    virtual void AddRawData(const char *, void *, unsigned int);

    virtual void ReleaseTests();
};

} // namespace EATest

#endif // TESTAPI_TESTAPIDEVICE_H
