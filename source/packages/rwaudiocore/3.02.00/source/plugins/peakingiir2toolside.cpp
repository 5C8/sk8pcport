// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PeakingIir2: the second order IIR peaking plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447B668, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide PeakingIir2::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "Frequency",
        "This attribute specifies the filter center frequency in Hertz. ",
        "hz",
        96000.0, 0.0, 24000.0,
        NULL
    },
    {
        "ATTRIBUTE_SETGAIN",
        "Gain",
        "This attribute specifies the filter gain at the center frequency. It is defined in linear, not decibel "
        "(dB) terms, and expresses the ratio of amplitudes between the filter input and output signals. As such, "
        "a gain of 1 does not magnify the signal at all, and corresponds to 0 dB.",
        "linear",
        1.0, 0.05, 20.0,
        NULL
    },
    {
        "ATTRIBUTE_SETQ",
        "Q",
        "This attribute specifies the filter quality or Q factor. A filter's Q is defined as the ratio of its "
        "center frequency to it's bandwidth. As such, narrow bandwidths correspond to high Q values and vice "
        "versa.",
        "N/A",
        3.0, 0.2, 20.0,
        NULL
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide PeakingIir2::sPlugInDescToolSide =
{
    "The PeakingIir2 plug-in is a relatively inexpensive filter that can boost or cut a selected part of the "
    "signal spectrum. The filter provides up to +/- 25 dB gain in the selected band and rolls off to 0 dB gain "
    "elsewhere. This 0-dB gain characteristic allows for the filters to be chained together in series, such as in "
    "a parametric EQ application, since they do not attenuate or magnify the signal outside of their gain region. "
    "The filters are capable of a roll-off of at least 12 dB per octave with the appropriate Q selection (Q is a "
    "measure of the narrowness of the filter). The filter uses feed-forward and feed-back elements, and as such "
    "can be classified as an Infinite Impulse Response (IIR) filter. The filter is second order, with 2 "
    "non-trivial poles and zeros. Given its IIR nature, the phase response of the filter is non-linear. "
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83160580
const PlugInDescToolSide *PeakingIir2::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
