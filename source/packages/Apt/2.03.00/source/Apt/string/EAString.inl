// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAStringC accessors, comparisons and validity / hash helpers. APT_INLINE is empty in the
/// library build, so these are ordinary functions; EAString.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02 EAString.inl
/// (definition order from the linker map). The asserts sit on the binary's lines (#line). Not in
/// 2.03: the size clamp of SetInternalSize and the SetInternalMaxSize assert. Functions every
/// caller inlined were dropped by the linker; they are marked "not in the binary".

#ifndef STRING_EASTRING_INL
#define STRING_EASTRING_INL

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

#include "rw/core/stdc/string.h"
#include "AptValue/AptValue.h"     // APT_ASSERT, gAptFuncs
#include "aptstring/eastring.h"

/// Case-insensitive strcmp of the library (Apt 3.02.02 string/EAString_platform.h).
#define APT_STRING_NOCASE_COMPARE(a, b)     rw::core::stdc::StringNoCaseCompare(a, b)

/**
  \brief The length of the text.
  \return  The size in bytes.
*/
// 0x839E9B68
unsigned int EAStringC::GetInternalSize() const
{
    return (m_pData->m_uSize);
}

/**
  \brief Sets the length of the text (no greater than the buffer's room).
  \param uSize  The size in bytes.
*/
// 0x839F5168
void EAStringC::SetInternalSize(const unsigned int uSize)
{
#line 94
    APT_ASSERT(uSize <= GetInternalMaxSize());
    m_pData->m_uSize = (unsigned short)uSize;
}

/**
  \brief The room of the buffer.
  \return  The bytes of text the buffer can hold.
*/
// 0x839E9B78
unsigned int EAStringC::GetInternalMaxSize() const
{
    return (m_pData->m_uMaxSize);
}

/**
  \brief Sets the room of the buffer.
  \param uMaxSize  The bytes of text the buffer can hold.
*/
// 0x839E9B88
void EAStringC::SetInternalMaxSize(const unsigned int uMaxSize)
{
    m_pData->m_uMaxSize = (unsigned short)uMaxSize;
}

/**
  \brief The number of strings sharing the buffer.
  \return  The reference count.
*/
// 0x839E9B98
unsigned int EAStringC::GetInternalRefCount() const
{
    return (m_pData->m_uRefCount);
}

/**
  \brief Sets the number of strings sharing the buffer.
  \param uRefCount  The reference count.
*/
// 0x839E9BA8
void EAStringC::SetInternalRefCount(const unsigned int uRefCount)
{
#line 179
    APT_ASSERT(uRefCount <= 0xffff);
    m_pData->m_uRefCount = (unsigned short)uRefCount;
}

/**
  \brief Whether the string is the shared empty string.
  \return  True for the empty string.
*/
// 0x839E9C10
bool EAStringC::IsEmpty() const
{
    return (m_pData == (DebugDataC *)&s_EmptyInternalData);
}

/**
  \brief The text.
  \return  The zero-terminated text.
*/
// 0x839E9C30
const char *EAStringC::c_str() const
{
    return (GetBuffer());
}

/**
  \brief The text (the raw buffer).
  \return  The zero-terminated text.
*/
// 0x839E9C40
const char *EAStringC::ConstRawPtr() const
{
    return (GetBuffer());
}

/**
  \brief The length of the text.
  \return  The size in bytes.
*/
// 0x839E9C50
unsigned int EAStringC::GetLength() const
{
    return (m_pData->m_uSize);
}

/**
  \brief The cached hash value (computed by UpdateHashValue).
  \return  The hash.
*/
// 0x839E9C60
unsigned short EAStringC::GetHashValue() const
{
#line 291
    APT_ASSERT(m_pData->m_uHash != 0);
    return (m_pData->m_uHash);
}

/**
  \brief A byte of the text.
  \param index  The byte index.
  \return       The byte.
*/
// 0x839E9CC8
unsigned int EAStringC::operator[](const int index) const
{
    return (*(GetBuffer() + index));
}

/**
  \brief Whether two strings differ.
  \param strText  The other string.
  \return         True if they differ.
*/
// 0x839F51D8
bool EAStringC::operator!=(const EAStringC &strText) const
{
    return (operator==(strText) == false);
}

/**
  \brief Whether the text sorts after another string's.
  \param strText  The other string.
  \return         True if greater.
*/
// 0x839F5208
bool EAStringC::operator>(const EAStringC &strText) const
{
    return (operator<=(strText) == false);
}

