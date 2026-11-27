// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net game attributes: look up an attribute by name, read and write its value as text, integer or
/// boolean, reset the attributes, and the server time.

#ifndef NETATTRIBUTES_H
#define NETATTRIBUTES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"

namespace Sk8 {
namespace Net {

/// A game attribute: its name (up to 32 characters) and value text (up to 64).
struct NameValuePair
{
    char name[32];
    char value[64];

    NameValuePair(const char *name_);
};

void ResetAttributes();

AttributeType GetAttribute(const char *name);

const char *GetAttributeName(AttributeType attribute);

const char *GetAttributeValue(AttributeType attribute);

int GetAttributeValueInt(AttributeType attribute);

bool GetAttributeValueBool(AttributeType attribute);

void SetAttributeValue(AttributeType attribute, const char *value);

void SetAttributeValueInt(AttributeType attribute, int valueInt);

void SetAttributeValueBool(AttributeType attribute, bool value);

__int64 GetServerTime();

} // namespace Net
} // namespace Sk8

#endif // NETATTRIBUTES_H
