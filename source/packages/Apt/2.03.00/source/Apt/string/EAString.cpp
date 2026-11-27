// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAStringC: Apt's reference-counted 8-bit / UTF-8 string: buffer management (shared buffers,
/// copy on change), concatenation, comparison, search and replace, trimming and the UTF-8
/// helpers.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 string/EAString.cpp is the model and gives the definition order.
/// The binary's asserts name this file "string\EAString.cpp" (a relative path); the #line
/// directives give that name and the binary's lines. Version 2.03 differences from 3.02.02: no
/// case-insensitive Find / Replace, no AsciiIndexToUTF8Index (LastIndexOf returns the byte index,
/// UTF8_Find counts inline), no handling of badly-encoded UTF-8, UTF8_SetCharacter returns
/// nothing, buffers are freed through DeallocateBuffer.

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "_Apt.h"
#include "DogmaAllocator.h"
#include "aptstring/eastring.h"

/// The buffer every empty string shares: a StringDataC header whose reference count (0x0101) never
/// reaches zero, size 0, then the terminating zero.
char EAStringC::s_EmptyInternalData[8 + 1] = "\x01\x01\x00\x00\x00\x00\x00\x00";

AptUserFunctions *EAStringC::sAptCallbacks = NULL;

#include "string/EAString.inl"

