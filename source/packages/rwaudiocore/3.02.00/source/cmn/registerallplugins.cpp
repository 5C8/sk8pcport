// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistry::RegisterAllPlugIns: registers the run-time and tool-side descriptions of every
/// plug-in type of the library.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names registerallplugins.cpp (rwaudiocore 4.04.00), and the function follows
/// registerallencoders.cpp's code, which fits its ALPHA slot. The body follows EAAudioCore's
/// registerallpluginstoolside.cpp with 3.02's plug-in set, in the binary's (alphabetical) order; the bulk unit
/// inlines each GetPlugInDescToolSide and GetPlugInDescRunTime except UserMusicArbiter's GetPlugInDescRunTime.

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/aiffwriter.h"
#include "rw/audio/core/plugins/bandpassfir64.h"
#include "rw/audio/core/plugins/bandpassiir2.h"
#include "rw/audio/core/plugins/compressor1.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/plugins/highpassfir64.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/plugins/limiter1.h"
#include "rw/audio/core/plugins/lowpassfir64.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/lowshelfiir2.h"
#include "rw/audio/core/plugins/matrixpanner.h"
#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/pause.h"
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/plugins/rawpuller2.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/reverbir1.h"
#include "rw/audio/core/plugins/reverbmodel1.h"
#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/samplecapture.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sineplayer.h"
#include "rw/audio/core/plugins/snd9.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/plugins/timestretch.h"
#include "rw/audio/core/plugins/usermusicarbiter.h"
#include "rw/audio/core/plugins/vumeter.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Registers every plug-in type with its tool-side description (names, help, parameter ranges) linked in.
         The run-time descriptions of the standard plug-ins may already be registered by
         RegisterStandardRunTimePlugIns; this registers both kinds of information for every plug-in explicitly.
*/
// 0x8316DAA0
void PlugInRegistry::RegisterAllPlugIns()
{
    AiffWriter::GetPlugInDescToolSide();
    RegisterPlugInRunTime(AiffWriter::GetPlugInDescRunTime());

    BandPassFir64::GetPlugInDescToolSide();
    RegisterPlugInRunTime(BandPassFir64::GetPlugInDescRunTime());

    BandPassIir2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(BandPassIir2::GetPlugInDescRunTime());

    Compressor1::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Compressor1::GetPlugInDescRunTime());

    Dac::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Dac::GetPlugInDescRunTime());

    Delay::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Delay::GetPlugInDescRunTime());

    Gain::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Gain::GetPlugInDescRunTime());

    GainFader::GetPlugInDescToolSide();
    RegisterPlugInRunTime(GainFader::GetPlugInDescRunTime());

    HighPassFir64::GetPlugInDescToolSide();
    RegisterPlugInRunTime(HighPassFir64::GetPlugInDescRunTime());

    HighPassIir2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(HighPassIir2::GetPlugInDescRunTime());

    HighShelfIir2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(HighShelfIir2::GetPlugInDescRunTime());

    Limiter1::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Limiter1::GetPlugInDescRunTime());

    LowPassFir64::GetPlugInDescToolSide();
    RegisterPlugInRunTime(LowPassFir64::GetPlugInDescRunTime());

    LowPassIir2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(LowPassIir2::GetPlugInDescRunTime());

    LowShelfIir2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(LowShelfIir2::GetPlugInDescRunTime());

    MatrixPanner::GetPlugInDescToolSide();
    RegisterPlugInRunTime(MatrixPanner::GetPlugInDescRunTime());

    PacketPlayer::GetPlugInDescToolSide();
    RegisterPlugInRunTime(PacketPlayer::GetPlugInDescRunTime());

    Pan2D::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Pan2D::GetPlugInDescRunTime());

    Pan2D1::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Pan2D1::GetPlugInDescRunTime());

    Pause::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Pause::GetPlugInDescRunTime());

    PeakingIir2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(PeakingIir2::GetPlugInDescRunTime());

    RawPuller2::GetPlugInDescToolSide();
    RegisterPlugInRunTime(RawPuller2::GetPlugInDescRunTime());

    Rechannel::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Rechannel::GetPlugInDescRunTime());

    Resample::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Resample::GetPlugInDescRunTime());

    ReverbIR1::GetPlugInDescToolSide();
    RegisterPlugInRunTime(ReverbIR1::GetPlugInDescRunTime());

    ReverbModel1::GetPlugInDescToolSide();
    RegisterPlugInRunTime(ReverbModel1::GetPlugInDescRunTime());

    Route::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Route::GetPlugInDescRunTime());

    SampleCapture::GetPlugInDescToolSide();
    RegisterPlugInRunTime(SampleCapture::GetPlugInDescRunTime());

    Send::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Send::GetPlugInDescRunTime());

    SinePlayer::GetPlugInDescToolSide();
    RegisterPlugInRunTime(SinePlayer::GetPlugInDescRunTime());

    Snd9Service::GetPlugInDescToolSide();
    RegisterPlugInRunTime(Snd9Service::GetPlugInDescRunTime());

    SndPlayer1::GetPlugInDescToolSide();
    RegisterPlugInRunTime(SndPlayer1::GetPlugInDescRunTime());

    SubMix::GetPlugInDescToolSide();
    RegisterPlugInRunTime(SubMix::GetPlugInDescRunTime());

    TimeStretch::GetPlugInDescToolSide();
    RegisterPlugInRunTime(TimeStretch::GetPlugInDescRunTime());

    UserMusicArbiter::GetPlugInDescToolSide();
    RegisterPlugInRunTime(UserMusicArbiter::GetPlugInDescRunTime());

    VuMeter::GetPlugInDescToolSide();
    RegisterPlugInRunTime(VuMeter::GetPlugInDescRunTime());
}

} // namespace core
} // namespace audio
} // namespace rw
