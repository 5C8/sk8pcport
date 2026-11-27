// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implementation of the ScatterLoad class. The functions sit on the lines the binary passes as
/// __LINE__ (#line).

#include "private_rwhandle.h"
#include "rw/core/filesys/async.h"       // GetLocationAndSize
#include "rw/core/filesys/directory.h"   // GetSize
#include "rw/core/filesys/scatterload.h"
#include "eaassert/eaassert.h"
#include "coreallocator/icoreallocator_interface.h"

#include <stdlib.h>
#include <string.h>

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

/// Default alignment of a file buffer when a ScatterLoadFile asks for none (or for one that is not
/// a power of 2).
#ifndef RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT
#define RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT 4
#endif

namespace rw {
namespace core {
namespace filesys {

/*!
Timeout for Scatterload memory allocation. If the initial allocation fails, the thread keeps
trying to allocate the block for up to this many milliseconds. If the allocation still fails, it
asserts, or leads to a write to NULL in a release build.
*/
const EA::Thread::ThreadTime SCATTERLOAD_MEMALLOC_TIMEOUT = 1000;

/// ScatterLoadFilePrivate: ScatterLoad's working copy of one ScatterLoadFile (name, buffer, location
/// in the file system, size, block size and alignment).
struct ScatterLoadFilePrivate
{
    ScatterLoadFile *pAssetInfo;        ///< The caller's entry (receives the results).
    char *name;                         ///< Copy of the file path (the caller need not keep it).
    void *mpAddr;                       ///< Where the file is loaded.
    unsigned __int64 offset;            ///< Location of the file (for sorting by location).
    unsigned __int64 filesize;          ///< Size of the file, passed back to the caller.
    unsigned int blocksize;             ///< Size of the buffer (may be larger than the file).
    unsigned int bufalign;              ///< Alignment of the buffer.
};

// 0x833D6BC8
/**
  \brief qsort comparison: orders ScatterLoadFilePrivate entries by increasing location.
  \param lhs  First entry.
  \param rhs  Second entry.
  \return     1, -1 or 0 as the first entry lies after, before or at the second.
*/
#line 65
static int Compare(const void *lhs, const void *rhs)
{
    const ScatterLoadFilePrivate *pa = static_cast<const ScatterLoadFilePrivate *>(lhs);
    const ScatterLoadFilePrivate *pb = static_cast<const ScatterLoadFilePrivate *>(rhs);

    if (pa->offset > pb->offset)
        return 1;
    else if (pa->offset < pb->offset)
        return -1;
    else
        return 0;
}

// 0x833DEBE0
/**
  \brief Starts an asynchronous load of a list of files, in an order that minimizes seeking.

  The allocator allocates the memory for each file that is found and has no buffer of its own;
  the ScatterLoad object itself and its bookkeeping use the file system Manager's allocator. File
  buffers allocated by the ScatterLoad must be released by the caller: they are not freed when the
  ScatterLoad is destroyed. The object must stay valid until all files are loaded. The paths are
  copied, so mFilePath need not stay valid unless the callback refers to it.

  \param pAssetInfo  Array of files to load.
  \param listsize    Number of entries in the array.
  \param flags       0 or any combination of the ScatterLoadFlags.
  \param pAllocator  Thread-safe allocator for the file buffers.
  \param maxOps      Maximum number of concurrent operations to use.
*/
#line 112
ScatterLoad::ScatterLoad(ScatterLoadFile *pAssetInfo, unsigned int listsize, unsigned int flags,
                         EA::Allocator::ICoreAllocator *pAllocator, unsigned int maxOps) :
    mCompleteFlag(false),
    mNumFiles(0),
    mFlags(flags),
    mOpArray(NULL),
    mNumOpsUsed(0),
    mCurr(0),
    mAipList(NULL),
    mComplete(),
    mAllocator(pAllocator)
{
    // Open all the files and sort all the files which were successfully opened by increasing
    // value of their location.

    // Allocate the AssetList object which contains the state of the asset loads. This object
    // contains enough entries for each asset the user wants to load.


    mAipList = static_cast<ScatterLoadFilePrivate *>(Manager::Allocate(listsize * sizeof(ScatterLoadFilePrivate)));

    memset(mAipList, 0, listsize * sizeof(ScatterLoadFilePrivate));

    ScatterLoadFilePrivate *aip = mAipList;

    for (unsigned int i = 0; i < listsize; ++i, ++pAssetInfo)
    {

        EA_ASSERT_MSG(pAssetInfo->GetFilePath()!=NULL, "ScatterLoadFile: File Path is NULL.");

        if ((flags & FLAG_SORT_FILES_BY_LOCATION) == FLAG_SORT_FILES_BY_LOCATION)
        {
            if (!GetLocationAndSize(pAssetInfo->GetFilePath(), &aip->offset, &aip->filesize))
            {
                // The file was not found: skip it.
                continue;
            }
        }
        // keep a pointer to the output buffer
        aip->pAssetInfo = pAssetInfo;

        // keep a copy of the asset name so the user doesn't have to do that.
        // Note that this memory comes out of the file system Manager's allocator.

        aip->name = static_cast<char *>(Manager::Allocate(static_cast<unsigned int>(strlen(aip->pAssetInfo->GetFilePath()) + 1)));

        strcpy(aip->name, aip->pAssetInfo->GetFilePath());

        if (pAssetInfo->GetAddress() != NULL)
        {
            // user defined an address

            EA_ASSERT_MSG(pAssetInfo->GetFileSize() != 0, "ScatterLoadFile: Buffer size cannot be zero");

            aip->mpAddr = pAssetInfo->GetAddress();
            aip->blocksize = static_cast<unsigned int>(pAssetInfo->GetFileSize());
        }
        else
        {

            EA_ASSERT_MSG(pAllocator!=NULL, "ScatterLoadFile: Allocator pointer passed to ScatterLoad is NULL.");

            EA_ASSERT_MSG(pAssetInfo->GetFileSize()==0, "ScatterLoadFile: File size must be zero when the buffer is not pre-allocated.");

            aip->bufalign = pAssetInfo->GetAlignment();

            // sanity check fileAlignment is a power of 2
            if (!(((aip->bufalign & (aip->bufalign - 1)) == 0) && aip->bufalign))
            {
                aip->bufalign = RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT;
            }

            // buffer is allocated in callback.
        }

        ++mNumFiles;    // increment the number of assets to load
        ++aip;          // increment the assetinfo pointer.
    }

    // Don't use more operations than there are files to be loaded
    unsigned int numOps = MIN(maxOps, mNumFiles);

    if (mNumFiles > 0)
    {
        if ((flags & FLAG_SORT_FILES_BY_LOCATION) == FLAG_SORT_FILES_BY_LOCATION)
        {
            // Sort the remaining files by offset
            qsort(mAipList, mNumFiles, sizeof(ScatterLoadFilePrivate), Compare);
        }

        mOpArray = static_cast<OpInfo *>(Manager::Allocate(numOps * sizeof(OpInfo)));

        // Set the current asset to the start of the list
        mCurr = 0;
        unsigned int opIndex = 0;

        // Start a load for each available operation
        while (opIndex != numOps)
        {
            // Must respect the fact that while the operations are being started here, files
            // could finish loading and move on to the next one before the second and
            // subsequent operations get started: the device thread schedules more file loads
            // (StartNextFile) as long as there are still unstarted loads.


            unsigned int currFile = mCurr++;
            if (currFile < mNumFiles)
            {
                // start an operation
                OpInfo *op = &mOpArray[opIndex++];

                // construct the operation in-place
                new (op) OpInfo(mAipList + currFile, this);

                op->mOp.Open(op->mFile->pAssetInfo->GetFilePath(), op->mFile->pAssetInfo->GetFlags(), OpDoneCallback, op, 0);
            }
            else
            {
                // no more operations to start (because some were started by the file system
                // device thread(s) while this loop was still priming the first operation for
                // each OpInfo structure).

                break;
            }
        }



        mNumOpsUsed = opIndex;
    }
}

// 0x833D9540
/**
  \brief Frees the resources allocated by the constructor. Must not be called while loads are
         still pending: wait for all the loads to complete with GetStatus first.
*/
#line 251
ScatterLoad::~ScatterLoad()
{

    EA_ASSERT_MSG(mCompleteFlag, "Even if all the files have finished loading. call GetStatus() without blocking one time before destroying the ScatterLoad object");
    Manager::Free(mAipList); mAipList = NULL;

    // must call destructor for each operation to free its resources
    for (unsigned int i = 0; i < mNumOpsUsed; ++i)
    {
        (mOpArray + i)->~OpInfo();
    }
    Manager::Free(mOpArray); mOpArray = NULL;
}

// 0x833DE1D8
/**
  \brief Called by AsyncOp each time an operation of a ScatterLoad completes: walks the file
         through open, read and close, then starts the next file.
  \param op  The completed operation (its context is the OpInfo).
*/
#line 267
void ScatterLoad::OpDoneCallback(AsyncOp *op)
{
    OpInfo *currOp = static_cast<OpInfo *>(op->GetContext());
    ScatterLoad *lfl = currOp->mLoader;

    // TODO: support cancellation


    EA::Thread::ThreadTime allocTimeout = EA::Thread::GetThreadTime() + SCATTERLOAD_MEMALLOC_TIMEOUT;

    switch (currOp->mState)
    {
    case ALS_OPEN:
        currOp->mFileHandle = op->GetResultHandle();

        if (currOp->mFileHandle == NULL)
        {
            // file was not found; go on to the next one (unlike later versions, the copy of
            // the name is not freed here)
            lfl->StartNextFile(currOp);
            return;
        }

        currOp->mFile->filesize = filesys::GetSize(currOp->mFileHandle);

        if (currOp->mFile->blocksize == 0)
        {
            currOp->mFile->blocksize = static_cast<unsigned int>(currOp->mFile->filesize);

            // The caller wants some extra memory allocated at the end of the buffer so the data
            // may be decompressed in-place.
            if ((lfl->mFlags & FLAG_USE_OVERALLOCATION_SIZE) == FLAG_USE_OVERALLOCATION_SIZE)
            {
                currOp->mFile->blocksize += OVERALLOCATION_SIZE + RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT;
            }


            if ((currOp->mFile->pAssetInfo->GetFlags() & AsyncOp::FOPEN_NOBUFFERING) == AsyncOp::FOPEN_NOBUFFERING)
            {
                // Unbuffered reads transfer whole sectors: round the allocated memory buffer up
                // to the next sector size (2 KB on this platform).






                const unsigned int ALIGN_MASK = 2*1024 - 1;

                currOp->mFile->blocksize = (currOp->mFile->blocksize + ALIGN_MASK) & ~ALIGN_MASK;
            }
        }


        currOp->mState = ALS_READ;

        // If the user did not supply a buffer for this file, allocate one now.
        while ((currOp->mFile->mpAddr == NULL) && (EA::Thread::GetThreadTime() < allocTimeout))
        {
            // The advantage of doing the allocation here in the callback instead of in the
            // ScatterLoad constructor is that it requires less memory: each file can be
            // loaded, processed, and freed, which requires less memory than pre-allocating all
            // the buffers.




            currOp->mFile->mpAddr = lfl->mAllocator->Alloc(currOp->mFile->blocksize, currOp->mFile->name, EA::Allocator::MEM_PERM, currOp->mFile->bufalign, 0);

            if (currOp->mFile->mpAddr == NULL)
            {
                // If the allocation failed, sleep for 1 millisecond and try again: some heap
                // space may get freed in another thread, so the next allocation attempt could
                // succeed.
                EA::Thread::ThreadSleep(1);
            }
        }

        // assert that we have a buffer. The loop above times out after some period of time.



        EA_ASSERT_FORMATTED(currOp->mFile->mpAddr != NULL, ("Timeout expired trying to allocate a buffer for file %s", currOp->mFile->name));



        currOp->mOp.Read(currOp->mFileHandle, currOp->mFile->mpAddr, 0, static_cast<unsigned __int64>(currOp->mFile->blocksize), OpDoneCallback, currOp, 0);
        break;

    case ALS_READ:
        currOp->mState = ALS_CLOSE;
        currOp->mOp.Close(currOp->mFileHandle, OpDoneCallback, currOp, 0);
        break;

    case ALS_CLOSE:
        Manager::Free(currOp->mFile->name);
        currOp->mFile->pAssetInfo->SetFileSize(currOp->mFile->filesize);
        currOp->mFile->pAssetInfo->SetAddress(currOp->mFile->mpAddr);
        currOp->mFile->pAssetInfo->SetDone();

        if (currOp->mFile->pAssetInfo->GetCallback() != NULL)
        {
            // execute the callback.

            currOp->mFile->pAssetInfo->GetCallback()(currOp->mFile->pAssetInfo, currOp->mFile->pAssetInfo->GetContext());
        }

        lfl->StartNextFile(currOp);
        break;
    }
}

// 0x833DE458
/**
  \brief Starts loading the next file of the list on an operation that has finished its file, or
         signals mComplete when the operation that finished had the last file.
  \param op  The operation that is free again.
*/
#line 379
void ScatterLoad::StartNextFile(OpInfo *op)
{
    unsigned int currFile = mCurr++;
    if (currFile < mNumFiles)
    {
        // there is another file in the list, get it started

        op->mState = ALS_OPEN;
        op->mFile = mAipList + currFile;
        op->mOp.Open(op->mFile->pAssetInfo->GetFilePath(), op->mFile->pAssetInfo->GetFlags(), OpDoneCallback, op, 0);
    }
    else if (op->mFile == mAipList + mNumFiles - 1)
    {
        // The last one has completed; signal that we're done.
        mComplete.Post();
    }
}

// 0x833D6C20
/**
  \brief Checks whether all files in the list have been loaded.

  After this returns OPSTATUS_COMPLETE, the caller must free the file buffers. If several threads
  wait for the loads to complete, only one of them may block: the others must poll, because the
  semaphore that signals completion is posted only once.

  \param timeoutAbsolute  Timeout for unreliable file systems.
  \return                 OPSTATUS_COMPLETE if the load is complete, OPSTATUS_PENDING if not.
*/
#line 415
ScatterLoad::OpStatus ScatterLoad::GetStatus(const unsigned int &timeoutAbsolute)
{
    if (!mCompleteFlag)
    {

        if (mComplete.Wait(timeoutAbsolute) != static_cast<int>(EA::Thread::Semaphore::kResultTimeout))
        {
            mCompleteFlag = true;
        }
    }

    return mCompleteFlag ? OPSTATUS_COMPLETE : OPSTATUS_PENDING;
}

} // namespace filesys
} // namespace core
} // namespace rw
