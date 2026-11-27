// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineRecipe: the online character recipe flow state.

#ifndef MAIN_FLOW_STATES_STATEONLINERECIPE_H
#define MAIN_FLOW_STATES_STATEONLINERECIPE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"
#include "be/cac/be_cac_defines.h"
#include "EASTL/fixed_list.h"

namespace Schema {

class CharacterRecipeLoader;

} // namespace Schema

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// The online recipe state (STATE_OnlineRecipe): uploads and downloads the online character recipes (the player's
/// skater as other players see it).
class StateOnlineRecipe : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 9,
    };

    typedef eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,6,1,eastl::less<__int64>,eastl::allocator> RecipeMap;
    typedef eastl::fixed_vector<Sk8::Net::Ptr<Sk8::Net::Message_GameRecipeData>,100,1,eastl::allocator> RecipeData;
    typedef eastl::fixed_list<__int64,6,1,eastl::allocator> RecipeRemovalQueue;
private:
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;
    __int64 mBlobId;
    __int64 mThumbnailBlobId;
    __int64 mRemoteId;
    __int64 mRemoveId;
    Sk8::Net::Ptr<Sk8::Net::Message_GameRecipeHead> mRecipeHead;
    eastl::fixed_vector<Sk8::Net::Ptr<Sk8::Net::Message_GameRecipeData>,100,1,eastl::allocator> mRecipeData;
    unsigned int mRecipeChunkCount;
    int mError;
    xcore::Allocator *mAllocator;
    void *mData;
    unsigned int mDataSize;
    void *mThumbnailData;
    unsigned int mThumbnailDataSize;
    eastl::fixed_map<__int64,Schema::CharacterRecipeLoader *,6,1,eastl::less<__int64>,eastl::allocator> mRecipeMap;
    eastl::fixed_list<__int64,6,1,eastl::allocator> mRecipeRemovalQueue;
    Sk8::BE::CACRecordData mRecipeRecordData;
    Schema::CharacterRecipeLoader *mLoader;
    volatile bool mLoadingDone;

public:
    // 0x82C71560, 0x82C71570 (on one line of the original header)
#line 30
    virtual StateType GetType() const { return STATE_OnlineRecipe; } virtual const char *GetName() const { return "StateOnlineRecipe"; }

    StateOnlineRecipe(Manager *manager);

    void DoUploadRecipe();

    void DoDownLoadRecipe(__int64 peerId);

    void DoUnloadAllRecipes();

    void QueueRecipeForRemoval(__int64 peerId);

    void ApplyAttributes(int playerIndex, __int64 peerId);

private:
    void Reset();

    void DeleteBlob(EventType event);

    void AddThumbnail(EventType event);

    void AddBlob(EventType event);

    void UnloadRecipe(EventType event);

    void RequestRemoteRecipe(EventType event);

    void DownloadRemoteRecipe(EventType event);

    void LoadingRemoteRecipe(EventType event);

    void UnloadingRecipes(EventType event);

    void StartLoadingRecipe();

    void StartLoadingDefaultRecipe();

protected:
#line 61
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return FR_NotFiltered; }
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnEnterState();

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINERECIPE_H
