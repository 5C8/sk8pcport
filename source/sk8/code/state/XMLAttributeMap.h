// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::XMLAttributeMap: the attributes of a state file element, as IAttributeMap.

#ifndef STATE_XMLATTRIBUTEMAP_H
#define STATE_XMLATTRIBUTEMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateCommon.h"
#include "EASTL/fixed_map.h"
#include "EASTL/string.h"
#include "rw/core/xml/xml.h"

#include <stdlib.h>
#include <string.h>

namespace StateGraph {

/// The attributes of one XML element of a state file (rw::core::xml::Attribute name/value pairs,
/// copied into strings), read by the state graph objects and factories through IAttributeMap.
class XMLAttributeMap : public IAttributeMap
{
    typedef eastl::fixed_map<eastl::basic_string<char,eastl::allocator>,eastl::basic_string<char,eastl::allocator>,16,0,eastl::less<eastl::basic_string<char,eastl::allocator> >,eastl::allocator> Map;
    Map mMap;

public:
    // The functions sit on the lines the PDB gives them (the asserts report __LINE__).
#line 13
    virtual ~XMLAttributeMap() {}
    XMLAttributeMap(const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
    {
        // The parser's names and values point into the document and are not terminated: copy them.
        for (unsigned int i = 0; i < attributeCount; ++i)
        {
            eastl::string name(attributes[i].name, attributes[i].name + attributes[i].nameLen);
            eastl::string value(attributes[i].value, attributes[i].value + attributes[i].valueLen);
            mMap[name] = value;
        }
    }

    /// Whether the element has the attribute.
    virtual bool HasAttribute(const char *name) const
    {
        Map::const_iterator it = mMap.find(name);
        return it != mMap.end();
    }

    /// The attribute's value: defvalue when the element does not have it; the one-argument form
    /// asserts then and returns NULL.
    virtual const char *GetString(const char *name, const char *defvalue) const
    {
        Map::const_iterator it = mMap.find(name);
        if (it != mMap.end())
            return it->second.c_str();
        return defvalue;
    }

    virtual const char *GetString(const char *name) const
    {
        const char *value = GetString(name, NULL);
        if (value != NULL)
            return value;
        XCORE_ASSERT(0);
        return NULL;
    }

    /// The attribute as a bool: "true" or "false"; any other value asserts. defvalue when the
    /// element does not have it (or the value is not a bool).
    virtual bool GetBool(const char *name, bool defvalue) const
    {
        const char *value = GetString(name, NULL);
        if (value != NULL)
        {
            if (strcmp(value, "true") == 0)
                return true;
            if (strcmp(value, "false") == 0)
                return false;
            XCORE_ASSERT(0);
        }
        return defvalue;
    }

    virtual float GetFloat(const char *name) const
    {
        const char *value = GetString(name);
        if (value != NULL)
            return static_cast<float>(atof(value));

        // Not reached: GetString has asserted already.
        XCORE_ASSERT(0);
        return 0.0f;
    }

    virtual float GetFloat(const char *name, float defvalue) const
    {
        const char *value = GetString(name, NULL);
        if (value != NULL)
            return static_cast<float>(atof(value));
        return defvalue;
    }

    /// Number of attributes.

    virtual int GetSize() const
    {
        return mMap.size();
    }
};

} // namespace StateGraph

#endif // STATE_XMLATTRIBUTEMAP_H
