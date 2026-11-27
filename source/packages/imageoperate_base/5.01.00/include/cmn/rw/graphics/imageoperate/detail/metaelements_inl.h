// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Meta elements of the standard image meta data: compression type, resolution, image offset and name.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_METAELEMENTS_INL_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_METAELEMENTS_INL_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

#include "rw/graphics/imageoperate/psdmeta.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Meta element holding an image's compression type (Meta::METANAME_COMPRESSION, a 32-bit value).
struct MetaElementCompressionType : public Meta::Element
{
    CompressionType compression;

    /**
      \brief Sets the element up as the compression meta element.
      \param comp  The compression type.
    */
    // 0x8345BB28
    void Initialize(CompressionType comp)
    {
        Meta::Element::Initialize(Meta::METANAME_COMPRESSION, Meta::Element::DATATYPE_UINT32,
                                  sizeof(MetaElementCompressionType), &compression);
        compression = comp;
    }

    MetaElementCompressionType();
};

/// Meta element holding an image's resolution in dots per inch (Meta::METANAME_DPI, a float).
struct MetaElementDpi : public Meta::Element
{
    float dpi;

    /**
      \brief Sets the element up as the resolution meta element.
      \param v  The resolution in dots per inch.
    */
    // 0x8345BB58
    void Initialize(float v)
    {
        Meta::Element::Initialize(Meta::METANAME_DPI, Meta::Element::DATATYPE_FLOAT32, sizeof(MetaElementDpi), &dpi);
        dpi = v;
    }

    MetaElementDpi();
};

/// Meta element holding an image's offset (Meta::METANAME_IMAGEOFFSET, two 32-bit integers x, y).
struct MetaElementImageOffset : public Meta::Element
{
    int xOffset;
    int yOffset;

    /**
      \brief Sets the element up as the image offset meta element.
      \param xoffset  The horizontal offset.
      \param yoffset  The vertical offset.
    */
    // 0x8345BAF8
    void Initialize(int xoffset, int yoffset)
    {
        Meta::Element::Initialize(Meta::METANAME_IMAGEOFFSET, Meta::Element::DATATYPE_INT32,
                                  sizeof(MetaElementImageOffset), &xOffset);
        xOffset = xoffset;
        yOffset = yoffset;
    }

    MetaElementImageOffset();
};

/// Meta element holding an image's name (Meta::METANAME_NAME, a string stored in place after the
/// element header, so the element is allocated with room for the whole string).
struct MetaElementName : public Meta::Element
{
    char name[1];

    /**
      \brief Sets the element up as the name meta element and copies the name into it.
      \param nam  The name (zero-terminated).
    */
    // 0x8345BB88
    void Initialize(char *nam)
    {
        // The element size counts the header and the string with its terminator.
        Meta::Element::Initialize(Meta::METANAME_NAME, Meta::Element::DATATYPE_STRING8,
                                  sizeof(MetaElementName) + strlen(nam) + 1, name);
        strcpy(name, nam);
    }

    MetaElementName();
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_METAELEMENTS_INL_H
