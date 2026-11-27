// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TextureMan: resolves the texture names of pegasus materials to assets, with a stand-in texture
/// for missing ones.

#ifndef RENDER_MATERIALS_TEXTUREMAN_H
#define RENDER_MATERIALS_TEXTUREMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "xcore/impl/assert.h"

#include <string.h>

namespace assman {

class cAssetRegistry;

} // namespace assman

namespace pegasus {

struct tRMaterialData;

} // namespace pegasus

/// The game's texture manager (a base of GraphicsMan): binds the textures of pegasus materials
/// through the asset registry; a texture that is not there is replaced by the missing texture.
class TextureMan
{
    assman::cAssetRegistry *mAssetRegistry;
    char mMissingTextureName[256];
    assman::cAssetID mMissingTextureAssetID;

public:
    /**
      \brief Keeps the asset registry and the name of the missing texture (not empty) and its asset id.
    */
    // 0x82EDE038
    TextureMan(assman::cAssetRegistry *assetRegistry, const char *missingTextureName)
        : mAssetRegistry(assetRegistry)
#line 22
    {
        XCORE_ASSERT(strlen(missingTextureName));
        strcpy(mMissingTextureName, missingTextureName);
        mMissingTextureAssetID = assman::cAssetID(mMissingTextureName);
    }

    void ResolveTexturesToMaterial(const char *, pegasus::tRMaterialData *);

    void AddMaterial(pegasus::tRMaterialData *matData);

    void RemMaterial(pegasus::tRMaterialData *matData);
#line 33
    assman::cAssetID GetMissingTexture() const { return mMissingTextureAssetID; } // 0x82E3B8B8
};

#endif // RENDER_MATERIALS_TEXTUREMAN_H
