// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Support for the in-game unit tests: the Trap2 and EATest adapters and the assert handler.

#include "support.h"

#include "coreallocator/icoreallocator_interface.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>

namespace Tests {

/**
  \brief Allocates Trap2's memory from the default core allocator.
  \param iSize  Bytes to allocate.
  \param pName  Trap2's name for the block (unused: every block is named "Trap2").
  \return       The block.
*/
// 0x8308B020
#line 23
void *Trap2Adapter::Alloc(unsigned int iSize, const char *pName)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(iSize, "Trap2", EA::Allocator::MEM_TEMP);
}

/// Frees a block of Alloc's.
// 0x8308B080
#line 28
void Trap2Adapter::Free(void *pMem)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(pMem, 0);
}

/// Prints Trap2's output on the "Trap2" print channel.
// 0x8308B0D8
#line 33
void Trap2Adapter::Print(const char *szFmt, ...)
{
    va_list list;
    va_start(list, szFmt);

    xcore::GetPrintManager()->PrintChannel("Trap2", __FILE__, __LINE__, szFmt, list);
}

/**
  \brief Trap2's assert: an xcore assert.
  \param bCond   The asserted condition.
  \param szExpr  Its text.
*/
// 0x8308B170
#line 44
void Trap2Adapter::Assert(bool bCond, const char *szExpr)
{
    XCORE_ASSERT_MSG(bCond, "Trap2::Assert(%s) failed", szExpr);
}

/// Allocates EATest's memory from the default core allocator.
// 0x8308B1E0
#line 51
void *EATestAdapter::DoAlloc(unsigned int iSize)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(iSize, "EATest", EA::Allocator::MEM_TEMP);
}

/// Frees a block of DoAlloc's.
// 0x8308B240
#line 56
void EATestAdapter::DoFree(void *pMem)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(pMem, 0);
}

// The tests' one assert handler.
// 0x841F0E30: dynamic initializer (registers the atexit destructor)
#line 66
static AssertHandler assertHandler;
AssertHandler *AssertHandler::ms_pInstance = &assertHandler;

/// A handler that is not pushed, with recovery off and no suite.
// 0x8308B298
#line 69
AssertHandler::AssertHandler()
    : m_bPushHandler(false),
      m_pOldHandler(NULL),
      m_pOldData(NULL),
      m_pSuite(NULL),
      m_bRecover(false),
      m_bJmpbufValid(false),
      m_szHeader(NULL),
      m_szMsg(NULL),
      m_szFile(NULL),
      m_iLine(0)
{
}

/// Restores the previous assert callback if the handler is still pushed.
// 0x8308C6F8
#line 83
AssertHandler::~AssertHandler()
{
    PopHandler();
}

/**
  \brief Handles a failed xcore assert: keeps its details, reports "<header>: <message>" to the
         running suite as an error, calls the assert callback this handler replaced, then, when
         recovery is on and a jump buffer is set, jumps back to it (the jump buffer is used once).
  \param pData     The callback data (this handler).
  \param szHeader  The assert's header ("Assertion Failed", or "Assert Failed" from the test macros).
  \param szMsg     Its message.
  \param szFile    Its source file.
  \param iLine     Its line.
*/
// 0x8308B2D8
#line 90
void AssertHandler::AssertFailed(void *pData, const char *szHeader, const char *szMsg, const char *szFile, int iLine)
{
    m_szHeader = szHeader;
    m_szMsg = szMsg;
    m_szFile = szFile;
    m_iLine = iLine;

    if (m_pSuite != NULL)
    {
        static char buf[1024];
        _snprintf(buf, sizeof(buf) - 1, "%s: %s", szHeader, szMsg);
        buf[sizeof(buf) - 1] = '\0';
        m_pSuite->SignalError(buf, m_iLine, m_szFile);
    }

    if (m_bPushHandler && m_pOldHandler != NULL)
    {
        m_pOldHandler(m_pOldData, szHeader, szMsg, szFile, iLine);
    }

    if (m_bRecover && m_bJmpbufValid)
    {
        m_bJmpbufValid = false;
        longjmp(m_jmpbuf, 1);
    }
}

/**
  \brief Formats a message (printf style) into Formatv's buffer.
  \param szFmt  The format, followed by its arguments.
  \return       The buffer, which the next Format or Formatv overwrites.
*/
// 0x8308C768
#line 129
char *AssertHandler::Format(const char *szFmt, ...)
{
    va_list list;
    va_start(list, szFmt);
    return Formatv(szFmt, list);
}

/**
  \brief Formats a message (vprintf style) into a 1024-character buffer of its own.
  \param szFmt  The format.
  \param ap     Its arguments.
  \return       The buffer, which the next Format or Formatv overwrites.
*/
// 0x8308B3F8
#line 140
char *AssertHandler::Formatv(const char *szFmt, char *ap)
{
    static char buf[1024];
    vsnprintf(buf, sizeof(buf) - 1, szFmt, ap);
    buf[sizeof(buf) - 1] = '\0';
    return buf;
}

/// The xcore assert callback while a handler is pushed: pData is the handler.
// 0x8308B458
#line 153
static void DispatchAssertHandler(void *pData, const char *szHeader, const char *szMsg, const char *szFile, int iLine)
{
    static_cast<AssertHandler *>(pData)->AssertFailed(pData, szHeader, szMsg, szFile, iLine);
}

/// Makes this handler the xcore assert callback, keeping the previous one (no-op when pushed).
// 0x8308B478
#line 161
void AssertHandler::PushHandler()
{
    if (!m_bPushHandler)
    {
        m_bPushHandler = true;
        m_pOldHandler = xcore::xAssertCallback;
        m_pOldData = xcore::xAssertCallbackData;
        xcore::SetAssertCallback(DispatchAssertHandler, this);
    }
}

/// Restores the assert callback PushHandler replaced (no-op when not pushed).
// 0x8308B4C8
#line 176
void AssertHandler::PopHandler()
{
    if (m_bPushHandler)
    {
        m_bPushHandler = false;
        xcore::SetAssertCallback(m_pOldHandler, m_pOldData);
        m_pOldHandler = NULL;
        m_pOldData = NULL;
    }
}

} // namespace Tests
