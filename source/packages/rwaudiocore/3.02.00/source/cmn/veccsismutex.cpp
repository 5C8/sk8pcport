// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System::VectorToCsisMutex: makes the audio system lock through the Csis library's mutex.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put the three functions in veccsismutex.cpp (rwaudiocore 4.04.00), and the ALPHA emission
/// order of the bulk unit (util.cpp < veccsismutex.cpp < voice.cpp) fits.

#include "rw/audio/core/system.h"
#include "csis/csis.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Locks the Csis library's mutex (the system's lock function after VectorToCsisMutex).
*/
// 0x83148890
void CsisMutexLock()
{
    Csis::System::Lock();
}

/**
  \brief Unlocks the Csis library's mutex (the system's unlock function after VectorToCsisMutex).
*/
// 0x83148898
void CsisMutexUnlock()
{
    Csis::System::Unlock();
}

/**
  \brief Vectors the system's lock and unlock to the Csis library's mutex, so that the audio core and Csis share one
         lock. Does nothing when it is already vectored there.
*/
// 0x831488A0
void System::VectorToCsisMutex()
{
    if (mMutexLockFn != CsisMutexLock)
    {
        mMutexLockFn = CsisMutexLock;
        mMutexUnlockFn = CsisMutexUnlock;
    }
}

} // namespace core
} // namespace audio
} // namespace rw
