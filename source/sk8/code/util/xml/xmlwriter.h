// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Xml::Writer: the game's XML writer (rw::core::xml::Writer with vector, quaternion and simple
/// value elements) and ScopedElement, which keeps an element open for a scope.

#ifndef UTIL_XML_XMLWRITER_H
#define UTIL_XML_XMLWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attributecollection.h"
#include "rw/core/xml/writer.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Xml {

class Writer;

/// Starts an element (name and attributes) on construction and ends it on destruction; keeps a copy of
/// the name (up to MAX_ELEMENT_LENGTH characters) for the end tag.
class ScopedElement
{
    static const int MAX_ELEMENT_LENGTH = 32;
    char mElementName[32];
    Writer &mXmlWriter;

public:
    ScopedElement(Writer &xmlWriter, const char *elementName, rw::core::xml::Attribute *attributes, int attributeCount);

    ~ScopedElement();
};

/// rw::core::xml::Writer with elements for vectors and quaternions, and simple elements that hold one
/// value in a "value" attribute.
class Writer : public rw::core::xml::Writer
{
public:
    Writer(rw::core::xml::Writer::IOutput *outInterface, unsigned int indent);

    virtual ~Writer();

    void WriteElement(const char *name, const rw::math::vpu::Quaternion &quaternion);

    void WriteElement(const char *name, const rw::math::vpu::Vector3 &vec);

    /**
      \brief Writes the empty element <name value="value"/>.
      \param name   The element name.
      \param value  The value, formatted by WrappedAttribute::Set.
    */
    // 0x828099A0: WriteSimpleElement<bool> (0x82809D18 <const char *>, 0x82809E10 <float>)
    template <typename T>
    void WriteSimpleElement(const char *name, T value)
    {
        AttributeCollection<1> attributeCollection;
        attributeCollection.AddAttribute("value", value);
        StartElement(name, attributeCollection.GetAttributes(), attributeCollection.GetAttributeCount());
        EndElement(name);
    }
};

} // namespace Xml
} // namespace Sk8

#endif // UTIL_XML_XMLWRITER_H
