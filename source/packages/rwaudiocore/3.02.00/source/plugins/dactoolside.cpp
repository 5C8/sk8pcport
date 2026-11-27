// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Dac: the output plug-in's tool-side description (the output mode enumeration, parameters,
/// events and help).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data
/// 0x84479DB0-0x84479FF3, after dac.cpp's run-time descriptions) are the last of its data, as this file is the last
/// of the plug-in's files in the bulk unit's alphabetical order. The mode enumeration is file static (no symbol).

#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the output Mode enumeration (Dac::Mode).
static EnumMemberDesc sModeEnumMemberDesc[] =
{
    {
        "MODE_MONO",
        "Mono",
        "Mono output. The mono output mode is only supported on the PC. This output mode is never recommended to "
        "be used in game code. Support is mostly only included to emulate the mono output some console platforms "
        "support.",
        Dac::MODE_MONO
    },
    {
        "MODE_STEREO",
        "Stereo",
        "Stereo output. The stereo output mode can only be set on the PC and PS3 platforms.\n\nGames should "
        "default their output mode to stereo on the PC as it is the most compatible output mode (this is the RWAC "
        "default as well). The 5.1 signal is folded down by dropping the LFE, mixing the surrounds to the fronts, "
        "and then mixing the center channel in with the fronts at equal power (down 3 dB). Note this is not the "
        "same fold-down levels used on the PS3 and the PC will be changed to work like the PS3 fold-down in the "
        "future.\n\nFor the PS3 setting stereo output mode will instruct RWAC to only output plain stereo when "
        "the OSD audio configuration is also set to stereo mode. This is the default output mode when the OSD is "
        "set to stereo. The 5.1 signal is folded down by dropping the LFE, dropping the surrounds by 3 dB and "
        "mixing them with the fronts, and then mixing the center channel in with the fronts at equal power (down "
        "3 dB). The entire mix is then brought down an additional 3 dB to keep the signal from running too hot "
        "and clipping excessively where it wouldn't have in the 5.1 mix.\n\n",
        Dac::MODE_STEREO
    },
    {
        "MODE_QUAD",
        "Quad",
        "Quad output (4.0). This output mode should only ever be set on the PC platform. A fair number of older "
        "PC sound cards only support up to quad output. PC titles may wish to support this output mode.",
        Dac::MODE_QUAD
    },
    {
        "MODE_5POINT1",
        "5.1",
        "5.1 output (5.1). The 5.1 output mode can only be set on the PC platform. This mode should be supported "
        "as an option for PC titles. The PS3 and Xbox 360 will be set to this mode based on their OSD/Dashboard "
        "settings.",
        Dac::MODE_5POINT1
    },
    {
        "MODE_7POINT1",
        "7.1",
        "7.1 output (7.1). This mode is currently not supported. The PS3 is capable of 7.1 HDMI output, support "
        "will likely be added in the future.",
        Dac::MODE_7POINT1
    },
    {
        "MODE_PROLOGIC2",
        "ProLogic2",
        "Dolby Pro Logic II. Dolby Pro Logic II output is supported on the PS3 and Xbox 360.\n\nThis mode can "
        "only be set via EVENT_SETMODE on the PS3 and will only be respected when the PS3 OSD audio configuration "
        "is set to a stereo output mode.\n\nOn the PS3 it is RWAC itself that encodes Dolby Pro Logic II signals. "
        "The encode is performed on the final 5.1 mix and is a proper PL2 encode and fold-down algorithm as "
        "recommended by Dolby. The overall mix level is brought down an additional 3 dB the same way the stereo "
        "fold-down brings it down to prevent the 5.1 signal from getting too hot when carried over 2 channels. "
        "This also ensure level matching with the stereo mode.\n\nWhen the PS3 is in PL2 mode a small amount of "
        "extra SPU cycles are used compared to stereo (~0.2%). This means your game should be probably tested in "
        "the most expensive output mode (currently PL2) to ensure performance is adequate. See the RWAC "
        "benchmarks for the latest SPU usage differences between stereo, PL2, and 5.1.\n\nIt should be noted PL2 "
        "is not a discreet surround format, surround information is derived from phase and amplitude information "
        "encoded into the signals. Surround in PL2 will not likely sound the exact same as discreet 5.1, in "
        "particular phantom center sounds will collapse to the center. The signal encoding process may also "
        "introduce some audio issues when played back on stereo equipment.",
        Dac::MODE_PROLOGIC2
    }
};

