// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::filesys::ScatterLoad and ScatterLoadFile, loading a list of files in the background.

#ifndef RW_CORE_FILESYS_SCATTERLOAD_H
#define RW_CORE_FILESYS_SCATTERLOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "async.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_semaphore.h"

namespace EA {
namespace Allocator {
class ICoreAllocator;
}
}

namespace rw {
namespace core {
namespace filesys {

class Handle;
class ScatterLoadFile;
struct ScatterLoadFilePrivate;

/// ScatterLoad: loads a list of ScatterLoadFiles with up to maxOps AsyncOps in flight (each OpInfo
/// walks one file through open, read and close), allocating the buffers it is not given from
/// mAllocator; GetStatus waits on mComplete for all loads to finish.
class ScatterLoad
{
public:
    /// Constructor flags, the status GetStatus returns and the state of one file operation.
    enum ScatterLoadFlags
    {
        FLAG_USE_OVERALLOCATION_SIZE = 1,
        FLAG_SORT_FILES_BY_LOCATION = 2,
    };

    enum OpStatus
    {
        OPSTATUS_PENDING = 0,
        OPSTATUS_COMPLETE = 1,
    };

    enum ScatterLoaderState
    {
        ALS_OPEN = 0,
        ALS_READ = 1,
        ALS_CLOSE = 2,
    };

    /// OpInfo: one load operation (the AsyncOp, the open file and the file it is loading); the
    /// operations live in mOpArray and are constructed there with placement new.
    struct OpInfo
    {
        AsyncOp mOp;
        Handle *mFileHandle;
        ScatterLoadFilePrivate *mFile;
        ScatterLoad *mLoader;
        ScatterLoad::ScatterLoaderState mState;

        // 0x833D6B50 (AsyncOp::AsyncOp inlined)
        OpInfo(ScatterLoadFilePrivate *file, ScatterLoad *loader)
            : mOp(), mFileHandle(NULL), mFile(file), mLoader(loader), mState(ALS_OPEN)
        {
        }

        // 0x833D6BB0
        ~OpInfo()
        {
        }

        // 0x833D6BB8
        static void *operator new(unsigned int, void *ptr)
        {
            return ptr;
        }

        // 0x833D6BC0
        static void operator delete(void *)
        {
        }

        static void operator delete(void *, void *)
        {
        }
    };

    /// Extra bytes allocated per file buffer with FLAG_USE_OVERALLOCATION_SIZE (in-place
    /// decompression).
    static const int OVERALLOCATION_SIZE = 16;
private:
    bool mCompleteFlag;
    unsigned int mNumFiles;
    unsigned int mFlags;
    ScatterLoad::OpInfo *mOpArray;
    unsigned int mNumOpsUsed;
    EA::Thread::AtomicInt<unsigned int> mCurr;
    ScatterLoadFilePrivate *mAipList;
    EA::Thread::Semaphore mComplete;
    EA::Allocator::ICoreAllocator *mAllocator;

public:
    ScatterLoad(ScatterLoadFile *pAssetInfo, unsigned int listsize, unsigned int flags, EA::Allocator::ICoreAllocator *pAllocator, unsigned int maxOps);

    ~ScatterLoad();

    static void *operator new(unsigned int);

    static void operator delete(void *);

    ScatterLoad::OpStatus GetStatus(const unsigned int &timeoutAbsolute);

private:
    static void OpDoneCallback(AsyncOp *op);

    void StartNextFile(ScatterLoad::OpInfo *op);

    // Not copyable (declared only).
    ScatterLoad(const ScatterLoad &);

    ScatterLoad &operator=(const ScatterLoad &);
};

/// ScatterLoadFile: one file of a ScatterLoad: path, open flags, the buffer to load into (or NULL
/// to have the loader allocate one with mAlign alignment), its size (the bytes read once loaded)
/// and the callback run when the file has finished loading.
class ScatterLoadFile
{
    const char *mFilePath;
    void (*mCallback)(ScatterLoadFile *, void *);
    void *mContext;
    void *mAddr;
    unsigned __int64 mFileSize;
    bool mDoneState;
    unsigned int mModeFlags;
    unsigned int mAlign;

public:
    ScatterLoadFile(const char *, void *, unsigned __int64, unsigned int);

    ScatterLoadFile(const char *, unsigned int, unsigned int);

    ScatterLoadFile(const char *, unsigned int);

    ScatterLoadFile(const char *);

    ScatterLoadFile();

    // 0x833D6AF8
    const char *GetFilePath() const
    {
        return mFilePath;
    }

    // 0x833D6B00
    unsigned int GetFlags() const
    {
        return mModeFlags;
    }

    // 0x833D6B08
    unsigned int GetAlignment() const
    {
        return mAlign;
    }

    // 0x833D6B10
    void (*GetCallback() const)(ScatterLoadFile *, void *)
    {
        return mCallback;
    }

    // 0x833D6B18
    void *GetContext() const
    {
        return mContext;
    }

    // 0x833D6B20
    void *GetAddress() const
    {
        return mAddr;
    }

    // 0x833D6B28
    unsigned __int64 GetFileSize() const
    {
        return mFileSize;
    }

    bool AreAllLoadsComplete() const;

    void SetFilePath(const char *);

    void SetFlags(unsigned int);

    void SetAlignment(unsigned int);

    void SetCallback(void (*)(ScatterLoadFile *, void *));

    void SetContext(void *);

    // 0x833D6B30
    void SetAddress(void *address)
    {
        mAddr = address;
    }

    // 0x833D6B38
    void SetFileSize(unsigned __int64 fileSize)
    {
        mFileSize = fileSize;
    }

    // 0x833D6B40
    void SetDone()
    {
        mDoneState = true;
    }
};

unsigned __int64 GetLocation(const Handle *FileHandle);

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_SCATTERLOAD_H
