// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Batch: batch size and buffer layout of a batch job, and the double-buffered walk over its batches.

#include "job_util/atomic.h"
#include "job_util/batch.h"

#include <string.h>

namespace {
/// The fewest elements of size elementSize that fill whole 16-byte blocks (1, 2, 4, 8 or 16).
// 0x8392C8E0
int LeastNumElementsForAlignment(int elementSize)
{
    static const int sPrecomputed[16] = { 1, 16, 8, 16, 4, 16, 8, 16, 2, 16, 8, 16, 4, 16, 8, 16 };
    return sPrecomputed[elementSize & 0xf];
}

/// Rounds ptr up to the next 16-byte boundary.
// 0x8392C8F8
char *Align(char *ptr)
{
    unsigned int n = reinterpret_cast<unsigned int>(ptr);
    return reinterpret_cast<char *>((n + (16 - 1)) & ~(16 - 1));
}

}

namespace EA {
namespace Jobs {

const int Batch::sBufferingCount;   // 0x82141960 (the values are given in the class)
const int Batch::sDmaWaitAllMask;   // 0x82141964
const int Batch::sArrayCount;       // 0x82141968

/// Advances mReadBatchNumber to this job's next batch: every JobCount()-th batch with even division,
/// the next unclaimed batch from the shared counter with dynamic division.
// 0x8392C908
void Batch::GetNextReadCount()
{
    switch (mBatchDesc.GetDivision())
    {
    case BATCH_DIVISION_EVEN:
        mReadBatchNumber += mBatchDesc.JobCount();
        break;
    case BATCH_DIVISION_DYNAMIC:
        mReadBatchNumber = static_cast<int>(AtomicIncrement(mDynamicCounterEa)) - 1;
        break;
    default:
        break;
    }
}

/**
  \brief Copies the batch job's BatchDesc, works out the batch size and lays out the buffer halves.
  \param batchDescEa  Address of the batch job's BatchDesc.
  \param jobIndex     Index of this job within the batch job.
  \param buffer       16-byte aligned buffer the batches are copied through, or NULL to work in place.
  \param bufferSize   Buffer size in bytes; without a buffer it still sets the batch size.
*/
// 0x8392C978
Batch::Batch(unsigned int batchDescEa, unsigned int jobIndex, char *buffer, unsigned int bufferSize) :
    mDynamicCounterEa(NULL), mBuffer(buffer), mBufferSize(static_cast<int>(bufferSize)), mDone(false),
    mJobIndex(static_cast<int>(jobIndex)), mBatchDesc(*reinterpret_cast<const BatchDesc *>(batchDescEa))
{
    static const uint32_t sizeOfSpuLocalStore = 256 * 1024;

    mBufferSize &= ~15;    // round down to a multiple of 16

    EA_ASSERT((mBufferSize == 0 && mBuffer == 0) || mBufferSize >= 16);
    EA_ASSERT(mBufferSize % 16 == 0);
    EA_ASSERT(reinterpret_cast<int>(mBuffer) % 16 == 0);

    // The library also runs this code on the PS3's SPUs, where the buffer is in the 256 KB local store.
    // Here it is main memory, which is never mapped that low: a buffer address below the local store
    // size is a local store address passed in by mistake.
    //
    // (The SPU build fetches the BatchDesc into local store by DMA; this build copies it in the
    // initializer list above.)

    EA_ASSERT((mBuffer == 0) || reinterpret_cast<uint32_t>(mBuffer) > sizeOfSpuLocalStore);

    // Jobs claim batches from the counter in the shared BatchDesc, not from this copy.
    mDynamicCounterEa = mBatchDesc.GetDynamicCounterEa(batchDescEa);

    EA_ASSERT(mBatchDesc.JobCount() > 0);
    EA_ASSERT(jobIndex < static_cast<uint32_t>(mBatchDesc.JobCount()));

    mElementsPerBatch = mBatchDesc.GetElementsPerBatch();

    int elementMultiplePerBatch = mBatchDesc.GetElementMultiplePerBatch();

    int minBatchSize = 1;
    int bytesPerElementSlice = 0;
    int largestElementSize = 0;

    for (int i = 0; i < BatchDesc::sMaxArrays; ++i)
    {
        BatchDesc::ArrayDesc &array = mBatchDesc.GetArrayDesc(i);
        if (array.mInPtr || array.mOutPtr)
        {
            EA_ASSERT(array.mElementSize > 0);

            bytesPerElementSlice += array.mElementSize;
            int leastNumElements = LeastNumElementsForAlignment(array.mElementSize);
            if (minBatchSize < leastNumElements)
                minBatchSize = leastNumElements;
            if (largestElementSize < array.mElementSize)
                largestElementSize = array.mElementSize;
        }
    }

    if (mElementsPerBatch == 0)
    {
        // No batch size was set: use as many minimum batches as fit in one buffer half.
        EA_ASSERT(minBatchSize != 0);

        if (minBatchSize % elementMultiplePerBatch)
        {
            if (elementMultiplePerBatch % minBatchSize == 0)
                minBatchSize = elementMultiplePerBatch;
            else
                minBatchSize *= elementMultiplePerBatch; // a common multiple, not necessarily the least
        }

        EA_ASSERT(mBatchDesc.NumElements() % minBatchSize == 0);

        // A buffer half holds one batch of every array in use: fit in as many minimum batches as the
        // buffer allows.
        int minBatchBytes = minBatchSize * bytesPerElementSlice;
        int batchCount = mBufferSize / (minBatchBytes * sBufferingCount);

        if (batchCount == 0)
        {
            // No buffer size, or one too small for a minimum batch per half: size the batches from
            // the division instead.
            switch (mBatchDesc.GetDivision())
            {
            case BATCH_DIVISION_EVEN:
                // Each job takes its whole share of the elements as one batch.
                batchCount = mBatchDesc.NumElements() / mBatchDesc.JobCount();
                break;

            case BATCH_DIVISION_DYNAMIC:
                // Jobs claim batches as they go, so there is no share per job to size a batch from.
                // Set the batch size (BatchDesc::SetElementsPerBatch) or give a buffer size; past the
                // failure, a minimum batch is used.
                EA_FAIL_MSG("Unable to compute elements per batch. Use BatchDesc::SetElementsPerBatch or specify a bufferSize.");
                break;

            default:
                break;
            }

            // Fewer elements than jobs (even division), or no size at all (dynamic division): one
            // minimum batch per batch.
            if (batchCount <= 0)
                batchCount = 1;
        }

        // A multiple of minBatchSize (and so of the element multiple), so that every array's batches
        // stay whole 16-byte blocks.
        mElementsPerBatch = batchCount * minBatchSize;
    }
    else
    {
        // user overrode the mElementsPerBatch so they must have an multiple of that many elements in total
        EA_ASSERT((mBatchDesc.NumElements() % mElementsPerBatch) == 0);
    }

    // largestElementSize goes unused. It served a limit this version of the library has disabled:
    // a single Cell DMA moves at most 16 KB, so
    //     dmaLimit = 16 * 1024
    //     mElementsPerBatch = dmaLimit / largestElementSize, rounded down to a multiple of minBatchSize
    // whenever mElementsPerBatch * largestElementSize exceeded dmaLimit (with an assert).

    // Batches 0..mLastBatchNumber, each of mElementsPerBatch elements except the last, which holds
    // the remainder (or a full batch when the elements divide evenly). The jobs share them out in
    // GetNextReadCount(): with even division job n takes batches n, n + JobCount(), ...; with dynamic
    // division each job claims the next unclaimed batch.

    EA_ASSERT(mElementsPerBatch);

    mLastBatchNumber = mBatchDesc.NumElements() / mElementsPerBatch;
    mElementsInLastBatch = mBatchDesc.NumElements() % mElementsPerBatch;

    if (mElementsInLastBatch)
        mLastBatchNumber += 1;
    else
        mElementsInLastBatch = mElementsPerBatch;

    EA_ASSERT(0 == (mElementsInLastBatch % minBatchSize));

    mLastBatchNumber -= 1;

    EA_ASSERT(mLastBatchNumber >= 0);
    EA_ASSERT(mElementsInLastBatch != 0);

    // Each array in use gets sBufferingCount consecutive 16-byte aligned blocks of one batch each.
    if (mBuffer)
    {
        char *b = mBuffer;
        for (int i = 0; i < BatchDesc::sMaxArrays; ++i)
        {
            BatchDesc::ArrayDesc &array = mBatchDesc.GetArrayDesc(i);
            if (array.mInPtr || array.mOutPtr)
            {
                int arrayBatchBytes = mElementsPerBatch * array.mElementSize;
                for (int j = 0; j < sBufferingCount; ++j)
                {
                    mArrayOffsetInBuffer[i * sBufferingCount + j] = Align(b);
                    b += arrayBatchBytes;
                    EA_ASSERT(b <= (mBuffer + mBufferSize));
                }
            }
            else
            {
                for (int j = 0; j < sBufferingCount; ++j)
                    mArrayOffsetInBuffer[i * sBufferingCount + j] = 0;
            }
        }
    }
}

/// Starts the walk: reads this job's first batch, or marks the job done when it has none.
// 0x8392D6A8
void Batch::First()
{
    mReadBufferIndex = 0;
    mWriteBufferIndex = 0;
    mBufferBatchWritesPending = 0;
    mCurrentBatchNumber = 0;
    mReadBatchNumber = 0;

    switch (mBatchDesc.GetDivision())
    {
    case BATCH_DIVISION_EVEN:
        if (mJobIndex > mLastBatchNumber)
        {
            mDone = true;
            return;
        }
        mReadBatchNumber = mJobIndex - mBatchDesc.JobCount();   // Read() adds JobCount() back
        break;
    case BATCH_DIVISION_DYNAMIC:
    default:
        break;
    }

    for (int i = 0; i < sBufferingCount - 1; ++i)
        Read();

    mCurrentBufferIndex = 0;
    mCurrentBatchNumber = mBufferBatchNumber[mCurrentBufferIndex];
    if (mCurrentBatchNumber > mLastBatchNumber)
    {
        mDone = true;
        return;
    }
    Wait(1 << mCurrentBufferIndex);
}

/// Whether the walk has passed this job's last batch.
// 0x8392D190
bool Batch::Done() const
{
    return mDone;
}

/// Writes the current batch back, reads ahead and moves on; after the last batch, flushes the writes.
// 0x8392D738
void Batch::Next()
{
    Write();
    Read();
    NextBuffer(mCurrentBufferIndex);
    mCurrentBatchNumber = mBufferBatchNumber[mCurrentBufferIndex];
    if (mCurrentBatchNumber > mLastBatchNumber)
    {
        while (mBufferBatchWritesPending > 0)
            Write();
        Wait(sDmaWaitAllMask);
        mDone = true;
    }
    else
    {
        Wait(1 << mCurrentBufferIndex);
    }
}

/// Number of elements in the current batch (the last batch may be short).
// 0x8392D198
int Batch::GetNumElements() const {
    EA_ASSERT(mCurrentBatchNumber <= mLastBatchNumber);
    return mBufferBatchNumber[mCurrentBufferIndex] == mLastBatchNumber ? mElementsInLastBatch : mElementsPerBatch;
}
/// Index of the current batch's first element in the BatchDesc's arrays.
// 0x8392D248
int Batch::GetElementOffset() const {
    EA_ASSERT(mCurrentBatchNumber <= mLastBatchNumber);
    return mCurrentBatchNumber * mElementsPerBatch;
}

/// Steps a buffer index to the next buffer half, wrapping around.
// 0x8392D2D0
void Batch::NextBuffer(int &buffer)
{
    ++buffer;
    if (buffer == sBufferingCount)
        buffer = 0;
}

/// Reads this job's next batch into the read buffer half (or, with no buffer, points the half at it).
// 0x8392D2F0
void Batch::Read()
{
    GetNextReadCount();
    mBufferBatchNumber[mReadBufferIndex] = mReadBatchNumber;
    if (mReadBatchNumber > mLastBatchNumber)
        return;

    int numElements = mReadBatchNumber == mLastBatchNumber ? mElementsInLastBatch : mElementsPerBatch;
    int startingElement = mReadBatchNumber * mElementsPerBatch;

    for (int i = 0; i < BatchDesc::sMaxArrays; ++i)
    {
        BatchDesc::ArrayDesc &array = mBatchDesc.GetArrayDesc(i);
        if (array.mInPtr)
        {
            int bufferIndex = i * sBufferingCount + mReadBufferIndex;

            EA_ASSERT(0 == ((numElements * array.mElementSize) % 16));
            size_t bytes = static_cast<size_t>(numElements * array.mElementSize);
            const char *startingEa = array.mInPtr + startingElement * array.mElementSize;

            // The SPU build starts a DMA here (Wait() completes it); here the copy is synchronous.
            // Without a buffer the batch is used where it is.
            if (mBuffer)
                memcpy(mArrayOffsetInBuffer[bufferIndex], startingEa, bytes);
            else
                mArrayOffsetInBuffer[bufferIndex] = const_cast<char *>(startingEa);
        }

        // Without a buffer the outputs are written in place too; an array that is only an output
        // needs its pointer set here (an array that is both was set above).

        if (array.mOutPtr && !mBuffer)
        {
            int bufferIndex = i * sBufferingCount + mReadBufferIndex;

            EA_ASSERT(0 == ((numElements * array.mElementSize) % 16));
            mArrayOffsetInBuffer[bufferIndex] = array.mOutPtr + startingElement * array.mElementSize;
        }
    }

    NextBuffer(mReadBufferIndex);
    ++mBufferBatchWritesPending;
}

/// Writes the oldest pending batch's outputs back to the BatchDesc's arrays (with a buffer only).
// 0x8392D518
void Batch::Write()
{
    EA_ASSERT(mBufferBatchWritesPending);

    // Without a buffer the outputs were written in place: there is nothing to copy back.
    if (mBuffer)
    {
        int numElements = mBufferBatchNumber[mWriteBufferIndex] == mLastBatchNumber ? mElementsInLastBatch : mElementsPerBatch;
        int startingElement = mBufferBatchNumber[mWriteBufferIndex] * mElementsPerBatch;

        // (The SPU build starts DMAs here; the copies are synchronous.)
        for (int i = 0; i < BatchDesc::sMaxArrays; ++i)
        {
            BatchDesc::ArrayDesc &array = mBatchDesc.GetArrayDesc(i);
            if (array.mOutPtr)
            {
                int bufferIndex = i * sBufferingCount + mWriteBufferIndex;

                EA_ASSERT(0 == ((numElements * array.mElementSize) % 16));
                size_t bytes = static_cast<size_t>(numElements * array.mElementSize);
                char *startingEa = array.mOutPtr + startingElement * array.mElementSize;

                memcpy(startingEa, mArrayOffsetInBuffer[bufferIndex], bytes);
            }
        }

        NextBuffer(mWriteBufferIndex);
    }

    --mBufferBatchWritesPending;
}

/**
  \brief Waits for the DMA transfers of the given buffer halves on the SPU; the copies here are
         synchronous, so there is nothing to wait for.
  \param dmaTagMask  One bit per buffer half (its DMA tag).
*/
// 0x8392D6A0
void Batch::Wait(int dmaTagMask)
{
    (void)dmaTagMask;
}

} // namespace Jobs
} // namespace EA
