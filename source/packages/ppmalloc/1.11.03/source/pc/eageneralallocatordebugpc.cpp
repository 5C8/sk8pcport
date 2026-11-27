// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc call stack capture for the debug allocator, desktop version.
///
/// PC port: twin of source/xenon/eageneralallocatordebugxenon.cpp (the tree shipped with the Xenon
/// file only). The same four functions, declared in ppmalloc/internal/shared.h. Windows captures
/// with CaptureStackBackTrace, Linux with backtrace(); other hosts report an empty stack.

#include <stdio.h>
#include <eabase/eabase.h>

#if defined(EA_PLATFORM_WINDOWS)
    #include <xtl.h>
#elif defined(EA_PLATFORM_LINUX) && !defined(EA_PLATFORM_ANDROID)
    #include <execinfo.h>
#endif

#include "ppmalloc/internal/shared.h"

namespace EA {
namespace Allocator {

enum
{
    kCallStackMaxDepth = 62,        // CaptureStackBackTrace limit on older Windows versions
    kCallStackEntryMinBuffer = 2 + 2 * sizeof(void *) + 2,
};

/**
  \brief Sets up call stack capture (nothing to do).
*/
void InitCallstack()
{
}

/**
  \brief Shuts down call stack capture (nothing to do).
*/
void ShutdownCallstack()
{
}

/**
  \brief Captures the return addresses of the current call stack.
  \param pReturnAddressArray        Receives the addresses (the caller's return address first).
  \param nReturnAddressArrayLength  Its length.
  \return                           The number of entries written (0 on failure).
*/
size_t GetCallStack(void *pReturnAddressArray[], size_t nReturnAddressArrayLength)
{
    if (nReturnAddressArrayLength > kCallStackMaxDepth)
        nReturnAddressArrayLength = kCallStackMaxDepth;

#if defined(EA_PLATFORM_WINDOWS)
    // Skip this function's own frame.
    return (size_t)CaptureStackBackTrace(1, (DWORD)nReturnAddressArrayLength, pReturnAddressArray, NULL);
#elif defined(EA_PLATFORM_LINUX) && !defined(EA_PLATFORM_ANDROID)
    void *frames[kCallStackMaxDepth + 1];
    const int count = backtrace(frames, (int)nReturnAddressArrayLength + 1);
    size_t resultArrayLength = 0;
    for (int i = 1; i < count; i++)
        pReturnAddressArray[resultArrayLength++] = frames[i];
    return resultArrayLength;
#else
    (void)pReturnAddressArray;
    return 0;
#endif
}

/**
  \brief Describes captured return addresses as space-separated hex numbers.
  \param pReturnAddressArray        The addresses.
  \param nReturnAddressArrayLength  Their count.
  \param pBuffer                    Receives the text.
  \param nBufferLength              Its length.
  \return                           The number of characters written.
*/
size_t DescribeCallStack(const void *pReturnAddressArray[], size_t nReturnAddressArrayLength, char *pBuffer, size_t nBufferLength)
{
    char *const pBufferSaved = pBuffer;

    for (size_t i = 0; (i < nReturnAddressArrayLength) && (nBufferLength >= kCallStackEntryMinBuffer); i++)
    {
        if (i > 0)
        {
            *pBuffer++ = ' ';
            nBufferLength--;
        }

        // "0x" and the pointer's hex digits (8 on 32-bit hosts as on the console, 16 on 64-bit).
        const int written = snprintf(pBuffer, nBufferLength, "0x%0*llx", (int)(2 * sizeof(void *)),
                                     (unsigned long long)(uintptr_t)pReturnAddressArray[i]);
        if (written <= 0)
            break;
        pBuffer += written;
        nBufferLength -= (size_t)written;
    }

    return (size_t)(pBuffer - pBufferSaved);
}

} // namespace Allocator
} // namespace EA
