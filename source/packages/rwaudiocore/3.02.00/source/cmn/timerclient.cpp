// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::TimerClient construction: a client registered with no timer stage.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

// 0x83148638
TimerClient::TimerClient()
{
    mpCallback = 0;
    mpContext = 0;
    mStage = STAGE_NONE;
}

// 0x83148658
TimerClient::~TimerClient()
{
}

} // namespace core
} // namespace audio
} // namespace rw
