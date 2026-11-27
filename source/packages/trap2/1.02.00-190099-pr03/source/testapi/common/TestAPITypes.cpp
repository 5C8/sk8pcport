// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The trap2 test API's messages: construction (copies of the strings in the test API's memory),
/// encoded sizes and encoding into the TRAP server's big-endian wire format.
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters from the Skate 2 PDB; the layout is a reconstruction).

#include <string.h>
#include "testapi/testapi.h"
#include "testapitypes.h"

namespace Trap {

// 0x841F7370: dynamic initializer
/// The marker word that starts every encoded message (0xFF00FF00 in the server's byte order).
const int RWORD = Endian(0xFF00FF00);

/**
  \brief Destroys the message.
*/
// 0x831BC0D8
ITestAPIMessage::~ITestAPIMessage()
{
}

/**
  \brief The message type.
  \return  The type code.
*/
// 0x831BC0E8
TestAPIMessageTypes ITestAPIMessage::GetType()
{
    return mMsgType;
}

/**
  \brief The id of the test the message belongs to.
  \return  The test id.
*/
// 0x831BC0F0
int ITestAPIMessage::GetTestId()
{
    return mTestId;
}

/**
  \brief Builds a test result message, copying the strings.
  \param testId       The test id.
  \param resultCode   The test's result code.
  \param testInfo     Test info text (may be NULL).
  \param description  Description text (may be NULL).
*/
// 0x831BC0F8
ReturnCodeMsg::ReturnCodeMsg(int testId, int resultCode, const char *testInfo, const char *description)
: mResultCode(resultCode)
{
    mTestId = testId;
    mMsgType = RETURN_CODE_MSG;
    mTestInfo = NULL;
    mDescription = NULL;

    if (testInfo != NULL)
    {
        const unsigned int length = strlen(testInfo);
        mTestInfo = (char *)TestAPI::GetTestAPIOverrider()->Alloc(length + 1, "TestInfo");
        memcpy(mTestInfo, testInfo, length);
        mTestInfo[length] = '\0';
    }

    if (description != NULL)
    {
        const unsigned int length = strlen(description);
        mDescription = (char *)TestAPI::GetTestAPIOverrider()->Alloc(length + 1, "Description");
        memcpy(mDescription, description, length);
        mDescription[length] = '\0';
    }
}

/**
  \brief Frees the copied strings.
*/
// 0x831BC218
ReturnCodeMsg::~ReturnCodeMsg()
{
    if (mTestInfo != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mTestInfo);
    }
    if (mDescription != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mDescription);
    }
}

/**
  \brief Size of the encoded message: the header, the result code and the two strings with
         their lengths.
  \return  The size in bytes.
*/
// 0x831BC2A0
int ReturnCodeMsg::GetEncodedSize()
{
    int testInfoLength = 0;
    int descriptionLength = 0;

    if (mTestInfo != NULL)
    {
        testInfoLength = strlen(mTestInfo);
    }
    if (mDescription != NULL)
    {
        descriptionLength = strlen(mDescription);
    }

    return HEADER_SIZE + sizeof(int) + sizeof(int) + testInfoLength + sizeof(int) + descriptionLength;
}

/**
  \brief Encodes the message: RWORD, type, test id, result code, then each string as its length
         and bytes (no terminator).
  \param buffer   Where to encode (at least GetEncodedSize() bytes).
  \param maxSize  The buffer size.
*/
// 0x831BC318
void ReturnCodeMsg::Encode(void *buffer, int maxSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(buffer != NULL, "buffer is NULL pointer");
    const bool fits = maxSize >= GetEncodedSize();
    TestAPI::GetTestAPIOverrider()->Assert(fits, "buffer too small for message");

    int testInfoLength = 0;
    int descriptionLength = 0;
    if (mTestInfo != NULL)
    {
        testInfoLength = strlen(mTestInfo);
    }
    if (mDescription != NULL)
    {
        descriptionLength = strlen(mDescription);
    }

    char *out = (char *)buffer;
    *(int *)out = RWORD;
    out += sizeof(int);
    EndianIntCopy(out, RETURN_CODE_MSG);
    out += sizeof(int);
    EndianIntCopy(out, mTestId);
    out += sizeof(int);
    EndianIntCopy(out, mResultCode);
    out += sizeof(int);

    EndianIntCopy(out, testInfoLength);
    out += sizeof(int);
    if (testInfoLength != 0)
    {
        memcpy(out, mTestInfo, testInfoLength);
        out += testInfoLength;
    }

    EndianIntCopy(out, descriptionLength);
    out += sizeof(int);
    if (descriptionLength != 0)
    {
        memcpy(out, mDescription, descriptionLength);
    }
}

