// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlineRecipe: the online character recipes. Uploads the player's recipe (CAC record) with its thumbnail as
/// content blobs, and in an online game downloads the other players' recipes from the game host in chunks, loads
/// them into the schema manager (the default marquee skater when a player has none) and unloads them again (oldest
/// first when the map is full, or all at once).
#include "StateOnlineRecipe.h"
#include "be/cac/be_cac.h"
#include "main/flow/FlowFactory.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "net/netoutputevent.h"
#include "net/NetUtil.h"
#include "recipes/marqueeskaterloader.h"
#include "recipes/serializedrecipeloader.h"
#include "Util/ByteStream.h"
#include "xcore/impl/xallocator.h"
#include <stdio.h>
#include <string.h>
namespace Sk8 {
namespace Flow {
#line 42
static StateRegObject sRegStateOnlineRecipe(STATE_OnlineRecipe, CreateHelper<StateOnlineRecipe>);

enum
{
    kRecipeMapSize = 6,                 ///< mRecipeMap's capacity: the most remote recipes loaded at once.
    kRecipeChunkSize = 1024,            ///< Bytes of a recipe per Message_GameRecipeData (its mData).
    kRecipeSendToHost = -2,             ///< Network::SendMessage destination of the recipe request: the game host.
    kRecipeErrorNetwork = 3             ///< mError after an OE_Error event.
};

/**
  \brief Makes the recipe state, idle.
  \param manager  The flow manager.
*/
// 0x82C713F8
#line 47
StateOnlineRecipe::StateOnlineRecipe(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Forgets the transfer: transaction, blob ids, players, error, buffers, loader and received chunks. */
// 0x82C50FC8
#line 54
void StateOnlineRecipe::Reset()
{
    mTransaction = NULL;
    mBlobId = Net::INVALID_BLOBID;
    mRemoteId = -1;
    mRemoveId = 0;
    mThumbnailBlobId = Net::INVALID_BLOBID;
    mError = 0;
    mAllocator = NULL;
    mData = NULL;
    mDataSize = 0;
    mThumbnailData = NULL;
    mThumbnailDataSize = 0;
    mLoadingDone = false;
    mLoader = NULL;

    mRecipeHead = NULL;
    mRecipeChunkCount = 0;
    mRecipeRecordData.Reset();
    mRecipeData.clear();


}

/** \brief Entering the state: listens to the network and takes the online memory category's allocator. */
// 0x82C51168
#line 80
void StateOnlineRecipe::OnEnterState()
{
    StateOnlineBase::OnEnterState();

    XCORE_ASSERT(mAllocator == NULL);
    mAllocator = &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_Online);
    XCORE_ASSERT(mAllocator != NULL);
}

/** \brief Leaving the state: stops listening to the network and frees the recipe and thumbnail buffers. */
// 0x82C51250
#line 91
void StateOnlineRecipe::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();

    if (mData != NULL)
    {
        XCORE_ASSERT(mAllocator);
        mAllocator->Free(mData, 0);
        mData = NULL;
    }

    if (mThumbnailData != NULL)
    {
        XCORE_ASSERT(mAllocator);
        mAllocator->Free(mThumbnailData, 0);
        mThumbnailData = NULL;
    }