/**
  \brief Whether the text sorts after or equal to another string's.
  \param strText  The other string.
  \return         True if greater or equal.
*/
// 0x839F5278
bool EAStringC::operator>=(const EAStringC &strText) const
{
    return (operator<(strText) == false);
}

/**
  \brief Whether the text equals a C string.
  \param pStrText  The text.
  \return          True if equal.
*/
// 0x839E9CE0
bool EAStringC::operator==(const char *const pStrText) const
{
    return (strcmp(GetBuffer(), pStrText) == 0);
}

/**
  \brief Whether the text differs from a C string.
  \param pStrText  The text.
  \return          True if different.
*/
// 0x839E9D20
bool EAStringC::operator!=(const char *const pStrText) const
{
    return (operator==(pStrText) == false);
}

/**
  \brief Whether the text sorts before a C string.
  \param pStrText  The text.
  \return          True if less.
*/
// 0x839E9D60
bool EAStringC::operator<(const char *const pStrText) const
{
    return (strcmp(GetBuffer(), pStrText) < 0);
}

/**
  \brief Whether the text sorts before or equal to a C string.
  \param pStrText  The text.
  \return          True if less or equal.
*/
// 0x839E9DA0
bool EAStringC::operator<=(const char *const pStrText) const
{
    return (strcmp(GetBuffer(), pStrText) <= 0);
}

/**
  \brief Whether the text sorts after a C string.
  \param pStrText  The text.
  \return          True if greater.
*/
// 0x839E9DE8
bool EAStringC::operator>(const char *const pStrText) const
{
    return (operator<=(pStrText) == false);
}

/**
  \brief Whether the text sorts after or equal to a C string.
  \param pStrText  The text.
  \return          True if greater or equal.
*/
// 0x839E9E38
bool EAStringC::operator>=(const char *const pStrText) const
{
    return (operator<(pStrText) == false);
}

/**
  \brief Makes the string the shared empty string (releases its buffer).
*/
// 0x83A0A630
void EAStringC::Clear()
{
    DecreaseInternalRefCount(m_pData);
    m_pData = (DebugDataC *)&s_EmptyInternalData;
    IncreaseInternalRefCount();
}

/**
  \brief Points a constant (static storage) string of the string pool back at the empty
         string; the static buffer is not reference counted.
*/
// 0x839E9E80
void EAStringC::ClearConstantValue()
{
#line 550
    APT_ASSERT(m_pData->m_uSize > m_pData->m_uMaxSize && "TRYING TO USE INCORRECT CLEAR A NON STATIC STRING IN THE STRING POOL");
    m_pData = (DebugDataC *)&s_EmptyInternalData;
    return;
}

/**
  \brief Whether the text equals a C string.
  \param pStrText  The text.
  \return          True if equal.
*/
// 0x839E9EF0
bool EAStringC::Equal(const char *const pStrText) const
{
#line 573
    APT_ASSERT(pStrText != NULL);
    return (strcmp(GetBuffer(), pStrText) == 0);
}

/**
  \brief Whether two strings are equal.
  \param strText  The other string.
  \return         True if equal.
*/
// 0x839F52E8
bool EAStringC::Equal(const EAStringC &strText) const
{
    return (*this == strText);
}

/**
  \brief Whether the text equals a C string, ignoring case.
  \param pStrText  The text.
  \return          True if equal.
*/
// 0x839E9F88
bool EAStringC::EqualNoCase(const char *const pStrText) const
{
#line 616
    APT_ASSERT(pStrText != NULL);
    return (APT_STRING_NOCASE_COMPARE(GetBuffer(), pStrText) == 0);
}

/**
  \brief Compares the text with a C string.
  \param pStrText  The text.
  \return          strcmp's result.
*/
// 0x839EA000
int EAStringC::Compare(const char *const pStrText) const
{
#line 640
    APT_ASSERT(pStrText != NULL);
    return (strcmp(GetBuffer(), pStrText));
}

/**
  \brief Compares two strings.
  \param strText  The other string.
  \return         strcmp's result (0 for a shared buffer).
*/
// 0x839EA090
int EAStringC::Compare(const EAStringC &strText) const
{
    if (m_pData == strText.m_pData)
    {
        // same string
        return (0);
    }

    return (strcmp(GetBuffer(), strText.GetBuffer()));
}

