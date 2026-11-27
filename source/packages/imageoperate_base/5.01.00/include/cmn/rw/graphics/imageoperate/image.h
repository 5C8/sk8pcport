// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Image: the RenderWare ImageOperate image (pixel buffer, palette, format, size,
/// mipmap levels, layout) and its descriptor, lock and data types.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IMAGE_H
#define RW_GRAPHICS_IMAGEOPERATE_IMAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

#include <xobjbase.h>

namespace rw {

class IResourceAllocator;

namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

namespace graphics {

/// Arena object type id of the image (graphics component 2, object 0x18): the arena type
/// registry entry Image's fixup, unfix and refix callbacks are registered under.
enum ImageObjectType
{
    RWGOBJECTTYPE_IMAGE = 0x20018,
    IMAGEOBJECTTYPE_FORCEENUMSIZEINT = RWFORCEENUMSIZEINT
};

namespace imageoperate {

/// A RenderWare ImageOperate image: a pixel buffer (and optional palette) with its format, size,
/// mipmap levels and layout (plain, cube map, volume or array), as described by a Descriptor.
class Image
{
public:
    /// How the pixels of a format are stored: integer, real, mixed, compressed or indexed.
    enum DataType
    {
        DATATYPE_INTEGER = 0,
        DATATYPE_REAL = 1,
        DATATYPE_MIXED = 2,
        DATATYPE_COMPRESSED = 3,
        DATATYPE_INDEXED = 4,
        DATATYPE_FORCEENUMSIZEINT = 2147483647,
    };

    /// Properties of a pixel format: has alpha, signed, bump map.
    enum FormatFlags
    {
        FORMATFLAGS_HASALPHA = 1,
        FORMATFLAGS_SIGNED = 2,
        FORMATFLAGS_BUMPMAP = 4,
        FORMATFLAGS_FORCEENUMSIZEINT = 2147483647,
    };

    /// The byte swap a format needs: none, 16 bit or 32 bit.
    enum EndianSwapMode
    {
        ENDIANSWAP_NONE = 0,
        ENDIANSWAP_16 = 1,
        ENDIANSWAP_32 = 2,
        ENDIANSWAP_FORCEENUMSIZEINT = 2147483647,
    };