/**
  \brief Allocates the message from the test API's allocator.
  \param size  The object size.
  \return      The memory.
*/
// 0x831BC498
void *ReturnCodeMsg::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "return code msg");
}

/**
  \brief Allocates an array of messages from the test API's allocator.
  \param size  The array size.
  \return      The memory.
*/
// 0x831BC4E0
void *ReturnCodeMsg::operator new[](unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "return code msg");
}

/**
  \brief Frees a message.
  \param ptr  The memory.
*/
// 0x831BC528
void ReturnCodeMsg::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Frees an array of messages.
  \param ptr  The memory.
*/
// 0x831BC568
void ReturnCodeMsg::operator delete[](void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Builds a text message, copying the text.
  \param testId        The test id.
  \param msg           The text (required).
  \param warningLevel  Its warning level.
*/
// 0x831BC5A8
ShortMsg::ShortMsg(int testId, const char *msg, int warningLevel)
: mWarningLevel(warningLevel)
{
    TestAPI::GetTestAPIOverrider()->Assert(msg != NULL, "missing message field");
    mTestId = testId;
    mMsgType = SHORT_MSG;

    const unsigned int length = strlen(msg);
    mMsg = (char *)TestAPI::GetTestAPIOverrider()->Alloc(length + 1, "ShortMsg");
    memcpy(mMsg, msg, length);
    mMsg[length] = '\0';
}

/**
  \brief Frees the copied text.
*/
// 0x831BC678
ShortMsg::~ShortMsg()
{
    if (mMsg != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mMsg);
    }
}

/**
  \brief Size of the encoded message: the header, the warning level and the text with its length.
  \return  The size in bytes.
*/
// 0x831BC6E0
int ShortMsg::GetEncodedSize()
{
    return HEADER_SIZE + sizeof(int) + sizeof(int) + strlen(mMsg);
}

/**
  \brief Encodes the message: RWORD, type, test id, warning level, text length and text.
  \param buffer   Where to encode (at least GetEncodedSize() bytes).
  \param maxSize  The buffer size.
*/
// 0x831BC718
void ShortMsg::Encode(void *buffer, int maxSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(buffer != NULL, "buffer is NULL pointer");
    const bool fits = maxSize >= GetEncodedSize();
    TestAPI::GetTestAPIOverrider()->Assert(fits, "buffer too small for message");
    TestAPI::GetTestAPIOverrider()->Assert(mMsg != NULL, "Attempt to encode before setting values");

    const unsigned int msgLength = strlen(mMsg);

    char *out = (char *)buffer;
    *(int *)out = RWORD;
    out += sizeof(int);
    EndianIntCopy(out, SHORT_MSG);
    out += sizeof(int);
    EndianIntCopy(out, mTestId);
    out += sizeof(int);
    EndianIntCopy(out, mWarningLevel);
    out += sizeof(int);
    EndianIntCopy(out, msgLength);
    out += sizeof(int);
    memcpy(out, mMsg, msgLength);
}

/**
  \brief Allocates the message from the test API's allocator.
  \param size  The object size.
  \return      The memory.
*/
// 0x831BC850
void *ShortMsg::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "ShortMsg");
}

/**
  \brief Allocates an array of messages from the test API's allocator.
  \param size  The array size.
  \return      The memory.
*/
// 0x831BC898
void *ShortMsg::operator new[](unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "ShortMsg");
}

/**
  \brief Frees a message.
  \param ptr  The memory.
*/
// 0x831BC8E0
void ShortMsg::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Frees an array of messages.
  \param ptr  The memory.
*/
// 0x831BC920
void ShortMsg::operator delete[](void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Builds the end-of-run message, copying the test info.
  \param testID      The test id.
  \param testResult  The overall result.
  \param testInfo    Test info text (NULL or empty: none).
*/
// 0x831BC960
TerminatorMsg::TerminatorMsg(int testID, int testResult, const char *testInfo)
: mTestResult(testResult)
{
    mTestId = testID;
    mMsgType = TERMINATION_MSG;
    mTestInfo = NULL;

    if (testInfo != NULL && strlen(testInfo) != 0)
    {
        const unsigned int length = strlen(testInfo);
        mTestInfo = (char *)TestAPI::GetTestAPIOverrider()->Alloc(length + 1, "TestInfo");
        memcpy(mTestInfo, testInfo, length);
        mTestInfo[length] = '\0';
    }
}

/**
  \brief Frees the copied test info.
*/
// 0x831BCA40
TerminatorMsg::~TerminatorMsg()
{
    if (mTestInfo != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mTestInfo);
    }
}

