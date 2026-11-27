// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PPM image format's meta element: the pixel data encoding (ASCII or binary).

#ifndef RW_GRAPHICS_IMAGEOPERATE_PPMMETA_H
#define RW_GRAPHICS_IMAGEOPERATE_PPMMETA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "meta.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Name of the PPM encoding meta element (defined in ppmreader.cpp).
extern const char *METANAME_PPMENCODING;

/// Meta element telling the PPM reader/writer whether the pixel data is ASCII (P3) or binary (P6).
struct MetaElementPPMEncoding : public Meta::Element
{
    enum Type
    {
        ASCII = 0,
        BINARY = 1,
        TYPE_FORCEENUMSIZEINT = 2147483647,
    };

    MetaElementPPMEncoding::Type encodingType;

    // 0x8345BD20
    void Initialize(MetaElementPPMEncoding::Type type)
    {
        mName = METANAME_PPMENCODING;
        mDataType = DATATYPE_UINT32;
        mSize = sizeof(MetaElementPPMEncoding);
        mData = &encodingType;
        encodingType = type;
    }
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_PPMMETA_H
