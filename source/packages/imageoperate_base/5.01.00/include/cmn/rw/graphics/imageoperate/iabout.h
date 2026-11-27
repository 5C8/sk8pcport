// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::IAbout: interface an image module uses to describe itself.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IABOUT_H
#define RW_GRAPHICS_IMAGEOPERATE_IABOUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "isupportedformats.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Interface through which an image module (a picture, texture, movie or font format) describes
/// itself: id, version, type, import and export support, supported image formats, limits (colours,
/// name length, bits per channel, size), file extensions, author and names.
class IAbout : public ISupportedFormats
{
public:
    /// What kind of data a module handles.
    enum ModuleType
    {
        PICTURE = 0,
        TEXTURE = 1,
        MOVIE = 2,
        FONT = 3,
        MODULETYPE_FORCEENUMSIZEINT = 2147483647,
    };

    virtual ~IAbout();

    virtual unsigned int GetModuleID() const = 0;

    virtual int GetVersion() const = 0;

    virtual IAbout::ModuleType GetModuleType() const = 0;

    virtual bool CanImport() const = 0;

    virtual bool CanExport() const = 0;

    virtual bool IsSupported(const Image::Format &) const = 0;

    virtual int GetNumImageTypes() const = 0;

    virtual Image::Format GetImageType(int) const = 0;

    virtual bool IsMultifile() const = 0;

    virtual bool SupportsMultiframe() const = 0;

    virtual bool SupportsMultiSize() const = 0;

    virtual bool IsStreamingFormat() const = 0;

    virtual bool SupportsMipmaps() const = 0;

    virtual int MaxColours() const = 0;

    virtual int MaxNameLength() const = 0;

    virtual int DefaultQuality() const = 0;

    virtual int MaxAlphaBits() const = 0;

    virtual int MaxRedBits() const = 0;

    virtual int MaxGreenBits() const = 0;

    virtual int MaxBlueBits() const = 0;

    virtual int MaxWidth() const = 0;

    virtual int MaxHeight() const = 0;

    virtual int GetExtensionCount() const = 0;

    virtual const char *GetExtension(int) const = 0;

    virtual const char *GetAuthor() const = 0;

    virtual const char *GetAcronym() const = 0;

    virtual const char *GetName() const = 0;

    virtual const char *GetLongName() const = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IABOUT_H
