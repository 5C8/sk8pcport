// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::TexelBlock: texel layouts of the image formats and the iterators that walk them.

#ifndef RW_GRAPHICS_IMAGEOPERATE_TEXELBLOCK_H
#define RW_GRAPHICS_IMAGEOPERATE_TEXELBLOCK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Texel layouts of the image formats, grouped in a class that is never instantiated (private constructor):
/// the iterator traversal flags, the texel iterators (sequential and random access), and a struct or typedef
/// per pixel format with its channel layout. The DXT and DXN structs describe the 4x4 block compressed formats.
class TexelBlock
{
public:
    /// Boundaries an iterator stops at while it walks an image (flags): texel, row, volume slice, cube face,
    /// mipmap level.
    enum TraversalType
    {
        TRAVERSE_NONE = 0,
        TRAVERSE_TEXEL = 1,
        TRAVERSE_ROW = 2,
        TRAVERSE_VOLUMESLICE = 4,
        TRAVERSE_CUBEFACE = 8,
        TRAVERSE_MIPMAPLEVEL = 16,
        TRAVERSE_DEFAULT = 31,
        TRAVERSE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Iterator state: the current pixel and palette, the image, the start of the row, volume slice, cube face
    /// and mipmap level, texel size, position, extents, counts and pitches.
    struct IteratorData
    {
        unsigned char *pixel;
        unsigned char *palette;
        Image *image;
        unsigned char *rowStart;
        unsigned char *volumeSliceStart;
        unsigned char *cubeFaceStart;
        unsigned char *mipmapLevelStart;
        int texelSize;
        int texelWidth;
        int texelHeight;
        int x;
        int y;
        int volumeSlice;
        int cubeFace;
        int mipmapLevel;
        int width;
        int height;
        int numVolumeSlices;
        int numCubeFaces;
        int numMipmapLevels;
        int rowPitch;
        int volumeSlicePitch;
        int cubeFacePitch;
    };

    /// Base of the texel iterators: it locks the image for its lifetime and tracks the position.
    class IteratorBase
    {
    protected:
        TexelBlock::IteratorData mData;
        Image::Locked mImageLock;
        int mTraversalType;

    public:
        TexelBlock::IteratorBase &operator=(const TexelBlock::IteratorBase &other);

        bool operator==(const TexelBlock::IteratorBase &other) const;

        bool operator!=(const TexelBlock::IteratorBase &other) const;

        int X() const;

        int Y() const;

        int VolumeSlice() const;

        int CubeFace() const;

        int MipmapLevel() const;

        int WidthInBlocks() const;

        int HeightInBlocks() const;

        int NumVolumeSlices() const;

        int NumCubeFaces() const;

        int NumMipmapLevels() const;

        const TexelBlock::IteratorData &GetIteratorData() const;

        void *CurrentPointer();

    protected:
        static void ConstructIteratorData(TexelBlock::IteratorData *outData, Image::Locked &lock);

        IteratorBase(const TexelBlock::IteratorBase &other);

        IteratorBase(const TexelBlock::IteratorData &data, const Image::Locked &imageLock, int traversalType);

        IteratorBase(Image *image, int lockType, int traversalType);

        virtual ~IteratorBase();

        void IncrementTexel();

        bool IncrementSurface();
    };

    /// Sequential iterator over the texels of an image (operator++), for the given traversal type.
    class GeneralIterator : public TexelBlock::IteratorBase
    {
    public:
        GeneralIterator(Image *image, int lockType, int traversalType);

        GeneralIterator();

        virtual ~GeneralIterator();

        TexelBlock::GeneralIterator &operator=(const TexelBlock::GeneralIterator &other);

        bool operator==(const TexelBlock::GeneralIterator &) const;

        bool operator!=(const TexelBlock::GeneralIterator &other) const;

        TexelBlock::GeneralIterator &operator++();
    };

