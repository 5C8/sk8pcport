// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest unit test framework core: the allocator hook, the device globals, test suite
/// registration, and the runners that execute the suites and report their results.
///
/// The unit library shipped without debug info, so this file was rebuilt from the binary (names of
/// statics, parameters and locals from the Skate 2 PDB). Skate 2 links the same unit 1.04.00 (its
/// RunTests assert is on line 453 as here), so the functions follow its line order; the ones Skate 2
/// did not link come where the binary's addresses put them.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unit/unit.h"
#include "printfoutputdevice.h"
#include "textdebugdevice.h"
#include "xmldebugdevice.h"
#include "parsecmdline.h"

namespace EATest {

/// The schema the report's "unit:" namespace refers to.
const char *unitWebSite = "http://framework.worldwide.ea.com/package.aspx?id=30";

TestSuite *TestSuite::TestArray[200];

/// The devices the runners report through (the defaults below when none was set).
IDebugDevice *gDebugOutput = NULL;
IOutputDevice *gOutputDevice = NULL;
ITestListenerDevice *gTestListenerDevice = NULL;

/// Set by -x: EATEST_print writes through the debug device (as an XML comment) instead of the
/// output device.
bool xmlDebug = false;

/// The allocator installed by Allocator::SetAllocator; NULL uses global new and delete.
static Allocator *Alloc = NULL;

int TestSuite::TestCount = 0;

/// The default debug devices (XML for listing tests, text for running them) and output device.
static XMLDebugDevice gXMLDebugDevice;
static TextDebugDevice gDefaultDebugDevice;
static PrintfOutputDevice gDefaultOutputDevice;

/**
  \brief The test program's entry point: parses the options (from the title's command line when
         none were passed) and lists or runs the tests.
  \param argc  The number of arguments, the program name included.
  \param argv  The arguments.
  \return      The number of tests that failed, 0 after listing the tests, -1 on a usage error.
*/
// 0x831B9A78
int DoTests(int argc, char **argv)
{
    char sTestSuiteName[256];
    int argCount = argc;
    char sTestCaseName[256];
    if (argCount <= 1)
    {
        // No arguments: take them (and their count) from the title's command line.
        char argArray[16][64];
        char *argPtrs[16];

        for (int i = 0; i < 16; ++i)
        {
            argPtrs[i] = argArray[i];
            *argPtrs[i] = '\0';
        }
        argv = argPtrs;
        Parse_CommandLine(argCount, argPtrs);
    }

    int result = 0;
    bool usageError = false;
    bool listTests = false;
    bool runTest = false;
    bool runSuite = false;

    for (int i = 1; i < argCount; ++i)
    {
        if (strcmp(argv[i], "-x") == 0)
        {
            xmlDebug = true;
            if (gDebugOutput == NULL)
                gDebugOutput = &gXMLDebugDevice;
        }
        else if (strcmp(argv[i], "-v") == 0)
        {
            if (gDebugOutput == NULL)
                gDebugOutput = &gDefaultDebugDevice;
            gDebugOutput->SetVerbose(true);
        }
        else if (strcmp(argv[i], "-l") == 0)
        {
            gDebugOutput = &gXMLDebugDevice;
            listTests = true;
        }
        else if (strcmp(argv[i], "-t") == 0)
        {
            if (++i >= argCount)
            {
                usageError = true;
                break;
            }
            runTest = true;
            strncpy(sTestCaseName, argv[i], sizeof(sTestCaseName));
        }
        else if (strcmp(argv[i], "-s") == 0)
        {
            if (++i >= argCount)
            {
                usageError = true;
                break;
            }
            runSuite = true;
            strncpy(sTestSuiteName, argv[i], sizeof(sTestSuiteName));
        }
        else
        {
            usageError = true;
            break;
        }
    }

    // -t names a test of the suite -s names.
    if (runTest && !runSuite)
        usageError = true;

    if (usageError)
    {
        printf("Unit Test Framework USAGE:\n"
               "    -v - verbose mode.\n"
               "    -x - xml mode. All pass & fail results are output. Overrides -v.\n"
               "    -l - list test. All test suites & cases are listed. No tests are run. XML output\n"
               "    -s <name> - run only the named test suite. Can not be specified multiple\n"
               "                times.\n"
               "    -t <name> - run only the named test case. Must be combined with the -s\n"
               "                option. Can not be specified multiple times.\n");
        return -1;
    }

    if (listTests)
    {
        TestSuite::PrintAllTests();
    }
    else if (runSuite)
    {
        if (runTest)
            result = TestSuite::RunSingleTest(sTestSuiteName, sTestCaseName);
        else
            result = TestSuite::RunSingleSuite(sTestSuiteName);
    }
    else
    {
        result = TestSuite::RunAllTests();
    }
    return result;
}

/**
  \brief Allocates memory through the installed allocator, or with global new when none is set.
  \param size  The number of bytes.
  \return      The memory.
*/
// 0x831B8A50
void *Allocator::Allocate(unsigned int size)
{
    if (Alloc != NULL)
        return Alloc->DoAlloc(size);
    return ::operator new(size);
}

/**
  \brief Frees memory from Allocate.
  \param ptr  The memory.
*/
// 0x831B8A80
void Allocator::DeAllocate(void *ptr)
{
    if (Alloc != NULL)
        Alloc->DoFree(ptr);
    else
        ::operator delete(ptr);
}

/**
  \brief Installs the allocator the framework allocates its objects with.
  \param newAllocator  The allocator, or NULL for global new and delete.
*/
// 0x831B8AB0
void Allocator::SetAllocator(Allocator *newAllocator)
{
    Alloc = newAllocator;
}

/**
  \brief Replaces the debug device the runners report through.
  \param dd  The new debug device.
*/
// 0x831B8AC0
void ReplaceDebugDevice(IDebugDevice *dd)
{
    gDebugOutput = dd;
}

/**
  \brief Replaces the output device the debug device writes to.
  \param od  The new output device.
*/
// 0x831B8AD0
void ReplaceOutputDevice(IOutputDevice *od)
{
    gOutputDevice = od;
}

/**
  \brief Sets the device that receives every test result (none by default).
  \param tld  The test listener device.
*/
// 0x831B8AE0
void SetTestListenerDevice(ITestListenerDevice *tld)
{
    gTestListenerDevice = tld;
}

/**
  \brief Adds the suite to the list of suites the runners run.
*/
// 0x831B8AF0
TestSuite::TestSuite()
: mpName("Unnamed Suite"),
  mpFirstTest(NULL)
{
    TestArray[TestCount++] = this;
}

// 0x831B8B38
TestSuite::~TestSuite()
{
}

/**
  \brief Destroys the suite's registered test cases and their list entries.
*/
// 0x831B8B48
void TestSuite::Uninitialize()
{
    while (mpFirstTest != NULL)
    {
        TestList *test = mpFirstTest;
        mpFirstTest = test->mpNextTest;

        // The test case was made by TestCase's operator new, through the framework's allocator.
        test->mpTest->~TestCase();
        Allocator::DeAllocate(test->mpTest);
        delete test;
    }
}

/**
  \brief Appends a test case to the suite's list of tests.
  \param name  The test's name.
  \param m     The test case.
*/
// 0x831B99B0
void TestSuite::Register(const char *name, TestCase *m)
{
    TestList *test = new TestList;
    test->mpTest = m;
    test->mpName = name;
    test->mpError = NULL;
    test->mpErrorFile = NULL;
    test->mErrorLine = 0;
    test->mpNextTest = NULL;

    if (mpFirstTest == NULL)
    {
        mpFirstTest = test;
    }
    else
    {
        TestList *last = mpFirstTest;
        while (last->mpNextTest != NULL)
            last = last->mpNextTest;
        last->mpNextTest = test;
    }
}

/**
  \brief Records a failure of the running test and reports it as a "unit:error" element.
  \param message     What failed.
  \param linenumber  The source line of the failed check.
  \param filename    The source file of the failed check.
*/
// 0x831B8C00
void TestSuite::SignalError(const char *message, int linenumber, const char *filename)
{
    char buf[16];

    mpCurrentRunningTest->mpError = message;
    mpCurrentRunningTest->mpErrorFile = filename;
    mpCurrentRunningTest->mErrorLine = linenumber;

    gDebugOutput->OpenTag("unit:error");
    gDebugOutput->AddAttribute("filename", filename);
    sprintf(buf, "%d", linenumber);
    gDebugOutput->AddAttribute("line", buf);
    gDebugOutput->Print(message);
    gDebugOutput->CloseTag("unit:error");
}

/**
  \brief Lists every suite and its tests (names and descriptions) without running them; the
         default debug device here is the XML one.
*/
// 0x831B8CD8
void TestSuite::PrintAllTests()
{
    if (gOutputDevice == NULL)
        gOutputDevice = &gDefaultOutputDevice;
    if (gDebugOutput == NULL)
        gDebugOutput = &gXMLDebugDevice;

    gDebugOutput->SetOutputDevice(gOutputDevice);
    gOutputDevice->Open();
    gDebugOutput->Initialize();
    gDebugOutput->OpenTag("testlist");
    gDebugOutput->AddAttribute("xmlns:unit", unitWebSite);

    for (int i = 0; i < TestCount; ++i)
    {
        TestSuite *curSuite = TestArray[i];

        // Initialize registers the suite's test cases; Uninitialize destroys them again.
        curSuite->Initialize();
        gDebugOutput->OpenTag("unit:suite");
        gDebugOutput->AddAttribute("name", curSuite->mpName);

        for (TestList *test = curSuite->mpFirstTest; test != NULL; test = test->mpNextTest)
        {
            gDebugOutput->OpenTag("unit:test");
            gDebugOutput->AddAttribute("name", test->mpName);
            gDebugOutput->AddAttribute("description", test->mpTest->tst->mpName);
            gDebugOutput->CloseTag("unit:test");
        }

        gDebugOutput->CloseTag("unit:suite");
        curSuite->Uninitialize();
    }

    gDebugOutput->CloseTag("testlist");
    gOutputDevice->Close();
}

/**
  \brief Runs the registered tests and reports each result and a summary.
  \param suitename  Run only the suite of this name; NULL runs every suite.
  \param testname   Run only the test of this name; NULL runs every test of the suites run.
  \return           The number of tests that failed.
*/
// 0x831B8F00
int TestSuite::RunTests(const char *suitename, const char *testname)
{
    char out[1024];
    char name[1024];
    int nErr = 0;
    int nSucc = 0;
    int nTests = 0;

    if (gOutputDevice == NULL)
        gOutputDevice = &gDefaultOutputDevice;
    if (gDebugOutput == NULL)
        gDebugOutput = &gDefaultDebugDevice;
    if (gTestListenerDevice != NULL)
        gTestListenerDevice->Initialize();

    gDebugOutput->SetOutputDevice(gOutputDevice);
    gOutputDevice->Open();
    gDebugOutput->Initialize();
    gDebugOutput->OpenTag("testresults");
    gDebugOutput->AddAttribute("xmlns:unit", unitWebSite);

    for (int i = 0; i < TestCount; ++i)
    {
        TestSuite *curSuite = TestArray[i];
        curSuite->Initialize();
        if (suitename != NULL && strcmp(curSuite->mpName, suitename) != 0)
        {
            curSuite->Uninitialize();
            continue;
        }

        gDebugOutput->OpenTag("unit:suite");
        gDebugOutput->AddAttribute("name", curSuite->mpName);
        // mpCurrentRunningTest tells SignalError which test failed.
        for (curSuite->mpCurrentRunningTest = curSuite->mpFirstTest; curSuite->mpCurrentRunningTest != NULL;
             curSuite->mpCurrentRunningTest = curSuite->mpCurrentRunningTest->mpNextTest)
        {
            if (testname != NULL && strcmp(curSuite->mpCurrentRunningTest->mpName, testname) != 0)
                continue;

            curSuite->mpCurrentRunningTest->mpError = NULL;
            TestCase *tc = curSuite->mpCurrentRunningTest->mpTest;

            gDebugOutput->OpenTag("unit:test");
            gDebugOutput->AddAttribute("name", curSuite->mpCurrentRunningTest->mpName);
            gDebugOutput->AddAttribute("description", curSuite->mpCurrentRunningTest->mpTest->tst->mpName);

            curSuite->Setup();
            try
            {
                tc->Setup();
                (*tc)();
            }
            catch (...)
            {
                gDebugOutput->Print("An unhandled exception occured!\n");
                curSuite->SignalError("TestCase has thrown an exception", 0, "");
            }
            tc->Teardown();
            curSuite->Teardown();
            sprintf(name, "%s - %s - %s", curSuite->mpName, curSuite->mpCurrentRunningTest->mpName,
                    curSuite->mpCurrentRunningTest->mpTest->tst->mpName);

            // A test passed when it signalled no error.
            if (curSuite->mpCurrentRunningTest->mpError == NULL)
            {
                ++nSucc;
                if (gTestListenerDevice != NULL)
                    gTestListenerDevice->AddNewTestResult(name, true, NULL);
            }
            else
            {
                ++nErr;
                if (gTestListenerDevice != NULL)
                {
                    sprintf(out, "%s in %s(%d)", curSuite->mpCurrentRunningTest->mpError,
                            curSuite->mpCurrentRunningTest->mpErrorFile, curSuite->mpCurrentRunningTest->mErrorLine);
                    gTestListenerDevice->AddNewTestResult(name, false, out);
                }
            }

            ++nTests;
            gDebugOutput->CloseTag("unit:test");
        }

        gDebugOutput->CloseTag("unit:suite");
        curSuite->Uninitialize();
    }

    assert(nErr+nSucc == nTests);

    gDebugOutput->OpenTag("unit:summary");

    gDebugOutput->OpenTag("unit:totaltests");
    sprintf(out, "%d", nTests);
    gDebugOutput->Print(out);
    gDebugOutput->CloseTag("unit:totaltests");

    gDebugOutput->OpenTag("unit:testspassed");
    sprintf(out, "%d", nSucc);
    gDebugOutput->Print(out);
    gDebugOutput->CloseTag("unit:testspassed");

    gDebugOutput->OpenTag("unit:testsfailed");
    sprintf(out, "%d", nErr);
    gDebugOutput->Print(out);
    gDebugOutput->CloseTag("unit:testsfailed");

    gDebugOutput->CloseTag("unit:summary");

    if (gTestListenerDevice != NULL)
        gTestListenerDevice->ReleaseTests();

    gDebugOutput->CloseTag("testresults");
    gOutputDevice->Close();
    return nErr;
}

/**
  \brief Reports a benchmark value as a "unit:benchmark" element.
  \param name   The benchmark.
  \param value  The measured value.
*/
// 0x831B9590
void TestSuite::EATESTSendBenchmark(char *name, double value)
{
    char buf[128];

    if (gTestListenerDevice != NULL)
        gTestListenerDevice->AddNewTestResult(name, value);

    gDebugOutput->OpenTag("unit:benchmark");
    gDebugOutput->AddAttribute("name", name);
    sprintf(buf, "%f", value);
    gDebugOutput->AddAttribute("value", buf);
    gDebugOutput->CloseTag("unit:benchmark");
}

/**
  \brief Reports a benchmark value with its expected range as a "unit:benchmark" element.
  \param name   The benchmark.
  \param value  The measured value.
  \param low    The lowest expected value.
  \param high   The highest expected value.
*/
// 0x831B9660
void TestSuite::EATESTSendBenchmark(const char *name, double value, double low, double high)
{
    char buf[128];

    if (gTestListenerDevice != NULL)
        gTestListenerDevice->AddBenchmarkResult(name, value, low, high);

    gDebugOutput->OpenTag("unit:benchmark");
    gDebugOutput->AddAttribute("name", name);
    sprintf(buf, "%f", value);
    gDebugOutput->AddAttribute("value", buf);
    sprintf(buf, "%f", low);
    gDebugOutput->AddAttribute("low", buf);
    sprintf(buf, "%f", high);
    gDebugOutput->AddAttribute("high", buf);
    gDebugOutput->CloseTag("unit:benchmark");
}

/**
  \brief Hands raw data to the test listener (to be saved) and reports it as a "unit:savedfile"
         element.
  \param savename  The name to save the data under.
  \param data      The data.
  \param size      Its size in bytes.
*/
// 0x831B97B0
void TestSuite::EATESTSendRawData(const char *savename, void *data, unsigned int size)
{
    if (gTestListenerDevice != NULL)
        gTestListenerDevice->AddRawData(savename, data, size);

    gDebugOutput->OpenTag("unit:savedfile");
    gDebugOutput->AddAttribute("name", savename);
    gDebugOutput->CloseTag("unit:savedfile");
}

/**
  \brief Prints a message from a test as an XML comment, through the debug device in XML mode
         (-x), else straight to the output device.
  \param message  The message.
*/
// 0x831B9840
void TestSuite::EATEST_print(const char *message)
{
    char buf[128];

    sprintf(buf, "<!-- %s -->", message);
    if (xmlDebug)
        gDebugOutput->Print(buf);
    else
        gOutputDevice->Print(buf);
}

/**
  \brief Runs every test of every suite.
  \return  The number of tests that failed.
*/
// 0x831B9A58
int TestSuite::RunAllTests()
{
    return RunTests(NULL, NULL);
}

/**
  \brief Runs one test of one suite.
  \param suitename  The suite.
  \param testname   The test.
  \return           The number of tests that failed.
*/
// 0x831B9A68
int TestSuite::RunSingleTest(const char *suitename, const char *testname)
{
    return RunTests(suitename, testname);
}

/**
  \brief Runs every test of one suite.
  \param suitename  The suite.
  \return           The number of tests that failed.
*/
// 0x831B9A70
int TestSuite::RunSingleSuite(const char *suitename)
{
    return RunTests(suitename, NULL);
}

} // namespace EATest