    /// The pixel formats an image can have.
    enum Format
    {
        FORMAT_NA = 0,
        FORMAT_A16B16G16R16 = 268452160,
        FORMAT_A16B16G16R16F = 285295424,
        FORMAT_A16L16 = 302022944,
        FORMAT_A16R16G16B16 = 318783808,
        FORMAT_A1B5G5R5 = 335560976,
        FORMAT_A1R5G5B5 = 352338192,
        FORMAT_A2B10G10R10 = 369131808,
        FORMAT_A2R10G10B10 = 385909024,
        FORMAT_A2W10V10U10 = 402686240,
        FORMAT_A32B32G32R32F = 419529600,
        FORMAT_A32R32G32B32F = 436306816,
        FORMAT_A4L4 = 452985096,
        FORMAT_A4R4G4B4 = 469778704,
        FORMAT_A8 = 486539528,
        FORMAT_A8B8G8R8 = 503349536,
        FORMAT_A8L8 = 520110352,
        FORMAT_A8P8 = 537149712,
        FORMAT_A8R3G3B2 = 553664784,
        FORMAT_A8R8G8B8 = 570458400,
        FORMAT_B8G8R8 = 587202584,
        FORMAT_B8G8R8A8 = 604012832,
        FORMAT_CTX1 = -2079113212,
        FORMAT_CxV8U8 = 620773904,
        FORMAT_D15S1 = 637550608,
        FORMAT_D16 = 654327824,
        FORMAT_D24FS8 = 671186976,
        FORMAT_D24S8 = 687898656,
        FORMAT_D24X4S4 = 704675872,
        FORMAT_D24X8 = 721453088,
        FORMAT_D32 = 738230304,
        FORMAT_DXN = 755187720,
        FORMAT_DXT1 = 771964932,
        FORMAT_DXT1_SWAPPED = -2147270652,
        FORMAT_DXT2 = 788742408,
        FORMAT_DXT2_SWAPPED = -2130493176,
        FORMAT_DXT3 = 805519624,
        FORMAT_DXT3_SWAPPED = -2113715960,
        FORMAT_DXT3A = 806568196,
        FORMAT_DXT3A_1111 = 807616772,
        FORMAT_DXT4 = 822296840,
        FORMAT_DXT4_SWAPPED = -2096938744,
        FORMAT_DXT5 = 839074056,
        FORMAT_DXT5_SWAPPED = -2080161528,
        FORMAT_DXT5A = 840122628,
        FORMAT_F16 = 855719952,
        FORMAT_F24S8 = 872513568,
        FORMAT_G16R16 = 889225248,
        FORMAT_G16R16F = 906068512,
        FORMAT_G32R32F = 922845760,
        FORMAT_G8B8 = 939540496,
        FORMAT_G8R8 = 956317712,
        FORMAT_G8R8_G8B8 = 973094944,
        FORMAT_INDEX16 = 990134288,
        FORMAT_INDEX32 = 1006927904,
        FORMAT_L16 = 1023426576,
        FORMAT_L1 = 1040187393,
        FORMAT_L4 = 1056964612,
        FORMAT_L6V5U5 = 1073758224,
        FORMAT_L8 = 1090519048,
        FORMAT_MULTI2_ARGB8 = 1107312960,
        FORMAT_P4 = 1124335876,
        FORMAT_P4HH = 1141145632,
        FORMAT_P4HL = 1157922848,
        FORMAT_P8 = 1174667528,
        FORMAT_P8H = 1191477280,
        FORMAT_Q16W16V16U16 = 1207976000,
        FORMAT_Q4W4V4U4 = 1224753168,
        FORMAT_Q8W8V8U8 = 1241546784,
        FORMAT_R16F = 1258373648,
        FORMAT_R32F = 1275167264,
        FORMAT_R3G3B2 = 1291845640,
        FORMAT_R4G4B4 = 1308622860,
        FORMAT_R4G4B4A4 = 1325416720,
        FORMAT_R5G5B5A1 = 1342193936,
        FORMAT_R5G6B5 = 1358970896,
        FORMAT_R6G5B5 = 1375748112,
        FORMAT_R8B8 = 1392525328,
        FORMAT_R8G8_B8G8 = 1409302560,
        FORMAT_R8G8B8 = 1426063384,
        FORMAT_R8G8B8A8 = 1442873632,
        FORMAT_UYVY = 1459634208,
        FORMAT_V16U16 = 1476428320,
        FORMAT_V8U8 = 1493189136,
        FORMAT_X1R5G5B5 = 1509965840,
        FORMAT_X4R4G4B4 = 1526743056,
        FORMAT_X8B8G8R8 = 1543536672,
        FORMAT_X8L8V8U8 = 1560313888,
        FORMAT_X8R8G8B8 = 1577091104,
        FORMAT_YUY2 = 1593851936,
        FORMAT_YV12 = 1610612768,
        FORMAT_Z16 = 1627406352,
        FORMAT_Z24 = 1644167200,
        FORMAT_Z32 = 1660977184,
        FORMAT_FORCEENUMSIZEINT = 2147483647,
    };

    /// Byte order of the pixel data: host, host GPU, target, target GPU, little or big endian.
    enum Endianness
    {
        ENDIAN_HOST = 0,
        ENDIAN_HOST_GPU = 1,
        ENDIAN_TARGET = 2,
        ENDIAN_TARGET_GPU = 3,
        ENDIAN_LITTLE = 4,
        ENDIAN_BIG = 5,
        ENDIAN_FORCE = 6,
        ENDIAN_FORCEENUMSIZEINT = 2147483647,
    };

    /// Layout of an image: plain, cube map, volume or array.
    enum Type
    {
        NORMAL = 0,
        CUBEMAP = 1,
        VOLUME = 2,
        ARRAY = 3,
        TYPE_FORCEENUMSIZEINT = 2147483647,
    };

    /// What it takes to create an image: format, size, mipmap levels, type and flags.
    class Descriptor
    {
    public:
        /// Flags a descriptor keeps for itself (big-endian pixel data).
        enum InternalFlag
        {
            INTERNALFLAG_ISBIGENDIAN = 1,
            INTERNALFLAG_FORCEENUMSIZEINT = 2147483647,
        };

    private:
        Image::Format mFormat;
        Image::Format mPaletteFormat;
        unsigned int mSurfaceAlignment;
        unsigned int mPitch;
        unsigned short mWidth;
        unsigned short mHeight;
        unsigned short mNumVolumeSlices;
        unsigned short mNumPaletteEntries;
        unsigned short mNumPalettes;
        unsigned short mReserved0;
        unsigned char mType;
        unsigned char mNumMipmapLevels;
        unsigned char mFlags;
        unsigned char mReserved1;

    public:
        Descriptor(const Image::Descriptor &other);

