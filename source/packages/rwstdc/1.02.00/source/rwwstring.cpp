// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc wide (wchar_t) string functions: white space test, character search, copy,
/// concatenate, compare (with and without case), length, case conversion and searches.
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/wstring.h"

namespace rw {
namespace core {
namespace stdc {
// To upper case the code adds static_cast<wchar_t>(L'A' - L'a') (0xFFE0, wrapping to c - 32), as
// the binary does; to lower case it adds L'a' - L'A'.
/**
  \brief Tells whether a wide character is white space.
  \param c  The character.
  \return   Nonzero for the Unicode white space characters: tab, line feed, vertical tab, form
            feed, carriage return, space, U+0085, U+00A0, U+1680, U+180E, U+2000 to U+200A,
            U+2028, U+2029, U+202F, U+205F and U+3000.
*/
// 0x833F0718
int IsWCharSpace(wchar_t c)
{

    switch (c)
    {
        // Tab to carriage return, then the Unicode spaces and line/paragraph separators.
        case 0x0009:
        case 0x000A:
        case 0x000B:
        case 0x000C:
        case 0x000D:
        case 0x0020:
        case 0x0085:
        case 0x00A0:
        case 0x1680:
        case 0x180E:
        case 0x2000:
        case 0x2001:
        case 0x2002:
        case 0x2003:
        case 0x2004:
        case 0x2005:
        case 0x2006:
        case 0x2007:
        case 0x2008:
        case 0x2009:
        case 0x200A:
        case 0x2028:
        case 0x2029:
        case 0x202F:
        case 0x205F:
        case 0x3000:
            return 1;
        default:
            return 0;
    }
}
// 0x833F0858
wchar_t *WCharSearch(const wchar_t *stringPtr, wchar_t c)
{
    EA_ASSERT_MSG(stringPtr!=0, "rw::font::WCharSearch, Error: NULL Pointer passed as the String parameter");
    // Finds c in stringPtr after its first character (never compared); NULL when not found.
    while (*stringPtr++ != 0)
    {
        if (*stringPtr == c)
            return const_cast<wchar_t *>(stringPtr);
    }

    return NULL;
}

/**
  \brief Copies a wide string, including its terminator.
  \param destPtr    Where to copy to.
  \param sourcePtr  The string to copy.
  \return           destPtr.
*/
// 0x833F0908
wchar_t *WStringCopy(wchar_t *destPtr, const wchar_t *sourcePtr)




{
    wchar_t *dest;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::WStringCopy, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::WStringCopy, Error: NULL Pointer passed as the source parameter");

    dest = destPtr;
    while (*sourcePtr != 0)
    {
        *dest++ = *sourcePtr++;
    }
    *dest = 0;
    return destPtr;
}

/**
  \brief Appends a wide string to another.
  \param destPtr    The string to append to.
  \param sourcePtr  The string to append.
  \return           destPtr.
*/
// 0x833F09E8
wchar_t *WStringCat(wchar_t *destPtr, const wchar_t *sourcePtr)




{
    wchar_t *dest;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringCat, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringCat, Error: NULL Pointer passed as the source parameter");

    dest = destPtr;
    while (*dest != 0)
    {
        ++dest;
    }

    WStringCopy(dest, sourcePtr);
    return destPtr;
}

/**
  \brief Compares two wide strings.
  \param string1Ptr  The first string.
  \param string2Ptr  The second string.
  \return            0 when equal, 1 when string1Ptr sorts after string2Ptr, -1 when before
                     (characters compare as unsigned values).
*/
// 0x833F0AC0
int WStringCompare(const wchar_t *string1Ptr, const wchar_t *string2Ptr)







{

    EA_ASSERT_MSG(string1Ptr!=0, "rw::core::stdc::WStringCompare, Error: NULL Pointer passed as the String1 parameter");
    EA_ASSERT_MSG(string2Ptr!=0, "rw::core::stdc::WStringCompare, Error: NULL Pointer passed as the String2 parameter");
    while ((*string1Ptr != 0) && (*string1Ptr == *string2Ptr))
    {
        ++string1Ptr;
        ++string2Ptr;
    }
   if (*string1Ptr > *string2Ptr)
    {
        return 1;
    }
    if (*string1Ptr < *string2Ptr)
    {
        return -1;
    }
    return 0;
}

/**
  \brief Compares two wide strings, ignoring the case of the letters A to Z.
  \param string1Ptr  The first string.
  \param string2Ptr  The second string.
  \return            0 when equal, 1 when string1Ptr sorts after string2Ptr, -1 when before.
*/
// 0x833F0BC0
int WStringNoCaseCompare(const wchar_t *string1Ptr, const wchar_t *string2Ptr)









{

    EA_ASSERT_MSG(string1Ptr!=0, "rw::core::stdc::WStringNoCaseCompare, Error: NULL Pointer passed as the String1 parameter");
    EA_ASSERT_MSG(string2Ptr!=0, "rw::core::stdc::WStringNoCaseCompare, Error: NULL Pointer passed as the String2 parameter");

    wchar_t char1, char2;
    do
    {
        char1 = *string1Ptr++;
        char2 = *string2Ptr++;
        // A letter of string1 takes the case of the letter it is compared with.
        if ((char1 >= L'A') && (char1 <= L'Z') && (char2 >= L'a') && (char2 <= L'z'))
        {
            char1 += (L'a' - L'A');
        }
        else if ((char1 >= L'a') && (char1 <= L'z') && (char2 >= L'A') && (char2 <= L'Z'))
        {
            char1 += static_cast<wchar_t>(L'A' - L'a');
        }
    }
    while ((char1 != 0) && (char2 != 0) && (char1 == char2));

    if (char1 > char2)
    {
        return 1;
    }
    if (char1 < char2)
    {
        return -1;
    }
    return 0;
}

/**
  \brief Counts the characters of a wide string.
  \param stringPtr  The string.
  \return           Its length in characters, without the terminator.
*/
// 0x833F0D28
unsigned int WStringLength(const wchar_t *stringPtr)


{
    unsigned int length;
    EA_ASSERT_MSG(stringPtr!=0, "rw::core::stdc::WStringLength, Error: NULL Pointer passed as the String parameter");
    length = 0;
    while (*stringPtr++ != 0)
    {
        ++length;
    }

    return length;
}

/**
  \brief Copies a wide string in upper case (letters a to z only).
  \param destPtr    Where to copy to (may be sourcePtr).
  \param sourcePtr  The string to convert.
  \return           destPtr.
*/
// 0x833F0DC0
wchar_t *WStringToUpperCase(wchar_t *destPtr, const wchar_t *sourcePtr)




{
    wchar_t *result;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringToUpperCase, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringToUpperCase, Error: NULL Pointer passed as the source parameter");

    result = destPtr;
    while (*sourcePtr != 0)
    {
        wchar_t c = *sourcePtr++;
        if ((c >= L'a') && (c <= L'z'))
        {
            c += static_cast<wchar_t>(L'A' - L'a');
        }
        *destPtr++ = c;
    }

    *destPtr = 0;
    return result;
}

/**
  \brief Copies a wide string in lower case (letters A to Z only).
  \param destPtr    Where to copy to (may be sourcePtr).
  \param sourcePtr  The string to convert.
  \return           destPtr.
*/
// 0x833F0EC0
wchar_t *WStringToLowerCase(wchar_t *destPtr, const wchar_t *sourcePtr)



{
    wchar_t *result;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::WStringToLowerCase, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::WStringToLowerCase, Error: NULL Pointer passed as the source parameter");

    result = destPtr;
    while (*sourcePtr != 0)
    {
        wchar_t c = *sourcePtr++;
        if ((c >= L'A') && (c <= L'Z'))
        {
            c += (L'a' - L'A');
        }
        *destPtr++ = c;
    }

    *destPtr = 0;
    return result;
}

/**
  \brief Copies a wide string in mixed case: the first letter of each word in upper case, the
         other letters in lower case (A to Z only).
  \param destPtr        Where to copy to (may be sourcePtr).
  \param sourcePtr      The string to convert.
  \param separatorsPtr  The characters that end a word; the character after one starts a new word.
  \return               destPtr.
*/
// 0x833F0FB8
wchar_t *WStringToMixedCase(wchar_t *destPtr, const wchar_t *sourcePtr, const wchar_t *separatorsPtr)







{
    wchar_t *result;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringToMixedCase, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringToMixedCase, Error: NULL Pointer passed as the source parameter");
    EA_ASSERT_MSG(separatorsPtr!=0, "rw::core::stdc::StringToMixedCase, Error: NULL Pointer passed as the separators parameter");
    bool startOfWord = true;
    result = destPtr;
    while (*sourcePtr != 0)
    {
        wchar_t c = *sourcePtr++;
        const wchar_t *separator;
        if (startOfWord)
        {
            // The first letter of a word goes to upper case; non-letters keep the word waiting.
            if ((c >= L'a') && (c <= L'z'))
            {
                startOfWord = false;
                c += static_cast<wchar_t>(L'A' - L'a');
            }
            if ((c >= L'A') && (c <= L'Z'))
            {
                startOfWord = false;
            }
        }
        else if ((c >= L'A') && (c <= L'Z'))
        {
            c += (L'a' - L'A');
        }

        separator = separatorsPtr;


        while (*separator != 0)
        {
            if (c == *separator)
            {
                startOfWord = true;
            }
            ++separator;
        }
        *destPtr++ = c;
    }

    *destPtr = 0;
    return result;
}

/**
  \brief Finds the first occurrence of a character in a wide string.
  \param sourcePtr  The string.
  \param chr        The character to find (0 finds the terminator).
  \return           The first match, or NULL.
*/
// 0x833F1178
wchar_t *FindFirstWCharInWString(const wchar_t *sourcePtr, wchar_t chr)


{

    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::FindFirstCharInString, Error: NULL Pointer passed as the source parameter");

    while ((*sourcePtr != 0) && (chr != *sourcePtr))
    {
        ++sourcePtr;
    }
   if (*sourcePtr == chr)
    {
        return const_cast<wchar_t *>(sourcePtr);
    }

    return NULL;
}

/**
  \brief Finds the last occurrence of a character in a wide string.
  \param sourcePtr  The string.
  \param chr        The character to find (0 finds the terminator).
  \return           The last match, or NULL.
*/
// 0x833F1238
wchar_t *FindLastWCharInWString(const wchar_t *sourcePtr, wchar_t chr)



{
    const wchar_t *source;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::FindFirstCharInString, Error: NULL Pointer passed as the source parameter");

    // Search backwards from the terminator.
    source = sourcePtr;
    while (*source != 0)
    {
        ++source;
    }

    while ((source != sourcePtr) && (chr != *source))
    {
        --source;
    }

    if (*source != chr)
    {

        return NULL;
    }
    return const_cast<wchar_t *>(source);
}

/**
  \brief Finds the first occurrence of a wide string in another.
  \param mainStringPtr  The string to search.
  \param subStringPtr   The string to find.
  \return               The first match in mainStringPtr, or NULL (also when subStringPtr is
                        empty and mainStringPtr is not).
*/
// 0x833F1310
wchar_t *FindSubWStringInWString(const wchar_t *mainStringPtr, const wchar_t *subStringPtr)




{
    const wchar_t *mainChar, *subChar;
    EA_ASSERT_MSG(mainStringPtr!=0, "rw::core::stdc::FindSubWStringInWString, Error: NULL Pointer passed as the main string parameter");
    EA_ASSERT_MSG(subStringPtr!=0, "rw::core::stdc::FindSubWStringInWString, Error: NULL Pointer passed as the sub string parameter");

    while (*mainStringPtr != 0)
    {

        mainChar = mainStringPtr;
        subChar = subStringPtr;
        while ((*mainChar == *subChar) && (*subChar != 0))
        {

            ++mainChar;
            ++subChar;
        }
        if (*subChar == 0)
        {

            return const_cast<wchar_t *>(mainStringPtr);
        }
        ++mainStringPtr;
    }

    return NULL;
}

} // namespace stdc
} // namespace core
} // namespace rw
