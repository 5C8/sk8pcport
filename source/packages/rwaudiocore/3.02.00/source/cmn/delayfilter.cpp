// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DelayFilter's constructor.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's delayfilter.cpp (a later version of the same code); the file name comes from the Skate 2 PDB.

#include "rw/audio/core/private/delayfilter.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Builds a filter with no channels set yet that reads one delayed sample, with zero feedback.
*/
// 0x83141970
DelayFilter::DelayFilter()
{
    SetChannels(0);
    SetReadLength(1);
    mCurFeedback = 0.0f;
    mOldFeedback = 0.0f;
}

} // namespace core
} // namespace audio
} // namespace rw
