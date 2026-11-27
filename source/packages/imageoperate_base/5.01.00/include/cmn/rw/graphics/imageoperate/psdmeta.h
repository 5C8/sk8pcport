// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Photoshop layer meta elements (blend method, opacity, composite, visibility and transparency
/// lock flags) and the internal types of the imageoperate file format modules and converters (BMP,
/// BIF, DDS, PPM, PSD and TGA headers, DXT blocks, reader and writer function tables).

#ifndef RW_GRAPHICS_IMAGEOPERATE_PSDMETA_H
#define RW_GRAPHICS_IMAGEOPERATE_PSDMETA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"
#include "meta.h"

namespace rw {
namespace core {
namespace filesys {

class IFileStream;

} // namespace filesys
} // namespace core

namespace graphics {
namespace imageoperate {

class IAbout;
class ReaderHandle;
class WriterHandle;

/// Names of the Photoshop layer meta elements (defined in psdreader.cpp).
extern const char *METANAME_PSDLAYERBLENDMETHOD;
extern const char *METANAME_PSDCOMPOSITEFLAG;
extern const char *METANAME_PSDLAYEROPACITY;
extern const char *METANAME_PSDTRANSPARENCYFLAG;
extern const char *METANAME_PSDVISIBLEFLAG;

/// The fields of a BIF file (Binary Information File: a text description of a raw image file's
/// size, channels, padding and byte order), as the BIF reader parses them.
struct BIFModule
{
    char filename[256];
    char order[5];
    char channeltype[8];
    int width;
    int height;
    int header;
    int channels;
    int leftpadding;
    int rightpadding;
    int upsidedown;
    int intel;
    int imageplanes;
    int framepadding;
    int frames;
};

/// A BMP file header (file header and the OS/2 or Windows info header), decoded to integers.
struct BMPHeader
{
    unsigned char bfType[2];
    unsigned int bfSize;
    unsigned char bfReserved1[2];
    unsigned char bfReserved2[2];
    unsigned int bfOffbits;
    union
    {
        struct
        {
            unsigned int bcSize;
            unsigned short bcWidth;
            unsigned short bcHeight;
            unsigned short bcPlanes;
            unsigned short bcBitCount;
        } os2;
        struct
        {
            unsigned int biSize;
            unsigned int biWidth;
            unsigned int biHeight;
            unsigned short biPlanes;
            unsigned short biBitCount;
            unsigned int biCompression;
            unsigned int biSizeImage;
            unsigned int biXPelsPerMeter;
            unsigned int biYPelsPerMeter;
            unsigned int biClrUsed;
            unsigned int biClrImportant;
            unsigned int biRedMask;
            unsigned int biGreenMask;
            unsigned int biBlueMask;
            unsigned int biAlphaMask;
            unsigned int biCSType;
            unsigned int biRedX;
            unsigned int biRedY;
            unsigned int biRedZ;
            unsigned int biGreenX;
            unsigned int biGreenY;
            unsigned int biGreenZ;
            unsigned int biBlueX;
            unsigned int biBlueY;
            unsigned int biBlueZ;
            unsigned int biGammaRed;
            unsigned int biGammaGreen;
            unsigned int biGammaBlue;
        } win;
    } bmi;
};

/// A BMP file header as it lies in the file (little-endian byte arrays).
struct BMPHeaderStruct
{
    char bfType[2];
    char bfSize[4];
    char bfReserved1[2];
    char bfReserved2[2];
    char bfOffbits[4];
    union
    {
        struct
        {
            char bcSize[4];
            char bcWidth[2];
            char bcHeight[2];
            char bcPlanes[2];
            char bcBitCount[2];
        } os2;
        struct
        {
            char biSize[4];
            char biWidth[4];
            char biHeight[4];
            char biPlanes[2];
            char biBitCount[2];
            char biCompression[4];
            char biSizeImage[4];
            char biXPelsPerMeter[4];
            char biYPelsPerMeter[4];
            char biClrUsed[4];
            char biClrImportant[4];
            char biRedMask[4];
            char biGreenMask[4];
            char biBlueMask[4];
            char biAlphaMask[4];
            char biCSType[4];
            char biRedX[4];
            char biRedY[4];
            char biRedZ[4];
            char biGreenX[4];
            char biGreenY[4];
            char biGreenZ[4];
            char biBlueX[4];
            char biBlueY[4];
            char biBlueZ[4];
            char biGammaRed[4];
            char biGammaGreen[4];
            char biGammaBlue[4];
        } win;
    } bmi;
};

/// What the BMP reader keeps of an open file: layout, colour masks, image and palette formats.
struct BMPInfo
{
    unsigned __int64 pos;
    int type;
    int bpp;
    int colours;
    int width;
    int height;
    int packed;
    int dpm;
    int offset;
    unsigned int biRedMask;
    unsigned int biGreenMask;
    unsigned int biBlueMask;
    unsigned int biAlphaMask;
    Image::Format format;
    Image::Format palformat;
    bool isUpsideDown;
};

/// The memory banks of the conversion cache (CacheAllocator in source/convert.h).
enum CacheType
{
    CACHETYPE_BANK0 = 0,
    CACHETYPE_BANK1 = 1,
    CACHETYPE_SRC = 2,
    CACHETYPE_DST = 3,
    CACHETYPE_NUMBANKS = 4,
    CACHETYPE_INVALID = 5,
    CACHETYPE_FORCEENUMSIZEINT = 2147483647,
};

/// Compression schemes as four-character codes ('RLEB', 'RLE ', 'RLEP', 'CC1D', 'CCG3', 'CCG4',
/// 'LZW ', 'JPEG'): the value of the compression meta element.
enum CompressionType
{
    COMPRESSION_NONE = 0,
    COMPRESSION_RLEBIT = 1380730178,
    COMPRESSION_RLEBYTE = 1380730144,
    COMPRESSION_RLEPIXEL = 1380730192,
    COMPRESSION_CCITT1D = 1128476996,
    COMPRESSION_CCITTGROUP3 = 1128482611,
    COMPRESSION_CCITTGROUP4 = 1128482612,
    COMPRESSION_LZW = 1280988960,
    COMPRESSION_JPEG = 1246774599,
    COMPRESSION_FORCEENUMSIZEINT = 2147483647,
};

/// The weight of one source pixel in a resampled pixel (resize filter); ContribStructList holds
/// the contributions of one destination pixel.
struct ContribStruct
{
    int pixel;
    float weight;
};

struct ContribStructList
{
    int n;
    ContribStruct *p;
};

/// The DirectDraw Surface (DDS) file header and its pixel format block.
struct DDS_PIXELFORMAT
{
    unsigned int dwSize;
    unsigned int dwFlags;
    unsigned int dwFourCC;
    unsigned int dwRGBBitCount;
    unsigned int dwRBitMask;
    unsigned int dwGBitMask;
    unsigned int dwBBitMask;
    unsigned int dwABitMask;
};

struct DDS_HEADER
{
    unsigned int dwSize;
    unsigned int dwHeaderFlags;
    unsigned int dwHeight;
    unsigned int dwWidth;
    unsigned int dwPitchOrLinearSize;
    unsigned int dwDepth;
    unsigned int dwMipMapCount;
    unsigned int dwReserved1[11];
    DDS_PIXELFORMAT ddspf;
    unsigned int dwSurfaceFlags;
    unsigned int dwCubemapFlags;
    unsigned int dwReserved2[3];
};

/// The layouts of the DXT1 to DXT5 (S3TC) compressed blocks of 4x4 texels.
class DxtBlock
{
public:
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