    mAllocator = NULL;
}

/** \brief Uploads the player's recipe: deletes the old recipe blob, then adds the thumbnail and the recipe. */
// 0x82C78F10
#line 115
void StateOnlineRecipe::DoUploadRecipe()
{
    Reset();
    TransitionTo(&StateOnlineRecipe::DeleteBlob);
}

/**
  \brief Downloads and loads a player's recipe. A player whose old recipe is still queued for removal (he
         reconnected) has it unloaded first; with the map full, the oldest queued recipe is unloaded first.
  \param peerId  The player.
*/
// 0x82C961D8
#line 123
void StateOnlineRecipe::DoDownLoadRecipe(__int64 peerId)
{
    Reset();

    mRemoteId = peerId;
    StatePrintHelper(this).Print("Starting Recipe Download for %s\n", Net::GetPeerName(peerId) != NULL ? Net::GetPeerName(peerId) : "unknown");


    RecipeRemovalQueue::iterator it = eastl::find(mRecipeRemovalQueue.begin(), mRecipeRemovalQueue.end(), peerId);
    if (it != mRecipeRemovalQueue.end())
    {

        mRemoveId = peerId; mRecipeRemovalQueue.erase(it);

        StatePrintHelper(this).Print("Player reconnected, deleting old recipe!\n", peerId);
        TransitionTo(&StateOnlineRecipe::UnloadRecipe);
    }
    else if (mRecipeMap.size() >= kRecipeMapSize)
    {
        XCORE_ASSERT_MSG(!mRecipeRemovalQueue.empty(), "Recipe Map is screwed! No players queued for removal!\n");

        mRemoveId = mRecipeRemovalQueue.front(); mRecipeRemovalQueue.pop_front();

        StatePrintHelper(this).Print("Recipe Map is full! Removing oldest recipe %I64d\n", mRemoveId);
        TransitionTo(&StateOnlineRecipe::UnloadRecipe);

    }
    else
    {
            TransitionTo(&StateOnlineRecipe::RequestRemoteRecipe);
    }
}

/** \brief Unloads every remote recipe (UnloadingRecipes). */
// 0x82C6BAE8
#line 158
void StateOnlineRecipe::DoUnloadAllRecipes()
{
    Reset();

    StatePrintHelper(this).Print("Unloading recipes");

    TransitionTo(&StateOnlineRecipe::UnloadingRecipes);
}

/**
  \brief Queues a player's loaded recipe for removal (he left; it is unloaded when the map needs the room).
  \param peerId  The player.
*/
// 0x82C78F70
#line 169
void StateOnlineRecipe::QueueRecipeForRemoval(__int64 peerId)
{
    RecipeMap::const_iterator it = mRecipeMap.find(peerId);
    if (it != mRecipeMap.end())
    {   // Shipped bug, kept: the player id is not passed for the %I64d.
        StatePrintHelper(this).Print("Player %I64d recipe queued for removal\n");
        mRecipeRemovalQueue.push_back(it->first);
    }
}

/**
  \brief Applies skater attributes to a player's loaded recipe.
  \param playerIndex  The local player index the attributes are applied as.
  \param peerId       The player whose recipe it is.
*/
// 0x82C41850
#line 181
void StateOnlineRecipe::ApplyAttributes(int playerIndex, __int64 peerId)
{
    RecipeMap::const_iterator it = mRecipeMap.find(peerId);
    if (it != mRecipeMap.end())
    {

        it->second->ApplyAttributes(playerIndex);

    }
    else
        XCORE_ASSERT_MSG(false, "Error: Unable to apply skater attributes to player, game likey to go out of sync!\n");

}

/**
  \brief State function: deletes the player's old recipe blob, then copies his CAC record and uploads the thumbnail
         (AddThumbnail). Without a valid character the upload ends.
  \param event  The flow event.
*/
// 0x82C717C8
#line 197
void StateOnlineRecipe::DeleteBlob(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Deleting Blob\n");
            DEBUG_SetOnlineStatus("Deleting Old Recipe Blob");
            Net::Ptr<Net::Transaction_DeleteContentBlob> transaction = new ("DeleteContentBlob") Net::Transaction_DeleteContentBlob(Net::CT_Recipe, -1);
            SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().StartTransaction(transaction, this);
        }
            break;


        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }
            else if (mTransaction)
            {
                Net::CastPtr<Net::Transaction_DeleteContentBlob> result(mTransaction);
                if (result)
                {

                    if (BE::CACBackEnd::IsCharacterValid(BE::PLAYER1))
                    {
                        mRecipeRecordData = BE::CACBackEnd::GetRecordData(BE::PLAYER1);
                        TransitionTo(&StateOnlineRecipe::AddThumbnail);
                    }
                    else
                    {
                        TransitionToExit();
                    }
                }
                else
                {
                    XCORE_ASSERT(xFAIL);
                    TransitionToExit();
                }
            }

            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
        case Event_Exit:

            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: uploads the thumbnail of the player's character (or data\upload\thumbnail.jpg when he has
         none) as a blob, then the recipe (AddBlob).
  \param event  The flow event.
