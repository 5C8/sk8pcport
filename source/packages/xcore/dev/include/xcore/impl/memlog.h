// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::XMemLog: an IMemLog that records allocations, frees and labels and saves them to a file.

#ifndef XCORE_IMPL_MEMLOG_H
#define XCORE_IMPL_MEMLOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imemlog.h"
#include "eathread/eathread_mutex.h"

namespace xcore {

class FileLoader;

/// The memory log: LogAlloc, LogFree and LogLabel append LogEntry records (with call stacks) to
/// the current one of two entry lists; Flush swaps the lists and FlushLog formats the filled one
/// as comma-separated text in mLogTextBuffer and writes it to mFilename (BeginLog starts the file).
class XMemLog : public IMemLog
{
public:
    enum
    {
        kMaxStackEntries = 20,
        kLogTextBufferSize = 1048576,
        kBlockNameLen = 32,
    };

    /// What a LogEntry records: which of its mAllocData, mFreeData and mLabelData is used.
    enum eLogEntryType
    {
        kLogEntryType_Alloc = 0,
        kLogEntryType_Free = 1,
        kLogEntryType_Label = 2,
    };

    /// Whether the log is recording (BeginLog sets kLogState_Active).
    enum eLogState
    {
        kLogState_None = 0,
        kLogState_Active = 1,
    };

    /// The records of one allocation, one free and one label, and the LogEntry that holds them.
    struct AllocLogEntry
    {
        eMemType mMemType;
        const char *mCategoryName;
        char mBlockName[32];
        void *mBlockPtr;
        unsigned int mBlockSize;
        unsigned int mRequestedSize;
        unsigned int mRequestedAlign;
        unsigned int mRequestedAlignOffset;
        unsigned int mAllocIndex;
        unsigned int mTotalAllocatedSize;
        unsigned int mAllocFrameNumber;
        void *mStack[20];
        unsigned int mHeaderSize;
    };

    struct FreeLogEntry
    {
        eMemType mMemType;
        void *mBlockPtr;
        unsigned int mBlockSize;
        unsigned int mAllocIndex;
        unsigned int mTotalAllocatedSize;
        unsigned int mAllocFrameNumber;
        void *mStack[20];
    };

    struct LabelLogEntry
    {
        const char *mLabel;
        unsigned int mAllocFrameNumber;
    };

    struct LogEntry
    {
        XMemLog::eLogEntryType mLogEntryType;
        // The three records share offset 4 (PDB layout, size 160): mLogEntryType says which is used.
        union
        {
            XMemLog::AllocLogEntry mAllocData;
            XMemLog::FreeLogEntry mFreeData;
            XMemLog::LabelLogEntry mLabelData;
        };
    };

    typedef eastl::vector<XMemLog::LogEntry,eastl::allocator> LogEntryList;
    /// How SyncSave writes its file: replace it or append to it.
    enum eSaveMode
    {
        kSaveMode_Overwrite = 0,
        kSaveMode_Append = 1,
    };

private:
    FileLoader *mFileLoader;
    char mFilename[256];
    XMemLog::eLogState mLogState;
    EA::Thread::Mutex mMutex;
    EA::Thread::Mutex mFlushMutex;
    unsigned int mCurrentFrame;
    eastl::vector<XMemLog::LogEntry,eastl::allocator> mLogEntryList[2];
    int mCurrentIndex;
    char mLogTextBuffer[1048576];

public:
    XMemLog(const char *filename, FileLoader *fileLoader, unsigned int logBufferSize);

    virtual ~XMemLog();

    virtual void LogAlloc(eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize);

    virtual void LogFree(eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize);

    virtual void LogLabel(const char *label);

    virtual void Flush();

private:
    eastl::vector<XMemLog::LogEntry,eastl::allocator> &CurrentLog()
    {
        return mLogEntryList[mCurrentIndex];
    }

    void AddLogEntry(const XMemLog::LogEntry &entry);

    void BeginLog();

    void FlushLog();

    void EndLog();

    virtual void Tick();

    void SyncSave(const char *filename, void *data, unsigned int data_size, XMemLog::eSaveMode mode);
};

} // namespace xcore

#endif // XCORE_IMPL_MEMLOG_H
