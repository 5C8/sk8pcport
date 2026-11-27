// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's internal shared declarations: error codes, data preview types, the shared.cpp
/// utilities and the small power-of-two/alignment helpers every allocator uses.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout, names
/// of statics and locals are reconstructions); names and structure follow the PPMalloc 1.23.04
/// reference where this version matches.

#ifndef PPMALLOC_INTERNAL_SHARED_H
#define PPMALLOC_INTERNAL_SHARED_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA {
namespace Allocator {

/// Default fill bytes of the allocators' debug fills (GeneralAllocator::mnFillFree and on; both
/// constructors store 0xDD, 0xDE, 0xCD, 0xAB, 0xFE: the reference's values for platforms other than
/// Xenon and PS3, so this version had no Xenon-specific set). kDefaultFillValueDisabled is the
/// reference's.
enum DefaultFillValue
{
    kDefaultFillValueDisabled = 0x01,
    kDefaultFillValueFree = 0xDD,
    kDefaultFillValueDelayedFree = 0xDE,
    kDefaultFillValueNew = 0xCD,
    kDefaultFillValueGuard = 0xAB,
    kDefaultFillValueUnusedCore = 0xFE,
};

/// Error codes the allocators pass to their assertion failure functions
/// (GeneralAllocator::AssertionFailureInfo::mnErrorId); kGAErrorText has a description of each.
enum GAError
{
    kGAErrorUnknown = 0,
    kGAErrorOS = 1,
    kGAErrorInternal = 2,
    kGAErrorUninitializedHeap = 3,
    kGAErrorCorruptedHeap = 4,
    kGAErrorCorruptedChunk = 5,
    kGAErrorChunkFillError = 6,
    kGAErrorChunkOutsideHeap = 7,
    kGAErrorInvalidReportContext = 8,
    kGAErrorShapshotMemoryExhaustion = 9,
    kGAErrorDebugMemoryExhaustion = 10,
    kGAErrorRequestedSizeTooLarge = 11,
    kGAErrorRequestedAlignmentInvalid = 12,
    kGAErrorSuppliedCoreInvalid = 13,
    kGAErrorBadUserPtr = 14,
    kGAErrorInvalidInput = 15,
    kGAErrorCount = 16,
};

/// Description of each GAError (BB_runtime.obj, 0x84473580).
extern const char *kGAErrorText[kGAErrorCount];

/// The time debug records store (allocation time), in seconds since the system started.
unsigned int GetPPMallocDebugTime();

/// The current system time in microseconds.
unsigned __int64 GetPPMallocDebugTimeUs();

/// Breaks into the debugger.
void PPM_DebugBreak();

/// What a block's data looks like to GetDataPreview.
enum DataPreviewType
{
    kDataPreviewTypeBinary = 0,
    kDataPreviewTypeChar = 1,
    kDataPreviewTypeWChar = 2,
};

/// Classifies a block's data as binary, narrow or wide text and writes a printable preview of it.
DataPreviewType GetDataPreview(const void *pData, size_t nDataSize, char *pBuffer, wchar_t *pBufferW, size_t nBufferLength);

/// The default trace function: writes the text to the debugger output.
void TraceFunctionDefault(const char *pTraceText, void *pContext);

/// Returns true if all nDataSize bytes at pData equal c.
bool MemoryFillCheck(const unsigned char *pData, size_t nDataSize, unsigned char c);

/// Call stack support for debug records (xenon/eageneralallocatordebugxenon.cpp): set up and
/// shut down (nothing to do on Xenon), capture the return addresses of the current call stack,
/// describe captured addresses as text. The arrays are array parameters (the mangled names have
/// them).
void InitCallstack();

void ShutdownCallstack();

size_t GetCallStack(void *pReturnAddressArray[], size_t nReturnAddressArrayLength);

size_t DescribeCallStack(const void *pReturnAddressArray[], size_t nReturnAddressArrayLength, char *pBuffer, size_t nBufferLength);

/// The system memory page size.
unsigned int GetPageSize();

/// A float and the bits of its representation (PPM_Log2 reads the exponent).
union FloatUint32
{
    float f;
    unsigned int u;
};

/**
  \brief Integer base-2 logarithm, read from the exponent of x converted to float.
  \param x  The value (> 0).
  \return   floor(log2(x)) for values a float holds exactly.
*/
// 0x830C7958
inline unsigned int PPM_Log2(unsigned int x)
{
    FloatUint32 t;
    t.f = (float)x;
    return (t.u >> 23) - 127;
}

/**
  \brief Tells whether a value is a power of two.
  \param nValue  The value.
  \return        true if nValue is a non-zero power of two.
*/
// 0x830C7980
inline bool PPM_IsPowerOf2(size_t nValue)
{
    return (nValue > 0) && ((nValue & (nValue - 1)) == 0);
}

/**
  \brief Tells whether an address is aligned.
  \param p           The address.
  \param nAlignment  The alignment (a power of two).
  \return            true if p is a multiple of nAlignment.
*/
// 0x830C79A8
inline bool PPM_IsAligned(const void *p, size_t nAlignment)
{
    return ((size_t)p & (nAlignment - 1)) == 0;
}

/**
  \brief Tells whether a value is aligned.
  \param nValue      The value.
  \param nAlignment  The alignment (a power of two).
  \return            true if nValue is a multiple of nAlignment.
*/
// 0x830C79C0
inline bool PPM_IsAligned(size_t nValue, size_t nAlignment)
{
    return (nValue & (nAlignment - 1)) == 0;
}

/**
  \brief Rounds an address up to an alignment.
  \param p           The address.
  \param nAlignment  The alignment (a power of two).
  \return            The lowest address >= p that is a multiple of nAlignment.
*/
// 0x830C79D8
inline char *PPM_AlignUp(const void *p, size_t nAlignment)
{
    return (char *)(((size_t)p + (nAlignment - 1)) & ~(nAlignment - 1));
}

/**
  \brief Rounds a value up to an alignment.
  \param nValue      The value.
  \param nAlignment  The alignment (a power of two).
  \return            The lowest multiple of nAlignment >= nValue.
*/
// 0x830C79F0
inline size_t PPM_AlignUp(size_t nValue, size_t nAlignment)
{
    return (nValue + (nAlignment - 1)) & ~(nAlignment - 1);
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_INTERNAL_SHARED_H
