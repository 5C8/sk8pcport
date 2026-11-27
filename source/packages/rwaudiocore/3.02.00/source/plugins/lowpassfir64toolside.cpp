// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowPassFir64: the FIR low pass plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data 0x8447A804-0x8447A837,
/// after lowpassfir64.cpp's run-time descriptions; the plug-in description first, as in the binary) are the last
/// of its data, as this file is the last of the plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/lowpassfir64.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide LowPassFir64::sPlugInDescToolSide =
{
    "The LowPassFir64 plug-in is a high quality linear phase lowpass filter with excellent isolation. The filter "
    "provides zero dB gain in the pass band, and a minimum of 50 dB stop band attenuation with a very narrow "
    "transition bandwidth in between.The filter uses only feed-forward elements, and as such can be classified as "
    "a Finite Impulse Response (FIR) filter. The filter is of order 64, utilizing 64 delay elements, and "
    "possessing the same number of zeros in its transfer function. Given its FIR nature, the phase response of the "
    "filter is linear, and the filter is unconditionally stable."
};

/// Tool-side description of the cutoff frequency attribute.
ParameterDescToolSide LowPassFir64::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETFREQUENCY",
        "frequency",
        "This attribute specifies the filter cutoff frequency in Hertz. A value greater than the Nyquist frequency "
        "(one half the sample rate) is equivalent to passing the entire spectrum, and therefore the filter will be "
        "bypassed. A value of 0 Hertz or less will be clamped to 0 Hertz, resulting in the maximum amount of "
        "filtering.",
        "hz",
        96000.0, 0.0, 24000.0,
        NULL
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the attribute's tool-side
  description into the run-time description first.
  \return  The description.
*/
// 0x8315D6E0
const PlugInDescToolSide *LowPassFir64::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