/**
  \brief Makes a string with room for a text of a length (empty).
  \param uReservedLength  The room in bytes (0: the shared empty string).
*/
// 0x83A0A6E0
EAStringC::EAStringC(const unsigned int uReservedLength)
: m_pData(NULL)
{
    if (uReservedLength)
    {
        AllocateBuffer(uReservedLength);
        SetInternalSize(0);
        InvalidateHashValue();
        *GetInternalBuffer() = '\0';
    }
    else
    {
        // the size is 0: point at the empty string
        m_pData = (DebugDataC *)&s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
}

/**
  \brief Makes a string of a character repeated.
  \param cChar    The character.
  \param uLength  The count (0: the shared empty string).
*/
// 0x83A0A758
EAStringC::EAStringC(const unsigned int cChar, const unsigned int uLength)
: m_pData(NULL)
{
    if (uLength)
    {
        AllocateBuffer(uLength);
        memset(GetInternalBuffer(), cChar, uLength);
        SetInternalSize(uLength);
        InvalidateHashValue();
        *(GetInternalBuffer() + uLength) = '\0';
    }
    else
    {
        // the size is 0: point at the empty string
        m_pData = (DebugDataC *)&s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
}

/**
  \brief Adds a reference to the buffer (the empty string is not counted).
*/
// 0x839EA1E8
void EAStringC::IncreaseInternalRefCount()
{
    if ((char *)m_pData != s_EmptyInternalData)
    {
#line 148 "string\\EAString.cpp"
        APT_ASSERT(m_pData->m_uRefCount <= 0xfffe);
        ++m_pData->m_uRefCount;
    }
}

/**
  \brief Releases a reference to a buffer and frees the buffer with its last reference.
  \param pData  The buffer.
*/
// 0x83A049D8
void EAStringC::DecreaseInternalRefCount(StringDataC *const pData)
{
    if ((char *)pData != s_EmptyInternalData)
    {
        unsigned int uRefCountLocal;
#line 198 "string\\EAString.cpp"
        APT_ASSERT(pData->m_uRefCount >= 1);
        uRefCountLocal = --pData->m_uRefCount;
        if (uRefCountLocal == 0)
        {
            // We need to deallocate the buffer.
            APT_ASSERT((char *)pData != s_EmptyInternalData);      // always true here: compiled out

            DeallocateBuffer(pData, sizeof(StringDataC) + pData->m_uMaxSize + 1);
        }
    }
}

/**
  \brief Shares another string's buffer.
  \param strText  The other string.
  \return         This string.
*/
// 0x83A04A70
EAStringC &EAStringC::operator=(const EAStringC &strText)
{
    // No A == B test: the increase and decrease are very fast, and the case is rare.
    EAStringC *nonConstObject = (EAStringC *)&strText;
    nonConstObject->IncreaseInternalRefCount();
    DecreaseInternalRefCount(m_pData);
    m_pData = strText.m_pData;
    return (*this);
}

/**
  \brief Points the string at a static (string pool) buffer; it is not reference counted.
  \param strStruct  The static buffer.
  \return           This string.
*/
// 0x839EA268
EAStringC &EAStringC::operator=(const StaticStringHelperT &strStruct)
{
    m_pData = (EAStringC::DebugDataC *)&strStruct;
    return (*this);
}

/**
  \brief Whether two strings are equal (sizes first, then a shared buffer, then the bytes).
  \param strText  The other string.
  \return         True if equal.
*/
// 0x839EA270
bool EAStringC::operator==(const EAStringC &strText) const
{
    unsigned int uSize;
    uSize = GetLength();

    if (uSize != strText.GetLength())
    {
        // not the same size: can't be equal
        return (false);
    }

    if (m_pData == strText.m_pData)
    {
        // the same buffer: no need to compare
        return (true);
    }

    // no need to compare the terminating zero
    if (memcmp(GetInternalBuffer(), strText.GetInternalBuffer(), uSize) == 0)
    {
        return (true);
    }

    return (false);
}

/**
  \brief Concatenates two strings.
  \param strText  The string appended.
  \return         The new string.
*/
// 0x83A0A7E8
EAStringC EAStringC::operator+(const EAStringC &strText) const
{
    unsigned int uLength1, uLength2;

    uLength1 = GetLength();
    if (uLength1 == 0)
    {
        return (strText);
    }
    uLength2 = strText.GetLength();
    if (uLength2 == 0)
    {
        return (*this);
    }

    EAStringC strNewText(uLength1 + uLength2);       // reserve the size
    char *pStrBuffer;

    pStrBuffer = strNewText.GetInternalBuffer();
    memcpy(pStrBuffer, GetBuffer(), uLength1);
    memcpy(pStrBuffer + uLength1, strText.GetBuffer(), uLength2);
    pStrBuffer[uLength1 + uLength2] = '\0';
    strNewText.SetInternalSize(uLength1 + uLength2);
    InvalidateHashValue();      // binary bug, kept: clears this string's hash, not strNewText's

    return (strNewText);
}

/**
  \brief Appends a string.
  \param strText  The string appended.
  \return         This string.
*/
// 0x83A0A8C0
EAStringC &EAStringC::operator+=(const EAStringC &strText)
{
    char *pStrBuffer;
    unsigned int uLength1, uLength2;

    uLength1 = GetLength();
    if (uLength1 == 0)
    {
        (*this) = strText;
        return (*this);
    }
    uLength2 = strText.GetLength();
    if (uLength2 == 0)
    {
        return (*this);
    }

    ChangeBuffer(uLength1 + uLength2, 0, uLength1, CB_NO_PUSH_ZERO, uLength1 + uLength2);

    pStrBuffer = GetInternalBuffer();
#line 409 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    memcpy(pStrBuffer + uLength1, strText.GetBuffer(), uLength2 + 1);   // +1 copies the terminating zero

    return (*this);
}

/**
  \brief Concatenates a string and a C string.
  \param pStrText  The text appended.
  \return          The new string.
*/
// 0x83A0A990
EAStringC EAStringC::operator+(const char *const pStrText) const
{
    unsigned int uLength1, uLength2;

    uLength1 = GetLength();
    if (uLength1 == 0)
    {
        return (pStrText);                           // implicit creation of a string
    }
    uLength2 = (unsigned int)strlen(pStrText);
    if (uLength2 == 0)
    {
        return (*this);
    }

    EAStringC strNewText(uLength1 + uLength2);       // reserve the size
    char *pStrBuffer;

    pStrBuffer = strNewText.GetInternalBuffer();
    memcpy(pStrBuffer, GetBuffer(), uLength1);
    memcpy(pStrBuffer + uLength1, pStrText, uLength2);
    pStrBuffer[uLength1 + uLength2] = '\0';
    strNewText.SetInternalSize(uLength1 + uLength2);
    InvalidateHashValue();      // binary bug, kept: clears this string's hash, not strNewText's

    return (strNewText);
}

/**
  \brief Appends a C string.
  \param pStrText  The text appended.
  \return          This string.
*/
// 0x83A0AA98
EAStringC &EAStringC::operator+=(const char *const pStrText)
{
    char *pStrBuffer;
    unsigned int uLength1, uLength2;

    uLength1 = GetLength();
    if (uLength1 == 0)
    {
        (*this) = pStrText;
        return (*this);
    }
    uLength2 = (unsigned int)strlen(pStrText);
    if (uLength2 == 0)
    {
        return (*this);
    }

    ChangeBuffer(uLength1 + uLength2, 0, uLength1, CB_NO_PUSH_ZERO, uLength1 + uLength2);

    pStrBuffer = GetInternalBuffer();
#line 499 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    memcpy(pStrBuffer + uLength1, pStrText, uLength2 + 1);      // +1 copies the terminating zero

    return (*this);
}

/**
  \brief Concatenates a C string and a string.
  \param pStrText  The text.
  \param strText   The string appended.
  \return          The new string.
*/
// 0x83A0AB98
EAStringC operator+(const char *const pStrText, const EAStringC &strText)
{
    unsigned int uLength1, uLength2;

    uLength2 = strText.GetLength();                  // the string first: it is faster
    if (uLength2 == 0)
    {
        return (pStrText);                           // implicit creation of a string
    }
    uLength1 = (unsigned int)strlen(pStrText);
    if (uLength1 == 0)
    {
        return (strText);
    }

    EAStringC strNewText(uLength1 + uLength2);       // reserve the size
    char *pStrBuffer;

    pStrBuffer = strNewText.GetInternalBuffer();
    memcpy(pStrBuffer, pStrText, uLength1);
    memcpy(pStrBuffer + uLength1, strText.GetBuffer(), uLength2);
    pStrBuffer[uLength1 + uLength2] = '\0';
    strNewText.SetInternalSize(uLength1 + uLength2);
    strNewText.InvalidateHashValue();

    return (strNewText);
}

/**
  \brief Whether the text sorts before another string's.
  \param strText  The other string.
  \return         True if less.
*/
// 0x839EA2E8
bool EAStringC::operator<(const EAStringC &strText) const
{
    if (m_pData == strText.m_pData)
    {
        // the same buffer: no need to compare
        return (false);
    }

    if (strcmp(GetInternalBuffer(), strText.GetInternalBuffer()) < 0)
    {
        return (true);
    }

    return (false);
}

/**
  \brief Whether the text sorts before or equal to another string's.
  \param strText  The other string.
  \return         True if less or equal.
*/
// 0x839EA340
bool EAStringC::operator<=(const EAStringC &strText) const
{
    if (m_pData == strText.m_pData)
    {
        // the same buffer: no need to compare
        return (true);
    }

    if (strcmp(GetInternalBuffer(), strText.GetInternalBuffer()) <= 0)
    {
        return (true);
    }

    return (false);
}

/**
  \brief Whether two strings are equal, ignoring case.
  \param strText  The other string.
  \return         True if equal.
*/
// 0x839EA398
bool EAStringC::EqualNoCase(const EAStringC &strText) const
{
    unsigned int uSize;
    uSize = GetLength();

    if (uSize != strText.GetLength())
    {
        // not the same size: can't be equal
        return (false);
    }

    if (m_pData == strText.m_pData)
    {
        // the same buffer: no need to compare
        return (true);
    }

    if (APT_STRING_NOCASE_COMPARE(GetInternalBuffer(), strText.GetInternalBuffer()) == 0)
    {
        return (true);
    }

    return (false);
}

/**
  \brief Whether two hashed strings are equal, ignoring case: buffers, then hashes, then text.
  \param strText  The other string.
  \return         True if equal.
*/
// 0x839EA410
bool EAStringC::EqualNoCaseHash(const EAStringC &strText) const
{
    // The pointers first: they are read either way, and this saves a cache miss on the hashes.
    if (m_pData == strText.m_pData)
    {
        return (true);
    }

    if (GetHashValue() != strText.GetHashValue())
    {
        // different hashes: can't be the same
        return (false);
    }

    // Same hash: compare the text without testing the size (it almost always matches).
    return (APT_STRING_NOCASE_COMPARE(GetBuffer(), strText.GetBuffer()) == 0);
}

/**
  \brief Allocates a buffer for a text of a size (one reference; the room is the size rounded up
         to the allocation's 4-byte alignment).
  \param uSize  The text size in bytes.
*/
// 0x83A04AC0
void EAStringC::AllocateBuffer(const unsigned int uSize)
{
#line 722 "string\\EAString.cpp"
    APT_ASSERT(uSize > 0);

    // the text, the header and the terminating zero
    unsigned int uAllocateSize = sizeof(StringDataC) + uSize + 1;

    uAllocateSize += 3;     // any allocator aligns to at least 4 bytes: use the padding
    uAllocateSize &= -4;
#line 729 "string\\EAString.cpp"
    APT_ASSERT(uAllocateSize < 0xffff);

    m_pData = (DebugDataC *)gpNonGCPoolManager->SizeVerifyAllocate(uAllocateSize);

    SetInternalRefCount(1);             // one reference at creation
    SetInternalMaxSize(uAllocateSize - sizeof(StringDataC) - 1);
}

/**
  \brief Gives a buffer back to the non-GC pool.
  \param pBuffer  The buffer.
  \param uSize    Its size in bytes (checked against the size the pool stored).
*/
// 0x83A04970
void EAStringC::DeallocateBuffer(const void *const pBuffer, const unsigned int uSize)
{
    gpNonGCPoolManager->SizeVerifyDeallocate((void *)pBuffer, uSize);
}

/**
  \brief The case-insensitive FNV-1 hash of a text (folded to 16 bits; ZERO_HASH for 0).
  \param pText  The text.
  \return       The hash.
*/
// 0x839EA498
unsigned short EAStringC::CalculateHashValue(const char *const pText)
{
    unsigned int uHash = 0x811c9dc5;    // seed
    int c;
    const char *pStr = pText;

    while ((c = *pStr++) != 0)
    {
        if ((c <= 'Z') && (c >= 'A'))
        {
            c += 32;
        }

        uHash ^= c;
        uHash *= 0x1000193;
    }

    if ((unsigned short)uHash == 0)
    {
        return (ZERO_HASH);     // 0 means "not computed"
    }
    return (unsigned short)uHash;
}

/**
  \brief The size of the UTF-8 character at a buffer.
  \param pBuffer  The character.
  \return         Its size in bytes (1 to 4).
*/
// 0x839F54C8
int EAStringC::UTF8_GetCharacterSize(const char *const pBuffer)
{
    unsigned char cChar0;

    UTF8_GetCharacter(pBuffer);         // only to check that the character is valid

    cChar0 = (unsigned char)*pBuffer;
#line 803 "string\\EAString.cpp"
    APT_ASSERT((cChar0 != 0xFE) && (cChar0 != 0xFF));   // no byte can be 0xFE or 0xFF
    if (cChar0 <= 127)
    {
        return (1);
    }
    else
    {
#line 810 "string\\EAString.cpp"
        APT_ASSERT((cChar0 & 0xC0) == 0xC0);
        if ((cChar0 & 0xE0) == 0xC0)
        {
            return (2);
        }
        else if ((cChar0 & 0xF0) == 0xE0)
        {
            return (3);
        }
        else
        {
            // Unicode, not UCS-4
            return (4);
        }
    }
}

/**
  \brief The size of a character in UTF-8.
  \param iCharacter  The character.
  \return            Its size in bytes (1 to 4).
*/
// 0x839EA500
int EAStringC::UTF8_GetCharacterSize(const int iCharacter)
{
#line 847 "string\\EAString.cpp"
    APT_ASSERT(UTF8_IsValid(iCharacter));
    if (iCharacter < 0x80)
    {
        return (1);
    }
    else if (iCharacter < 0x0800)
    {
        return (2);
    }
    else if (iCharacter < 0x10000)
    {
        return (3);
    }
    else
    {
#line 862 "string\\EAString.cpp"
        APT_ASSERT(iCharacter < 00200000);
        // Unicode, not UCS-4: at most 4 bytes (http://www.cl.cam.ac.uk/~mgk25/unicode.html#utf-8)
        return (4);
    }
}

/**
  \brief The address of a UTF-8 character of a text.
  \param pBuffer  The text.
  \param iIndex   The character index.
  \return         The character, or NULL past the end of the text.
*/
// 0x839F5588
const char *EAStringC::UTF8_GetBuffer(const char *const pBuffer, const int iIndex)
{
    int i;
    int iCharacter;
    const char *pBufferToParse = pBuffer;

    for (i = 0; i < iIndex; ++i)
    {
        pBufferToParse = UTF8_ReadCharacter(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            // past the UTF-8 size: NULL says so
            return (NULL);
        }
    }
    return (pBufferToParse);
}

/**
  \brief The number of UTF-8 characters of a text.
  \param pBuffer  The text.
  \return         The character count.
*/
// 0x839F55F0
int EAStringC::UTF8_GetSize(const char *const pBuffer)
{
    int nSize = 0;
    int iCharacter;
    const char *pBufferToParse = pBuffer;
    for (;; ++nSize)
    {
        pBufferToParse = UTF8_ReadCharacter(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
    }
    return (nSize);
}

/**
  \brief Decodes the UTF-8 character at a buffer.
  \param pBuffer  The character.
  \return         The character's code point.
*/
// 0x839EA5C0
int EAStringC::UTF8_GetCharacter(const char *const pBuffer)
{
    int unicode = 0;
    unsigned char cChar0, cChar1, cChar2, cChar3;

    cChar0 = (unsigned char)*pBuffer;
#line 959 "string\\EAString.cpp"
    APT_ASSERT((cChar0 != 0xFE) && (cChar0 != 0xFF));   // no byte can be 0xFE or 0xFF
    if (cChar0 <= 127)
    {
        unicode = cChar0;
    }
    else
    {
#line 966 "string\\EAString.cpp"
        APT_ASSERT((cChar0 & 0xC0) == 0xC0);            // the top two bits must be 1
        if ((cChar0 & 0xE0) == 0xC0)
        {
            unicode = (cChar0 & 0x1F) << 6;

            cChar1 = *(pBuffer + 1);
#line 973 "string\\EAString.cpp"
            APT_ASSERT((cChar1 & 0xC0) == 0x80);        // every following byte is b10xxxxxx
            unicode |= cChar1 & 0x3F;

            APT_ASSERT(unicode >= 0x80);                // the shortest coding
            APT_ASSERT(unicode < 0x0800);
        }
        else if ((cChar0 & 0xF0) == 0xE0)
        {
            unicode = (cChar0 & 0xF) << 12;

            cChar1 = *(pBuffer + 1);
#line 984 "string\\EAString.cpp"
            APT_ASSERT((cChar1 & 0xC0) == 0x80);        // every following byte is b10xxxxxx
            unicode |= (cChar1 & 0x3F) << 6;

            cChar2 = *(pBuffer + 2);
            APT_ASSERT((cChar2 & 0xC0) == 0x80);
            unicode |= cChar2 & 0x3F;

            APT_ASSERT(unicode >= 0x800);               // the shortest coding
            APT_ASSERT(unicode < 0x10000);
        }
        else
        {
#line 996 "string\\EAString.cpp"
            APT_ASSERT((cChar0 & 0xf8) == 0xf0);        // Unicode, not UCS-4
            unicode = (cChar0 & 0x7) << 18;

            cChar1 = *(pBuffer + 1);
            APT_ASSERT((cChar1 & 0xC0) == 0x80);        // every following byte is b10xxxxxx
            unicode |= (cChar1 & 0x3F) << 12;

            cChar2 = *(pBuffer + 2);
            APT_ASSERT((cChar2 & 0xC0) == 0x80);
            unicode |= (cChar2 & 0x3F) << 6;

            cChar3 = *(pBuffer + 3);
            APT_ASSERT((cChar3 & 0xC0) == 0x80);
            unicode |= cChar3 & 0x3F;

            APT_ASSERT(unicode >= 0x10000);             // the shortest coding
            APT_ASSERT(unicode <= 0x10FFFF);            // Unicode, not UCS-4
        }
    }

#line 1016 "string\\EAString.cpp"
    APT_ASSERT(UTF8_IsValid(unicode));
    return (unicode);
}

/**
  \brief Overwrites the UTF-8 character at a buffer with a character of the same size.
  \param pBuffer     The character.
  \param iCharacter  The new character.
*/
// 0x839F5648
void EAStringC::UTF8_SetCharacter(char *const pBuffer, const int iCharacter)
{
    // only works if the old and new characters have the same size
#line 1040 "string\\EAString.cpp"
    APT_ASSERT(iCharacter != 0);
    APT_ASSERT(UTF8_GetCharacter(pBuffer) != 0);
    APT_ASSERT(UTF8_GetCharacterSize(pBuffer) == UTF8_GetCharacterSize(iCharacter));
    APT_ASSERT(UTF8_IsValid(iCharacter));

    if (iCharacter < 0x80)
    {
        *pBuffer = (char)iCharacter;
    }
    else if (iCharacter < 0x0800)
    {
        *(pBuffer + 0) = (iCharacter >> 6) | 0xC0;
        *(pBuffer + 1) = (iCharacter & 0x3F) | 0x80;
    }
    else if (iCharacter < 0x10000)
    {
        *(pBuffer + 0) = (iCharacter >> 12) | 0xE0;
        *(pBuffer + 1) = ((iCharacter >> 6) & 0x3F) | 0x80;
        *(pBuffer + 2) = (iCharacter & 0x3F) | 0x80;
    }
    else
    {
        *(pBuffer + 0) = (iCharacter >> 18) | 0xF0;
        *(pBuffer + 1) = ((iCharacter >> 12) & 0x3F) | 0x80;
        *(pBuffer + 2) = ((iCharacter >> 6) & 0x3F) | 0x80;
        *(pBuffer + 3) = (iCharacter & 0x3F) | 0x80;
    }
}

/**
  \brief Makes the string one UTF-8 character (the buffer must have room for it).
  \param iCharacter  The character.
*/
// 0x839F57E8
void EAStringC::UTF8_SetOneCharacter(const int iCharacter)
{
    char *pBuffer = GetInternalBuffer();
    if (iCharacter < 0x80)
    {
        *pBuffer = (char)iCharacter;
        *(pBuffer + 1) = '\0';
        SetInternalSize(1);
    }
    else if (iCharacter < 0x0800)
    {
        *(pBuffer + 0) = (iCharacter >> 6) | 0xC0;
        *(pBuffer + 1) = (iCharacter & 0x3F) | 0x80;
        *(pBuffer + 2) = '\0';
        SetInternalSize(2);
    }
    else if (iCharacter < 0x10000)
    {
        *(pBuffer + 0) = (iCharacter >> 12) | 0xE0;
        *(pBuffer + 1) = ((iCharacter >> 6) & 0x3F) | 0x80;
        *(pBuffer + 2) = (iCharacter & 0x3F) | 0x80;
        *(pBuffer + 3) = '\0';
        SetInternalSize(3);
    }
    else
    {
        *(pBuffer + 0) = (iCharacter >> 18) | 0xF0;
        *(pBuffer + 1) = ((iCharacter >> 12) & 0x3F) | 0x80;
        *(pBuffer + 2) = ((iCharacter >> 6) & 0x3F) | 0x80;
        *(pBuffer + 3) = (iCharacter & 0x3F) | 0x80;
        *(pBuffer + 4) = '\0';
        SetInternalSize(4);
    }
    InvalidateHashValue();
}

/**
  \brief Decodes the UTF-8 character at a buffer and steps past it.
  \param pBuffer     The character.
  \param iCharacter  Receives the character's code point.
  \return            The next character.
*/
// 0x839EA8B8
const char *EAStringC::UTF8_ReadCharacter(const char *const pBuffer, int *const iCharacter)
{
    int unicode = 0;
    unsigned char cChar0, cChar1, cChar2, cChar3;
    const char *pCurrentBuffer;

    cChar0 = (unsigned char)*pBuffer;
#line 1149 "string\\EAString.cpp"
    APT_ASSERT((cChar0 != 0xFE) && (cChar0 != 0xFF));   // no byte can be 0xFE or 0xFF
    if (cChar0 <= 127)
    {
        unicode = cChar0;
        pCurrentBuffer = pBuffer + 1;
    }
    else
    {
#line 1157 "string\\EAString.cpp"
        APT_ASSERT((cChar0 & 0xC0) == 0xC0);            // the top two bits must be 1
        if ((cChar0 & 0xE0) == 0xC0)
        {
            unicode = (cChar0 & 0x1F) << 6;

            cChar1 = *(pBuffer + 1);
#line 1164 "string\\EAString.cpp"
            APT_ASSERT((cChar1 & 0xC0) == 0x80);        // every following byte is b10xxxxxx
            unicode |= cChar1 & 0x3F;

            APT_ASSERT(unicode >= 0x80);                // the shortest coding
            APT_ASSERT(unicode < 0x0800);

            pCurrentBuffer = pBuffer + 2;
        }
        else if ((cChar0 & 0xF0) == 0xE0)
        {
            unicode = (cChar0 & 0xF) << 12;

            cChar1 = *(pBuffer + 1);
#line 1177 "string\\EAString.cpp"
            APT_ASSERT((cChar1 & 0xC0) == 0x80);        // every following byte is b10xxxxxx
            unicode |= (cChar1 & 0x3F) << 6;

            cChar2 = *(pBuffer + 2);
            APT_ASSERT((cChar2 & 0xC0) == 0x80);
            unicode |= cChar2 & 0x3F;

            APT_ASSERT(unicode >= 0x800);               // the shortest coding
            APT_ASSERT(unicode < 0x10000);

            pCurrentBuffer = pBuffer + 3;
        }
        else
        {
#line 1191 "string\\EAString.cpp"
            APT_ASSERT((cChar0 & 0xf8) == 0xf0);        // Unicode, not UCS-4
            unicode = (cChar0 & 0x7) << 18;

            cChar1 = *(pBuffer + 1);
            APT_ASSERT((cChar1 & 0xC0) == 0x80);        // every following byte is b10xxxxxx
            unicode |= (cChar1 & 0x3F) << 12;

            cChar2 = *(pBuffer + 2);
            APT_ASSERT((cChar2 & 0xC0) == 0x80);
            unicode |= (cChar2 & 0x3F) << 6;

            cChar3 = *(pBuffer + 3);
            APT_ASSERT((cChar3 & 0xC0) == 0x80);
            unicode |= cChar3 & 0x3F;

            APT_ASSERT(unicode >= 0x10000);             // the shortest coding
            APT_ASSERT(unicode <= 0x10FFFF);            // Unicode, not UCS-4

            pCurrentBuffer = pBuffer + 4;
        }
    }

#line 1213 "string\\EAString.cpp"
    APT_ASSERT(UTF8_IsValid(unicode));
    *iCharacter = unicode;

    return (pCurrentBuffer);
}

/**
  \brief Copies another string's text into a buffer of this string's own (no sharing).
  \param strText  The other string.
  \return         This string.
*/
// 0x83A11E38
EAStringC &EAStringC::Duplicate(const EAStringC &strText)
{
    unsigned int uLength;
    char *pStrBuffer;

    uLength = strText.GetLength();
    ReserveSize(uLength);
    pStrBuffer = GetInternalBuffer();
#line 1242 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    memcpy(pStrBuffer, strText.GetBuffer(), uLength);
    pStrBuffer[uLength] = '\0';
    SetInternalSize(uLength);
    m_pData->m_uHash = strText.m_pData->m_uHash;    // a duplicate: the same hash

    return (*this);
}

/**
  \brief Makes room for a text of a size, keeping the text (cut to the size).
  \param uSize  The size in bytes.
*/
// 0x83A0AC98
void EAStringC::ReserveSize(const unsigned int uSize)
{
    unsigned int uCopySize;
    uCopySize = GetLength();            // keep the whole text
    if (uCopySize > uSize)
    {
        uCopySize = uSize;              // clamped to the room asked
    }
    ChangeBuffer(uSize, 0, uCopySize, CB_PUSH_ZERO, uCopySize);
}

/**
  \brief Whether the buffer has room for a text of a size.
  \param uSize  The size in bytes.
  \return       True if there is room.
*/
// 0x839EABE8
bool EAStringC::IsEnoughSize(const unsigned int uSize) const
{
    if (uSize < GetInternalMaxSize())
    {
        return (true);
    }
    else
    {
        return (false);
    }
}

/**
  \brief Appends up to a number of bytes of a text.
  \param pStrText  The text.
  \param uSize     The most bytes appended.
  \return          This string.
*/
// 0x83A0ACC0
EAStringC &EAStringC::Append(const char *const pStrText, const unsigned int uSize)
{
    const char *pStrCount;
    char *pStrBuffer;
    unsigned int uLength1, uLength2;

    pStrCount = pStrText;
    for (uLength2 = 0; uLength2 < uSize; ++uLength2)
    {
        if (*pStrCount++ == 0)
        {
            break;
        }
    }
    if (uLength2 == 0)
    {
        return (*this);
    }
    // uLength2 is the smaller of the text's length and uSize (no strlen: the text may be long).

    uLength1 = GetLength();

    ChangeBuffer(uLength1 + uLength2, 0, uLength1, CB_PUSH_ZERO, uLength1 + uLength2);

    pStrBuffer = GetInternalBuffer();
#line 1349 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    pStrBuffer += uLength1;

    memcpy(pStrBuffer, pStrText, uLength2);         // ChangeBuffer wrote the terminating zero

    return (*this);
}

/**
  \brief Appends formatted text (vsnprintf, growing the buffer until it fits).
  \param pStrFormat  The format.
*/
// 0x83A0AD88
void EAStringC::AppendFormat(const char *const pStrFormat, ...)
{
#line 1378 "string\\EAString.cpp"
    APT_ASSERT(pStrFormat != NULL);

    unsigned int uSize;
    unsigned int uBasicSize;
    int iFilled;
    char *pStrBuffer;
    va_list Args;

    uSize = 4 * (unsigned int)strlen(pStrFormat);
    uBasicSize = GetLength();

    va_start(Args, pStrFormat);

    for (;;)
    {
        // reserve enough room (resets the size at the same time)
        ChangeBuffer(uBasicSize + uSize, 0, 0, CB_NO_PUSH_ZERO, 0);

        pStrBuffer = GetInternalBuffer();
#line 1397 "string\\EAString.cpp"
        APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");

        iFilled = _vsnprintf(pStrBuffer + uBasicSize, GetInternalMaxSize() - uBasicSize, pStrFormat, Args);
        if (iFilled >= 0)
        {
            // it fitted
            break;
        }

        // not enough room: try twice the size
        uSize *= 2;
    }

    *(pStrBuffer + uBasicSize + iFilled) = '\0';    // the terminating zero, to be sure
    SetInternalSize(uBasicSize + iFilled);
    InvalidateHashValue();
    va_end(Args);
}

/**
  \brief Makes the string formatted text.
  \param pStrFormat  The format.
*/
// 0x83A11F28
void EAStringC::Format(const char *const pStrFormat, ...)
{
    va_list Args;
#line 1444 "string\\EAString.cpp"
    APT_ASSERT(pStrFormat != NULL);
    va_start(Args, pStrFormat);

    vsFormat(pStrFormat, Args);

    va_end(Args);
}

/**
  \brief Makes the string formatted text from an argument list (growing the buffer until it
         fits).
  \param pStrFormat  The format.
  \param Args        The arguments.
*/
// 0x83A0AEE8
void EAStringC::vsFormat(const char *const pStrFormat, va_list Args)
{
#line 1473 "string\\EAString.cpp"
    APT_ASSERT(pStrFormat != NULL);

    int iSize;
    int iFilled;
    char *pStrBuffer;

    iSize = 4 * (unsigned int)strlen(pStrFormat);

    for (;;)
    {
        ChangeBuffer(iSize, 0, 0, CB_NO_PUSH_ZERO, 0);    // reserve enough room, resetting the size

        pStrBuffer = GetInternalBuffer();
#line 1486 "string\\EAString.cpp"
        APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");

        iFilled = _vsnprintf(pStrBuffer, GetInternalMaxSize(), pStrFormat, Args);
        if (iFilled >= 0)
        {
            // it fitted
            break;
        }

        // not enough room: try twice the size
        iSize *= 2;
    }

    *(pStrBuffer + iFilled) = '\0';     // the terminating zero, to be sure
    SetInternalSize(iFilled);
    InvalidateHashValue();
    va_end(Args);
}

/**
  \brief Finds a text in the string.
  \param pStrText  The text.
  \param iStart    The byte index the search starts at.
  \return          The byte index found, or -1.
*/
// 0x839EAC00
int EAStringC::Find(const char *const pStrText, const int iStart) const
{
#line 1532 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    const char *pFound;
    int iPos;

    if (iStart >= (int)GetLength())
    {
        // past the end: not found
        return (-1);
    }
    iPos = iStart;
    if (iPos < 0)
    {
        // before the string: start at the beginning
        iPos = 0;
    }

    pFound = strstr(GetBuffer() + iPos, pStrText);
    if (pFound)
    {
        return (pFound - GetBuffer());
    }
    else
    {
        // not found
        return (-1);
    }
}

/**
  \brief Finds a character in the string.
  \param cChar   The character.
  \param iStart  The byte index the search starts at.
  \return        The byte index found, or -1.
*/
// 0x839EACA0
int EAStringC::Find(const char cChar, const int iStart) const
{
    const char *pFound;
    int iPos;

    if (iStart >= (int)GetLength())
    {
        // past the end: not found
        return (-1);
    }
    iPos = iStart;
    if (iPos < 0)
    {
        // before the string: start at the beginning
        iPos = 0;
    }

    pFound = strchr(GetBuffer() + iPos, cChar);
    if (pFound)
    {
        return (pFound - GetBuffer());
    }
    else
    {
        // not found
        return (-1);
    }
}

/**
  \brief Finds the last occurrence of a text, searching back from an index.
  \param pSubstring  The text.
  \param iLastIdx    The last byte index a match may start at.
  \return            The byte index found, or -1.
*/
// 0x839EAD28
int EAStringC::LastIndexOf(const char *const pSubstring, const int iLastIdx) const
{
    // start at the last possible position in the string
    int iIndex = (int)(GetLength() - strlen(pSubstring));

    if (iLastIdx < iIndex)
    {
        iIndex = iLastIdx;
    }

    while (iIndex >= 0)
    {
        const char *pInStr = GetBuffer() + iIndex;
        const char *pInSub = pSubstring;
        // compare until a mismatch or the end of the text
        while (*pInSub && (*(pInStr++) == *(pInSub++)))
        {
        }
        // Binary bug, kept: the mismatching character was stepped over too, so a mismatch on
        // the last character also counts as a match.
        if (*pInSub == 0)
        {
            return iIndex;
        }
        // search backwards
        --iIndex;
    }

    // no match
    return -1;
}

/**
  \brief Not implemented (asserts).
  \param pStrText  A set of characters.
  \return          -1.
*/
// 0x839EADD0
int EAStringC::FindOneOf(const char *const pStrText) const
{
#line 1670 "string\\EAString.cpp"
    APT_ASSERT(false);      // not implemented
    return -1;
}

/**
  \brief Not implemented (asserts).
  \param cChar  The character.
  \return       0.
*/
// 0x839EAE18
int EAStringC::ReverseFind(const char cChar) const
{
#line 1705 "string\\EAString.cpp"
    APT_ASSERT(false);      // not implemented
    return (0);
}

/**
  \brief Deletes bytes of the text.
  \param iIndex  The first byte deleted.
  \param iCount  The count (none or a range ending before the text clears the string).
  \return        The new size.
*/
// 0x83A0B018
int EAStringC::Delete(const int iIndex, const int iCount)
{
    int iClampedIndex = iIndex;
    int iClampedEnd = iIndex + iCount;
    int iOldSize;
    int newSize;

    if (iCount <= 0)
    {
        Clear();
        return (0);
    }
    if (iClampedEnd <= 0)
    {
        Clear();
        return (0);
    }

    if (iClampedIndex < 0)
    {
        iClampedIndex = 0;
    }

    iOldSize = GetLength();
    if (iClampedEnd >= iOldSize)
    {
        iClampedEnd = iOldSize;
    }

    if (iClampedIndex == 0)
    {
        // removing from the beginning
        newSize = iOldSize - iClampedEnd;
        ChangeBuffer(newSize, iClampedEnd, newSize, CB_PUSH_ZERO, newSize);
        return (newSize);
    }
    if (iClampedEnd == iOldSize)
    {
        // removing the end
        ChangeBuffer(iClampedIndex, 0, iClampedIndex, CB_PUSH_ZERO, iClampedIndex);
        return (iClampedIndex);
    }

    char *pOldBuffer = GetInternalBuffer();
#line 1778 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    newSize = iClampedIndex + (iOldSize - iClampedEnd);
    ChangeBuffer(newSize, 0, iClampedIndex, CB_NO_PUSH_ZERO, newSize);
    // The string only shrinks, so there is no reallocation (except for a shared buffer) and the
    // old buffer is still there; +1 copies the terminating zero.
    memcpy(GetInternalBuffer() + iClampedIndex, pOldBuffer + iClampedEnd, (iOldSize - iClampedEnd) + 1);
    return (newSize);
}

/**
  \brief Removes every occurrence of a character.
  \param cRemove  The character.
  \return         The number removed.
*/
// 0x83A11FC0
int EAStringC::Remove(const char cRemove)
{
    char strText[2] = "*";
    strText[0] = cRemove;

    return (Replace(strText, ""));
}

/**
  \brief Not implemented (asserts).
  \param iIndex    The byte index.
  \param pStrText  The text.
  \return          0.
*/
// 0x839EAE60
int EAStringC::Insert(const int iIndex, const char *const pStrText)
{
#line 1835 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);
    APT_ASSERT(false);      // not implemented
    return (0);
}

/**
  \brief Not implemented (asserts).
  \param iIndex  The byte index.
  \param cChar   The character.
  \return        0.
*/
// 0x839EAED8
int EAStringC::Insert(const int iIndex, const char cChar)
{
#line 1861 "string\\EAString.cpp"
    APT_ASSERT(false);      // not implemented
    return (0);
}

/**
  \brief Replaces every occurrence of a text with another.
  \param pStrOld  The text replaced.
  \param pStrNew  The replacement.
  \return         The number replaced.
*/
// 0x83A0B168
int EAStringC::Replace(const char *const pStrOld, const char *const pStrNew)
{
    const char *pStrOccurence;
    const char *pStrStart;
    unsigned int uSize;
    unsigned int uSizeOld, uSizeNew;
    int iInstancesNbr;

#line 1892 "string\\EAString.cpp"
    APT_ASSERT(pStrOld != NULL);
    APT_ASSERT(pStrNew != NULL);

    uSizeOld = (unsigned int)strlen(pStrOld);
    if (uSizeOld == 0)
    {
        return (0);
    }
    uSizeNew = (unsigned int)strlen(pStrNew);

    // First pass: count the occurrences for the new size.
    iInstancesNbr = 0;
    pStrStart = GetBuffer();
    for (;;)
    {
        pStrOccurence = strstr(pStrStart, pStrOld);
        if (pStrOccurence == NULL)
        {
            break;
        }
        ++iInstancesNbr;
        pStrStart = pStrOccurence + uSizeOld;       // search again after the occurrence
    }

    if (iInstancesNbr == 0)
    {
        // nothing to replace
        return (0);
    }

    uSize = GetLength();
    uSize += (uSizeNew - uSizeOld) * iInstancesNbr;     // the new size

#line 1926 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");

    // Second pass: replace, into another buffer because of the overlap.
    EAStringC strBuffer(uSize);                     // room for the new size
    char *pStrBuffer;
    char *pStrOldBuffer;
    int i;
    int iShift;

    pStrStart = GetBuffer();
    pStrBuffer = pStrOldBuffer = strBuffer.GetInternalBuffer();
    for (i = 0; i < iInstancesNbr; ++i)
    {
        pStrOccurence = strstr(pStrStart, pStrOld);
#line 1945 "string\\EAString.cpp"
        APT_ASSERT(pStrOccurence != NULL);          // must agree with the first pass

        iShift = pStrOccurence - pStrStart;
        if (iShift)
        {
            memcpy(pStrBuffer, pStrStart, iShift);  // the text before the occurrence
            pStrBuffer += iShift;
        }

        pStrStart = pStrOccurence + uSizeOld;       // skip it in the old text

        memcpy(pStrBuffer, pStrNew, uSizeNew);      // the replacement
        pStrBuffer += uSizeNew;
    }

    // the text after the last occurrence
    iShift = uSize - (pStrBuffer - pStrOldBuffer);
    if (iShift)
    {
        memcpy(pStrBuffer, pStrStart, iShift);
        pStrBuffer += iShift;
    }

    *pStrBuffer = '\0';
    strBuffer.SetInternalSize(uSize);
    strBuffer.InvalidateHashValue();

    (*this) = strBuffer;        // share the new buffer, release the old one
    return (iInstancesNbr);
}

/**
  \brief Replaces every occurrence of a character with another (neither may be 0).
  \param cOld  The character replaced.
  \param cNew  The replacement.
  \return      0 (the count is not kept).
*/
// 0x839EAF20
int EAStringC::Replace(const char cOld, const char cNew)
{
    const char *pStrStart;
    char *pStrBuffer;
    const char *pStrInstance;
    int iInstancesNbr;

#line 2003 "string\\EAString.cpp"
    APT_ASSERT(cOld != '\0');       // can't be used on the terminating zero
    APT_ASSERT(cNew != '\0');       // that would change the size

    pStrStart = GetBuffer();
    iInstancesNbr = 0;
    for (;;)
    {
        pStrInstance = strchr(pStrStart, cOld);
        if (pStrInstance == NULL)
        {
            break;
        }

        pStrBuffer = (char *)pStrInstance;
        *pStrBuffer = cNew;

        pStrStart = pStrInstance + 1;
    }
    return (iInstancesNbr);
}

/**
  \brief The first bytes of the text.
  \param iCount  The count.
  \return        The new string.
*/
// 0x83A0B3C0
EAStringC EAStringC::Left(const int iCount) const
{
    if (iCount <= 0)
    {
        return (EAStringC(EMPTY_STRING));
    }
    if ((unsigned int)iCount >= GetLength())
    {
        // the whole string
        return (*this);
    }

    EAStringC strText(*this);
    // copies the buffer at a room closer to iCount
    strText.ChangeBuffer(iCount, 0, iCount, CB_PUSH_ZERO, iCount);
    return (strText);
}

/**
  \brief The last bytes of the text.
  \param iCount  The count.
  \return        The new string.
*/
// 0x83A0B468
EAStringC EAStringC::Right(const int iCount) const
{
    int iOffset;
    if (iCount <= 0)
    {
        return (EAStringC(EMPTY_STRING));
    }
    iOffset = GetLength() - iCount;
    if (iOffset <= 0)
    {
        // the whole string
        return (*this);
    }

    EAStringC strText(*this);
    // copies the buffer at a room closer to iCount
    strText.ChangeBuffer(iCount, iOffset, iCount, CB_PUSH_ZERO, iCount);
    return (strText);
}

/**
  \brief The text from a byte index on.
  \param iFirst  The first byte.
  \return        The new string.
*/
// 0x83A0B508
EAStringC EAStringC::Mid(const int iFirst) const
{
    int iSize;

    if (iFirst <= 0)
    {
        return (*this);
    }

    iSize = GetLength() - iFirst;
    if (iSize <= 0)
    {
        return (EAStringC(EMPTY_STRING));
    }

    EAStringC strText(*this);
    // copies the buffer at a room closer to the size
    strText.ChangeBuffer(iSize, iFirst, iSize, CB_PUSH_ZERO, iSize);
    return (strText);
}

/**
  \brief Bytes of the text from an index.
  \param iFirst  The first byte (a negative index shortens the count).
  \param iCount  The count.
  \return        The new string.
*/
// 0x83A0B5A8
EAStringC EAStringC::Mid(const int iFirst, const int iCount) const
{
    int iSize;
    int iClampedFirst = iFirst;
    int iClampedCount = iCount;

    if (iClampedFirst < 0)
    {
        iClampedCount += iClampedFirst;     // the count left after the start
        iClampedFirst = 0;
    }

    if (iClampedCount <= 0)
    {
        return (EAStringC(EMPTY_STRING));
    }

    iSize = GetLength() - iClampedFirst;
    if (iSize <= 0)
    {
        return (EAStringC(EMPTY_STRING));
    }

    if (iClampedCount < iSize)
    {
        iSize = iClampedCount;
    }

    EAStringC strText(*this);
    // binary bug, kept: copies from the unclamped iFirst
    strText.ChangeBuffer(iSize, iFirst, iSize, CB_PUSH_ZERO, iSize);
    return (strText);
}

/**
  \brief Makes the text lower case (the hash is case-insensitive: unchanged).
  \return  This string.
*/
// 0x83A0B668
EAStringC &EAStringC::MakeLower()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);    // a buffer of its own if shared
    _strlwr(GetInternalBuffer());
#line 2222 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    return (*this);
}

/**
  \brief Makes the text upper case (the hash is case-insensitive: unchanged).
  \return  This string.
*/
// 0x83A0B6F8
EAStringC &EAStringC::MakeUpper()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);    // a buffer of its own if shared
    _strupr(GetInternalBuffer());
