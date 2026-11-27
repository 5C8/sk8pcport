// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore float buffer check (VerifyFloats), compiled only at the library's higher debug levels.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: rwaudiocore 2.11.00's copy (Burnout Headers)
/// is an empty namespace at this debug level, as here; the later EAAudioCore declares VerifyFloats only when
/// EAAUDIOCORE_DEBUG >= 2. The binary has no VerifyFloats.

#ifndef RW_AUDIO_CORE_PRIVATE_VERIFYFLOATS_H
#define RW_AUDIO_CORE_PRIVATE_VERIFYFLOATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/base.h"

namespace rw {
namespace audio {
namespace core {

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_VERIFYFLOATS_H
