// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Xml::WrappedAttribute: fills an XML attribute with a typed value formatted into its own buffer.

#ifndef UTIL_XML_WRAPPEDATTRIBUTE_H
#define UTIL_XML_WRAPPEDATTRIBUTE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Xml {

/// Owner of the value text of one rw::core::xml::Attribute (bound once with SetAttribute): each Set
/// overload stores the name and formats the value (string, float, int, unsigned, or bytes as hex) into
/// mTextBuffer (TEXT_BUFFER_SIZE characters), which the attribute then points at.
class WrappedAttribute
{
    static const int TEXT_BUFFER_SIZE = 40;
    rw::core::xml::Attribute *mAttribute;
    char mTextBuffer[40];

public:
    WrappedAttribute();

    ~WrappedAttribute();

    // (#line: the assert below passes line 48.)
#line 45
    // 0x827F1A18
    void SetAttribute(rw::core::xml::Attribute *attribute)
    {
        XCORE_ASSERT(mAttribute == 0);
        mAttribute = attribute;
    }

    static unsigned int ConvertBytesToHexString(char *outString, unsigned int outStringLength, const unsigned char *data, unsigned int dataLength);

    // Declared in the order of their definitions (the PDB lists overloads in reverse).
    void Set(const char *attributeName, const char *value);

    void Set(const char *attributeName, float value);

    void Set(const char *attributeName, int value);

    void Set(const char *attributeName, unsigned int value);

    void Set(const char *attributeName, const unsigned char *data, unsigned int dataLength);
};

} // namespace Xml
} // namespace Sk8

#endif // UTIL_XML_WRAPPEDATTRIBUTE_H
