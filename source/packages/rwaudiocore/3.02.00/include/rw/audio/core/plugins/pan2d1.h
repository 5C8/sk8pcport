// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pan2D1, the 2D surround panner plug-in for multichannel inputs.

#ifndef RW_AUDIO_CORE_PLUGINS_PAN2D1_H
#define RW_AUDIO_CORE_PLUGINS_PAN2D1_H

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

/// Surround panner for up to five input channels: the inputs are emitters spread around a pan angle, distance, size and
/// twist, and their levels on the five speakers (front pair, rear pair, center) come from interior and perimeter
/// terms; the LFE gets its own level. Speaker angles and the normalization mode come from the ConstructorParams or the
/// SetDefault* values (mDefaultConstructor*).
class Pan2D1 : public PlugIn
{
public:
    enum NormalizationMode
    {
        NORMALIZATIONMODE_UNIT = 0,
        NORMALIZATIONMODE_NUM_INPUT_CHANNELS = 1,
        NORMALIZATIONMODE_SQRT_NUM_INPUT_CHANNELS = 2,
        NORMALIZATIONMODE_MAX = 3,
    };

    struct ConstructorParams
    {
        float frontAngle;
        float rearAngle;
        float normalizationMode;
    };

    enum Attribute
    {
        ATTRIBUTE_SETPANANGLE = 0,
        ATTRIBUTE_SETPANDISTANCE = 1,
        ATTRIBUTE_SETPANSIZE = 2,
        ATTRIBUTE_SETPANTWIST = 3,
        ATTRIBUTE_SETCENTERLEVEL = 4,
        ATTRIBUTE_SETMAINLEVEL = 5,
        ATTRIBUTE_SETLFELEVEL = 6,
        ATTRIBUTE_MAX = 7,
    };

    struct Emitter
    {
        float x;
        float y;
        float dist;
        float angle;

        void Set(float _x, float _y);

        void ComputeAngle();
    };

    struct Speaker
    {
        float x;
        float y;

        void Set(float angle);
    };

    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('n') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('1'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    PlugIn::Attribute_t mAttribute[7];
    float mPreviousPanAngle;
    float mPreviousPanDistance;
    float mPreviousPanSize;
    float mPreviousPanTwist;
    float mPreviousCenterLevel;
    float mPreviousMainLevel;
    float mPreviousLfeLevel;
    static float mDefaultConstructorFrontAngle;
    static float mDefaultConstructorRearAngle;
    static float mDefaultConstructorNormMode;
    float mConstructorFrontAngle;
    float mConstructorRearAngle;
    float mNormalizationFactor;
    float mFrontProjection;
    float mFrontXForm[2][2];
    float mRightXForm[2][2];
    float mRearXForm[2][2];
    float mLeftXForm[2][2];
    int mNumEmitters;
    int mNumSpeakers;
    float mLevel[5][5];
    float mLFELevel;
    Pan2D1::Speaker mSpeakers[5];
    Pan2D1::Emitter mEmitters[5];

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

    static void SetDefaultFrontSpeakerAngle(float frontAngle);

    static void SetDefaultRearSpeakerAngle(float rearAngle);

    static void SetDefaultNormalizationMode(float normMode);

    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    // 0x83128780
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Pan2D1);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

    void ComputeTransform(float xform[2][2], Pan2D1::Speaker &startSpeaker, Pan2D1::Speaker &endSpeaker);

    void SpeakerConfig();

    void EmitterConfig();

    void ComputeInteriorTerm(int emitter);

    void ComputePerimeterTerm(int emitter);

    void ComputeLevels();

    void RampPanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer, float oldLevels[5][5], float oldLFELevel);

    void PanOutput(SampleBuffer *pDstSampleBuffer, SampleBuffer *pSrcSampleBuffer);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_PAN2D1_H
