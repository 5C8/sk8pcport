// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The image reader front end: ImageReader, which opens a file with the reader module that matches it
/// and reads through that module's function table, and ModuleIDIterator over the reader factory's
/// module IDs (both defined in source/importexport/rwimagereader.cpp).
///
/// The PDB names this header in the file lists of 6 modules (BB_runtime.imageoperatebase.obj, Pch.obj,
/// messagedefs.obj, pegasus_lib.obj, be_lib.obj, fe_lib.obj); it keeps no line records, so its layout is a
/// reconstruction (render41: the declarations the generator had put in source/importexport/rwimagereader.h).

#ifndef IMAGEOPERATE_BASE_IMAGEOPERATE_IMAGEREADER_H
#define IMAGEOPERATE_BASE_IMAGEOPERATE_IMAGEREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/detail/iemodule.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class IAbout;
class Meta;

/// Reads an image file: Open picks the reader module whose Match is most confident about the file
/// and copies its function table into the handle; FrameCount, ReadMeta, Read, Close and About go
/// through that table. The binary has only ImageReader<0x7F000000>.
template <int N>
class ImageReader
{
    ReaderHandle mHandle;

public:
    ImageReader();

    int Open(rw::core::filesys::IFileStream *file);

    int FrameCount(int *framecount);

    int ReadMeta(int framenum, Image::Descriptor *imageDescriptor, Meta *meta);

    int Read(int framenum, Image &image);

    int Close();

    static const IAbout *About(unsigned int id);

    const IAbout *About();

    static unsigned int Match(rw::core::filesys::IFileStream *file, int *confidence);
};

/// Iterates over the reader factory's module IDs, from GetNumModules() (begin) down to 0 (end).
class ModuleIDIterator
{
    unsigned int mCurID;

public:
    static ModuleIDIterator begin();

    static ModuleIDIterator end();

    ModuleIDIterator(unsigned int id);

    ModuleIDIterator operator++(int);

    ModuleIDIterator operator++();

    unsigned int operator*();

    unsigned int operator->();

    bool operator==(const ModuleIDIterator &other);

    bool operator!=(const ModuleIDIterator &other);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_IMAGEOPERATE_IMAGEREADER_H
