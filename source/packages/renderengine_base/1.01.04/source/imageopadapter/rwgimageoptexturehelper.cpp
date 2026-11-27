// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::CopyToTexture: copies one mip level of an imageoperate image (plain, cube map or
/// volume) into a texture of the same size and type.
///
/// The asserts and messages carry the line numbers they had in the original source (the binary's
/// __LINE__ values); a #line directive in front of each one sets them.

#include "renderengine/imageoptexturehelper.h"
#include "renderengine/texturehelper.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/result.h"

namespace renderengine {

using rw::graphics::imageoperate::Convert;
using rw::graphics::imageoperate::Image;
using rw::graphics::imageoperate::RW_SUCCEEDED;

/**
  \brief Copies one mip level of an image into a texture: every face of a cube map, the slices of a
         volume, or the single surface of a plain image. The image must be in host byte order and the
         texture must have the image's size and a matching type.
  \param texture   The texture.
  \param image     The image.
  \param mipLevel  The mip level to copy (the same level of image and texture).
  \return          False when the sizes or types do not match or a level could not be locked or
                   filled (as shipped, a failed fill of a plain image still returns true).
*/
// 0x8340BDB8
bool CopyToTexture(Texture *texture, const rw::graphics::imageoperate::Image &image, unsigned int mipLevel)
{
    int result = -1;
    unsigned char face = Image::CUBEFACES_FIRST;
    Image::Locked lock;

#line 93
    rwASSERTM(!Convert::EndianSwapRequired(image, Image::ENDIAN_HOST), ("For xbox2 target devices, the image must be in host endian-ness before copying a raster"));
#line 99
    rwASSERTM(mipLevel < image.GetNumMipmapLevels(), ("Mipmap level to copy exceeds the number of mipmap levels in the image."));
#line 101
    rwASSERTM((texture->GetNumMipLevels() == 0) || (mipLevel < texture->GetNumMipLevels()), ("Mipmap level to copy exceeds the number of mipmap levels in the texture."));

    const unsigned short width = static_cast<unsigned short>(image.GetWidth());
    const unsigned short height = static_cast<unsigned short>(image.GetHeight());

    if ((texture->GetWidth() != width) || (texture->GetHeight() != height))
    {
        return false;
    }

    if ((image.GetType() == Image::CUBEMAP) && (texture->GetType() != Texture::TYPE_CUBE))
    {
#line 151
        rwMESSAGE(("Image is a cubemap, but target texture is not a cubemap"));
        return false;
    }

    if ((image.GetType() == Image::VOLUME) && (texture->GetType() != Texture::TYPE_3D))
    {
#line 158
        rwMESSAGE(("Image is a volume texture, but target texture is not a volume texture"));
        return false;
    }

    // The fills pass the mip level through an 8-bit value, as the binary does.
    TextureHelper *textureHelper = static_cast<TextureHelper *>(texture);

    if (image.GetType() == Image::CUBEMAP)
    {
        do
        {
            result = image.Lock(Image::LOCK_READ, lock, mipLevel, static_cast<Image::CubeFaces>(face));
            if (RW_SUCCEEDED(result))
            {
                const bool filled = textureHelper->Fill(lock.pixels, face, static_cast<unsigned char>(mipLevel));
                image.Unlock(lock);
                result = filled ? 0 : -1;
            }
        }
        while (RW_SUCCEEDED(result) && (++face < Image::CUBEFACES_MAX));
    }
    else if (image.GetType() == Image::VOLUME)
    {
        result = image.Lock(Image::LOCK_READ, lock, mipLevel);
        if (RW_SUCCEEDED(result))
        {
            const bool filled = textureHelper->Fill(lock.pixels, 0, static_cast<unsigned char>(mipLevel));
            image.Unlock(lock);
            result = filled ? 0 : -1;
        }
    }
    else if (image.GetType() == Image::NORMAL)
    {
        result = image.Lock(Image::LOCK_READ, lock, mipLevel);
        if (RW_SUCCEEDED(result))
        {
            const bool filled = textureHelper->Fill(lock.pixels, 0, static_cast<unsigned char>(mipLevel));
            image.Unlock(lock);
            // As shipped: 1 or 0 here (not 0 or -1 as above), so a failed fill still counts as success.
            result = filled ? 1 : 0;
        }
    }

    return RW_SUCCEEDED(result);
}

} // namespace renderengine
