// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Batch: walks a batch job's elements one batch at a time through double-buffered local memory.

#ifndef JOB_UTIL_BATCH_H
#define JOB_UTIL_BATCH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "batch_desc.h"

namespace EA {
namespace Jobs {

/// Runs inside one job of a batch job: walks the job's share of a BatchDesc's elements batch by batch,
/// reading each batch's inputs into one half of the buffer while the other half's outputs are written back.
class Batch
{
    static const int sBufferingCount = 2;
    static const int sDmaWaitAllMask = (1 << 0) | (1 << 1);
    int mReadBufferIndex;
    int mWriteBufferIndex;
    int mCurrentBufferIndex;
    int mLastBatchNumber;
    int mCurrentBatchNumber;
    int mReadBatchNumber;
    int mBufferBatchNumber[sBufferingCount];
    int mBufferBatchWritesPending;
    int mElementsPerBatch;
    int mElementsInLastBatch;
    unsigned int *mDynamicCounterEa;    // Counter the jobs claim batches from (BATCH_DIVISION_DYNAMIC).
    static const int sArrayCount = BatchDesc::sMaxArrays * sBufferingCount;
    char *mArrayOffsetInBuffer[sArrayCount];
    char *mBuffer;
    int mBufferSize;
    bool mDone;
    int mJobIndex;
    BatchDesc mBatchDesc;

public:
    Batch(unsigned int batchDescEa, unsigned int jobIndex, char *buffer, unsigned int bufferSize);

    void First();
    void Next();
    bool Done() const;

    template <typename T> T *GetArray(int index);

    int GetNumElements() const;
    int GetElementOffset() const;

private:
    Batch(const Batch &);

    void GetNextReadCount();

    void NextBuffer(int &buffer);

    void Read();

    void Write();

    void Wait(int dmaTagMask);

    Batch &operator=(const Batch &);
};

/**
  \brief The current batch's elements of one of the BatchDesc's arrays.
  \param index  Array index (as given to BatchDesc::SetArray).
  \return       The array's elements for the current batch, in the buffer.
*/
// 0x82D0DE10: GetArray<Sk8::Physics::Predictor::Implementation::tInternalQuery>
template <typename T>
inline T *Batch::GetArray(int index)
{
    EA_ASSERT(index >= 0 && index < BatchDesc::sMaxArrays);
    EA_ASSERT(sizeof(T) == mBatchDesc.GetArrayDesc(index).mElementSize);
    return static_cast<T *>(static_cast<void *>(mArrayOffsetInBuffer[index * sBufferingCount + mCurrentBufferIndex]));
}

} // namespace Jobs
} // namespace EA

#endif // JOB_UTIL_BATCH_H
