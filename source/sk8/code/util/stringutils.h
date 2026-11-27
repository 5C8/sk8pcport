// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::StringUtils: string helpers (printf-style output into a buffer that advances with each call).

#ifndef UTIL_STRINGUTILS_H
#define UTIL_STRINGUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace StringUtils {

/// Formats fmt and the arguments at outString (at most outStringMaxLength characters, vsnprintf style), advances
/// outString past the text and shortens outStringMaxLength by the same count; returns the count written.
unsigned int SequentialStringOutput(char *&outString, unsigned int &outStringMaxLength, const char *fmt, ...);

} // namespace StringUtils
} // namespace Sk8

#endif // UTIL_STRINGUTILS_H
