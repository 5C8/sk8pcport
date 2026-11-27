// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPresAssetLoader: activates the arenas the presentation thread uses, by message to that thread.
#include "presassetloader.h"

#include "gameassetmanager.h"
#include "generated/eventsys/messages/cmsgassetprescallback.h"
#include "generated/eventsys/messages/cmsgassetpresdregarena.h"
#include "generated/eventsys/messages/cmsgassetpresregarena.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;

/**
  \brief Registers an arena with the presentation thread; its callback runs once the thread has done so.
  \param assetID   The arena.
  \param callback  Told when the arena is registered.
*/
// 0x82899740
#line 15
void cPresAssetLoader::AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    cPresAssetLoaderArenaRegRequestCallback *regCallback = new (kMemCategory_Asset, "cPresAssetLoaderArenaRegRequestCallback", EA::Allocator::MEM_PERM) cPresAssetLoaderArenaRegRequestCallback(this, callback);

    GameAssetManagerSingleton::Get().UpLoadedCount(assetID);

    cMsgAssetPresRegArena pmsg(assetID);
    cMsgAssetPresCallback cmsg(assetID, regCallback);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(cmsg);
}

/**
  \brief Deregisters an arena from the presentation thread; its callback releases the arena once the
         thread has done so.
  \param assetID   The arena.
  \param callback  Told when the arena is deregistered.
*/
// 0x828998E0
#line 27
void cPresAssetLoader::AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    cPresAssetLoaderArenaDRegRequestCallback *dregCallback = new (kMemCategory_Asset, "cPresAssetLoaderArenaDRegRequestCallback", EA::Allocator::MEM_PERM) cPresAssetLoaderArenaDRegRequestCallback(this, callback);

    cMsgAssetPresDRegArena pmsg(assetID);
    cMsgAssetPresCallback cmsg(assetID, dregCallback);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(cmsg);
}

/// The arena is registered: tell the original callback; called once, so it deletes itself.
// 0x82880488
#line 37
void cPresAssetLoaderArenaRegRequestCallback::OnComplete(assman::cAssetID assetID)
{
    mCallback->OnComplete(assetID);
    delete this;
}

/// The arena is deregistered: release it, tell the original callback, and delete itself.
// 0x82890FC0
#line 43
void cPresAssetLoaderArenaDRegRequestCallback::OnComplete(assman::cAssetID assetID)
{
    GameAssetManagerSingleton::Get().GarbageCollectAsset(assetID);
    GameAssetManagerSingleton::Get().DownLoadedCount(assetID);

    mCallback->OnComplete(assetID);
    delete this;
}
