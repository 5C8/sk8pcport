// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tga: decodes a TGA image (colour-mapped or true-colour, raw or run-length encoded, any origin
/// corner) into a new linear A8R8G8B8 renderengine::Texture2D.
/// tga.lib shipped without debug info, so this file was rebuilt from the binary (tga.obj): the names
/// of TgaFile_ToTexture2D's parameters and stack locals come from the Skate 2 PDB (tga 1.00.00), the
/// rest are reconstructions; the warning sits on the line the binary passes.

#include "tga/tga.h"
#include "xcore/xcore.h"
#include "scaffold/core/memory/memcategories.h"
#include "renderengine/texture2d.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/resource/resourceallocatorregistry.h"

/// TGA image types (sTgaHeader::mImageType).
enum
{
    kTgaImageType_ColourMapped = 1,
    kTgaImageType_TrueColour = 2,
    kTgaImageType_RunLengthFlag = 8     ///< or'ed into the type: the image data is RLE packed
};

/// sTgaHeader::mDescriptor bits: the corner the first pixel goes to.
enum { kTgaDescriptor_RightToLeft = 0x10, kTgaDescriptor_TopToBottom = 0x20 };

/// A TGA RLE packet header: the top bit marks a run (one pixel repeated), the low 7 bits hold the
/// pixel count minus one.
enum
{
    kTgaPacket_Run = 0x80,
    kTgaPacket_CountMask = 0x7F
};

/**
  \brief Writes one 32-bit pixel of a locked texture; pixels outside it are ignored.
  \param apLocked  The locked texture (may be NULL).
  \param aX        Column.
  \param aY        Row.
  \param aPixel    The pixel value.
*/
// 0x831C9860
void PixelBuffer_SetPixel(renderengine::Texture::Locked *apLocked, int aX, int aY, unsigned int aPixel)
{
    if (apLocked && aX < apLocked->width && aY < apLocked->height)
        ((unsigned int *)((unsigned char *)apLocked->pixelData + aY * apLocked->stride))[aX] = aPixel;
}

/**
  \brief Unpacks TGA run-length encoded pixel data.
  \param apSrc           The packets.
  \param apDst           Gets the pixels.
  \param aBytesPerPixel  Size of a pixel.
  \param aNumPixels      Pixels to unpack.
*/
// 0x831C98A0
void Tga_DePack(unsigned char *apSrc, unsigned char *apDst, unsigned short aBytesPerPixel, int aNumPixels)
{
    while (aNumPixels > 0)
    {
        unsigned char lPacket = *apSrc++;

        if (lPacket & kTgaPacket_Run)
        {
            // One pixel, repeated lCount times.
            unsigned int lCount = (lPacket & kTgaPacket_CountMask) + 1;
            unsigned char *lpPixel = apSrc;
            apSrc += aBytesPerPixel;
            aNumPixels -= lCount;
            for (; lCount != 0; lCount--)
            {
                for (unsigned short i = 0; i < aBytesPerPixel; i++)
                    *apDst++ = lpPixel[i];
            }
        }
        else
        {
            // lCount literal pixels.
            unsigned int lCount = (lPacket & kTgaPacket_CountMask) + 1;
            aNumPixels -= lCount;
            for (; lCount != 0; lCount--)
            {
                for (unsigned short i = 0; i < aBytesPerPixel; i++)
                    *apDst++ = *apSrc++;
            }
        }
    }
}

/**
  \brief Packs a colour into a texture pixel: alpha, blue, green, red from the lowest address.
  \param apColour  The colour.
  \param aFormat   The texture's pixel format (not used).
  \return          The pixel value.
*/
// 0x831C9978
unsigned int RwRGBAToPixel(RwRGBA *apColour, unsigned int aFormat)
{
    unsigned int lPixel;
    unsigned char *lpBytes = (unsigned char *)&lPixel;

    lpBytes[3] = apColour->red;
    lpBytes[2] = apColour->green;
    lpBytes[1] = apColour->blue;
    lpBytes[0] = apColour->alpha;
    return lPixel;
}



/**
  \brief Loads a TGA file and converts it into a new texture.
  \param apFileLoader   Loads the file.
  \param apFilename     The file.
  \param apOriginalBPP  If not NULL, gets the image's pixel size (see the other overload).
  \return               The texture, or NULL when the file is missing or cannot be converted.
*/
// 0x831CA408
renderengine::Texture2D *TgaFile_ToTexture2D(xcore::FileLoader *apFileLoader, char *apFilename, int *apOriginalBPP)
{
    unsigned int lSize = 0;
    sTga *lpTga = (sTga *)apFileLoader->SyncLoad(apFilename, &lSize, EA::Allocator::MEM_PERM, 16, NULL);
    if (!lpTga)
    {
        XCORE_SPAM("Warning: TGA file not found %s\n", apFilename);
        return NULL;
    }

    renderengine::Texture2D *lpTexture = TgaFile_ToTexture2D(lpTga, apOriginalBPP);
    delete[] lpTga;
    return lpTexture;
}

