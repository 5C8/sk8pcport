// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::XMemLog: records allocations, frees and labels with their call stacks and writes them to
/// a comma-separated text log file.

#include "ppmalloc/internal/shared.h"   // EA::Allocator::GetCallStack
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memlog.h"

#include <stdio.h>
#include <string.h>

#if defined(EA_PLATFORM_XENON)
#define XMEMLOG_FOPEN_PATH(path, buf) (path)
#else
// PC port: a console path (d:\..., relative = d:) becomes the host path of the platform layer.
#include "sk8pc/paths.h"
#define XMEMLOG_FOPEN_PATH(path, buf) sk8pc::MapFopenPath((path), (buf), sizeof(buf))
#endif

namespace xcore {

/// Names of the eMemType values, as the log prints them.
const char *kMemTypeNames[2] = { "RAM", "PHYSICAL" };

/// Call-stack levels LogAlloc and LogFree capture; the first kSkippedStackLevels of them (the
/// logging code itself) are not recorded.
enum
{
    kCapturedStackLevels = 32,
    kSkippedStackLevels = 3
};

// The functions sit on the lines they have in the original memlog.cpp (#line), so that the assert
// in FlushLog passes the binary's __LINE__ (273).

/**
  \brief Creates the log; nothing is written until the first flush.
  \param filename        File the log is written to.
  \param fileLoader      Kept in mFileLoader (the log writes with stdio).
  \param logBufferSize   Number of entries each of the two entry lists reserves.
*/
#line 17
// 0x8391D178
XMemLog::XMemLog(const char *filename, FileLoader *fileLoader, unsigned int logBufferSize)
    : mMutex(NULL, true),
      mFlushMutex(NULL, true)
{
    rw::core::stdc::StringCopy(mFilename, filename);
    mFileLoader = fileLoader;
    mLogEntryList[0].reserve(logBufferSize);
    mLogEntryList[1].reserve(logBufferSize);
    mCurrentIndex = 0;
    mCurrentFrame = 0;
    mLogState = kLogState_None;
}

/**
  \brief Destroys the log. Entries not yet flushed are not written.
*/
#line 30
// 0x8391BBF0
XMemLog::~XMemLog()
{
}

/**
  \brief Records an allocation, with the call stack that made it.
  \param memType               Memory the block is in.
  \param categoryName          Memory category of the block.
  \param blockName             Name of the block (NULL: "Unnamed"); at most 31 characters are kept.
  \param blockPtr              The block.
  \param blockSize             Size of the block.
  \param requestedSize         Size the caller asked for.
  \param requestedAlign        Alignment the caller asked for.
  \param requestedAlignOffset  Alignment offset the caller asked for.
  \param allocIndex            Allocation counter.
  \param totalAllocatedSize    Memory allocated in total.
  \param headerSize            Size of the allocator's block header.
*/
#line 35
// 0x8391DAD8
void XMemLog::LogAlloc(eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize)
{
    LogEntry entry;

    entry.mLogEntryType = kLogEntryType_Alloc;
    entry.mAllocData.mCategoryName = categoryName;

    if (blockName == NULL)
    {
        rw::core::stdc::StringCopy(entry.mAllocData.mBlockName, "Unnamed");
    }
    else
    {
        rw::core::stdc::StringnCopy(entry.mAllocData.mBlockName, blockName, kBlockNameLen - 1);
        entry.mAllocData.mBlockName[kBlockNameLen - 1] = '\0';
    }

    entry.mAllocData.mMemType = memType;
    entry.mAllocData.mBlockPtr = blockPtr;
    entry.mAllocData.mBlockSize = blockSize;
    entry.mAllocData.mRequestedSize = requestedSize;
    entry.mAllocData.mRequestedAlign = requestedAlign;
    entry.mAllocData.mRequestedAlignOffset = requestedAlignOffset;
    entry.mAllocData.mAllocIndex = allocIndex;
    entry.mAllocData.mTotalAllocatedSize = totalAllocatedSize;
    entry.mAllocData.mAllocFrameNumber = mCurrentFrame;
    entry.mAllocData.mHeaderSize = headerSize;

    void *pStackLevels[kCapturedStackLevels] = { NULL };
    EA::Allocator::GetCallStack(pStackLevels, kCapturedStackLevels);

    for (int i = 0; i < kMaxStackEntries; ++i)
        entry.mAllocData.mStack[i] = pStackLevels[kSkippedStackLevels + i];

    AddLogEntry(entry);
}

/**
  \brief Records a free, with the call stack that made it.
  \param memType             Memory the block was in.
  \param blockPtr            The block.
  \param blockSize           Size of the block.
  \param allocIndex          Allocation counter.
  \param totalAllocatedSize  Memory allocated in total.
*/
#line 76
// 0x8391DBC8
void XMemLog::LogFree(eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize)
{
    LogEntry entry;

    entry.mLogEntryType = kLogEntryType_Free;
    entry.mFreeData.mMemType = memType;
    entry.mFreeData.mBlockPtr = blockPtr;
    entry.mFreeData.mBlockSize = blockSize;
    entry.mFreeData.mAllocIndex = allocIndex;
    entry.mFreeData.mTotalAllocatedSize = totalAllocatedSize;
    entry.mFreeData.mAllocFrameNumber = mCurrentFrame;

    void *pStackLevels[kCapturedStackLevels] = { NULL };
    EA::Allocator::GetCallStack(pStackLevels, kCapturedStackLevels);

    for (int i = 0; i < kMaxStackEntries; ++i)
        entry.mFreeData.mStack[i] = pStackLevels[kSkippedStackLevels + i];

    AddLogEntry(entry);
}

/**
  \brief Records a label and flushes the log.
  \param label  The label text (the pointer is kept until the flush).
*/
#line 101
// 0x8391DC70
void XMemLog::LogLabel(const char *label)
{
    LogEntry entry;

    entry.mLogEntryType = kLogEntryType_Label;
    entry.mLabelData.mLabel = label;
    entry.mLabelData.mAllocFrameNumber = mCurrentFrame;
    AddLogEntry(entry);
    Flush();
}

/**
  \brief Appends an entry to the current entry list; a full list is swapped out and written first.
  \param entry  The entry.
*/
#line 113
// 0x8391D7E8
void XMemLog::AddLogEntry(const XMemLog::LogEntry &entry)
{
    mMutex.Lock();

    if (CurrentLog().size() == CurrentLog().capacity())
    {
        // Swap lists under mFlushMutex, so that other threads can keep logging into the other
        // list while this one is written.
        mFlushMutex.Lock();
        mCurrentIndex = 1 - mCurrentIndex;
        mMutex.Unlock();
        FlushLog();
        mFlushMutex.Unlock();
        mMutex.Lock();
    }

    CurrentLog().push_back(entry);
    mMutex.Unlock();
}

/**
  \brief Writes the entries recorded so far to the log file.
*/
#line 145
// 0x8391BC70
void XMemLog::Flush()
{
    mMutex.Lock();

    if (CurrentLog().size() != 0)
    {
        mFlushMutex.Lock();
        mCurrentIndex = 1 - mCurrentIndex;
        mMutex.Unlock();
        FlushLog();
        mFlushMutex.Unlock();
        mMutex.Lock();
    }

    mMutex.Unlock();
}

/**
  \brief Formats the entries of the list that is not current as text lines and appends them to
         the log file (starting the file first if needed), then empties the list.
*/
#line 164
// 0x8391A168
void XMemLog::FlushLog()
{
    LogEntryList &log = mLogEntryList[1 - mCurrentIndex];

    if (mLogState == kLogState_None)
        BeginLog();

    unsigned int textBufIndex = 0;
    char lineBuf[1024];

    for (unsigned int iLine = 0; iLine < log.size(); ++iLine)
    {
        const LogEntry &entry = log.at(iLine);

        switch (entry.mLogEntryType)
        {
            case kLogEntryType_Alloc:
            {
                sprintf(lineBuf,
                        "ALLOC,%s:%s,0x%x,%d,%d,%d,%d,%s,%d,%d,CALLSTACK 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, %d\n",
                        entry.mAllocData.mCategoryName,
                        entry.mAllocData.mBlockName,
                        entry.mAllocData.mBlockPtr,
                        entry.mAllocData.mBlockSize,
                        entry.mAllocData.mRequestedSize,
                        entry.mAllocData.mRequestedAlign,
                        entry.mAllocData.mRequestedAlignOffset,
                        kMemTypeNames[entry.mAllocData.mMemType],
                        entry.mAllocData.mAllocIndex,
                        entry.mAllocData.mTotalAllocatedSize,
                        entry.mAllocData.mStack[0], entry.mAllocData.mStack[1], entry.mAllocData.mStack[2], entry.mAllocData.mStack[3], entry.mAllocData.mStack[4],
                        entry.mAllocData.mStack[5], entry.mAllocData.mStack[6], entry.mAllocData.mStack[7], entry.mAllocData.mStack[8], entry.mAllocData.mStack[9],
                        entry.mAllocData.mStack[10], entry.mAllocData.mStack[11], entry.mAllocData.mStack[12], entry.mAllocData.mStack[13], entry.mAllocData.mStack[14],
                        entry.mAllocData.mStack[15], entry.mAllocData.mStack[16], entry.mAllocData.mStack[17], entry.mAllocData.mStack[18], entry.mAllocData.mStack[19],
                        entry.mAllocData.mBlockSize - entry.mAllocData.mRequestedSize);
                break;
            }

            case kLogEntryType_Free:
            {
                // The original prints the call stack from entry.mAllocData.mStack, not from
                // mFreeData.mStack: in the union that is mFreeData.mStack[12..19] followed by
                // whatever lies after it, so FREE lines show a wrong call stack. Kept as the binary.
                sprintf(lineBuf,
                        "FREE,,0x%x,%d,%d,%s,%d,%d,CALLSTACK 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, %d\n",
                        entry.mFreeData.mBlockPtr,
                        entry.mFreeData.mBlockSize,
                        0,
                        kMemTypeNames[entry.mFreeData.mMemType],
                        entry.mFreeData.mAllocIndex,
                        entry.mFreeData.mTotalAllocatedSize,
                        entry.mAllocData.mStack[0], entry.mAllocData.mStack[1], entry.mAllocData.mStack[2],
                        entry.mAllocData.mStack[3], entry.mAllocData.mStack[4], entry.mAllocData.mStack[5],
                        entry.mAllocData.mStack[6], entry.mAllocData.mStack[7], entry.mAllocData.mStack[8],
                        entry.mAllocData.mStack[9], entry.mAllocData.mStack[10], entry.mAllocData.mStack[11],
                        entry.mAllocData.mStack[12], entry.mAllocData.mStack[13], entry.mAllocData.mStack[14],
                        entry.mAllocData.mStack[15], entry.mAllocData.mStack[16], entry.mAllocData.mStack[17],
                        entry.mAllocData.mStack[18], entry.mAllocData.mStack[19],
                        0);
                break;
            }

            case kLogEntryType_Label:
                sprintf(lineBuf, "LABEL,%d,%s\n", entry.mLabelData.mAllocFrameNumber, entry.mLabelData.mLabel);
                break;
        }

        unsigned int lineLen = strlen(lineBuf);
#line 273   // the original's line for this assert (its sprintf calls took more lines)
        XCORE_ASSERT(lineLen < xLENGTHOF( lineBuf ));

        // Write the text buffer out when this line does not fit any more.
        if (textBufIndex + lineLen >= kLogTextBufferSize)
        {
            SyncSave(mFilename, mLogTextBuffer, textBufIndex, kSaveMode_Append);
            textBufIndex = 0;
        }

        strcpy(&mLogTextBuffer[textBufIndex], lineBuf);
        textBufIndex += lineLen;
    }

    if (textBufIndex != 0)
        SyncSave(mFilename, mLogTextBuffer, textBufIndex, kSaveMode_Append);

    log.clear();
}

/**
  \brief Starts the log file: writes the SIZE header lines (512 MB total, an empty heap),
         replacing any earlier file.
*/
#line 297
// 0x83917600
void XMemLog::BeginLog()
{
    mLogState = kLogState_Active;

    sprintf(mLogTextBuffer, "SIZE,total,0x0,536870912,0,536870912\n");
    sprintf(mLogTextBuffer + strlen(mLogTextBuffer), "SIZE,heap,0x%#x,%d,0,536870912\n", 0, 0);
    SyncSave(mFilename, mLogTextBuffer, strlen(mLogTextBuffer), kSaveMode_Overwrite);
}

/**
  \brief Advances the frame counter that entries record.
*/
#line 311
// 0x83912D80
void XMemLog::Tick()
{
    ++mCurrentFrame;
}

/**
  \brief Writes a buffer to a file.
  \param filename   The file.
  \param data       The data.
  \param data_size  Its size in bytes.
  \param mode       Replace the file or append to it.
*/
#line 316
// 0x83912D90
void XMemLog::SyncSave(const char *filename, void *data, unsigned int data_size, XMemLog::eSaveMode mode)
{
    char hostPath[1024]; FILE *file = fopen(XMEMLOG_FOPEN_PATH(filename, hostPath), mode != kSaveMode_Append ? "wt" : "at");

    fwrite(data, 1, data_size, file);
    fclose(file);
}

} // namespace xcore
