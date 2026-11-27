// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Xml::WrappedAttribute: formats typed values into the attribute's text buffer.

#include "wrappedattribute.h"

#include "anim/animtree/attribute.h"

namespace Sk8 {
namespace Xml {

/**
  \brief An attribute wrapper not yet bound to an attribute.
*/
// 0x830A32C8
#line 18
WrappedAttribute::WrappedAttribute()
: mAttribute(NULL)
{
}

// 0x830A32D8
#line 23
WrappedAttribute::~WrappedAttribute()
{
}

/**
  \brief Writes bytes as two lower case hex digits each, as far as the text has room.
  \param outString        The text.
  \param outStringLength  Size of the text buffer.
  \param data             The bytes.
  \param dataLength       Number of bytes.
  \return                 Number of characters written (Snprintf's counts, so more than fitted
                          when the last byte was cut).
*/
// 0x830A32E0
#line 28
unsigned int WrappedAttribute::ConvertBytesToHexString(char *outString, unsigned int outStringLength, const unsigned char *data, unsigned int dataLength)
{
    int remaining = outStringLength;
    for (unsigned int i = 0; i < dataLength; ++i)
    {
        if (remaining > 0)
        {
            const int written = rw::core::stdc::Snprintf(outString, remaining, "%02x", data[i]);
            outString += written;
            remaining -= written;
        }
    }

    return outStringLength - remaining;
}

/**
  \brief Sets the attribute to a copy of a string (cut to the buffer).
*/
// 0x830A3370
#line 52
void WrappedAttribute::Set(const char *attributeName, const char *value)
{
    XCORE_ASSERT(mAttribute != 0);
    rw::core::stdc::Snprintf(mTextBuffer, TEXT_BUFFER_SIZE, "%s", value);
    mAttribute->Set(attributeName, mTextBuffer);
}

/**
  \brief Sets the attribute to a float (%f).
*/
// 0x830A3400
#line 61
void WrappedAttribute::Set(const char *attributeName, float value)
{
    XCORE_ASSERT(mAttribute != 0);
    rw::core::stdc::Snprintf(mTextBuffer, TEXT_BUFFER_SIZE, "%f", value);
    mAttribute->Set(attributeName, mTextBuffer);
}

/**
  \brief Sets the attribute to a signed integer (%d).
*/
// 0x830A34A0
#line 70
void WrappedAttribute::Set(const char *attributeName, int value)
{
    XCORE_ASSERT(mAttribute != 0);
    rw::core::stdc::Snprintf(mTextBuffer, TEXT_BUFFER_SIZE, "%d", value);
    mAttribute->Set(attributeName, mTextBuffer);
}

/**
  \brief Sets the attribute to an unsigned integer (%u).
*/
// 0x830A3530
#line 79
void WrappedAttribute::Set(const char *attributeName, unsigned int value)
{
    XCORE_ASSERT(mAttribute != 0);
    rw::core::stdc::Snprintf(mTextBuffer, TEXT_BUFFER_SIZE, "%u", value);
    mAttribute->Set(attributeName, mTextBuffer);
}

/**
  \brief Sets the attribute to bytes in hex (as many as fit).
*/
// 0x830A35C0
#line 88
void WrappedAttribute::Set(const char *attributeName, const unsigned char *data, unsigned int dataLength)
{
#line 92
    XCORE_ASSERT(mAttribute != 0);
    ConvertBytesToHexString(mTextBuffer, TEXT_BUFFER_SIZE, data, dataLength);
    mAttribute->Set(attributeName, mTextBuffer);
}

} // namespace Xml
} // namespace Sk8
