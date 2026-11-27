// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::XbLocale: the Xbox 360 utilities of PlasmaSDK (the language code to locale mapping).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module
/// (BB_runtime.PlasmaSDK_main.cpp.aNsoF0oIXrQH91dHT9TdDg.obj), but no function or line record of the binary
/// comes from it. plasma44 moved XbLocale here from the generator's source\xb360util.h (a header no PDB file
/// list names); xb360util.cpp defines its member.

#ifndef PLASMASDK_INTERNAL_XB360UTIL_H
#define PLASMASDK_INTERNAL_XB360UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Maps an Xbox 360 language code to the locale string Fesl uses (a table of 9 languages; a code not in it fails a verify).
struct XbLocale
{
    const char *GetLocale(unsigned int language);
};

} // namespace Fesl

#endif // PLASMASDK_INTERNAL_XB360UTIL_H
