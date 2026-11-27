// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The attributes an online game is published with: a table of name/value text pairs indexed by
/// AttributeType, read and written as text, integers or booleans, and the server time.

#include "netattributes.h"

#include "fesl/connection.h"
#include "fesl/hubsingle.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Sk8 {
namespace Net {

/// The attributes in AttributeType order; the names are the keys the game attributes are published
/// under, the values start out empty.
static NameValuePair sOnlineAttributes[Attribute_Count] =
{
    "game_version",
    "game_mode",
    "challenge_type",
    "challenge_key",
    "skill_race",
    "skill_trick",
    "ping_site",
    "is_private",
    "max_players",
    "accept_observers",
    "is_ranked",
    "top_ranked"
};

/**
  \brief Creates an attribute with no value.
  \param name_  The attribute's name (cut to 31 characters).
*/
// 0x833B1DA0
NameValuePair::NameValuePair(const char *name_)
{
    strncpy(name, name_, sizeof(name));
    name[sizeof(name) - 1] = '\0';
    value[0] = '\0';
}

/**
  \brief Clears the values of all attributes.
*/
// 0x833B3C88
void ResetAttributes()
{
    for (int attribute = 0; attribute < Attribute_Count; ++attribute)
    {
        SetAttributeValue(static_cast<AttributeType>(attribute), "");
    }
}

/**
  \brief Looks up an attribute by its name (case-sensitive).
  \param name  The attribute's name.
  \return      The attribute, or Attribute_Invalid when no attribute has that name.
*/
// 0x833B1DE0
AttributeType GetAttribute(const char *name)
{
    for (int attribute = 0; attribute < Attribute_Count; ++attribute)
    {
        if (strcmp(name, sOnlineAttributes[attribute].name) == 0)
        {
            return static_cast<AttributeType>(attribute);
        }
    }

    return Attribute_Invalid;
}

/**
  \brief Gets an attribute's name.
  \param attribute  The attribute (below Attribute_Count).
  \return           Its name.
*/
// 0x833B1E48
// (#line: body on lines 73-76 as in the original file; the assert reports line 74.)
const char *GetAttributeName(AttributeType attribute)
#line 73
{
    XCORE_ASSERT(attribute < Attribute_Count);
    return sOnlineAttributes[attribute].name;
}

/**
  \brief Gets an attribute's value as text.
  \param attribute  The attribute (below Attribute_Count).
  \return           Its value (empty when not set).
*/
// 0x833B1EA8
// (#line: body on lines 81-84 as in the original file; the assert reports line 82.)
const char *GetAttributeValue(AttributeType attribute)
#line 81
{
    XCORE_ASSERT(attribute < Attribute_Count);
    return sOnlineAttributes[attribute].value;
}

/**
  \brief Gets an attribute's value as an integer.
  \param attribute  The attribute (below Attribute_Count).
  \return           Its value read by atoi (0 when it is not a number).
*/
// 0x833B1F10
int GetAttributeValueInt(AttributeType attribute)
{
    return atoi(GetAttributeValue(attribute));
}

/**
  \brief Gets an attribute's value as a boolean.
  \param attribute  The attribute (below Attribute_Count).
  \return           false when the value is "0" or "false" (in any case), true for any other text,
                    an empty value included.
*/
// 0x833B1F78
bool GetAttributeValueBool(AttributeType attribute)
{
    const char *value = GetAttributeValue(attribute);
    if (stricmp(value, "0") == 0 || stricmp(value, "false") == 0)
    {
        return false;
    }

    return true;
}

/**
  \brief Sets an attribute's value.
  \param attribute  The attribute (below Attribute_Count).
  \param value      The value text; as with strncpy, text of 64 characters or more is stored
                    without a terminator.
*/
// 0x833B2018
// (#line: body on lines 108-111 as in the original file; the assert reports line 109, also where
// ResetAttributes inlines this function.)
void SetAttributeValue(AttributeType attribute, const char *value)
#line 108
{
    XCORE_ASSERT(attribute < Attribute_Count);
    strncpy(sOnlineAttributes[attribute].value, value, sizeof(sOnlineAttributes[attribute].value));
}

/**
  \brief Sets an attribute's value to an integer, as decimal text.
  \param attribute  The attribute (below Attribute_Count).
  \param valueInt   The value.
*/
// 0x833B2098
void SetAttributeValueInt(AttributeType attribute, int valueInt)
{
    char valueText[64];
    sprintf(valueText, "%d", valueInt);
    SetAttributeValue(attribute, valueText);
}

/**
  \brief Sets an attribute's value to a boolean, as "true" or "false".
  \param attribute  The attribute (below Attribute_Count).
  \param value      The value.
*/
// 0x833B20E0
void SetAttributeValueBool(AttributeType attribute, bool value)
{
    SetAttributeValue(attribute, value ? "true" : "false");
}

/**
  \brief Gets the server's time from the Plasma (FESL) connection.
  \return  The server's UTC time in seconds (FeslDateTime::ConvertToSeconds), or 0 while the
           connection has no server time.
*/
// 0x833B2108
__int64 GetServerTime()
{
    const Fesl::FeslDateTime *serverTime = Fesl::HubSingle::ConnInstance()->GetServerTimeUTC();
    if (serverTime != NULL)
    {
        return serverTime->ConvertToSeconds();
    }

    return 0;
}

} // namespace Net
} // namespace Sk8
