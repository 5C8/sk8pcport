// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ExecutionGroup: spreads the living world entities' low-detail simulation updates over the frames of a second.

#ifndef LIVINGWORLD_EXECUTIONGROUP_H
#define LIVINGWORLD_EXECUTIONGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "datatypes.h"
#include "EASTL/fixed_list.h"
#include "EASTL/fixed_vector.h"
#include "util/tlistproxy.h"

namespace Sk8 {

class ILivingEntity;

namespace LivingWorld {

/// A group of living entities whose low-detail updates are spread over mNumBuckets buckets, one bucket per frame:
/// UpdateGroup moves on to the next bucket and the Get*BucketContents functions list the entities to run.
class ExecutionGroup
{
    typedef eastl::fixed_list<Sk8::ILivingEntity *,256,0,eastl::allocator> entitylist_t;
public:
    /// One frame's bucket of entities. AddLOSimAble sorts the buckets by size (operator<) and adds the entity to the
    /// emptiest one that is not the current frame's.
    struct tBucket
    {
        enum eBucketState
        {
            eBucketState_PreFrame = 0,
            eBucketState_CurrentFrame = 1,
            eBucketState_Idle = 2,
        };

        eastl::fixed_list<Sk8::ILivingEntity *,256,0,eastl::allocator> entitylist;
        unsigned int mSize;
        ExecutionGroup::tBucket::eBucketState mBucketState;

        // 0x82B01158
        tBucket()
            : mSize(0)
        {
        }

        // 0x82AC8D58
        eastl::fixed_list<Sk8::ILivingEntity *,256,0,eastl::allocator> &GetList()
        {
            return entitylist;
        }

        // 0x82B08348
        void Add(Sk8::ILivingEntity *entity)
        {
            entitylist.push_back(entity);
            mSize = entitylist.size();
        }

        // 0x82AEE500
        void Remove(Sk8::ILivingEntity *entity)
        {
            entitylist.remove(entity);
            mSize = entitylist.size();
        }

        // 0x82AC8D60
        bool operator<(const ExecutionGroup::tBucket &rhs)
        {
            return mSize < rhs.mSize;
        }

        unsigned int size();
    };

    typedef Sk8::util::tListProxy<ExecutionGroup::tBucket> proxy_t;
    typedef eastl::fixed_vector<Sk8::util::tListProxy<ExecutionGroup::tBucket>,256,0,eastl::allocator> bucketset_t;
private:
    ExecutionGroup::tBucket *mBucketList;
    eastl::fixed_vector<Sk8::util::tListProxy<ExecutionGroup::tBucket>,256,0,eastl::allocator> mBucketSet;
    float mdT;
    unsigned int mNumBuckets;
    unsigned int mPreFrameUpdateBucket;
    unsigned int mNextUpdateBucket;

public:
    ExecutionGroup(unsigned int framesPerSecond);

    virtual ~ExecutionGroup();

    void GetCurrentBucketContents(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &list);

    void GetPreFrameBucketContents(eastl::fixed_vector<tExecutionTarget,256,0,eastl::allocator> &list);

    virtual void AddLOSimAble(Sk8::ILivingEntity &losimable);

    virtual void RemoveLOSimAble(Sk8::ILivingEntity &losimable);

    void PreFetchToCache();

    void UpdateGroup();
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_EXECUTIONGROUP_H
