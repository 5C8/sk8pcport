// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The xcore file loader: synchronous load, save and size queries through rw::core::filesys, and
/// asynchronous loads from a pool of 128 load operations, at most kMaxActiveASyncLoads at a time.

#include "rw/core/filesys/directory.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <limits.h>

namespace xcore {

/// Asynchronous loads that may run at once; the others wait in the pending list.
enum { kMaxActiveASyncLoads = 3 };

// The functions sit on the lines they have in the original fileloader.cpp (#line: the opening
// brace on the PDB's line), so that the asserts and prints pass the binary's __LINE__ values.

/**
  \brief Creates the loader: all load operations cleared and in the free list.
*/
#line 9
// 0x8391DF50
FileLoader::FileLoader()
    : mFreeASyncLoadVectorMutex(NULL, true), mPendingASyncLoadListMutex(NULL, true)
{
    mActiveASyncLoads = 0;

    // The vector is resized twice (the second call does nothing).
    mFreeASyncLoadVector.resize(mASyncLoadOpArray.size());
    mFreeASyncLoadVector.resize(mASyncLoadOpArray.size());

    for (int i = 0; i < (int)mASyncLoadOpArray.size(); i++)
    {
        mASyncLoadOpArray[i].Clear();
        mFreeASyncLoadVector.at(i) = &mASyncLoadOpArray[i];
    }
}

/**
  \brief Destroys the loader; no load may be active and every operation must be back in the free list.
*/
#line 25
// 0x8391B990
FileLoader::~FileLoader()
{
    XCORE_ASSERT(mActiveASyncLoads == 0);
    XCORE_ASSERT(mFreeASyncLoadVector.size() == mFreeASyncLoadVector.capacity());
}

/**
  \brief Returns whether a finished file system operation did not complete.
  \param asyncop  The operation.
*/
#line 31
// 0x83912100
bool FileLoader::ASyncOpIsFailure(rw::core::filesys::AsyncOp &asyncop)
{
    bool failure = false;
    if (asyncop.GetStatus(EA::Thread::kTimeoutImmediate) != rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
        failure = true;
    return failure;
}

/**
  \brief Loads a whole file into a new buffer, blocking until it is read.
  \param filename       The file ('/' or '\\' separators).
  \param data_size      Receives the file size (may be NULL).
  \param memflags       Allocation flags of the buffer.
  \param align          Alignment of the buffer.
  \param coreAllocator  The pCoreAllocator of the buffer (NULL: the default pCoreAllocator).
  \return               The buffer (the caller frees it), or NULL if the file could not be read.
*/
#line 42
// 0x83916FE8
void *FileLoader::SyncLoad(const char *filename, unsigned int *data_size, unsigned int memflags, unsigned int align, EA::Allocator::ICoreAllocator *coreAllocator)
{
    XCORE_PRINT("Asset", "SyncLoad: '%s'\n", filename);

    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    rw::core::filesys::AsyncOp asyncop;
    asyncop.Open(realFileName, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);

    rw::core::filesys::Handle *filehandle = asyncop.GetResultHandle();
    if (filehandle == NULL)
        return NULL;

    unsigned __int64 filesize = rw::core::filesys::GetSize(filehandle);
    XCORE_ASSERT(filesize < UINT_MAX);

    EA::Allocator::ICoreAllocator *pCoreAllocator;
    if (coreAllocator != NULL)
    {
        pCoreAllocator = coreAllocator;
    }
    else
    {
        pCoreAllocator = EA::Allocator::ICoreAllocator::GetDefaultAllocator();
    }

    // The file name is the buffer's debug name.
#line 69
    unsigned int size = (unsigned int)filesize;
    void *data = pCoreAllocator->Alloc(size, realFileName, memflags, align, 0);
    XCORE_ASSERT(data);

#line 102
    asyncop.Read(filehandle, data, 0, filesize, NULL, NULL, 0);
    asyncop.Wait();

    if (ASyncOpIsFailure(asyncop))
    {
        pCoreAllocator->Free(data, 0);
        asyncop.Close(filehandle, NULL, NULL, 0);
        asyncop.Wait();
        return NULL;
    }

    // A read can return less than asked for: read the rest until all of the file is in.
#line 115
    while (asyncop.GetResultSize() != filesize)
    {
        filesize -= asyncop.GetResultSize();
        asyncop.Read(filehandle, (char *)data + (size - (unsigned int)filesize), 0, filesize, NULL, NULL, 0);
        asyncop.Wait();

        if (ASyncOpIsFailure(asyncop))
        {
            pCoreAllocator->Free(data, 0);
            asyncop.Close(filehandle, NULL, NULL, 0);
            asyncop.Wait();
            return NULL;
        }
    }

#line 131
    if (data_size != NULL)
        *data_size = size;

    asyncop.Close(filehandle, NULL, NULL, 0);
    asyncop.Wait();

    if (ASyncOpIsFailure(asyncop))
    {
        XCORE_ASSERT_MSG(false, "SyncOp Failed On Close\n");
        pCoreAllocator->Free(data, 0);
        return NULL;
    }

#line 161
    return data;
}

/**
  \brief Writes a buffer to a file, blocking until it is written.
  \param filename   The file ('/' or '\\' separators); created if it does not exist.
  \param data       The data.
  \param data_size  Its size.
  \param mode       kSaveMode_Overwrite: replace the file; kSaveMode_Append: write after its end.
  \return           Whether the data was written.
*/
#line 163
// 0x83912148
bool FileLoader::SyncSave(const char *filename, void *data, unsigned int data_size, FileLoader::eSaveMode mode)
{
    bool result = false;

    rw::core::filesys::AsyncOp asyncop;

    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    unsigned int modeflags = rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE;
    if (mode == kSaveMode_Overwrite)
    {
        modeflags = rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE | rw::core::filesys::AsyncOp::FOPEN_OVERWRITE;
    }

    asyncop.Open(realFileName, modeflags, NULL, NULL, 0);

    rw::core::filesys::Handle *filehandle = asyncop.GetResultHandle();
    if (filehandle != NULL)
    {
        unsigned int offset = 0;
        if (mode == kSaveMode_Append)
        {
            offset = (unsigned int)rw::core::filesys::GetSize(filehandle);
        }

        asyncop.Write(filehandle, data, offset, data_size, NULL, NULL, 0);
        asyncop.Wait();

        if (asyncop.GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
        {
            result = true;
        }

        asyncop.Close(filehandle, NULL, NULL, 0);
        asyncop.Wait();
    }

    return result;
}

/**
  \brief Returns the size of a file.
  \param filename  The file ('/' or '\\' separators).
  \return          Its size, or UINT_MAX if it could not be opened.
*/
#line 205
// 0x83912260
unsigned int FileLoader::SyncSize(const char *filename)
{
    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    rw::core::filesys::AsyncOp asyncop;
    asyncop.Open(realFileName, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);

    rw::core::filesys::Handle *filehandle = asyncop.GetResultHandle();
    if (filehandle == NULL)
        return UINT_MAX;

    unsigned __int64 filesize = rw::core::filesys::GetSize(filehandle);
    XCORE_ASSERT(filesize < UINT_MAX);

    asyncop.Close(filehandle, NULL, NULL, 0);
    asyncop.Wait();

    return (unsigned int)filesize;
}

/**
  \brief Returns whether a file exists.
  \param filename  The file ('/' or '\\' separators).
*/
#line 227
// 0x83912330
bool FileLoader::FileExists(const char *filename)
{
    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    return rw::core::filesys::Exists(realFileName);
}

/**
  \brief Loads a whole file into the caller's buffer, blocking until it is read.
  \param filename   The file ('/' or '\\' separators).
  \param user_data  The buffer (large enough for the file).
  \param user_size  Receives the file size (0 if the file could not be opened).
  \return           user_data, or NULL if the file could not be read.
*/
#line 236
// 0x83912360
void *FileLoader::SyncLoadAt(const char *filename, void *user_data, unsigned int *user_size)
{
    XCORE_ASSERT(user_data != NULL);
    XCORE_ASSERT(user_size != NULL);

    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    XCORE_PRINT("Asset", "SyncLoadAt: '%s'\n", realFileName);

    rw::core::filesys::AsyncOp asyncop;
    asyncop.Open(realFileName, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);

    rw::core::filesys::Handle *filehandle = asyncop.GetResultHandle();
    if (filehandle == NULL)
    {
        *user_size = 0;
        return NULL;
    }

    unsigned __int64 filesize = rw::core::filesys::GetSize(filehandle);
    XCORE_ASSERT(filesize < UINT_MAX);

    asyncop.Read(filehandle, user_data, 0, filesize, NULL, NULL, 0);
    asyncop.Wait();

    if (ASyncOpIsFailure(asyncop))
    {
        asyncop.Close(filehandle, NULL, NULL, 0);
        asyncop.Wait();
        return NULL;
    }

    // A read can return less than asked for: read the rest until all of the file is in.
#line 272
    unsigned __int64 remainingSize = filesize;
    while (asyncop.GetResultSize() != remainingSize)
    {
        remainingSize -= asyncop.GetResultSize();
        asyncop.Read(filehandle, (char *)user_data + (unsigned int)(filesize - remainingSize), 0, remainingSize, NULL, NULL, 0);
        asyncop.Wait();

        if (ASyncOpIsFailure(asyncop))
        {
            asyncop.Close(filehandle, NULL, NULL, 0);
            asyncop.Wait();
            return NULL;
        }
    }

#line 286
    asyncop.Close(filehandle, NULL, NULL, 0);
    asyncop.Wait();

    if (ASyncOpIsFailure(asyncop))
    {
        XCORE_ASSERT_MSG(false, "SyncOp Failed On Close\n");
        return NULL;
    }

#line 297
    *user_size = (unsigned int)filesize;
    return user_data;
}

/**
  \brief Starts an asynchronous load of a whole file into a new buffer.
  \param filename       The file ('/' or '\\' separators).
  \param memflags       Allocation flags of the buffer.
  \param align          Alignment of the buffer.
  \param callback       Told when the load completes, fails or is cancelled (may be NULL).
  \param coreAllocator  The allocator of the buffer (NULL: the default allocator).
  \param priority       File system priority of the operations.
  \return               The load operation (the caller releases it with ASyncLoadOp::Release).
*/
#line 299
// 0x8391C738
ASyncLoadOp *FileLoader::ASyncLoad(const char *filename, unsigned int memflags, unsigned int align, ASyncLoadCallback *callback, EA::Allocator::ICoreAllocator *coreAllocator, int priority)
{
    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    ASyncLoadOp *loadOp = AllocAsyncLoadOp();

    loadOp->Clear();
    loadOp->SetManager(this);
    loadOp->SetFilename(realFileName);
    loadOp->SetCallback(callback);
    loadOp->SetMemFlags(memflags);
    loadOp->SetAlign(align);
    loadOp->SetPriority(priority);

    if (coreAllocator != NULL)
        loadOp->SetCoreAllocator(coreAllocator);
    else
        loadOp->SetCoreAllocator(EA::Allocator::ICoreAllocator::GetDefaultAllocator());

#line 323
    mPendingASyncLoadListMutex.Lock();

    loadOp->SetState(ASyncLoadOp::kASyncLoadState_Pending);
    mPendingASyncLoadList.push_back(*loadOp);
    StartNextLoad();

    mPendingASyncLoadListMutex.Unlock();
    return loadOp;
}

/**
  \brief Starts an asynchronous load of a whole file into the caller's buffer.
  \param filename   The file ('/' or '\\' separators).
  \param user_data  The buffer.
  \param user_size  Its size (a longer file is cut to it).
  \param callback   Told when the load completes, fails or is cancelled (may be NULL).
  \param priority   File system priority of the operations.
  \return           The load operation (the caller releases it with ASyncLoadOp::Release).
*/
#line 332
// 0x8391C848
ASyncLoadOp *FileLoader::ASyncLoadAt(const char *filename, void *user_data, unsigned int user_size, ASyncLoadCallback *callback, int priority)
{
    char realFileName[kMaxFilenameSize];
    ConvertSlashes(filename, realFileName);

    XCORE_ASSERT(user_data != NULL);
    XCORE_ASSERT(user_size != 0);

    ASyncLoadOp *loadOp = AllocAsyncLoadOp();

    loadOp->Clear();
    loadOp->SetManager(this);
    loadOp->SetFilename(realFileName);
    loadOp->SetUserData(user_data);
    loadOp->SetUserSize(user_size);
    loadOp->SetCallback(callback);
    loadOp->SetPriority(priority);

    mPendingASyncLoadListMutex.Lock();

    loadOp->SetState(ASyncLoadOp::kASyncLoadState_Pending);
    mPendingASyncLoadList.push_back(*loadOp);
    StartNextLoad();

    mPendingASyncLoadListMutex.Unlock();
    return loadOp;
}

/**
  \brief Starts pending loads while fewer than kMaxActiveASyncLoads are active (the caller holds
         the pending list's mutex).
*/
#line 360
// 0x8391BA88
void FileLoader::StartNextLoad()
{
#line 364
    XCORE_ASSERT(mPendingASyncLoadListMutex.GetLockCount() > 0);

    // The iterator steps past the operation erase returns, so every other pending load is
    // skipped (and an erase at the end steps back to the start); kept as the binary has it.
    for (ASyncLoadList::iterator it = mPendingASyncLoadList.begin(); it != mPendingASyncLoadList.end(); ++it)
    {
        if (mActiveASyncLoads >= kMaxActiveASyncLoads)
            break;

        ASyncLoadOp *op = &*it;
        it = mPendingASyncLoadList.erase(it);
        op->mpNext = NULL;
        op->mpPrev = NULL;
        op->SetState(ASyncLoadOp::kASyncLoadState_Busy);
        ++mActiveASyncLoads;

        op->Load();
#line 379
        XCORE_PRINT("Asset", "StartNextLoad\n");
    }
}

/**
  \brief Allocates a buffer from an allocator.
*/
#line 384
// 0x83912638
void *FileLoader::AllocBuffer(unsigned int size, const char *debug_name, unsigned int memflags, unsigned int align, EA::Allocator::ICoreAllocator *coreAllocator)
{
    return coreAllocator->Alloc(size, debug_name, memflags, align, 0);
}

/**
  \brief Frees a buffer to an allocator.
*/
#line 389
// 0x83912668
void FileLoader::FreeBuffer(void *data, EA::Allocator::ICoreAllocator *coreAllocator)
{
    coreAllocator->Free(data, 0);
}

/**
  \brief Frees a buffer to the default allocator.
*/
#line 394
// 0x83912688
void FileLoader::FreeBuffer(void *data)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(data, 0);
}

/**
  \brief Ends a load operation the caller released: closes its file (the operation returns to the
         free list when closed) and starts the next pending load.
  \param op  The operation.
*/
#line 400
// 0x8391E480
void FileLoader::ReleaseASyncLoadOp(ASyncLoadOp *op)
{
    --mActiveASyncLoads;

    if (op->mOpen)
        op->Close();
    else
        FreeASyncLoadOp(op);

    mPendingASyncLoadListMutex.Lock();
    StartNextLoad();
    mPendingASyncLoadListMutex.Unlock();
}

/**
  \brief Takes a load operation from the free list.
*/
#line 414
// 0x83917310
ASyncLoadOp *FileLoader::AllocAsyncLoadOp()
{
    XCORE_ASSERT(mFreeASyncLoadVector.size() > 0);

    mFreeASyncLoadVectorMutex.Lock();
    ASyncLoadOp *op = mFreeASyncLoadVector.back();
    mFreeASyncLoadVector.pop_back();
    mFreeASyncLoadVectorMutex.Unlock();

    return op;
}

/**
  \brief Clears a load operation and returns it to the free list.
  \param op  The operation.
*/
#line 428
// 0x8391D968
void FileLoader::FreeASyncLoadOp(ASyncLoadOp *op)
{
    op->Clear();

    mFreeASyncLoadVectorMutex.Lock();
    mFreeASyncLoadVector.push_back(op);
    mFreeASyncLoadVectorMutex.Unlock();
}

/**
  \brief Marks a load operation cancelled; one still pending is finished at once (its callback is told).
  \param op  The operation.
  \return    true if the operation is past pending: its file system operation must be cancelled.
*/
#line 437
// 0x839126D0
bool FileLoader::CancelASyncLoadOp(ASyncLoadOp *op)
{
    op->SetCancel();

    if (op->GetState() == ASyncLoadOp::kASyncLoadState_Pending)
    {
        op->SetState(ASyncLoadOp::kASyncLoadState_Cancelled);
        if (op->mCallback != NULL)
            op->mCallback->OnComplete(op);

        return false;
    }

    return true;
}

/**
  \brief Returns the status of the load: busy, failed, complete, or cancelled (a cancelled load
         reports cancelled however it ended).
*/
#line 454
// 0x83912740
eASyncLoadStatus ASyncLoadOp::GetStatus() const
{
    XCORE_ASSERT(mState != kASyncLoadState_Idle);

    if (mState == kASyncLoadState_Complete)
        return mCancel ? kASyncLoadStatus_Cancelled : kASyncLoadStatus_Complete;

    if (mState == kASyncLoadState_Error)
        return mCancel ? kASyncLoadStatus_Cancelled : kASyncLoadStatus_Failed;

    if (mState == kASyncLoadState_Cancelled)
        return kASyncLoadStatus_Cancelled;

    return kASyncLoadStatus_Busy;
}

/**
  \brief Cancels the load (once, before it is released).
*/
#line 480
// 0x83912800
void ASyncLoadOp::Cancel()
{
    XCORE_ASSERT(mState != kASyncLoadState_Idle);
    XCORE_ASSERT(mCancel == false);
    XCORE_ASSERT(mClose == false);

    if (mManager->CancelASyncLoadOp(this))
        mASyncOp.Cancel();
}

/**
  \brief Hands the loaded data to the caller and returns the operation to the loader.
  \param data       Receives the data (NULL if the load failed or was cancelled); if NULL, a buffer
                    the loader allocated is freed.
  \param data_size  Receives the size of the data (may be NULL).
*/
#line 490
// 0x8391E520
void ASyncLoadOp::Release(void **data, unsigned int *data_size)
{
    XCORE_ASSERT(mRelease == false);
    mRelease = true;

    XCORE_ASSERT(mState != kASyncLoadState_Idle);
    XCORE_ASSERT(mState != kASyncLoadState_Busy);
    XCORE_ASSERT(mClose == false);

    // The loader's buffers go back to the default allocator (FreeBuffer), whichever allocator the
    // load used.
    if (mCancel || mState == kASyncLoadState_Error)
    {
        if (data != NULL)
            *data = NULL;

        if (mLoadData != NULL && mLoadData != mUserData)
            FileLoader::FreeBuffer(mLoadData);

        if (data_size != NULL)
            *data_size = 0;
    }
    else if (mState == kASyncLoadState_Complete)
    {
        if (data != NULL)
            *data = mLoadData;
        else if (mLoadData != NULL && mLoadData != mUserData)
            FileLoader::FreeBuffer(mLoadData);

        if (data_size != NULL)
            *data_size = (unsigned int)mLoadSize;
    }

    mManager->ReleaseASyncLoadOp(this);
}

/**
  \brief Opens the file; OpenedCallback continues the load.
*/
#line 527
// 0x8391A0E8
void ASyncLoadOp::Load()
{
    XCORE_PRINT("Asset", "ASyncLoad: '%s'\n", mFilename);
    mASyncOp.Open(mFilename, rw::core::filesys::AsyncOp::FOPEN_READONLY, ASyncLoadOp::OpenedCallback, this, mPriority);
}

/**
  \brief Closes the file; ClosedCallback returns the operation to the loader.
*/
#line 534
// 0x8391E0C0
void ASyncLoadOp::Close()
{
    XCORE_ASSERT(mState != kASyncLoadState_Idle);
    XCORE_ASSERT(mClose == false);

    mClose = true;
    mASyncOp.Close(mASyncOp.GetResultHandle(), ASyncLoadOp::ClosedCallback, this, mPriority);
}

/**
  \brief File system callback of the open: reads the file into the user's buffer (cut to its size)
         or a new buffer; a cancelled or failed open finishes the load.
  \param asyncOp  The operation (its context is the load operation).
*/
#line 543
// 0x839173D0
void ASyncLoadOp::OpenedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    XCORE_PRINT("Asset", "OpenedCallback\n");

    ASyncLoadOp *op = (ASyncLoadOp *)asyncOp->GetContext();
    XCORE_ASSERT(&op->mASyncOp == asyncOp);

    if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        op->mOpen = true;

        unsigned __int64 filesize = rw::core::filesys::GetSize(asyncOp->GetResultHandle());
        if (op->mUserData != NULL)
        {
            XCORE_ASSERT(filesize <= op->mUserSize);
            if (filesize > op->mUserSize)
                filesize = op->mUserSize;

            op->mLoadSize = filesize;
            op->mLoadData = op->mUserData;
        }
        else
        {
            // The file name is the buffer's debug name.
            op->mLoadSize = filesize;
            op->mLoadData = FileLoader::AllocBuffer((unsigned int)filesize, op->mFilename, op->mMemFlags, op->mAlign, op->mCoreAllocator);
        }

        asyncOp->Read(asyncOp->GetResultHandle(), op->mLoadData, 0, op->mLoadSize, ASyncLoadOp::LoadedCallback, op, asyncOp->GetPriority());
    }
    else if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_CANCELLED)
    {
        op->mState = kASyncLoadState_Cancelled;
        if (op->mCallback != NULL)
            op->mCallback->OnComplete(op);
    }
    else if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_FAILED)
    {
        op->mState = kASyncLoadState_Error;
        if (op->mCallback != NULL)
            op->mCallback->OnComplete(op);
    }
    else
    {
#line 594
        XCORE_ASSERT(false);
    }
}

