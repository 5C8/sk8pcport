// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ExecutionGroup: buckets of living entities whose low-detail updates take turns, one bucket per frame.
#include "executiongroup.h"

#include "EASTL/sort.h"
#include "livingworld/entity/ilivingentity.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief Splits a 60 Hz second into 60 / framesPerSecond buckets, so each entity of the group is updated
         framesPerSecond times a second; the first bucket starts as the pre-frame one.
  \param framesPerSecond  Updates per second of each entity.
*/
// 0x82B0A130
#line 10
ExecutionGroup::ExecutionGroup(unsigned int framesPerSecond)
    : mBucketList(NULL), mNextUpdateBucket(0)
{
    mNumBuckets = 60 / framesPerSecond;
    XCORE_ASSERT(mNumBuckets>1);
    mdT = 1.0f / framesPerSecond;

    mBucketList = new (kMemCategory_LivingWorld, "ExecutionGroup", EA::Allocator::MEM_PERM) tBucket[mNumBuckets];
    for (unsigned int bucketIndex = 0; bucketIndex < mNumBuckets; ++bucketIndex)
    {
        mBucketList[bucketIndex].mBucketState = tBucket::eBucketState_Idle;
        mBucketSet.push_back(proxy_t(&mBucketList[bucketIndex]));
    }

    mPreFrameUpdateBucket = 0;
    mNextUpdateBucket = 0;
    mBucketList[0].mBucketState = tBucket::eBucketState_PreFrame;
}

// 0x82B03428
ExecutionGroup::~ExecutionGroup()
#line 31
{
    if (mBucketList != NULL)
    {
        delete[] mBucketList;
        mBucketList = NULL;
    }
}

/**
  \brief Lists the entities of the current frame's bucket that are not culled, each with the group's time step.
  \param list  Receives the execution targets.
*/
// 0x82B0A3F8
void ExecutionGroup::GetCurrentBucketContents(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &list)
#line 41
{
    if (mNumBuckets != 0)
    {
        tBucket &bucket = mBucketList[mNextUpdateBucket];
        if (bucket.mBucketState == tBucket::eBucketState_CurrentFrame)
        {
            for (entitylist_t::iterator it = bucket.GetList().begin(); it != mBucketList[mNextUpdateBucket].GetList().end(); ++it)
            {
                if ((*it)->GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
                {
                    tExecutionTarget target(*it, mdT);
#line 81
                    XCORE_ASSERT(target.pEntity);
                    list.push_back(target);
                }
            }
        }
    }
}

/**
  \brief Lists the entities to update before the frame: uncull entities of the other buckets that asked for an
         explicit update (the request is cleared), then the uncull entities of the pre-frame bucket.
  \param list  Receives the execution targets.
*/
// 0x82B0A520
void ExecutionGroup::GetPreFrameBucketContents(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &list)
#line 91
{
    for (unsigned int bucketIndex = 0; bucketIndex < mNumBuckets; ++bucketIndex)
    {
        tBucket &bucket = mBucketList[bucketIndex];
        if (bucket.mBucketState != tBucket::eBucketState_PreFrame)
        {
            for (entitylist_t::iterator it = bucket.GetList().begin(); it != bucket.GetList().end(); ++it)
            {
                if ((*it)->GetCullStatus() == tCoreEntityData::eCullStatus_Normal && (*it)->HasExplicitUpdateRequested())
                {
                    (*it)->SetExplicitUpdateNextFrame(false);
                    tExecutionTarget target(*it, mdT);
#line 107
                    XCORE_ASSERT(target.pEntity);
                    list.push_back(target);
                }
            }
        }
    }

    tBucket &preFrameBucket = mBucketList[mPreFrameUpdateBucket];
    if (preFrameBucket.mBucketState == tBucket::eBucketState_PreFrame)
    {
        for (entitylist_t::iterator it = preFrameBucket.GetList().begin(); it != mBucketList[mPreFrameUpdateBucket].GetList().end(); ++it)
        {
            if ((*it)->GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
            {
                tExecutionTarget target(*it, mdT);
#line 124
                XCORE_ASSERT(target.pEntity);
                list.push_back(target);
            }
        }
    }
}

/**
  \brief Moves on one frame: the current bucket goes idle, the pre-frame bucket becomes current and the next
         bucket (wrapping round) becomes the pre-frame one.
*/
// 0x82ACAEB8
void ExecutionGroup::UpdateGroup()
#line 135
{
    mBucketList[mNextUpdateBucket].mBucketState = tBucket::eBucketState_Idle;
    mNextUpdateBucket = mPreFrameUpdateBucket;
    mBucketList[mNextUpdateBucket].mBucketState = tBucket::eBucketState_CurrentFrame;

    ++mPreFrameUpdateBucket;
    if (mPreFrameUpdateBucket >= mNumBuckets)
    {
        mPreFrameUpdateBucket = 0;
    }
    mBucketList[mPreFrameUpdateBucket].mBucketState = tBucket::eBucketState_PreFrame;
}

/**
  \brief Adds an entity to the emptiest bucket that is not the current frame's.
  \param losimable  The entity.
*/
// 0x82B0F8A0
void ExecutionGroup::AddLOSimAble(Sk8::ILivingEntity &losimable)
#line 153
{
    eastl::quick_sort(mBucketSet.begin(), mBucketSet.end());

    for (bucketset_t::iterator it = mBucketSet.begin(); it != mBucketSet.end(); ++it)
    {
        tBucket *pBucket = it->mData;
        if (pBucket->mBucketState != tBucket::eBucketState_CurrentFrame)
        {
            pBucket->Add(&losimable);
            return;
        }
    }

#line 168
    XCORE_ASSERT(0);
}

/**
  \brief Removes an entity from every bucket.
  \param losimable  The entity.
*/
// 0x82AEEEA8
void ExecutionGroup::RemoveLOSimAble(Sk8::ILivingEntity &losimable)
#line 174
{
    for (unsigned int bucketIndex = 0; bucketIndex < mNumBuckets; ++bucketIndex)
    {
        mBucketList[bucketIndex].Remove(&losimable);
    }
}

} // namespace LivingWorld
} // namespace Sk8
