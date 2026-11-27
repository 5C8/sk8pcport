// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare XML: the attribute and element records and the parser callback interface.

#ifndef RW_CORE_XML_XML_H
#define RW_CORE_XML_XML_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace xml {

/// One attribute of an element: its name and value, with their lengths (the strings need not end
/// with a 0).
struct Attribute
{
    const char *name;
    unsigned int nameLen;
    const char *value;
    unsigned int valueLen;

    void Set(const char *nameToSet, const char *valueToSet);
};

/// What a Parser reports as it reads a document (SAX style): document and element starts and ends,
/// character data and CDATA sections.
class ICallback
{
public:
    virtual ~ICallback()
    {
    }

    virtual void StartDocument() = 0;

    virtual void EndDocument() = 0;

    virtual void StartElement(const char *, unsigned int, const Attribute *, unsigned int) = 0;

    virtual void EndElement(const char *, unsigned int) = 0;

    virtual void Characters(const char *, unsigned int) = 0;

    virtual void Cdata(const char *, unsigned int) = 0;

    virtual unsigned int GetErrorCount() const = 0;
};

namespace detail {

/// An element name and its length (the writer's and parser's element stacks).
struct Element
{
    const char *name;
    unsigned int len;

    Element(const char *name, unsigned int len)
    : name(name),
          len(len)
    {
    }

    Element()
    {
    }
};

/// Limits of the library: attributes per element, element nesting depth, predefined entities.
enum XmlLibAttributes
{
    MAX_ATTRIBUTES = 64,
    MAX_ELEMENTS = 64,
    ENTITY_COUNT = 5,
};

} // namespace detail
} // namespace xml
} // namespace core
} // namespace rw

#endif // RW_CORE_XML_XML_H
