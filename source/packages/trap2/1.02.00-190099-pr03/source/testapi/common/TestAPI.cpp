// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trap::TestAPI: collects a test run's results and sends them to the TRAP server as encoded
/// messages (the server address comes from the command line or SetParameters).
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters, locals and statics from the Skate 2 PDB; functions in Skate 2's line order).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testapi/testapi.h"
#include "testapicomm.h"
#include "testapiparsecmdline.h"
#include "testapitypes.h"

namespace Trap {

/// The test run's state: the test id and server address, the message counter, whether the
/// terminator was sent, and the connection (made on the first message).
class TestAPI::PrivateClass
{
public:
    int mTestID;
    int mPort;
    int mNumOfMsgs;
    bool mIsComplete;
    Trap::TestAPIComm *mComm;
    char mServer_ip[25];
    int mMsgId;
    static Trap::TestAPI::ITestAPIOverrider *mTestAPIOverrider;

    /**
      \brief No connection yet; the server address defaults to "0.0.0.0" (wait for the server).
    */
    // 0x831BAA20
    PrivateClass()
    : mTestID(0)
    , mPort(0)
    , mNumOfMsgs(0)
    , mIsComplete(false)
    , mComm(NULL)
    , mMsgId(0)
    {
        strcpy(mServer_ip, "0.0.0.0");
    }

    /**
      \brief Closes the connection.
    */
    // 0x831BB098
    ~PrivateClass()
    {
        if (mComm != NULL && mTestAPIOverrider != NULL)
        {
            delete mComm;
            mComm = NULL;
        }
    }

    void Connect();

    bool CheckAndSendMsgs(Trap::ITestAPIMessage *);

    /**
      \brief Allocates the object through the test API's allocator.
      \param size  The object size.
      \return      The memory.
    */
    // 0x831BAA50
    static void *operator new(unsigned int size)
    {
        return mTestAPIOverrider->Alloc(size, "TestAPIPrivate");
    }

