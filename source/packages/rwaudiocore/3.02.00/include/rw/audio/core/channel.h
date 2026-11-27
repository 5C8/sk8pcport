// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore channel counts and the index of each speaker channel in mono, stereo, quad and 5.1 layouts.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name and contents follow
/// rwaudiocore 2.11.00's header of the same name (Burnout Headers).

#ifndef RW_AUDIO_CORE_CHANNEL_H
#define RW_AUDIO_CORE_CHANNEL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

// Most channels a voice output or plug-in handles, and most a Route plug-in maps.
const static unsigned char MAX_CHANNELS = 6;
const static unsigned char MAX_ROUTE_CHANNELS = 64;

// Channel order of each layout (5.1: front left, centre, front right, back left, back right, LFE).
const static unsigned char CHANNELINDEX_MONO_FRONTCENTER = 0;
const static unsigned char CHANNELINDEX_STEREO_FRONTLEFT = 0;
const static unsigned char CHANNELINDEX_STEREO_FRONTRIGHT = 1;
const static unsigned char CHANNELINDEX_QUAD_FRONTLEFT = 0;
const static unsigned char CHANNELINDEX_QUAD_FRONTRIGHT = 1;
const static unsigned char CHANNELINDEX_QUAD_BACKLEFT = 2;
const static unsigned char CHANNELINDEX_QUAD_BACKRIGHT = 3;
const static unsigned char CHANNELINDEX_5POINT1_FRONTLEFT = 0;
const static unsigned char CHANNELINDEX_5POINT1_FRONTCENTER = 1;
const static unsigned char CHANNELINDEX_5POINT1_FRONTRIGHT = 2;
const static unsigned char CHANNELINDEX_5POINT1_BACKLEFT = 3;
const static unsigned char CHANNELINDEX_5POINT1_BACKRIGHT = 4;
const static unsigned char CHANNELINDEX_5POINT1_LFE = 5;

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_CHANNEL_H
