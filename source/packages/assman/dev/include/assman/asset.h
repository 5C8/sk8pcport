// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAsset: a loaded asset as the asset registry keeps it (ID, type and processed data).

#ifndef ASSMAN_ASSET_H
#define ASSMAN_ASSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assetid.h"
#include "assettype.h"

namespace assman {

/// A loaded asset: its ID, its type and the object the type's process callback made from the
/// loaded data (AssetObject<T> gives it as a T).
class cAsset
{
    cAssetID mAssetID;
    cAssetType mAssetType;
    void *mAssetData;

public:
    cAsset(cAssetID assetID, cAssetType assetType, void *assetData);

    ~cAsset();

    // 0x8287F210
    cAssetID AssetID() const
    {
        return mAssetID;
    }

    // 0x8287F220
    cAssetType AssetType() const
    {
        return mAssetType;
    }

    // 0x827EC1F8
    void *AssetDataPtr() const
    {
        return mAssetData;
    }

    // 0x827FC288: Sk8::AIPath::AIPathData
    // 0x827FD040: pegasus::tAIPathData
    // 0x827FD2E8: Schema::CharacterSchema
    // 0x82882E68: cArena
    // 0x82884070: sTga
    // 0x828850E0: cCollection
    // 0x82885128: tGameTextureAsset
    // 0x829B62E0: const pegasus::tLocationDescData
    // 0x82AD0480: pegasus::tRAINData
    // 0x82AD0490: pegasus::tWayPointData
    // 0x82B541D8: pegasus::tInstance
    // 0x82B83308: pegasus::tNavMeshData
    // 0x82CCA790: pegasus::tMassiveData
    // 0x82D4A090: pegasus::tSplineData
    // 0x82E4A5F0: pegasus::tRMaterialData
    // 0x82E4AC98: pegasus::tDepthMapCPUData
    // 0x82FC3178: pegasus::tTriggerInstance
    // 0x830A5788: pegasus::tWorldPainterLayerData
    // 0x8384BF40: JPEG::tImageData
    // 0x839593A8: Materials::tBinaryShaderDefinition
    // 0x83959ED0: cEffectHandle
    // 0x8395A2D8: cDepthStencilStateHandle
    // 0x8395A330: cBlendStateHandle
    // 0x8395A388: cRasterizerStateHandle
    // 0x8395A3E0: cSamplerStateHandle
    template <typename T>
    T *AssetObject()
    {
        return static_cast<T *>(mAssetData);
    }
};

} // namespace assman

#endif // ASSMAN_ASSET_H
