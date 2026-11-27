// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::FileLoader: synchronous loads and saves, and asynchronous loads (ASyncLoadOp) through rw::core::filesys.

#ifndef XCORE_IMPL_FILELOADER_H
#define XCORE_IMPL_FILELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/array.h"
#include "EASTL/intrusive_list.h"
#include "EASTL/vector.h"
#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "rw/core/filesys/async.h"
#include "xcore/impl/assert.h"
#include <string.h>

namespace EA { namespace Allocator { class ICoreAllocator; } }

namespace xcore {

class ASyncLoadOp;
class FileLoader;

/// Told when an asynchronous load has finished (completed, failed or been cancelled).
class ASyncLoadCallback
{
public:
    virtual ~ASyncLoadCallback() {}

    virtual void OnComplete(ASyncLoadOp *) = 0;
};

/// Size of a file name buffer (terminator included), e.g. ASyncLoadOp's.
enum { kMaxFilenameSize = 256 };
enum eASyncLoadStatus
{
    kASyncLoadStatus_Busy = 0,
    kASyncLoadStatus_Failed = 1,
    kASyncLoadStatus_Complete = 2,
    kASyncLoadStatus_Cancelled = 3,
};

/// One asynchronous load, from a FileLoader's pool: open, read and close through rw AsyncOp callbacks.
class ASyncLoadOp : public eastl::intrusive_list_node
{
public:
    ASyncLoadOp() {}                                                        // 0x8390FCB8
    ~ASyncLoadOp() {}                                                       // 0x8390FCF0

    eASyncLoadStatus GetStatus() const;

    void Release(void **data, unsigned int *data_size);

    void Cancel();

    enum eASyncLoadState
    {
        kASyncLoadState_Idle = 0,
        kASyncLoadState_Pending = 1,
        kASyncLoadState_Busy = 2,
        kASyncLoadState_Error = 3,
        kASyncLoadState_Complete = 4,
        kASyncLoadState_Cancelled = 5,
    };

private:
    friend class FileLoader;    // sets its ops up and recycles them through the members below

    ASyncLoadOp::eASyncLoadState GetState() const { return mState; }       // 0x8390FCF8
    void SetState(ASyncLoadOp::eASyncLoadState state) { mState = state; }  // 0x8390FD00

    void SetManager(FileLoader *manager) { mManager = manager; }           // 0x8390FD08
    void SetFilename(const char *filename) { XCORE_ASSERT(int32_t(strlen(filename)) < xcore::kMaxFilenameSize); strcpy(mFilename, filename); }   // 0x83914568
    void SetUserData(void *userdata) { mUserData = userdata; }             // 0x8390FD10
    void SetUserSize(unsigned int usersize) { mUserSize = usersize; }      // 0x8390FD18
    void SetCancel() { mCancel = true; }                                   // 0x8390FD28
    void SetCallback(ASyncLoadCallback *callback) { mCallback = callback; }    // 0x8390FD38
    void SetCoreAllocator(EA::Allocator::ICoreAllocator *coreAllocator) { mCoreAllocator = coreAllocator; }   // 0x8390FD40
    void SetMemFlags(unsigned int memflags) { mMemFlags = memflags; }      // 0x8390FD48
    void SetAlign(unsigned int align) { mAlign = align; }                  // 0x8390FD50
    void SetPriority(int priority) { mPriority = priority; }               // 0x8390FD58
    int GetPriority();
    void Load();
    void Close();
    // 0x8390FD60
    void Clear()
    {
        mManager = NULL;
        mFilename[0] = 0;
        mState = kASyncLoadState_Idle;
        mMemFlags = 1;      // EA::Allocator::MEM_PERM
        mAlign = 16;
        mLoadSize = 0;
        mUserSize = 0;
        mBytesRead = 0;
        mLoadData = NULL;
        mUserData = NULL;
        mOpen = false;
        mCancel = false;
        mClose = false;
        mRelease = false;
        mCallback = NULL;
        mPriority = 0;
    }

    static void OpenedCallback(rw::core::filesys::AsyncOp *asyncOp);