    /**
      \brief Frees an object allocated by operator new.
      \param ptr  The memory.
    */
    // 0x831BAA78
    static void operator delete(void *ptr)
    {
        mTestAPIOverrider->Free(ptr);
    }
};

// 0x845AB440 (TestAPI.obj)
TestAPI::ITestAPIOverrider *TestAPI::PrivateClass::mTestAPIOverrider;

/**
  \brief Opens the connection to the server unless it is open.
*/
// 0x831BAAE8
void TestAPI::PrivateClass::Connect()
{
    if (mComm == NULL)
    {
        mComm = new TestAPIComm(mServer_ip, mPort);
    }
}

/**
  \brief Encodes a message and sends it to the server (connecting first if needed); the
         terminator message completes the run.
  \param testAPIMsg  The message.
  \return            true.
*/
// 0x831BB100
bool TestAPI::PrivateClass::CheckAndSendMsgs(ITestAPIMessage *testAPIMsg)
{
    Connect();

    const int size = testAPIMsg->GetEncodedSize();
    void *buffer = mTestAPIOverrider->Alloc(size, "sendbuffer");
    testAPIMsg->Encode(buffer, size);
    mComm->SendMsg(buffer, size);

    if (testAPIMsg->GetType() == TERMINATION_MSG)
    {
        mIsComplete = true;
    }

    mTestAPIOverrider->Free(buffer);
    return true;
}

/**
  \brief Sends the terminator if it was not sent (as a pass) and closes the connection.
*/
// 0x831BB5A0
TestAPI::~TestAPI()
{
    Release(0);
}

/**
  \brief Reads the server parameters from the program's arguments: "-trap <test id> <server ip>
         <port>" as the first argument (or the second, after the program name) connects to the
         server, and the four (or five) arguments are taken off the list. With no arguments, the
         title's command line is parsed into a static argument list first.
  \param argc  The argument count (updated).
  \param argv  The arguments (updated).
*/
// 0x831BAB48
TestAPI::TestAPI(int &argc, char **&argv)
: mPrivateImpl(NULL)
{
    if (PrivateClass::mTestAPIOverrider == NULL)
    {
        PrivateClass::mTestAPIOverrider = new ITestAPIOverrider;
    }

    if (argc <= 1)
    {
        static char argArray[16][128];
        static char *argPtrs[16];

        for (int i = 0; i < 16; ++i)
        {
            argPtrs[i] = argArray[i];
            argPtrs[i][0] = '\0';
        }
        argv = argPtrs;
        Parse_CommandLine(argc, argPtrs);
    }

    if (argc >= 5 && strcmp(argv[1], "-trap") == 0)
    {
        mPrivateImpl = new PrivateClass;
        mPrivateImpl->mTestID = atoi(argv[2]);
        strcpy(mPrivateImpl->mServer_ip, argv[3]);
        mPrivateImpl->mPort = atoi(argv[4]);
        argv += 4;
        argc -= 4;
        mPrivateImpl->Connect();
    }

    if (argc >= 6 && strcmp(argv[2], "-trap") == 0)
    {
        mPrivateImpl = new PrivateClass;
        mPrivateImpl->mTestID = atoi(argv[3]);
        strcpy(mPrivateImpl->mServer_ip, argv[4]);
        mPrivateImpl->mPort = atoi(argv[5]);
        argv += 5;
        argc -= 5;
        mPrivateImpl->Connect();
    }
}

/**
  \brief Sets the server parameters directly and connects.
  \param testId  The test id.
  \param ip      The server's address.
  \param port    The server's port.
*/
// 0x831BAEB0
void TestAPI::SetParameters(const int testId, const char *ip, const int port)
{
    mPrivateImpl = new PrivateClass;
    mPrivateImpl->mTestID = testId;
    mPrivateImpl->mPort = port;
    strcpy(mPrivateImpl->mServer_ip, ip);
    mPrivateImpl->Connect();
}

/**
  \brief A test API without a server (until SetParameters).
*/
// 0x831BB200
TestAPI::TestAPI()
: mPrivateImpl(NULL)
{
    if (PrivateClass::mTestAPIOverrider == NULL)
    {
        PrivateClass::mTestAPIOverrider = new ITestAPIOverrider;
    }
}

/**
  \brief Sends one test result.
  \param testInfo     Test info text.
  \param resultCode   The result code.
  \param description  Description text.
*/
// 0x831BB288
void TestAPI::AddNewTestResult(const char *testInfo, const int resultCode, const char *description)
{
    if (mPrivateImpl != NULL)
    {
        ReturnCodeMsg returnCodeMsg(mPrivateImpl->mMsgId, resultCode, testInfo, description);
        mPrivateImpl->CheckAndSendMsgs(&returnCodeMsg);
        ++mPrivateImpl->mMsgId;
    }
}

/**
  \brief Sends one benchmark result.
  \param benchMarkName  The benchmark name.
  \param result         The measured value.
  \param miscData       Description text.
  \param low            Lowest accepted value.
  \param high           Highest accepted value.
*/
// 0x831BB2F8
void TestAPI::AddNewBenchMark(const char *benchMarkName, double result, const char *miscData, double low,
                              double high)
{
    if (mPrivateImpl != NULL)
    {
        BenchMarkMsg benchMarkMsg(mPrivateImpl->mMsgId, result, benchMarkName, miscData, low, high);
        mPrivateImpl->CheckAndSendMsgs(&benchMarkMsg);
    }
}

/**
  \brief Sends a text message.
  \param msg           The text.
  \param warningLevel  Its warning level.
*/
// 0x831BB358
void TestAPI::AddShortMsg(const char *msg, const int warningLevel)
{
    if (mPrivateImpl != NULL)
    {
        ShortMsg shortMsg(mPrivateImpl->mMsgId, msg, warningLevel);
        mPrivateImpl->CheckAndSendMsgs(&shortMsg);
    }
}

/**
  \brief Sends a block of data for the server to save.
  \param data      The data.
  \param size      Its size in bytes.
  \param fileName  The name to save it under.
  \return          Whether it was sent (false without a server).
*/
// 0x831BB3B8
bool TestAPI::SendBackData(const void *data, const unsigned int size, const char *fileName)
{
    bool sent = false;
    if (mPrivateImpl != NULL)
    {
        DataFileMsg dataFileMsg(mPrivateImpl->mMsgId, fileName, size, (void *)data);
        sent = mPrivateImpl->CheckAndSendMsgs(&dataFileMsg);
    }
    return sent;
}

/**
  \brief Sends the terminator: the end of the test run with its overall result.
  \param testResult  The overall result.
  \param testInfo    Test info text (may be NULL).
  \return            Whether it was sent (false without a server).
*/
// 0x831BB428
bool TestAPI::ConnectAndSendTestResults(int testResult, const char *testInfo)
{
    bool sent = false;
    if (mPrivateImpl != NULL)
    {
        TerminatorMsg terminatorMsg(mPrivateImpl->mMsgId, testResult, testInfo);
        sent = mPrivateImpl->CheckAndSendMsgs(&terminatorMsg);
    }
    return sent;
}

/**
  \brief Ends the test run: sends the terminator unless it was sent, then frees the state.
  \param testResult  The overall result for the terminator.
*/
// 0x831BB508
void TestAPI::Release(int testResult)
{
    if (mPrivateImpl != NULL)
    {
        if (!mPrivateImpl->mIsComplete)
        {
            ConnectAndSendTestResults(testResult, NULL);
        }

        delete mPrivateImpl;
        mPrivateImpl = NULL;
    }
}

/**
  \brief Installs the allocation/print/assert hooks; only one may be set (and only before the
         first test API is made, which installs the defaults).
  \param overrider  The hooks.
*/
// 0x831BAFA8
void TestAPI::SetTestAPIOverrider(TestAPI::ITestAPIOverrider *overrider)
{
    if (PrivateClass::mTestAPIOverrider == NULL)
    {
        PrivateClass::mTestAPIOverrider = overrider;
    }
    else
    {
        PrivateClass::mTestAPIOverrider->Print("Overrider already Set\n");
    }
}

/**
  \brief The installed hooks.
  \return  The overrider (NULL before the first test API is made).
*/
// 0x831BAFE0
TestAPI::ITestAPIOverrider *TestAPI::GetTestAPIOverrider()
{
    return PrivateClass::mTestAPIOverrider;
}

/**
  \brief Allocates a test API through the hooks (installing the defaults if none are set).
  \param size  The object size.
  \return      The memory.
*/
// 0x831BAFF0
void *TestAPI::operator new(unsigned int size)
{
    if (PrivateClass::mTestAPIOverrider == NULL)
    {
        PrivateClass::mTestAPIOverrider = new ITestAPIOverrider;
    }

    return PrivateClass::mTestAPIOverrider->Alloc(size, "TestAPI");
}

/**
  \brief Frees a test API allocated by operator new.
  \param ptr  The memory.
*/
// 0x831BB078
void TestAPI::operator delete(void *ptr)
{
    PrivateClass::mTestAPIOverrider->Free(ptr);
}

} // namespace Trap