#line 2259 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    return (*this);
}

/**
  \brief Reverses the bytes of the text.
  \return  This string.
*/
// 0x83A0B788
EAStringC &EAStringC::MakeReverse()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);    // a buffer of its own if shared
    char *pBuffer;
    char *pEndBuffer;
    char cTemp;
    unsigned int uSize;

    uSize = GetLength();
    if (uSize <= 1)
    {
        // nothing to reverse
        return (*this);
    }

    pBuffer = GetInternalBuffer();
#line 2300 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    pEndBuffer = (char *)pBuffer + uSize - 1;
    while (pBuffer < pEndBuffer)
    {
        cTemp = *pBuffer;
        *pBuffer = *pEndBuffer;
        *pEndBuffer = cTemp;
        ++pBuffer;
        --pEndBuffer;
    }
    // the hash changes
    InvalidateHashValue();
    return (*this);
}

/**
  \brief Removes the leading characters that are in a set.
  \param pStrText  The set of characters.
  \return          This string.
*/
// 0x83A0B840
EAStringC &EAStringC::TrimLeft(const char *const pStrText)
{
#line 2339 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    const char *pBuffer;
    char cChar;
    unsigned int i, uSize;

    uSize = GetLength();
    pBuffer = GetBuffer();
    for (i = 0; i < uSize; ++i)
    {
        cChar = *pBuffer++;
        if (strchr(pStrText, cChar) == 0)
        {
            // the first character not in the set
            break;
        }
    }

    EAStringC strText;
    strText = Mid(i);
    *this = strText;
    return (*this);
}