/// The output Mode enumeration.
static EnumDesc sModeEnumDesc =
{
    "Mode",
    "The Mode is used to control output modes (mono, stereo, quad, 5.1, etc.). ",
    Dac::MODE_MAX,
    sModeEnumMemberDesc
};

/// Tool-side descriptions of the attributes (mode, sample rate, latency), then of the event parameters
/// (EnumerateModeParams, SetModeParams, SetSampleRateParams; SetProcessingModeParams has none).
ParameterDescToolSide Dac::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_GETMODE",
        "Mode",
        "Indicates the current output mode for the Dac plugin.\n\nAlthough console platforms will only ever let a "
        "5.1 mode be set with SETMODE in the Dac, the GETMODE attribute will attempt to report the output mode "
        "setting as configured by the user in their console's set up screen.\n\nNote that if the output mode has "
        "just been changed with a call to the SETMODE event, the output mode indicated by GETMODE will likely be "
        "stale and incorrect. This is because the command to change the output mode is done asynchronously. To "
        "ensure that the output mode returned is up to date use rw::audio::core::System::IsCommandComplete() in "
        "between the call to set and get the output mode.",
        "N/A",
        3.0, 0.0, 5.0,
        &sModeEnumDesc
    },
    {
        "ATTRIBUTE_GETSAMPLERATE",
        "Sample rate",
        "Indicates the current output sample rate for the Dac plugin.\n\nNote that if the output sample rate has "
        "just been changed with a call to the SETSAMPLERATE event, the sample rate indicated by GETSAMPLERATE "
        "will likely be stale and incorrect. This is because the command to change the sample rate is done "
        "asynchronously. To ensure that the sample rate returned is up to date use "
        "rw::audio::core::System::IsCommandComplete() in between the call to set and get the sample rate.",
        "hz",
        48000.0, 22050.0, 48000.0,
        NULL
    },
    {
        "ATTRIBUTE_GETLATENCY",
        "Latency",
        "This attribute indicates how much latency in time there is between making an RWAudioCore call, and when "
        "the results of the action are heard out of the speakers (e.g. from the time a sample is triggered with "
        "an RWAudioCore call and the time it begins being heard out of the speakers). The units are in "
        "seconds.\n\nIn an ideal world, there would be no latency between triggering an action and hearing it out "
        "of the speakers. On platforms such as the PC considerable latency (e.g. up to 300 milliseconds) can be "
        "introduced because the PC is not a real-time system. The latency will vary on the PC as there is dynamic "
        "compensation based on how \"real-time\" the PC is acting at the moment. On other platforms latency is "
        "not much of an issue.\n\nLatency becomes a large factor when trying to synchronize other game concepts "
        "such as animation or video to audio. If the latency is not taken into account and the Dac is adding 300 "
        "milliseconds of latency, then the video will be out of sync with the audio by 300 milliseconds. This "
        "will make for an unpleasant end user experience. Game code and other systems should get around this by "
        "compensating for the latency introduced. If the latency was 300 milliseconds, then 300 milliseconds "
        "should be subtracted from the current playback position of a sample being played which is being "
        "synchronized. The current latency must be subtracted from the sample playback position each time it is "
        "polled, otherwise drift could occur as latency changes. This will keep the audio and video in sync.",
        "seconds",
        0.0, 0.0, 1.0,
        NULL
    },
    {
        "mode",
        "Mode",
        "This parameter specifies which output mode is desired to check support for.",
        "N/A",
        3.0, 0.0, 5.0,
        &sModeEnumDesc
    },
    {
        "isSupported",
        "Supported",
        "This output parameter is set to 0.0 (false) if the specified output mode is not supported, and 1.0 "
        "(true) if it is supported.",
        "boolean",
        0.0, 0.0, 1.0,
        NULL
    },
    {
        "pModeName",
        "Mode name",
        "This output parameter is pointed to a C string containing an end-user friendly name for the given output "
        "mode specified. This string may be used in option screens for example to enforce a consistent output "
        "mode naming across titles.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "mode",
        "Mode",
        "This parameter specifies the output mode to set the Dac to.",
        "N/A",
        3.0, 0.0, 5.0,
        &sModeEnumDesc
    },
    {
        "sampleRate",
        "Sample rate",
        "This parameter specifies the output sample rate to set the Dac to.",
        "hz",
        48000.0, 22050.0, 48000.0,
        NULL
    }
};

