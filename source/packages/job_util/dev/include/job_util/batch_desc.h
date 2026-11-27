// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BatchDesc: the arrays a batch job processes and how their elements are divided into batches and jobs.

#ifndef JOB_UTIL_BATCH_DESC_H
#define JOB_UTIL_BATCH_DESC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"
#include "eaassert/eaassert.h"
#include "coreallocator/icoreallocator_interface.h"
#include "job_manager/allocator.h"

namespace EA {
namespace Jobs {

/// How a batch job's elements are split between its jobs: evenly up front, or claimed dynamically.
/// (Declared here: batch_desc.obj does not include job_manager/entry_point.h.)
enum BatchDivisionEnum
{
    BATCH_DIVISION_EVEN = 0,
    BATCH_DIVISION_DYNAMIC = 1,
};

/// Describes a batch job: up to sMaxArrays input/output element arrays, the element count, the batch
/// size and how the batches are divided between jobs. Each job's Batch reads it by effective address.
class BatchDesc
{
public:
    /// One array: input and output elements (16-byte aligned, for DMA) and the size of one element.
    struct ArrayDesc
    {
        const char *mInPtr;
        char *mOutPtr;
        int mElementSize;

        ArrayDesc() : mInPtr(NULL), mOutPtr(NULL), mElementSize(0) {}
    };

    static const int sMaxArrays = 16;
    template <typename T> void SetArray(int index, const T *inPtr, T *outPtr);
private:
    BatchDesc::ArrayDesc mArray[sMaxArrays];
    int mNumElements;
    unsigned int mDynamicCounter;       // Next batch to claim, with BATCH_DIVISION_DYNAMIC.
    BatchDivisionEnum mBatchDivisionEnum;
    int mNumJobs;
    int mElementsPerBatch;
    int mElementMultiplePerBatch;
    int mMinimumElementsPerBatch;
    int mPad;
public:
    BatchDesc(unsigned int numElements);
    BatchDesc(int numElements);

    void SetElementsPerBatch(int batchSize);
    int GetElementsPerBatch() const;
    void SetElementMultiplePerBatch(int elementMultiple);
    int GetElementMultiplePerBatch() const;
    int NumElements() const;

    // Job objects come from the job allocator, 16-byte aligned.
    static void *operator new(unsigned int, void *);
    static void *operator new(unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::BatchDesc", EA::Allocator::MEM_TEMP, 16, 0); }
    static void *operator new[](unsigned int);
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }
    static void operator delete[](void *);

    BatchDesc::ArrayDesc &GetArrayDesc(int index);
    void SetDivision(BatchDivisionEnum batchDivisionEnum, int numJobs);
    BatchDivisionEnum GetDivision() const;
    int JobCount() const;
    void InitDynamicCounter();
    unsigned int *GetDynamicCounterEa(unsigned int batchDescEa) const;
};

/**
  \brief Sets one array's input and output elements; both null clears the array.
  \param index   Array index, below sMaxArrays.
  \param inPtr   Input elements, 16-byte aligned; null keeps the current input.
  \param outPtr  Output elements, 16-byte aligned; null keeps the current output.
*/
// 0x82D0DF30: SetArray<Sk8::Physics::Predictor::Implementation::tInternalQuery>
// (#line: the shipped header has this function's brace on line 82, the asserts on lines 83, 94 and 95.)
#line 80
template <typename T>
inline void BatchDesc::SetArray(int index, const T *inPtr, T *outPtr)
{
    EA_ASSERT(index >= 0 && index < sMaxArrays);

    if (inPtr == NULL && outPtr == NULL)
    {
        mArray[index].mInPtr = NULL;
        mArray[index].mOutPtr = NULL;
        mArray[index].mElementSize = 0;
        return;
    }

    // The elements are moved with DMA.
    EA_ASSERT(0 == (reinterpret_cast<uint32_t>(inPtr) % 16));
    EA_ASSERT(0 == (reinterpret_cast<uint32_t>(outPtr) % 16));

    if (inPtr != NULL)
        mArray[index].mInPtr = reinterpret_cast<const char *>(inPtr);

    if (outPtr != NULL)
        mArray[index].mOutPtr = reinterpret_cast<char *>(outPtr);

    mArray[index].mElementSize = sizeof(T);
}

} // namespace Jobs
} // namespace EA

#endif // JOB_UTIL_BATCH_DESC_H
