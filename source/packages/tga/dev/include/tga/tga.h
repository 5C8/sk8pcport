// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tga: Truevision TGA images (the file header and image as loaded) and their conversion to a
/// renderengine 2D texture.
/// tga.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes
/// from the Skate 1 PDB module file lists, the types from the Skate 1 PDB (sTgaHeader and sTga, before
/// in the former global PDB type header), the function declarations from the mangled names of tga.obj.

#ifndef TGA_TGA_H
#define TGA_TGA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace renderengine {
class Texture2D;
} // namespace renderengine

namespace xcore {
class FileLoader;
} // namespace xcore

/// The 18-byte TGA file header; the 16-bit fields are little-endian byte pairs.
struct sTgaHeader
{
    unsigned char mImageIDLength;
    unsigned char mColourMapType;
    unsigned char mImageType;
    unsigned char mColourMapFirstIndex[2];
    unsigned char mColourMapCount[2];
    unsigned char mColourMapBitDepth;
    unsigned char mOriginX[2];
    unsigned char mOriginY[2];
    unsigned char mWidth[2];
    unsigned char mHeight[2];
    unsigned char mPixelDepth;
    unsigned char mDescriptor;
};

/// A TGA file in memory: the header, then the image ID, colour map and image data.
struct sTga
{
    sTgaHeader mHeader;
    unsigned char mData[1];
};

renderengine::Texture2D *TgaFile_ToTexture2D(sTga *lpTga, int *apOriginalBPP);
renderengine::Texture2D *TgaFile_ToTexture2D(xcore::FileLoader *apFileLoader, char *apFilename, int *apOriginalBPP);

#endif // TGA_TGA_H
