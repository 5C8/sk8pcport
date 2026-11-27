// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AssertHandler: the game's assert callback.

#ifndef UTIL_ASSERTHANDLER_H
#define UTIL_ASSERTHANDLER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace AssertHandler {

// The assert callback of the game (xcore::SetAssertCallback): forwards the failed assert to Juice::JuiceUtils::DbAssertCallback.
void AssertCallback(void *data, const char *header, const char *msg, const char *file, int line);

} // namespace AssertHandler
} // namespace Sk8

#endif // UTIL_ASSERTHANDLER_H
