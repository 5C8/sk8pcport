// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Support for the in-game unit tests: the assert handler that turns xcore asserts into test
/// failures (and recovers from them with longjmp), the allocator and print adapters that EATest
/// and Trap2 call, and the macros the tests are written with.

#ifndef TESTS_SUPPORT_H
#define TESTS_SUPPORT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "testapi/testapi.h"
#include "unit/unit.h"

#include <setjmp.h>
#include <xtl.h>    // DebugBreak

namespace Tests {

/// The one assert handler of the tests (ms_pInstance, a static in Support.cpp): while pushed it is
/// the xcore assert callback; a failed assert is reported to the running suite as an error, passed
/// on to the previous callback, and, when recovery is on and a jump buffer was set (TESTS_TRY),
/// unwinds to that point with longjmp.
class AssertHandler
{
    typedef void Handler_fn(void *, const char *, const char *, const char *, int);
    static AssertHandler *ms_pInstance;
    bool m_bPushHandler;
    void (*m_pOldHandler)(void *, const char *, const char *, const char *, int);
    void *m_pOldData;
    EATest::TestSuite *m_pSuite;
    bool m_bRecover;
    bool m_bJmpbufValid;
#if defined(EA_PLATFORM_XENON)
    typedef SETJMP_VECTOR4 JumpBuffer[20];  // the XDK's jmp_buf: _JBTYPE[_JBLEN], VMX registers included
#else
    typedef jmp_buf JumpBuffer;             // the host CRT's jmp_buf (setjmp.h)
#endif
    JumpBuffer m_jmpbuf;
    const char *m_szHeader;
    const char *m_szMsg;
    const char *m_szFile;
    int m_iLine;

public:
    AssertHandler();

    ~AssertHandler();

    void AssertFailed(void *pData, const char *szHeader, const char *szMsg, const char *szFile, int iLine);

    // 0x8308A6C8
    static AssertHandler &Get()
    {
        return *ms_pInstance;
    }

    static char *Format(const char *szFmt, ...);

    static char *Formatv(const char *szFmt, char *ap);

    void PushHandler();

    void PopHandler();

    bool GetRecover();

    // 0x8308A6D8
    void SetRecover(bool bRecover)
    {
        m_bRecover = bRecover;
    }

    EATest::TestSuite *GetTestSuite();

    // 0x8308A7F8
    void SetTestSuite(EATest::TestSuite *pSuite)
    {
        m_pSuite = pSuite;
    }

    /// The jump buffer for setjmp, marked valid: the next recovered assert longjmps to it.
    // 0x8308A808
    JumpBuffer *SetJumpBuffer()
    {
        m_bJmpbufValid = true;
        return &m_jmpbuf;
    }

    const char *GetHeader() const;

    const char *GetMessage() const;

    const char *GetFile() const;

    int GetLine() const;
};

/// EATest's allocator: the unit test framework's memory comes from the default core allocator
/// ("EATest").
class EATestAdapter : public EATest::Allocator
{
public:
    // 0x8308A6B0
    virtual ~EATestAdapter()
    {
    }

    virtual void *DoAlloc(unsigned int iSize);

    virtual void DoFree(void *pMem);
};

/// Trap2's overrider: its memory comes from the default core allocator ("Trap2"), its prints go
/// to the "Trap2" print channel and its asserts are xcore asserts.
class Trap2Adapter : public Trap::TestAPI::ITestAPIOverrider
{
public:
    // 0x8308A698
    virtual ~Trap2Adapter()
    {
    }

    virtual void *Alloc(unsigned int iSize, const char *pName);

    virtual void Free(void *pMem);

    virtual void Print(const char *szFmt, ...);

    virtual void Assert(bool bCond, const char *szExpr);
};

// The test macros (the names are reconstructions; the binary keeps only their expansions).

/**
  \brief Starts a block run under the assert handler: the suite that a failed assert reports to is
         set (NULL outside a test), and the controlled statement runs when setjmp returns 0, that
         is, unless a recovered assert jumped back here. End the block with TESTS_END_TRY.
*/
#define TESTS_TRY(suite) \
    Tests::AssertHandler::Get().SetTestSuite(suite); \
    if (setjmp(*Tests::AssertHandler::Get().SetJumpBuffer()) == 0)

/// Ends a TESTS_TRY block: no suite receives assert failures any more.
#define TESTS_END_TRY \
    Tests::AssertHandler::Get().SetTestSuite(NULL)

/// Fails the running test, with expr's text as the message, when expr is false.
#define TESTS_ASSERT(expr) \
    ((void)((expr) || (Tests::AssertHandler::Get().AssertFailed(NULL, "Assert Failed", #expr, __FILE__, __LINE__), Tests::TestBreakImpl(), 0)))

/// Fails the running test, with a printf-formatted message, when expr is false.
#define TESTS_ASSERT_MSG(expr, ...) \
    ((void)((expr) || (Tests::AssertHandler::Get().AssertFailed(NULL, "Assert Failed", Tests::AssertHandler::Format(__VA_ARGS__), __FILE__, __LINE__), Tests::TestBreakImpl(), 0)))

/// Breaks into the debugger after a failed test assert.
// 0x8308AC68
inline void TestBreakImpl()
{
    DebugBreak();
}

} // namespace Tests

#endif // TESTS_SUPPORT_H