*/
// 0x82C6BB60
#line 258
void StateOnlineRecipe::AddThumbnail(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Adding Recipe Blob Thumbnail\n");
            DEBUG_SetOnlineStatus("Uploading Thumbnail");

            XCORE_ASSERT(mAllocator != NULL);

            const JPEG::tImageBuffer &thumbnail = BE::CACBackEnd::GetThumbnail(BE::PLAYER1);
            if (thumbnail.size != 0)
            {
                XCORE_ASSERT(thumbnail.buffer != NULL);
                mThumbnailData = mAllocator->Alloc(thumbnail.size, "Thumbnail", 1);
                mThumbnailDataSize = thumbnail.size;
                rw::core::stdc::MemCopy(mThumbnailData, thumbnail.buffer, mThumbnailDataSize);

            }
            else
            {
                char filename[256]; rw::core::stdc::Snprintf(filename, sizeof(filename), "%supload\\thumbnail.jpg", "data\\");


                mThumbnailData = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(filename, &mThumbnailDataSize, 0, 16, mAllocator);
            }

            XCORE_ASSERT(mThumbnailData != NULL);
            XCORE_ASSERT(mThumbnailDataSize != 0);


            Net::Ptr<Net::Transaction_PostThumbnailBlob> transaction = new ("Post") Net::Transaction_PostThumbnailBlob(Net::CT_Recipe, mThumbnailData, mThumbnailDataSize, -1);
            SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().StartTransaction(transaction, this);
        }
            break;


        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }
            else if (mTransaction)
            {
                Net::CastPtr<Net::Transaction_PostThumbnailBlob> result(mTransaction);
                if (result)
                {
                    StatePrintHelper(this).Print("Recipe thumbnail uploaded to blob %d\n", result->GetBlobId());
                    mThumbnailBlobId = result->GetBlobId();
                    TransitionTo(&StateOnlineRecipe::AddBlob);
                }
                else
                {
                    XCORE_ASSERT(xFAIL);
                    TransitionToExit();
                }
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: packs the player's recipe (mRecipeRecordData) and uploads it as a blob that refers to the
         thumbnail blob, then ends.
  \param event  The flow event.
*/
// 0x82C62338
#line 336
void StateOnlineRecipe::AddBlob(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Adding Recipe Blob\n");
            DEBUG_SetOnlineStatus("Uploading Recipe");
            XCORE_ASSERT(mAllocator != NULL);
            XCORE_ASSERT(mRecipeRecordData.IsValid());


            char *buffer = static_cast<char *>(mAllocator->Alloc(sizeof(BE::CACRecordData), "TempBuffer", 0));
            ByteStream bs;
            bs.Attach(buffer, sizeof(BE::CACRecordData));
            mRecipeRecordData.Pack(bs);


            Net::Ptr<Net::Transaction_PostContentBlob> transaction = new ("Post") Net::Transaction_PostContentBlob(Net::CT_Recipe, bs.GetDataPtr(), bs.GetPos(), mThumbnailBlobId);
            SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().StartTransaction(transaction, this);


            mAllocator->Free(buffer, 0);
        }
            break;


        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }
            else if (mTransaction)
            {
                Net::CastPtr<Net::Transaction_PostContentBlob> result(mTransaction);
                if (result)
                {
                    StatePrintHelper(this).Print("Recipe uploaded to blob %d\n", result->GetBlobId());
                }
                else
                {

                    XCORE_ASSERT(xFAIL);
                }
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: unloads the recipe of mRemoveId (taken out of mRecipeMap) and deletes its loader, then
         downloads mRemoteId's (RequestRemoteRecipe) unless an exit was asked.
  \param event  The flow event.
*/
// 0x82C94FF0
#line 401
void StateOnlineRecipe::UnloadRecipe(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("UnloadRecipe %I64d\n", mRemoveId);

            RecipeMap::iterator it = mRecipeMap.find(mRemoveId);
            XCORE_ASSERT_MSG(it != mRecipeMap.end(), "Recipe Map is screwed! Can't find %I64d\n", mRemoveId);

            mLoader = it->second;
            mRecipeMap.erase(it);

            XCORE_ASSERT(mLoader != NULL);
            XCORE_ASSERT(mLoader->IsLoaded());
            mLoader->Unload(NULL);
        }
            break;


        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }
            else if (mLoader->IsUnloaded())
            {
                StatePrintHelper(this).Print("Unload complete!\n");

                delete mLoader;


                mLoader = NULL;

                if (IsExitRequested()) TransitionToExit();

                else TransitionTo(&StateOnlineRecipe::RequestRemoteRecipe);
            }

            break;






        case Event_Exit:

            mLoader = NULL;
            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: asks the game host for mRemoteId's recipe head (OnMessage keeps it), then downloads its
         chunks (DownloadRemoteRecipe), or loads the default recipe when it has none (LoadingRemoteRecipe).
  \param event  The flow event.
