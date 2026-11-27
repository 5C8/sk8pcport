// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The sim/presentation asset loader: activates arenas with both the simulation and the presentation thread.
#include "simpresassetloader.h"

#include "gameassetmanager.h"
#include "generated/eventsys/messages/cmsgassetprescallback.h"
#include "generated/eventsys/messages/cmsgassetpresdregarena.h"
#include "generated/eventsys/messages/cmsgassetpresregarena.h"
#include "generated/eventsys/messages/cmsgassetsimcallback.h"
#include "generated/eventsys/messages/cmsgassetsimdregarena.h"
#include "generated/eventsys/messages/cmsgassetsimregarena.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "scaffold/core/memory/memcategories.h"

/**
  \brief Activates an arena: takes a reference on it and asks both threads to register it.
  \param assetID   The arena.
  \param callback  Told once both threads have registered it.
*/
// 0x82899198
#line 19
void cSimPresAssetLoader::AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UpLoadedCount(assetID);

    cSimPresAssetLoaderArenaRegRequestCallback *bothCallback = new (kMemCategory_Asset, "cSimPresAssetLoaderArenaRegRequestCallback", EA::Allocator::MEM_PERM) cSimPresAssetLoaderArenaRegRequestCallback(callback);

    cMsgAssetSimRegArena smsg(assetID);
    cMsgAssetSimCallback scmsg(assetID, bothCallback);
Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(smsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(scmsg);

    cMsgAssetPresRegArena pmsg(assetID);
    cMsgAssetPresCallback pcmsg(assetID, bothCallback);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pcmsg);
}

/**
  \brief Deactivates an arena: asks both threads to deregister it; the callback releases the reference.
  \param assetID   The arena.
  \param callback  Told once both threads have deregistered it.
*/
// 0x82899418
#line 36
void cSimPresAssetLoader::AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    cSimPresAssetLoaderArenaDRegRequestCallback *bothCallback = new (kMemCategory_Asset, "cSimPresAssetLoaderArenaDRegRequestCallback", EA::Allocator::MEM_PERM) cSimPresAssetLoaderArenaDRegRequestCallback(callback);

    cMsgAssetSimDRegArena smsg(assetID);
    cMsgAssetSimCallback scmsg(assetID, bothCallback);
Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(smsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(scmsg);

    cMsgAssetPresDRegArena pmsg(assetID);
    cMsgAssetPresCallback pcmsg(assetID, bothCallback);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pcmsg);
}

/// One thread has registered the arena; the last one tells the original callback and deletes this.
// 0x82889700
#line 51
void cSimPresAssetLoaderArenaRegRequestCallback::OnComplete(assman::cAssetID assetID)
{
    --mRemainingCallbacks;

    if (mRemainingCallbacks <= 0)
    {
        mCallback->OnComplete(assetID);
        delete this;
    }
}

/// One thread has deregistered the arena; the last one queues it for garbage collection, drops the reference
/// AssetAct took, tells the original callback and deletes this.
// 0x82890DA0
#line 62
void cSimPresAssetLoaderArenaDRegRequestCallback::OnComplete(assman::cAssetID assetID)
{
    --mRemainingCallbacks;

    if (mRemainingCallbacks <= 0)
    {
        SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GarbageCollectAsset(assetID);
        SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().DownLoadedCount(assetID);

        mCallback->OnComplete(assetID);
        delete this;
    }
}
