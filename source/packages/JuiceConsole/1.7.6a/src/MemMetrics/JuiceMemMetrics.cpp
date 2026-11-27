// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MemMetricsMgr: Juice memory metrics. Packs the game's memory events (RAM spaces, heaps,
/// allocations and frees with their call stacks, labels) into METRICS_MEMORY messages for the
/// server, which rebuilds the memory layout from them.

#include "error/juiceerrormanager.h"
#include "juicecore/juicecom.h"
#include "memmetrics/juicememmetrics.h"
#include "system/juicesystemmanager.h"
#include "threading/juicethreadmanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>

namespace Juice {

MemMetricsMgr *(*MemMetricsMgr::Activate)() = MemMetricsMgr::InstanceFunction;

/// Event codes of a METRICS_MEMORY message: each event is one of these chars, then its fields.
enum
{
    kEventAlloc = 'a',
    kEventBegin = 'b',          ///< Starts a METRICS_MEMORY message.
    kEventClearHeap = 'c',
    kEventRemoveHeap = 'd',
    kEventEnd = 'e',            ///< Ends a METRICS_MEMORY message.
    kEventFree = 'f',
    kEventDefineHeap = 'h',
    kEventAllocInfo = 'i',
    kEventLabel = 'l',
    kEventDefineRamSpace = 's',
    kEventInit = 'v'            ///< Sent once by InitMemoryMonitor, with two zero ints.
};

enum
{
    kMaxStackValues = 32,       ///< Call stack levels GetCallStack can capture (ErrorManager's limit).
    kSkippedStackLevels = 3     ///< Innermost levels left out of each event (the memory metrics code itself).
};

/**
  \brief Starts disabled, not initialized and without a server connection, starts the send timer
         and registers itself in JuiceMgrAccess.
*/
// 0x837001E8
MemMetricsMgr::MemMetricsMgr()
{
    mEnabled = false;
    mInitialized = false;
    mComEnabled = false;
    mTimerStartTime = SystemManager::GetCurrentSystemTime();
    mTimerDiff = 0;
    JuiceMgrAccess::pMemMetricsMgr = this;
}

/**
  \brief Returns the memory metrics manager, constructing it on first use.
*/
// 0x83700280
MemMetricsMgr *MemMetricsMgr::InstanceFunction()
{
    static MemMetricsMgr MemMetricsMgrInstance;

    return &MemMetricsMgrInstance;
}

/**
  \brief Handles a message from the server: METRICS_ENABLE lets the buffered data go to the server,
         METRICS_DISABLE stops the memory metrics; anything else is reported as an invalid command.
  \param message  A Command of the metrics block.
*/
// 0x837002F0
void MemMetricsMgr::ProcessMessage(const int message)
{
    switch (message)
    {
        case METRICS_ENABLE:
            DebugSystem::WinPrint("JUICE Memory Metrics communication has been activated by the server.\n");
            mComEnabled = true;
            mInitialized = true;
            break;

        case METRICS_DISABLE:
            DebugSystem::WinPrint("JUICE Memory Metrics has been disabled by the server.\n");
            mEnabled = false;
            mInitialized = true;
            break;

        default:
            // 75 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(75, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Memory Metrics Manager.");
            break;
    }
}

/**
  \brief Takes the communicator and tells the server that memory metrics are ready (METRICS_INIT;
         queued, not sent here).
  \param communicator  The Juice communicator.
*/
// 0x837003B0
void MemMetricsMgr::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom->NewMsg(METRICS_INIT);
    mCom->EndMsg();
}

/**
  \brief Stops the memory metrics.
*/
// 0x83700400
void MemMetricsMgr::Disable()
{
    mEnabled = false;
}

/**
  \brief Sends the buffered events once MAX_TIME_TO_WAIT_BETWEEN_SENDS milliseconds have passed
         since the last send.
*/
// 0x83700418
void MemMetricsMgr::Update()
{
    mTimerDiff += SystemManager::GetTimeElapsed(mTimerStartTime);

    if (mTimerDiff >= MAX_TIME_TO_WAIT_BETWEEN_SENDS)
        SendData();
}

