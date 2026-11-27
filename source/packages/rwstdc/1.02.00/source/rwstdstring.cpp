// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc string functions: copy, concatenate, compare (with and without case), length,
/// case conversion and character/substring search on 8-bit strings.
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {
namespace stdc {

/// Difference between a lower case letter and its upper case form ('a' - 'A').
enum { kCaseDifference = 'a' - 'A' };








/**
  \brief Copies a string, including its terminator.
  \param destPtr    Where to copy to.
  \param sourcePtr  The string to copy.
  \return           destPtr.
*/
// 0x833ED9A8
char *StringCopy(char *destPtr, const char *sourcePtr)
{
    char *dest;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringCopy, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringCopy, Error: NULL Pointer passed as the source parameter");

    dest = destPtr;

    while (*sourcePtr != 0)
    {
        *dest++ = *sourcePtr++;
    }

    *dest = 0;
    return destPtr;
}



/**
  \brief Appends a string to another.
  \param destPtr    The string to append to.
  \param sourcePtr  The string to append.
  \return           destPtr.
*/
// 0x833EDA88
char *StringCat(char *destPtr, const char *sourcePtr)
{
    char *dest;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringCat, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringCat, Error: NULL Pointer passed as the source parameter");

    dest = destPtr;

    while (*dest != 0)
    {
        ++dest;
    }

    StringCopy(dest, sourcePtr);
    return destPtr;
}








/**
  \brief Compares two strings character by character (as signed chars).
  \param string1Ptr  The first string.
  \param string2Ptr  The second string.
  \return            1 if string1 is greater at the first difference, -1 if less, 0 if they are equal.
*/
// 0x833EDB60
int StringCompare(const char *string1Ptr, const char *string2Ptr)
{

    EA_ASSERT_MSG(string1Ptr!=0, "rw::core::stdc::StringCompare, Error: NULL Pointer passed as the String1 parameter");

    EA_ASSERT_MSG(string2Ptr!=0, "rw::core::stdc::StringCompare, Error: NULL Pointer passed as the String2 parameter");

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
  \brief Compares two strings, ignoring the case of letters.
  \param string1Ptr  The first string.
  \param string2Ptr  The second string.
  \return            1 if string1 is greater at the first difference, -1 if less, 0 if they are equal.
*/
// 0x833EDC78
int StringNoCaseCompare(const char *string1Ptr, const char *string2Ptr)
{
    char char1, char2;
    EA_ASSERT_MSG(string1Ptr!=0, "rw::core::stdc::StringNoCaseCompare, Error: NULL Pointer passed as the String1 parameter");
    EA_ASSERT_MSG(string2Ptr!=0, "rw::core::stdc::StringNoCaseCompare, Error: NULL Pointer passed as the String2 parameter");

    do
    {
        char1 = *string1Ptr++;
        char2 = *string2Ptr++;

        // A letter of string1 takes the case of the letter it is compared with.
        if ((char1 >= 'A') && (char1 <= 'Z') && (char2 >= 'a') && (char2 <= 'z'))
        {
            char1 += kCaseDifference;
        }
        else if ((char1 >= 'a') && (char1 <= 'z') && (char2 >= 'A') && (char2 <= 'Z'))
        {
            char1 -= kCaseDifference;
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
  \brief Counts the characters of a string.
  \param stringPtr  The string.
  \return           Its length, without the terminator.
*/
// 0x833EDDD8
unsigned int StringLength(const char *stringPtr)
{
    unsigned int length;
    EA_ASSERT_MSG(stringPtr!=0, "rw::core::stdc::StringLength, Error: NULL Pointer passed as the String parameter");

    length = 0;

    while (*stringPtr != 0)
    {
        ++stringPtr;
        ++length;
    }

    return length;
}



/**
  \brief Copies a string, converting lower case letters to upper case.
  \param destPtr    Where to copy to (may be sourcePtr).
  \param sourcePtr  The string to convert.
  \return           destPtr.
*/
// 0x833EDE70
char *StringToUpperCase(char *destPtr, const char *sourcePtr)
{
    char *pOriginalDest;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringToUpperCase, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringToUpperCase, Error: NULL Pointer passed as the source parameter");

    pOriginalDest = destPtr;

    while (*sourcePtr != 0)
    {
        char c = *sourcePtr++;

        if ((c >= 'a') && (c <= 'z'))
        {
            c -= kCaseDifference;
        }

        *destPtr++ = c;
    }

    *destPtr = 0;
    return pOriginalDest;
}

/**
  \brief Copies a string, converting upper case letters to lower case.
  \param destPtr    Where to copy to (may be sourcePtr).
  \param sourcePtr  The string to convert.
  \return           destPtr.
*/
// 0x833EDF68
char *StringToLowerCase(char *destPtr, const char *sourcePtr)
{
    char *pOriginalDest;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringToLowerCase, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringToLowerCase, Error: NULL Pointer passed as the source parameter");

    pOriginalDest = destPtr;

    while (*sourcePtr != 0)
    {
        char c = *sourcePtr++;

        if ((c >= 'A') && (c <= 'Z'))
        {
            c += kCaseDifference;
        }

        *destPtr++ = c;
    }

    *destPtr = 0;
    return pOriginalDest;
}





/**
  \brief Copies a string in mixed case: the first letter, and the first letter after any separator
         character, in upper case, all other letters in lower case.
  \param destPtr        Where to copy to (may be sourcePtr).
  \param sourcePtr      The string to convert.
  \param separatorsPtr  The characters after which a word starts (e.g. " _").
  \return               destPtr.
*/
// 0x833EE060
char *StringToMixedCase(char *destPtr, const char *sourcePtr, const char *separatorsPtr)
{
    char *result;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringToMixedCase, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringToMixedCase, Error: NULL Pointer passed as the source parameter");
    EA_ASSERT_MSG(separatorsPtr!=0, "rw::core::stdc::StringToMixedCase, Error: NULL Pointer passed as the separators parameter");

    bool startOfWord = true;
    result = destPtr;

    while (*sourcePtr != 0)
    {
        char c = *sourcePtr++;
        const char *separator;

        if (startOfWord)
        {
            // The first letter of a word goes to upper case; non-letters keep the word waiting.
            if ((c >= 'a') && (c <= 'z'))
            {
                startOfWord = false;
                c -= kCaseDifference;
            }

            if ((c >= 'A') && (c <= 'Z'))
            {
                startOfWord = false;
            }
        }
        else if ((c >= 'A') && (c <= 'Z'))
        {
            c += kCaseDifference;
        }

        for (separator = separatorsPtr; *separator != 0; ++separator)
        {
            if (c == *separator)
            {
                startOfWord = true;
            }
        }

        *destPtr++ = c;
    }

    *destPtr = 0;
    return result;
}


/**
  \brief Finds the first occurrence of a character in a string.
  \param sourcePtr  The string to search.
  \param chr        The character to find (0 finds the terminator).
  \return           The first occurrence, or NULL if there is none.
*/
// 0x833EE220
char *FindFirstCharInString(const char *sourcePtr, char chr)
{

    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::FindFirstCharInString, Error: NULL Pointer passed as the source parameter");

    while ((*sourcePtr != 0) && (chr != *sourcePtr))
    {
        ++sourcePtr;
    }

    if (*sourcePtr == chr)
    {
        return (char *)sourcePtr;
    }

    return NULL;
}



/**
  \brief Finds the last occurrence of a character in a string.
  \param sourcePtr  The string to search.
  \param chr        The character to find (0 finds the terminator).
  \return           The last occurrence, or NULL if there is none.
*/
// 0x833EE2E8
char *FindLastCharInString(const char *sourcePtr, char chr)
{
    const char *source;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::FindLastCharInString, Error: NULL Pointer passed as the source parameter");

    source = sourcePtr;

    // Search backwards from the terminator.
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

    return (char *)source;
}




/**
  \brief Finds the first occurrence of a string in another.
  \param mainStringPtr  The string to search.
  \param subStringPtr   The string to find.
  \return               Where it starts in the main string, or NULL if it does not occur there.
*/
// 0x833EE3C8
char *FindSubStringInString(const char *mainStringPtr, const char *subStringPtr)
{
    const char *mainChar, *subChar;
    EA_ASSERT_MSG(mainStringPtr!=0, "rw::core::stdc::FindSubStringInString, Error: NULL Pointer passed as the main string parameter");
    EA_ASSERT_MSG(subStringPtr!=0, "rw::core::stdc::FindSubStringInString, Error: NULL Pointer passed as the sub string parameter");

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
            return (char *)mainStringPtr;
        }

        ++mainStringPtr;
    }

    return NULL;
}

} // namespace stdc
} // namespace core
} // namespace rw