    static void LoadedCallback(rw::core::filesys::AsyncOp *asyncOp);

    static void ClosedCallback(rw::core::filesys::AsyncOp *asyncOp);

    FileLoader *mManager;
    char mFilename[256];
    ASyncLoadOp::eASyncLoadState mState;
    EA::Allocator::ICoreAllocator *mCoreAllocator;
    unsigned int mMemFlags;
    unsigned int mAlign;
    unsigned __int64 mLoadSize;
    unsigned __int64 mUserSize;
    unsigned __int64 mBytesRead;
    void *mLoadData;
    void *mUserData;
    bool mOpen;
    bool mCancel;
    bool mClose;
    bool mRelease;
    int mPriority;
    ASyncLoadCallback *mCallback;
    rw::core::filesys::AsyncOp mASyncOp;
};

/// Loads files whole, synchronously or through a pool of 128 ASyncLoadOps (one load in flight at a time).
class FileLoader
{
public:
    enum eSaveMode
    {
        kSaveMode_Overwrite = 0,
        kSaveMode_Append = 1,
    };

    typedef eastl::array<ASyncLoadOp,128> ASyncLoadOpArray;
    typedef eastl::vector<ASyncLoadOp *,eastl::allocator> FreeASyncLoadVector;
    typedef eastl::intrusive_list<ASyncLoadOp> ASyncLoadList;
private:
    eastl::array<ASyncLoadOp,128> mASyncLoadOpArray;
    eastl::vector<ASyncLoadOp *,eastl::allocator> mFreeASyncLoadVector;
    eastl::intrusive_list<ASyncLoadOp> mPendingASyncLoadList;
    EA::Thread::Mutex mFreeASyncLoadVectorMutex;
    EA::Thread::Mutex mPendingASyncLoadListMutex;
    EA::Thread::AtomicInt<int> mActiveASyncLoads;

public:
    FileLoader();

    ~FileLoader();

    ASyncLoadOp *ASyncLoad(const char *filename, unsigned int memflags, unsigned int align, ASyncLoadCallback *callback, EA::Allocator::ICoreAllocator *coreAllocator, int priority);

    ASyncLoadOp *ASyncLoadAt(const char *filename, void *user_data, unsigned int user_size, ASyncLoadCallback *callback, int priority);

    void *SyncLoad(const char *filename, unsigned int *data_size, unsigned int memflags, unsigned int align, EA::Allocator::ICoreAllocator *coreAllocator);

    void *SyncLoadAt(const char *filename, void *user_data, unsigned int *user_size);

    bool SyncSave(const char *filename, void *data, unsigned int data_size, FileLoader::eSaveMode mode);

    unsigned int SyncSize(const char *filename);

    bool FileExists(const char *filename);

private:
    friend class ASyncLoadOp;   // cancels, releases and frees itself through the members below

    bool ASyncOpIsFailure(rw::core::filesys::AsyncOp &asyncop);

    void ReleaseASyncLoadOp(ASyncLoadOp *op);

    ASyncLoadOp *AllocAsyncLoadOp();

    void FreeASyncLoadOp(ASyncLoadOp *op);

    bool CancelASyncLoadOp(ASyncLoadOp *op);

    void StartNextLoad();

    static void *AllocBuffer(unsigned int size, const char *debug_name, unsigned int memflags, unsigned int align, EA::Allocator::ICoreAllocator *coreAllocator);

    static void FreeBuffer(void *data);

    static void FreeBuffer(void *data, EA::Allocator::ICoreAllocator *coreAllocator);
};

/// Copies a path, turning every '/' into '\\' (FileLoader::ASyncLoad and ASyncLoadAt pass the
/// names they are given through it).
///
// 0x827F1028
inline void ConvertSlashes(const char *pathIn, char *pathOut)
{
    for (; *pathIn != 0; ++pathIn, ++pathOut)
    {
        if (*pathIn == '/')
            *pathOut = '\\';
        else
            *pathOut = *pathIn;
    }
    *pathOut = 0;
}

} // namespace xcore

#endif // XCORE_IMPL_FILELOADER_H
