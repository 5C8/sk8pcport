// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Helpers of the PSD image reader (psdreader.cpp, anonymous namespace): colour space conversion,
/// header validation, format choice, decode buffers, and the decoding of channels, lines, the
/// composite image, layers and the palette.

#ifndef RW_GRAPHICS_IMAGEOPERATE_PSDREADER_H
#define RW_GRAPHICS_IMAGEOPERATE_PSDREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace core {
namespace filesys {

class IFileStream;

} // namespace filesys
} // namespace core
} // namespace rw

namespace rw {
namespace graphics {
namespace imageoperate {

struct PSDHeaderStruct;
struct PSDINFO;

namespace {

struct PSDDecodeBuffers;

void XYZToRGB(const float X, const float Y, const float Z, int &R, int &G, int &B);

void LabToRGB(const int L, const int a, const int b, int &R, int &G, int &B);

void CMYKToRGB(const float C, const float M, const float Y, const float K, int &R, int &G, int &B);

bool SwapHeaderAndValidate(PSDINFO *psd, PSDHeaderStruct &psdheader);

void IdentifyFormat(Image::Format &format, Image::Format &palformat, int channels, int depth, int mode);

bool AllocateBuffers(int width, int height, int depth, PSDDecodeBuffers &buf);

void FreeBuffers(PSDDecodeBuffers &buf);

void DecodePacked(PSDDecodeBuffers &buf, rw::core::filesys::IFileStream *file, int width, int row, PSDINFO *psd);

void ProcessLine(int channel, PSDDecodeBuffers &buf, int width, int row, int bypp, Image::Locked &lock, PSDINFO *psd, bool fillAlpha);

void ConvertUnsupportedFormats(int width, int height, Image::Locked &lock, PSDINFO *psd);

void ProcessChannel(int chan, bool packed, PSDDecodeBuffers &buf, rw::core::filesys::IFileStream *file, int width, int height, int bypp, Image::Locked &lock, PSDINFO *psd, bool fillAlpha);

bool ReadComposite(PSDINFO *psd, rw::core::filesys::IFileStream *file, Image::Locked &lock, Image &image);

bool ReadLayer(PSDINFO *psd, rw::core::filesys::IFileStream *file, Image::Locked &lock, Image &image, int layernum);

bool ReadPalette(Image &image, Image::Locked &lock, PSDINFO *psd);

} // namespace
} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PSDREADER_H
