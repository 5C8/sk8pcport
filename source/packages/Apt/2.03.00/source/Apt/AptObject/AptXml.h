// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptXml: the ActionScript XML class, compiled out of this build of Apt.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptXml.h (its branch without APT_USE_XML_OBJECT: the constructor only asserts). This version
/// has no AptXml(IAptXmlNode *) constructor. The binary's __FILE__ for this header is lower case
/// up to the file name (c:\p4\sk8\main\packages\apt\2.03.00\source\apt\aptobject\AptXml.h); the
/// assert sits on the line the binary passes (#line).

#ifndef APTOBJECT_APTXML_H
#define APTOBJECT_APTXML_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/aptxmlnode.h"

/// XML document object (32 bytes): an empty object; creating one asserts (XML is compiled out).
class AptXml : public AptXmlNode
{
public:
    /// Makes an empty object (the source is ignored) and reports that XML is compiled out.
    // 0x83A1D950
    explicit AptXml(AptValue *pszSource = NULL)
        : AptXmlNode(AptVFT_Xml, NULL)
    {
#line 58
        APT_ASSERT(0 && "APT-Warning-XML object cannot be used as it is compiled out, make sure to compile with APT_USE_XML_OBJECT defined");
    }

    /// Frees the native functions of XML (none in this build).
    // 0x839E63F8
    static void CleanNativeFunctions()
    {
    }

protected:
    virtual ~AptXml();
};

#endif // APTOBJECT_APTXML_H
