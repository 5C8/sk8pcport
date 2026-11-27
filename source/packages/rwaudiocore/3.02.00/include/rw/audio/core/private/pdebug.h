// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore debug checks: helpers that report a call made with the system in the wrong lock or command state.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the declarations follow rwaudiocore 2.11.00's
/// header of the same name (Burnout Headers). This build never defines or calls them (no symbols in the binary).

#ifndef RW_AUDIO_CORE_PRIVATE_PDEBUG_H
#define RW_AUDIO_CORE_PRIVATE_PDEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class System;

void VerifyLockedHelper(const char *pFunctionName, const char *pFile, int line, System *pSystem);

void VerifyUnlockedHelper(const char *pFunctionName, const char *pFile, int line, System *pSystem);

void VerifyCommandsExecutingHelper(const char *pFunctionName, const char *pFile, int line, System *pSystem);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_PDEBUG_H