    /// Iterator over tiles of W x H texels: a step moves a whole tile along the row (texel traversal)
    /// or down the image (row traversal); Fill and Extract copy the current tile from and to a packed
    /// buffer of W x H texels, clipped at the right and bottom edges of the image.
    template <int W, int H>
    class TiledIterator : public TexelBlock::IteratorBase
    {
    public:
        enum
        {
            TileWidth = W,
            TileHeight = H,
            Unused_ForceEnumSizeInt = 2147483647,
        };

        TiledIterator(Image *image, int lockType, int traversalType);

        TiledIterator();

        virtual ~TiledIterator();

        void Fill(const void *sourceTexelBlocks);

        void Extract(void *destinationTexelBlocks) const;

        TexelBlock::TiledIterator<W, H> &operator=(const TexelBlock::TiledIterator<W, H> &other);

        bool operator==(const TexelBlock::TiledIterator<W, H> &other) const;

        bool operator!=(const TexelBlock::TiledIterator<W, H> &other) const;

        TexelBlock::TiledIterator<W, H> &operator++();

    protected:
        void IncrementTexel();
    };

    /// Typed texel iterator: Base (IteratorBase or a TiledIterator) with the current texel seen as a T
    /// (operator* and operator->).
    template <typename T, typename Base>
    class Iterator : public Base
    {
    public:
        typedef T TexelType;

        Iterator(Image *image, int lockType, int traversalType);

        Iterator();

        virtual ~Iterator();

        TexelBlock::Iterator<T, Base> &operator=(const TexelBlock::Iterator<T, Base> &other);

        bool operator==(const TexelBlock::Iterator<T, Base> &other) const;

        bool operator!=(const TexelBlock::Iterator<T, Base> &other) const;

        TexelBlock::Iterator<T, Base> &operator++();

        T &operator*();

        T *operator->();
    };

    /// Random access iterator: GetPixel by position, SetMipmapLevel and Set to move.
    class RandomIterator : public TexelBlock::IteratorBase
    {
    public:
        RandomIterator(Image *image, int lockType);

        RandomIterator();

        virtual ~RandomIterator();

        TexelBlock::RandomIterator &operator=(const TexelBlock::RandomIterator &other);

        bool operator==(const TexelBlock::RandomIterator &) const;

        bool operator!=(const TexelBlock::RandomIterator &) const;

        void *GetPixel(int x, int y, int volumeSlice, int cubeFace) const;

        void *GetPixel(int x, int y) const;

        void SetMipmapLevel(int mipmapLevel);

        void Set(int x, int y, int volumeSlice, int cubeFace);
    };

    /// Layout of the 4x4 DXT blocks: the colour block (two 16 bit colours and four rows of 2 bit indices),
    /// the DXT3 explicit alpha block (four rows of 4 bit alpha) and the DXT5 interpolated alpha block (two
    /// alpha end points and 48 bits of 3 bit indices).
    struct DxtBlock
    {
        enum
        {
            Width = 4,
        };

        struct ColorBlock
        {
            unsigned short col0;
            unsigned short col1;
            unsigned short rowPair[2];
        };

        struct Dxt3AlphaBlock
        {
            unsigned short row[4];
        };

        struct Dxt5AlphaBlock
        {
            unsigned char alpha1;
            unsigned char alpha0;
            unsigned short bitarray[3];
        };

    };

    /// Block structs of the compressed formats: DXN (two DXT5 alpha blocks), DXT1 (a colour block), DXT3
    /// (alpha and colour block, also DXT2) and DXT5 (alpha and colour block, also DXT4). The DXTn and
    /// DXTn_SWAPPED typedefs below name them per format.
    struct DXNBase
    {
        typedef TexelBlock::DxtBlock::Dxt5AlphaBlock AlphaBlockType;
        TexelBlock::DxtBlock::Dxt5AlphaBlock channel1;
        TexelBlock::DxtBlock::Dxt5AlphaBlock channel2;
    };

