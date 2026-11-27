// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::TextureHelper and PixelBufferHelper (Xbox 360): copying linear pixel data into and out
/// of a texture level (tiled formats through the XG tiling functions, linear ones row by row or in one
/// block), and reading a pixel buffer back by resolving it into a temporary texture.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "rwgtexturehelper.h"

#include "renderengine/memorymanagement.h"
#include "renderengine/texturehelper.h"
#include "rw/core/resource/resourceallocator.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <string.h>
#include <windef.h>
#include <xgraphics.h>

namespace renderengine {

/**
  \brief The size of one mip level of the texture in linear layout.
  \param mipLevel  The mip level.
  \return          Its size in bytes (blocks wide x high x deep x bytes per block).
*/
// 0x83409AA0
unsigned int TextureHelper::GetLinearBufferSize(unsigned int mipLevel) const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(const_cast<TextureHelper *>(this), mipLevel, &desc);
    return desc.WidthInBlocks * desc.HeightInBlocks * desc.DepthInBlocks * desc.BytesPerBlock;
}

/**
  \brief Copies linear pixel data into one mip level of one face or array slice: tiled textures through
         XGTileTextureLevel or XGTileVolumeTextureLevel, linear ones with memcpy (in one block where the
         pitches match, else row by row).
  \param pixelData         The linear pixel data (rows of pixels, or of blocks for compressed formats).
  \param faceOrArrayIndex  The cube face or array slice.
  \param mipLevel          The mip level.
  \return                  False when the level could not be locked.
*/
// 0x83409AE0
bool TextureHelper::Fill(const void *pixelData, unsigned int faceOrArrayIndex, unsigned int mipLevel)
{
#line 85
    rwASSERT(pixelData != NULL);

    Texture::Locked textureLock;
    D3DBOX box;
    RECT rect;
    unsigned int blockWidth;
    unsigned int blockHeight;

    if (Lock(LOCK_WRITE, mipLevel, faceOrArrayIndex, textureLock))
    {
        const Texture::Type type = GetType();
        const PixelFormat format = GetFormat();
        const DWORD gpuFormat = XGGetGpuFormat(static_cast<D3DFORMAT>(format));

        DWORD tileFlags = 0;
        if (!XGIsPackedTexture(this))
        {
            tileFlags = XGTILE_NONPACKED;
        }
        if (XGIsBorderTexture(this))
        {
            tileFlags |= XGTILE_BORDER;
        }

        if (XGIsCompressedFormat(static_cast<D3DFORMAT>(format)))
        {
            // The rows of a compressed level are rows of blocks.
            XGGetBlockDimensions(gpuFormat, &blockWidth, &blockHeight);

            rect.left = 0;
            rect.right = (textureLock.width > blockWidth) ? (textureLock.width + blockWidth - 1) / blockWidth : 1;
            rect.top = 0;
            rect.bottom = (textureLock.height > blockHeight) ? (textureLock.height + blockHeight - 1) / blockHeight : 1;

            const unsigned int rowPitch = (XGBitsPerPixelFromGpuFormat(gpuFormat) * blockWidth * blockHeight / 8) * rect.right;

            if ((format & D3DFORMAT_TILED_MASK) == 0)
            {
                if (type == TYPE_3D)
                {
                    // As shipped, a slice of a compressed volume is taken as height rows of blocks.
                    const unsigned int sliceSize = textureLock.height * rowPitch;

                    if (rowPitch != textureLock.stride || sliceSize != textureLock.sliceStride)
                    {
                        const unsigned char *source = static_cast<const unsigned char *>(pixelData);
                        unsigned char *destSlice = static_cast<unsigned char *>(textureLock.pixelData);
                        unsigned int numSlices = textureLock.volumeDepth;
                        do
                        {
                            unsigned char *destRow = destSlice;
                            unsigned int numRows = textureLock.height;
                            do
                            {
                                memcpy(destRow, source, rowPitch);
                                source += rowPitch;
                                destRow += textureLock.stride;
                            }
                            while (--numRows != 0);

                            destSlice += textureLock.sliceStride;
                        }
                        while (--numSlices != 0);
                    }
                    else
                    {
                        memcpy(textureLock.pixelData, pixelData, textureLock.volumeDepth * sliceSize);
                    }
                }
                else if (rowPitch != textureLock.stride)
                {
                    const unsigned char *source = static_cast<const unsigned char *>(pixelData);
                    unsigned char *destRow = static_cast<unsigned char *>(textureLock.pixelData);
                    unsigned int numRows = rect.bottom;
                    do
                    {
                        memcpy(destRow, source, rowPitch);
                        source += rowPitch;
                        destRow += textureLock.stride;
                    }
                    while (--numRows != 0);
                }
                else
                {
                    memcpy(textureLock.pixelData, pixelData, textureLock.stride * rect.bottom);
                }
            }
            else if (type == TYPE_3D)
            {
                box.Left = 0;
                box.Top = 0;
                box.Right = textureLock.width;
                box.Bottom = textureLock.height;
                box.Front = 0;
                box.Back = textureLock.volumeDepth;

                const unsigned int slicePitch = (textureLock.height + blockHeight - 1) / blockHeight * rowPitch;

                XGTileVolumeTextureLevel(GetWidth(), GetHeight(), GetDepth(), mipLevel, gpuFormat, tileFlags,
                                         textureLock.pixelData, NULL, pixelData, rowPitch, slicePitch, &box);
            }
            else
            {
                XGTileTextureLevel(GetWidth(), GetHeight(), mipLevel, gpuFormat, tileFlags, textureLock.pixelData,
                                   NULL, pixelData, rowPitch, NULL);
            }
        }
        else
        {
            const unsigned int rowPitch = XGBitsPerPixelFromGpuFormat(gpuFormat) / 8 * textureLock.width;

            if ((format & D3DFORMAT_TILED_MASK) == 0)
            {
                if (type == TYPE_3D)
                {
                    const unsigned int sliceSize = textureLock.height * rowPitch;

                    if (rowPitch != textureLock.stride || sliceSize != textureLock.sliceStride)
                    {
                        const unsigned char *source = static_cast<const unsigned char *>(pixelData);
                        unsigned char *destSlice = static_cast<unsigned char *>(textureLock.pixelData);
                        unsigned int numSlices = textureLock.volumeDepth;
                        do
                        {
                            unsigned char *destRow = destSlice;
                            unsigned int numRows = textureLock.height;
                            do
                            {
                                memcpy(destRow, source, rowPitch);
                                source += rowPitch;
                                destRow += textureLock.stride;
                            }
                            while (--numRows != 0);

                            destSlice += textureLock.sliceStride;
                        }
                        while (--numSlices != 0);
                    }
                    else
                    {
                        memcpy(textureLock.pixelData, pixelData, textureLock.volumeDepth * sliceSize);
                    }
                }
                else if (rowPitch != textureLock.stride)
                {
                    const unsigned char *source = static_cast<const unsigned char *>(pixelData);
                    unsigned char *destRow = static_cast<unsigned char *>(textureLock.pixelData);
                    unsigned int numRows = textureLock.height;
                    do
                    {
                        memcpy(destRow, source, rowPitch);
                        source += rowPitch;
                        destRow += textureLock.stride;
                    }
                    while (--numRows != 0);
                }
                else
                {
                    memcpy(textureLock.pixelData, pixelData, textureLock.height * textureLock.stride);
                }
            }
            else
            {
                const unsigned int width = textureLock.width;
                const unsigned int height = textureLock.height;

                if (type == TYPE_3D)
                {
                    box.Left = 0;
                    box.Top = 0;
                    box.Front = 0;
                    box.Right = width;
                    box.Back = textureLock.volumeDepth;
                    box.Bottom = height;

                    XGTileVolumeTextureLevel(GetWidth(), GetHeight(), GetDepth(), mipLevel, gpuFormat, tileFlags,
                                             textureLock.pixelData, NULL, pixelData, rowPitch,
                                             height * rowPitch, &box);
                }
                else
                {
                    rect.left = 0;
                    rect.top = 0;
                    rect.right = width;
                    rect.bottom = height;

                    XGTileTextureLevel(GetWidth(), GetHeight(), mipLevel, gpuFormat, tileFlags, textureLock.pixelData,
                                       NULL, pixelData, rowPitch, &rect);
                }
            }
        }

        Unlock(textureLock);

        return true;
    }

    return false;
}

