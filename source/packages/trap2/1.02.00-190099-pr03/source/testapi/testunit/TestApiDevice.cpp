// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::TestApiDevice: passes the unit test framework's results on to the TRAP test API.
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters from the Skate 2 PDB; the layout is a reconstruction).

#include "testapi/testapi.h"
#include "testapi/testapidevice.h"

namespace EATest {

// 0x845ABC88
int TestApiDevice::mNumOfFailures;

/**
  \brief A device without a server (Trap::TestAPI::SetParameters through InitializeParameters).
*/
// 0x831BB628
TestApiDevice::TestApiDevice()
{
    mTestApi = new Trap::TestAPI();
}

/**
  \brief A device whose test API reads the server parameters from the program's arguments.
  \param argc  The argument count (the test API takes its arguments off).
  \param argv  The arguments.
*/
// 0x831BB688
TestApiDevice::TestApiDevice(int &argc, char **&argv)
{
    mTestApi = new Trap::TestAPI(argc, argv);
}

/**
  \brief Nothing to initialize.
*/
// 0x831BB6F0
void TestApiDevice::Initialize()
{
}

/**
  \brief Sets the server parameters and connects.
  \param testId  The test id.
  \param ip      The server's address.
  \param port    The server's port.
*/
// 0x831BB6F8
void TestApiDevice::InitializeParameters(int testId, char *ip, int port)
{
    mTestApi->SetParameters(testId, ip, port);
}

/**
  \brief Reports a test result (result code 0 for a pass, 1 for a failure) and counts failures.
  \param description         The test description.
  \param success             Whether the test passed.
  \param failuredescription  What failed.
*/
// 0x831BB700
void TestApiDevice::AddNewTestResult(char *description, bool success, char *failuredescription)
{
    mTestApi->AddNewTestResult(description, !success, failuredescription);
    if (!success)
    {
        ++mNumOfFailures;
    }
}

/**
  \brief Reports a measured value as a benchmark without a range.
  \param description  The value's name.
  \param value        The value.
*/
// 0x831BB750
void TestApiDevice::AddNewTestResult(char *description, double value)
{
    mTestApi->AddNewBenchMark(description, value, 0, 0.0, 0.0);
}

/**
  \brief Reports a benchmark result with its accepted range.
  \param name   The benchmark name.
  \param value  The measured value.
  \param low    Lowest accepted value.
  \param high   Highest accepted value.
*/
// 0x831BB768
void TestApiDevice::AddBenchmarkResult(const char *name, double value, double low, double high)
{
    mTestApi->AddNewBenchMark(name, value, 0, low, high);
}

/**
  \brief Sends a block of data for the server to save.
  \param savename  The name to save it under.
  \param data      The data.
  \param size      Its size in bytes.
*/
// 0x831BB778
void TestApiDevice::AddRawData(const char *savename, void *data, unsigned int size)
{
    mTestApi->SendBackData(data, size, savename);
}

/**
  \brief Ends the test run (the number of failures is the overall result) and frees the test API.
*/
// 0x831BB7E0
void TestApiDevice::ReleaseTests()
{
    if (mTestApi != 0)
    {
        mTestApi->Release(mNumOfFailures);
        delete mTestApi;
        mTestApi = 0;
    }
}

/**
  \brief Ends the test run if ReleaseTests was not called.
*/
// 0x831BB850
TestApiDevice::~TestApiDevice()
{
    if (mTestApi != 0)
    {
        mTestApi->Release(mNumOfFailures);
        delete mTestApi;
        mTestApi = 0;
    }
}

} // namespace EATest