*/
// 0x82C8CD68
#line 461
void StateOnlineRecipe::RequestRemoteRecipe(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("Requesing Recipe From Server\n");
            Net::AutoPtr<Net::Message_GameRecipeRequest> msg;
            msg->mPeerId = mRemoteId;
            SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().SendMessage(msg, kRecipeSendToHost, false);
        }
            break;


        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }
            else if (mRecipeHead)
            {
                // The recipe comes in chunks of kRecipeChunkSize bytes, the last one partial.
                const unsigned int recipeSize = mRecipeHead->mSize; unsigned int chunkCount = recipeSize / kRecipeChunkSize; if (chunkCount * kRecipeChunkSize != recipeSize) ++chunkCount;
                mRecipeChunkCount = chunkCount;
                if (mRecipeChunkCount != 0)
                {   StatePrintHelper(this).Print("Requesing Found for player %I64d, downloading\n", mRemoteId);
                    TransitionTo(&StateOnlineRecipe::DownloadRemoteRecipe);
                }
                else
                {

                    StatePrintHelper(this).Print("No recipe found for %I64d, defaulting\n", mRemoteId);
                    TransitionTo(&StateOnlineRecipe::LoadingRemoteRecipe);
                }
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief State function: once every chunk of the recipe has come (OnMessage collects them in mRecipeData), joins
         them into mData and loads the recipe (LoadingRemoteRecipe).
  \param event  The flow event.
*/
// 0x82C89348
#line 515
void StateOnlineRecipe::DownloadRemoteRecipe(EventType event)
{
    switch (event)
    {







        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }

            else if (mRecipeData.size() == mRecipeChunkCount)
            {



                XCORE_ASSERT(mData == NULL);

                mDataSize = mRecipeHead->mSize;
                mData = mAllocator->Alloc(mDataSize + 1, "RemoteRecipe", 0);
                rw::core::stdc::MemClear(mData, mDataSize + 1);



                char *dest = static_cast<char *>(mData);
                for (RecipeData::iterator it = mRecipeData.begin(), itEnd = mRecipeData.end(); it != itEnd; ++it)
                {
                    Net::Ptr<Net::Message_GameRecipeData> chunk = *it;
                    rw::core::stdc::MemCopy(dest, chunk->mData, chunk->mSize);
                    dest += chunk->mSize;
                }

                mRecipeData.clear();

                TransitionTo(&StateOnlineRecipe::LoadingRemoteRecipe);
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;

        case Event_Exit:

            mTransaction = NULL;
            break;
    }

}

/**
  \brief State function: loads the downloaded recipe (the default one when none came) into the schema manager under
         mRemoteId, and exits once it is loaded.
  \param event  The flow event.
*/
// 0x82C830E8
#line 576
void StateOnlineRecipe::LoadingRemoteRecipe(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            if (mData != NULL && mDataSize > 0)
            {
                StartLoadingRecipe();

            }
            else
            {
                StartLoadingDefaultRecipe();
            }
            mRecipeMap[mRemoteId] = mLoader;
            break;



        case Event_Update:

            if (mError != 0)
            {
                StatePrintHelper(this).Print("Error: %d\n", mError);
                TransitionToExit();
            }

            else if (mLoader->IsLoaded())
            {

                StatePrintHelper(this).Print("Loading of Recipe complete\n");
                TransitionToExit();
            }
            break;






        case Event_Exit:

            mTransaction = NULL;
            mLoader = NULL;
            break;
    }

}