/**
  \brief Starts the memory metrics on a game-supplied buffer and writes the first event.

  The first maxSendSize bytes of the buffer hold the message being written; the rest are overflow
  segments that keep full messages until the server is connected.

  \param buff                  The buffer.
  \param size                  Its size, a multiple of maxSendSize.
  \param maxSendSize           Size of one message (and of each overflow segment).
  \param callstackDepth        Call stack levels sent with each event.
  \param moduleName            The game executable's module name (for the map file offset).
  \param preferredLoadAddress  The module's preferred load address (for the map file offset).
*/
// 0x83700478
void MemMetricsMgr::InitMemoryMonitor(char *buff, unsigned int size, unsigned int maxSendSize, unsigned int callstackDepth, const char *moduleName, unsigned int preferredLoadAddress)
{
    JUICE_ASSERT(size >= maxSendSize);
    JUICE_ASSERT((size % maxSendSize) == 0);

    mWriteBuff = buff;
    mWriteBuffSize = size;
    mMaxSendSize = maxSendSize;
    mUsedOverFlowBufferSegment = 0;
    mNumberOfOverFlowSegments = mWriteBuffSize / mMaxSendSize - 1;
    mStackDepth = callstackDepth;
    mXBModuleName = moduleName;
    mPreferredLoadAddress = preferredLoadAddress;
    mWriter.InitWriter(mWriteBuff, mMaxSendSize, mMaxSendSize);
    mEnabled = true;

    if (WriterStart())
    {
        mWriter.PutChar(kEventInit);
        mWriter.PutInt(0);
        mWriter.PutInt(0);
        WriterEnd();
    }
}

/**
  \brief Sends everything buffered so far and moves to a new buffer. Only possible while the
         server is connected; otherwise the memory metrics are disabled.
  \param buff         The new buffer.
  \param size         Its size, a multiple of maxSendSize.
  \param maxSendSize  Size of one message (and of each overflow segment).
*/
// 0x837005D8
void MemMetricsMgr::ChangeBuffer(char *buff, unsigned int size, unsigned int maxSendSize)
{
    mWriter.LockWriter();

    if (mEnabled)
    {
        if (mCom == NULL || !mComEnabled)
        {
            DebugSystem::WinPrint("JUICE Memory Metrics buffer change may only be done if there is an active juice connection to dump the current data to, memory metrics will now disable.\n");
            mEnabled = false;
        }
        else
        {
            DebugSystem::WinPrint("JUICE Memory Metrics switching to new buffer.\n");
            SendData();

            JUICE_ASSERT(size >= maxSendSize);
            JUICE_ASSERT((size % maxSendSize) == 0);

            mWriteBuff = buff;
            mWriteBuffSize = size;
            mMaxSendSize = maxSendSize;
            mUsedOverFlowBufferSegment = 0;
            mNumberOfOverFlowSegments = mWriteBuffSize / mMaxSendSize - 1;
            mWriter.InitWriter(mWriteBuff, mMaxSendSize, mMaxSendSize);
        }
    }

    mWriter.UnlockWriter();
}

/**
  \brief Defines a memory space of the hardware (main RAM, VRAM, ...).
  \param memSpaceName  Name of the memory space.
  \param address       Its start address.
  \param size          Its size.
*/
// 0x83700728
void MemMetricsMgr::DefineRamSpace(const char *memSpaceName, unsigned int address, unsigned int size)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventDefineRamSpace);
        mWriter.PutString(memSpaceName);
        mWriter.PutInt(address);
        mWriter.PutInt(size);
        WriterEnd();
    }
}

/**
  \brief Promotes the first allocation at an address to a heap with the given name.
  \param memSpaceName  Name of the memory space.
  \param heapName      Name of the heap.
  \param address       The heap's address.
*/
// 0x837007B0
void MemMetricsMgr::DefineHeap(const char *memSpaceName, const char *heapName, unsigned int address)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventDefineHeap);
        mWriter.PutString(memSpaceName);
        mWriter.PutString(heapName);
        mWriter.PutInt(address);
        WriterEnd();
    }
}

