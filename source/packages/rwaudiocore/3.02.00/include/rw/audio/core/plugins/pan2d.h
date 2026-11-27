// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D, the 2D surround panner plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_PAN2D_H
#define RW_AUDIO_CORE_PLUGINS_PAN2D_H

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

/// Surround panner: places a mono input at an azimuth and radius among the front and rear speaker pairs (speaker angles
/// from the ConstructorParams or the defaults set with SetDefaultFrontSpeakerAngle/SetDefaultRearSpeakerAngle), with
/// separate center, main and LFE levels; levels ramp from the previous ones over a buffer.
class Pan2D : public PlugIn
{
public:
    struct ConstructorParams
    {
        float frontAngle;
        float rearAngle;
    };

    enum Attribute
    {
        ATTRIBUTE_SETAZIMUTH = 0,
        ATTRIBUTE_SETRADIUS = 1,
        ATTRIBUTE_SETCENTERLEVEL = 2,
        ATTRIBUTE_SETMAINLEVEL = 3,
        ATTRIBUTE_SETLFELEVEL = 4,
        ATTRIBUTE_MAX = 5,
    };

    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('n') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    PlugIn::Attribute_t mAttribute[5];
    float mPreviousAzimuth;
    float mPreviousRadius;
    float mPreviousCenterLevel;
    float mPreviousMainLevel;
    float mPreviousLfeLevel;
    float mConstructorFrontAngle;
    float mConstructorRearAngle;
    float mFrontAngle;
    float mRearAngle;
    float mFrontProjection;
    float mRearProjection;
    float mXform[4][2][2];
    float mR0Level[6];
    float mLevel[6];
    unsigned char mConstructorPresent;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

    static void SetDefaultFrontSpeakerAngle(float frontAngle);

    static void SetDefaultRearSpeakerAngle(float rearAngle);

private:
    // 0x83128778
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Pan2D);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void ComputeTransform(int quadrant, float startAngle, float endAngle);

    void SpeakerConfig();

    void ComputeZeroRadiusLevels();

    void ComputeLevels();

    void RampPanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer, float oldLevels[]);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_PAN2D_H