/**
  \brief File system callback of the read: completes the load, or finishes it cancelled.
  \param asyncOp  The operation (its context is the load operation).
*/
#line 596
// 0x839128F0
void ASyncLoadOp::LoadedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    XCORE_PRINT("Asset", "LoadedCallback\n");

    ASyncLoadOp *op = (ASyncLoadOp *)asyncOp->GetContext();
    XCORE_ASSERT(&op->mASyncOp == asyncOp);

    if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        XCORE_ASSERT(op->mLoadSize == asyncOp->GetResultSize());
        op->mState = kASyncLoadState_Complete;
        op->mBytesRead = op->mLoadSize;
        if (op->mCallback != NULL)
            op->mCallback->OnComplete(op);
    }
    else if (asyncOp->GetStatus(EA::Thread::kTimeoutImmediate) == rw::core::filesys::AsyncOp::OPSTATUS_CANCELLED)
    {
        op->mState = kASyncLoadState_Cancelled;
        if (op->mCallback != NULL)
            op->mCallback->OnComplete(op);
    }
    else
    {
#line 625
        XCORE_ASSERT(false);
    }
}

/**
  \brief File system callback of the close: returns the operation to the loader's free list.
  \param asyncOp  The operation (its context is the load operation).
*/
#line 627
// 0x8391DA38
void ASyncLoadOp::ClosedCallback(rw::core::filesys::AsyncOp *asyncOp)
{
    XCORE_PRINT("Asset", "ClosedCallback\n");

    ASyncLoadOp *op = (ASyncLoadOp *)asyncOp->GetContext();
    XCORE_ASSERT(&op->mASyncOp == asyncOp);

    XCORE_ASSERT(asyncOp->GetStatus() != rw::core::filesys::AsyncOp::OPSTATUS_FAILED);
    op->mManager->FreeASyncLoadOp(op);
}

} // namespace xcore
