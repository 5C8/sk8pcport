// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private PSD common header of imageoperate_base: what the PSD reader and writer share.
///
/// The PDB names it in the file list of BB_runtime.imageoperatebase.obj. gPlaneOffsets is its one known
/// item: a file static with a single copy in the binary (0x8235AB28, among the reader's literals) that
/// both psdreader.cpp and psdwriter.cpp use, so it came from a header the two share in the unity build.

#ifndef IMAGEOPERATE_BASE_PSD_PRIVATE_PSDCOMMON_H
#define IMAGEOPERATE_BASE_PSD_PRIVATE_PSDCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

/// An integer of the file at p: PSD files are big-endian like the platform, so a plain load or store.
#define PSD_INT32(p) (*reinterpret_cast<int *>(p))
#define PSD_UINT32(p) (*reinterpret_cast<unsigned int *>(p))
#define PSD_INT16(p) (*reinterpret_cast<short *>(p))
#define PSD_UINT16(p) (*reinterpret_cast<unsigned short *>(p))

namespace rw {
namespace graphics {
namespace imageoperate {

struct PSDLAYERINFO;

/// Photoshop (PSD) file structures: the resolution resource, the file header and the resource
/// block header as raw big-endian bytes, and what the PSD reader decodes (PSDINFO for the
/// file, PSDLAYERINFO for each layer).
struct PSDDpiResource
{
    char xdpi[4];
    char xmeasure[2];
    char xflag[2];
    char ydpi[4];
    char ymeasure[2];
    char yflag[2];
};

struct PSDHeaderStruct
{
    char signature[4];
    char version[2];
    char reserved[6];
    char channels[2];
    char rows[4];
    char columns[4];
    char depth[2];
    char mode[2];
};

struct PSDINFO
{
    int width;
    int height;
    short depth;
    short channels;
    short mode;
    unsigned char pal[768];
    int imgoffset;
    int dpi;
    int numlayers;
    PSDLAYERINFO *layerinfo;
    unsigned char *data;
    int packed;
    int numhotspots;
    int hotspottbl[512][2];
    bool valuesset;
};

struct PSDLAYERINFO
{
    int top;
    int left;
    int bottom;
    int right;
    int offsets[4];
    short channels;
    char name[255];
    unsigned char *data;
    int packed;
    unsigned char flags;
    unsigned char opacity;
    int blendmethod;
    bool hasAlpha;
};

struct PSDResourceBlockHdr
{
    char signature[4];
    char identifier[2];
    char name[2];
    char length[4];
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

/// PSD file-format constants.
namespace {

/// The four-character codes of the file ('8BIM' resource and block signature, 'luni' Unicode layer name).
enum
{
    PSD_SIGNATURE_8BPS = 0x38425053,     ///< The file signature.
    PSD_SIGNATURE_8BIM = 0x3842494D,
    PSD_KEY_LUNI = 0x6C756E69
};

/// The image resource IDs the reader uses: the resolution info and the path ranges whose knots become
/// hot spots (saved paths 2000 to 2998, and the working path).
enum
{
    PSD_RESOURCE_RESOLUTIONINFO = 1005,
    PSD_RESOURCE_WORKINGPATH = 1025,
    PSD_RESOURCE_PATHFIRST = 2000,
    PSD_RESOURCE_PATHEND = 2999     ///< One past the last saved path.
};

/// The colour modes of a PSD file (PSDINFO::mode).
enum
{
    PSD_MODE_BITMAP = 0,
    PSD_MODE_GREYSCALE = 1,
    PSD_MODE_INDEXED = 2,
    PSD_MODE_RGB = 3,
    PSD_MODE_CMYK = 4,
    PSD_MODE_MULTICHANNEL = 7,
    PSD_MODE_DUOTONE = 8,
    PSD_MODE_LAB = 9
};

/// The compression of a channel's data.
enum
{
    PSD_COMPRESSION_RAW = 0,
    PSD_COMPRESSION_RLE = 1     ///< PackBits, with a table of the packed size of each row first.
};

} // namespace

/// The byte of an interleaved 8 bit pixel that holds each PSD channel (0 red, 1 green, 2 blue, 3 alpha).
static const int gPlaneOffsets[4] = { 2, 1, 0, 3 };

#endif // IMAGEOPERATE_BASE_PSD_PRIVATE_PSDCOMMON_H
