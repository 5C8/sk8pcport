// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::TextureFormatInfo: conversion between imageoperate image formats and texture pixel
/// formats, and the set of image formats a texture can be created from.

#ifndef RENDERENGINE_TEXTUREFORMATINFO_H
#define RENDERENGINE_TEXTUREFORMATINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/pixelformat.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/isupportedformats.h"

namespace renderengine {

/// Static helpers mapping rw::graphics::imageoperate::Image::Format to and from the Xbox 360 texture
/// PixelFormat (tiled or linear variant).
class TextureFormatInfo
{
public:
    /// The image formats that have a texture pixel format (the file-local
    /// gTextureCompatibleSupportedFormats that GetTextureCompatibleFormats returns).
    class TextureCompatibleSupportedFormats : public rw::graphics::imageoperate::ISupportedFormats
    {
        mutable int mNumImageTypes;

    public:
        TextureCompatibleSupportedFormats();

        virtual ~TextureCompatibleSupportedFormats();

        virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &format) const;

        virtual int GetNumImageTypes() const;

        virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const;
    };

    /// Which pixel format variant ConvertImageFormatToTexturePixelFormat picks: tiled or linear.
    enum TextureFormatMode
    {
        TEXTUREFORMAT_UNKNOWN = 0,
        TEXTUREFORMAT_TILED = 1,
        TEXTUREFORMAT_LINEAR = 2,
        TEXTUREFORMAT_DEFAULT = 3,
        TEXTUREFORMAT_FORCEENUMSIZEINT = 2147483647,
    };

    static PixelFormat ConvertImageFormatToTexturePixelFormat(rw::graphics::imageoperate::Image::Format format, TextureFormatInfo::TextureFormatMode textureFormatMode);

    static rw::graphics::imageoperate::Image::Format ConvertTexturePixelFormatToImageFormat(PixelFormat format);

    static bool HasTargetTexturePixelFormat(rw::graphics::imageoperate::Image::Format format);

    static const rw::graphics::imageoperate::ISupportedFormats *GetTextureCompatibleFormats();
};

} // namespace renderengine

#endif // RENDERENGINE_TEXTUREFORMATINFO_H
