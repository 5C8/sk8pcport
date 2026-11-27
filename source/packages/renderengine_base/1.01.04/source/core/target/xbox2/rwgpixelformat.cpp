// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 pixel format queries: a renderengine::PixelFormat is a D3DFORMAT word, whose low bits hold
/// the GPU texture format the XDK's XG helpers classify.

#include "renderengine/pixelformat.h"

#include <xtl.h>
#include <xgraphics.h>

namespace renderengine {

/**
  \brief Whether a pixel format is compressed: the block compressed (DXT, DXN, CTX1, DXT3A/5A) and the
  other formats XGIsCompressedFormat counts (the packed YUV and the 32-bit-as-8 formats).
  \param format  The pixel format.
  \return        true for a compressed format.
*/
// 0x833FAA50
bool PixelFormatIsCompressed(PixelFormat format)
{
    return XGIsCompressedFormat(static_cast<D3DFORMAT>(format)) != FALSE;
}

/**
  \brief The number of bits per pixel of a pixel format.
  \param format  The pixel format.
  \return        The bits per pixel of its GPU texture format.
*/
// 0x833FAB58
unsigned char PixelFormatGetDepth(PixelFormat format)
{
    return static_cast<unsigned char>(XGBitsPerPixelFromGpuFormat(XGGetGpuFormat(static_cast<D3DFORMAT>(format))));
}

} // namespace renderengine
