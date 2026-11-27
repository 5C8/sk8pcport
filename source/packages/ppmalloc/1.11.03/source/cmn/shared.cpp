// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc utilities the allocators share: error texts, debug timers, data previews for heap
/// reports, the default trace function and the memory fill check.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names follow
/// the PPMalloc 1.23.04 reference).

#include <string.h>
#include <xtl.h>

#include "ppmalloc/internal/shared.h"

namespace EA {
namespace Allocator {

/// The Xenon memory page size.
enum { kXenonPageSize = 4096 };

// 0x84473580
const char *kGAErrorText[kGAErrorCount] =
{
    "Unknown error.",
    "Operating system error.",
    "Internal error.",
    "Heap is unintialized.",
    "Heap structures are corrupted.",
    "Chunk is corrupted.",
    "Chunk has fill error.",
    "Chunk doesn't belong to heap.",
    "Report context is invalid.",
    "Snapshot memory exhaustion.",
    "Trace memory exhaustion.",
    "Requested size is too large.",
    "Requested alignment is invalid.",
    "Supplied core is invalid.",
    "Bad user pointer.",
    "Invalid input."
};

/**
  \brief The time debug records store.
  \return  Seconds since the system started.
*/
// 0x830CD5A8
unsigned int GetPPMallocDebugTime()
{
    return (unsigned int)(GetTickCount() / 1000);
}

/**
  \brief The current system time in microseconds.
  \return  The time.
*/
// 0x830CD5D8
unsigned __int64 GetPPMallocDebugTimeUs()
{
    unsigned __int64 nTime;
    GetSystemTimeAsFileTime((FILETIME *)&nTime);
    nTime /= 10; // From 100 ns units to 1 us.
    return nTime;
}

/**
  \brief Breaks into the debugger.
*/
// 0x830CD620
void PPM_DebugBreak()
{
    __debugbreak();
}

/**
  \brief Writes a preview of a block's data for heap reports: each byte as two hex digits and a
         space, a tab, then the bytes as text ('.' for unprintable ones), into a narrow and/or a
         wide buffer (each filled with spaces and null-terminated).
  \param pDataVoid      The data.
  \param nDataSize      Its size.
  \param pBuffer        The narrow buffer, or NULL.
  \param pBufferW       The wide buffer, or NULL.
  \param nBufferLength  The length of each buffer in characters.
  \return               Always kDataPreviewTypeBinary (this version does not detect text).
*/
// 0x830CD628
DataPreviewType GetDataPreview(const void *pDataVoid, size_t nDataSize, char *pBuffer, wchar_t *pBufferW, size_t nBufferLength)
{
    // The smallest preview, one byte, is "48 H" plus the terminator.
    if (nBufferLength < 5)
    {
        if (nBufferLength)
        {
            if (pBuffer)
                pBuffer[0] = 0;
            if (pBufferW)
                pBufferW[0] = 0;
        }
        return kDataPreviewTypeBinary;
    }

    const char hexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
    const char *pData = (const char *)pDataVoid;

    // Four characters per byte, with room for the separator and the terminator.
    size_t nPreviewSize = (nBufferLength - 2) / 4;
    if (nPreviewSize > nDataSize)
        nPreviewSize = nDataSize;

    if (pBuffer)
    {
        memset(pBuffer, ' ', nBufferLength * sizeof(char));
        pBuffer[nBufferLength - 1] = 0;
    }
    if (pBufferW)
    {
        memset(pBufferW, ' ', nBufferLength * sizeof(wchar_t));
        pBufferW[nBufferLength - 1] = 0;
    }

    // The tab between the hex digits on the left and the text on the right.
    if (pBuffer)
        pBuffer[(nPreviewSize * 3) - 1] = '\t';
    if (pBufferW)
        pBufferW[(nPreviewSize * 3) - 1] = '\t';

    for (size_t j = 0; j < nPreviewSize; j++)
    {
        const char hex0 = hexDigits[(pData[j] & 0xF0) >> 4];
        const char hex1 = hexDigits[(pData[j] & 0x0F)];

        if (pBuffer)
        {
            pBuffer[(j * 3)] = hex0;
            pBuffer[(j * 3) + 1] = hex1;
            if ((pData[j] < 32) || (pData[j] >= 127) || (pData[j] == '"') || (pData[j] == '\''))
                pBuffer[(nPreviewSize * 3) + j] = '.';
            else
                pBuffer[(nPreviewSize * 3) + j] = pData[j];
        }
        if (pBufferW)
        {
            pBufferW[(j * 3)] = (wchar_t)hex0;
            pBufferW[(j * 3) + 1] = (wchar_t)hex1;
            if ((pData[j] < 32) || (pData[j] == '"') || (pData[j] == '\''))
                pBufferW[(nPreviewSize * 3) + j] = '.';
            else
                pBufferW[(nPreviewSize * 3) + j] = (wchar_t)pData[j];
        }
    }

    return kDataPreviewTypeBinary;
}

/**
  \brief The default trace function: writes the text to the debugger output (as is: no newline
         added, no formatting).
  \param pTraceText  The text, or NULL.
  \param pContext    Unused.
*/
// 0x830CD8B0
void TraceFunctionDefault(const char *pTraceText, void * /*pContext*/)
{
    if (pTraceText)
        OutputDebugStringA(pTraceText);
}

/**
  \brief The system memory page size.
  \return  4096 on Xenon.
*/
// 0x830CD8C0
unsigned int GetPageSize()
{
    return kXenonPageSize;
}

/**
  \brief Tells whether a memory range is filled with one byte value (compared a word at a time
         when the range is word aligned).
  \param pData      The memory.
  \param nDataSize  Its size.
  \param c          The fill value.
  \return           true if every byte equals c.
*/
// 0x830CD8C8
bool MemoryFillCheck(const unsigned char *pData, size_t nDataSize, unsigned char c)
{
    const unsigned char *pDataEnd = pData + nDataSize;
    const unsigned int *const pDataEnd32 = (const unsigned int *)pData + (nDataSize / sizeof(unsigned int));

    if ((nDataSize >= sizeof(unsigned int)) && (((size_t)pData % sizeof(unsigned int)) == 0))
    {
        const unsigned int nData32 = (unsigned int)((c << 24) | (c << 16) | (c << 8) | c);
        const unsigned int *pData32 = (const unsigned int *)pData;

        while (pData32 < pDataEnd32)
        {
            if (*pData32++ != nData32)
                return false;
        }

        pData = (const unsigned char *)pData32;
    }

    while (pData < pDataEnd)
    {
        if (*pData++ != c)
            return false;
    }

    return true;
}

} // namespace Allocator
} // namespace EA
