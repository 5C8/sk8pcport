// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Xml::AttributeCollection: a fixed-size array of XML attributes built from typed values.

#ifndef UTIL_XML_ATTRIBUTECOLLECTION_H
#define UTIL_XML_ATTRIBUTECOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "wrappedattribute.h"
#include "rw/core/xml/xml.h"

namespace Sk8 {
namespace Xml {

/// Up to N rw::core::xml::Attribute entries for one element: each one is bound to a WrappedAttribute,
/// which formats the value AddAttribute gives it into its own text buffer. GetAttributes and
/// GetAttributeCount are what rw::core::xml::Writer::StartElement takes.
template <int N>
class AttributeCollection
{
    static const int MAX_ATTRIBUTES = N;
    rw::core::xml::Attribute mAttributes[N];
    WrappedAttribute mWrappedAttributes[N];
    int mAttributeCount;

public:
    // 0x827FB6B8: AttributeCollection<4> (0x827FB860 <3>, 0x827FCD30 <1>)
    AttributeCollection()
        : mAttributeCount(0)
    {
        for (int i = 0; i < MAX_ATTRIBUTES; ++i)
            mWrappedAttributes[i].SetAttribute(&mAttributes[i]);
    }

    // 0x827FB780: ~AttributeCollection<4> (0x827FB928 <3>, 0x827FCDC8 <1>)
    ~AttributeCollection() {}

    /**
      \brief Adds an attribute name="value"; value goes to the WrappedAttribute::Set overload its type
             converts to (integers, bool and enums to int, VecFloatRef to float).
    */
    // 0x827FC018: <4>::AddAttribute<uchar> (0x827FC0A8 <4><int>, 0x827FC138 <4><Sk8::AIPath::EPathType>,
    // 0x827FC318 <3><uchar>, 0x827FC3A8 <3><short>, 0x827FC438 <3><bool>, 0x827FCFB0 <1><bool>,
    // 0x827FD1A0 <1><const char *>, 0x827FD230 <1><float>, 0x830A5028 <3><VecFloatRef<0>>,
    // 0x830A50C8 <3><VecFloatRef<2>>, 0x830A5168 <4><VecFloatRef<0>>, 0x830A5208 <4><VecFloatRef<2>>,
    // 0x830B48C8 <3><VecFloatRef<1>>, 0x830B4968 <4><VecFloatRef<1>>, 0x830B4A08 <4><VecFloatRef<3>>)
    // (#line: the assert passes line 41.)
#line 38
    template <typename T>
    void AddAttribute(const char *name, T value)
    {
        XCORE_ASSERT(mAttributeCount < MAX_ATTRIBUTES);
        mWrappedAttributes[mAttributeCount].Set(name, value);
        ++mAttributeCount;
    }

    /**
      \brief Adds an attribute whose value is formatted from two arguments (data bytes and their count).
    */
    // 0x827FC1C8: <4>::AddAttribute<const unsigned char *, unsigned int>
    // (#line: the assert passes line 51.)
#line 48
    template <typename T1, typename T2>
    void AddAttribute(const char *name, T1 value1, T2 value2)
    {
        XCORE_ASSERT(mAttributeCount < MAX_ATTRIBUTES);
        mWrappedAttributes[mAttributeCount].Set(name, value1, value2);
        ++mAttributeCount;
    }

    /**
      \brief The attributes added so far, or NULL when there are none.
    */
    // 0x827FB7E0: <4> (0x827FB988 <3>, 0x827FCDD8 <1>)
    rw::core::xml::Attribute *GetAttributes()
    {
        return (mAttributeCount > 0) ? mAttributes : NULL;
    }

    // 0x827FB800: <4> (0x827FB9A8 <3>, 0x827FCDF8 <1>)
    int GetAttributeCount() const
    {
        return mAttributeCount;
    }
};

} // namespace Xml
} // namespace Sk8

#endif // UTIL_XML_ATTRIBUTECOLLECTION_H
