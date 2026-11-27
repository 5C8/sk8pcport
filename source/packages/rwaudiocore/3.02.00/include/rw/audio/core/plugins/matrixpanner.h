// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::MatrixPanner, the per-speaker gain matrix plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_MATRIXPANNER_H
#define RW_AUDIO_CORE_PLUGINS_MATRIXPANNER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;
class SampleBuffer;

/// Matrix panner plug-in: one gain per speaker (front left, center, front right, rear left, rear right, LFE; all 1
/// initially). CreateInstance picks the row of sConfigChannelMap for the output layout (stereo, quad or 5.1), which maps
/// the speakers onto the output channels.
class MatrixPanner : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETGAIN_FRONTLEFT = 0,
        ATTRIBUTE_SETGAIN_CENTER = 1,
        ATTRIBUTE_SETGAIN_FRONTRIGHT = 2,
        ATTRIBUTE_SETGAIN_REARLEFT = 3,
        ATTRIBUTE_SETGAIN_REARRIGHT = 4,
        ATTRIBUTE_SETGAIN_LFE = 5,
        ATTRIBUTE_MAX = 6,
    };

    static const unsigned int GUID = ((static_cast<int>('M') << 24) | (static_cast<int>('t') << 16) | (static_cast<int>('P') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static unsigned char sConfigChannelMap[3][6];
    PlugIn::Attribute_t mAttribute[6];
    float mGain[6];
    unsigned char mConfigChannelMapIndex;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128608
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(MatrixPanner);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void RampPanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_MATRIXPANNER_H