        Descriptor(unsigned int, unsigned int, Image::Format);

        Descriptor();

        ~Descriptor();

        Image::Descriptor &operator=(const Image::Descriptor &other);

        bool operator==(const Image::Descriptor &other);

        bool operator!=(const Image::Descriptor &other);

        Image::Type GetType() const;

        Image::Endianness GetEndianness() const;

        bool QueryEndiannessIs(Image::Endianness endianness) const;

        unsigned int GetAlignment() const;

        unsigned int GetPitch(unsigned int mipmapLevel) const;

        unsigned int GetWidth() const;

        unsigned int GetHeight() const;

        unsigned int GetNumArraySlices() const;

        unsigned int GetNumVolumeSlices() const;

        unsigned int GetNumCubeFaces() const;

        unsigned int GetNumMipmapLevels() const;

        Image::Format GetFormat() const;

        unsigned int GetNumPaletteEntries() const;

        Image::Format GetPaletteFormat() const;

        unsigned int GetNumPalettes() const;

        void SetType(Image::Type type);

        void SetEndianness(Image::Endianness endianness);

        void SetAlignment(unsigned int alignment);

        void SetPitch(unsigned int pitch);

        void SetWidth(unsigned int width);

        void SetHeight(unsigned int height);

        void SetNumVolumeSlices(unsigned int numVolumeSlices);

        void SetNumArraySlices(unsigned int);

        void SetNumCubeFaces(unsigned int numCubeMapFaces);

        void SetNumMipmapLevels(unsigned int numMipmapLevels);

        void SetFormat(Image::Format format);

        void SetNumPaletteEntries(unsigned int numEntries);

        void SetPaletteFormat(Image::Format format);

        void SetNumPalettes(unsigned int numPalettes);

        bool IsPaletted() const;

        bool IsDefaultPitch() const;

        unsigned int GetZDepth() const;

        unsigned int GetNumMipmaps() const;

        void SetZDepth(unsigned int);

        void SetNumMipmaps(unsigned int);

        unsigned int GetPaletteStart() const;

        void SetPaletteStart(unsigned int);
    };

    /// A locked part of an image: the pixel and palette pointers with pitch, slice offset, lock
    /// flags and volume depth.
    struct Locked
    {
        void *pixels;
        void *palette;
        Image *image;
        unsigned int pitch;
        unsigned int sliceOffset;
        unsigned int lockFlags;
        unsigned int volumeDepth;
    };

    /// Lock flags: read, write, read/write, non-coherent.
    enum
    {
        LOCK_READ = 1,
        LOCK_WRITE = 2,
        LOCK_READWRITE = 3,
        LOCK_NONCOHERENT = 4,
        LOCK_FORCEENUMSIZEINT = 2147483647,
    };

    /// State flags of an image: read-only, write-locked, owns its palette, owns its pixel buffer.
    enum Flags
    {
        ISREADONLY = 1,
        ISWRITELOCKED = 2,
        ISPALETTEOWNED = 4,
        ISPIXELBUFOWNED = 8,
        FLAGS_FORCEENUMSIZEINT = 2147483647,
    };

    /// The six faces of a cube map.
    enum CubeFaces
    {
        CUBEFACES_FIRST = 0,
        POSITIVE_X = 0,
        NEGATIVE_X = 1,
        POSITIVE_Y = 2,
        NEGATIVE_Y = 3,
        POSITIVE_Z = 4,
        NEGATIVE_Z = 5,
        CUBEFACES_MAX = 6,
        CUBEFACES_FORCEENUMSIZEINT = 2147483647,
    };

    /// The data of an image: descriptor, pixel buffer, palette, flags and the active cube face.
    struct Data
    {
        Image::Descriptor mDescriptor;
        void *mPixelBuffer;
        void *mPalette;
        unsigned int mFlags;
        unsigned int mActiveFace;
    };

    static const unsigned int DefaultAlignment = 128;
    static const unsigned int DefaultPitch = 0;
private:
    Image::Data mData;

public:
    Image(const Image &other);

    Image();

    ~Image();

    Image &operator=(const Image &other);

    bool operator==(const Image &other) const;

    bool operator!=(const Image &other) const;

    Image *Clone(rw::IResourceAllocator *allocator) const;

    static Image *Initialize(const rw::Resource &resource, const Image::Descriptor &imageDescriptor);

    static void Destroy(Image *image, rw::IResourceAllocator *allocator);

    void Release();

    static Image *CreateImage(const Image::Descriptor &imageDescriptor, rw::IResourceAllocator *allocator);

