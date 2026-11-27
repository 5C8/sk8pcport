// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::TextureHelper: copies linear pixel data into and out of a Texture level.

#ifndef RENDERENGINE_TEXTUREHELPER_H
#define RENDERENGINE_TEXTUREHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/texture.h"

namespace renderengine {

/// Texture with linear buffer access (52 bytes, the size of Texture; no members of its own): GetLinearBufferSize
/// is the size of one mip level in bytes (XGGetTextureDesc), Fill and Extract copy a linear pixel buffer into and
/// out of one mip level of one face or array slice: tiled formats go through XGTileTextureLevel,
/// XGTileVolumeTextureLevel and XGUntileTextureLevel, linear ones through memcpy.
class TextureHelper : public Texture
{
public:
    unsigned int GetLinearBufferSize(unsigned int mipLevel) const;

    bool Fill(const void *pixelData, unsigned int faceOrArrayIndex, unsigned int mipLevel);

    bool Extract(void *pixelData, unsigned int formal, unsigned int faceOrArrayIndex, unsigned int mipLevel);
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTUREHELPER_H
