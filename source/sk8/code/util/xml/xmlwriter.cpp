// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Xml::Writer (an XML document with vector and quaternion elements) and ScopedElement.

#include "xmlwriter.h"

#include "anim/animtree/attribute.h"

namespace Sk8 {
namespace Xml {

/**
  \brief Starts the document.
  \param outInterface  Where the text goes.
  \param indent        Spaces per nesting level.
*/
// 0x830A3780
Writer::Writer(rw::core::xml::Writer::IOutput *outInterface, unsigned int indent)
    : rw::core::xml::Writer(outInterface, indent)
{
    StartDocument();
}

/**
  \brief Ends the document.
*/
// 0x830A37D8
Writer::~Writer()
{
    EndDocument();
}

/**
  \brief Writes the empty element <name x="" y="" z=""/>.
*/
// 0x830BB730
void Writer::WriteElement(const char *name, const rw::math::vpu::Vector3 &vec)
{
    AttributeCollection<3> attributeCollection;
    attributeCollection.AddAttribute("x", vec.GetX());
    attributeCollection.AddAttribute("y", vec.GetY());
    attributeCollection.AddAttribute("z", vec.GetZ());
    StartElement(name, attributeCollection.GetAttributes(), attributeCollection.GetAttributeCount());
    EndElement(name);
}

/**
  \brief Writes the empty element <name x="" y="" z="" w=""/>.
*/
// 0x830BB810
void Writer::WriteElement(const char *name, const rw::math::vpu::Quaternion &quaternion)
{
    AttributeCollection<4> attributeCollection;
    attributeCollection.AddAttribute("x", quaternion.GetX());
    attributeCollection.AddAttribute("y", quaternion.GetY());
    attributeCollection.AddAttribute("z", quaternion.GetZ());
    attributeCollection.AddAttribute("w", quaternion.GetW());
    StartElement(name, attributeCollection.GetAttributes(), attributeCollection.GetAttributeCount());
    EndElement(name);
}

/**
  \brief Starts an element; the destructor ends it.
  \param xmlWriter       The writer.
  \param elementName     The element's name (copied, cut to MAX_ELEMENT_LENGTH).
  \param attributes      The element's attributes.
  \param attributeCount  Number of attributes.
*/
// 0x830A3830
ScopedElement::ScopedElement(Writer &xmlWriter, const char *elementName, rw::core::xml::Attribute *attributes, int attributeCount)
    : mXmlWriter(xmlWriter)
{
    rw::core::stdc::Snprintf(mElementName, MAX_ELEMENT_LENGTH, "%s", elementName);
    mXmlWriter.StartElement(mElementName, attributes, attributeCount);
}

/**
  \brief Ends the element.
*/
// 0x830A38B0
ScopedElement::~ScopedElement()
{
    mXmlWriter.EndElement(mElementName);
}

} // namespace Xml
} // namespace Sk8
