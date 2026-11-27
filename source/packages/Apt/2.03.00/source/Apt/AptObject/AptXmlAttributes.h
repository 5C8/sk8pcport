// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptXmlAttributes: the attributes object of ActionScript XML nodes, compiled out of this build
/// of Apt.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its destructor) and
/// the Apt 3.02.02 AptXmlAttributes.h (the branch without APT_USE_XML_OBJECT). Location UNPROVEN
/// (Apt 3.02.02's). The binary has no constructor (nothing creates one), so the asserting 3.02.02
/// constructor is not declared.

#ifndef APTOBJECT_APTXMLATTRIBUTES_H
#define APTOBJECT_APTXMLATTRIBUTES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// XML attributes object (32 bytes, AptVFT_XmlAttributes): an empty object in this build.
class AptXmlAttributes : public AptObject
{
protected:
    virtual ~AptXmlAttributes();
};

#endif // APTOBJECT_APTXMLATTRIBUTES_H