    typedef void *GenericBlock;
    struct Dxt1
    {
        typedef DxtBlock::ColorBlock ColorBlockType;
        DxtBlock::ColorBlock colorBlock;
    };

    struct Dxt3
    {
        typedef DxtBlock::ColorBlock ColorBlockType;
        typedef DxtBlock::Dxt3AlphaBlock AlphaBlockType;
        DxtBlock::Dxt3AlphaBlock alphaBlock;
        DxtBlock::ColorBlock colorBlock;
    };

    typedef DxtBlock::Dxt3 Dxt2;
    struct Dxt5
    {
        typedef DxtBlock::ColorBlock ColorBlockType;
        typedef DxtBlock::Dxt5AlphaBlock AlphaBlockType;
        DxtBlock::Dxt5AlphaBlock alphaBlock;
        DxtBlock::ColorBlock colorBlock;
    };

    typedef DxtBlock::Dxt5 Dxt4;
    static const unsigned int Width = 4;
    static const unsigned int Height = 4;
};

/// The functions of an image reader module (one table per file format).
struct ImageReaderVTable
{
    int (*Open)(rw::core::filesys::IFileStream *, ReaderHandle *);
    int (*FrameCount)(ReaderHandle &, int *);
    int (*Meta)(ReaderHandle &, int, Image::Descriptor *, Meta *);
    int (*Read)(ReaderHandle &, int, Image &);
    int (*Close)(ReaderHandle &);
    const IAbout *(*About)();
    int (*Match)(rw::core::filesys::IFileStream *);
};

/// The functions of an image writer module (one table per file format).
struct ImageWriterVTable
{
    int (*Open)(rw::core::filesys::IFileStream *, int, WriterHandle *);
    int (*Write)(WriterHandle &, Image &, Meta *);
    int (*Close)(WriterHandle &);
    const IAbout *(*About)();
};

/// Typed meta elements: a Meta::Element followed by its value; Initialize sets the element's
/// name, data type, size and data pointer.
/// A comment (a string that runs past the end of the struct).
struct MetaElementComment : public Meta::Element
{
    char comment[1];