/**
  \brief Copies one mip level of one face or array slice out as linear pixel data: tiled textures
         through XGUntileTextureLevel, linear ones with memcpy (in one block where the pitches match,
         else row by row).
  \param pixelData         Receives the linear pixel data (rows of pixels, or of blocks for compressed
                           formats).
  \param formal            Unused (PixelBufferHelper::Extract passes the size of pixelData).
  \param faceOrArrayIndex  The cube face or array slice.
  \param mipLevel          The mip level.
  \return                  False when the level could not be locked.
*/
// 0x8340A1B0
bool TextureHelper::Extract(void *pixelData, unsigned int /*formal*/, unsigned int faceOrArrayIndex, unsigned int mipLevel)
{
#line 547
    rwASSERT(pixelData != NULL);

    const unsigned int width = GetWidth();
    const unsigned int height = GetHeight();

    Texture::Locked textureLock;
    unsigned int blockWidth;
    unsigned int blockHeight;

    if (Lock(LOCK_READ, mipLevel, faceOrArrayIndex, textureLock))
    {
        DWORD tileFlags = 0;
        if (!XGIsPackedTexture(this))
        {
            tileFlags = XGTILE_NONPACKED;
        }
        if (XGIsBorderTexture(this))
        {
            tileFlags |= XGTILE_BORDER;
        }

        const PixelFormat format = GetFormat();
        const DWORD gpuFormat = XGGetGpuFormat(static_cast<D3DFORMAT>(format));

        if (XGIsCompressedFormat(static_cast<D3DFORMAT>(format)))
        {
            // The rows of a compressed level are rows of blocks.
            XGGetBlockDimensions(gpuFormat, &blockWidth, &blockHeight);

            const unsigned int numBlocksWide = (textureLock.width > blockWidth) ? (textureLock.width + blockWidth - 1) / blockWidth : 1;
            unsigned int numBlocksHigh = (textureLock.height > blockHeight) ? (textureLock.height + blockHeight - 1) / blockHeight : 1;
            const unsigned int rowPitch = (XGBitsPerPixelFromGpuFormat(gpuFormat) * blockWidth * blockHeight / 8) * numBlocksWide;

            if ((format & D3DFORMAT_TILED_MASK) == 0)
            {
                if (rowPitch != textureLock.stride)
                {
                    // As shipped, the texture rows advance by rowPitch and the linear rows by the texture's
                    // stride.
                    unsigned char *dest = static_cast<unsigned char *>(pixelData);
                    const unsigned char *sourceRow = static_cast<const unsigned char *>(textureLock.pixelData);
                    do
                    {
                        memcpy(dest, sourceRow, rowPitch);
                        sourceRow += rowPitch;
                        dest += textureLock.stride;
                    }
                    while (--numBlocksHigh != 0);
                }
                else
                {
                    memcpy(pixelData, textureLock.pixelData, textureLock.stride * numBlocksHigh);
                }
            }
            else
            {
                XGUntileTextureLevel(width, height, mipLevel, gpuFormat, tileFlags, pixelData, rowPitch, NULL,
                                     textureLock.pixelData, NULL);
            }
        }
        else
        {
            const unsigned int rowPitch = XGBitsPerPixelFromGpuFormat(gpuFormat) / 8 * textureLock.width;

            if ((format & D3DFORMAT_TILED_MASK) == 0)
            {
                if (rowPitch != textureLock.stride)
                {
                    // As shipped, the texture rows advance by rowPitch and the linear rows by the texture's
                    // stride.
                    unsigned char *dest = static_cast<unsigned char *>(pixelData);
                    const unsigned char *sourceRow = static_cast<const unsigned char *>(textureLock.pixelData);
                    unsigned int numRows = textureLock.height;
                    do
                    {
                        memcpy(dest, sourceRow, rowPitch);
                        sourceRow += rowPitch;
                        dest += textureLock.stride;
                    }
                    while (--numRows != 0);
                }
                else
                {
                    memcpy(pixelData, textureLock.pixelData, textureLock.height * textureLock.stride);
                }
            }
            else
            {
                XGUntileTextureLevel(width, height, mipLevel, gpuFormat, tileFlags, pixelData, rowPitch, NULL,
                                     textureLock.pixelData, NULL);
            }
        }

        Unlock(textureLock);

        return true;
    }

    return false;
}

