// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::stricmp and xcore::strnicmp: case-insensitive string comparisons.

#include "xcore/impl/util.h"

#include <ctype.h>

namespace xcore {

/**
  \brief Compares two strings, ignoring case.
  \param a  First string.
  \param b  Second string.
  \return   The difference of the upper-case forms of the first characters that differ (0 when
            the strings are equal).
*/
// 0x83912A20
int stricmp(const char *a, const char *b)
{
    int diff;

    do
    {
        diff = toupper(*a) - toupper(*b);
    }
    while (*a++ != 0 && *b++ != 0 && diff == 0);

    return diff;
}

/**
  \brief Compares at most size characters of two strings, ignoring case.
  \param a     First string.
  \param b     Second string.
  \param size  Most characters to compare.
  \return      The difference of the upper-case forms of the first characters that differ (0 when
               the strings are equal or size is 0).
*/
// 0x83912A88
int strnicmp(const char *a, const char *b, int size)
{
    int diff = 0;

    do
    {
        if (size-- <= 0)
            break;
        diff = toupper(*a) - toupper(*b);
    }
    while (*a++ != 0 && *b++ != 0 && diff == 0);

    return diff;
}

} // namespace xcore
