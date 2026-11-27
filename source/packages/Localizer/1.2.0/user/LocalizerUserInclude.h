// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skate's Localizer configuration (the game-side LocalizerUserInclude.h the Localizer sources
/// include): the game's memory, string and debug services behind the USER_LOCALIZER_* macros.

#ifndef LOCALIZER_USER_LOCALIZERUSERINCLUDE_H
#define LOCALIZER_USER_LOCALIZERUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

// The original included xcore/xcore.h (not in this tree); the Localizer uses its asserts and
// print channels only.
#include <stdarg.h>
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {

// Allocation of the Localizer's category table, defined with the game's language manager
// (fe/localize/languagemanager.cpp).
void *UserLocalizerAlloc(unsigned int size, const char *debug_name);

void UserLocalizerFree(void *ptr);

} // namespace Sk8

#define USER_LOCALIZER_ALLOC(bytes, name)           Sk8::UserLocalizerAlloc(bytes, name)
#define USER_LOCALIZER_FREE(ptr)                    Sk8::UserLocalizerFree(ptr)

#define USER_LOCALIZER_MEMSET(dst, value, count)    rw::core::stdc::MemFill8(dst, value, count)
#define USER_LOCALIZER_STRCMP(str1, str2)           rw::core::stdc::StringCompare(str1, str2)

// Failed asserts report the message with the file and line of the assert; messages print on
// the front end's "FE" channel.
#define USER_LOCALIZER_ASSERT(cond, msg)            XCORE_ASSERT_MSG(cond, msg)
#define USER_LOCALIZER_PRINTF(text, argument)       XCORE_PRINT("FE", text, argument)

#endif // LOCALIZER_USER_LOCALIZERUSERINCLUDE_H
