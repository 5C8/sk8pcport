// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassFir64: the FIR band pass plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions are the last of its data,
/// as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/bandpassfir64.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the attributes.
ParameterDescToolSide BandPassFir64::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "Frequency",
        "This attribute specifies the filter center frequency in Hertz. ",
        "hz",
        0.0, 0.0, 24000.0,
        NULL
    },
    {
        "ATTRIBUTE_SETBANDWIDTH",
        "Bandwidth",
        "This attribute specifies the filter bandwidth in Hertz. A value greater than or equal to twice the Nyquist "
        "frequency (which equals the sample rate) will always result in passing the entire spectrum, and therefore the "
        "filter will be bypassed. Lesser bandwidths will also turn the filter off, if the center frequency is "
        "appropriately set. For example, if the center frequency is in the middle of the band, a bandwidth greater "
        "than or equal to the Nyquist frequency (one half the sample rate) would be wide enough to take in the entire "
        "band, and therefore turn off the filter. A bandwidth of zero will result in the maximum amount of filtering. ",
        "Hz",
        192000.0, 0.0, 48000.0,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide BandPassFir64::sPlugInDescToolSide =
{
    "The BandPassFir64 plug-in is a high quality linear phase bandpass filter with excellent isolation. The filter "
    "provides zero dB gain in the pass band, and a minimum of 50 dB stop band attenuation with a very narrow "
    "transition bandwidth in between.The filter uses only feed-forward elements, and as such can be classified as a "
    "Finite Impulse Response (FIR) filter. The filter is of order 64, utilizing 64 delay elements, and possessing the "
    "same number of zeros in its transfer function. Given its FIR nature, the phase response of the filter is "
    "linear, and the filter is unconditionally stable."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attributes' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315BFF0
const PlugInDescToolSide *BandPassFir64::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
