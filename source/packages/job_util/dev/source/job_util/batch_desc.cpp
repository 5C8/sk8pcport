// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BatchDesc: construction, batch and job division settings, array access.

#include "job_util/batch_desc.h"

namespace EA {
namespace Jobs {

const int BatchDesc::sMaxArrays;    // 0x8214195C (the value, 16, is given in the class)

/**
  \brief Describes numElements elements with no arrays set, as one job (BATCH_DIVISION_EVEN).
  \param numElements  Number of elements.
*/
// 0x8392C840
BatchDesc::BatchDesc(unsigned int numElements)
: mNumElements(static_cast<int>(numElements)), mDynamicCounter(0), mBatchDivisionEnum(BATCH_DIVISION_EVEN), mNumJobs(1),
  mElementsPerBatch(0), mElementMultiplePerBatch(1), mMinimumElementsPerBatch(1)
{
}

/**
  \brief Same as BatchDesc(unsigned int numElements).
*/
// 0x8392C890
BatchDesc::BatchDesc(int numElements)
: mNumElements(numElements), mDynamicCounter(0), mBatchDivisionEnum(BATCH_DIVISION_EVEN), mNumJobs(1),
  mElementsPerBatch(0), mElementMultiplePerBatch(1), mMinimumElementsPerBatch(1)
{
}

// 0x8392C748
int BatchDesc::NumElements() const
{
    return mNumElements;
}

// 0x8392C750
int BatchDesc::JobCount() const
{
    return mNumJobs;
}

// 0x8392C758
void BatchDesc::InitDynamicCounter()
{
    mDynamicCounter = 0;
}

/**
  \brief Address of mDynamicCounter in the BatchDesc at batchDescEa (the jobs' copy), for atomic increments.
*/
// 0x8392C768
unsigned int *BatchDesc::GetDynamicCounterEa(unsigned int batchDescEa) const
{
    return &reinterpret_cast<BatchDesc *>(batchDescEa)->mDynamicCounter;
}

// 0x8392C770
void BatchDesc::SetDivision(BatchDivisionEnum batchDivisionEnum, int numJobs)
{
    mBatchDivisionEnum = batchDivisionEnum;
    mNumJobs = numJobs;
}

// 0x8392C780
void BatchDesc::SetElementsPerBatch(int batchSize)
{
    mElementsPerBatch = batchSize;
}

// 0x8392C788
void BatchDesc::SetElementMultiplePerBatch(int elementMultiple)
{
    mElementMultiplePerBatch = elementMultiple;
}

// 0x8392C790
int BatchDesc::GetElementMultiplePerBatch() const
{
    return mElementMultiplePerBatch;
}

// 0x8392C798
int BatchDesc::GetElementsPerBatch() const
{
    return mElementsPerBatch;
}

// 0x8392C7A0
BatchDivisionEnum BatchDesc::GetDivision() const
{
    return mBatchDivisionEnum;
}

// 0x8392C7A8
BatchDesc::ArrayDesc &BatchDesc::GetArrayDesc(int index)
{
    EA_ASSERT(index >= 0 && index < sMaxArrays);
    return mArray[index];
}

} // namespace Jobs
} // namespace EA