/**
  \brief Removes all the children of the first heap at an address.
  \param memSpaceName  Name of the memory space.
  \param address       The heap's address.
*/
// 0x83700838
void MemMetricsMgr::ClearHeap(const char *memSpaceName, unsigned int address)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventClearHeap);
        mWriter.PutString(memSpaceName);
        mWriter.PutInt(address);
        mWriter.PutInt(SystemManager::GetTick());
        mWriter.PutInt(ThreadManager::GetOSThreadID());
        PutCallStack();
        WriterEnd();
    }
}

/**
  \brief Removes the first heap at an address, with all its children.
  \param memSpaceName  Name of the memory space.
  \param address       The heap's address.
*/
// 0x837008E0
void MemMetricsMgr::RemoveHeap(const char *memSpaceName, unsigned int address)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventRemoveHeap);
        mWriter.PutString(memSpaceName);
        mWriter.PutInt(address);
        mWriter.PutInt(SystemManager::GetTick());
        mWriter.PutInt(ThreadManager::GetOSThreadID());
        PutCallStack();
        WriterEnd();
    }
}

/**
  \brief Logs an allocation.
  \param memSpaceName   Name of the memory space.
  \param userTag        The allocation's name.
  \param address        Its address.
  \param requestedSize  The size asked for.
  \param allocatedSize  The size the allocator used.
  \param alingmnet      The alignment.
*/
// 0x83700988
void MemMetricsMgr::Alloc(const char *memSpaceName, const char *userTag, unsigned int address, unsigned int requestedSize, unsigned int allocatedSize, unsigned int alingmnet)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventAlloc);
        mWriter.PutString(memSpaceName);
        mWriter.PutString(userTag);
        mWriter.PutInt(address);
        mWriter.PutInt(requestedSize);
        mWriter.PutInt(allocatedSize);
        mWriter.PutInt(alingmnet);
        mWriter.PutInt(SystemManager::GetTick());
        mWriter.PutInt(ThreadManager::GetOSThreadID());
        PutCallStack();
        WriterEnd();
    }
}

/**
  \brief Attaches extra information (e.g. the asset using it) to an allocation.
  \param memSpaceName  Name of the memory space.
  \param address       The allocation's address.
  \param info          The information.
*/
// 0x83700A80
void MemMetricsMgr::AllocInfo(const char *memSpaceName, unsigned int address, const char *info)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventAllocInfo);
        mWriter.PutString(memSpaceName);
        mWriter.PutInt(address);
        mWriter.PutString(info);
        WriterEnd();
    }
}

/**
  \brief Logs a free.
  \param memSpaceName  Name of the memory space.
  \param address       The freed allocation's address.
*/
// 0x83700B08
void MemMetricsMgr::Free(const char *memSpaceName, unsigned int address)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventFree);
        mWriter.PutString(memSpaceName);
        mWriter.PutInt(address);
        mWriter.PutInt(SystemManager::GetTick());
        mWriter.PutInt(ThreadManager::GetOSThreadID());
        PutCallStack();
        WriterEnd();
    }
}

/**
  \brief Marks a game flow event ("loading front-end", "in game play", ...).
  \param label  The label.
*/
// 0x83700BB0
void MemMetricsMgr::SetLabel(const char *label)
{
    if (WriterStart())
    {
        mWriter.PutChar(kEventLabel);
        mWriter.PutString(label);
        WriterEnd();
    }
}

/**
  \brief Writes the current call stack (map file addresses, at most mStackDepth levels): the level
         count, then the addresses.
*/
// 0x83700C10
void MemMetricsMgr::PutCallStack()
{
    unsigned int stackValues[kMaxStackValues];
    int totalLevels = 0;

    totalLevels = ErrorManager::GetCallStack(stackValues, mStackDepth + kSkippedStackLevels, ErrorManager::GetMapfileOffset(mXBModuleName, mPreferredLoadAddress));

    int sendLevels = totalLevels - kSkippedStackLevels;
    if (sendLevels < 0)
        sendLevels = 0;

    mWriter.PutInt(sendLevels);

    for (int i = 0; i < sendLevels; ++i)
        mWriter.PutInt(stackValues[i + kSkippedStackLevels]);
}