/**
  \brief Size of the encoded message: the header, the result and the test info with its length.
  \return  The size in bytes.
*/
// 0x831BCAA8
int TerminatorMsg::GetEncodedSize()
{
    int testInfoLength = 0;
    if (mTestInfo != NULL)
    {
        testInfoLength = strlen(mTestInfo);
    }

    return HEADER_SIZE + sizeof(int) + sizeof(int) + testInfoLength;
}

/**
  \brief Encodes the message: RWORD, type, test id, result, test info length and test info.
  \param buffer   Where to encode (at least GetEncodedSize() bytes).
  \param maxSize  The buffer size.
*/
// 0x831BCAE8
void TerminatorMsg::Encode(void *buffer, int maxSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(buffer != NULL, "buffer is NULL pointer");
    const bool fits = maxSize >= GetEncodedSize();
    TestAPI::GetTestAPIOverrider()->Assert(fits, "buffer too small for message");

    int testInfoLength = 0;
    if (mTestInfo != NULL)
    {
        testInfoLength = strlen(mTestInfo);
    }

    char *out = (char *)buffer;
    *(int *)out = RWORD;
    out += sizeof(int);
    EndianIntCopy(out, TERMINATION_MSG);
    out += sizeof(int);
    EndianIntCopy(out, mTestId);
    out += sizeof(int);
    EndianIntCopy(out, mTestResult);
    out += sizeof(int);
    EndianIntCopy(out, testInfoLength);
    out += sizeof(int);
    if (testInfoLength > 0)
    {
        memcpy(out, mTestInfo, testInfoLength);
    }
}

/**
  \brief Allocates the message from the test API's allocator.
  \param size  The object size.
  \return      The memory.
*/
// 0x831BCC08
void *TerminatorMsg::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "TerminatorMsg");
}

/**
  \brief Allocates an array of messages from the test API's allocator.
  \param size  The array size.
  \return      The memory.
*/
// 0x831BCC50
void *TerminatorMsg::operator new[](unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "TerminatorMsg");
}

/**
  \brief Frees a message.
  \param ptr  The memory.
*/
// 0x831BCC98
void TerminatorMsg::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Frees an array of messages.
  \param ptr  The memory.
*/
// 0x831BCCD8
void TerminatorMsg::operator delete[](void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Builds a data file message, copying the file name (the data is referenced, not copied).
  \param testId    The test id.
  \param filename  The name the server saves the data under (required).
  \param dataSize  The data size in bytes.
  \param data      The data.
*/
// 0x831BCD18
DataFileMsg::DataFileMsg(int testId, const char *filename, unsigned int dataSize, void *data)
: mDataSize(dataSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(filename != NULL, "filename must be specified");
    mTestId = testId;
    mMsgType = DATA_FILE_MSG;

    const unsigned int length = strlen(filename);
    mFilename = (char *)TestAPI::GetTestAPIOverrider()->Alloc(length + 1, "DataFileMsg filename");
    memcpy(mFilename, filename, length);
    mFilename[length] = '\0';

    mData = data;
}

/**
  \brief Frees the copied file name.
*/
// 0x831BCDF0
DataFileMsg::~DataFileMsg()
{
    if (mFilename != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mFilename);
    }
}

/**
  \brief Size of the encoded message: the header, the file name and the data with their lengths.
  \return  The size in bytes.
*/
// 0x831BCE58
int DataFileMsg::GetEncodedSize()
{
    return HEADER_SIZE + sizeof(int) + strlen(mFilename) + sizeof(int) + mDataSize;
}

