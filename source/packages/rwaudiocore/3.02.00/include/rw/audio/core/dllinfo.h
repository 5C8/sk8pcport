// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore DLL export switch (empty for this static library build).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: rwaudiocore 2.11.00's copy (Burnout Headers)
/// is empty after preprocessing; the macros follow the later EAAudioCore dllinfo.h with the library's RW prefix
/// (reconstructed names, used by nothing in this tree).

#ifndef RW_AUDIO_CORE_DLLINFO_H
#define RW_AUDIO_CORE_DLLINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#if defined(EA_DLL)
    #if !defined(RWAUDIOCORELIB_API)
        #define RWAUDIOCORELIB_API __declspec(dllimport)
        #define RWAUDIOCORELIB_TEMPLATE_API
    #endif
#else
    // RWAUDIOCORELIB_API has no meaning except for DLL builds.
    #define RWAUDIOCORELIB_API
    #define RWAUDIOCORELIB_TEMPLATE_API
#endif

#endif // RW_AUDIO_CORE_DLLINFO_H
