// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowShelfIir2: the second order IIR low shelf plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data 0x8447A93C-0x8447A99F,
/// after lowshelfiir2.cpp's run-time descriptions; the plug-in description first, as in the binary) are the last of
/// its data, as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/lowshelfiir2.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide LowShelfIir2::sPlugInDescToolSide =
{
    "The LowShelfIir2 plug-in is a relatively inexpensive filter that can boost or cut the signal spectrum from "
    "DC to a selected cutoff frequency.The filter provides up to +/- 25 dB gain in the gain region, and rolls off "
    "at approximately 12 dB per octave to a gain of 0 dB elsewhere. This 0-dB gain characteristic allows for the "
    "filter to be chained in series with other filters supporting this characteristic, since it does not "
    "attenuate or magnify the signal outside of its gain region. As such, the filter can be useful in a "
    "parametric EQ application, where it could provide what is traditionally referred to as bass control. The "
    "filter uses feed-forward and feed-back elements, and as such can be classified as an Infinite Impulse "
    "Response (IIR) filter. The filter is second order, with 2 non-trivial poles and zeros. Given its IIR nature, "
    "the phase response of the filter is non-linear. "
};

/// Tool-side descriptions of the attributes (shelf frequency, gain).
ParameterDescToolSide LowShelfIir2::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "Frequency",
        "This attribute specifies the filter cutoff frequency in Hertz. A value of 0 Hertz or less is equivalent "
        "to passing the entire spectrum unmodified, and therefore the filter will be bypassed. A value greater "
        "than or equal to the Nyquist frequency (one half the sample rate) will be clamped to the maximum "
        "allowable frequency (very near the Nyquist frequency) such that the filter remains stable (poles within "
        "the unit circle). This results in the specified gain being applied to the entire spectrum.",
        "hz",
        0.0, 0.0, 24000.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN",
        "Gain",
        "This attribute specifies the filter gain. It is defined in linear, not decibel (dB) terms, and expresses "
        "the ratio of amplitudes between the filter input and output signals. As such, a gain of 1 does not "
        "magnify the signal at all, and corresponds to 0 dB.",
        "linear",
        1.0, 0.05, 20.0,
        NULL
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attributes' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315D968
const PlugInDescToolSide *LowShelfIir2::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