/**
  \brief Removes the trailing characters that are in a set.
  \param pStrText  The set of characters.
  \return          This string.
*/
// 0x83A0BC00
EAStringC &EAStringC::TrimRight(const char *const pStrText)
{
#line 2383 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    const char *pBuffer;
    char cChar;
    unsigned int i, uSize;

    uSize = GetLength();
    pBuffer = GetBuffer() + uSize - 1;
    for (i = 0; i < uSize; ++i)
    {
        cChar = *pBuffer--;
        if (strchr(pStrText, cChar) == 0)
        {
            // the first character not in the set
            break;
        }
    }

    EAStringC strText;
    strText = Left(uSize - i);
    *this = strText;
    return (*this);
}

/**
  \brief Removes the leading and trailing characters that are in a set.
  \param pStrText  The set of characters.
  \return          This string.
*/
// 0x83A0BEE8
EAStringC &EAStringC::Trim(const char *const pStrText)
{
    TrimLeft(pStrText);
    return (TrimRight(pStrText));
}

/**
  \brief Whether the text starts with a text.
  \param pStrText  The text.
  \return          True if it does.
*/
// 0x839EAFD0
bool EAStringC::StartWith(const char *const pStrText) const
{
#line 2451 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength;
    uLength = (unsigned int)strlen(pStrText);
    if (GetLength() < uLength)
    {
        return (false);
    }

    if (memcmp(GetBuffer(), pStrText, uLength) == 0)
    {
        return (true);
    }
    return (false);
}

