// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PacketPlayer: the packet player plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00); GetPlugInDescToolSide
/// is the last of the plug-in's code in its emission run, and the tool-side descriptions (.data from 0x8447AD0C, after
/// the run-time descriptions, in the binary's order) are the last of its data, as this file is the last of the
/// plug-in's files in the bulk unit's alphabetical order.

#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the Format enumeration.
EnumMemberDesc PacketPlayer::sFormatEnumMemberDesc[] =
{
    {
        "FORMAT_16BIT_INT_LE",
        "16-bit, little-endian",
        "This value indicates that the source sample data is encoded as 16-bit, little-endian PCM data.",
        0
    }
};

/// The Format enumeration (the sampleFormat parameter of EVENT_PLAY).
EnumDesc PacketPlayer::sFormatEnumDesc =
{
    "Format",
    "The Format is used to specify the encoding of the source sample data.",
    1,
    PacketPlayer::sFormatEnumMemberDesc
};

/// Members of the Boolean enumeration.
EnumMemberDesc PacketPlayer::sBooleanEnumMemberDesc[] =
{
    {
        "BOOLEAN_FALSE",
        "False",
        "False.",
        0
    },
    {
        "BOOLEAN_TRUE",
        "True",
        "True.",
        1
    }
};

/// The Boolean enumeration (the isPacketDone output of EVENT_ISPACKETDONE).
EnumDesc PacketPlayer::sBooleanEnumDesc =
{
    "Boolean",
    "The Boolean enum indicates true or false. ",
    2,
    PacketPlayer::sBooleanEnumMemberDesc
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide PacketPlayer::sPlugInDescToolSide =
{
    "The PacketPlayer PlugIn is a simple source plug-in used to play raw sample data by submitting it as small "
    "chucks of sample data in packets. The PacketPlayer queues up the submitted packets and plays them in FIFO "
    "sequence. When a packet has finished processing, it is considered 'finished' and it is up to theclient to "
    "deal with it after that point; finished packets don't have to be removed from PacketPlayer. To determine the "
    "processing state of a packet, use the EVENT_ISPACKETDONE event. While a packet has not finished processing, "
    "it is considered the property of the PacketPlayer and its state may not be changed."
};

/// Tool-side descriptions of the parameters (attributes, then event parameters).
ParameterDescToolSide PacketPlayer::sParameterDescToolSide[] =
{
    {
        "ATTRIBUTE_GETTIMEPLAYED",
        "Time played",
        "This attribute indicates how long the playback request has been playing. The units are in seconds.",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "sampleFormat",
        "Sample format",
        "The sample format parameter determines which format the audio that will submitted is in. Currently, only "
        "16-bit, little-endian, signed integer is supported.",
        "audioInfo::Format",
        0.0, 0.0, 0.0,
        &PacketPlayer::sFormatEnumDesc
    },
    {
        "sampleRate",
        "Sample rate",
        "The sample rate parameter determines the sample rate of the audio that will be submitted.",
        "samples/sec",
        48000.0, 0.0, 192000.0,
        NULL
    },
    {
        "numChannels",
        "Number of channels",
        "The number of channels parameter determines the number of channels that the audio being submitted "
        "contains.",
        "N/A",
        2.0, 0.0, 8.0,
        NULL
    },
    {
        "packet",
        "Packet being submitted",
        "The packet parameter specifies a pointer to the Packet being submitted.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "packet",
        "Packet",
        "The packet parameter specifies a pointer to a Packet object whose state is being enquired about.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "isPacketDone",
        "Is Packet Done",
        "The isPacketDone parameter is an output parameter used to indicate whether the specified packet has "
        "finished processing or not.",
        "N/A",
        0.0, 0.0, 1.0,
        &PacketPlayer::sBooleanEnumDesc
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide PacketPlayer::sEventDescToolSide[] =
{
    {
        "EVENT_PLAY",
        "PlayParams",
        "PacketPlayer",
        "The Play event specifies format information about the source sample data that will be submitted "
        "andenters the PacketPlayer into an active state where submitted packets will start being "
        "processed.\n\nThe PacketPlayer event is asynchronous, meaning any output attributes the PacketPlayer "
        "supports will not be immediately updated to reflect the new state of the PacketPlayer.\n\n"
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "This Stop event will stop all playback and remove all submitted packets from the internal queue.\n\nThe "
        "Stop event is asynchronous so its attributes will not be updated until it is processed."
    },
    {
        "EVENT_SUBMIT",
        "SubmitParams",
        "Submit",
        "The Submit event submits one packet of source sample data to be played.\n\nThe Submit event is "
        "asynchronous and the submitted packet cannot be changed until the PacketPlayer has finished processing "
        "it. To determine when the packet has finished processing, use the EVENT_ISPACKETDONE event to query its "
        "state."
    },
    {
        "EVENT_ISPACKETDONE",
        "IsPacketDoneParams",
        "Is Packet Done",
        "The IsPacketDone event indicates whether a packet has completed or not. It will return BOOLEAN_TRUE if "
        "the packet played to the end, was stopped or failed due to an error.\n\nIt will return BOOLEAN_FALSE if "
        "the packet is still to be played."
    }
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x8315DE20
const PlugInDescToolSide *PacketPlayer::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