/**
  \brief Compares the text with a C string, ignoring case.
  \param pStrText  The text.
  \return          The comparison's result.
*/
// 0x839EA0D8
int EAStringC::CompareNoCase(const char *const pStrText) const
{
#line 693
    APT_ASSERT(pStrText != NULL);
    return (APT_STRING_NOCASE_COMPARE(GetBuffer(), pStrText));
}

/**
  \brief Compares two strings, ignoring case.
  \param strText  The other string.
  \return         The comparison's result (0 for a shared buffer).
*/
// 0x839EA148
int EAStringC::CompareNoCase(const EAStringC &strText) const
{
    if (m_pData == strText.m_pData)
    {
        // same string
        return (0);
    }

    return (APT_STRING_NOCASE_COMPARE(GetBuffer(), strText.GetBuffer()));
}

/**
  \brief The length of the text.
  \return  The size in bytes.
*/
// 0x839EA170
int EAStringC::Size() const
{
    return (GetLength());
}

/**
  \brief Makes room for a text of a size.
  \param iSize  The size in bytes.
*/
// 0x83A11E10
void EAStringC::Reserve(int iSize)
{
    ReserveSize(iSize);
}

/**
  \brief Sets the callbacks the string buffers are allocated with.
  \param callbacks  The game's Apt callbacks.
*/
// 0x839EA180
void EAStringC::MemInitialize(AptUserFunctions *const callbacks)
{
    APT_ASSERT(sizeof(s_EmptyInternalData) == sizeof(StringDataC) + 1);     // constant: compiled out
    sAptCallbacks = callbacks;
}

/**
  \brief Clears the allocation callbacks.
*/
// 0x839EA190
void EAStringC::MemUninitialize()
{
    sAptCallbacks = NULL;
}

/**
  \brief Makes the string invalid (no buffer; an empty slot of AptNativeHash).
*/
// 0x83A0A678
void EAStringC::Invalidate()
{
#line 829
    APT_ASSERT(IsValid());
    DecreaseInternalRefCount(m_pData);
    m_pData = NULL;
}

/**
  \brief Makes an invalid string the empty string.
*/
// 0x839F52F0
void EAStringC::Validate()
{
#line 852
    APT_ASSERT(IsValid() == false);
    m_pData = (DebugDataC *)&s_EmptyInternalData;
    IncreaseInternalRefCount();
}

/**
  \brief Makes an invalid string share another string's buffer.
  \param strText  The other string.
*/
// 0x839F5360
void EAStringC::Validate(const EAStringC &strText)
{
#line 875
    APT_ASSERT(IsValid() == false);
    m_pData = strText.m_pData;
    IncreaseInternalRefCount();
}

/**
  \brief Whether the string has a buffer (see Invalidate).
  \return  True if valid.
*/
// 0x839EA1A0
bool EAStringC::IsValid() const
{
    return (m_pData != NULL);
}

/**
  \brief Computes and stores the hash of the text.
*/
// 0x839F53D8
void EAStringC::CalculateHashValue() const
{
    m_pData->m_uHash = CalculateHashValue(GetInternalBuffer());
}

/**
  \brief The hash of the text, computed if not cached (and checked again if cached).
  \return  The hash.
*/
// 0x839F5408
unsigned short EAStringC::UpdateHashValue() const
{
    if (m_pData->m_uHash == 0)
    {
        CalculateHashValue();
#line 943
        APT_ASSERT(m_pData->m_uHash != 0);
    }
    else
    {
        // a cached hash must still be the text's
        unsigned short uOldHash = m_pData->m_uHash;
        CalculateHashValue();
#line 950
        APT_ASSERT(m_pData->m_uHash == uOldHash);
    }
    return (m_pData->m_uHash);
}

/**
  \brief Forgets the cached hash (the text changed).
*/
// 0x839EA1B8
void EAStringC::InvalidateHashValue() const
{
    m_pData->m_uHash = 0;
}

/**
  \brief Whether a character is a Unicode code point.
  \param iCharacter  The character.
  \return            True if no greater than 0x10FFFF.
*/
// 0x839EA1C8
bool EAStringC::UTF8_IsValid(const int iCharacter)
{
    if (iCharacter > 0x10FFFF)
    {
        return (false);
    }
    return (true);
}

#endif // STRING_EASTRING_INL
