// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The messages the trap2 test API sends to the TRAP server (test results, short messages, the
/// terminator, data files, benchmarks, screenshot requests) and the big-endian encoding helpers.
///
/// The trap2 library shipped without debug info, so this header was rebuilt from the binary (classes and
/// layouts from the Skate 2 PDB, which the Skate 1 code matches).

#ifndef TESTAPI_COMMON_TESTAPITYPES_H
#define TESTAPI_COMMON_TESTAPITYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Trap {

/// The message type codes of the TRAP protocol (the second word of every encoded message).
enum TestAPIMessageTypes
{
    NONE = 0,
    RETURN_CODE_MSG = 1,
    SHORT_MSG = 2,
    TERMINATION_MSG = 4,
    DATA_FILE_MSG = 7,
    BENCHMARK_MSG = 8,
    SCREENSHOT_MSG = 11
};

/// A value in the server's (big-endian) byte order; the host functions are in TestAPIImpl.cpp.
int Endian(int);

/// Stores an int big-endian at dest (unaligned).
void EndianIntCopy(char *, int);

/// Stores a double big-endian at dest.
void EndianDoubleCopy(char *, double);

/// Base of the encoded messages: type and test id, and the size of the common header (the RWORD
/// marker, the type and the test id) that each Encode writes first.
class ITestAPIMessage
{
protected:
    int HEADER_SIZE;
    Trap::TestAPIMessageTypes mMsgType;
    int mTestId;

public:
    // 0x831BC0B8
    ITestAPIMessage(Trap::TestAPIMessageTypes msgType, int testId)
    : HEADER_SIZE(12)
    , mMsgType(msgType)
    , mTestId(testId)
    {
    }

    // 0x831BC0A0
    ITestAPIMessage()
    : HEADER_SIZE(12)
    {
    }

    virtual ~ITestAPIMessage();

    virtual int GetEncodedSize() = 0;

    virtual void Encode(void *, int) = 0;

    virtual Trap::TestAPIMessageTypes GetType();

    virtual int GetTestId();
};

/// The result code of one test with its test info and description.
class ReturnCodeMsg : public Trap::ITestAPIMessage
{
    int mResultCode;
    char *mTestInfo;
    char *mDescription;

public:
    ReturnCodeMsg(int, int, const char *, const char *);

    ReturnCodeMsg();

    virtual ~ReturnCodeMsg();

    virtual int GetEncodedSize();

    virtual void Encode(void *, int);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete(void *);

    static void operator delete[](void *);
};

/// A text message with a warning level.
class ShortMsg : public Trap::ITestAPIMessage
{
    char *mMsg;
    int mWarningLevel;

public:
    ShortMsg(int, const char *, int);

    ShortMsg();

    virtual ~ShortMsg();

    virtual int GetEncodedSize();

    virtual void Encode(void *, int);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete(void *);

    static void operator delete[](void *);
};

/// The end of a test run: the overall result and optional test info.
class TerminatorMsg : public Trap::ITestAPIMessage
{
    int mTestResult;
    char *mTestInfo;

public:
    TerminatorMsg(int, int, const char *);

    TerminatorMsg();

    virtual ~TerminatorMsg();

    virtual int GetEncodedSize();

    virtual void Encode(void *, int);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete(void *);

    static void operator delete[](void *);
};

/// A block of raw data the server saves under a file name.
class DataFileMsg : public Trap::ITestAPIMessage
{
    char *mFilename;
    int mDataSize;
    void *mData;

public:
    DataFileMsg(int, const char *, unsigned int, void *);

    DataFileMsg();

    virtual ~DataFileMsg();

    virtual int GetEncodedSize();

    virtual void Encode(void *, int);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete(void *);

    static void operator delete[](void *);
};

/// A benchmark result with its accepted range, name and description.
class BenchMarkMsg : public Trap::ITestAPIMessage
{
    double mResult;
    double mLow;
    double mHigh;
    char *mBenchMarkName;
    char *mDescription;

public:
    BenchMarkMsg(int, double, const char *, const char *, double, double);

    BenchMarkMsg();

    virtual ~BenchMarkMsg();

    virtual int GetEncodedSize();

    virtual void Encode(void *, int);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete(void *);

    static void operator delete[](void *);
};

/// Asks the server to save a screenshot under a name.
class RequestScreenShotMsg : public Trap::ITestAPIMessage
{
    char *mScreenShotName;

public:
    RequestScreenShotMsg(int, const char *);

    RequestScreenShotMsg();

    virtual ~RequestScreenShotMsg();

    virtual int GetEncodedSize();

    virtual void Encode(void *, int);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete(void *);

    static void operator delete[](void *);
};

} // namespace Trap

#endif // TESTAPI_COMMON_TESTAPITYPES_H