/**
  \brief Converts a TGA image into a new linear A8R8G8B8 texture (one mip level).
  \param lpTga          The image (15/16/24/32-bit true colour, or colour-mapped with a 15/16/24/32-bit
                        colour map and 8- to 32-bit indices of which the low 16 bits are used; raw or RLE).
  \param apOriginalBPP  If not NULL, gets the pixel depth in bits of a true-colour image, or the index
                        size in bytes of a colour-mapped one.
  \return               The texture (left without pixels for an unsupported pixel size), or NULL when
                        the colour map cannot be allocated or a colour-mapped image has none.
*/
// 0x831C99A0
renderengine::Texture2D *TgaFile_ToTexture2D(sTga *lpTga, int *apOriginalBPP)
{
    unsigned char *lpUnpackedImage = NULL;
    int lWidth = (lpTga->mHeader.mWidth[1] << 8) | lpTga->mHeader.mWidth[0];
    int lHeight = (lpTga->mHeader.mHeight[1] << 8) | lpTga->mHeader.mHeight[0];

    renderengine::Texture2D::Parameters textureParameters;
    textureParameters.SetWidth(lWidth);
    textureParameters.SetHeight(lHeight);
    textureParameters.SetMipLevels(1);
    textureParameters.SetFormat(renderengine::PIXELFORMAT_LIN_A8R8G8B8);

    rw::ResourceDescriptor textureResourceDescriptor = renderengine::Texture2D::GetResourceDescriptor(textureParameters);
    rw::Resource dynamicTextureResource = rw::ResourceAllocatorRegistry::GetDefaultAllocator().Allocate(textureResourceDescriptor);
    renderengine::Texture2D *lpTexture = renderengine::Texture2D::Initialize(dynamicTextureResource, textureParameters);

    renderengine::Texture::Locked lLocked;
    lpTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, lLocked);

    RwRGBA lPixel;
    RwRGBA *lpPalette = NULL;
    unsigned char *lpColourMap = &lpTga->mData[lpTga->mHeader.mImageIDLength];
    unsigned char *lpImage = lpColourMap;

    if (lpTga->mHeader.mColourMapType != 0)
    {
        int lNumColours = (lpTga->mHeader.mColourMapCount[1] << 8) | lpTga->mHeader.mColourMapCount[0];
        lpImage = lpColourMap + ((lpTga->mHeader.mColourMapBitDepth + 7) >> 3) * lNumColours;

        lpPalette = new ("TGA", "RwRGBA", EA::Allocator::MEM_PERM) RwRGBA[lNumColours];
        if (!lpPalette)
            return NULL;

        // The entries before the first index stay unset. 15/16-bit entries are xRRRRRGG GGGBBBBB
        // little-endian; they are read as below (as in the binary).
        int lFirstColour = (short)((lpTga->mHeader.mColourMapFirstIndex[1] << 8) | lpTga->mHeader.mColourMapFirstIndex[0]);
        int lEndColour = (short)lNumColours;
        switch (lpTga->mHeader.mColourMapBitDepth)
        {
        case 15:
            for (int i = lFirstColour; i < lEndColour; i++)
            {
                lPixel.red = lpColourMap[0] << 3;
                lPixel.green = (lpColourMap[0] >> 2) & 0x38;
                lPixel.blue = (lpColourMap[1] << 1) & 0xF8;
                lPixel.alpha = 0xFF;
                lpColourMap += 2;
                lpPalette[i] = lPixel;
            }
            break;

        case 16:
            for (int i = lFirstColour; i < lEndColour; i++)
            {
                lPixel.red = lpColourMap[0] << 3;
                lPixel.green = (lpColourMap[0] >> 2) & 0x38;
                lPixel.blue = (lpColourMap[1] << 1) & 0xF8;
                lPixel.alpha = lpColourMap[1] >> 7;
                lpColourMap += 2;
                lpPalette[i] = lPixel;
            }
            break;

        case 24:
            for (int i = lFirstColour; i < lEndColour; i++)
            {
                lPixel.red = *lpColourMap++;
                lPixel.green = *lpColourMap++;
                lPixel.blue = *lpColourMap++;
                lPixel.alpha = 0xFF;
                lpPalette[i] = lPixel;
            }
            break;

        case 32:
            for (int i = lFirstColour; i < lEndColour; i++)
            {
                lPixel.red = *lpColourMap++;
                lPixel.green = *lpColourMap++;
                lPixel.blue = *lpColourMap++;
                lPixel.alpha = *lpColourMap++;
                lpPalette[i] = lPixel;
            }
            break;
        }
    }

    // Walk the texture in the order the image stores its pixels.
    int lXStart, lXEnd, lXStep;
    if (lpTga->mHeader.mDescriptor & kTgaDescriptor_RightToLeft)
    {
        lXStart = (short)(lWidth - 1);
        lXEnd = -1;
        lXStep = -1;
    }
    else
    {
        lXStart = 0;
        lXEnd = (short)lWidth;
        lXStep = 1;
    }

    int lYStart, lYEnd, lYStep;
    if (lpTga->mHeader.mDescriptor & kTgaDescriptor_TopToBottom)
    {
        lYStart = 0;
        lYEnd = (short)lHeight;
        lYStep = 1;
    }
    else
    {
        lYStart = (short)(lHeight - 1);
        lYEnd = -1;
        lYStep = -1;
    }

    unsigned char lBytesPerPixel = (unsigned char)(lpTga->mHeader.mPixelDepth + 7) >> 3;
    if (lpTga->mHeader.mImageType & kTgaImageType_RunLengthFlag)
    {
        int lNumPixels = lWidth * lHeight;
        lpUnpackedImage = new ("TGA", "lpUnpackedImage", EA::Allocator::MEM_PERM) unsigned char[lBytesPerPixel * lNumPixels];
        Tga_DePack(lpImage, lpUnpackedImage, lBytesPerPixel, lNumPixels);
        lpImage = lpUnpackedImage;
    }

    switch (lpTga->mHeader.mImageType & ~kTgaImageType_RunLengthFlag)
    {
    case kTgaImageType_ColourMapped:
        if (!lpPalette)
            return NULL;
        if (apOriginalBPP)
            *apOriginalBPP = lBytesPerPixel;

        // Indices of 8 to 32 bits; only the low 16 bits are used.
        switch (lBytesPerPixel)
        {
        case 1:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    RwRGBA *lpColour = &lpPalette[lpImage[0]];
                    lpImage += 1;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(lpColour, textureParameters.format));
                }
            }
            break;

        case 2:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    RwRGBA *lpColour = &lpPalette[(lpImage[1] << 8) | lpImage[0]];
                    lpImage += 2;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(lpColour, textureParameters.format));
                }
            }
            break;

        case 3:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    RwRGBA *lpColour = &lpPalette[(lpImage[1] << 8) | lpImage[0]];
                    lpImage += 3;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(lpColour, textureParameters.format));
                }
            }
            break;

        case 4:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    RwRGBA *lpColour = &lpPalette[(lpImage[1] << 8) | lpImage[0]];
                    lpImage += 4;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(lpColour, textureParameters.format));
                }
            }
            break;
        }
        break;

    case kTgaImageType_TrueColour:
        if (apOriginalBPP)
            *apOriginalBPP = lpTga->mHeader.mPixelDepth;

        switch (lpTga->mHeader.mPixelDepth)
        {
        case 15:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    lPixel.red = lpImage[0] << 3;
                    lPixel.green = (lpImage[0] >> 2) & 0x38;
                    lPixel.blue = (lpImage[1] << 1) & 0xF8;
                    lPixel.alpha = 0xFF;
                    lpImage += 2;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(&lPixel, textureParameters.format));
                }
            }
            break;

        case 16:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    lPixel.red = lpImage[0] << 3;
                    lPixel.green = (lpImage[0] >> 2) & 0x38;
                    lPixel.blue = (lpImage[1] << 1) & 0xF8;
                    lPixel.alpha = lpImage[1] >> 7;
                    lpImage += 2;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(&lPixel, textureParameters.format));
                }
            }
            break;

        case 24:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    lPixel.red = *lpImage++;
                    lPixel.green = *lpImage++;
                    lPixel.blue = *lpImage++;
                    lPixel.alpha = 0xFF;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(&lPixel, textureParameters.format));
                }
            }
            break;

        case 32:
            for (int y = lYStart; y != lYEnd; y += lYStep)
            {
                for (int x = lXStart; x != lXEnd; x += lXStep)
                {
                    lPixel.red = *lpImage++;
                    lPixel.green = *lpImage++;
                    lPixel.blue = *lpImage++;
                    lPixel.alpha = *lpImage++;
                    PixelBuffer_SetPixel(&lLocked, x, y, RwRGBAToPixel(&lPixel, textureParameters.format));
                }
            }
            break;
        }
        break;
    }

    if (lpPalette)
        delete[] lpPalette;
    if (lpUnpackedImage)
        delete[] lpUnpackedImage;

    lpTexture->Unlock(lLocked);
    return lpTexture;
}