    struct DXT1Base
    {
        struct ColorBlock
        {
            unsigned short col0;
            unsigned short col1;
            unsigned short rowPair[2];
        };

        TexelBlock::DxtBlock::ColorBlock colorBlock;
    };

    struct DXT3Base
    {
        typedef TexelBlock::DxtBlock::Dxt3AlphaBlock AlphaBlockType;
        typedef TexelBlock::DxtBlock::ColorBlock ColorBlockType;
        TexelBlock::DxtBlock::Dxt3AlphaBlock alphaBlock;
        TexelBlock::DxtBlock::ColorBlock colorBlock;
    };

    struct DXT5Base
    {
        typedef TexelBlock::DxtBlock::Dxt5AlphaBlock AlphaBlockType;
        typedef TexelBlock::DxtBlock::ColorBlock ColorBlockType;
        TexelBlock::DxtBlock::Dxt5AlphaBlock alphaBlock;
        TexelBlock::DxtBlock::ColorBlock colorBlock;
    };

    /// One struct per uncompressed pixel format, members named by channel in memory order; formats that fit a
    /// single integer are typedefs.
    struct A16B16G16R16
    {
        unsigned short alpha;
        unsigned short blue;
        unsigned short green;
        unsigned short red;
    };

    struct A16B16G16R16F
    {
        unsigned short alpha;
        unsigned short blue;
        unsigned short green;
        unsigned short red;
    };

    struct A16L16
    {
        unsigned short alpha;
        unsigned short lum;
    };

    struct A16R16G16B16
    {
        unsigned short alpha;
        unsigned short red;
        unsigned short green;
        unsigned short blue;
    };

    typedef unsigned short A1B5G5R5;
    typedef unsigned short A1R5G5B5;
    typedef unsigned int A2B10G10R10;
    typedef unsigned int A2R10G10B10;
    typedef unsigned int A2W10V10U10;
    struct A32B32G32R32F
    {
        float red;
        float green;
        float blue;
        float alpha;
    };

    struct A32R32G32B32F
    {
        float blue;
        float green;
        float red;
        float alpha;
    };

    typedef unsigned char A4L4;
    typedef unsigned short A4R4G4B4;
    struct A8
    {
        unsigned char alpha;
    };

    struct A8B8G8R8
    {
        unsigned char alpha;
        unsigned char blue;
        unsigned char green;
        unsigned char red;
    };

    struct A8L8
    {
        unsigned char alpha;
        unsigned char lum;
    };

    struct A8P8
    {
        unsigned char alpha;
        unsigned char index;
    };

    typedef unsigned short A8R3G3B2;
    struct A8R8G8B8
    {
        unsigned char alpha;
        unsigned char red;
        unsigned char green;
        unsigned char blue;
    };

    struct B8G8R8
    {
        unsigned char red;
        unsigned char green;
        unsigned char blue;
    };

    struct B8G8R8A8
    {
        unsigned char blue;
        unsigned char green;
        unsigned char red;
        unsigned char alpha;
    };

    struct CxV8U8
    {
        unsigned char v;
        unsigned char u;
    };

    typedef unsigned short D15S1;
    struct D16
    {
        unsigned short depth;
    };

    typedef unsigned int D24FS8;
    typedef unsigned int D24S8;
    typedef unsigned int D24X4S4;
    typedef unsigned int D24X8;
    typedef unsigned int D32;
    typedef TexelBlock::DXNBase DXN;
    typedef TexelBlock::DXT1Base DXT1;
    typedef TexelBlock::DXT1Base DXT1_SWAPPED;
    typedef TexelBlock::DXT3Base DXT2;
    typedef TexelBlock::DXT3Base DXT2_SWAPPED;
    typedef TexelBlock::DXT3Base DXT3;
    typedef TexelBlock::DXT3Base DXT3_SWAPPED;
    typedef TexelBlock::DXT5Base DXT4;
    typedef TexelBlock::DXT5Base DXT4_SWAPPED;
    typedef TexelBlock::DXT5Base DXT5;
    typedef TexelBlock::DXT5Base DXT5_SWAPPED;
    typedef unsigned short F16;
    typedef unsigned int F24S8;
    struct G16R16
    {
        unsigned short green;
        unsigned short red;
    };

