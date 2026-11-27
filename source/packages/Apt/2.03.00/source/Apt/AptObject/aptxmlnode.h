// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptXmlNode: the ActionScript XMLNode class, compiled out of this build of Apt.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptXmlNode.h (its branch without APT_USE_XML_OBJECT, which is what the binary has: the
/// constructor only asserts). The binary's __FILE__ spells it AptObject/AptXmlNode.h; the assert
/// sits on the line the binary passes (#line).

#ifndef APTOBJECT_APTXMLNODE_H
#define APTOBJECT_APTXMLNODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

class IAptXmlNode;

/// XML node object (32 bytes): an empty object. Apt was built without APT_USE_XML_OBJECT, so
/// creating one asserts. The type is always AptVFT_XmlNode (the eType argument is ignored, as in
/// Apt 3.02.02).
class AptXmlNode : public AptObject
{
public:
    /// Makes an empty object (the arguments are ignored) and reports that XML is compiled out.
    // 0x83A17CA0
    AptXmlNode(AptVirtualFunctionTable_Indices eType, IAptXmlNode *pIXmlNodeParam = NULL)
        : AptObject(AptVFT_XmlNode)
    {
#line 54
        APT_ASSERT(0 && "APT-Warning-XML object cannot be used as it is compiled out, make sure to compile with APT_USE_XML_OBJECT defined");
    }

    /// Frees the native functions of XMLNode (none in this build).
    // 0x839E6400
    static void CleanNativeFunctions()
    {
    }

protected:
    virtual ~AptXmlNode();

public:
    /**
      \brief Allocates an XML node from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A030E8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns an XML node to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A17D98
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);
};

#endif // APTOBJECT_APTXMLNODE_H
