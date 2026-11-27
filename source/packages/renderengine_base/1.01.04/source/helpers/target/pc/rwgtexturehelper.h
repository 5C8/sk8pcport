// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::PixelBufferHelper, PC target (twin of target/xbox2/rwgtexturehelper.h): reads the pixels of a pixel
/// buffer back as linear data.

#ifndef SOURCE_HELPERS_TARGET_PC_RWGTEXTUREHELPER_H
#define SOURCE_HELPERS_TARGET_PC_RWGTEXTUREHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/pixelbuffer.h"

namespace renderengine {

/// Views a PixelBuffer (never constructed itself) to read its pixels back: GetLinearBufferSize is the
/// size of the data in linear layout, Extract resolves the buffer into a temporary texture and copies
/// that out with TextureHelper::Extract.
class PixelBufferHelper : public PixelBuffer
{
public:
    unsigned int GetLinearBufferSize() const;

    bool Extract(void *pixelData, unsigned int size);

private:
    PixelBufferHelper(const PixelBufferHelper &);

    PixelBufferHelper();

    ~PixelBufferHelper();
};

} // namespace renderengine

#endif // SOURCE_HELPERS_TARGET_PC_RWGTEXTUREHELPER_H
