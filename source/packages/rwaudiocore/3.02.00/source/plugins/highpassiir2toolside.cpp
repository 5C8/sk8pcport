// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighPassIir2: the second order IIR high pass plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions are the last of its data,
/// as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide HighPassIir2::sPlugInDescToolSide =
{
    "The HighPassIir2 plug-in allows for the relatively inexpensive high pass filtering of a signal. The filter "
    "provides zero dB gain in the pass band, and a transition band roll-off of at least 12 dB per octave.The filter "
    "uses feed-forward and feed-back elements, and as such can be classified as an Infinite Impulse Response (IIR) "
    "filter. The filter is second order, with 2 non-trivial poles and zeros. Given its IIR nature, the phase "
    "response of the filter is non-linear; though the degree of non-linearity in the pass band is not severe. "
    "Filter stability is assured by clamping the cutoff frequency (internally) to always be BETWEEN zero Hertz and "
    "the Nyquist frequency (one half the sample rate)."
};

/// Tool-side description of the cutoff frequency attribute.
ParameterDescToolSide HighPassIir2::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "Frequency",
        "This attribute specifies the filter cutoff frequency in Hertz. A value of 0 Hertz or less is equivalent to "
        "passing the entire spectrum, and therefore the filter will be bypassed. A value greater than or equal to "
        "the Nyquist frequency (one half the sample rate) will be clamped to the maximum allowable frequency (very "
        "near the Nyquist frequency) such that the filter remains stable (poles within the unit circle). This "
        "results in the maximum amount of filtering.",
        "hz",
        0.0, 0.0, 24000.0,
        NULL
    }
};

/**
  \brief Links the tool-side descriptions of the plug-in type and its attribute into the run-time ones.
  \return  The tool-side description of the plug-in type.
*/
// 0x8315CFE8
const PlugInDescToolSide *HighPassIir2::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
