// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The frame geometry instance (FRAMEINFO_INSTANCE) of the VP6 post-processor: the offsets of the first visible
/// pixel of each plane inside a reconstruction buffer, derived from the picture size and strides.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (parameter and local
/// names are Skate 2's and Skate It's). Only the frame geometry functions are linked; this version of the library has
/// no post-processing filters.

#include "vp6/type_aliases.h"

#include <string.h>

#include "postp.h"
#include "postproc_if.h"
#include "duck_mem.h"

/**
  \brief Derives the frame geometry from a configuration: the fragment counts, the strides, the luma border (the
         part of the stride beyond the picture, split between both sides; the chroma border is half of it) and
         the offsets of the first visible pixel of the Y, U and V planes in a reconstruction buffer, whose planes
         follow one another, each with its border above, below and on both sides.
  \param ppi                The frame geometry.
  \param ConfigurationInit  The configuration (picture size and strides).
*/
// 0x83CD0AE8
void ChangeFrameInfoConfiguration(FRAMEINFO_INSTANCE *ppi, CONFIG_TYPE *ConfigurationInit)
{
    unsigned int UVBorder;

    ppi->HFragments = ConfigurationInit->VideoFrameWidth / 8;
    ppi->VFragments = ConfigurationInit->VideoFrameHeight / 8;
    ppi->YStride = ConfigurationInit->YStride;
    ppi->UVStride = ConfigurationInit->UVStride;
    ppi->MVBorder = (ppi->YStride - 8 * ppi->HFragments) / 2;
    UVBorder = ppi->MVBorder / 2;

    // Below MVBorder rows of border and right of MVBorder columns.
    ppi->ReconYDataOffset = ppi->MVBorder * ppi->YStride + ppi->MVBorder;

    // After the bordered Y plane, below and right of the chroma border.
    ppi->ReconUDataOffset = (ConfigurationInit->VideoFrameHeight + 2 * ppi->MVBorder) * ppi->YStride
                          + UVBorder * ppi->UVStride + UVBorder;

    // After the bordered Y and U planes.
    ppi->ReconVDataOffset = (ConfigurationInit->VideoFrameHeight + 2 * ppi->MVBorder) * ppi->YStride
                          + (ConfigurationInit->VideoFrameHeight / 2 + ppi->MVBorder) * ppi->UVStride
                          + UVBorder * ppi->UVStride + UVBorder;
}

/**
  \brief Creates a frame geometry instance for a configuration.
  \param ConfigurationInit  The configuration.
  \return                   The instance, or 0 when the allocation failed.
*/
// 0x83CD0B90
FRAMEINFO_INSTANCE *CreateFrameInfoInstance(CONFIG_TYPE *ConfigurationInit)
{
    FRAMEINFO_INSTANCE *ppi;

    ppi = (FRAMEINFO_INSTANCE *)duck_malloc(sizeof(FRAMEINFO_INSTANCE), DMEM_GENERAL);
    if (ppi)
    {
        memset((void *)ppi, 0, sizeof(FRAMEINFO_INSTANCE));
        ChangeFrameInfoConfiguration(ppi, ConfigurationInit);
    }

    return ppi;
}

/**
  \brief Deletes a frame geometry instance.
  \param ppi  The instance; cleared.
*/
// 0x83CD0BF8
void DeleteFrameInfoInstance(FRAMEINFO_INSTANCE **ppi)
{
    if (*ppi)
    {
        duck_free(*ppi);
        *ppi = 0;
    }
}
