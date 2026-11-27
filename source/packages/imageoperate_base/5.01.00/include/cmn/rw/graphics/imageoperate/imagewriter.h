// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The image writer front end: ImageWriter, which writes a file through the function table of the
/// writer module chosen by ID (defined in source/importexport/rwimagewriter.cpp).
///
/// The PDB names this header in the file lists of 6 modules (BB_runtime.imageoperatebase.obj, Pch.obj,
/// messagedefs.obj, pegasus_lib.obj, be_lib.obj, fe_lib.obj); it keeps no line records, so its layout is a
/// reconstruction (render41: the declarations the generator had put in source/importexport/rwimagewriter.h).

#ifndef IMAGEOPERATE_BASE_IMAGEOPERATE_IMAGEWRITER_H
#define IMAGEOPERATE_BASE_IMAGEOPERATE_IMAGEWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/detail/iemodule.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class IAbout;
class Image;
class Meta;

/// Writes an image file: Open copies the function table of the writer module with the given ID
/// (never ANY) into the handle and opens the file through it; Write, Close and About go through
/// that table. The binary has only ImageWriter<0x7F000000>.
template <int N>
class ImageWriter
{
    WriterHandle mHandle;

public:
    ImageWriter();

    int Open(rw::core::filesys::IFileStream *file, int framecount, unsigned int id);

    int Write(Image &image, Meta *meta);

    int Close();

    static const IAbout *About(unsigned int id);

    const IAbout *About();
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_IMAGEOPERATE_IMAGEWRITER_H
