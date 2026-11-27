// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::TimerManager: the System's timer clients, one Collection per mixer frame stage, called back
/// each frame with the timer period.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's timermanager.cpp (a later version of the same code, TimerHandle for TimerClient), whose names
/// and definition order it follows (Skate It's 4.04.00 lines agree: constructor 13, ExecuteTimers 74, Defragment
/// 125, Release 134). This version has no Init, no CPU tick counting and no pause/unpause; AddTimerClient grows its
/// stage's pool on first use instead.

#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

// Nodes a stage's pool gets on first use. As in the reference: nothing is special about 74 except that it results
// in an allocation which is a multiple of 128.
enum
{
    kTimerCollectionInitialCapacity = 74
};

/**
  \brief Sets up the three empty stage collections; the timer period stays unset (-1) until the System sets it.
*/
// 0x83148660
TimerManager::TimerManager() : mTimerPeriod(-1.0f), mpDeferredRemovalNode(0)
{
}

/**
  \brief Adds a timer client to one stage. The stage's pool is allocated on the first add.
  \param pClient  The client (not in any stage).
  \param stage    The stage of the mixer frame it runs in.
  \return         true when no node could be allocated (the client was not added), false on success.
*/
// 0x8317F0F0
bool TimerManager::AddTimerClient(TimerClient *pClient, TimerClient::TimerStage stage)
{
    if (mTimerCollection[stage].GetCapacity() == 0)
    {
        mTimerCollection[stage].AddCapacity(kTimerCollectionInitialCapacity);
    }

    bool isError = mTimerCollection[stage].AddItem(&pClient->mItemHandle);

    if (!isError)
    {
        pClient->mStage = stage;
    }

    return isError;
}

/**
  \brief Removes a timer client from its stage. A client that removes itself from inside its callback keeps its node
         on the used list until ExecuteTimers has moved past it (deferred removal).
  \param pClient  The client.
*/
// 0x8316E5E8
void TimerManager::RemoveTimerClient(TimerClient *pClient)
{
    if (pClient == mpClientIterator)
    {
        // This client is currently being executed: use a deferred removal to avoid a conflict.
        mDeferredRemovalStage = pClient->mStage;
        mpDeferredRemovalNode = mTimerCollection[pClient->mStage].RemoveItemDeferred(&pClient->mItemHandle);
    }
    else if (pClient->mStage != TimerClient::STAGE_NONE)
    {
        mTimerCollection[pClient->mStage].RemoveItem(&pClient->mItemHandle);
    }

    pClient->mStage = TimerClient::STAGE_NONE;
}

/**
  \brief Calls every timer client of one stage with the timer period, finishing the removal of a client that removed
         itself during its callback.
  \param stage  The stage of the mixer frame.
*/
// 0x831486D0
void TimerManager::ExecuteTimers(TimerClient::TimerStage stage)
{
    Collection::ItemNode *pNode = mTimerCollection[stage].GetNodes();

    while (pNode)
    {
        TimerClient *pClient = RWAUDIOCORE_GETOBJECTFROMMEMBER(pNode->pHandle, TimerClient, mItemHandle);
        mpDeferredRemovalNode = 0;
        mpClientIterator = pClient;
        pClient->mpCallback(pClient->mpContext, mTimerPeriod);
        mpClientIterator = 0;

        // Advance before a possible removal: a client that removed itself left its node on the used list.
        pNode = RWAUDIOCORE_GETOBJECTFROMMEMBER(pNode->node.GetNext(), Collection::ItemNode, node);

        if (mpDeferredRemovalNode)
        {
            // The timer client removed itself during execution: now remove the empty node from the collection.
            mTimerCollection[mDeferredRemovalStage].RemoveNode(mpDeferredRemovalNode);
            mpDeferredRemovalNode = 0;
        }
    }
}

/**
  \brief Defragments each stage's pool.
*/
// 0x8317F148
void TimerManager::Defragment()
{
    for (int stage = TimerClient::STAGE_BEFORE_EVENTS; stage < TimerClient::STAGE_MAX; stage++)
    {
        mTimerCollection[stage].Defragment();
    }
}

/**
  \brief Drops every timer client and frees each stage's pool.
*/
// 0x8316E660
void TimerManager::Release()
{
    for (int stage = TimerClient::STAGE_BEFORE_EVENTS; stage < TimerClient::STAGE_MAX; stage++)
    {
        mTimerCollection[stage].Clear();
        mTimerCollection[stage].Release();
    }
}

} // namespace core
} // namespace audio
} // namespace rw
