// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MemMetricsMgr: streams the game's memory events (RAM spaces, heaps, allocations, frees) to the
/// Juice server's memory metrics tool.

#ifndef MEMMETRICS_JUICEMEMMETRICS_H
#define MEMMETRICS_JUICEMEMMETRICS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juicemsgwriter.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/// Singleton processor that writes memory events (RAM space and heap definitions, allocations with
/// their call stacks, frees, labels) into a game-supplied buffer, sent to the server when fewer than
/// SEND_THRESHOLD bytes of it are left or MAX_TIME_TO_WAIT_BETWEEN_SENDS milliseconds have passed;
/// while the server is not connected, full messages are kept in the buffer's overflow segments.
class MemMetricsMgr : public Processor
{
public:
    static MemMetricsMgr *(*Activate)();
private:
    static const int SEND_THRESHOLD = 512;
    JuiceMsgWriter mWriter;
    char *mWriteBuff;
    unsigned int mWriteBuffSize;
    unsigned int mMaxSendSize;
    unsigned int mUsedOverFlowBufferSegment;
    unsigned int mNumberOfOverFlowSegments;
    bool mComEnabled;
    unsigned int mStackDepth;
    unsigned int mPreferredLoadAddress;
    const char *mXBModuleName;
    static const unsigned int MAX_TIME_TO_WAIT_BETWEEN_SENDS = 1000;
    unsigned int mTimerStartTime;
    unsigned int mTimerDiff;

public:
    static MemMetricsMgr *InstanceFunction();

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void Update();

    virtual void Flush();

    virtual void Disable();

    void InitMemoryMonitor(char *buff, unsigned int size, unsigned int maxSendSize, unsigned int callstackDepth, const char *moduleName, unsigned int preferredLoadAddress);

    void ChangeBuffer(char *buff, unsigned int size, unsigned int maxSendSize);

    void DefineRamSpace(const char *memSpaceName, unsigned int address, unsigned int size);

    void DefineHeap(const char *memSpaceName, const char *heapName, unsigned int address);

    void ClearHeap(const char *memSpaceName, unsigned int address);

    void RemoveHeap(const char *memSpaceName, unsigned int address);

    void Alloc(const char *memSpaceName, const char *userTag, unsigned int address, unsigned int requestedSize, unsigned int allocatedSize, unsigned int alingmnet);

    void AllocInfo(const char *memSpaceName, unsigned int address, const char *info);

    void Free(const char *memSpaceName, unsigned int address);

    void SetLabel(const char *label);

private:
    void PutCallStack();

    bool WriterStart();

    void WriterEnd();

    void SendData();

    MemMetricsMgr();

    virtual ~MemMetricsMgr()
    {
    }
};

} // namespace Juice

#endif // MEMMETRICS_JUICEMEMMETRICS_H