/**
  \brief Whether the text starts with a text, ignoring case.
  \param pStrText  The text.
  \return          True if it does.
*/
// 0x839EB0B0
bool EAStringC::StartWithIgnoreCase(const char *const pStrText) const
{
#line 2486 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength;
    uLength = (unsigned int)strlen(pStrText);
    if (GetLength() < uLength)
    {
        return (false);
    }

    // binary bug, kept: compares the whole text, so only an equal text matches
    if (APT_STRING_NOCASE_COMPARE(GetBuffer(), pStrText) == 0)
    {
        return (true);
    }
    return (false);
}

/**
  \brief Whether the text ends with a text.
  \param pStrText  The text.
  \return          True if it does.
*/
// 0x839EB160
bool EAStringC::EndWith(const char *const pStrText) const
{
#line 2522 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength1;
    unsigned int uLength2;

    uLength1 = GetLength();
    uLength2 = (unsigned int)strlen(pStrText);

    if (uLength1 < uLength2)
    {
        return (false);
    }

    if (memcmp(GetBuffer() + uLength1 - uLength2, pStrText, uLength2) == 0)
    {
        return (true);
    }
    return (false);
}

/**
  \brief Whether the text ends with a text, ignoring case.
  \param pStrText  The text.
  \return          True if it does.
*/
// 0x839EB248
bool EAStringC::EndWithIgnoreCase(const char *const pStrText) const
{
#line 2562 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength1;
    unsigned int uLength2;

    uLength1 = GetLength();
    uLength2 = (unsigned int)strlen(pStrText);

    if (uLength1 < uLength2)
    {
        return (false);
    }

    if (APT_STRING_NOCASE_COMPARE(GetBuffer() + uLength1 - uLength2, pStrText) == 0)
    {
        return (true);
    }
    return (false);
}