/**
  \brief The size of the pixel buffer's data in linear layout.
  \return  Its size in bytes (blocks wide x high x deep x bytes per block).
*/
// 0x8340A5C0
unsigned int PixelBufferHelper::GetLinearBufferSize() const
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(reinterpret_cast<D3DBaseTexture *>(const_cast<PixelBufferHelper *>(this)), 0, &desc);
    return desc.WidthInBlocks * desc.HeightInBlocks * desc.DepthInBlocks * desc.BytesPerBlock;
}

/**
  \brief Reads the pixel buffer back as linear data: resolves it into a temporary 2D texture (the EDRAM
         formats into their 16-bit-per-channel texture formats, the others into the tiled form of their
         own format) and extracts that texture's top level.
  \param pixelData  Receives the pixel data.
  \param size       The size of pixelData in bytes (asserted to be enough).
  \return           True.
*/
// 0x8340B968
bool PixelBufferHelper::Extract(void *pixelData, unsigned int size)
{
    XGTEXTURE_DESC desc;
    XGGetTextureDesc(reinterpret_cast<D3DBaseTexture *>(this), 0, &desc);

#line 793
    rwASSERTM(size >= ((desc.Width * desc.Height * desc.BitsPerPixel) >>3), ("%d bytes are not enough to hold the contents of the pixel buffer", size));

    PixelFormat format;

    // The EDRAM formats resolve into 16-bit-per-channel textures, the others into their own tiled format.
    if (desc.Format == D3DFMT_A2B10G10R10F_EDRAM)
    {
        format = PIXELFORMAT_A16B16G16R16F;
#line 805
        rwASSERTM(size >= ((desc.Width * desc.Height * desc.BitsPerPixel) >> (3 - 1)), ("%d bytes are not enough to hold the contents of a pixel buffer of format A2B10G10R10F_EDRAM", size));
    }
    else if (desc.Format == D3DFMT_G16R16_EDRAM)
    {
        format = PIXELFORMAT_G16R16;
    }
    else if (desc.Format == D3DFMT_A16B16G16R16_EDRAM)
    {
        format = PIXELFORMAT_A16B16G16R16;
    }
    else
    {
        format = static_cast<PixelFormat>(desc.Format | D3DFORMAT_TILED_MASK);
    }

    Texture::Parameters texParams;
    texParams.SetType(Texture::TYPE_2D);
    texParams.SetWidth(desc.Width);
    texParams.SetHeight(desc.Height);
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