/// Tool-side descriptions of the events (EVENT_SETPROCESSINGMODE has none).
EventDescToolSide Dac::sEventDescToolSide[] =
{
    {
        "EVENT_ENUMERATEMODE",
        "EnumerateModeParams",
        "Enumerate mode",
        "The enumerate mode event allows a game to determine if a given output mode is supported.\n\nOn the PC "
        "platform, different PC's may support different modes based on the configuration of the PC software and "
        "hardware.\n\nOn console platforms, the modes supported will typically not change. 5.1 will be the only "
        "supported mode. Consoles will however reformat the 5.1 output to another format (mono, stereo, quad, "
        "ProLogic, Dolby Digital etc.). The reformatting is driven by settings on the console and is beyond the "
        "control of knowledge of RWAudioCore."
    },
    {
        "EVENT_SETMODE",
        "SetModeParams",
        "Set mode",
        "The set mode event allows a game to set the Dac output to a new output mode.\n\nIf the specified output "
        "mode is not supported on the given platform/configuration, the next most logical output mode will be "
        "notched down to and selected automatically. This means the output mode could always be set to 5.1 if "
        "desired and the closest supported mode will be selected.\n\nThe output mode should ideally be set before "
        "the Dac is started. However it can be changed while the Dac is running without any side effects to the "
        "RWAudioCore code or game code. The audio output will be interrupted for a brief period, which can sound "
        "disconcerting. If this is an issue the signal on the mastering voice could be faded down and back around "
        "the switch by manipulating a fader plugin appropriately.\n\nThe Xbox 360 ignores the SETMODE event. All "
        "output mode selection is handled in the Xbox 360 dashboard screen. RWAC always feeds a 5.1 signal to the "
        "Xbox 360 and it will down-mix or encode the audio into the format the user has selected in the "
        "dashboard.\n\nUnlike the Xbox 360, the PS3 does not automatically encode audio into the format the user "
        "has selected in the OSD.RWAC looks at what audio output modes are set up in the OSD and selects the one "
        "it feels will yield the highest quality results. The selection criteria first attempts 8 channel modes, "
        "6 channel modes, then 2 channel modes. Within each channel selection it will attempt the encoding method "
        "that introduces the least distortion into the signal. Given only some of the OSD modes are supported "
        "this effectively results in the order of selection being HDMI 7.1, HDMI 5.1, HDMI or optical Dolby "
        "Digital 5.1, then HDMI or optical or analog 2 channel. Note at this time there is a known issue with "
        "HDMI 7.1 output so even if this is the only mode selected in the OSD you will actually get HDMI 5.1 as "
        "5.1 works.\n\nOn the PS3 the SETMODE event is respected in a specific situation in regards to desiring "
        "Dolby Pro Logic II output or plain stereo. The OSD and Sony libraries lack native support for PL2. Some "
        "game teams have requested PL2 support on PS3 so RWAC provides it via its own encoder. Unfortunately "
        "there is no way to select PL2 in the OSD as it doesn't support it. Switching between stereo and PL2 must "
        "be managed by calling SETMODE with either MODE_STEREO or MODE_PROLOGIC2. In this situation the SETMODE "
        "event acts more like a hint than an absolute setting. MODE_STEREO or MODE_PROLOGIC2 will only be "
        "respected if the OSD is set to output only 2 channels. Setting of other modes will be ignored, e.g. "
        "setting MODE_5POINT1 is meaningless as RWAC only respects the OSD when determining 5.1 output.\n\nA game "
        "that wishes to support PL2 is faced with one of two choices on how to know when to enable it. The game "
        "code could have a front end menu option to allow the user to select between stereo and PL2. This is "
        "however very ugly to the end user as they now have to configure audio output in more than one place. The "
        "option is also confusing as it doesn't force stereo or PL2 mode if the OSD is set to a 5.1 or 7.1 output "
        "mode. For these reasons a menu option is not recommended. The saner alternative is to decide up front if "
        "your game will always output either plain stereo or PL2. This would probably be the audio director's "
        "choice based on what they prefer.\n\nOn the PC platform, note that some output modes are not reliable, "
        "even if they are enumerated as supported (e.g. quad and 5.1). Although everything may appear to work "
        "correctly when interfacing with RWAudioCore, the user may experience crackling audio or missing channels "
        "for example. For that matter the quad and 5.1 modes will almost always be enumerated as supported even "
        "if the user only has two speakers. As the quad and 5.1 modes cannot be counted on to work on every "
        "machine, the game must provide an option to let the user switch between stereo, quad, and 5.1 modes. It "
        "is also a bonus to the user if an audio testing screen is included where a sound is played in turn on "
        "all channels. This way the user can determine if the quad or 5.1 modes will work properly for them in "
        "the game.\n\nWhen a mode other than 5.1 is set, the Dac plugin will perform an industry standard "
        "fold-down to the quad, stereo or mono output mode. Even if the Dac is not performing the fold-down, the "
        "PC or console platform might be performing a fold-down on its end. Hard clipping can be introduced "
        "during the fold-down if the signal coming into the fold-down is loud. Although the hard clipping should "
        "not be as audible a problem as it might sound, it can be avoided by reducing the volume of the 5.1 "
        "signal before it goes into the Dac plugin. If a signal is normalized to full scale (+/- 1.0) before it "
        "enters the Dac plugin by a plugin such as a compressor (strongly suggested), then when folding down to "
        "quad reducing the signal to 58% (-4.7 dB) of it's original level will guarantee no hard clipping will "
        "occur. When folding down to stereo, 37% (-8.6 dB) will guarantee no clipping. In reality, hard clipping "
        "noise is not as noticeable as one might think, and it may also be difficult drive the 5.1 signal to "
        "produce the extreme configuration required that will give a maximum peak after fold-down. For this "
        "reason it is never suggested that the volume be reduced to entirely reduce clipping (because a lot of "
        "volume will be lost), but instead find a happy medium through common sense and experimentation (e.g. "
        "somewhere between 0 and -6 dB)."
    },
    {
        "EVENT_SETSAMPLERATE",
        "SetSampleRateParams",
        "Set sample rate",
        "The set sample rate event allows a game to set the Dac output sample rate to a new sample rate.\n\nThe "
        "Dac output sample rate affects the overall audio fidelity of RWAudioCore output. Higher sample rates "
        "mean higher quality, but more CPU usage.\n\nThe Dac supports a standard set of sample rates; 22050, "
        "24000, 32000, 44100, 48000, 96000, and 192000. The actual sample rates supported on each platform will "
        "be a subset of these. Xbox 360 currently only supports 48000 for example.\n\nThe sample rate should "
        "ideally be set before the Dac is started. However it can be changed while the Dac is running with "
        "minimal side effects to the RWAudioCore code or game code. The audio output will be interrupted for a "
        "brief period, which can sound disconcerting. If this is an issue the signal on the mastering voice could "
        "be faded down and back around the switch by manipulating a fader plugin appropriately. Note that pitch "
        "sensitive plugins must adjust to the new output sample rate on the fly. Most pitch sensitive plugins "
        "will handle this automatically, but some pitch sensitive plugins will choose not to handle this "
        "automatically as doing so could lead to large inefficiencies. For example, a convolution reverb requires "
        "an impulse response recorded at the same sample rate as the output sample rate. Switching the output "
        "sample rate dynamically causes the reverb engine to not be using the correct impulse response. In that "
        "case the reverb plugin must be stopped before the sample rate switch, and then started again with the "
        "correct impulse response after the sample rate switch.\n\nNote there is no way to ask what sample rates "
        "are supported by the Dac. The reality is it is fairly pointless to know this information as there isn't "
        "anything that can really be done about it programmatically. When this event is called to set a sample "
        "rate, the Dac will latch to the sample rate specified, or choose the next highest sample rate supported "
        "if the rate specified was not supported. If no higher rate is supported, then the next lowest rate is "
        "chosen. The game code should simply choose the desired sample rate and then let the Dac choose the most "
        "appropriate sample rate based on the specified rate. The sample rates supported and the rate chosen are "
        "printed to the console for the debug version of RWAudioCore if this information is of interest."
    },
    {
        "EVENT_START",
        NULL,
        "Start",
        "The start event tells the Dac plugin to start driving the RWAudioCore mixer process and outputting the "
        "resulting sample data to the speakers.\n\nThe start event must be called in order for any RWAudioCore "
        "playback to occur. The Dac is not started upon instantiation.\n\nOn the PC platform, it is possible that "
        "no sound card is installed on a machine or the sound system is not working for some reason. When this "
        "happens, the Dac provides functionality to \"pretend\" that it is operating normally as if a sound card "
        "is present. RWAudioCore will act as if nothing is wrong. This functionality is provided so that game "
        "programmers can handle the missing sound system with ease. The alternative is that special code must be "
        "inserted all over the place to handle RWAudioCore API functions not working as expected."
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "This event will stop the Dac from driving the RWAudioCore mixer and sending output to the speakers."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide Dac::sPlugInDescToolSide =
{
    "The Dac plugin is responsible for taking the RWAudioCore mixer output and ultimately getting it out the "
    "speakers so the user can hear the output of RWAudioCore.\n\nThe Dac plugin is special in that it is "
    "typically the only true output plugin. This means it actually drives the RWAudioCore mixing process. The Dac "
    "plugin will hook itself into some kind of periodic update from a self created thread, or hook into a "
    "callback from a lower level audio system. It will then periodically determine how many samples need to be "
    "mixed and then call into the RWAudioCore mixer. It will then format the RWAudioCore mixer output "
    "appropriately and send it off to the lower level audio system.\n\nThe Dac plugin should typically only ever "
    "be inserted on the mastering voice. It should always be inserted at position 100 as the last plugin on the "
    "voice. There should also be only one Dac plugin active in the entire RWAudioCore system. The management of "
    "the Dac plugin should typically be done by game code, not by data driven audio tools.\n\nOn the PC, the Dac "
    "sends its output through a DirectSound secondary buffer with the cooperative level set to PRIORITY, and the "
    "focus set to GLOBAL. The priority used allows other code to create DirectSound buffers outside of "
    "RWAudioCore if required, and the code should get along (they will both be heard). The GLOBAL focus means "
    "that even if the application loses focus, RWAudioCore will still be heard (this greatly simplifies the "
    "complexities of handling focus at a low level). If the application does not wish to continue being heard "
    "when losing focus, it should set a master volume gain plugin on the mastering voice to 0.0 when focus is "
    "lost, and set it back to its previous value when focus is regained. If the application wishes to completely "
    "pause audio when it loses focus, it can alternatively call the rw::audio::core::Dac::STOP and "
    "rw::audio::core::Dac::START events.\n\nOn the Xbox 360, the Dac sends its output through an XAudio voice. "
    "Game code is free to use other XAudio voices, meaning both RWAudioCore and other audio systems can output to "
    "the speakers at the same time.\n\nOn the PS3, the Dac outputs audio via Sony's libaudio library. One of the "
    "libaudio ports is used, leaving three others free for other audio middleware to coexist peacefully with "
    "RWAC. As a convenience, the Dac upon creation will initialize the PS3 audio system with cellAudioInit() if "
    "it has not already been initialized by other code game code or audio middleware. In most cases it is likely "
    "RWAC will be the only low level audio middleware being used so game code will not have to deal with the PS3 "
    "audio system at all. If cellAudioInit() is initialized by the Dac then it will also call cellAudioQuit() "
    "when it is released, otherwise it will not be called. This means if cellAudioInit() has already been called "
    "before the Dac is created, the Dac should be released before cellAudioQuit() is called to ensure proper "
    "matching calls to cellAudioInit() and cellAudioQuit().\n\n"
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the parameters' and events' tool-side
  descriptions into the run-time description first.
  \return  The description.
*/
// 0x8315C8F8
const PlugInDescToolSide *Dac::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