    struct G16R16F
    {
        unsigned short green;
        unsigned short red;
    };

    struct G32R32F
    {
        float green;
        float red;
    };

    struct G8B8
    {
        unsigned char green;
        unsigned char blue;
    };

    struct G8R8
    {
        unsigned char green;
        unsigned char red;
    };

    struct G8R8_G8B8
    {
        unsigned char green0;
        unsigned char red;
        unsigned char green1;
        unsigned char blue;
    };

    typedef unsigned short INDEX16;
    typedef unsigned int INDEX32;
    typedef unsigned char L1;
    typedef unsigned short L16;
    typedef unsigned char L4;
    typedef unsigned short L6V5U5;
    typedef unsigned char L8;
    typedef unsigned __int64 MULTI2_ARGB8;
    struct NA
    {
    };

    typedef unsigned char P4;
    struct P4HH
    {
        unsigned char index;
        unsigned char reserved0;
        unsigned char reserved1;
        unsigned char reserved2;
    };

    struct P4HL
    {
        unsigned char indexLowNibble;
        unsigned char reserved0;
        unsigned char reserved1;
        unsigned char reserved2;
    };

    typedef unsigned char P8;
    struct P8H
    {
        unsigned char index;
        unsigned char reserved0;
        unsigned char reserved1;
        unsigned char reserved2;
    };

    typedef unsigned __int64 Q16W16V16U16;
    typedef unsigned short Q4W4V4U4;
    typedef unsigned int Q8W8V8U8;
    typedef unsigned short R16F;
    typedef float R32F;
    typedef unsigned char R3G3B2;
    struct R4G4B4
    {
        unsigned char red0green0;
        unsigned char blue0red1;
        unsigned char green1blue1;
    };

    typedef unsigned short R4G4B4A4;
    typedef unsigned short R5G5B5A1;
    typedef unsigned short R5G6B5;
    typedef unsigned short R6G5B5;
    struct R8B8
    {
        unsigned char red;
        unsigned char blue;
    };

    struct R8G8_B8G8
    {
        unsigned char red;
        unsigned char green0;
        unsigned char blue;
        unsigned char green1;
    };

    struct R8G8B8
    {
        unsigned char blue;
        unsigned char green;
        unsigned char red;
    };

    struct R8G8B8A8
    {
        unsigned char red;
        unsigned char green;
        unsigned char blue;
        unsigned char alpha;
    };

    struct UYVY
    {
        unsigned char Y0;
        unsigned char U;
        unsigned char Y1;
        unsigned char V;
    };

    typedef unsigned int V16U16;
    typedef unsigned short V8U8;
    typedef unsigned short X1R5G5B5;
    typedef unsigned short X4R4G4B4;
    struct X8B8G8R8
    {
        unsigned char X;
        unsigned char blue;
        unsigned char green;
        unsigned char red;
    };

    struct X8L8V8U8
    {
        unsigned char X;
        unsigned char L;
        unsigned char V;
        unsigned char U;
    };

    struct X8R8G8B8
    {
        unsigned char X;
        unsigned char R;
        unsigned char G;
        unsigned char B;
    };

    struct YUY2
    {
        unsigned char U;
        unsigned char Y0;
        unsigned char V;
        unsigned char Y1;
    };

    typedef unsigned char YV12;
    typedef unsigned short Z16;
    struct Z24
    {
        unsigned char data[3];
    };

    typedef unsigned int Z32;

private:
    TexelBlock();
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_TEXELBLOCK_H