    static int CreateBuffers(Image &image, rw::IResourceAllocator *allocator);

    static int DestroyBuffers(Image &image, rw::IResourceAllocator *allocator);

    unsigned int GetPixelBufferSize() const;

    static unsigned int GetPixelBufferSize(const Image::Descriptor &imageDescriptor);

    unsigned int GetMipmapLevelSize(unsigned int mipmapLevel) const;

    static unsigned int GetMipmapLevelSize(const Image::Descriptor &imageDescriptor, unsigned int mipmapLevel);

    unsigned int GetPaletteSize() const;

    static unsigned int GetPaletteSize(const Image::Descriptor &imageDescriptor);

    static rw::ResourceDescriptor GetPixelBufferDescriptor(const Image::Descriptor &result);

    static rw::ResourceDescriptor GetPaletteDescriptor(const Image::Descriptor &result);

    static rw::ResourceDescriptor GetResourceDescriptor(const Image::Descriptor &result);

    void *GetPixelBuffer() const;

    void SetPixelBuffer(void *pixelBuffer);

    void *GetPalette() const;

    void SetPalette(void *paletteBuffer);

    unsigned int GetDepth() const;

    unsigned int GetPaletteEntryDepth() const;

    bool IsBigEndian() const;

    bool IsCompressed() const;

    bool IsIndexed() const;

    bool SupportsAlpha() const;

    Image::Type GetType() const;

    Image::Endianness GetEndianness() const;

    bool QueryEndiannessIs(Image::Endianness endianness) const;

    unsigned int GetAlignment() const;

    unsigned int GetPitch(unsigned int mipmaplevel) const;

    unsigned int GetWidth(unsigned int mipmapLevel = 0) const;

    unsigned int GetHeight(unsigned int mipmapLevel = 0) const;

    unsigned int GetNumArraySlices(unsigned int) const;

    unsigned int GetNumVolumeSlices(unsigned int mipmapLevel = 0) const;

    unsigned int GetNumCubeFaces(unsigned int formal) const;

    unsigned int GetNumMipmapLevels() const;

    Image::Format GetFormat() const;

    unsigned int GetNumPaletteEntries() const;

    Image::Format GetPaletteFormat() const;

    unsigned int GetNumPalettes() const;

    bool IsLockedForWrite() const;

    bool IsValid() const;

    const Image::Descriptor &GetImageDescriptor() const;

    Image::Descriptor &GetImageDescriptor();

    int SetImageDescriptor(const Image::Descriptor &desc);

    int Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmapLevel, Image::CubeFaces face) const;

    int Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmapLevel, Image::CubeFaces face);

    int Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmaplevel) const;

    int Lock(unsigned int lockFlags, Image::Locked &lockedImage, unsigned int mipmaplevel);

    int Unlock(Image::Locked &lockedImage) const;

    void SetActiveFace(Image::CubeFaces face);

    Image::CubeFaces GetActiveFace() const;

    void GetSubrectangle(Image &outImage, unsigned int left, unsigned int top, unsigned int width, unsigned int height, unsigned int mipmapLevel, unsigned int volumeSlice);

    void GetSubrectangle(Image *outImage, unsigned int left, unsigned int top, unsigned int width, unsigned int height, unsigned int mipmapLevel, unsigned int volumeSlice, unsigned int cubeFace);

    void GetImageAtIndex(Image *outImage, unsigned int mipmapLevel, unsigned int index);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    void SetFlag(Image::Flags flag, bool value);

    bool IsFlagSet(Image::Flags) const;

    bool IsDescriptorValid() const;

    unsigned int GetPixelBufferAlignment() const;

    static unsigned int GetPixelBufferAlignment(const Image::Descriptor &imageDescriptor);

    unsigned int GetPaletteAlignment() const;

    static unsigned int GetPaletteAlignment(const Image::Descriptor &imageDescriptor);

    unsigned int GetEntireImageSize() const;

    static unsigned int GetEntireImageSize(const Image::Descriptor &imageDescriptor);

    unsigned int GetEntireImageAlignment() const;

    static unsigned int GetEntireImageAlignment(const Image::Descriptor &imageDescriptor);

    unsigned int GetNumMipmaps() const;

    unsigned int GetZDepth() const;

    unsigned int GetPaletteStart() const;

private:
    bool IsPaletteOwned() const;

    bool IsPixelBufferOwned() const;
};

unsigned int CalculateMipmapLevelSize(const Image::Descriptor &imageDescriptor, unsigned int mipmapLevel);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IMAGE_H
