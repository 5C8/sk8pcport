// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassIir2: the second order IIR band pass plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions are the last of its data,
/// as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/bandpassiir2.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the attributes.
ParameterDescToolSide BandPassIir2::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "Frequency",
        "This attribute specifies the filter center frequency in Hertz.",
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
        "band, and therefore turn off the filter. A bandwidth of zero will result in the maximum amount of filtering, "
        "and will be clamped internally to something slightly larger than zero to ensure filter stability (Filter Q = "
        "frequency/bandwdith is currently limited to a maximum of 20). ",
        "Hz",
        192000.0, 0.0, 48000.0,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide BandPassIir2::sPlugInDescToolSide =
{
    "The BandPassIir2 plug-in allows for the relatively inexpensive band pass filtering of a signal. The filter "
    "provides zero dB gain in the pass band, and a transition band roll-off of at least 12 dB per octave.The filter "
    "uses feed-forward and feed-back elements, and as such can be classified as an Infinite Impulse Response (IIR) "
    "filter. The filter is second order, with 2 non-trivial poles and zeros. Given its IIR nature, the phase "
    "response of the filter is non-linear; though the degree of non-linearity in the pass band is not severe. "
    "Filter stability is assured by clamping the cutoff frequency (internally) to always be BETWEEN zero Hertz and "
    "the Nyquist frequency (one half the sample rate), and the bandwidth to be greater than zero. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attributes' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315C120
const PlugInDescToolSide *BandPassIir2::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
