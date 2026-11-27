// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMemLogger: XAllocator's memory log that reports the game's allocations and frees to the Juice memory
/// monitor, one Juice memory space per heap (three for the physical heap).

#include "juicememlogger.h"

#include "juicecore/juicecore.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"   // xcore::GetHeapSetup
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/xallocator.h"

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

// The executable the Juice memory monitor resolves call stacks in.
static const char JUICE_MODULE_NAME[14] = "sk8_na_zd.xex";

namespace Juice {

/// No buffer yet; the logger is not initialized.
// 0x82A98788
JuiceMemLogger::JuiceMemLogger()
    : mPreBuffer(NULL)
    , mState(kLogState_None)
{
    rw::core::stdc::MemFill8(mLogTextBuffer, 0, sizeof(mLogTextBuffer));
}

// 0x82A987F8
JuiceMemLogger::~JuiceMemLogger()
{
}

/**
  \brief Starts the Juice memory monitor in a buffer that collects the log until Juice runs, and tells it the
         memory spaces: each XAllocator heap, and for the physical heap its three page size ranges.
  \param prebuffer      The buffer (freed by SwitchBuffers).
  \param preBufferSize  Its size.
*/
// 0x82AA3A80
void JuiceMemLogger::Initialize(char *prebuffer, unsigned int preBufferSize)
{
    rw::core::stdc::MemFill8(prebuffer, 0, preBufferSize);
    mPreBuffer = prebuffer;
    JuiceHook::Instance()->InitMemoryMonitor(prebuffer, preBufferSize, kLogSendSize, kCallStackDepth, JUICE_MODULE_NAME, kPreferredLoadAddress);

    for (unsigned int heap = 0; heap < TheXAllocator::Get().GetNumHeaps(); ++heap)
    {
        const xcore::tHeapSetup *heapSetup = xcore::GetHeapSetup(heap);
        if (heapSetup == NULL)
            break;

        const xcore::tHeapInfo *heapInfo = TheXAllocator::Get().GetHeapInfo(heapSetup->mID);
        if (heapInfo == NULL)
            break;

        rw::core::stdc::Snprintf(mHeapNames[heap], sizeof(mHeapNames[heap]), "%s", heapInfo->mName);
        mHeapMemTypes[heap] = heapInfo->mMemType;
        if (heapInfo->mMemType == xcore::kMemType_Physical)
        {
            JuiceHook::Instance()->DefineRamSpace("PhysicalMain_64KB", 0xA0000000, 0x20000000);
            JuiceHook::Instance()->DefineRamSpace("PhysicalMain_16MB", 0xC0000000, 0x20000000);
            JuiceHook::Instance()->DefineRamSpace("PhysicalMain_4KB", 0xE0000000, 0x1FFFFFFF);
        }
        else
        {
            JuiceHook::Instance()->DefineRamSpace(heapInfo->mName, reinterpret_cast<unsigned int>(heapInfo->mHeapBase), heapInfo->mHeapSize);
        }
    }

    mState = kLogState_Initialized;
}

/// Moves the memory monitor to the logger's own text buffer and frees the start-up buffer.
// 0x82A98810
void JuiceMemLogger::SwitchBuffers()
{
    JuiceHook::Instance()->ChangeMemoryMonitorBuffer(mLogTextBuffer, sizeof(mLogTextBuffer), kLogSendSize);
    if (mPreBuffer != NULL)
    {
        delete[] mPreBuffer;
        mPreBuffer = NULL;
    }
    mState = kLogState_Active;
}

/**
  \brief Reports an allocation: in the physical memory space its address falls in, or (for the other heaps) in
         every heap that is not physical.
  \param memType       Physical or virtual memory.
  \param categoryName  The memory category (reported as the user tag).
  \param blockName     Unused.
  \param blockPtr      The block.
  \param blockSize     Its allocated size.
  \param requestedSize The size asked for.
  \param requestedAlign The alignment asked for.
  \param requestedAlignOffset, allocIndex, totalAllocatedSize, headerSize  Unused.
*/
// 0x82AA3CE8
void JuiceMemLogger::LogAlloc(xcore::eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize)
{
    if (memType == xcore::kMemType_Physical)
    {
        // The physical memory space by address: 4 KB, 16 MB or 64 KB pages.
        unsigned int address = reinterpret_cast<unsigned int>(blockPtr);
        if (address > 0xDFFFFFFF)
        {
            JuiceHook::Instance()->Alloc("PhysicalMain_4KB", categoryName, address, requestedSize, blockSize, requestedAlign);
        }
        else if (address > 0xBFFFFFFF)
        {
            JuiceHook::Instance()->Alloc("PhysicalMain_16MB", categoryName, address, requestedSize, blockSize, requestedAlign);
        }
        else if (address > 0x9FFFFFFF)
        {
            JuiceHook::Instance()->Alloc("PhysicalMain_64KB", categoryName, address, requestedSize, blockSize, requestedAlign);
        }
        else
        {
#line 164
            XCORE_ASSERT_MSG(false, "Problem with XALLOC_IS_PHYSICAL detecting physical memory");
        }
    }
    else
    {
        // As shipped: the block is reported in each heap that is not physical.
        for (unsigned int heap = 0; heap < TheXAllocator::Get().GetNumHeaps(); ++heap)
        {
            if (mHeapMemTypes[heap] == xcore::kMemType_Physical)
                continue;

            const xcore::tHeapSetup *heapSetup = xcore::GetHeapSetup(heap);
            if (heapSetup == NULL)
                return;
            if (TheXAllocator::Get().GetHeapInfo(heapSetup->mID) == NULL)
                return;

            JuiceHook::Instance()->Alloc(mHeapNames[heap], categoryName, reinterpret_cast<unsigned int>(blockPtr), requestedSize, blockSize, requestedAlign);
        }
    }
}

/**
  \brief Reports a free, in the memory spaces LogAlloc reports the allocation in.
  \param memType   Physical or virtual memory.
  \param blockPtr  The block.
  \param blockSize, allocIndex, totalAllocatedSize  Unused.
*/
// 0x82AA3F20
void JuiceMemLogger::LogFree(xcore::eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize)
{
    if (memType == xcore::kMemType_Physical)
    {
        // The physical memory space by address: 4 KB, 16 MB or 64 KB pages.
        unsigned int address = reinterpret_cast<unsigned int>(blockPtr);
        if (address > 0xDFFFFFFF)
        {
            JuiceHook::Instance()->Free("PhysicalMain_4KB", address);
        }
        else if (address > 0xBFFFFFFF)
        {
            JuiceHook::Instance()->Free("PhysicalMain_16MB", address);
        }
        else if (address > 0x9FFFFFFF)
        {
            JuiceHook::Instance()->Free("PhysicalMain_64KB", address);
        }
        else
        {
#line 234
            XCORE_ASSERT_MSG(false, "Problem with XALLOC_IS_PHYSICAL detecting physical memory");
        }
    }
    else
    {
        for (unsigned int heap = 0; heap < TheXAllocator::Get().GetNumHeaps(); ++heap)
        {
            if (mHeapMemTypes[heap] == xcore::kMemType_Physical)
                continue;

            const xcore::tHeapSetup *heapSetup = xcore::GetHeapSetup(heap);
            if (heapSetup == NULL)
                return;
            if (TheXAllocator::Get().GetHeapInfo(heapSetup->mID) == NULL)
                return;

            JuiceHook::Instance()->Free(mHeapNames[heap], reinterpret_cast<unsigned int>(blockPtr));
        }
    }
}

// 0x82A988B0
void JuiceMemLogger::LogLabel(const char *label)
{
    JuiceHook::Instance()->SetLabel(label);
}

// 0x82A98900
void JuiceMemLogger::Tick()
{
}

// 0x82A98908
void JuiceMemLogger::Flush()
{
}

// 0x82A98910
void JuiceMemLogger::DefineRamSpace(char *name, unsigned int address, unsigned int size)
{
    JuiceHook::Instance()->DefineRamSpace(name, address, size);
}

// 0x82A98960
void JuiceMemLogger::DefineHeap(char *memSpaceName, char *name, unsigned int address)
{
    JuiceHook::Instance()->DefineHeap(memSpaceName, name, address);
}

} // namespace Juice