/**
  \brief State function: unloads the remote recipes one by one (deleting each loader), then exits; the removal
         queue is emptied on the way out.
  \param event  The flow event.
*/
// 0x82C626B0
#line 628
void StateOnlineRecipe::UnloadingRecipes(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            StatePrintHelper(this).Print("Unloading all recipes\n");
            mLoader = NULL;
            break;



        case Event_Update:

            if (mLoader != NULL)
            {
                if (mLoader->IsUnloaded())
                {

                    delete mLoader; mLoader = NULL;
                }
            }
            else if (!mRecipeMap.empty())
            {

                RecipeMap::iterator it = mRecipeMap.begin();

                mLoader = it->second; mRecipeMap.erase(it);


                XCORE_ASSERT(mLoader->IsLoaded());
                mLoader->Unload(NULL);
            }
            else
            {
                TransitionToExit();
            }
            break;







        case Event_Exit:

            mRecipeRemovalQueue.clear();
            break;
    }

}

/** \brief Unpacks the downloaded recipe (mData) into mRecipeRecordData and starts loading it as mRemoteId's. */
// 0x82C41900
#line 683
void StateOnlineRecipe::StartLoadingRecipe()
{
    StatePrintHelper(this).Print("Started Loading Recipe into SchemaManager\n");
    XCORE_ASSERT(mData != NULL);
    XCORE_ASSERT(mDataSize != NULL);
    XCORE_ASSERT(mLoader == NULL);

    char temp[256];
    _snprintf(temp, sizeof(temp), "schema-%I64d", mRemoteId);

    ByteStream bs;
    bs.Attach(static_cast<char *>(mData), mDataSize);

    mRecipeRecordData.Reset();
    mRecipeRecordData.Unpack(bs);

    mLoader = new (kMemCategory_Recipe, "SerializedRecipeLoader", 0) Schema::SerializedRecipeLoader(temp, mRecipeRecordData, false);
    mLoader->LoadAndRegister(mRemoteId);
}

/** \brief Starts loading the default recipe (the tutorial marquee skater) as mRemoteId's. */
// 0x82C20218
#line 705
void StateOnlineRecipe::StartLoadingDefaultRecipe()
{
    XCORE_ASSERT(mLoader == NULL);

    mLoader = new (kMemCategory_Recipe, "MarqueeSkaterLoader", 0) Schema::MarqueeSkaterLoader(Schema::eMarqueeRecipe_tutorial_skater);
    mLoader->LoadAndRegister(mRemoteId);
}

/**
  \brief Network events while attached: an error sets mError; a completed transaction is kept for the state
         function.
  \param event  The network event.
*/
// 0x82C51360
#line 715
void StateOnlineRecipe::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Net::OE_Error:


            mError = kRecipeErrorNetwork;
            // Shipped bug, kept: no break, so the error event's code is taken as a transaction pointer below.

        case Net::OE_OnTransactionCompleted:
            mTransaction = static_cast<const Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            break;
    }
}

/**
  \brief Game messages: the recipe head of the requested player (mRecipeHead) and its chunks, collected in order in
         mRecipeData.
  \param msg    The message.
  \param srcId  The sender.
*/
// 0x82C7DAC8
#line 736
void StateOnlineRecipe::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId)
{
    switch (msg->GetType())
    {
        case Net::MT_GameRecipeHead:

            mRecipeHead = Net::CastPtr<Net::Message_GameRecipeHead>(msg);
            break;

        case Net::MT_GameRecipeData:
        {
            Net::CastPtr<Net::Message_GameRecipeData> data(msg);
            StatePrintHelper(this).Print("Recieved Recipe Chunk %d\n", data->mChunk);

            XCORE_ASSERT(data->mPeerId == mRemoteId);
            XCORE_ASSERT(mRecipeData.empty() || mRecipeData.back()->mChunk + 1 == data->mChunk);
            mRecipeData.push_back(data);
        }
            break;
    }
}

} // namespace Flow
} // namespace Sk8
