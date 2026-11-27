// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private bmp common header of imageoperate_base (5.01.00\source\importexport\modules\bmp): the BMP
/// file format constants the reader (bmpreader.cpp) and the writer (bmpwriter.cpp) share.
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (BB_runtime.imageoperatebase.obj), but
/// no function or line record of the binary comes from it, so no code from it survives. The constants are
/// the values both modules use (render40 moved them here from bmpreader.cpp so the unity TU defines them once).

#ifndef IMAGEOPERATE_BASE_BMP_PRIVATE_BMPCOMMON_H
#define IMAGEOPERATE_BASE_BMP_PRIVATE_BMPCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/// Sizes of the parts of a BMP file header, in bytes.
enum
{
    BMP_FILEHEADERSIZE = 14,        ///< BITMAPFILEHEADER.
    BMP_OS2HEADERSIZE = 12,
    BMP_WINDOWSHEADERSIZE = 40,
    BMP_WINDOWS4HEADERSIZE = 108,
    BMP_BITFIELDSSIZE = 12          ///< The red, green and blue masks after a Windows 3.x header.
};

/// biCompression values.
enum
{
    BMP_BI_RGB = 0,
    BMP_BI_RLE8 = 1,
    BMP_BI_RLE4 = 2,
    BMP_BI_BITFIELDS = 3
};

} // namespace

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_BMP_PRIVATE_BMPCOMMON_H