/**
  \brief Removes a text from the start of the string if it is there.
  \param pStrText  The text.
  \return          True if it was there and was removed.
*/
// 0x83A0BF30
bool EAStringC::StartWithRemove(const char *const pStrText)
{
#line 2602 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength;
    uLength = (unsigned int)strlen(pStrText);
    if (GetLength() < uLength)
    {
        return (false);
    }

    if (memcmp(GetBuffer(), pStrText, uLength) == 0)
    {
        *this = Mid(uLength);
        return (true);
    }
    return (false);
}

/**
  \brief Removes a text from the start of the string if it is there, ignoring case.
  \param pStrText  The text.
  \return          True if it was there and was removed.
*/
// 0x83A0C038
bool EAStringC::StartWithRemoveIgnoreCase(const char *const pStrText)
{
#line 2639 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength;
    uLength = (unsigned int)strlen(pStrText);
    if (GetLength() < uLength)
    {
        return (false);
    }

    // binary bug, kept: compares the whole text, so only an equal text matches
    if (APT_STRING_NOCASE_COMPARE(GetBuffer(), pStrText) == 0)
    {
        *this = Mid(uLength);
        return (true);
    }
    return (false);
}

/**
  \brief Removes a text from the end of the string if it is there.
  \param pStrText  The text.
  \return          True if it was there and was removed.
*/
// 0x83A0C108
bool EAStringC::EndWithRemove(const char *const pStrText)
{
#line 2678 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength1;
    unsigned int uLength2;

    uLength1 = GetLength();
    uLength2 = (unsigned int)strlen(pStrText);

    if (uLength1 < uLength2)
    {
        return (false);
    }

    if (memcmp(GetBuffer() + uLength1 - uLength2, pStrText, uLength2) == 0)
    {
        *this = Left(uLength1 - uLength2);
        return (true);
    }
    return (false);
}

