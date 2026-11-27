// (c) Electronic Arts. All Rights Reserved.

/// \file
/// XmlParser: loads an XML file and parses it with the rw XML parser.

#ifndef UTIL_SK8XMLPARSER_H
#define UTIL_SK8XMLPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/xml/xml.h"

namespace Sk8 {

/// XML file parser: an rw::core::xml::ICallback whose Parse loads the file through the FileLoader (SyncLoad), runs an
/// rw::core::xml::Parser over it with itself as the callback and frees the buffer; false when the file cannot be loaded.
class XmlParser : public rw::core::xml::ICallback
{
public:
    bool Parse(const char *filename);
};

} // namespace Sk8

#endif // UTIL_SK8XMLPARSER_H
