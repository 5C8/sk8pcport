// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::JuiceMemLogger: the memory log that reports XAllocator's allocations to the Juice memory monitor.

#ifndef JUICE_JUICEMEMLOGGER_H
#define JUICE_JUICEMEMLOGGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/imemlog.h"

namespace Juice {

/// XAllocator memory log (xcore::IMemLog) that sends each allocation and free to the Juice memory monitor,
/// collecting the log in a start-up buffer until SwitchBuffers moves it to mLogTextBuffer.
class JuiceMemLogger : public xcore::IMemLog
{
public:
    enum eJuiceMemMetrics
    {
        kPreBufferSize = 3145728,
        kLogSendSize = 16384,
        kCallStackDepth = 8,
        kPreferredLoadAddress = -2113929216,
    };

    enum eLogState
    {
        kLogState_None = 0,
        kLogState_Initialized = 1,
        kLogState_Active = 2,
    };

private:
    char *mPreBuffer;
    JuiceMemLogger::eLogState mState;
    char mLogTextBuffer[16384];
    char mHeapNames[16][32];
    xcore::eMemType mHeapMemTypes[16];

public:
    JuiceMemLogger();

    virtual ~JuiceMemLogger();

    virtual void LogAlloc(xcore::eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize);

    virtual void LogFree(xcore::eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize);

    virtual void LogLabel(const char *label);

    virtual void Tick();

    virtual void Flush();

    void Initialize(char *prebuffer, unsigned int preBufferSize);

    void DefineRamSpace(char *name, unsigned int address, unsigned int size);

    void DefineHeap(char *memSpaceName, char *name, unsigned int address);

    void SwitchBuffers();

private:
    void EndLog();

    void Activate();
};

} // namespace Juice

#endif // JUICE_JUICEMEMLOGGER_H