/**
  \brief Removes a text from the end of the string if it is there, ignoring case.
  \param pStrText  The text.
  \return          True if it was there and was removed.
*/
// 0x83A0C220
bool EAStringC::EndWithRemoveIgnoreCase(const char *const pStrText)
{
#line 2718 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);

    unsigned int uLength1;
    unsigned int uLength2;

    uLength1 = GetLength();
    uLength2 = (unsigned int)strlen(pStrText);

    if (uLength1 < uLength2)
    {
        return (false);
    }

    if (APT_STRING_NOCASE_COMPARE(GetBuffer() + uLength1 - uLength2, pStrText) == 0)
    {
        *this = Left(uLength1 - uLength2);
        return (true);
    }
    return (false);
}

/**
  \brief The address of a UTF-8 character of the string.
  \param iIndex  The character index.
  \return        The character, or NULL past the end.
*/
// 0x839F5908
const char *EAStringC::UTF8_GetBuffer(const int iIndex)
{
    return (UTF8_GetBuffer(c_str(), iIndex));
}

/**
  \brief A UTF-8 character of the string.
  \param iIndex  The character index.
  \return        The code point, or -1 outside the string.
*/
// 0x839F5918
int EAStringC::UTF8_CharAt(const int iIndex) const
{
    if (iIndex < 0)
    {
        return (-1);
    }

    const char *pBuffer;

    pBuffer = UTF8_GetBuffer(c_str(), iIndex);
    if (pBuffer == NULL)
    {
        // past the end of the string
        return (-1);
    }
    return (UTF8_GetCharacter(pBuffer));
}

/**
  \brief The number of UTF-8 characters of the string.
  \return  The character count.
*/
// 0x839F5968
int EAStringC::UTF8_Size() const
{
    return (UTF8_GetSize(c_str()));
}

/**
  \brief The text from a UTF-8 character index on.
  \param iFirst  The first character.
  \return        The new string.
*/
// 0x83A0C2F8
EAStringC EAStringC::UTF8_Mid(const int iFirst) const
{
    const char *pBufferStart;
    const char *pBufferFirst;
    int iClampedFirst = iFirst;

    if (iClampedFirst < 0)
    {
        iClampedFirst = 0;
    }

    pBufferStart = c_str();
    pBufferFirst = UTF8_GetBuffer(pBufferStart, iClampedFirst);
    if (pBufferFirst == NULL)
    {
        // the start is past the end of the string
        return (EAStringC(EMPTY_STRING));
    }

    return (Mid(pBufferFirst - pBufferStart));
}

