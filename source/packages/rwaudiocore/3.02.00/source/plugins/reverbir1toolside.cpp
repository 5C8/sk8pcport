// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbIR1: the impulse response reverb plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447B9E4, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/reverbir1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide ReverbIR1::sPlugInDescToolSide =
{
    "The ReverbIR1 plug-in provides an efficient method for applying the reverberation characteristic of a given "
    "space to the game audio signal. This is achieved by performing the fast convolution of the signal with the "
    "impulse response (captured or created) of a given reverberant space. The efficient implementation is "
    "achieved by performing the convolution in the frequency domain, after having first sectioned the impulse "
    "response into smaller pieces in order to minimize delay and memory usage. To apply a given impulse response, "
    "a given impulse response file (such as say a stereo .wav file that contains the IR) must first be converted "
    "to an irf file (via SIMEX/SX). This file must be at the same sample rate as the output mode used by the "
    "game. The response is then applied to the signal via the EVENT_APPLYREVERB event. While the PlugIn has been "
    "designed for efficient operation, it does still require considerable resources, especially memory. To help "
    "mitigate this, memory usage can be traded off against the high frequency content of the reverberated signal "
    "retained. This is specified when creating the impulse response file (irf) via the SIMEX/SX parameter "
    "percentHighFrequencyCut. Reductions in memory usage will be nearly proportional to the numberspecified "
    "(i.e., if 50.0 is specified, memory usage will go down by close to half). To also minimize cycle usage, the "
    "SIMEX/SX parameter samplesPerFFTBlock allows for specification of the FFT block (segment)size. Larger sizes "
    "mean more efficient processing, but also add delay. Sizes used by the FFT must be a power of 2, so any sizes "
    "specified that aren't will be forced to a power of 2. The ReverbIR1 plug-in supports several channel-impulse "
    "response file configurations. 1:1 source to output channel mappings (1, 2, 4, or 6 channels) are supported, "
    "where the impulse response file is either mono, or it is comprised of the same number of channels as the "
    "signal input. Also, a 1:n source to output channel configuration is supported (1, 2, 4, or 6 output "
    "channels), where the impulse response file is comprised of n channels.\n\nSince the ReverbIR1 PlugIn will "
    "tend to be used as a global effect, it is configured so that it will return nothing when inactive. In other "
    "words, the voice that the ReverbIR1 PlugIn resides in will not produce audio output to the voice(s) it feeds "
    "in this case. Normally, a separate parallel path would exist that persists even when the reverb is off, "
    "providing the dry, non-reverberated audio signal.\n\nAlso note that most impulse response files will have "
    "some gain associated with them. If this is significantly larger than one and the plugin input signal is also "
    "fairly large, the ReverbIR1 output will most likely get clipped in the mastering voice, causing distortion. "
    "This can be avoided by decreasing the send level into or out of the ReverbIR1 voice, or by reducing the "
    "level via a gain plugin within the ReverbIR1 voice. "
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide ReverbIR1::sParameterDescToolSide[] =
{
    {
        "pReverbIRFile",
        "Pointer to impulse response file",
        "This parameter should point to the impulse response file loaded into memory. It is used directly by the "
        "plugin and therefore must remain in memory until either a new reverb file has been applied via the "
        "EVENT_APPLYREVERB event, the reverb has been stopped with the EVENT_STOPREVERB event, or the plugin has "
        "been released. In these cases, the impulse response file can be freed from memory. To ensure that "
        "processing is complete and the file can indeed be freed, use the "
        "rw::audio::core::System::IsCommandComplete() mechanism.\n\nOn the PC and Xbox 360 platforms the impulse "
        "response file must be 16 byte aligned in memory. On the PS3 128 byte alignment is required. This is "
        "necessary to allow efficient execution of the plugin.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide ReverbIR1::sEventDescToolSide[] =
{
    {
        "EVENT_APPLYREVERB",
        "ReverbParams",
        "Apply Reverb",
        "This event results in the impulse response pointed to in ReverbParams being applied to the input signal."
    },
    {
        "EVENT_STOPREVERB",
        NULL,
        "Stop Reverb",
        "This event will stop the reverb that was applied with EVENT_APPLYREVERB, clear all resources used in the "
        "application of that particular reverb file, and stop the audio output from the associated voice."
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83160F78
const PlugInDescToolSide *ReverbIR1::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
