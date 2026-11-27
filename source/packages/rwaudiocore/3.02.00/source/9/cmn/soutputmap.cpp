// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Snd9::mapChannelToOutput: the mixer output channel of a speaker channel, and the channel maps of the outputs and of stream voices.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists soutputmap.cpp; Skate 2 dropped the code);
/// MapChannelToOutput sits between sndi_sin.cpp's and spatkey.cpp's code and its .data (ChannelToOutput, then gVoiceIndexToChannelLut) before spantoaz.cpp's, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/// Speaker channel of each mixer output per output channel count: ChannelToOutput[outputs - 1][output]
/// (-128 = unused). Values dumped from the binary (0x84475620).
signed char ChannelToOutput[6][6] = {
    { -128, -128, -128, -128, -128, -128 },
    { 2, 1, -128, -128, -128, -128 },
    { -128, -128, -128, -128, -128, -128 },
    { 2, 4, 3, 1, -128, -128 },
    { -128, -128, -128, -128, -128, -128 },
    { 0, 2, 4, 3, 1, 5 },
};

/// Source channel of each voice of a stream per channel count (SNDSTRMI_startstream). Values dumped from the binary
/// (0x84475644).
signed char Snd9::gVoiceIndexToChannelLut[6][6] = {
    { 0, -128, -128, -128, -128, -128 },
    { 1, 2, -128, -128, -128, -128 },
    { -128, -128, -128, -128, -128, -128 },
    { 1, 2, 3, 4, -128, -128 },
    { -128, -128, -128, -128, -128, -128 },
    { 1, 0, 2, 3, 4, 5 },
};

/**
  \brief The mixer output that plays a speaker channel with the current output channel count.
  \param channel  The speaker channel.
  \return         The output, 6 when no output plays the channel.
*/
// 0x8312C9E0
int Snd9::mapChannelToOutput(Channel channel)
{
    int output;
    for (output = 0; output < 6; ++output)
    {
        if (channel == ChannelToOutput[gTotalOutputChannels - 1][output])
            break;
    }
    return output;
}