    void Initialize(char *);
};

/// The frame rate of an animated image.
struct MetaElementFps : public Meta::Element
{
    float fps;

    void Initialize(float);
};

/// A list of hot spots (x, y pairs that run past the end of the struct).
struct MetaElementHotSpot : public Meta::Element
{
    float hotspots[1][2];

    void Initialize(int, float (*)[2]);

    unsigned int GetCount() const;
};

/// The opacity of a Photoshop layer (0 to 255).
struct MetaElementLayerOpacity : public Meta::Element
{
    unsigned char opacity;

    void Initialize(int opa)
    {
        mName = METANAME_PSDLAYEROPACITY;
        mDataType = DATATYPE_UINT8;
        mSize = sizeof(MetaElementLayerOpacity);
        mData = &opacity;
        opacity = static_cast<unsigned char>(opa);
    }
};

/// Whether a Photoshop image is the composite (merged) image rather than a layer.
struct MetaElementPsdCompositeFlag : public Meta::Element
{
    unsigned int compositeFlag;

    void Initialize(unsigned int flag)
    {
        mName = METANAME_PSDCOMPOSITEFLAG;
        mDataType = DATATYPE_BOOL32;
        mSize = sizeof(MetaElementPsdCompositeFlag);
        mData = &compositeFlag;
        compositeFlag = flag;
    }
};

/// The blend mode of a Photoshop layer (the file's blend mode keys: 'dark', 'lite', 'diff',
/// 'mul ', 'scrn', 'over', 'norm').
struct MetaElementPsdLayerBlendMethod : public Meta::Element
{
    enum PsdBlendMethod
    {
        SUBTRACT = 1684107883,
        ADD = 1818850405,
        REMOVE = 1684629094,
        MULTIPLY = 1836411936,
        SCREEN = 1935897198,
        OVERLAY = 1870030194,
        NORMAL = 1852797549,
        PSDBLENDMETHOD = 2147483647,
    };

    MetaElementPsdLayerBlendMethod::PsdBlendMethod blendMethod;

    void Initialize(int method)
    {
        mName = METANAME_PSDLAYERBLENDMETHOD;
        // A 32 bit value, but the binary stores DATATYPE_UINT8 (0) as its type.
        mDataType = DATATYPE_UINT8;
        mSize = sizeof(MetaElementPsdLayerBlendMethod);
        mData = &blendMethod;
        blendMethod = static_cast<PsdBlendMethod>(method);
    }
};

/// Whether a Photoshop layer has its transparency locked.
struct MetaElementPsdTransparencyLockFlag : public Meta::Element
{
    unsigned int transparencyFlag;

    void Initialize(unsigned int flag)
    {
        mName = METANAME_PSDTRANSPARENCYFLAG;
        mDataType = DATATYPE_BOOL32;
        mSize = sizeof(MetaElementPsdTransparencyLockFlag);
        mData = &transparencyFlag;
        transparencyFlag = flag;
    }
};

/// Whether a Photoshop layer is visible.
struct MetaElementPsdVisibleLayerFlag : public Meta::Element
{
    unsigned int visibleFlag;

    void Initialize(unsigned int flag)
    {
        mName = METANAME_PSDVISIBLEFLAG;
        mDataType = DATATYPE_BOOL32;
        mSize = sizeof(MetaElementPsdVisibleLayerFlag);
        mData = &visibleFlag;
        visibleFlag = flag;
    }
};

/// The quality setting of a lossy writer.
struct MetaElementQuality : public Meta::Element
{
    int quality;

    void Initialize(int);
};

/// The signature at the start of a PPM (portable pixmap) file.
struct PPMHEAD
{
    char sig[4];
};

// The PSD file structures (PSDDpiResource, PSDHeaderStruct, PSDINFO, PSDLAYERINFO, PSDResourceBlockHdr) are in
// source\importexport\modules\psd\private_psdcommon.h.

/// A VMX vector viewed as four 32-bit or sixteen 8-bit integers.
union RwImOpVector4Uint32ArrayUnion
{
    unsigned int array[4];
    __vector4 vector;
};

union RwImOpVector4Uint8ArrayUnion
{
    unsigned char array[16];
    __vector4 vector;
};

// The TGA file structures (TGAHeaderStruct, TGAModule) are in source\importexport\modules\tga\private_tgacommon.h.

/// What a walk over a conversion chain does: predict the memory it needs, or convert.
enum WalkType
{
    WALK_PREDICTMEMORY = 0,
    WALK_DOCONVERT = 1,
    WALK_FORCEENUMSIZEINT = 2147483647,
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PSDMETA_H
