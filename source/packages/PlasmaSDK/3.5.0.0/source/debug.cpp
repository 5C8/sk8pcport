// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Debug and Fesl::DebugImpl: the SDK's logger (printf with a time stamp by default, or an installed
/// logger) and the reporter of failed FESL_ASSERT / FESL_VERIFY checks; DebugLogger for DirtySock output.

#include "dirtydefs.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/debugimpl.h"
#include "fesl/juice/juiceplasmaapi.h"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <xtl.h>

// Reports a failed check to the Juice hook when its assert channel group is on (always on one line).
#define FESL_JUICE_ASSERT_LOG(line, file, expr) if (Juice::PlasmaApi::cPlasmaBase::Instance()->CheckChannel(kJuiceAssertGroup, 0, 0)) Juice::PlasmaApi::cPlasmaBase::Instance()->AssertLog(line, "", file, expr, expr)

namespace Fesl {

// The Juice channel group failed checks are reported in.
enum { kJuiceAssertGroup = 6 };

// The default logger and asserter (defined at the end of the file).
static void PrintfLogger(void *, const char *pText);
static void AssertHandler(const char *expr, const char *file, long line);

// The singleton (Debug::Instance).
DebugImpl *DebugImpl::gInstance;

















/// Creates the debug singleton (needs the Fesl allocator).
// 0x8322A4B0
void Debug::Init()
{
    DebugImpl::Init();
}
/// Destroys the debug singleton.
// 0x8322A4D0
void Debug::Destroy()
{
    DebugImpl::Destroy();
}
/// Creates the singleton once; without a Fesl allocator it reports the misuse and asserts.
// 0x8322A4F0
void DebugImpl::Init()
{
    if (gInstance != NULL)
        return;

    if (Allocator::Instance() != NULL)
    {
        gInstance = new DebugImpl();
    }
    else
    {
        // Debug::Init must come after Allocator::Init: the instance and its buffer are allocated from it.

        OutputDebugStringA("Cannot call Fesl::Debug::Init without first calling Fesl::Allocator::Init\n");



        assert(false);
    }
}

// 0x8322A5A8
void DebugImpl::Destroy()
{
    delete gInstance;
    gInstance = NULL;
}
/// Installs the printf logger and the CRT asserter and allocates a 1 KB Logf buffer.
// 0x8322A638
DebugImpl::DebugImpl()
{
    mLogger = PrintfLogger;
    mAsserter = AssertHandler;
    mPrivateData = NULL;
    mVarArgBufferSize = 1024;
    mVarArgBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(mVarArgBufferSize, ALLOCATION_TYPE_DEFAULT);
    memset(mVarArgBuffer, 0, mVarArgBufferSize);
    NetCritInit(&mLogCrit, "PlasmaLoggingCrit");
}

// 0x8322A728
DebugImpl::~DebugImpl()
{
    if (mVarArgBuffer != NULL)
        AllocatorImpl::InternalInstance()->Free(mVarArgBuffer, ALLOCATION_TYPE_DEFAULT);
    NetCritKill(&mLogCrit);
}
/// Installs a logger fl; data is passed back to it with every text.
// 0x8322A7B8
void DebugImpl::SetLogger(void *data, void (*fl)(void *, const char *))
{
    mLogger = fl;
    mPrivateData = data;
}
// 0x8322A7F8
void DebugImpl::SetAsserter(void (*assertFunction)(const char *, const char *, long))
{
    mAsserter = assertFunction;
}
/// Passes msg to the logger (if any), one text at a time.
// 0x8322A828
void DebugImpl::Log(const char *msg)
{

    if (mLogger == NULL)
        return;

    NetCritEnter(&mLogCrit);
    mLogger(mPrivateData, msg);
    NetCritLeave(&mLogCrit);
}
/// Replaces the Logf buffer with a cleared one of maxSize (rounded down to 8) plus 128 bytes.
// 0x8322A898
void DebugImpl::AllocVarArgBuffer(unsigned int maxSize)
{

    if (mVarArgBuffer != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mVarArgBuffer, ALLOCATION_TYPE_DEFAULT);
        mVarArgBuffer = NULL;
        mVarArgBufferSize = 0;
    }

