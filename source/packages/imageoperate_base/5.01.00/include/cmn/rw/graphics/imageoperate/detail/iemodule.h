// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The import/export module interface: the functions every image reader and writer module defines
/// (one explicit specialization per module ID), which fill the modules' ImageReaderVTable and
/// ImageWriterVTable entries.
///
/// The PDB names this header in the file lists of the 6 modules that open the image reader and writer
/// (BB_runtime.imageoperatebase.obj, Pch.obj, messagedefs.obj, pegasus_lib.obj, be_lib.obj, fe_lib.obj);
/// it keeps no line records, so its layout is a reconstruction (render41: the declarations the generator
/// had put in source/importexport/rwimagereader.h and rwimagewriter.h).

#ifndef IMAGEOPERATE_BASE_DETAIL_IEMODULE_H
#define IMAGEOPERATE_BASE_DETAIL_IEMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"

namespace rw {
namespace graphics {
namespace imageoperate {

class IAbout;
class Image;
class Meta;

/// The module ID that stands for any module: ImageReader<ANY> picks the reader by Match, and no
/// writer can be opened with it (the asserts name it "ANY"; no symbol in the binary).
enum { ANY = 0x7F000000 };

// The functions of an image reader module, the entries of its ImageReaderVTable: each module
// (tgareader.cpp, rawreader.cpp, ddsreader.cpp, ppmreader.cpp, bmpreader.cpp, psdreader.cpp,
// bifreader.cpp) specializes them for its module ID, and defaultreaderfactory.cpp builds the tables.
// About<ID> also fills the module's writer table.
template <int ID> int ReadOpen(rw::core::filesys::IFileStream *file, ReaderHandle *handle);
template <int ID> int ReadFrameCount(ReaderHandle &handle, int *framecount);
template <int ID> int ReadMeta(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta *meta);
template <int ID> int Read(ReaderHandle &handle, int framenum, Image &image);
template <int ID> int ReadClose(ReaderHandle &handle);
template <int ID> const IAbout *About();
template <int ID> int ReadMatch(rw::core::filesys::IFileStream *file);

// The functions of an image writer module, the entries of its ImageWriterVTable: each module
// (tgawriter.cpp, rawwriter.cpp, ddswriter.cpp, ppmwriter.cpp, bmpwriter.cpp, psdwriter.cpp,
// bifwriter.cpp) specializes them for its module ID, and defaultwriterfactory.cpp builds the tables.
// The About<ID> entry is the reader's.
template <int ID> int WriteOpen(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle);
template <int ID> int Write(WriterHandle &handle, Image &image, Meta *meta);
template <int ID> int WriteClose(WriterHandle &handle);

// The modules' explicit specializations, declared before their first use: the bulk unit compiles
// defaultreaderfactory.cpp and defaultwriterfactory.cpp (which take their addresses) before the
// modules, and naming a specialization not yet declared would instantiate the primary template there
// (MSVC C2908 at the module's definition).
#define IEMODULE_DECLARE_MODULE(ID)                                                                            \
    template <> int ReadOpen<ID>(rw::core::filesys::IFileStream *file, ReaderHandle *handle);                \
    template <> int ReadFrameCount<ID>(ReaderHandle &handle, int *framecount);                               \
    template <> int ReadMeta<ID>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta *meta); \
    template <> int Read<ID>(ReaderHandle &handle, int framenum, Image &image);                              \
    template <> int ReadClose<ID>(ReaderHandle &handle);                                                     \
    template <> const IAbout *About<ID>();                                                                   \
    template <> int ReadMatch<ID>(rw::core::filesys::IFileStream *file);                                    \
    template <> int WriteOpen<ID>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle); \
    template <> int Write<ID>(WriterHandle &handle, Image &image, Meta *meta);                               \
    template <> int WriteClose<ID>(WriterHandle &handle);

IEMODULE_DECLARE_MODULE(1)      // TGA (tgareader.cpp, tgawriter.cpp)
IEMODULE_DECLARE_MODULE(2)      // RAW (rawreader.cpp, rawwriter.cpp)
IEMODULE_DECLARE_MODULE(3)      // DDS (ddsreader.cpp, ddswriter.cpp)
IEMODULE_DECLARE_MODULE(4)      // PPM (ppmreader.cpp, ppmwriter.cpp)
IEMODULE_DECLARE_MODULE(5)      // BMP (bmpreader.cpp, bmpwriter.cpp)
IEMODULE_DECLARE_MODULE(9)      // PSD (psdreader.cpp, psdwriter.cpp)
IEMODULE_DECLARE_MODULE(10)     // BIF (bifreader.cpp, bifwriter.cpp)

#undef IEMODULE_DECLARE_MODULE

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_DETAIL_IEMODULE_H
