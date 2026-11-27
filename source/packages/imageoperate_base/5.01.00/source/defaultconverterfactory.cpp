// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The default converter factory: finds the mover between two image formats in the source format's
/// conversion table (MoverInfo, defined by the pixel mover modules).

#include "rw/graphics/imageoperate/defaultconverterfactory.h"
#include "source/pixelmover/private_pixelmover.h"

namespace rw {
namespace graphics {
namespace imageoperate {

// Applies X to every image format (Image::Format, in enum order); every format has a conversion
// table.
#define IMAGEOPERATE_FOR_EACH_FORMAT(X) \
    X(FORMAT_NA) \
    X(FORMAT_A16B16G16R16) \
    X(FORMAT_A16B16G16R16F) \
    X(FORMAT_A16L16) \
    X(FORMAT_A16R16G16B16) \
    X(FORMAT_A1B5G5R5) \
    X(FORMAT_A1R5G5B5) \
    X(FORMAT_A2B10G10R10) \
    X(FORMAT_A2R10G10B10) \
    X(FORMAT_A2W10V10U10) \
    X(FORMAT_A32B32G32R32F) \
    X(FORMAT_A32R32G32B32F) \
    X(FORMAT_A4L4) \
    X(FORMAT_A4R4G4B4) \
    X(FORMAT_A8) \
    X(FORMAT_A8B8G8R8) \
    X(FORMAT_A8L8) \
    X(FORMAT_A8P8) \
    X(FORMAT_A8R3G3B2) \
    X(FORMAT_A8R8G8B8) \
    X(FORMAT_B8G8R8) \
    X(FORMAT_B8G8R8A8) \
    X(FORMAT_CTX1) \
    X(FORMAT_CxV8U8) \
    X(FORMAT_D15S1) \
    X(FORMAT_D16) \
    X(FORMAT_D24FS8) \
    X(FORMAT_D24S8) \
    X(FORMAT_D24X4S4) \
    X(FORMAT_D24X8) \
    X(FORMAT_D32) \
    X(FORMAT_DXN) \
    X(FORMAT_DXT1) \
    X(FORMAT_DXT1_SWAPPED) \
    X(FORMAT_DXT2) \
    X(FORMAT_DXT2_SWAPPED) \
    X(FORMAT_DXT3) \
    X(FORMAT_DXT3_SWAPPED) \
    X(FORMAT_DXT3A) \
    X(FORMAT_DXT3A_1111) \
    X(FORMAT_DXT4) \
    X(FORMAT_DXT4_SWAPPED) \
    X(FORMAT_DXT5) \
    X(FORMAT_DXT5_SWAPPED) \
    X(FORMAT_DXT5A) \
    X(FORMAT_F16) \
    X(FORMAT_F24S8) \
    X(FORMAT_G16R16) \
    X(FORMAT_G16R16F) \
    X(FORMAT_G32R32F) \
    X(FORMAT_G8B8) \
    X(FORMAT_G8R8) \
    X(FORMAT_G8R8_G8B8) \
    X(FORMAT_INDEX16) \
    X(FORMAT_INDEX32) \
    X(FORMAT_L16) \
    X(FORMAT_L1) \
    X(FORMAT_L4) \
    X(FORMAT_L6V5U5) \
    X(FORMAT_L8) \
    X(FORMAT_MULTI2_ARGB8) \
    X(FORMAT_P4) \
    X(FORMAT_P4HH) \
    X(FORMAT_P4HL) \
    X(FORMAT_P8) \
    X(FORMAT_P8H) \
    X(FORMAT_Q16W16V16U16) \
    X(FORMAT_Q4W4V4U4) \
    X(FORMAT_Q8W8V8U8) \
    X(FORMAT_R16F) \
    X(FORMAT_R32F) \
    X(FORMAT_R3G3B2) \
    X(FORMAT_R4G4B4) \
    X(FORMAT_R4G4B4A4) \
    X(FORMAT_R5G5B5A1) \
    X(FORMAT_R5G6B5) \
    X(FORMAT_R6G5B5) \
    X(FORMAT_R8B8) \
    X(FORMAT_R8G8_B8G8) \
    X(FORMAT_R8G8B8) \
    X(FORMAT_R8G8B8A8) \
    X(FORMAT_UYVY) \
    X(FORMAT_V16U16) \
    X(FORMAT_V8U8) \
    X(FORMAT_X1R5G5B5) \
    X(FORMAT_X4R4G4B4) \
    X(FORMAT_X8B8G8R8) \
    X(FORMAT_X8L8V8U8) \
    X(FORMAT_X8R8G8B8) \
    X(FORMAT_YUY2) \
    X(FORMAT_YV12) \
    X(FORMAT_Z16) \
    X(FORMAT_Z24) \
    X(FORMAT_Z32)

// Each table is an explicit specialization defined by its pixel mover module, later in the bulk unit:
// declared here, ahead of the uses below, as standard C++ requires (VC8 accepted them afterwards).
#define IMAGEOPERATE_DECLARE_MOVER_INFO(f) template <> ImageFormatMoverPair MoverInfo<Image::f>::DestinationMovers[]; template <> unsigned int MoverInfo<Image::f>::NumDestinationMovers;
IMAGEOPERATE_FOR_EACH_FORMAT(IMAGEOPERATE_DECLARE_MOVER_INFO)
#undef IMAGEOPERATE_DECLARE_MOVER_INFO











/**
  \brief Constructs the factory.
*/
// 0x8345C6C8
DefaultConverterFactory::DefaultConverterFactory()
{
}







/// Gets the number of formats a format converts to: its conversion table's size (0 if unknown).
// 0x83445F58
unsigned int DefaultConverterFactory::GetNumDestinationFormats(Image::Format format) const
{
    switch (format)
    {
#define IMAGEOPERATE_NUM_DESTINATION_MOVERS(f) case Image::f: return MoverInfo<Image::f>::NumDestinationMovers;
        IMAGEOPERATE_FOR_EACH_FORMAT(IMAGEOPERATE_NUM_DESTINATION_MOVERS)
#undef IMAGEOPERATE_NUM_DESTINATION_MOVERS
        default:
            return 0;
    }
}


/// Finds the mover from srcformat to dstformat (NULL when the source format's table has none).
// 0x83446A20
const MoverContainer *DefaultConverterFactory::GetMoverFunction(Image::Format srcformat, Image::Format dstformat)
{
    ImageFormatMoverPair *movers = NULL;

    switch (srcformat)
    {
#define IMAGEOPERATE_DESTINATION_MOVERS(f) case Image::f: movers = MoverInfo<Image::f>::DestinationMovers; break;
        IMAGEOPERATE_FOR_EACH_FORMAT(IMAGEOPERATE_DESTINATION_MOVERS)
#undef IMAGEOPERATE_DESTINATION_MOVERS
        default:
            break;
    }

    // The table's size comes through the (virtual) GetNumDestinationFormats.
    const unsigned int numMovers = GetNumDestinationFormats(srcformat);
    ImageFormatMoverPair *pair = NULL;

    for (unsigned int i = 0; i < numMovers; ++i)
    {
        if (movers[i].dstFormat == dstformat)
        {
            pair = &movers[i];
            break;
        }
    }

    return (pair != NULL) ? &pair->dstMover : NULL;
}






/**
  \brief Refuses to add a mover: the default factory's tables are fixed.
*/
// 0x83447570
void DefaultConverterFactory::AddMoverPair(Image::Format /* srcformat */, Image::Format /* dstformat */, const MoverContainer * /* mover */)
{
    // The tables are compiled in; new converters can only be added to a pipeline.

    rwASSERTM(false, ("You cannot add mover pairs to the default converter factory. You can only dynamically add new converters in the pipeline."));
}

#undef IMAGEOPERATE_FOR_EACH_FORMAT

} // namespace imageoperate
} // namespace graphics
} // namespace rw