    mVarArgBufferSize = maxSize & ~7u;
    mVarArgBufferSize += 128;
    mVarArgBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(mVarArgBufferSize, ALLOCATION_TYPE_DEFAULT);
    memset(mVarArgBuffer, 0, mVarArgBufferSize);
}
/// Formats fmt into the Logf buffer and logs it.
// 0x8322A998
void DebugImpl::Logf(unsigned int maxSize, const char *fmt, ...)
{

    if (mLogger == NULL)
        return;

    NetCritEnter(&mLogCrit);
    if (maxSize > mVarArgBufferSize || mVarArgBuffer == NULL)
    {
        AllocVarArgBuffer(maxSize);
    }

    va_list argptr;

    va_start(argptr, fmt);
    vsprintf(mVarArgBuffer, fmt, argptr);
    va_end(argptr);

    Log(mVarArgBuffer);

    // vsprintf has no size limit: an overflow shows in the last byte.
    FESL_ASSERT(!mVarArgBuffer[mVarArgBufferSize - 1]);
    NetCritLeave(&mLogCrit);
}





/// Reports a failed assert: logs it, reports it to Juice and calls the asserter.
// 0x8322AB08
int DebugImpl::AssertFailed(const char *expr, const char *file, long line)
{
    // Room for the format text and the two strings at their %.128s maximum.
    char buf[384];


    sprintf(buf, "assert '%.128s' at %.128s:%ld failed\n", expr, file, line);
    FESL_VERIFY(strlen(buf) < sizeof(buf));

    Log(buf);

    FESL_JUICE_ASSERT_LOG(line, file, expr);


    if (mAsserter != NULL)
        mAsserter(expr, file, line);

    return 0;
}





/// Reports a failed verify: reports it to Juice and logs it (no asserter).
// 0x8322ACA0
int DebugImpl::VerifyFailed(const char *expr, const char *file, long line)
{
    // Room for the format text and the two strings at their %.128s maximum.
    char buf[384];

    sprintf(buf, "verify '%.128s' at %.128s:%ld failed\n", expr, file, line);
    FESL_VERIFY(strlen(buf) < sizeof(buf));

    FESL_JUICE_ASSERT_LOG(line, file, expr);

    Log(buf);




    return 0;
}





/// Logs a non-zero error code returned by expr (when there is a logger).
// 0x8322AE08
int DebugImpl::VerifyNoErrCore(int err, const char *expr, const char *file, long line)
{
    if (err == 0)
        return 0;


    if (mLogger == NULL)
        return 0;

    // Room for the format text, the error code and the two strings at their %.128s maximum.
    char buf[384];

    sprintf(buf, "error %d from '%.128s' at %.128s:%ld\n", err, expr, file, line);
    FESL_VERIFY(strlen(buf) < sizeof(buf));

    Log(buf);




    return 0;
}


// 0x8322AF38
Debug *Debug::Instance()
{
    return DebugImpl::gInstance;
}





/// The default logger: printf, with the time of day ("hh:mm:ss") in front of each new line of output.
// 0x8322AF68
static void PrintfLogger(void *, const char *pText)
{
    // Whether the previous text ended a line (so this one starts a new one).
    static bool bOutputTime = true;
    if (bOutputTime == true && pText[0] != '\n')
    {
        time_t timeSecs;
        struct tm *timeTM;
        char *timeStr;
        time(&timeSecs);
        timeTM = localtime(&timeSecs);
        timeStr = asctime(timeTM);
        timeStr += 11;  // skip "Www Mmm dd "
        timeStr[strlen(timeStr) - 5] = '\0';    // cut "yyyy\n" off

        printf("%s: %s", timeStr, pText);
    }
    else
    {
        printf("%s", pText);
    }

    int index = strlen(pText) - 1;
    if (index <= 0 || pText[index] != '\n')
        bOutputTime = false;
    else
        bOutputTime = true;
}





/// The default asserter: the CRT assert.
// 0x8322B0A0
static void AssertHandler(const char *expr, const char *file, long line)
{
    assert(false);
}




/// A DirtySock logger: logs pText through Fesl::Debug with a "DS: " prefix.
// 0x8322B0E0
int DebugLogger(void *, const char *pText)
{

    Debug::Instance()->Log("DS: ");
    Debug::Instance()->Log(pText);
    return 0;
}

} // namespace Fesl
