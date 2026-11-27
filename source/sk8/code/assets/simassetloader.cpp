// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cSimAssetLoader: activates the arenas the simulation thread uses, by message to that thread.
#include "simassetloader.h"

#include "gameassetmanager.h"
#include "generated/eventsys/messages/cmsgassetsimcallback.h"
#include "generated/eventsys/messages/cmsgassetsimdregarena.h"
#include "generated/eventsys/messages/cmsgassetsimregarena.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/sk8appman.h"

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;

/**
  \brief Registers an arena with the simulation thread; its callback runs once the thread has done so.
  \param assetID   The arena.
  \param callback  Told when the arena is registered.
*/
// 0x82899740
#line 15
void cSimAssetLoader::AssetAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    cSimAssetLoaderArenaRegRequestCallback *regCallback = new (kMemCategory_Asset, "cSimAssetLoaderArenaRegRequestCallback", EA::Allocator::MEM_PERM) cSimAssetLoaderArenaRegRequestCallback(this, callback);

    GameAssetManagerSingleton::Get().UpLoadedCount(assetID);

    cMsgAssetSimRegArena pmsg(assetID);
    cMsgAssetSimCallback cmsg(assetID, regCallback);

    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(cmsg);
}

/**
  \brief Deregisters an arena from the simulation thread; its callback releases the arena once the
         thread has done so.
  \param assetID   The arena.
  \param callback  Told when the arena is deregistered.
*/
// 0x828998E0
#line 28
void cSimAssetLoader::AssetDAct(assman::cAssetID assetID, assman::cAssetRequestCallback *callback)
{
    cSimAssetLoaderArenaDRegRequestCallback *dregCallback = new (kMemCategory_Asset, "cSimAssetLoaderArenaDRegRequestCallback", EA::Allocator::MEM_PERM) cSimAssetLoaderArenaDRegRequestCallback(this, callback);

    cMsgAssetSimDRegArena pmsg(assetID);
    cMsgAssetSimCallback cmsg(assetID, dregCallback);

    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(pmsg);
    Sk8::SK8App->GetSimThreadBroadcaster().SendMsg(cmsg);
}

/// The arena is registered: tell the original callback; called once, so it deletes itself.
// 0x82880488
#line 39
void cSimAssetLoaderArenaRegRequestCallback::OnComplete(assman::cAssetID assetID)
{
    mCallback->OnComplete(assetID);
    delete this;
}

/// The arena is deregistered: release it, tell the original callback, and delete itself.
// 0x82890FC0
#line 45
void cSimAssetLoaderArenaDRegRequestCallback::OnComplete(assman::cAssetID assetID)
{
    GameAssetManagerSingleton::Get().GarbageCollectAsset(assetID);
    GameAssetManagerSingleton::Get().DownLoadedCount(assetID);

    mCallback->OnComplete(assetID);
    delete this;
}
