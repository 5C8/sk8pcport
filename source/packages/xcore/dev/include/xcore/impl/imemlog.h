// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::IMemLog, the interface the xcore allocator reports allocations and frees to (memory logging).

#ifndef XCORE_IMPL_IMEMLOG_H
#define XCORE_IMPL_IMEMLOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xallocator.h"

namespace xcore {

/// Memory log interface: XAllocator calls LogAlloc/LogFree for every block it hands out or takes back
/// (implemented by XMemLog, memlog.h).
class IMemLog
{
public:
    // 0x82A94498
    IMemLog()
    {
    }

    // 0x82A944B0
    virtual ~IMemLog()
    {
    }

    virtual void LogAlloc(eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize) = 0;

    virtual void LogFree(eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize) = 0;

    virtual void LogLabel(const char *label) = 0;

    virtual void Tick() = 0;

    virtual void Flush() = 0;
};

} // namespace xcore

#endif // XCORE_IMPL_IMEMLOG_H
