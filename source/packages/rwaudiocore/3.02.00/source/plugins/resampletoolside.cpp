// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Resample: the resampler plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447B93C, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Tool-side description of the plug-in type.
PlugInDescToolSide Resample::sPlugInDescToolSide =
{
    "Resample Help here"
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide Resample::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_SETPITCH",
        "Pitch",
        "Pitch is specified in linear units. A pitch of 1.0 will pass the signal through without modification, a "
        "value of 0.5 will drop the pitch an octave, and a value of 2.0 would increase the pitch by an "
        "octave.\n\nA value of 0.0 will stop playback entirely. Note that in this case the sample at the current "
        "playback position will be repeated until the pitch is set to anything but 0.0. This can create a DC "
        "offset when the resulting signal is mixed in with other audio, which can in turn cause nasty clipping "
        "and other distortion. If the pitch is set to 0.0, then gain for the voice should also be set to 0.0 to "
        "avoid this DC offset.\n\nPitch values have a direct linear effect on the rate certain components (for "
        "example decoders) have to produce and process sample data. The components and plugins affected are only "
        "those upstream of the Resample plugin. The pitch can therefore have a direct effect on the amount of CPU "
        "consumed by these plugins. If pitch is set to 4.0, a decoder will use four times as much CPU than if the "
        "pitch was set to 1.0. Some components upstream of the resample may only be able to produce a certain "
        "amount of samples before an undesired side effect will occur. For example, the XMA decoder will not be "
        "able to produce enough samples to keep up with higher pitch values, and stuttering or CPU blocking will "
        "occur if stressed. It is generally recommended that pitch values above 2.0 not be used, however there "
        "area number of situations where pitch values above 2.0 would be fine. Lower source sample rates for "
        "example allow more headroom for pitching a sample up. If pitch values that are too high for the given "
        "components they will typically be clamped and printf type warnings to the console may be generated in "
        "debug configs.\n\nUnlike other plugins, pitch change can only be affected on source voices with this "
        "method. This is because pitch changes affect the rate samples are requested or produced at through the "
        "signal chain. In order to keep the general purpose plugin case simple and solve all sorts of other pitch "
        "synchronization issues, RenderWare Audio Core only allows pitch changes near the top of a source voice. "
        "After that, all sample data is at a uniform sample rate which makes processing it far simpler. This "
        "restriction introduces ramifications to the various end users and other technology control layers used "
        "to drive RenderWare Audio Core. Instead of being able to simply plunk down one or more pitch controls on "
        "source and submix voices, to achieve desired effects such as singular control at a submix point and "
        "doppler, control layers must maintain a virtual mapping of all the desired control points, compute a "
        "final pitch for each source voice, and apply it.\n\n Another side effect of not performing pitch changes "
        "on a signal at the actual location desired is that frequency sensitive plugins (for example a low pass "
        "filter) will not react the same way as if the signal had actually been pitch changed. For example, a "
        "voice might have desired a situation where a low pass filter set the signal to  100 Hertz, then a "
        "doppler effect was applied through a pitch control. Imagine the doppler was such that the sample was "
        "traveling away from the listener to the point where the pitch would normally be halved. If the pitch "
        "change was actually made on the signal there, the frequency spectrum would be shifted from 0..100 Hertz "
        "to 0..50 Hertz. As RenderWare Audio Core doesn't allow pitch control at these points, the controlling "
        "layers of RenderWare Audio Core would have to compensate instead if a more accurate representation of "
        "frequency spectrum manipulation due to Doppler and similar pitch changes is desired. In this case, any "
        "frequency sensitive plugin could have its frequency control attribute scaled by the virtual pitch "
        "requests that are desired downstream of it. The low pass filter cutoff frequency in our above example "
        "would be multiplied by 0.5 and end up at  50 Hertz instead of 100 Hertz. \n\n",
        "linear",
        1.0, 0.0, 2.0,
        NULL
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83160F18
const PlugInDescToolSide *Resample::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, NULL);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
