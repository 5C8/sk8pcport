// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The sync log: checksum accumulation, the token memory blocks the log allocates from, and
/// printing the logged tokens to a file.

#include "synclog.h"

#include "ilogfile.h"
#include "EASTL/internal/smart_ptr.h"
#include "EASTL/scoped_ptr.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

/// Size in bytes of one token memory block, per sync level (more detail logs more tokens).
static const unsigned int kBlockSizes[4] = { 0x20u, 0x400u, 0x800u, 0x2800u };

namespace Sk8 {

/// The most token memory a log of each sync level held before it was cleared.
unsigned int gHighWaterMark[4];

/**
  \brief Gets the allocator the sync logs' token blocks come from.
  \return The online memory category's core allocator.
*/
// 0x830BAE90
xcore::Allocator &GetSyncAllocator()
{
    return SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get()
        .GetCoreAllocator(kMemCategory_Online);
}

/**
  \brief Creates an empty log.
  \param level  How much detail the log records.
  \param scope  Whether the log covers the world or one entity.
*/
// 0x830C2390
SyncLog::SyncLog(SyncLog::SyncLevel level, SyncLog::SyncScope scope)
    : mHead(NULL),
      mTail(NULL),
      mCRC(0),
      mLevel(level),
      mScope(scope),
      mBytesAllocated(0),
      mBlock(NULL),
      mBegin(0),
      mEnd(0)
{
}

/**
  \brief Frees the log's token blocks.
*/
// 0x830C5468
SyncLog::~SyncLog()
{
    Clear();
}

/**
  \brief Frees every token block, records the high-water mark of the log's level and resets the
         checksum and token list.
*/
// 0x830C2448
#line 68
void SyncLog::Clear()
{
    PROFILE_FUNCTION();
    xcore::Allocator &allocator = GetSyncAllocator();

    for (BlockVector::iterator it = mUsed.begin(), itEnd = mUsed.end(); it != itEnd; ++it)
        allocator.Free(*it, 0);
    mUsed.clear();

    if (mBytesAllocated > gHighWaterMark[mLevel])
        gHighWaterMark[mLevel] = mBytesAllocated;

    mBlock = NULL;
    mEnd = 0;
    mBegin = 0;
    mCRC = 0;
    mBytesAllocated = 0;
    mTail = NULL;
    mHead = NULL;
}

/**
  \brief Allocates a new token block of the log level's size and makes it the current block.
*/
// 0x830C6A40
void SyncLog::AllocateBlock()
{
    mBlock = static_cast<char *>(GetSyncAllocator().Alloc(kBlockSizes[mLevel], "SyncTokenBlock", 0));
    mBegin = 0;
    mEnd = kBlockSizes[mLevel];
    mBytesAllocated += mEnd;
    mUsed.push_back(mBlock);
}

/**
  \brief Allocates memory for a token from the current block, starting a new block when it does
         not fit.
  \param size       Bytes to allocate.
  \param alignment  Alignment of the memory (a power of two).
  \return           The memory.
*/
// 0x830C6B80
void *SyncLog::Allocate(unsigned int size, unsigned int alignment)
{
    // Binary behaviour, kept: the >= starts a new block even when the request exactly fills the
    // rest of the current one, and a request larger than a whole block never fits (endless loop).
    const unsigned int alignMask = alignment - 1;
    unsigned int offset = (mBegin + alignMask) & ~alignMask;
    while (offset + size >= mEnd)
    {
        AllocateBlock();
        offset = (mBegin + alignMask) & ~alignMask;
    }

    void *memory = &mBlock[offset];
    mBegin = offset + size;
    return memory;
}

/**
  \brief Writes the checksum and every logged token to a log file.
  \param filename  Name of the file to create.
*/
// 0x830BAF08
void SyncLog::PrintToFile(const char *filename) const
{
    eastl::scoped_ptr<ILogfile> logFile(CreateLogFile(filename));
    if (logFile)
    {
        logFile->Log("Checksum = %u\n", mCRC);
        if (mHead != NULL)
            mHead->Print(logFile.get());
    }
}

/**
  \brief Moves another log's tokens and token blocks to the end of this log and adds its checksum.
  \param src  The log to take from; left with no tokens and no blocks.
*/
// 0x830C6C18
void SyncLog::Append(SyncLog &src)
{
    mCRC += src.mCRC;

    // Relinks the source's tokens one by one (they are already chained, so only the first link
    // changes anything).
    for (SyncToken *token = src.mHead; token != NULL; token = token->mNext)
        AddToken(token);

    for (BlockVector::iterator it = src.mUsed.begin(), itEnd = src.mUsed.end(); it != itEnd; ++it)
        mUsed.push_back(*it);

    // The source keeps its checksum and byte count; only its blocks and tokens are taken.
    src.mUsed.clear();
    src.mBlock = NULL;
    src.mEnd = 0;
    src.mBegin = 0;
    src.mTail = NULL;
    src.mHead = NULL;
}

} // namespace Sk8
