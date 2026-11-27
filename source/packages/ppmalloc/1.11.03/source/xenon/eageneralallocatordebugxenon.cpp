// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon call stack support for GeneralAllocatorDebug's call stack records: capture through the
/// debug monitor (xbdm), description as hex addresses.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names follow
/// the PPMalloc 1.23.04 reference, xenon/EAGeneralAllocatorDebugXenon.cpp and cmn/CallStackCmn.cpp).

#include <stdio.h>
#include <xtl.h>
#include <xbdm.h>

#include "ppmalloc/internal/shared.h"

namespace EA {
namespace Allocator {

/// Characters one described address takes ("0x%08x") and the buffer room a description needs
/// before another address is added.
enum
{
    kCallStackEntryLength = 10,
    kCallStackEntryMinBuffer = 20,
};

/**
  \brief Sets up call stack capture (nothing to do on Xenon).
*/
// 0x830CD990
void InitCallstack()
{
}

/**
  \brief Shuts down call stack capture (nothing to do on Xenon).
*/
// 0x830CD998
void ShutdownCallstack()
{
}

/**
  \brief Captures the return addresses of the current call stack.
  \param pReturnAddressArray        Receives the addresses (the caller's return address first).
  \param nReturnAddressArrayLength  Its length (at most DM_MAX_STACK_DEPTH are captured).
  \return                           The number of non-NULL entries written (0 on failure).
*/
// 0x830CD9A0
size_t GetCallStack(void *pReturnAddressArray[], size_t nReturnAddressArrayLength)
{
    if (nReturnAddressArrayLength > DM_MAX_STACK_DEPTH)
        nReturnAddressArrayLength = DM_MAX_STACK_DEPTH;

    if (FAILED(DmCaptureStackBackTrace((ULONG)nReturnAddressArrayLength, pReturnAddressArray)))
        return 0;

    // The array is NULL-terminated when the stack is shorter than the array.
    size_t resultArrayLength = 0;
    while (pReturnAddressArray[resultArrayLength])
        ++resultArrayLength;

    return resultArrayLength;
}

/**
  \brief Describes captured return addresses as space-separated hex numbers.
  \param pReturnAddressArray        The addresses.
  \param nReturnAddressArrayLength  Their count.
  \param pBuffer                    Receives the text.
  \param nBufferLength              Its length.
  \return                           The number of characters written.
*/
// 0x830CDA10
size_t DescribeCallStack(const void *pReturnAddressArray[], size_t nReturnAddressArrayLength, char *pBuffer, size_t nBufferLength)
{
    char *const pBufferSaved = pBuffer;

    for (size_t i = 0; (i < nReturnAddressArrayLength) && (nBufferLength >= kCallStackEntryMinBuffer); i++)
    {
        if ((i > 0) && (nBufferLength > 0))
        {
            *pBuffer++ = ' ';
            nBufferLength--;
        }

        sprintf(pBuffer, "0x%08x", pReturnAddressArray[i]);
        pBuffer += kCallStackEntryLength; // The sprintf above writes exactly 10 characters.
        nBufferLength -= kCallStackEntryLength;
    }

    return (size_t)(pBuffer - pBufferSaved);
}

} // namespace Allocator
} // namespace EA