/**
  \brief Encodes the message: RWORD, type, test id, file name length and name, data size and data.
  \param buffer   Where to encode (at least GetEncodedSize() bytes).
  \param maxSize  The buffer size.
*/
// 0x831BCE98
void DataFileMsg::Encode(void *buffer, int maxSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(buffer != NULL, "buffer is NULL pointer");
    const bool fits = maxSize >= GetEncodedSize();
    TestAPI::GetTestAPIOverrider()->Assert(fits, "buffer too small for message");
    TestAPI::GetTestAPIOverrider()->Assert(mFilename != NULL, "Attempt to encode before setting values");

    const unsigned int filenameLength = strlen(mFilename);

    char *out = (char *)buffer;
    *(int *)out = RWORD;
    out += sizeof(int);
    EndianIntCopy(out, DATA_FILE_MSG);
    out += sizeof(int);
    EndianIntCopy(out, mTestId);
    out += sizeof(int);
    EndianIntCopy(out, filenameLength);
    out += sizeof(int);
    memcpy(out, mFilename, filenameLength);
    out += filenameLength;

    EndianIntCopy(out, mDataSize);
    out += sizeof(int);
    if (mDataSize > 0)
    {
        memcpy(out, mData, mDataSize);
    }
}

/**
  \brief Allocates the message from the test API's allocator.
  \param size  The object size.
  \return      The memory.
*/
// 0x831BCFE8
void *DataFileMsg::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "DataFileMsg");
}

/**
  \brief Allocates an array of messages from the test API's allocator.
  \param size  The array size.
  \return      The memory.
*/
// 0x831BD030
void *DataFileMsg::operator new[](unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "DataFileMsg");
}

/**
  \brief Frees a message.
  \param ptr  The memory.
*/
// 0x831BD078
void DataFileMsg::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Frees an array of messages.
  \param ptr  The memory.
*/
// 0x831BD0B8
void DataFileMsg::operator delete[](void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Builds a benchmark message, copying the name and description.
  \param testID         The test id.
  \param result         The measured value.
  \param benchMarkName  The benchmark name (empty: none; then mBenchMarkName stays unset).
  \param description    Description text (may be NULL).
  \param low            Lowest accepted value.
  \param high           Highest accepted value.
*/
// 0x831BD0F8
BenchMarkMsg::BenchMarkMsg(int testID, double result, const char *benchMarkName, const char *description,
                           double low, double high)
: mResult(result)
, mLow(low)
, mHigh(high)
{
    mTestId = testID;
    mMsgType = BENCHMARK_MSG;

    const int nameLength = strlen(benchMarkName);
    if (nameLength > 0)
    {
        mBenchMarkName = (char *)TestAPI::GetTestAPIOverrider()->Alloc(nameLength + 1, "benchMarkName");
        memcpy(mBenchMarkName, benchMarkName, nameLength);
        mBenchMarkName[nameLength] = '\0';
    }

    mDescription = NULL;
    if (description != NULL)
    {
        const int descriptionLength = strlen(description);
        if (descriptionLength > 0)
        {
            mDescription = (char *)TestAPI::GetTestAPIOverrider()->Alloc(descriptionLength + 1, "description");
            memcpy(mDescription, description, descriptionLength);
            mDescription[descriptionLength] = '\0';
        }
    }
}

/**
  \brief Frees the copied strings.
*/
// 0x831BD220
BenchMarkMsg::~BenchMarkMsg()
{
    if (mBenchMarkName != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mBenchMarkName);
    }
    if (mDescription != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mDescription);
    }
}

/**
  \brief Size of the encoded message: the header, the three values and the two strings with their
         lengths.
  \return  The size in bytes.
*/
// 0x831BD2A8
int BenchMarkMsg::GetEncodedSize()
{
    const int nameLength = strlen(mBenchMarkName);
    int descriptionLength = 0;
    if (mDescription != NULL)
    {
        descriptionLength = strlen(mDescription);
    }

    return HEADER_SIZE + sizeof(double) + sizeof(int) + nameLength + sizeof(int) + descriptionLength
         + sizeof(double) + sizeof(double);
}

/**
  \brief Encodes the message: RWORD, type, test id, result, name length and name, description
         length and description, low, high.
  \param buffer   Where to encode (at least GetEncodedSize() bytes).
  \param maxSize  The buffer size.
*/
// 0x831BD310
void BenchMarkMsg::Encode(void *buffer, int maxSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(buffer != NULL, "buffer is NULL pointer");
    const bool fits = maxSize >= GetEncodedSize();
    TestAPI::GetTestAPIOverrider()->Assert(fits, "buffer too small for message");
    TestAPI::GetTestAPIOverrider()->Assert(mBenchMarkName != NULL, "Attempt to encode before setting values");

    const int nameLength = strlen(mBenchMarkName);
    int descriptionLength = 0;
    if (mDescription != NULL)
    {
        descriptionLength = strlen(mDescription);
    }

    char *out = (char *)buffer;
    *(int *)out = RWORD;
    out += sizeof(int);
    EndianIntCopy(out, BENCHMARK_MSG);
    out += sizeof(int);
    EndianIntCopy(out, mTestId);
    out += sizeof(int);
    EndianDoubleCopy(out, mResult);
    out += sizeof(double);

    EndianIntCopy(out, nameLength);
    out += sizeof(int);
    if (nameLength > 0)
    {
        memcpy(out, mBenchMarkName, nameLength);
        out += nameLength;
    }

    EndianIntCopy(out, descriptionLength);
    out += sizeof(int);
    if (descriptionLength > 0)
    {
        memcpy(out, mDescription, descriptionLength);
        out += descriptionLength;
    }

    EndianDoubleCopy(out, mLow);
    out += sizeof(double);
    EndianDoubleCopy(out, mHigh);
}

