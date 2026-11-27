// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ImageOperate's bulk-build unit (BB_runtime.imageoperatebase.obj): file-local constants the PDB
/// gives no source file, and the list of the compiler-generated functions it attributes to the unit.

// The definitions the PDB gives this unit without a source line are in their sources: OneOver255 and
// AlphaTransparentThresh128F to packages/imageoperate_base/5.01.00/source/filter/modules/blend/blend.cpp.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\imageoperate_base\5.01.00\xenon-vc-dev-debug-opt\build\source\bb_runtime.imageoperatebase.cpp (PDB): the 112 sources below, in ALPHA order (guide\bulk.md: the files
// directly in source\ first, then every deeper file by full path).
#include "packages/imageoperate_base/5.01.00/source/argb.cpp"
#include "packages/imageoperate_base/5.01.00/source/convert.cpp"
#include "packages/imageoperate_base/5.01.00/source/defaultconverterfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/defaultreaderfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/defaultwriterfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/iabout.cpp"
#include "packages/imageoperate_base/5.01.00/source/iconverterfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/ifilterabout.cpp"
#include "packages/imageoperate_base/5.01.00/source/image.cpp"
#include "packages/imageoperate_base/5.01.00/source/imagearenainitialize.cpp"
#include "packages/imageoperate_base/5.01.00/source/imagedescriptor.cpp"
#include "packages/imageoperate_base/5.01.00/source/imageformatinfo.cpp"
#include "packages/imageoperate_base/5.01.00/source/imagelist.cpp"
#include "packages/imageoperate_base/5.01.00/source/ireaderfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/isupportedformats.cpp"
#include "packages/imageoperate_base/5.01.00/source/iwriterfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/manager.cpp"
#include "packages/imageoperate_base/5.01.00/source/meta.cpp"
#include "packages/imageoperate_base/5.01.00/source/metabuilder.cpp"
#include "packages/imageoperate_base/5.01.00/source/pipelineconverterfactory.cpp"
#include "packages/imageoperate_base/5.01.00/source/converter/comparedescriptor.cpp"
#include "packages/imageoperate_base/5.01.00/source/core/texelblock.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/blend/blend.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/blend/rectangle.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/blur/blur.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/clear/clear.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/colorreduce/colorreduce.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/colorreduce/pq.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/colorreduce/quant4d.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/contrast/contrast.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/copyrectangle/copyrectangle.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/crop/crop.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/dropshadow/dropshadow.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/dxtcompress/dxtcommon.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/dxtcompress/dxtcompress.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/flip/flip.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/gamma/gamma.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/grey/grey.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/halfalpha/halfalpha.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/invert/invert.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/maprectangle/maprectangle.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/mipmapscreate/mipmapscreate.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/outline/outline.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/psnr/psnr.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/remap/remap.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/resize/resize.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/rotate/rotate.cpp"
#include "packages/imageoperate_base/5.01.00/source/filter/modules/shrink/shrink.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/bif/bifreader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/bif/bifwriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/bmp/bmpreader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/bmp/bmpwriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/dds/ddscommon.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/dds/ddsreader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/dds/ddswriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/ppm/ppmreader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/ppm/ppmwriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/psd/psdreader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/psd/psdwriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/raw/rawreader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/raw/rawwriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/tga/tgareader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/modules/tga/tgawriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/rwimagereader.cpp"
#include "packages/imageoperate_base/5.01.00/source/importexport/rwimagewriter.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma16b16g16r16.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma16b16g16r16f.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma16r16g16b16.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma1b5g5r5.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma1r5g5b5.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma2r10g10b10.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma32b32g32r32f.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma32r32g32b32f.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma4l4.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma4r4g4b4.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma8b8g8r8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma8l8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froma8r8g8b8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromb8g8r8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromb8g8r8a8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxn.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt1.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt1_swapped.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt2.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt3.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt3_swapped.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt4.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt5.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromdxt5_swapped.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromg16r16f.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromindex32.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froml4.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froml6v5u5.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/froml8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromnotimplemented.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromp4.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromp4hh.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromp4hl.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromp8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromp8h.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromr4g4b4a4.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromr5g6b5.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromr8g8_b8g8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromr8g8b8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromr8g8b8a8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromuyvy.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromx8l8v8u8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromx8r8g8b8.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromyuy2.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/fromyv12.cpp"
#include "packages/imageoperate_base/5.01.00/source/pixelmover/real16.cpp"

// (BB_runtime.imageoperatebase.h held only IConvertCache, now in source/convert.cpp.)


// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83445458: rw::graphics::imageoperate::IConvertCache::IConvertCache (compiler-generated)
// 0x83445F48: rw::graphics::imageoperate::IConverterFactory::IConverterFactory (compiler-generated)
// 0x834475D8: rw::graphics::imageoperate::IReaderFactory::IReaderFactory (compiler-generated)
// 0x83447638: rw::graphics::imageoperate::IWriterFactory::IWriterFactory (compiler-generated)
// 0x834476A0: rw::graphics::imageoperate::Image::Data::~Data (compiler-generated)
// 0x834476A8: rw::graphics::imageoperate::Image::Data::Data(const rw::graphics::imageoperate::Image::Data &) (compiler-generated)
// 0x83447748: rw::graphics::imageoperate::Image::Data::operator=(const rw::graphics::imageoperate::Image::Data &) (compiler-generated)
// 0x8344E8A8: `anonymous namespace'::DxtSourceVec3::DxtSourceVec3 (compiler-generated)
// 0x8344E8B0: `anonymous namespace'::ProjectedSource::ProjectedSource (compiler-generated)
// 0x83451B10: rw::graphics::imageoperate::IAbout::IAbout (compiler-generated)
// 0x8345C6D8: rw::graphics::imageoperate::DefaultConverterFactory::~DefaultConverterFactory (compiler-generated)
// 0x8345C740: rw::graphics::imageoperate::DefaultReaderFactory::~DefaultReaderFactory (compiler-generated)
// 0x8345C8F8: rw::graphics::imageoperate::DefaultWriterFactory::~DefaultWriterFactory (compiler-generated)
// 0x8345CA60: rw::graphics::imageoperate::Image::Data::Data (compiler-generated)
// 0x8345EB10: rw::graphics::imageoperate::IFilterAbout::IFilterAbout (compiler-generated)
// 0x8345FB28: `anonymous namespace'::BlurAbout::BlurAbout (compiler-generated)
// 0x8345FD38: `anonymous namespace'::ClearAbout::ClearAbout (compiler-generated)
// 0x8345FF58: `anonymous namespace'::ColorReduceAbout::ColorReduceAbout (compiler-generated)
// 0x834603B8: `anonymous namespace'::ContrastAbout::ContrastAbout (compiler-generated)
// 0x83460510: `anonymous namespace'::CopyRectangleAbout::CopyRectangleAbout (compiler-generated)
// 0x83460768: `anonymous namespace'::CropAbout::CropAbout (compiler-generated)
// 0x83460C08: `anonymous namespace'::DropShadowAbout::DropShadowAbout (compiler-generated)
// 0x83462A20: `anonymous namespace'::DxtBlockInfo::DxtBlockInfo (compiler-generated)
// 0x83462A48: `anonymous namespace'::DxtBlockInfo::~DxtBlockInfo (compiler-generated)
// 0x83462CA0: `anonymous namespace'::DxtCompressAbout::DxtCompressAbout (compiler-generated)
// 0x83462E48: rw::graphics::imageoperate::`anonymous namespace'::FlipAbout::FlipAbout (compiler-generated)
// 0x83463100: `anonymous namespace'::GammaAbout::GammaAbout (compiler-generated)
// 0x83463298: `anonymous namespace'::GreyAbout::GreyAbout (compiler-generated)
// 0x83463408: `anonymous namespace'::HalfAlphaAbout::HalfAlphaAbout (compiler-generated)
// 0x83463610: `anonymous namespace'::InvertAbout::InvertAbout (compiler-generated)
// 0x83464570: rw::graphics::imageoperate::`anonymous namespace'::MapRectangleAbout::MapRectangleAbout (compiler-generated)
// 0x83464988: `anonymous namespace'::OutlineAbout::OutlineAbout (compiler-generated)
// 0x83464D58: `anonymous namespace'::PsnrAbout::PsnrAbout (compiler-generated)
// 0x83464EA8: `anonymous namespace'::RemapAbout::RemapAbout (compiler-generated)
// 0x834656D8: rw::graphics::imageoperate::`anonymous namespace'::ResizeAbout::ResizeAbout (compiler-generated)
// 0x834658F8: rw::graphics::imageoperate::`anonymous namespace'::RotateAbout::RotateAbout (compiler-generated)
// 0x83465BC8: `anonymous namespace'::ShrinkAbout::ShrinkAbout (compiler-generated)
// 0x83465D18: rw::graphics::imageoperate::BifAbout::BifAbout (compiler-generated)
// 0x83465E28: rw::graphics::imageoperate::BifAbout::~BifAbout (compiler-generated)
// 0x83465EE8: rw::graphics::imageoperate::BmpAbout::BmpAbout (compiler-generated)
// 0x83465FE8: rw::graphics::imageoperate::BmpAbout::~BmpAbout (compiler-generated)
// 0x83466420: rw::graphics::imageoperate::DdsAbout::DdsAbout (compiler-generated)
// 0x834665F8: rw::graphics::imageoperate::DdsAbout::~DdsAbout (compiler-generated)
// 0x83466988: rw::graphics::imageoperate::PpmAbout::PpmAbout (compiler-generated)
// 0x83466A98: rw::graphics::imageoperate::PpmAbout::~PpmAbout (compiler-generated)
// 0x83466AF0: rw::graphics::imageoperate::PsdAbout::PsdAbout (compiler-generated)
// 0x83466BF0: rw::graphics::imageoperate::PsdAbout::~PsdAbout (compiler-generated)
// 0x83467250: rw::graphics::imageoperate::`anonymous namespace'::PSDDecodeBuffers::PSDDecodeBuffers (compiler-generated)
// 0x834673E8: rw::graphics::imageoperate::RawAbout::RawAbout (compiler-generated)
// 0x834674F8: rw::graphics::imageoperate::RawAbout::~RawAbout (compiler-generated)
// 0x83467550: rw::graphics::imageoperate::TgaAbout::TgaAbout (compiler-generated)
// 0x83467650: rw::graphics::imageoperate::TgaAbout::~TgaAbout (compiler-generated)
// 0x834710C0: `anonymous namespace'::BlendAbout::BlendAbout (compiler-generated)
