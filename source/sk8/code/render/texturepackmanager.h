// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cTexturePackManager: loads and unloads the texture packs (and the particle assets) through the
/// presentation asset loader.

#ifndef RENDER_TEXTUREPACKMANAGER_H
#define RENDER_TEXTUREPACKMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assets/presassetloader.h"
#include "presentation/presentation.h"

/// Asset request callback of the particle assets: initializes the particle definitions once they
/// are loaded.
class cParticleAssetsLoaded : public assman::cAssetRequestCallback
{
    volatile bool mComplete;

public:
    // 0x82EE8848
    cParticleAssetsLoaded()
    : mComplete(false)
    {
    }

    bool IsDone() const;

private:
    // 0x82EE8868
    virtual void OnComplete(assman::cAssetID assetID)
    {
        Sk8::Presentation::Get()->GetParticlePresentation().InitParticleDefinitions();
        mComplete = true;
    }
};

/// Loads and unloads texture packs; keeps the asset ids of the loaded packs.
class cTexturePackManager : public cPresAssetLoader
{
    typedef eastl::vector<assman::cAssetID,eastl::allocator> FileAssetIDVector;
protected:
    cParticleAssetsLoaded mParticleAssetsCallback;
public:
    static const int kMaxTexurePacks = 16;   // storage 0x820FB3F4, emitted in main_lib.obj like the in-class EASTL constants around it
    eastl::vector<assman::cAssetID,eastl::allocator> mFileAssetID;
    EA::Thread::Mutex mFileAssetIDMutex;

    cTexturePackManager();

    // 0x82F3D988
    virtual ~cTexturePackManager()
    {
    }

    void LoadPreGameTextures();

    void LoadTextures();

    void UnloadTextures();

    assman::cAssetID LoadTexturePack(const char *filename);

    bool IsTexturePackLoaded(assman::cAssetID assetID);

    void UnloadTexturePack(assman::cAssetID assetID);

protected:
    virtual void AssetAdded(assman::cAssetID assetID);

    virtual void AssetRemoved(assman::cAssetID assetID);
};

#endif // RENDER_TEXTUREPACKMANAGER_H
