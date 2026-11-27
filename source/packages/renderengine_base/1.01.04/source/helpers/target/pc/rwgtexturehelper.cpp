// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::TextureHelper and PixelBufferHelper, PC target (twin of target/xbox2/rwgtexturehelper.cpp):
/// copying linear pixel data into and out of a texture level (PC textures are never tiled, design 1.3:
/// plain row copies through Lock, which also queues the re-upload), and reading a pixel buffer back by
/// resolving it into a temporary renderable texture and reading that back from the GPU.

#include "rwgtexturehelper.h"

#include "renderengine/memorymanagement.h"
#include "renderengine/texturehelper.h"
#include "rw/core/resource/resourceallocator.h"

#include "../../../core/target/pc/rwgpcinternal.h"
#include "re_pc_texture.h"

#include <string.h>

namespace renderengine {

namespace {

/// Bytes per row of blocks and rows of blocks of a level of a texture.
void LevelRows(const Texture &texture, unsigned int width, unsigned int height, unsigned int *rowBytes, unsigned int *rowCount)
{
    uint32_t bytes = 0;
    uint32_t count = 0;
    pc::DxgiRowInfo(RePcTextureDxgi(&texture), width, height, &bytes, &count);
    *rowBytes = bytes;
    *rowCount = count;
}

/// Copies rows between a linear buffer (tight rows) and a locked level.
void CopyRows(unsigned char *dest, unsigned int destPitch, const unsigned char *source, unsigned int sourcePitch,
              unsigned int rowBytes, unsigned int rowCount)
{
    if (destPitch == rowBytes && sourcePitch == rowBytes)
    {
        memcpy(dest, source, rowBytes * rowCount);
        return;
    }
    for (unsigned int row = 0; row < rowCount; ++row)
    {
        memcpy(dest + row * destPitch, source + row * sourcePitch, rowBytes);
    }
}

} // namespace

/**
  \brief The size of one mip level of the texture in linear layout.
  \param mipLevel  The mip level.
  \return          Its size in bytes (rows of blocks x bytes per row x depth).
*/
unsigned int TextureHelper::GetLinearBufferSize(unsigned int mipLevel) const
{
    unsigned int w = GetWidth() >> mipLevel;
    unsigned int h = GetHeight() >> mipLevel;
    unsigned int d = GetDepth() >> mipLevel;
    unsigned int rowBytes;
    unsigned int rowCount;
    LevelRows(*this, w != 0 ? w : 1, h != 0 ? h : 1, &rowBytes, &rowCount);
    return rowBytes * rowCount * (d != 0 ? d : 1);
}

/**
  \brief Copies linear pixel data into one mip level of one face or array slice.
  \param pixelData         The linear pixel data (rows of pixels, or of blocks for compressed formats).
  \param faceOrArrayIndex  The cube face or array slice.
  \param mipLevel          The mip level.
  \return                  False when the level could not be locked.
*/
bool TextureHelper::Fill(const void *pixelData, unsigned int faceOrArrayIndex, unsigned int mipLevel)
{
#line 85
    rwASSERT(pixelData != NULL);

    Texture::Locked textureLock;
    if (!Lock(LOCK_WRITE, mipLevel, faceOrArrayIndex, textureLock))
    {
        return false;
    }

    unsigned int rowBytes;
    unsigned int rowCount;
    LevelRows(*this, textureLock.width, textureLock.height, &rowBytes, &rowCount);

    const unsigned char *source = static_cast<const unsigned char *>(pixelData);
    unsigned char *dest = static_cast<unsigned char *>(textureLock.pixelData);
    const unsigned int slices = GetType() == TYPE_3D ? textureLock.volumeDepth : 1;
    for (unsigned int slice = 0; slice < slices; ++slice)
    {
        CopyRows(dest + slice * textureLock.sliceStride, textureLock.stride, source + slice * rowBytes * rowCount, rowBytes,
                 rowBytes, rowCount);
    }

    Unlock(textureLock);
    return true;
}

/**
  \brief Copies one mip level of one face or array slice out into linear pixel data.
  \param pixelData         Receives the linear pixel data.
  \param faceOrArrayIndex  The cube face or array slice.
  \param mipLevel          The mip level.
  \return                  False when the level could not be locked.
*/
bool TextureHelper::Extract(void *pixelData, unsigned int /*formal*/, unsigned int faceOrArrayIndex, unsigned int mipLevel)
{
#line 330
    rwASSERT(pixelData != NULL);

    Texture::Locked textureLock;
    if (!Lock(LOCK_READ, mipLevel, faceOrArrayIndex, textureLock))
    {
        return false;
    }

    unsigned int rowBytes;
    unsigned int rowCount;
    LevelRows(*this, textureLock.width, textureLock.height, &rowBytes, &rowCount);

    unsigned char *dest = static_cast<unsigned char *>(pixelData);
    const unsigned char *source = static_cast<const unsigned char *>(textureLock.pixelData);
    const unsigned int slices = GetType() == TYPE_3D ? textureLock.volumeDepth : 1;
    for (unsigned int slice = 0; slice < slices; ++slice)
    {
        CopyRows(dest + slice * rowBytes * rowCount, rowBytes, source + slice * textureLock.sliceStride, textureLock.stride,
                 rowBytes, rowCount);
    }

    Unlock(textureLock);
    return true;
}

/**
  \brief The size of the pixel buffer's pixels in linear layout.
*/
unsigned int PixelBufferHelper::GetLinearBufferSize() const
{
    uint32_t rowBytes = 0;
    uint32_t rowCount = 0;
    pc::DxgiRowInfo(dxgiFormat, width, height, &rowBytes, &rowCount);
    return rowBytes * rowCount;
}

/**
  \brief Reads the pixel buffer back as linear data: resolves it into a temporary renderable 2D texture (the
  EDRAM formats into their 16-bit-per-channel texture formats, the others into their own format) and
  extracts that texture's top level (a GPU read-back; blocks on the GPU).
  \param pixelData  Receives the pixel data.
  \param size       The size of pixelData in bytes (asserted to be enough).
  \return           True.
*/
bool PixelBufferHelper::Extract(void *pixelData, unsigned int size)
{
#line 793
    rwASSERTM(size >= GetLinearBufferSize(), ("%d bytes are not enough to hold the contents of the pixel buffer", size));

    PixelFormat format;
    if (pixelFormat == PIXELFORMAT_A2B10G10R10F_EDRAM || pixelFormat == PIXELFORMAT_A16B16G16R16_EDRAM)
    {
        format = PIXELFORMAT_A16B16G16R16F;
    }
    else if (pixelFormat == PIXELFORMAT_G16R16_EDRAM)
    {
        format = PIXELFORMAT_G16R16;
    }
    else
    {
        format = static_cast<PixelFormat>(pixelFormat);
    }

    Texture::Parameters texParams;
    texParams.SetType(Texture::TYPE_2D);
    texParams.SetFlags(Texture::FLAG_RENDERABLE);
    texParams.SetWidth(width);
    texParams.SetHeight(height);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);
    texParams.SetFormat(format);

    rw::ResourceDescriptor resDesc = Texture::GetResourceDescriptor(texParams);
    rw::Resource texResource = GetRenderEngineAllocator()->Allocate(resDesc);
    TextureHelper *texture = static_cast<TextureHelper *>(Texture::Initialize(texResource, texParams));

    Xbox2ResolveTo(texture, 0, 0, 0, 0, 0, NULL, 1.0f, 0);
    texture->Extract(pixelData, size, 0, 0);
    texture->Release();
    GetRenderEngineAllocator()->Free(texResource);
    return true;
}

} // namespace renderengine
