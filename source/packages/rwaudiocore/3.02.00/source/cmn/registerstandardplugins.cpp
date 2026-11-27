// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistry::RegisterStandardRunTimePlugIns: registers the plug-in types a game needs at run
/// time.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put the function in registerstandardplugins.cpp (rwaudiocore 4.04.00). The body follows
/// EAAudioCore's with 3.02's plug-in set (the bulk unit inlines each GetPlugInDescRunTime).

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/submix.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Registers the run-time descriptions of the standard plug-in types (no tool-side data).
*/
// 0x8316E218
void PlugInRegistry::RegisterStandardRunTimePlugIns()
{
    RegisterPlugInRunTime(Dac::GetPlugInDescRunTime());
    RegisterPlugInRunTime(Gain::GetPlugInDescRunTime());
    RegisterPlugInRunTime(HighPassIir2::GetPlugInDescRunTime());
    RegisterPlugInRunTime(LowPassIir2::GetPlugInDescRunTime());
    RegisterPlugInRunTime(Pan2D1::GetPlugInDescRunTime());
    RegisterPlugInRunTime(Rechannel::GetPlugInDescRunTime());
    RegisterPlugInRunTime(Resample::GetPlugInDescRunTime());
    RegisterPlugInRunTime(Send::GetPlugInDescRunTime());
    RegisterPlugInRunTime(SndPlayer1::GetPlugInDescRunTime());
    RegisterPlugInRunTime(SubMix::GetPlugInDescRunTime());
}

} // namespace core
} // namespace audio
} // namespace rw