/**
  \brief UTF-8 characters of the text from an index.
  \param iFirst  The first character (a negative index lengthens the count: binary as is).
  \param iCount  The count.
  \return        The new string.
*/
// 0x83A0C370
EAStringC EAStringC::UTF8_Mid(const int iFirst, const int iCount) const
{
    const char *pBufferStart;
    const char *pBufferFirst;
    const char *pBufferCount;
    int iClampedFirst = iFirst;
    int iClampedCount = iCount;

    if (iClampedFirst < 0)
    {
        iClampedCount += -iClampedFirst;
        iClampedFirst = 0;
    }

    if (iClampedCount <= 0)
    {
        return (EAStringC(EMPTY_STRING));
    }

    pBufferStart = c_str();
    pBufferFirst = UTF8_GetBuffer(pBufferStart, iClampedFirst);
    if (pBufferFirst == NULL)
    {
        // the start is past the end of the string
        return (EAStringC(EMPTY_STRING));
    }

    pBufferCount = UTF8_GetBuffer(pBufferFirst, iClampedCount);
    if (pBufferCount == NULL)
    {
        // the count runs past the end of the string
        return (Mid(pBufferFirst - pBufferStart));
    }

    return (Mid(pBufferFirst - pBufferStart, pBufferCount - pBufferFirst));
}

/**
  \brief Appends up to a number of UTF-8 characters of a text.
  \param pStrText  The text.
  \param iSize     The most characters appended.
  \return          This string.
*/
// 0x83A0C428
EAStringC &EAStringC::UTF8_Append(const char *const pStrText, const int iSize)
{
    int i;
    int iCharacter;
    const char *pBuffer = pStrText;

    for (i = 0; i < iSize; ++i)
    {
        pBuffer = UTF8_ReadCharacter(pBuffer, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
    }
    return (Append(pStrText, pBuffer - pStrText));
}

/**
  \brief Finds a text in the string, by UTF-8 character index.
  \param pStrText  The text.
  \param iStart    The character index the search starts at.
  \return          The character index found, or -1.
*/
// 0x839F5978
int EAStringC::UTF8_Find(const char *const pStrText, const int iStart) const
{
    const char *pBuffer;
    const char *pBufferStart = c_str();

    pBuffer = UTF8_GetBuffer(pBufferStart, iStart);
    if (pBuffer == NULL)
    {
        // the start is past the end: can't find it
        return (-1);
    }

    int iStartASCII = pBuffer - pBufferStart;
    int iFoundASCII;

    // The byte search works in UTF-8 too: ASCII and multi-byte sequences can't be confused.
    iFoundASCII = Find(pStrText, iStartASCII);
    if (iFoundASCII < 0)
    {
        return (-1);
    }

    // Count the characters from the start index to the byte found. Binary bug, kept: the
    // character sizes are read from the start of the string, not from pBuffer.
    int iResult = iStart;
    const char *pCurrent = pBufferStart;
    int i;
    for (i = iStartASCII; i < iFoundASCII; ++iResult)
    {
        int iCharacterSize = UTF8_GetCharacterSize(pCurrent);
        i += iCharacterSize;
        pCurrent += iCharacterSize;
    }
#line 2988 "string\\EAString.cpp"
    APT_ASSERT(i == iFoundASCII);
    return (iResult);
}

/**
  \brief Makes the UTF-8 text lower case (tolower on every character).
  \return  This string.
*/
// 0x83A0C488
EAStringC &EAStringC::UTF8_MakeLower()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);    // a buffer of its own if shared

    int iCharacter;
    const char *pSrcBuffer = GetInternalBuffer();
    char *pDestBuffer = (char *)pSrcBuffer;
#line 3015 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    for (;;)
    {
        pSrcBuffer = UTF8_ReadCharacter(pSrcBuffer, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
        UTF8_SetCharacter(pDestBuffer, tolower(iCharacter));
        pDestBuffer = (char *)pSrcBuffer;
    }
    return (*this);
}

/**
  \brief Makes the UTF-8 text upper case (toupper on the ASCII characters).
  \return  This string.
*/
// 0x83A0C548
EAStringC &EAStringC::UTF8_MakeUpper()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);    // a buffer of its own if shared

    int iCharacter;
    const char *pSrcBuffer = GetInternalBuffer();
    char *pDestBuffer = (char *)pSrcBuffer;
#line 3054 "string\\EAString.cpp"
    APT_ASSERT(m_pData->m_uSize <= m_pData->m_uMaxSize && "TRYING TO MODIFY A STATIC STRING IN THE STRING POOL");
    for (;;)
    {
        pSrcBuffer = UTF8_ReadCharacter(pSrcBuffer, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
        int iUpper = iCharacter;
        if (iUpper <= 127)
        {
            iUpper = toupper(iUpper);
        }
        UTF8_SetCharacter(pDestBuffer, iUpper);
        pDestBuffer = (char *)pSrcBuffer;
    }
    return (*this);
}

/**
  \brief Makes the string one UTF-8 character.
  \param iCharacter  The character.
  \return            This string.
*/
// 0x83A0C618
EAStringC &EAStringC::UTF8_Initialize(const int iCharacter)
{
    Clear();        // clean the string first
    int iSize = UTF8_GetCharacterSize(iCharacter);
    ReserveSize(iSize);
    UTF8_SetOneCharacter(iCharacter);
    return (*this);
}

/**
  \brief Changes the buffer for an edit: reuses it when this string owns it and it has room,
         else copies the kept bytes into a new buffer (12% more room than asked).
  \param uSizeToReserve  The room needed.
  \param uOffsetCopy     The first byte kept.
  \param uSizeCopy       The bytes kept (moved to the start).
  \param bPushZero       Whether to write the terminating zero at uInternalSize.
  \param uInternalSize   The new size.
*/
// 0x83A04B60
void EAStringC::ChangeBuffer(const unsigned int uSizeToReserve, const unsigned int uOffsetCopy, const unsigned int uSizeCopy, const CBPushZero bPushZero, const unsigned int uInternalSize)
{
#line 3124 "string\\EAString.cpp"
    APT_ASSERT(uSizeCopy + uOffsetCopy <= GetLength());      // the current data are valid
    APT_ASSERT(uSizeCopy <= uSizeToReserve);

    if (GetInternalRefCount() == 1)
    {
        // the only reference to this buffer: it can be changed safely
        if (uSizeToReserve <= GetInternalMaxSize())
        {
            // it has room: only move the bytes
            if (uOffsetCopy)
            {
                memmove(GetInternalBuffer(), GetInternalBuffer() + uOffsetCopy, uSizeCopy);
            }
            SetInternalSize(uInternalSize);
            InvalidateHashValue();
            if (bPushZero)
            {
                *(GetInternalBuffer() + uInternalSize) = '\0';
            }
            return;
        }
    }

    // Not enough room, or other strings share the buffer: make another one.
    DebugDataC *pData;
    unsigned int uRealReservedSize;
    char *pOldBuffer;

    pOldBuffer = GetInternalBuffer();
    pData = m_pData;
    if (uSizeToReserve != 0)
    {
        uRealReservedSize = uSizeToReserve;
        uRealReservedSize += uSizeToReserve / 8;        // 12% more: expect another grow
        AllocateBuffer(uRealReservedSize);              // sets the room
        SetInternalSize(uInternalSize);
        InvalidateHashValue();
        memcpy(GetInternalBuffer(), pOldBuffer + uOffsetCopy, uSizeCopy);
        if (bPushZero)
        {
            *(GetInternalBuffer() + uInternalSize) = '\0';
        }
    }
    else
    {
        // the empty string
        m_pData = (DebugDataC *)&s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
    DecreaseInternalRefCount(pData);    // release the old buffer
}

/**
  \brief Makes the string a copy of a text (the shared empty string for "").
  \param pStrText  The text.
*/
// 0x83A04CD8
void EAStringC::InitFromBuffer(const char *const pStrText)
{
#line 3206 "string\\EAString.cpp"
    APT_ASSERT(pStrText != NULL);
    if (*pStrText == 0)
    {
        // empty: no allocation needed
        m_pData = (DebugDataC *)&s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
    else
    {
        int iSize = (int)strlen(pStrText);
        AllocateBuffer(iSize);
        SetInternalSize(iSize);
        InvalidateHashValue();
        memcpy(GetInternalBuffer(), pStrText, iSize + 1);      // with the terminating zero
    }
}