/**
  \brief Allocates the message from the test API's allocator.
  \param size  The object size.
  \return      The memory.
*/
// 0x831BD4C8
void *BenchMarkMsg::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "BenchMarkMsg");
}

/**
  \brief Allocates an array of messages from the test API's allocator.
  \param size  The array size.
  \return      The memory.
*/
// 0x831BD510
void *BenchMarkMsg::operator new[](unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "BenchMarkMsg");
}

/**
  \brief Frees a message.
  \param ptr  The memory.
*/
// 0x831BD558
void BenchMarkMsg::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Frees an array of messages.
  \param ptr  The memory.
*/
// 0x831BD598
void BenchMarkMsg::operator delete[](void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Builds a screenshot request, copying the name.
  \param testId          The test id.
  \param screenShotName  The name to save the screenshot under (empty: none; then
                         mScreenShotName stays unset).
*/
// 0x831BD5D8
RequestScreenShotMsg::RequestScreenShotMsg(int testId, const char *screenShotName)
{
    mTestId = testId;
    mMsgType = SCREENSHOT_MSG;

    const int length = strlen(screenShotName);
    if (length > 0)
    {
        mScreenShotName = (char *)TestAPI::GetTestAPIOverrider()->Alloc(length + 1, "screenShotName");
        memcpy(mScreenShotName, screenShotName, length);
        mScreenShotName[length] = '\0';
    }
}

/**
  \brief Frees the copied name.
*/
// 0x831BD680
RequestScreenShotMsg::~RequestScreenShotMsg()
{
    if (mScreenShotName != NULL)
    {
        TestAPI::GetTestAPIOverrider()->Free(mScreenShotName);
    }
}

/**
  \brief Size of the encoded message: the header and the name with its length.
  \return  The size in bytes.
*/
// 0x831BD6E8
int RequestScreenShotMsg::GetEncodedSize()
{
    return HEADER_SIZE + sizeof(int) + strlen(mScreenShotName);
}

/**
  \brief Encodes the message: RWORD, type, test id, name length and name.
  \param buffer   Where to encode (at least GetEncodedSize() bytes).
  \param maxSize  The buffer size.
*/
// 0x831BD720
void RequestScreenShotMsg::Encode(void *buffer, int maxSize)
{
    TestAPI::GetTestAPIOverrider()->Assert(buffer != NULL, "buffer is NULL pointer");
    const bool fits = maxSize >= GetEncodedSize();
    TestAPI::GetTestAPIOverrider()->Assert(fits, "buffer too small for message");

    const unsigned int nameLength = strlen(mScreenShotName);

    char *out = (char *)buffer;
    *(int *)out = RWORD;
    out += sizeof(int);
    EndianIntCopy(out, mMsgType);
    out += sizeof(int);
    EndianIntCopy(out, mTestId);
    out += sizeof(int);
    EndianIntCopy(out, nameLength);
    out += sizeof(int);
    memcpy(out, mScreenShotName, nameLength);
}

/**
  \brief Allocates the message from the test API's allocator (under the name "CallRequestMsg",
         as the binary has it).
  \param size  The object size.
  \return      The memory.
*/
// 0x831BD820
void *RequestScreenShotMsg::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "CallRequestMsg");
}

/**
  \brief Allocates an array of messages from the test API's allocator.
  \param size  The array size.
  \return      The memory.
*/
// 0x831BD868
void *RequestScreenShotMsg::operator new[](unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "CallRequestMsg");
}

/**
  \brief Frees a message.
  \param ptr  The memory.
*/
// 0x831BD8B0
void RequestScreenShotMsg::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

/**
  \brief Frees an array of messages.
  \param ptr  The memory.
*/
// 0x831BD8F0
void RequestScreenShotMsg::operator delete[](void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

} // namespace Trap