/**
  \brief Locks the writer for an event and starts a METRICS_MEMORY message if none is open.
         Disables the memory metrics when fewer than SEND_THRESHOLD bytes are left.
  \return  true if the event can be written (then WriterEnd must follow).
*/
// 0x83700CE8
bool MemMetricsMgr::WriterStart()
{
    mWriter.LockWriter();

    if (mEnabled && mWriter.WriteBufferRemaining() >= SEND_THRESHOLD)
    {
        mWriter.LockWriter();

        if (mWriter.WriteBufferConsumed() == 0)
        {
            mWriter.NewMsg(METRICS_MEMORY);
            mWriter.PutChar(kEventBegin);
            mWriter.UnlockWriter();
        }
    }
    else if (mEnabled == true)
    {
        mEnabled = false;
        DebugSystem::WinPrint("JUICE Memory Metrics buffer has been exceeded, Memory metrics will now disable\n");
    }

    mWriter.UnlockWriter();
    return mEnabled;
}

/**
  \brief Ends an event: sends the message when fewer than SEND_THRESHOLD bytes are left, and
         unlocks the writer.
*/
// 0x83700DC8
void MemMetricsMgr::WriterEnd()
{
    if (mWriter.WriteBufferRemaining() < SEND_THRESHOLD)
        SendData();

    mWriter.UnlockWriter();
}

/**
  \brief Sends what is buffered.
*/
// 0x83700E10
void MemMetricsMgr::Flush()
{
    SendData();
}

/**
  \brief Ends the open METRICS_MEMORY message and sends it, after the overflow segments filled
         while the server was not connected. Without a connection the message goes into the next
         overflow segment instead; when they are all used the memory metrics are disabled.
         Restarts the send timer.
*/
// 0x83700E38
void MemMetricsMgr::SendData()
{
    mWriter.LockWriter();

    if (mEnabled && mWriter.WriteBufferConsumed() != 0)
    {
        mWriter.LockWriter();
        mWriter.PutChar(kEventEnd);
        mWriter.EndMsg();

        if (mCom == NULL || !mComEnabled)
        {
            ++mUsedOverFlowBufferSegment;
            DebugSystem::WinPrint("JUICE Memory Metrics using %d / %d over flow buffer.\n", mUsedOverFlowBufferSegment, mNumberOfOverFlowSegments);

            if (mUsedOverFlowBufferSegment > mNumberOfOverFlowSegments)
            {
                DebugSystem::WinPrint("JUICE Memory Metrics buffer and overflow buffers have been exceeded, Memory metrics will now disable\n");
                mEnabled = false;
            }
            else
            {
                // Keep the message in the next overflow segment and start over in the first.
                memcpy(&mWriteBuff[mUsedOverFlowBufferSegment * mMaxSendSize], mWriteBuff, mMaxSendSize);
                mWriter.ResetWriteBuffer();
            }
        }
        else
        {
            if (mUsedOverFlowBufferSegment > 0)
            {
                for (unsigned int overflowBuffNum = 1; overflowBuffNum <= mUsedOverFlowBufferSegment; ++overflowBuffNum)
                {
                    JuiceMsgWriter overflowWriter;
                    overflowWriter.InitWriter(&mWriteBuff[overflowBuffNum * mMaxSendSize], mMaxSendSize, mMaxSendSize);
                    overflowWriter.PutMsg(overflowWriter.GetDataWriteBuffer());
                    mCom->Send(&overflowWriter);
                }

                mUsedOverFlowBufferSegment = 0;
            }

            mCom->Send(&mWriter);
        }
    }

    mTimerStartTime = SystemManager::GetCurrentSystemTime();
    mTimerDiff = 0;
    mWriter.UnlockWriter();
}

} // namespace Juice
