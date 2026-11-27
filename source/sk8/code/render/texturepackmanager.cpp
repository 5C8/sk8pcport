// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cTexturePackManager: the global, particle and pre-game texture packs and the packs loaded on request.
#include "texturepackmanager.h"

#include "scaffold/singletons/thexallocator.h"

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84471D44
template <>
const char *SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> >::sName = "Sk8::TheTexturePackManager";

/// Asset requests of the loader, and the texture packs the id list has room for at first.
enum { kTexturePackRequests = 16 };

/**
  \brief A texture pack manager with no packs loaded.
*/
// 0x82F3D8B8
cTexturePackManager::cTexturePackManager()
    : cPresAssetLoader(kTexturePackRequests)
{
    mFileAssetID.reserve(kTexturePackRequests);
}

/**
  \brief Loads the texture that stands in for missing ones.
*/
// 0x82F0D5F8
void cTexturePackManager::LoadPreGameTextures()
{
    mFileAssetIDMutex.Lock();
    LoadArenaAsset("data\\content/textures/missingtexture" ASSMANEX_ARENA_EXT, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_GTexPack), NULL);
    mFileAssetIDMutex.Unlock();
}

/**
  \brief Loads the global textures and the particle textures (whose callback initializes the particle
         definitions).
*/
// 0x82F0D6B0
void cTexturePackManager::LoadTextures()
{
    mFileAssetIDMutex.Lock();
    LoadArenaAsset("data\\content/textures/globaltextures" ASSMANEX_ARENA_EXT, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_GTexPack), NULL);
    LoadArenaAsset("data\\content/textures/particletextures" ASSMANEX_ARENA_EXT, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_Particles), &mParticleAssetsCallback);
    mFileAssetIDMutex.Unlock();
}

/**
  \brief Loads a texture pack.
  \param filename  The pack's file.
  \return          Its asset id.
*/
// 0x82F0D7D8
assman::cAssetID cTexturePackManager::LoadTexturePack(const char *filename)
{
    mFileAssetIDMutex.Lock();
    assman::cAssetID assetID = LoadArenaAsset(filename, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_GTexPack), NULL);
    mFileAssetIDMutex.Unlock();
    return assetID;
}

/**
  \brief Unloads a texture pack, if it is loaded.
  \param assetID  The pack's asset id.
*/
// 0x82EFB4A0
void cTexturePackManager::UnloadTexturePack(assman::cAssetID assetID)
{
    mFileAssetIDMutex.Lock();
    for (FileAssetIDVector::iterator it = mFileAssetID.begin(); it != mFileAssetID.end(); ++it)
    {
        if (*it == assetID)
        {
            UnloadArenaAsset(assetID, NULL);
            break;
        }
    }
    mFileAssetIDMutex.Unlock();
}

/**
  \brief Whether a texture pack is loaded.
  \param assetID  The pack's asset id.
  \return         Whether it is in the list of loaded packs.
*/
// 0x82EFB560
bool cTexturePackManager::IsTexturePackLoaded(assman::cAssetID assetID)
{
    mFileAssetIDMutex.Lock();
    for (FileAssetIDVector::iterator it = mFileAssetID.begin(); it != mFileAssetID.end(); ++it)
    {
        if (*it == assetID)
        {
            mFileAssetIDMutex.Unlock();
            return true;
        }
    }
    mFileAssetIDMutex.Unlock();
    return false;
}

/**
  \brief Unloads every loaded texture pack (they leave the list as AssetRemoved reports them).
*/
// 0x82EFB610
void cTexturePackManager::UnloadTextures()
{
    mFileAssetIDMutex.Lock();
    for (FileAssetIDVector::iterator it = mFileAssetID.begin(); it != mFileAssetID.end(); ++it)
    {
        UnloadArenaAsset(*it, NULL);
    }
    mFileAssetIDMutex.Unlock();
}

/**
  \brief A pack finished loading: adds it to the list of loaded packs.
  \param assetID  The pack's asset id.
*/
// 0x82F38F60
void cTexturePackManager::AssetAdded(assman::cAssetID assetID)
{
    mFileAssetIDMutex.Lock();
    mFileAssetID.push_back(assetID);
    mFileAssetIDMutex.Unlock();
}

/**
  \brief A pack was unloaded: removes it from the list of loaded packs.
  \param assetID  The pack's asset id.
*/
// 0x82F35E40
void cTexturePackManager::AssetRemoved(assman::cAssetID assetID)
{
    mFileAssetIDMutex.Lock();
    for (FileAssetIDVector::iterator it = mFileAssetID.begin(); it != mFileAssetID.end(); ++it)
    {
        if (*it == assetID)
        {
            mFileAssetID.erase(it);
            break;
        }
    }
    mFileAssetIDMutex.Unlock();
}
