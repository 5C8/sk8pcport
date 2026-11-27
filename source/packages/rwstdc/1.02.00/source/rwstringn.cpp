// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc length-limited string functions: copy, concatenate and compare (with and
/// without case) at most a given number of characters of 8-bit strings.
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {
namespace stdc {








/**
  \brief Copies at most charCount characters of a string.
  \param destPtr    Where to copy to.
  \param sourcePtr  The string to copy.
  \param charCount  The most characters to copy.
  \return           destPtr.

  As with strncpy, a source of charCount or more characters leaves the copy unterminated; a
  shorter source gets its terminator copied (the rest of the buffer is not padded).
*/
// 0x833EF2A8
char *StringnCopy(char *destPtr, const char *sourcePtr, unsigned int charCount)
{
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringnCopy, Error: NULL Pointer passed as the destination parameter");

    char *pOriginalDest = destPtr;
    if (charCount == 0)
    {
        return pOriginalDest;
    }
    while (charCount-- != 0 && *sourcePtr != 0)
    {
        *destPtr++ = *sourcePtr++;
    }

    // The loop counts charCount down before it looks at each character, so charCount wraps to
    // ~0 only when the whole count was used: the copy then stays unterminated, as with
    // strncpy. A source that ended early is terminated.

    if (charCount != static_cast<unsigned int>(-1))
    {
        *destPtr = 0;
    }

    return pOriginalDest;
}




/**
  \brief Appends at most charCount characters of a string to another.
  \param destPtr    The string to append to.
  \param sourcePtr  The string to append.
  \param charCount  The most characters to append.
  \return           destPtr.

  The result is always terminated, unless charCount is 0 (then destPtr is left as it is): the
  terminator is stored only where the byte is not 0 already.
*/
// 0x833EF360
char *StringnCat(char *destPtr, const char *sourcePtr, unsigned int charCount)
{
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::StringnCat, Error: NULL Pointer passed as the source parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::StringnCat, Error: NULL Pointer passed as the destination parameter");

    char *result = destPtr;
    if (charCount == 0)
    {
        return result;
    }
    // Skip to the end of the string to append to, then copy the source onto its terminator
    // until the source ends or charCount characters have been copied.
    while (*destPtr != 0)
    {
        ++destPtr;
    }

    while (charCount-- != 0 && *sourcePtr != 0)
    {
        *destPtr++ = *sourcePtr++;
    }

    // Terminate the result (the byte is only written when it is not 0 already).

    if (*destPtr != 0)
        *destPtr = 0;

    return result;
}







/**
  \brief Compares at most charCount characters of two strings.
  \param string1Ptr  The first string.
  \param string2Ptr  The second string.
  \param charCount   The most characters to compare.
  \return            0 when the strings are equal in their first charCount characters (or are
                     equal and shorter), 1 when string1Ptr sorts after string2Ptr, -1 when before.

  Characters compare as (signed) char values.
*/
// 0x833EF478
int StringnCompare(const char *string1Ptr, const char *string2Ptr, unsigned int charCount)
{

    EA_ASSERT_MSG(string1Ptr!=0, "rw::core::stdc::StringnCompare, Error: NULL Pointer passed as the String1 parameter");
    EA_ASSERT_MSG(string2Ptr!=0, "rw::core::stdc::StringnCompare, Error: NULL Pointer passed as the String2 parameter");

    if (charCount == 0)
    {
        return 0;
    }
    // charCount is 0 after the loop only when the first charCount characters were all equal.
    while (*string1Ptr != 0 && *string1Ptr == *string2Ptr && charCount-- != 0)
    {
        ++string1Ptr;
        ++string2Ptr;
    }
    if (charCount == 0)
    {
        return 0;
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
  \brief Compares at most charCount characters of two strings, ignoring case.
  \param string1Ptr  The first string.
  \param string2Ptr  The second string.
  \param charCount   The most characters to compare.
  \return            0 when the strings are equal in their first charCount characters (or are
                     equal and shorter), 1 when string1Ptr sorts after string2Ptr, -1 when before.

  Only the string1Ptr character is case-converted, and only when it is a letter of the other case.
*/
// 0x833EF5B0
int StringnNoCaseCompare(const char *string1Ptr, const char *string2Ptr, unsigned int charCount)
{

    EA_ASSERT_MSG(string1Ptr!=0, "rw::core::stdc::StringnNoCaseCompare, Error: NULL Pointer passed as the String1 parameter");
    EA_ASSERT_MSG(string2Ptr!=0, "rw::core::stdc::StringnNoCaseCompare, Error: NULL Pointer passed as the String2 parameter");
    char char1;
    char char2;
    if (charCount == 0)
    {
        return 0;
    }

    // Take char1 to char2's case when the two are letters of different cases.
    do
    {
        char1 = *string1Ptr++;
        char2 = *string2Ptr++;
        if (char1 >= 'A' && char1 <= 'Z' && char2 >= 'a' && char2 <= 'z')
        {
            char1 += ('a' - 'A');
        }
        else if (char1 >= 'a' && char1 <= 'z' && char2 >= 'A' && char2 <= 'Z')
        {
            char1 -= ('a' - 'A');
        }

        // Stop at the end of either string, at the first difference or after charCount characters.
    } while (char1 != 0 && char2 != 0 && char1 == char2 && --charCount != 0);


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

} // namespace stdc
} // namespace core
} // namespace rw
