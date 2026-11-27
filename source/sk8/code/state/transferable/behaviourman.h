// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world behaviour manager: behaviour sources and the transferable behaviour cache.

#ifndef STATE_TRANSFERABLE_BEHAVIOURMAN_H
#define STATE_TRANSFERABLE_BEHAVIOURMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "transferablebehaviourcache.h"
#include "EASTL/fixed_list.h"

namespace Sk8 {
namespace LivingWorld {

/// The registry of behaviour sources (up to 1024) and the cache of the transferable behaviour graphs loaded
/// from them.
class BehaviourMan
{
    eastl::fixed_list<IBehaviourSource *,1024,0,eastl::allocator> mBehaviours;
    ::BehaviourGraph::Cache mBehaviourCache;

public:
    BehaviourMan();

    virtual ~BehaviourMan();

    void Clear();

    eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> Load(const char *name);

    // 0x82B081E0
    void AddBehaviourSource(IBehaviourSource *pSource)
    {
        mBehaviours.push_back(pSource);
    }

    void RemoveBehaviourSource(IBehaviourSource *pSource);

    // 0x82ADF660
    eastl::ListIterator<IBehaviourSource *,IBehaviourSource * *,IBehaviourSource * &> BeginSourceList()
    {
        return mBehaviours.begin();
    }

    // 0x82ADF670
    eastl::ListIterator<IBehaviourSource *,IBehaviourSource * *,IBehaviourSource * &> EndSourceList()
    {
        return mBehaviours.end();
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // STATE_TRANSFERABLE_BEHAVIOURMAN_H
