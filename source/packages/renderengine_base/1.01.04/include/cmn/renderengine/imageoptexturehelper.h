// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::CopyToTexture: copies a mip level of an imageoperate image into a texture.

#ifndef RENDERENGINE_IMAGEOPTEXTUREHELPER_H
#define RENDERENGINE_IMAGEOPTEXTUREHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/image.h"

namespace renderengine {

class Texture;

bool CopyToTexture(Texture *texture, const rw::graphics::imageoperate::Image &image, unsigned int mipLevel);

} // namespace renderengine

#endif // RENDERENGINE_IMAGEOPTEXTUREHELPER_H
